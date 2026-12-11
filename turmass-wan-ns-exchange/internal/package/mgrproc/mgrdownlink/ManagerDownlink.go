package mgrdownlink

import (
	"bytes"
	"encoding/hex"
	"encoding/json"
	"log"
	"os"
	"sync"
	"time"
	"turmass-wan-ns-exchange/internal/package/common"
	"turmass-wan-ns-exchange/internal/package/config"
	"turmass-wan-ns-exchange/internal/package/excproc"
	"turmass-wan-ns-exchange/internal/package/gwproc"
	"turmass-wan-ns-exchange/internal/package/memctrl"
	"turmass-wan-ns-exchange/internal/package/security"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	"github.com/sirupsen/logrus"
)

// ManagerDownlink
type ManagerDownlink struct {
	url              string
	userName         string
	password         string
	downlinkTopic    string
	tmlInfoMgr       *memctrl.TerminalInfoManage
	gwInfoMgr        *memctrl.GatewayInfoManage
	excProc          excproc.ExchangeProcessIntf
	gwProcMgr        gwproc.GatewayProcessManageIntf
	restartRWMutex   *sync.RWMutex
	downlinkClientId string
	downlinkClient   mqtt.Client
}

// Init
func (md *ManagerDownlink) Init(cfg *config.Config, tmlInfoMgr *memctrl.TerminalInfoManage, gwInfoMgr *memctrl.GatewayInfoManage, excProc excproc.ExchangeProcessIntf, gwProcMgr gwproc.GatewayProcessManageIntf) error {
	md.url = cfg.FixedCfg.NsMqttUrl
	md.userName = cfg.FixedCfg.MqttUserName
	md.password = cfg.FixedCfg.MqttPassword
	md.downlinkTopic = cfg.FixedCfg.NsDownlinkTopic
	md.tmlInfoMgr = tmlInfoMgr
	md.gwInfoMgr = gwInfoMgr
	md.excProc = excProc
	md.gwProcMgr = gwProcMgr
	md.restartRWMutex = new(sync.RWMutex)

	mqtt.ERROR = log.New(os.Stdout, "[MQTT:ERROR] ", 0)
	mqtt.CRITICAL = log.New(os.Stdout, "[MQTT:CRITICAL] ", 0)
	mqtt.WARN = log.New(os.Stdout, "[MQTT:WARN] ", 0)

	md.downlinkClientId = "turmass-wan-ns-exchange-downlink" + "-" + time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")
	downlinkOpts := mqtt.NewClientOptions()
	downlinkOpts.AddBroker(md.url)
	downlinkOpts.SetClientID(md.downlinkClientId)
	downlinkOpts.SetUsername(md.userName)
	downlinkOpts.SetPassword(md.password)
	downlinkOpts.SetKeepAlive(5 * time.Second)
	downlinkOpts.SetPingTimeout(2 * time.Second)
	downlinkOpts.SetDefaultPublishHandler(md.downlinkRecvFunction)
	downlinkOpts.SetProcessErrorHandler(md.downlinkErrorFunction)
	md.downlinkClient = mqtt.NewClient(downlinkOpts)

	if downlinkToken := md.downlinkClient.Connect(); downlinkToken.Wait() && (downlinkToken.Error() != nil) {
		return downlinkToken.Error()
	} else if downlinkToken = md.downlinkClient.Subscribe(md.downlinkTopic, 0, nil); downlinkToken.Wait() && (downlinkToken.Error() != nil) {
		return downlinkToken.Error()
	} else {
		return nil
	}
}

// Uninit
func (md *ManagerDownlink) Uninit() {
}

// downlinkErrorFunction
func (md *ManagerDownlink) downlinkErrorFunction(client mqtt.Client, oldClientId string) {
	logrus.Errorf("下行连接错误，断开MQTT(%s)", oldClientId)
	client.Disconnect(0)

	md.restartRWMutex.Lock()
	if oldClientId == md.downlinkClientId {
		md.downlinkClientId = "turmass-wan-ns-exchange-downlink" + "-" + time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")
		newDownlinkClientId := md.downlinkClientId
		md.restartRWMutex.Unlock()
		logrus.Errorf("开始启动重连MQTT(%s)", newDownlinkClientId)
		md.restartMqtt(newDownlinkClientId)
	} else {
		md.restartRWMutex.Unlock()
	}
}

// restartMqtt
func (md *ManagerDownlink) restartMqtt(downlinkClientId string) {
	for {
		downlinkOpts := mqtt.NewClientOptions()
		downlinkOpts.AddBroker(md.url)
		downlinkOpts.SetClientID(downlinkClientId)
		downlinkOpts.SetUsername(md.userName)
		downlinkOpts.SetPassword(md.password)
		downlinkOpts.SetKeepAlive(5 * time.Second)
		downlinkOpts.SetPingTimeout(2 * time.Second)
		downlinkOpts.SetDefaultPublishHandler(md.downlinkRecvFunction)
		downlinkOpts.SetProcessErrorHandler(md.downlinkErrorFunction)
		md.downlinkClient = mqtt.NewClient(downlinkOpts)

		if downlinkToken := md.downlinkClient.Connect(); downlinkToken.Wait() && (downlinkToken.Error() != nil) {
			logrus.Errorf("下行重连MQTT失败(%s)(%s)，并再次尝试重连", downlinkClientId, downlinkToken.Error().Error())
		} else if downlinkToken = md.downlinkClient.Subscribe(md.downlinkTopic, 0, nil); downlinkToken.Wait() && (downlinkToken.Error() != nil) {
			logrus.Errorf("下行重连MQTT成功(%s)，但订阅失败(%s)，再次尝试重连，%s\n", downlinkClientId, downlinkToken.Error().Error(), time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05"))
			md.downlinkClient.Disconnect(0)
		} else {
			logrus.Errorf("下行重连MQTT成功(%s)", downlinkClientId)
			break
		}

		time.Sleep(time.Second)
	}
}

// downlinkRecvFunction
func (md *ManagerDownlink) downlinkRecvFunction(client mqtt.Client, msg mqtt.Message) {
	go md.processDownlinkRecv(msg.Payload())
}

// processDownlinkRecv
func (md *ManagerDownlink) processDownlinkRecv(data []byte) {
	req := ManagerDownlinkRequest{}

	if downlinkErr := json.Unmarshal(data, &req); downlinkErr == nil {
		switch req.ReqOpt {
		case "add_terminal":
			md.addTerminal(req.DevEui20s)
		case "delete_terminal":
			md.deleteTerminal(req.DevAddrs)
		case "update_terminal":
			md.updateTerminal(req.DevEui20s)
		case "disassociation_terminal":
			md.disassociationTerminal(req.DevEui20s)
		case "add_gateway":
			md.addGateway(req.GwIds)
		case "delete_gateway":
			md.deleteGateway(req.GwIds)
		case "update_gateway":
			md.updateGateway(req.GwIds)
		case "config_gateway":
			md.configGateway(req.GwIds)
		case "scan_gateway":
			md.scanGateway(req.ScanParm.GwIds, req.ScanParm.ScanMode, req.ScanParm.ScanCnt, req.ScanParm.StartFreq, req.ScanParm.EndFreq)
		case "test_gateway":
			md.testGateway(req.TestParm.GwIds, req.TestParm.TestMode, req.TestParm.TestCnt)
		case "upgrade_gateway":
			md.gwProcMgr.PushData(req.GwId, gwproc.MESSAGE, req.ReqBody)
		case "push_downlink":
			md.pushDownlink(data, req)
		case "push_broadcast":
			md.BroadcastData(req.BroadcastDataParm.GwIds, req.BroadcastDataParm.UserId, req.BroadcastDataParm.Port, req.BroadcastDataParm.Data)
		default:
			logrus.Errorf("管理服务下行消息错误(%s)", string(data))
		}
	} else {
		logrus.Errorf("管理服务下行消息错误(%s)(%s)", downlinkErr.Error(), string(data))
	}
}

// addTerminal
func (md *ManagerDownlink) addTerminal(devEui20s []string) {
	md.tmlInfoMgr.AddTerminalInfos(devEui20s)
}

// deleteTerminal
func (md *ManagerDownlink) deleteTerminal(devAddrs []uint32) {
	md.tmlInfoMgr.DeleteTerminalInfos(devAddrs)
}

// updateTerminal
func (md *ManagerDownlink) updateTerminal(devEui20s []string) {
	md.tmlInfoMgr.UpdateTerminalInfos(devEui20s)
}

// disassociationTerminal
func (md *ManagerDownlink) disassociationTerminal(devEui20s []string) {
	for _, devEui20 := range devEui20s {
		if _, tmlInfo := md.tmlInfoMgr.GetTerminalInfoByDevEui20(devEui20); tmlInfo != nil {
			if len(tmlInfo.JoinInfo.GwId) == 16 {
				if gwInfo := md.gwInfoMgr.GetGatewayInfo(tmlInfo.JoinInfo.GwId); gwInfo != nil {
					loc, _ := time.LoadLocation("Asia/Shanghai")
					brdFreqFlag := (tmlInfo.BasicInfo.DevMode == 1) && (time.Now().In(loc).Sub(tmlInfo.DownlinkAlive).Microseconds() > int64(gwInfo.BasicInfo.FrameLen*common.WAN_RECV_FRAME_NUM))
					md.gwProcMgr.PushData(tmlInfo.JoinInfo.GwId, gwproc.MESSAGE, []byte(md.excProc.EncodeWanDisassociation(tmlInfo, gwInfo.BasicInfo.SlotCfg, brdFreqFlag)))
				}
			}
			md.tmlInfoMgr.UpdateTerminalDisassociationInfo(devEui20)
		}
	}
}

// addGateway
func (md *ManagerDownlink) addGateway(gwIds []string) {
	addGwIds, addDevTypes, addUserIds := md.gwInfoMgr.AddGatewayInfos(gwIds)
	md.gwProcMgr.AddGatewayProcess(addGwIds, addDevTypes, addUserIds)
	md.configGateway(gwIds)
}

// deleteGateway
func (md *ManagerDownlink) deleteGateway(gwIds []string) {
	md.gwInfoMgr.DeleteGatewayInfos(gwIds)
	md.gwProcMgr.DeleteGatewayProcess(gwIds)
}

// updateGateway
func (md *ManagerDownlink) updateGateway(gwIds []string) {
	addGwIds, addDevTypes, addUserIds := md.gwInfoMgr.UpdateGatewayInfos(gwIds)
	md.gwProcMgr.AddGatewayProcess(addGwIds, addDevTypes, addUserIds)
	md.configGateway(gwIds)
}

// configGateway
func (md *ManagerDownlink) configGateway(gwIds []string) {
	for _, gwId := range gwIds {
		if gwInfo := md.gwInfoMgr.GetGatewayInfo(gwId); gwInfo != nil {
			md.gwProcMgr.PushData(gwId, gwproc.MESSAGE, []byte(md.excProc.EncodeWanConfig(gwInfo)))
			time.Sleep(100 * time.Millisecond)
			md.gwProcMgr.PushData(gwId, gwproc.MESSAGE, []byte(md.excProc.EncodeWanBroadcastSlot(gwInfo)))
		} else {
			logrus.Tracef("获取网关信息失败(%s)", gwId)
		}
	}
}

// scanGateway
func (md *ManagerDownlink) scanGateway(gwIds []string, scanMode, scanCnt, startFreq, endFreq uint) {
	md.gwProcMgr.PushScan(gwIds, scanMode, scanCnt, startFreq, endFreq)
}

// testGateway
func (md *ManagerDownlink) testGateway(gwIds []string, testMode, testCnt uint8) {
	md.gwInfoMgr.UpdateGatewayTestMode(gwIds, testMode)
	md.gwProcMgr.PushTestMode(gwIds, testMode, testCnt)
}

// pushDownlink
func (md *ManagerDownlink) pushDownlink(data []byte, req ManagerDownlinkRequest) {
	if len(req.DownlinkDataParm.DevEui20) > 0 {
		if _, tml := md.tmlInfoMgr.GetTerminalInfoByDevEui20(req.DownlinkDataParm.DevEui20); tml == nil {
			logrus.Errorf("下行消息错误，因为DevEui错误(%s)", string(data))

			return
		} else {
			if tml.BasicInfo.AddrMode == 1 {
				req.DownlinkDataParm.DevAddr = tml.BasicInfo.NwkAddr + (tml.BasicInfo.NwkId << 16)
			} else {
				req.DownlinkDataParm.DevAddr = ((tml.BasicInfo.NwkId & 0xFF) << 16) + tml.BasicInfo.NwkAddr
			}
		}
	}

	md.DownlinkData(req.DownlinkDataParm.DevAddr, req.DownlinkDataParm.WakeupFlag, req.DownlinkDataParm.DelayFlag,
		req.DownlinkDataParm.FreeSlot, req.DownlinkDataParm.LoopBack, req.DownlinkDataParm.QosTtl,
		req.DownlinkDataParm.QosPri, req.DownlinkDataParm.ArqNum, req.DownlinkDataParm.Port, req.DownlinkDataParm.Data)
}

// DownlinkData
func (md *ManagerDownlink) DownlinkData(devAddr uint32, wakeupFlag, delayFlag, freeSlot, loopBack bool, qosTtl, qosPri, arqNum, port uint8, data string) {
	if dataByte, dataErr := hex.DecodeString(data); (len(dataByte) > 0) && (dataErr == nil) {
		var tmlInfo *common.TerminalInfo
		if delayFlag {
			md.tmlInfoMgr.UpdateTerminalDelayData(devAddr, qosTtl, qosPri, arqNum, port, data, dataByte)
		} else if tmlInfo = md.tmlInfoMgr.AddTerminalDownlinkData(devAddr, qosTtl, qosPri, arqNum, uint8(port), data); (tmlInfo != nil) && (tmlInfo.JoinInfo.DownLen > 0) {
			if gwInfo := md.gwInfoMgr.GetGatewayInfo(tmlInfo.JoinInfo.GwId); gwInfo != nil {
				macDatas := []string{}
				mic := [2]byte{}
				loc, _ := time.LoadLocation("Asia/Shanghai")
				brdFreqFlag := (tmlInfo.BasicInfo.DevMode == 1) && (time.Now().In(loc).Sub(tmlInfo.DownlinkAlive).Microseconds() > int64(gwInfo.BasicInfo.FrameLen*common.WAN_RECV_FRAME_NUM))
				if (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC)) || (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC_TEA)) ||
					(tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC_AES)) {
					mic = security.CreateMic(dataByte, tmlInfo.AesNwkSkey, 0x01, uint16(tmlInfo.BasicInfo.NwkAddr), uint8(tmlInfo.DownlinkCnt+1))
				}
				if (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_TEA)) || (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC_TEA)) {
					security.TeaEncrypt(dataByte, tmlInfo.TeaNwkSkey[:])
					macDatas = md.excProc.EncodeWanData(tmlInfo, gwInfo.BasicInfo.SlotCfg, arqNum > 0, loopBack, qosTtl, qosPri, 0, 0, uint8(tmlInfo.DownlinkCnt+1), port, dataByte, mic, brdFreqFlag)
				} else if (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_AES)) || (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC_AES)) {
					cipher, _ := security.AesEncrypt(tmlInfo.AesNwkSkey, 0x01, [4]byte{byte(tmlInfo.BasicInfo.NwkAddr & 0xFF), byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF), 0x00, 0x00}, [2]byte{byte(tmlInfo.DownlinkCnt + 1), 0x00}, dataByte)
					macDatas = md.excProc.EncodeWanData(tmlInfo, gwInfo.BasicInfo.SlotCfg, arqNum > 0, loopBack, qosTtl, qosPri, 0, 0, uint8(tmlInfo.DownlinkCnt+1), port, cipher, mic, brdFreqFlag)
				} else {
					macDatas = md.excProc.EncodeWanData(tmlInfo, gwInfo.BasicInfo.SlotCfg, arqNum > 0, loopBack, qosTtl, qosPri, 0, 0, uint8(tmlInfo.DownlinkCnt+1), port, dataByte, mic, brdFreqFlag)
				}

				if len(macDatas) > 0 {
					first := true
					ackRsp := false
					for arqIndex := uint8(0); arqIndex < arqNum+1; arqIndex++ {
						for _, macData := range macDatas {
							if first {
								first = false
							} else {
								time.Sleep(time.Microsecond*time.Duration(gwInfo.BasicInfo.FrameLen) + time.Duration(common.WAN_DELAY_TIME))
							}
							if arqIndex > 0 {
								ackRsp = md.tmlInfoMgr.CheckTerminalAck(devAddr, tmlInfo.DownlinkCnt)
							}
							if ackRsp {
								break
							} else {
								md.gwProcMgr.PushData(tmlInfo.JoinInfo.GwId, gwproc.MESSAGE, []byte(macData))
							}
						}
						if ackRsp {
							break
						}
						num := uint(7)
						for ; num > 1; num-- {
							if gwInfo.BasicInfo.FrameLen*num <= 1000000 {
								break
							}
						}
						if bytes.Equal(gwInfo.BasicInfo.SlotCfg, []byte{0x10, 0x11}) {
							time.Sleep(time.Microsecond*time.Duration(gwInfo.BasicInfo.FrameLen*(num+4)) + time.Duration(common.WAN_DELAY_TIME))
						} else {
							time.Sleep(time.Microsecond*time.Duration(gwInfo.BasicInfo.FrameLen*num) + time.Duration(common.WAN_DELAY_TIME))
						}
					}
				}
			}
		} else {
			logrus.Tracef("下行数据失败(终端未入网)(%s)", data)
		}
	} else if dataErr != nil {
		logrus.Tracef("下行数据错误(%s)(%s)", dataErr.Error(), data)
	} else {
		logrus.Tracef("下行数据为空")
	}
}

// BroadcastData
func (md *ManagerDownlink) BroadcastData(gwIds []string, userId uint, port uint8, data string) {
	if dataByte, dataErr := hex.DecodeString(data); (len(dataByte) > 0) && (dataErr == nil) {
		if len(gwIds) > 0 {
			for _, gwId := range gwIds {
				if gwInfo := md.gwInfoMgr.GetGatewayInfo(gwId); gwInfo != nil {
					md.gwProcMgr.PushWanBroadcast(gwId, dataByte)
					md.gwInfoMgr.AddGatewayBroadcastData(gwId, port, data)
				} else {
					logrus.Errorf("广播数据失败，因为获取网关信息失败(%s)", gwId)
				}
			}
		} else {
			gwInfos := md.gwInfoMgr.GetAllGatewayInfo()
			for _, gwInfo := range gwInfos {
				md.gwProcMgr.PushWanBroadcast(gwInfo.BasicInfo.GwId, dataByte)
				md.gwInfoMgr.AddGatewayBroadcastData(gwInfo.BasicInfo.GwId, port, data)
			}
		}
	} else if dataErr != nil {
		logrus.Errorf("广播数据错误(%s)(%s)", dataErr.Error(), data)
	} else {
		logrus.Errorf("广播数据为空")
	}
}

// ManagerDownlinkRequest
type ManagerDownlinkRequest struct {
	ReqOpt           string   `json:"req_opt"` // 请求操作，“add_terminal”，“update_terminal”，“delete_terminal”，“disassociation_terminal”，“add_gateway”，“update_gateway”，“delete_gateway”，“config_gateway”，“disassociation_gateway”，“test_gateway”，“push_downlink”，“push_broadcast”
	DevEui20s        []string `json:"dev_euis"`
	DevAddrs         []uint32 `json:"dev_addrs"`
	GwIds            []string `json:"gw_ids"`
	DownlinkDataParm struct {
		DevEui20   string `json:"dev_eui"`
		DevAddr    uint32 `json:"dev_addr"`
		WakeupFlag bool   `json:"wakeup_flag"`
		DelayFlag  bool   `json:"delay_flag"`
		FreeSlot   bool   `json:"free_slot"`
		LoopBack   bool   `json:"loop_back"`
		QosTtl     uint8  `json:"qos_ttl"`
		QosPri     uint8  `json:"qos_pri"`
		ArqNum     uint8  `json:"arq_num"`
		Port       uint8  `json:"port"`
		Data       string `json:"data"`
		UserId     uint   `json:"user_id"`
	} `json:"downlink_data_parm"`
	BroadcastDataParm struct {
		GwIds  []string `json:"gw_ids"`
		Slot   uint8    `json:"slot"`
		Port   uint8    `json:"port"`
		Data   string   `json:"data"`
		UserId uint     `json:"user_id"`
	} `json:"broadcast_data_parm"`
	TestParm struct {
		GwIds    []string `json:"gw_ids"`
		TestMode uint8    `json:"test_mode"`
		TestCnt  uint8    `json:"test_cnt"`
	} `json:"test_parm"`
	ScanParm struct {
		GwIds     []string `json:"gw_ids"`
		ScanMode  uint     `json:"scan_mode"`
		ScanCnt   uint     `json:"scan_cnt"`
		StartFreq uint     `json:"start_freq"`
		EndFreq   uint     `json:"end_freq"`
	} `json:"scan_parm"`
	GwId    string `json:"gw_id"`    // upgrade_gateway
	ReqBody []byte `json:"req_body"` // upgrade_gateway
}
