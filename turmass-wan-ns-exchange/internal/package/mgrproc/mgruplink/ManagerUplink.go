package mgruplink

import (
	"log"
	"os"
	"sync"
	"time"
	"turmass-wan-ns-exchange/internal/package/config"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	"github.com/sirupsen/logrus"
)

// ManagerUplink
type ManagerUplink struct {
	url            string
	userName       string
	password       string
	uplinkTopic    string
	sendChanNum    int
	sendChan       chan []byte
	sendFinishChan chan bool
	restartRWMutex *sync.RWMutex
	uplinkClientId string
	uplinkClient   mqtt.Client
}

// Init
func (mu *ManagerUplink) Init(cfg *config.Config) error {
	mu.url = cfg.FixedCfg.NsMqttUrl
	mu.userName = cfg.FixedCfg.MqttUserName
	mu.password = cfg.FixedCfg.MqttPassword
	mu.uplinkTopic = cfg.FixedCfg.NsUplinkTopic
	mu.sendChanNum = 1000
	mu.sendChan = make(chan []byte, mu.sendChanNum)
	mu.sendFinishChan = make(chan bool, mu.sendChanNum)
	mu.restartRWMutex = new(sync.RWMutex)

	mqtt.ERROR = log.New(os.Stdout, "[MQTT:ERROR] ", 0)
	mqtt.CRITICAL = log.New(os.Stdout, "[MQTT:CRITICAL] ", 0)
	mqtt.WARN = log.New(os.Stdout, "[MQTT:WARN] ", 0)

	mu.uplinkClientId = "turmass-wan-ns-exchange-uplink" + "-" + time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")
	uplinkOpts := mqtt.NewClientOptions()
	uplinkOpts.AddBroker(mu.url)
	uplinkOpts.SetClientID(mu.uplinkClientId)
	uplinkOpts.SetUsername(mu.userName)
	uplinkOpts.SetPassword(mu.password)
	uplinkOpts.SetKeepAlive(5 * time.Second)
	uplinkOpts.SetPingTimeout(2 * time.Second)
	uplinkOpts.SetProcessErrorHandler(mu.uplinkErrorFunction)
	mu.uplinkClient = mqtt.NewClient(uplinkOpts)

	if uplinkToken := mu.uplinkClient.Connect(); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
		return uplinkToken.Error()
	} else {
		go mu.uplinkRun()

		return nil
	}
}

// Uninit
func (mu *ManagerUplink) Uninit() {
}

// Process
func (mu *ManagerUplink) Process(data []byte) {
	select {
	case mu.sendChan <- data:
	default:
		logrus.Errorf("向管理服务发送消息的缓存已积压超过%d个，现丢弃(%s)", mu.sendChanNum, string(data[:]))
	}
}

// uplinkRun
func (mu *ManagerUplink) uplinkRun() {
	for {
		data := <-mu.sendChan
		if len(mu.sendFinishChan) >= mu.sendChanNum {
			logrus.Errorf("向管理服务发送消息的缓存已积压超过%d个，现丢弃(%s)", mu.sendChanNum, string(data[:]))
			continue
		}

		go func() {
			// qos 0-不能缓存且1次握手支持高并发，1-能缓存且2次握手支持高并发，2-能缓存4次握手不支持高并发
			if uplinkToken := mu.uplinkClient.Publish(mu.uplinkTopic, 0, false, data); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
				logrus.Errorf("向管理服务发送消息失败(%s)(%s)", uplinkToken.Error().Error(), string(data[:]))
			} else {
				logrus.Tracef("成功向管理服务发送消息(%s)", string(data[:]))
			}
			<-mu.sendFinishChan
		}()

		mu.sendFinishChan <- true
	}
}

// uplinkErrorFunction
func (mu *ManagerUplink) uplinkErrorFunction(client mqtt.Client, oldClientId string) {
	logrus.Errorf("上行连接错误，断开MQTT(%s)", oldClientId)
	client.Disconnect(0)

	mu.restartRWMutex.Lock()
	if oldClientId == mu.uplinkClientId {
		mu.uplinkClientId = "turmass-wan-ns-exchange-uplink" + "-" + time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")
		newUplinkClientId := mu.uplinkClientId
		mu.restartRWMutex.Unlock()
		logrus.Errorf("开始启动重连MQTT(%s)", newUplinkClientId)
		mu.restartMqtt(newUplinkClientId)
	} else {
		mu.restartRWMutex.Unlock()
	}
}

// restartMqtt
func (mu *ManagerUplink) restartMqtt(uplinkClientId string) {
	for {
		uplinkOpts := mqtt.NewClientOptions()
		uplinkOpts.AddBroker(mu.url)
		uplinkOpts.SetClientID(uplinkClientId)
		uplinkOpts.SetUsername(mu.userName)
		uplinkOpts.SetPassword(mu.password)
		uplinkOpts.SetKeepAlive(5 * time.Second)
		uplinkOpts.SetPingTimeout(2 * time.Second)
		uplinkOpts.SetProcessErrorHandler(mu.uplinkErrorFunction)
		mu.uplinkClient = mqtt.NewClient(uplinkOpts)

		if uplinkToken := mu.uplinkClient.Connect(); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
			logrus.Errorf("上行重连MQTT失败(%s)(%s)，并再次尝试重连", uplinkClientId, uplinkToken.Error().Error())
		} else {
			logrus.Errorf("上行重连MQTT成功(%s)", uplinkClientId)
			break
		}

		time.Sleep(time.Second)
	}
}
