package gwproc

import (
	"sync"
	"time"
	"turmass-wan-ns-exchange/internal/package/common"
	"turmass-wan-ns-exchange/internal/package/config"
	"turmass-wan-ns-exchange/internal/package/excproc"
	"turmass-wan-ns-exchange/internal/package/memctrl"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgruplink"
	"turmass-wan-ns-exchange/internal/package/security"

	"github.com/sirupsen/logrus"
)

var restartChanNum int
var restartChan chan string

// GatewayProcessManage
type GatewayProcessManage struct {
	url              string
	userName         string
	password         string
	mgrUplink        mgruplink.ManagerUplinkIntf
	tmlInfoMgr       *memctrl.TerminalInfoManage
	gwInfoMgr        *memctrl.GatewayInfoManage
	excProc          excproc.ExchangeProcessIntf
	gwProcMap        map[string]*GatewayProcess
	gwProcMapRWMutex *sync.RWMutex
}

// Init
func (gpm *GatewayProcessManage) Init(cfg *config.Config, mgrUplink mgruplink.ManagerUplinkIntf, tmlInfoMgr *memctrl.TerminalInfoManage, gwInfoMgr *memctrl.GatewayInfoManage, excProc excproc.ExchangeProcessIntf) error {
	var err error = nil
	var initGwIds []string
	var initDevTypes []uint8
	var initUserIds []uint

	gpm.url = cfg.FixedCfg.GatewayMqttUrl
	gpm.userName = cfg.FixedCfg.MqttUserName
	gpm.password = cfg.FixedCfg.MqttPassword
	gpm.mgrUplink = mgrUplink
	gpm.tmlInfoMgr = tmlInfoMgr
	gpm.gwInfoMgr = gwInfoMgr
	gpm.excProc = excProc
	gpm.gwProcMap = make(map[string]*GatewayProcess)
	gpm.gwProcMapRWMutex = new(sync.RWMutex)
	restartChanNum = 1000
	restartChan = make(chan string, restartChanNum)

	go gpm.procUplinkAckInfo()
	go gpm.procRestartGatewayProcess()
	if initGwIds, initDevTypes, initUserIds, _, err = gwInfoMgr.SynDb(); err == nil {
		gpm.AddGatewayProcess(initGwIds, initDevTypes, initUserIds)
		go func() {
			for {
				time.Sleep(time.Duration(cfg.FixedCfg.SynDbInterval) * time.Minute)

				if addGwIds, addDevTypes, addUserIds, delGwIds, synErr := gwInfoMgr.SynDb(); synErr != nil {
					logrus.Error(synErr)
				} else {
					if len(addGwIds) > 0 {
						gpm.AddGatewayProcess(addGwIds, addDevTypes, addUserIds)
					}
					if len(delGwIds) > 0 {
						gpm.DeleteGatewayProcess(delGwIds)
					}
				}
			}
		}()
	}

	return err
}

// Uninit
func (gpm *GatewayProcessManage) Uninit() {
}

// AddGatewayProcess
func (gpm *GatewayProcessManage) AddGatewayProcess(gwIds []string, devTypes []uint8, userIds []uint) {
	gpm.gwProcMapRWMutex.Lock()
	defer gpm.gwProcMapRWMutex.Unlock()

	for index, gwId := range gwIds {
		var gwProc GatewayProcess

		if gpm.gwProcMap[gwId] != nil {
			gpm.gwProcMap[gwId].Uninit()
			delete(gpm.gwProcMap, gwId)
			logrus.Errorf("成功删除网关消息处理单元(%s)", gwId)
		}

		if initErr := gwProc.Init(gpm.url, gpm.userName, gpm.password, gpm.mgrUplink, gpm.tmlInfoMgr, gpm.gwInfoMgr, gpm.excProc, gwId, devTypes[index], userIds[index]); initErr != nil {
			logrus.Errorf("网关消息处理单元(%s)初始化失败(%s)", gwId, initErr.Error())
		} else {
			gpm.gwProcMap[gwId] = &gwProc
			logrus.Errorf("成功添加网关消息处理单元(%s)", gwId)
		}
	}
}

// DeleteGatewayProcess
func (gpm *GatewayProcessManage) DeleteGatewayProcess(gwIds []string) {
	gpm.gwProcMapRWMutex.Lock()
	defer gpm.gwProcMapRWMutex.Unlock()

	for _, gwId := range gwIds {
		if gpm.gwProcMap[gwId] != nil {
			gpm.gwProcMap[gwId].Uninit()
			delete(gpm.gwProcMap, gwId)
			logrus.Errorf("成功删除网关消息处理单元(%s)", gwId)
		}
	}
}

// PushWanBroadcast
func (gpm *GatewayProcessManage) PushWanBroadcast(gwId string, data []byte) {
	gpm.gwProcMapRWMutex.RLock()
	defer gpm.gwProcMapRWMutex.RUnlock()

	if gpm.gwProcMap[gwId] != nil {
		if gwInfo := gpm.gwInfoMgr.GetGatewayInfo(gwId); gwInfo != nil {
			gpm.gwProcMap[gwId].PushData(MESSAGE, []byte(gpm.excProc.EncodeWanBroadcastData(gwInfo, data)))
		}
	}
}

// PushScan
func (gpm *GatewayProcessManage) PushScan(gwIds []string, scanMode, scanCnt, startFreq, endFreq uint) {
	gpm.gwProcMapRWMutex.RLock()
	defer gpm.gwProcMapRWMutex.RUnlock()

	for _, gwId := range gwIds {
		if gpm.gwProcMap[gwId] != nil {
			gpm.gwProcMap[gwId].pushScan(scanMode, scanCnt, startFreq, endFreq)
		}
	}
}

// PushTestMode
func (gpm *GatewayProcessManage) PushTestMode(gwIds []string, testMode, testCnt uint8) {
	gpm.gwProcMapRWMutex.RLock()
	defer gpm.gwProcMapRWMutex.RUnlock()

	for _, gwId := range gwIds {
		if gpm.gwProcMap[gwId] != nil {
			if gwInfo := gpm.gwInfoMgr.GetGatewayInfo(gwId); gwInfo != nil {
				oldTestMode, _ := gpm.gwProcMap[gwId].getTestMode()
				gpm.gwProcMap[gwId].setTestMode(testMode, testCnt)
				if (testMode == 2) || ((oldTestMode == 2) && (testMode == 0)) {
					gpm.gwProcMap[gwId].PushData(MESSAGE, []byte(gpm.excProc.EncodeWanConfig(gwInfo)))
					time.Sleep(100 * time.Millisecond)
				}
				gpm.gwProcMap[gwId].PushData(MESSAGE, []byte(gpm.excProc.EncodeWanBroadcastSlot(gwInfo)))
			}
		}
	}
}

// PushData
func (gpm *GatewayProcessManage) PushData(gwId string, procType gatewayProcessType, data []byte) {
	gpm.gwProcMapRWMutex.RLock()
	defer gpm.gwProcMapRWMutex.RUnlock()

	if gpm.gwProcMap[gwId] != nil {
		gpm.gwProcMap[gwId].PushData(procType, data)
	}
}

// TestWanJoin
func (gpm *GatewayProcessManage) TestWanJoin(gwId string, macPayload []byte, rateIdx uint8) {
	gpm.gwProcMapRWMutex.RLock()
	defer gpm.gwProcMapRWMutex.RUnlock()

	if gpm.gwProcMap[gwId] != nil {
		gpm.gwProcMap[gwId].processWanJoinRequest(0, macPayload, 0, rateIdx, -43, 25)
	}
}

// TestWanUplink
func (gpm *GatewayProcessManage) TestWanUplink(gwId string, ackFlag bool, macPayload []byte, rateIdx uint8) {
	gpm.gwProcMapRWMutex.RLock()
	defer gpm.gwProcMapRWMutex.RUnlock()

	if gpm.gwProcMap[gwId] != nil {
		macHeader := excproc.WanMacHeader{Part3: excproc.WanMacHeaderPart3{AddrMode: uint8(excproc.ADDR_LONG), SecurityMode: uint8(excproc.MAC_SECURITY_NONE)}}
		if ackFlag {
			macHeader.Part1.FrameType = uint8(excproc.CONFIRM_DATA)
		} else {
			macHeader.Part1.FrameType = uint8(excproc.UNCONFIRM_DATA)
		}
		gpm.gwProcMap[gwId].processWanData(&macHeader, macPayload, 0, rateIdx, -54, 18, 1534)
	}
}

// TestAlive
func (gpm *GatewayProcessManage) TestWanAlive(gwId string) {
	gpm.gwInfoMgr.UpdateGatewayAlive(memctrl.StandardAliveGateway{GwId: gwId, Ver: "mqtt_spi_v1.0.0", Uptime: 1789638228}, `{"alive":{"ver":"mqtt_spi_v1.0.0","uptime":1789638228,"net":"eth0","power":1,"rfstatus":"11111111","lon":"114.005377","lat":"30.004928","status":8237,"system":{"uptime_s":114096,"ram_total_bytes":501231616,"ram_used_bytes":156876800,"ram_used_percent":31.298265111832052,"disk_total_bytes":1008201728,"disk_used_bytes":17797120,"disk_used_percent":1.7652340306244745,"load_avg":[0.5517578125,0.375,0.25537109375]},"tk8710_gw":{"running":true,"uptime_s":86712}}}`)
}

// TestScanResult
func (gpm *GatewayProcessManage) TestScanResult(gwId, scanResult string) {
	gpm.gwInfoMgr.UpdateGatewayScanResult(gwId, scanResult)
}

// procUplinkAckInfo
func (gpm *GatewayProcessManage) procUplinkAckInfo() {
	for {
		ackInfo := <-common.UplinkAckInfoChan

		go func() {
			if gwInfo := gpm.gwInfoMgr.GetGatewayInfo(ackInfo.GwId); gwInfo != nil {
				if tmlInfo := gpm.tmlInfoMgr.GetTerminalInfoByDevAddr(ackInfo.SrcAddr); tmlInfo != nil {
					if (tmlInfo.JoinInfo.RateIdx != ackInfo.RateIdx) || (tmlInfo.JoinInfo.GwId != ackInfo.GwId) {
						tmlInfo.JoinInfo.RateIdx = ackInfo.RateIdx
						tmlInfo.JoinInfo.UpSlotIdx = ackInfo.UpSlotIdx
						tmlInfo.JoinInfo.GwId = ackInfo.GwId
						if ackInfo.RateIdx == 0 {
							if gwInfo.BasicInfo.RateMode1 < 7 {
								tmlInfo.JoinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen1 + excproc.WAN_HEADER_LEN + excproc.WAN_LOW_PACKET_LEN - 1) / excproc.WAN_LOW_PACKET_LEN * excproc.WAN_LOW_PACKET_LEN
							} else {
								tmlInfo.JoinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen1 + excproc.WAN_HEADER_LEN + excproc.WAN_HIGH_PACKET_LEN - 1) / excproc.WAN_HIGH_PACKET_LEN * excproc.WAN_HIGH_PACKET_LEN
							}
						} else if ackInfo.RateIdx == 1 {
							if gwInfo.BasicInfo.RateMode2 < 7 {
								tmlInfo.JoinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen2 + excproc.WAN_HEADER_LEN + excproc.WAN_LOW_PACKET_LEN - 1) / excproc.WAN_LOW_PACKET_LEN * excproc.WAN_LOW_PACKET_LEN
							} else {
								tmlInfo.JoinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen2 + excproc.WAN_HEADER_LEN + excproc.WAN_HIGH_PACKET_LEN - 1) / excproc.WAN_HIGH_PACKET_LEN * excproc.WAN_HIGH_PACKET_LEN
							}
						} else if ackInfo.RateIdx == 2 {
							if gwInfo.BasicInfo.RateMode3 < 7 {
								tmlInfo.JoinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen3 + excproc.WAN_HEADER_LEN + excproc.WAN_LOW_PACKET_LEN - 1) / excproc.WAN_LOW_PACKET_LEN * excproc.WAN_LOW_PACKET_LEN
							} else {
								tmlInfo.JoinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen3 + excproc.WAN_HEADER_LEN + excproc.WAN_HIGH_PACKET_LEN - 1) / excproc.WAN_HIGH_PACKET_LEN * excproc.WAN_HIGH_PACKET_LEN
							}
						} else {
							if gwInfo.BasicInfo.RateMode4 < 7 {
								tmlInfo.JoinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen4 + excproc.WAN_HEADER_LEN + excproc.WAN_LOW_PACKET_LEN - 1) / excproc.WAN_LOW_PACKET_LEN * excproc.WAN_LOW_PACKET_LEN
							} else {
								tmlInfo.JoinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen4 + excproc.WAN_HEADER_LEN + excproc.WAN_HIGH_PACKET_LEN - 1) / excproc.WAN_HIGH_PACKET_LEN * excproc.WAN_HIGH_PACKET_LEN
							}
						}
						gpm.tmlInfoMgr.UpdateTerminalJoinInfo(&tmlInfo.JoinInfo, tmlInfo.TeaNwkSkey, tmlInfo.AesNwkSkey, false)
					}

					if (len(tmlInfo.DelayData) > 0) && gpm.tmlInfoMgr.CleanTerminalDelayData(ackInfo.SrcAddr) {
						mic := [2]byte{}
						ackFlag := uint8(1)
						if !ackInfo.AckFlag {
							ackFlag = 0
							ackInfo.FrameCnt = uint8(tmlInfo.DownlinkCnt + 1)
						}
						if (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC)) || (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC_TEA)) ||
							(tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC_AES)) {
							mic = security.CreateMic(tmlInfo.DelayData, tmlInfo.AesNwkSkey, 0x01, uint16(tmlInfo.BasicInfo.NwkAddr), ackInfo.FrameCnt)
						}
						if (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_TEA)) || (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC_TEA)) {
							security.TeaEncrypt(tmlInfo.DelayData, tmlInfo.TeaNwkSkey[:])
						} else if (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_AES)) || (tmlInfo.BasicInfo.SecurityMode == uint8(excproc.MAC_MIC_AES)) {
							tmlInfo.DelayData, _ = security.AesEncrypt(tmlInfo.AesNwkSkey, 0x01, [4]byte{byte(tmlInfo.BasicInfo.NwkAddr & 0xFF), byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF), 0x00, 0x00}, [2]byte{ackInfo.FrameCnt, 0x00}, tmlInfo.DelayData)
						}
						macDatas := gpm.excProc.EncodeWanData(tmlInfo, gwInfo.BasicInfo.SlotCfg, tmlInfo.ArqNum > 0, false, tmlInfo.QosTtl, tmlInfo.QosPri, ackFlag, ackInfo.AckValue, ackInfo.FrameCnt, tmlInfo.DelayPort, tmlInfo.DelayData, mic, false)
						if len(macDatas) > 0 {
							first := true
							ackRsp := false
							for arqIndex := uint8(0); arqIndex < tmlInfo.ArqNum+1; arqIndex++ {
								for _, macData := range macDatas {
									if first {
										first = false
									} else {
										time.Sleep(time.Microsecond*time.Duration(gwInfo.BasicInfo.FrameLen) + time.Duration(common.WAN_DELAY_TIME))
									}
									if arqIndex > 0 {
										ackRsp = gpm.tmlInfoMgr.CheckTerminalAck(ackInfo.SrcAddr, tmlInfo.DownlinkCnt+1)
									}
									if ackRsp {
										break
									} else {
										gpm.PushData(ackInfo.GwId, MESSAGE, []byte(macData))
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
								time.Sleep(time.Microsecond*time.Duration(gwInfo.BasicInfo.FrameLen*num) + time.Duration(common.WAN_DELAY_TIME))
							}
						} else {
							gpm.PushData(ackInfo.GwId, MESSAGE, []byte(gpm.excProc.EncodeWanAck(tmlInfo, gwInfo.BasicInfo.SlotCfg, ackInfo.AckValue, ackInfo.FrameCnt)))
						}
					} else if ackInfo.AckFlag {
						gpm.PushData(ackInfo.GwId, MESSAGE, []byte(gpm.excProc.EncodeWanAck(tmlInfo, gwInfo.BasicInfo.SlotCfg, ackInfo.AckValue, ackInfo.FrameCnt)))
					}
				}
			}
		}()
	}
}

// procRestartGatewayProcess
func (gpm *GatewayProcessManage) procRestartGatewayProcess() {
	for {
		gwId := <-restartChan

		time.Sleep(time.Millisecond)
		gpm.gwProcMapRWMutex.Lock()
		if gpm.gwProcMap[gwId] != nil {
			devType := gpm.gwProcMap[gwId].devType
			userId := gpm.gwProcMap[gwId].userId
			gpm.gwProcMap[gwId].Uninit()
			delete(gpm.gwProcMap, gwId)

			gwProc := GatewayProcess{}
			if initErr := gwProc.Init(gpm.url, gpm.userName, gpm.password, gpm.mgrUplink, gpm.tmlInfoMgr, gpm.gwInfoMgr, gpm.excProc, gwId, devType, userId); initErr != nil {
				logrus.Errorf("网关消息处理单元(%s)初始化失败(%s)", gwId, initErr.Error())
			} else {
				gpm.gwProcMap[gwId] = &gwProc
			}
		}
		gpm.gwProcMapRWMutex.Unlock()
	}
}

// restartGatewayProcess
func restartGatewayProcess(gwId string) {
	if len(restartChan) >= restartChanNum {
		logrus.Errorf("重启网关消息处理单元的缓存已积压超过%d个，现丢弃", restartChanNum)
	} else {
		restartChan <- gwId
	}
}
