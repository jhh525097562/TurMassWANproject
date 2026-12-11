package excuplink

import (
	"encoding/json"
	"fmt"
	"log"
	"os"
	"sync"
	"time"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/userapp"
)

// ExchangeUplink
type ExchangeUplink struct {
	url            string
	userName       string
	password       string
	uplinkTopic    string
	restartRWMutex *sync.RWMutex
	uplinkClientId string
	uplinkClient   mqtt.Client
}

// Init
func (eu *ExchangeUplink) Init() error {
	if global.GVA_CONFIG.Ns.MqttUrl != "" {
		eu.url = global.GVA_CONFIG.Ns.MqttUrl
	} else {
		eu.url = "tcp://127.0.0.1:1883"
	}
	if global.GVA_CONFIG.Ns.MqttUserName != "" {
		eu.userName = global.GVA_CONFIG.Ns.MqttUserName
	} else {
		eu.userName = ""
	}
	if global.GVA_CONFIG.Ns.MqttPassword != "" {
		eu.password = global.GVA_CONFIG.Ns.MqttPassword
	} else {
		eu.password = ""
	}
	if global.GVA_CONFIG.Ns.MqttUplinkTopic != "" {
		eu.uplinkTopic = global.GVA_CONFIG.Ns.MqttUplinkTopic
	} else {
		eu.uplinkTopic = "turmasswan/ns/uplink"
	}
	eu.restartRWMutex = new(sync.RWMutex)

	mqtt.ERROR = log.New(os.Stdout, "[MQTT:ERROR] ", 0)
	mqtt.CRITICAL = log.New(os.Stdout, "[MQTT:CRITICAL] ", 0)
	mqtt.WARN = log.New(os.Stdout, "[MQTT:WARN] ", 0)

	eu.uplinkClientId = "turmass-wan-ns-manager-uplink" + "-" + time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")
	uplinkOpts := mqtt.NewClientOptions()
	uplinkOpts.AddBroker(eu.url)
	uplinkOpts.SetClientID(eu.uplinkClientId)
	uplinkOpts.SetUsername(eu.userName)
	uplinkOpts.SetPassword(eu.password)
	uplinkOpts.SetKeepAlive(5 * time.Second)
	uplinkOpts.SetPingTimeout(2 * time.Second)
	uplinkOpts.SetDefaultPublishHandler(eu.uplinkRecvFunction)
	uplinkOpts.SetProcessErrorHandler(eu.uplinkErrorFunction)
	eu.uplinkClient = mqtt.NewClient(uplinkOpts)

	if uplinkToken := eu.uplinkClient.Connect(); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
		return uplinkToken.Error()
	} else if uplinkToken = eu.uplinkClient.Subscribe(eu.uplinkTopic, 0, nil); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
		return uplinkToken.Error()
	} else {
		return nil
	}
}

// Uninit
func (eu *ExchangeUplink) Uninit() {
}

// uplinkErrorFunction
func (eu *ExchangeUplink) uplinkErrorFunction(client mqtt.Client, oldClientId string) {
	global.GVA_LOG.Error(fmt.Sprintf("上行连接错误，断开MQTT(%s)", oldClientId))
	client.Disconnect(0)

	eu.restartRWMutex.Lock()
	if oldClientId == eu.uplinkClientId {
		eu.uplinkClientId = "turmass-wan-ns-manager-uplink" + "-" + time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")
		newUplinkClientId := eu.uplinkClientId
		eu.restartRWMutex.Unlock()
		global.GVA_LOG.Error(fmt.Sprintf("开始启动重连MQTT(%s)", newUplinkClientId))
		eu.restartMqtt(newUplinkClientId)
	} else {
		eu.restartRWMutex.Unlock()
	}
}

// restartMqtt
func (eu *ExchangeUplink) restartMqtt(uplinkClientId string) {
	for {
		uplinkOpts := mqtt.NewClientOptions()
		uplinkOpts.AddBroker(eu.url)
		uplinkOpts.SetClientID(uplinkClientId)
		uplinkOpts.SetUsername(eu.userName)
		uplinkOpts.SetPassword(eu.password)
		uplinkOpts.SetKeepAlive(5 * time.Second)
		uplinkOpts.SetPingTimeout(2 * time.Second)
		uplinkOpts.SetDefaultPublishHandler(eu.uplinkRecvFunction)
		uplinkOpts.SetProcessErrorHandler(eu.uplinkErrorFunction)
		eu.uplinkClient = mqtt.NewClient(uplinkOpts)

		if uplinkToken := eu.uplinkClient.Connect(); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
			global.GVA_LOG.Error(fmt.Sprintf("上行重连MQTT失败(%s)(%s)，并再次尝试重连", uplinkClientId, uplinkToken.Error().Error()))
		} else if uplinkToken = eu.uplinkClient.Subscribe(eu.uplinkTopic, 0, nil); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
			global.GVA_LOG.Error(fmt.Sprintf("上行重连MQTT成功(%s)，但订阅失败(%s)，再次尝试重连，%s", uplinkClientId, uplinkToken.Error().Error(), time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")))
			eu.uplinkClient.Disconnect(0)
		} else {
			global.GVA_LOG.Error(fmt.Sprintf("上行重连MQTT成功(%s)", uplinkClientId))
			break
		}

		time.Sleep(time.Second)
	}
}

// uplinkRecvFunction
func (eu *ExchangeUplink) uplinkRecvFunction(client mqtt.Client, msg mqtt.Message) {
	go func() {
		uplinkReq := &ManagerUplinkRequest{}

		if parmErr := json.Unmarshal(msg.Payload(), &uplinkReq); parmErr == nil {
			switch uplinkReq.Req.ReqOpt {
			case "push_uplink":
				uplinkData := &ManagerUplinkData{}
				if uplinkDataErr := json.Unmarshal(msg.Payload(), uplinkData); uplinkDataErr == nil {
					userapp.UserAppMgr.PushData(uplinkData.UserId, []userapp.ApplicationDataInfo{uplinkData.Req})
				} else {
					global.GVA_LOG.Error(fmt.Sprintf("错误的上行数据消息：%s", string(msg.Payload())))
				}
			case "alive_gateway":
				aliveGw := &ManagerAliveGateway{}
				if aliveGwErr := json.Unmarshal(msg.Payload(), aliveGw); aliveGwErr == nil {
					userapp.UserAppMgr.PushAliveGateway(aliveGw.UserId, []userapp.ApplicationAliveGateway{aliveGw.Req})
				} else {
					global.GVA_LOG.Error(fmt.Sprintf("错误的网关保活消息：%s", string(msg.Payload())))
				}
			case "upgrade_gateway":
				upgradeGw := &ManagerUpgradeGateway{}
				if upgradeGwErr := json.Unmarshal(msg.Payload(), upgradeGw); upgradeGwErr == nil {
					userapp.UserAppMgr.PushUpgradeGateway(upgradeGw.UserId, []userapp.ApplicationUpgradeGateway{upgradeGw.Req})
				} else {
					global.GVA_LOG.Error(fmt.Sprintf("错误的网关保活消息：%s", string(msg.Payload())))
				}
			default:
				global.GVA_LOG.Error(fmt.Sprintf("错误的上行消息(option错误)：%s", string(msg.Payload())))
			}
		} else {
			global.GVA_LOG.Error(fmt.Sprintf("错误的上行消息：%s", string(msg.Payload())))
		}
	}()
}
