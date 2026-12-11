package userapp

import (
	"encoding/hex"
	"encoding/json"
	"fmt"
	"strings"
	"sync"
	"time"
	"unicode/utf8"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	"github.com/flipped-aurora/gin-vue-admin/server/common"
	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway"
	gatewayRequest "github.com/flipped-aurora/gin-vue-admin/server/model/gateway/request"
	gatewayResponse "github.com/flipped-aurora/gin-vue-admin/server/model/gateway/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/system"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal"
	terminalRequest "github.com/flipped-aurora/gin-vue-admin/server/model/terminal/request"
	"golang.org/x/text/encoding/simplifiedchinese"
	"golang.org/x/text/transform"
)

// MqttRoute
type MqttRoute struct {
	userId           uint
	ip               string
	port             uint
	userName         string
	password         string
	uplinkTopic      string
	downlinkTopic    string
	appChanNum       int
	appChan          chan ApplicationMessage
	runFlag          bool
	mqttRWMutex      *sync.RWMutex
	uplinkClientId   string
	uplinkClient     mqtt.Client
	downlinkClientId string
	downlinkClient   mqtt.Client
	restartCount     uint
	reqId            uint
}

// Init
func (mr *MqttRoute) Init(parm system.UserApplication, restartCount uint) error {
	var err error = nil
	mr.userId = parm.UserId
	mr.ip = parm.Ip
	mr.port = parm.Port
	mr.userName = parm.UserName
	mr.password = parm.Password
	mr.uplinkTopic = parm.UplinkTopic
	mr.downlinkTopic = parm.DownlinkTopic
	mr.appChanNum = 1000
	mr.appChan = make(chan ApplicationMessage, mr.appChanNum)
	mr.runFlag = true
	mr.mqttRWMutex = new(sync.RWMutex)
	mr.restartCount = restartCount
	mr.reqId = 1

	go mr.mqttUplinkRun()
	go mr.mqttDownlinkRun()

	return err
}

// Uninit
func (mr *MqttRoute) Uninit() {
	mr.runFlag = false
	mr.appChan <- ApplicationMessage{RELEASE, nil, ""}
	if mr.uplinkClient != nil {
		mr.uplinkClient.Disconnect(0)
	}
	if mr.downlinkClient != nil {
		mr.downlinkClient.Disconnect(0)
	}
}

// PushData
func (mr *MqttRoute) PushData(infos []ApplicationDataInfo) {
	if len(mr.appChan) >= mr.appChanNum {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用上行数据已积压超过%d个，现重启应用", mr.userId, mr.appChanNum))
		restartUserApplication(mr.userId)
	} else {
		var contents [][]byte
		gwId := ""
		for _, info := range infos {
			info.ReqId = mr.reqId
			if content, marshalErr := json.Marshal(info); marshalErr != nil {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用上行数据串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), info))
			} else {
				contents = append(contents, content)
				gwId = info.ReqBody.GwId
				mr.reqId++
			}
		}
		mr.appChan <- ApplicationMessage{PROCESS, contents, gwId}
	}
}

// PushAliveGateway
func (mr *MqttRoute) PushAliveGateway(aliveGws []ApplicationAliveGateway) {
	if len(mr.appChan) >= mr.appChanNum {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用上行数据已积压超过%d个，现重启应用", mr.userId, mr.appChanNum))
		restartUserApplication(mr.userId)
	} else {
		var contents [][]byte
		gwId := ""
		for _, aliveGw := range aliveGws {
			aliveGw.ReqId = mr.reqId
			if content, marshalErr := json.Marshal(aliveGw); marshalErr != nil {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关保活串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), aliveGw))
			} else {
				contents = append(contents, content)
				gwId = aliveGw.ReqBody.GwId
				mr.reqId++
			}
		}
		mr.appChan <- ApplicationMessage{PROCESS, contents, gwId}
	}
}

// PushUpgradeGateway
func (mr *MqttRoute) PushUpgradeGateway(upgradeGws []ApplicationUpgradeGateway) {
	if len(mr.appChan) >= mr.appChanNum {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用上行数据已积压超过%d个，现重启应用", mr.userId, mr.appChanNum))
		restartUserApplication(mr.userId)
	} else {
		var contents [][]byte
		for _, upgradeGw := range upgradeGws {
			contents = append(contents, upgradeGw.ReqBody)
		}
		mr.appChan <- ApplicationMessage{PROCESS, contents, ""}
	}
}

// GetUserApplication
func (mr *MqttRoute) GetUserApplication() (system.UserApplication, uint) {
	return system.UserApplication{mr.userId, string(MQTT_ROUTE), "MQTT", mr.ip, mr.port, mr.userName, mr.password, mr.uplinkTopic,
		mr.downlinkTopic}, mr.restartCount
}

// mqttUplinkRun
func (mr *MqttRoute) mqttUplinkRun() {
	mr.uplinkClientId = fmt.Sprintf("turmass-wan-ns-application-%d-uplink-%s", mr.userId, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05"))
	uplinkOpts := mqtt.NewClientOptions()
	uplinkOpts.AddBroker(fmt.Sprintf("tcp://%s:%d", mr.ip, mr.port))
	uplinkOpts.SetClientID(mr.uplinkClientId)
	uplinkOpts.SetUsername(mr.userName)
	uplinkOpts.SetPassword(mr.password)
	uplinkOpts.SetKeepAlive(5 * time.Second)
	uplinkOpts.SetPingTimeout(2 * time.Second)
	uplinkOpts.SetProcessErrorHandler(mr.uplinkErrorFunction)
	mr.uplinkClient = mqtt.NewClient(uplinkOpts)
	if token := mr.uplinkClient.Connect(); token.Wait() && (token.Error() != nil) {
		mr.uplinkErrorFunction(mr.uplinkClient, mr.uplinkClientId)
	} else {
		if mr.restartCount == 0 {
			global.GVA_LOG.Info(fmt.Sprintf("用户(%d)MQTT+网关路由应用上行连接mqtt://%s:%d成功", mr.userId, mr.ip, mr.port))
		} else {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用上行重连第%d次mqtt://%s:%d成功", mr.userId, mr.restartCount, mr.ip, mr.port))
			mr.restartCount = 0
		}
	}

	for mr.runFlag {
		msg := <-mr.appChan
		uplinkTopic := mr.uplinkTopic
		if len(msg.GwId) > 0 {
			uplinkTopic += "/" + msg.GwId
		}
		switch msg.Type {
		case PROCESS:
			go func() {
				for _, content := range msg.Contents {
					if token := mr.uplinkClient.Publish(uplinkTopic, 0, false, content); token.Wait() && (token.Error() != nil) {
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用上行发布MQTT消息失败(mqtt://%s:%d)(%s)(%s)", mr.userId, mr.ip, mr.port, token.Error().Error(), string(content)))
					}
				}
			}()
		case RELEASE:
			return
		}
	}
}

// uplinkErrorFunction
func (mr *MqttRoute) uplinkErrorFunction(client mqtt.Client, oldClientId string) {
	if mr.runFlag {
		// global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用上行连接mqtt://%s:%d出现错误，断开MQTT(%s)", mr.userId, mr.uplinkIp, mr.uplinkPort, oldClientId))
		mr.mqttRWMutex.Lock()
		if oldClientId == mr.uplinkClientId {
			mr.runFlag = false
			mr.mqttRWMutex.Unlock()
			mr.restartCount++
			if (mr.restartCount % 100) == 1 {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用由于上行连接错误，开始第%d次重启应用(%s)", mr.userId, mr.restartCount, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")))
			}
			restartUserApplication(mr.userId)
		} else {
			mr.mqttRWMutex.Unlock()
		}
	}
}

// mqttDownlinkRun
func (mr *MqttRoute) mqttDownlinkRun() {
	mr.downlinkClientId = fmt.Sprintf("turmass-wan-ns-application-%d-downlink-%s", mr.userId, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05"))
	downlinkOpts := mqtt.NewClientOptions()
	downlinkOpts.AddBroker(fmt.Sprintf("tcp://%s:%d", mr.ip, mr.port))
	downlinkOpts.SetClientID(mr.downlinkClientId)
	downlinkOpts.SetUsername(mr.userName)
	downlinkOpts.SetPassword(mr.password)
	downlinkOpts.SetKeepAlive(5 * time.Second)
	downlinkOpts.SetPingTimeout(2 * time.Second)
	downlinkOpts.SetDefaultPublishHandler(mr.downlinkRecvFunction)
	downlinkOpts.SetProcessErrorHandler(mr.downlinkErrorFunction)
	mr.downlinkClient = mqtt.NewClient(downlinkOpts)
	if token := mr.downlinkClient.Connect(); token.Wait() && (token.Error() != nil) {
		mr.downlinkErrorFunction(mr.downlinkClient, mr.downlinkClientId)
	} else if token = mr.downlinkClient.Subscribe(mr.downlinkTopic, 0, nil); token.Wait() && (token.Error() != nil) {
		mr.downlinkErrorFunction(mr.downlinkClient, mr.downlinkClientId)
	} else {
		if mr.restartCount == 0 {
			global.GVA_LOG.Info(fmt.Sprintf("用户(%d)MQTT+网关路由应用下行连接mqtt://%s:%d成功", mr.userId, mr.ip, mr.port))
		} else {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用下行重连第%d次mqtt://%s:%d成功", mr.userId, mr.restartCount, mr.ip, mr.port))
			mr.restartCount = 0
		}
	}
}

// downlinkErrorFunction
func (mr *MqttRoute) downlinkErrorFunction(client mqtt.Client, oldClientId string) {
	if mr.runFlag {
		// global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用下行连接mqtt://%s:%d出现错误，断开MQTT(%s)", mr.userId, mr.downlinkIp, mr.downlinkPort, oldClientId))
		mr.mqttRWMutex.Lock()
		if oldClientId == mr.downlinkClientId {
			mr.runFlag = false
			mr.mqttRWMutex.Unlock()
			mr.restartCount++
			if (mr.restartCount % 100) == 1 {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用由于下行连接错误，开始第%d次重启应用(%s)", mr.userId, mr.restartCount, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")))
			}
			restartUserApplication(mr.userId)
		} else {
			mr.mqttRWMutex.Unlock()
		}
	}
}

// downlinkRecvFunction
func (mr *MqttRoute) downlinkRecvFunction(client mqtt.Client, msg mqtt.Message) {
	go mr.processRecv(msg.Payload())
}

// processRecv
func (mr *MqttRoute) processRecv(data []byte) {
	req := CommonRequest{}
	upgradeGwParm := UpgradeGatewayParm{}

	if !utf8.Valid(data) {
		data, _, _ = transform.Bytes(simplifiedchinese.GBK.NewDecoder(), data)
	}

	if parmErr := json.Unmarshal(data, &req); parmErr == nil && len(req.ReqOpt) > 0 {
		switch req.ReqOpt {
		case "add_gateway":
			mr.processAddGateway(data)
		case "delete_gateway":
			mr.processDeleteGateway(data)
		case "get_gateway":
			mr.processGetGateway(data)
		case "scan_gateway":
			mr.processScanGateway(data)
		case "test_gateway":
			mr.processTestGateway(data)
		case "add_terminal":
			mr.processAddTerminal(data)
		case "delete_terminal":
			mr.processDeleteTerminal(data)
		case "get_terminal":
			mr.processGetTerminal(data)
		case "push_downlink":
			mr.processPushDownlink(data)
		case "push_broadcast":
			mr.processPushBroadcast(data)
		default:
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)", mr.userId, string(data)))
		}
	} else if parmErr = json.Unmarshal(data, &upgradeGwParm); parmErr == nil {
		upgradeGwReq := UpgradeGatewayRequest{ReqOpt: "upgrade_gateway", GwId: upgradeGwParm.GwId, ReqBody: data}

		if upgradeGwReqByte, upgradeGwReqErr := json.Marshal(upgradeGwReq); upgradeGwReqErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("转发网关升级消息失败，因为%s", upgradeGwReqErr.Error()))
		} else {
			common.ExcDownlink.Process(upgradeGwReqByte)
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), parmErr.Error()))
	}
}

// processAddGateway
func (mr *MqttRoute) processAddGateway(data []byte) {
	addGwReq := AddGatewayRequest{}

	if err := json.Unmarshal(data, &addGwReq); err == nil {
		rsp := AddGatewayResponse{ReqId: addGwReq.ReqId, ReqOpt: addGwReq.ReqOpt}
		for _, addGw := range addGwReq.ReqBody {
			addGw.GwId = strings.ToUpper(addGw.GwId)
			if addGw.NwkNum == 0 {
				addGw.NwkNum = 1
			}
			if addGw.TddNum == 0 {
				addGw.TddNum = 1
			}
			if addGw.RateNum == 0 {
				addGw.RateNum = 1
			}
			if err = addGw.Verify(); err != nil {
				rsp.RspCode = append(rsp.RspCode, 1)
				rsp.RspDesc = append(rsp.RspDesc, err.Error())
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关添加消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
				continue
			} else {
				var gw gateway.Gateway
				slots := [][3]uint{{addGw.RateCfgs[0].RateMode, addGw.RateCfgs[0].UplinkLen, addGw.RateCfgs[0].DownlinkLen}}
				gw.GwId = addGw.GwId
				gw.DevType = addGw.DevType
				gw.FreqMajor = addGw.FreqMajor
				gw.FreqMinor = addGw.FreqMinor
				gw.NwkNum = addGw.NwkNum
				if addGw.SlotCfgNum == 2 {
					gw.SlotCfg = "1011"
				} else if addGw.SlotCfgNum == 3 {
					gw.SlotCfg = "1110"
				} else if addGw.SlotCfgNum == 4 {
					gw.SlotCfg = "1100"
				} else if addGw.SlotCfgNum == 5 {
					gw.SlotCfg = "1010"
				} else if addGw.SlotCfgNum == 6 {
					gw.SlotCfg = "1001"
				} else if addGw.SlotCfgNum == 7 {
					gw.SlotCfg = "1000"
				} else {
					gw.SlotCfg = "1111"
				}
				gw.TddNum = addGw.TddNum
				gw.RateNum = addGw.RateNum
				gw.RateMode1 = addGw.RateCfgs[0].RateMode
				gw.UplinkLen1 = addGw.RateCfgs[0].UplinkLen
				gw.DownlinkLen1 = addGw.RateCfgs[0].DownlinkLen
				if addGw.RateNum > 1 {
					gw.RateMode2 = addGw.RateCfgs[1].RateMode
					gw.UplinkLen2 = addGw.RateCfgs[1].UplinkLen
					gw.DownlinkLen2 = addGw.RateCfgs[1].DownlinkLen
					slots = append(slots, [3]uint{addGw.RateCfgs[1].RateMode, addGw.RateCfgs[1].UplinkLen, addGw.RateCfgs[1].DownlinkLen})
				}
				if addGw.RateNum > 2 {
					gw.RateMode3 = addGw.RateCfgs[2].RateMode
					gw.UplinkLen3 = addGw.RateCfgs[2].UplinkLen
					gw.DownlinkLen3 = addGw.RateCfgs[2].DownlinkLen
					slots = append(slots, [3]uint{addGw.RateCfgs[2].RateMode, addGw.RateCfgs[2].UplinkLen, addGw.RateCfgs[2].DownlinkLen})
				}
				if addGw.RateNum > 3 {
					gw.RateMode4 = addGw.RateCfgs[3].RateMode
					gw.UplinkLen4 = addGw.RateCfgs[3].UplinkLen
					gw.DownlinkLen4 = addGw.RateCfgs[3].DownlinkLen
					slots = append(slots, [3]uint{addGw.RateCfgs[3].RateMode, addGw.RateCfgs[3].UplinkLen, addGw.RateCfgs[3].DownlinkLen})
				}
				gw.Description = addGw.Description
				gw.UserId = mr.userId
				if gw.FrameLen, err = global.WanFrameLenCalculate(slots, gw.SlotCfg, gw.TddNum); err != nil {
					rsp.RspCode = append(rsp.RspCode, 1)
					rsp.RspDesc = append(rsp.RspDesc, err.Error())
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关添加消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
					continue
				} else if err = global.GVA_DB.Create(&gw).Error; err != nil {
					rsp.RspCode = append(rsp.RspCode, 1)
					rsp.RspDesc = append(rsp.RspDesc, err.Error())
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关添加消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
					continue
				} else {
					statusInfo := gateway.GatewaySlotUseInfo{gw.GwId, gw.DevType, "", "", "", "", 0, "", "", "", gw.UserId}
					if err = global.GVA_DB.Create(&statusInfo).Error; err != nil {
						rsp.RspCode = append(rsp.RspCode, 1)
						rsp.RspDesc = append(rsp.RspDesc, err.Error())
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关添加消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
						continue
					} else {
						data := fmt.Sprintf("{\"req_opt\":\"add_gateway\",\"gw_ids\":[\"%s\"]}", gw.GwId)
						common.ExcDownlink.Process([]byte(data))
						rsp.RspCode = append(rsp.RspCode, 0)
						rsp.RspDesc = append(rsp.RspDesc, "网关添加成功")
					}
				}
			}
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关添加反馈串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), rsp))
		} else {
			mr.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}

// processDeleteGateway
func (mr *MqttRoute) processDeleteGateway(data []byte) {
	delGwReq := DeleteGatewayRequest{}

	if err := json.Unmarshal(data, &delGwReq); err == nil {
		var gwIds []string
		var gws []gateway.Gateway
		rsp := DeleteGatewayResponse{ReqId: delGwReq.ReqId, ReqOpt: delGwReq.ReqOpt}
		global.GVA_DB.Where("gw_id in ?", delGwReq.ReqBody.GwIds).Where("user_id = ?", mr.userId).Find(&gws)
		for _, gw := range gws {
			gwIds = append(gwIds, gw.GwId)
		}
		if err = global.GVA_DB.Delete(&[]gateway.Gateway{}, "gw_id in ?", gwIds).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = err.Error()
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关删除消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
		} else if err = global.GVA_DB.Delete(&[]gateway.GatewaySlotUseInfo{}, "gw_id in ?", gwIds).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = err.Error()
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关删除消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
		} else {
			gwIdsLen := len(gwIds)
			data := "{\"req_opt\":\"delete_gateway\",\"gw_ids\":["
			for i := 0; i < gwIdsLen; i++ {
				if i < (gwIdsLen - 1) {
					data += fmt.Sprintf("\"%s\",", gwIds[i])
				} else {
					data += fmt.Sprintf("\"%s\"]}", gwIds[i])
				}
			}
			common.ExcDownlink.Process([]byte(data))

			devEuis := ""
			var tmljoinInfos []terminal.TerminalJoinInfo
			global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("gw_id in ?", gwIds).Find(&tmljoinInfos)
			for _, tmljoinInfo := range tmljoinInfos {
				tmljoinInfo.DownLen = 0
				global.GVA_DB.Save(&tmljoinInfo)
				devEuis += "\"" + tmljoinInfo.DevEui + "\","
			}
			if len(devEuis) > 0 {
				data := fmt.Sprintf("{\"req_opt\":\"update_terminal\",\"dev_euis\":[%s]}", devEuis[:len(devEuis)-1])
				common.ExcDownlink.Process([]byte(data))
			}

			rsp.RspCode = 0
			rsp.RspDesc = "网关删除成功"
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关删除反馈串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), rsp))
		} else {
			mr.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}

// processGetGateway
func (mr *MqttRoute) processGetGateway(data []byte) {
	getGwReq := GetGatewayRequest{}

	if err := json.Unmarshal(data, &getGwReq); err == nil {
		var gws []gateway.Gateway
		rsp := GetGatewayResponse{ReqId: getGwReq.ReqId, ReqOpt: getGwReq.ReqOpt}
		if len(getGwReq.ReqBody.GwIds) == 0 {
			global.GVA_DB.Where("user_id = ?", mr.userId).Find(&gws)
		} else {
			global.GVA_DB.Where("gw_id in ?", getGwReq.ReqBody.GwIds).Where("user_id = ?", mr.userId).Find(&gws)
		}
		rsp.RspCode = 0
		rsp.RspDesc = "网关查询成功"
		for _, gw := range gws {
			slotCfgNum := uint(1)
			if gw.SlotCfg == "1011" {
				slotCfgNum = 2
			} else if gw.SlotCfg == "1110" {
				slotCfgNum = 3
			} else if gw.SlotCfg == "1100" {
				slotCfgNum = 4
			} else if gw.SlotCfg == "1010" {
				slotCfgNum = 5
			} else if gw.SlotCfg == "1001" {
				slotCfgNum = 6
			} else if gw.SlotCfg == "1000" {
				slotCfgNum = 7
			}
			rateCfgs := []gatewayResponse.RateCfgResponse{{gw.RateMode1, gw.UplinkLen1, gw.DownlinkLen1}}
			if gw.RateNum > 1 {
				rateCfgs = append(rateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode2, gw.UplinkLen2, gw.DownlinkLen2})
			}
			if gw.RateNum > 2 {
				rateCfgs = append(rateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode3, gw.UplinkLen3, gw.DownlinkLen3})
			}
			if gw.RateNum > 3 {
				rateCfgs = append(rateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode4, gw.UplinkLen4, gw.DownlinkLen4})
			}

			rsp.RspBody = append(rsp.RspBody, WanGatewayResponse{GwId: gw.GwId, NwkNum: gw.NwkNum, FreqMajor: gw.FreqMajor,
				FreqMinor: gw.FreqMinor, SlotCfgNum: slotCfgNum, RateNum: gw.RateNum, RateCfgs: rateCfgs, TddNum: gw.TddNum,
				FrameLen: gw.FrameLen, Description: gw.Description})
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关查询反馈串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), rsp))
		} else {
			mr.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}

// processScanGateway
func (mr *MqttRoute) processScanGateway(data []byte) {
	scanGwReq := ScanGatewayRequest{}

	if err := json.Unmarshal(data, &scanGwReq); err == nil {
		var gw gateway.Gateway
		rsp := ScanGatewayResponse{ReqId: scanGwReq.ReqId, ReqOpt: scanGwReq.ReqOpt}
		if err = global.GVA_DB.Where("gw_id = ?", scanGwReq.ReqBody.GwId).First(&gw).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = "网关不存在"
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关扫频消息错误(网关不存在)(%s)", mr.userId, string(data)))
		} else if gw.UserId != mr.userId {
			rsp.RspCode = 2
			rsp.RspDesc = "非本用户网关"
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关扫频消息错误(非本用户网关)(%s)", mr.userId, string(data)))
		} else {
			downGwReq := gatewayRequest.DownlinkGatewayRequest{GwId: scanGwReq.ReqBody.GwId, DevType: gw.DevType, ScanMode: fmt.Sprintf("%d", scanGwReq.ReqBody.ScanMode), StartFreq: scanGwReq.ReqBody.StartFreq, EndFreq: scanGwReq.ReqBody.EndFreq}
			if err = downGwReq.Verify(); err != nil {
				rsp.RspCode = 3
				rsp.RspDesc = err.Error()
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关扫频消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
			} else {
				data := fmt.Sprintf("{\"req_opt\":\"scan_gateway\",\"scan_parm\":{\"gw_ids\":[\"%s\"],\"scan_mode\":%s,\"scan_cnt\":%d,\"start_freq\":%d,\"end_freq\":%d}}", downGwReq.GwId, downGwReq.ScanMode, common.ScanCnt, downGwReq.StartFreq, downGwReq.EndFreq)
				common.ExcDownlink.Process([]byte(data))
				common.ScanCnt++
				rsp.RspCode = 0
				rsp.RspDesc = "网关扫频触发成功"
			}
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关扫频反馈串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), rsp))
		} else {
			mr.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}

// processTestGateway
func (mr *MqttRoute) processTestGateway(data []byte) {
	testGwReq := TestGatewayRequest{}

	if err := json.Unmarshal(data, &testGwReq); err == nil {
		var gw gateway.Gateway
		rsp := TestGatewayResponse{ReqId: testGwReq.ReqId, ReqOpt: testGwReq.ReqOpt}
		if err = global.GVA_DB.Where("gw_id = ?", testGwReq.ReqBody.GwId).First(&gw).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = "网关不存在"
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关测试消息错误(网关不存在)(%s)", mr.userId, string(data)))
		} else if gw.UserId != mr.userId {
			rsp.RspCode = 2
			rsp.RspDesc = "非本用户网关"
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关测试消息错误(非本用户网关)(%s)", mr.userId, string(data)))
		} else {
			downGwReq := gatewayRequest.DownlinkGatewayRequest{GwId: testGwReq.ReqBody.GwId, DevType: gw.DevType, TestMode: fmt.Sprintf("%d", testGwReq.ReqBody.TestMode)}
			if err = downGwReq.Verify(); err != nil {
				rsp.RspCode = 3
				rsp.RspDesc = err.Error()
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关测试消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
			} else {
				var data string
				if downGwReq.TestMode != "0" {
					if ((downGwReq.TestMode == "1") && (common.TestCnt%2 == 0)) || ((downGwReq.TestMode == "2") && (common.TestCnt%2 == 1)) {
						common.TestCnt++
					}
					data = fmt.Sprintf("{\"req_opt\":\"test_gateway\",\"test_parm\":{\"gw_ids\":[\"%s\"],\"test_mode\":%s,\"test_cnt\":%d}}", downGwReq.GwId, downGwReq.TestMode, common.TestCnt)
					common.TestCnt++
				} else {
					data = fmt.Sprintf("{\"req_opt\":\"test_gateway\",\"test_parm\":{\"gw_ids\":[\"%s\"],\"test_mode\":%s}}", downGwReq.GwId, downGwReq.TestMode)
				}
				common.ExcDownlink.Process([]byte(data))
				rsp.RspCode = 0
				rsp.RspDesc = "网关测试控制成功"
			}
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用网关测试反馈串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), rsp))
		} else {
			mr.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}

// processAddTerminal
func (mr *MqttRoute) processAddTerminal(data []byte) {
	addTmlReq := AddTerminalRequest{}

	if err := json.Unmarshal(data, &addTmlReq); err == nil {
		var getTmls []terminal.Terminal
		rsp := AddTerminalResponse{ReqId: addTmlReq.ReqId, ReqOpt: addTmlReq.ReqOpt}
		tmlDevAddrMax := uint(0)
		global.GVA_DB.Find(&getTmls)
		for _, getTml := range getTmls {
			tmlDevAddr := getTml.NwkAddr + (getTml.NwkId << 16)
			if tmlDevAddr > tmlDevAddrMax {
				tmlDevAddrMax = tmlDevAddr
			}
		}

		for _, tmlReq := range addTmlReq.ReqBody {
			addTml := terminalRequest.AddTerminalRequest{DevEui: strings.ToUpper(tmlReq.DevEui), DevType: tmlReq.DevType,
				DevMode: tmlReq.DevMode, SecurityMode: tmlReq.SecurityMode, RootKey: strings.ToUpper(tmlReq.RootKey),
				RelatedId: strings.ToUpper(tmlReq.RelatedId), Description: tmlReq.Description}
			addTml.DevType = 1
			if len(addTml.RootKey) == 0 {
				addTml.RootKey = "00000000000000000000000000000000"
			}

			if err = addTml.Verify(); err != nil {
				rsp.RspCode = append(rsp.RspCode, 1)
				rsp.RspDesc = append(rsp.RspDesc, err.Error())
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用终端添加消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
				continue
			} else {
				var tml terminal.Terminal
				tml.DevEui = addTml.DevEui + fmt.Sprintf("%04X", mr.userId)
				tml.DevType = addTml.DevType
				tml.DevMode = addTml.DevMode
				tml.AddrMode = 1
				tml.SecurityMode = addTml.SecurityMode
				tml.RootKey = addTml.RootKey
				tml.WorId = addTml.WorId
				tml.RelatedId = strings.ToUpper(addTml.RelatedId)
				tml.Description = addTml.Description
				tml.UserId = mr.userId

				tmlDevAddrMax++
				tml.NwkAddr = tmlDevAddrMax & 0xFFFF
				tml.NwkId = (tmlDevAddrMax >> 16) & 0xFFFF

				if err = global.GVA_DB.Create(&tml).Error; err != nil {
					rsp.RspCode = append(rsp.RspCode, 1)
					rsp.RspDesc = append(rsp.RspDesc, err.Error())
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用终端添加消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
					continue
				} else if err == nil {
					loc, _ := time.LoadLocation("Asia/Shanghai")
					joinInfo := terminal.TerminalJoinInfo{tml.DevEui, tml.DevType, tml.DevMode, 0, 0, 0, 0, 0, 0, 0, "", 0, 0, 0, 0, "", "", "", 0, time.Now().In(loc), tml.UserId}
					if err = global.GVA_DB.Create(&joinInfo).Error; err != nil {
						rsp.RspCode = append(rsp.RspCode, 1)
						rsp.RspDesc = append(rsp.RspDesc, err.Error())
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用终端添加消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
						continue
					} else {
						data := fmt.Sprintf("{\"req_opt\":\"add_terminal\",\"dev_euis\":[\"%s\"]}", tml.DevEui)
						common.ExcDownlink.Process([]byte(data))
						rsp.RspCode = append(rsp.RspCode, 0)
						rsp.RspDesc = append(rsp.RspDesc, "终端添加成功")
					}
				}
			}
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用终端添加反馈串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), rsp))
		} else {
			mr.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	}
}

// processDeleteTerminal
func (mr *MqttRoute) processDeleteTerminal(data []byte) {
	delTmlReq := DeleteTerminalRequest{}

	if err := json.Unmarshal(data, &delTmlReq); err == nil {
		var devEuis []string
		var tmls []terminal.Terminal
		devAddrs := ""
		rsp := DeleteTerminalResponse{ReqId: delTmlReq.ReqId, ReqOpt: delTmlReq.ReqOpt}
		for _, devEui := range delTmlReq.ReqBody.DevEuis {
			devEuis = append(devEuis, devEui+fmt.Sprintf("%04X", mr.userId))
		}
		global.GVA_DB.Where("dev_eui in ?", devEuis).Where("user_id = ?", mr.userId).Find(&tmls)
		devEuis = []string{}
		for tmlIndex, tml := range tmls {
			devAddr := 0
			if tml.AddrMode == 1 {
				devAddr = int(tml.NwkAddr) + (int(tml.NwkId) << 16)
			} else {
				devAddr = int(tml.NwkAddr)
			}
			if tmlIndex > 0 {
				devAddrs += fmt.Sprintf(",%d", devAddr)
			} else {
				devAddrs += fmt.Sprintf("%d", devAddr)
			}
			devEuis = append(devEuis, tml.DevEui)
		}
		if err = global.GVA_DB.Delete(&[]terminal.Terminal{}, "dev_eui in ?", devEuis).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = err.Error()
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用终端删除消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
		} else if err = global.GVA_DB.Delete(&[]terminal.TerminalJoinInfo{}, "dev_eui in ?", devEuis).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = err.Error()
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用终端删除消息错误(%s)(%s)", mr.userId, err.Error(), string(data)))
		} else {
			data := fmt.Sprintf("{\"req_opt\":\"delete_terminal\",\"dev_addrs\":[%s]}", devAddrs)
			common.ExcDownlink.Process([]byte(data))
			rsp.RspCode = 0
			rsp.RspDesc = "终端删除成功"
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用终端删除反馈串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), rsp))
		} else {
			mr.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}

// processGetTerminal
func (mr *MqttRoute) processGetTerminal(data []byte) {
	getTmlReq := GetTerminalRequest{}

	if err := json.Unmarshal(data, &getTmlReq); err == nil {
		var tmls []terminal.Terminal
		rsp := GetTerminalResponse{ReqId: getTmlReq.ReqId, ReqOpt: getTmlReq.ReqOpt}
		if len(getTmlReq.ReqBody.DevEuis) == 0 {
			global.GVA_DB.Where("user_id = ?", mr.userId).Find(&tmls)
		} else {
			var devEuis []string
			for _, devEui := range getTmlReq.ReqBody.DevEuis {
				devEuis = append(devEuis, devEui+fmt.Sprintf("%04X", mr.userId))
			}
			global.GVA_DB.Where("dev_eui in ?", devEuis).Where("user_id = ?", mr.userId).Find(&tmls)
		}
		rsp.RspCode = 0
		rsp.RspDesc = "终端查询成功"
		for _, tml := range tmls {
			if tml.SecurityMode == 0 {
				tml.RootKey = ""
			}
			rsp.RspBody = append(rsp.RspBody, WanTerminalResponse{tml.DevEui[:16], tml.DevMode, tml.SecurityMode,
				tml.RootKey, tml.RelatedId, tml.Description})
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用终端查询反馈串行化失败(%s)(%v)", mr.userId, marshalErr.Error(), rsp))
		} else {
			mr.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}

// processPushDownlink
func (mr *MqttRoute) processPushDownlink(data []byte) {
	pushDownReq := PushDownlinkRequest{}

	if err := json.Unmarshal(data, &pushDownReq); err == nil {
		pushDownReq.ReqBody.DevEui = strings.ToUpper(pushDownReq.ReqBody.DevEui)
		if pushDownReq.ReqBody.Port > 255 {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用下行消息错误(端口错误)(%s)", mr.userId, string(data)))
		} else if _, err = hex.DecodeString(pushDownReq.ReqBody.Data); err != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用下行消息错误(数据错误)(%s)", mr.userId, string(data)))
		} else if len(pushDownReq.ReqBody.Data)/2 > 2048 {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用下行数据长度%d错误，不能超过2048(%s)", mr.userId, len(pushDownReq.ReqBody.Data)/2, string(data)))
		} else {
			var tmljoinInfo terminal.TerminalJoinInfo
			if err = global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("dev_eui = ?", pushDownReq.ReqBody.DevEui+fmt.Sprintf("%04X", mr.userId)).First(&tmljoinInfo).Error; err == nil {
				if ((tmljoinInfo.DevType == 0) && (pushDownReq.ReqBody.DelayFlag == 1)) ||
					((tmljoinInfo.DevType == 1) && (tmljoinInfo.DevMode == 0)) {
					tmljoinInfo.DelayData = pushDownReq.ReqBody.Data
					pushDownReq.ReqBody.DelayFlag = 1
					if err = global.GVA_DB.Save(&tmljoinInfo).Error; err != nil {
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用下行消息错误(保存终端信息失败)(%s)(%s)", err.Error(), mr.userId, string(data)))
					}
				}
			} else {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用下行消息错误(查询终端信息失败)(%s)(%s)", err.Error(), mr.userId, string(data)))
			}

			if pushDownReq.ReqBody.QosTtl > 3 {
				pushDownReq.ReqBody.QosTtl = 3
			}
			if pushDownReq.ReqBody.QosPri > 3 {
				pushDownReq.ReqBody.QosPri = 3
			}
			if pushDownReq.ReqBody.ArqNum > 3 {
				pushDownReq.ReqBody.ArqNum = 3
			}
			data := fmt.Sprintf("{\"req_opt\":\"push_downlink\",\"downlink_data_parm\":{\"dev_eui\":\"%s\",\"wakeup_flag\":%t,\"delay_flag\":%t,\"free_slot\":%t,\"loop_back\":%t,\"qos_ttl\":%d,\"qos_pri\":%d,\"arq_num\":%d,\"port\":%d,\"data\":\"%s\",\"user_id\":%d}}",
				pushDownReq.ReqBody.DevEui+fmt.Sprintf("%04X", mr.userId), pushDownReq.ReqBody.WakeupFlag == 1, pushDownReq.ReqBody.DelayFlag == 1,
				pushDownReq.ReqBody.FreeSlot == 1, pushDownReq.ReqBody.LoopBack == 1, pushDownReq.ReqBody.QosTtl,
				pushDownReq.ReqBody.QosPri, pushDownReq.ReqBody.ArqNum, pushDownReq.ReqBody.Port, pushDownReq.ReqBody.Data, mr.userId)
			common.ExcDownlink.Process([]byte(data))
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}

// processPushBroadcast
func (mr *MqttRoute) processPushBroadcast(data []byte) {
	pushBrdReq := PushBroadcastRequest{}

	if err := json.Unmarshal(data, &pushBrdReq); err == nil {
		if pushBrdReq.ReqBody.Port > 255 {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用广播消息错误(端口错误)(%s)", mr.userId, string(data)))
		} else if _, err = hex.DecodeString(pushBrdReq.ReqBody.Data); err != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用广播消息错误(数据错误)(%s)", mr.userId, string(data)))
		} else if len(pushBrdReq.ReqBody.Data)/2 > 2048 {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用广播数据长度%d错误，不能超过2048(%s)", mr.userId, len(pushBrdReq.ReqBody.Data)/2, string(data)))
		} else {
			mgrDownReq := ManagerDownlinkRequest{pushBrdReq.ReqOpt, BroadcastDataParm{GwChan: pushBrdReq.ReqBody.GwChan,
				Slot: pushBrdReq.ReqBody.Slot, Port: pushBrdReq.ReqBody.Port, Data: pushBrdReq.ReqBody.Data, UserId: mr.userId}}
			if len(pushBrdReq.ReqBody.GwId) > 0 {
				var gw gateway.Gateway
				pushBrdReq.ReqBody.GwId = strings.ToUpper(pushBrdReq.ReqBody.GwId)
				if err = global.GVA_DB.Where("gw_id = ?", pushBrdReq.ReqBody.GwId).First(&gw).Error; err != nil {
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用广播消息错误(网关不存在)(%s)", mr.userId, string(data)))
				} else if gw.UserId != mr.userId {
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用广播消息错误(非本用户网关)(%s)", mr.userId, string(data)))
				} else {
					mgrDownReq.Parm.GwIds = []string{pushBrdReq.ReqBody.GwId}
					if mgrDownReqByte, mgrDownReqErr := json.Marshal(mgrDownReq); mgrDownReqErr != nil {
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用广播消息失败，因为%s", mr.userId, mgrDownReqErr.Error()))
					} else {
						common.ExcDownlink.Process(mgrDownReqByte)
					}
				}
			} else {
				if len(mgrDownReq.Parm.GwIds) > 0 {
					var gws []gateway.Gateway
					global.GVA_DB.Where("gw_id in ?", pushBrdReq.ReqBody.GwIds).Find(&gws)
					mgrDownReq.Parm.GwIds = []string{}
					for _, gw := range gws {
						if ((gw.DevType == 1) || (gw.DevMode == 0)) && (gw.UserId == mr.userId) {
							mgrDownReq.Parm.GwIds = append(mgrDownReq.Parm.GwIds, gw.GwId)
						}
					}
					if len(mgrDownReq.Parm.GwIds) == 0 {
						return
					}
				} else {
					var gws []gateway.Gateway
					global.GVA_DB.Where("user_id = ?", mr.userId).Find(&gws)
					mgrDownReq.Parm.GwIds = []string{}
					for _, gw := range gws {
						if gw.DevMode == 0 {
							mgrDownReq.Parm.GwIds = append(mgrDownReq.Parm.GwIds, gw.GwId)
						}
					}
					if len(mgrDownReq.Parm.GwIds) == 0 {
						return
					}
				}
				if mgrDownReqByte, mgrDownReqErr := json.Marshal(mgrDownReq); mgrDownReqErr != nil {
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用广播消息失败，因为%s", mr.userId, mgrDownReqErr.Error()))
				} else {
					common.ExcDownlink.Process(mgrDownReqByte)
				}
			}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)MQTT+网关路由应用消息错误(%s)(%s)", mr.userId, string(data), err.Error()))
	}
}
