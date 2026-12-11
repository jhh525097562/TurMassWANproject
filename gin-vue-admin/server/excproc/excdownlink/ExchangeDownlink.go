package excdownlink

import (
	"fmt"
	"log"
	"os"
	"sync"
	"time"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	"github.com/flipped-aurora/gin-vue-admin/server/global"
)

// ExchangeDownlink
type ExchangeDownlink struct {
	url              string
	userName         string
	password         string
	downlinkTopic    string
	sendChanNum      int
	sendChan         chan []byte
	sendFinishChan   chan bool
	restartRWMutex   *sync.RWMutex
	downlinkClientId string
	downlinkClient   mqtt.Client
}

// Init
func (ed *ExchangeDownlink) Init() error {
	if global.GVA_CONFIG.Ns.MqttUrl != "" {
		ed.url = global.GVA_CONFIG.Ns.MqttUrl
	} else {
		ed.url = "tcp://127.0.0.1:1883"
	}
	if global.GVA_CONFIG.Ns.MqttUserName != "" {
		ed.userName = global.GVA_CONFIG.Ns.MqttUserName
	} else {
		ed.userName = ""
	}
	if global.GVA_CONFIG.Ns.MqttPassword != "" {
		ed.password = global.GVA_CONFIG.Ns.MqttPassword
	} else {
		ed.password = ""
	}
	if global.GVA_CONFIG.Ns.MqttDownlinkTopic != "" {
		ed.downlinkTopic = global.GVA_CONFIG.Ns.MqttDownlinkTopic
	} else {
		ed.downlinkTopic = "turmasswan/ns/downlink"
	}
	ed.sendChanNum = 1000
	ed.sendChan = make(chan []byte, ed.sendChanNum)
	ed.sendFinishChan = make(chan bool, ed.sendChanNum)
	ed.restartRWMutex = new(sync.RWMutex)

	mqtt.ERROR = log.New(os.Stdout, "[MQTT:ERROR] ", 0)
	mqtt.CRITICAL = log.New(os.Stdout, "[MQTT:CRITICAL] ", 0)
	mqtt.WARN = log.New(os.Stdout, "[MQTT:WARN] ", 0)

	ed.downlinkClientId = "turmass-wan-ns-manager-downlink" + "-" + time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")
	downlinkOpts := mqtt.NewClientOptions()
	downlinkOpts.AddBroker(ed.url)
	downlinkOpts.SetClientID(ed.downlinkClientId)
	downlinkOpts.SetUsername(ed.userName)
	downlinkOpts.SetPassword(ed.password)
	downlinkOpts.SetKeepAlive(5 * time.Second)
	downlinkOpts.SetPingTimeout(2 * time.Second)
	downlinkOpts.SetProcessErrorHandler(ed.downlinkErrorFunction)
	ed.downlinkClient = mqtt.NewClient(downlinkOpts)

	if downlinkToken := ed.downlinkClient.Connect(); downlinkToken.Wait() && (downlinkToken.Error() != nil) {
		return downlinkToken.Error()
	} else {
		go ed.downlinkRun()

		return nil
	}
}

// Uninit
func (ed *ExchangeDownlink) Uninit() {
}

// Process
func (ed *ExchangeDownlink) Process(data []byte) {
	select {
	case ed.sendChan <- data:
	default:
		global.GVA_LOG.Error(fmt.Sprintf("向交换服务发送消息的缓存已积压超过%d个，现丢弃(%s)", ed.sendChanNum, string(data[:])))
	}
}

// downlinkRun
func (ed *ExchangeDownlink) downlinkRun() {
	for {
		data := <-ed.sendChan
		if len(ed.sendFinishChan) >= ed.sendChanNum {
			global.GVA_LOG.Error(fmt.Sprintf("向交换服务发送消息的缓存已积压超过%d个，现丢弃(%s)", ed.sendChanNum, string(data[:])))
			continue
		}

		go func() {
			// qos 0-不能缓存且1次握手支持高并发，1-能缓存且2次握手支持高并发，2-能缓存4次握手不支持高并发
			if downlinkToken := ed.downlinkClient.Publish(ed.downlinkTopic, 0, false, data); downlinkToken.Wait() && (downlinkToken.Error() != nil) {
				global.GVA_LOG.Error(fmt.Sprintf("向交换服务发送消息失败(%s)(%s)", downlinkToken.Error().Error(), string(data[:])))
			}
			<-ed.sendFinishChan
		}()

		ed.sendFinishChan <- true
	}
}

// downlinkErrorFunction
func (ed *ExchangeDownlink) downlinkErrorFunction(client mqtt.Client, oldClientId string) {
	global.GVA_LOG.Error(fmt.Sprintf("下行连接错误，断开MQTT(%s)", oldClientId))
	client.Disconnect(0)

	ed.restartRWMutex.Lock()
	if oldClientId == ed.downlinkClientId {
		ed.downlinkClientId = "turmass-wan-ns-manager-downlink" + "-" + time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")
		newDownlinkClientId := ed.downlinkClientId
		ed.restartRWMutex.Unlock()
		global.GVA_LOG.Error(fmt.Sprintf("开始启动重连MQTT(%s)", newDownlinkClientId))
		ed.restartMqtt(newDownlinkClientId)
	} else {
		ed.restartRWMutex.Unlock()
	}
}

// restartMqtt
func (ed *ExchangeDownlink) restartMqtt(downlinkClientId string) {
	for {
		downlinkOpts := mqtt.NewClientOptions()
		downlinkOpts.AddBroker(ed.url)
		downlinkOpts.SetClientID(downlinkClientId)
		downlinkOpts.SetUsername(ed.userName)
		downlinkOpts.SetPassword(ed.password)
		downlinkOpts.SetKeepAlive(5 * time.Second)
		downlinkOpts.SetPingTimeout(2 * time.Second)
		downlinkOpts.SetProcessErrorHandler(ed.downlinkErrorFunction)
		ed.downlinkClient = mqtt.NewClient(downlinkOpts)

		if downlinkToken := ed.downlinkClient.Connect(); downlinkToken.Wait() && (downlinkToken.Error() != nil) {
			global.GVA_LOG.Error(fmt.Sprintf("下行重连MQTT失败(%s)(%s)，并再次尝试重连", downlinkClientId, downlinkToken.Error().Error()))
		} else {
			global.GVA_LOG.Error(fmt.Sprintf("下行重连MQTT成功(%s)", downlinkClientId))
			break
		}

		time.Sleep(time.Second)
	}
}
