package gwproc

import (
	"bytes"
	"encoding/base64"
	"encoding/binary"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"strings"
	"sync"
	"time"
	"turmass-wan-ns-exchange/internal/package/common"
	"turmass-wan-ns-exchange/internal/package/excproc"
	"turmass-wan-ns-exchange/internal/package/memctrl"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgruplink"
	"turmass-wan-ns-exchange/internal/package/security"
	"unicode/utf8"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	"github.com/sirupsen/logrus"
)

// GatewayProcess
type GatewayProcess struct {
	url                string
	userName           string
	password           string
	mgrUplink          mgruplink.ManagerUplinkIntf
	tmlInfoMgr         *memctrl.TerminalInfoManage
	gwInfoMgr          *memctrl.GatewayInfoManage
	excProc            excproc.ExchangeProcessIntf
	gwId               string
	devType            uint8
	userId             uint
	sendChanNum        int
	sendChan           chan gatewayProcessMessage
	runFlag            bool
	restartRWMutex     *sync.RWMutex
	downlinkClientId   string
	downlinkClient     mqtt.Client
	uplinkClientId     string
	uplinkClient       mqtt.Client
	testMode           uint8
	testCnt            uint8
	lossRateMap        map[string]*lossRate
	lossRateMapRWMutex *sync.RWMutex
}

// Init
func (gp *GatewayProcess) Init(url, userName, password string, mgrUplink mgruplink.ManagerUplinkIntf, tmlInfoMgr *memctrl.TerminalInfoManage, gwInfoMgr *memctrl.GatewayInfoManage, excProc excproc.ExchangeProcessIntf, gwId string, devType uint8, userId uint) error {
	var err error = nil
	gp.url = url
	gp.userName = userName
	gp.password = password
	gp.mgrUplink = mgrUplink
	gp.tmlInfoMgr = tmlInfoMgr
	gp.gwInfoMgr = gwInfoMgr
	gp.excProc = excProc
	gp.gwId = gwId
	gp.devType = devType
	gp.userId = userId
	gp.sendChanNum = 1000
	gp.sendChan = make(chan gatewayProcessMessage, gp.sendChanNum)
	gp.runFlag = true
	gp.restartRWMutex = new(sync.RWMutex)
	gp.lossRateMap = make(map[string]*lossRate)
	gp.lossRateMapRWMutex = new(sync.RWMutex)

	if gwInfo := gp.gwInfoMgr.GetGatewayInfo(gp.gwId); gwInfo != nil {
		gp.testMode = gwInfo.SlotUseInfo.TestMode
		if gp.testMode == 1 {
			gp.testCnt = 0xFF
		} else if gp.testMode == 2 {
			gp.testCnt = 0xFE
		} else {
			gp.testCnt = 0
		}

		go gp.downlinkRun()
		go gp.uplinkRun()
		go gp.periodBroadcast()
	} else {
		err = fmt.Errorf("网关信息查询失败")
	}

	return err
}

// Uninit
func (gp *GatewayProcess) Uninit() {
	gp.runFlag = false
	gp.sendChan <- gatewayProcessMessage{RELEASE, nil}
	if gp.uplinkClient != nil {
		gp.uplinkClient.Disconnect(0)
	}
	if gp.downlinkClient != nil {
		gp.downlinkClient.Disconnect(0)
	}
}

// PushData
func (gp *GatewayProcess) PushData(procType gatewayProcessType, data []byte) {
	if len(gp.sendChan) >= gp.sendChanNum {
		logrus.Errorf("网关消息处理单元(%s)下行数据已积压超过%d个，现重启", gp.gwId, gp.sendChanNum)
		restartGatewayProcess(gp.gwId)
	} else if len(data) > 0 {
		gp.sendChan <- gatewayProcessMessage{procType, data}
	}
}

// pushScan
func (gp *GatewayProcess) pushScan(scanMode, scanCnt, startFreq, endFreq uint) {
	scanModeStr := "500k"
	if scanMode == 0 {
		scanModeStr = "62.5k"
	} else if scanMode == 1 {
		scanModeStr = "125k"
	} else if scanMode == 2 {
		scanModeStr = "250k"
	}
	gp.PushData(MESSAGE, []byte(fmt.Sprintf("{\"request_id\":\"%s-%d\",\"set\":{\"scan\":{\"start_freq_hz\":%d,\"end_freq_hz\":%d,\"mode\":\"%s\"}}}",
		gp.gwId, scanCnt, startFreq, endFreq, scanModeStr)))
}

// setTestMode
func (gp *GatewayProcess) setTestMode(testMode, testCnt uint8) {
	gp.lossRateMapRWMutex.Lock()
	defer gp.lossRateMapRWMutex.Unlock()

	gp.testMode = testMode
	gp.testCnt = testCnt
	gp.lossRateMap = make(map[string]*lossRate)
}

// getTestMode
func (gp *GatewayProcess) getTestMode() (byte, byte) {
	gp.lossRateMapRWMutex.RLock()
	defer gp.lossRateMapRWMutex.RUnlock()

	return gp.testMode, gp.testCnt
}

// downlinkRun
func (gp *GatewayProcess) downlinkRun() {
	gp.downlinkClientId = fmt.Sprintf("turmass-wan-ns-gateway-%s-downlink-%s", gp.gwId, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05"))
	downlinkOpts := mqtt.NewClientOptions()
	downlinkOpts.AddBroker(gp.url)
	downlinkOpts.SetClientID(gp.downlinkClientId)
	downlinkOpts.SetUsername(gp.userName)
	downlinkOpts.SetPassword(gp.password)
	downlinkOpts.SetKeepAlive(5 * time.Second)
	downlinkOpts.SetPingTimeout(2 * time.Second)
	downlinkOpts.SetProcessErrorHandler(gp.downlinkErrorFunction)
	gp.downlinkClient = mqtt.NewClient(downlinkOpts)
	if downlinkToken := gp.downlinkClient.Connect(); downlinkToken.Wait() && (downlinkToken.Error() != nil) {
		gp.downlinkErrorFunction(gp.downlinkClient, gp.downlinkClientId)
	} else {
		logrus.Infof("网关消息处理单元(%s)下行连接%s成功", gp.gwId, gp.url)
	}

	for gp.runFlag {
		msg := <-gp.sendChan
		switch msg.procType {
		case MANAGE:
			go func() {
				if pubToken := gp.downlinkClient.Publish(fmt.Sprintf("tkg%s/mgr/down", gp.gwId), 0, false, msg.data); pubToken.Wait() && (pubToken.Error()) != nil {
					logrus.Errorf("网关消息处理单元(%s)下行发布网关管理失败(%s)(%s)(%s)", gp.gwId, gp.url, pubToken.Error().Error(), string(msg.data))
				} else {
					logrus.Tracef("向网关发送下行管理(%s)(%s)", gp.gwId, string(msg.data))
				}
			}()
		case MESSAGE:
			go func() {
				if pubToken := gp.downlinkClient.Publish(fmt.Sprintf("tkg%s/msg/down", gp.gwId), 0, false, msg.data); pubToken.Wait() && (pubToken.Error()) != nil {
					logrus.Errorf("网关消息处理单元(%s)下行发布网关消息失败(%s)(%s)(%s)", gp.gwId, gp.url, pubToken.Error().Error(), string(msg.data))
				} else {
					logrus.Tracef("向网关发送下行消息(%s)(%s)", gp.gwId, string(msg.data))
				}
			}()
		case RELEASE:
			return
		}
	}
}

// downlinkErrorFunction
func (gp *GatewayProcess) downlinkErrorFunction(client mqtt.Client, oldClientId string) {
	if gp.runFlag {
		gp.restartRWMutex.Lock()
		if oldClientId == gp.downlinkClientId {
			gp.runFlag = false
			gp.restartRWMutex.Unlock()
			restartGatewayProcess(gp.gwId)
		} else {
			gp.restartRWMutex.Unlock()
		}
	}
}

// periodBroadcast
func (gp *GatewayProcess) periodBroadcast() {
	for gp.runFlag {
		time.Sleep(time.Minute)

		if gwInfo := gp.gwInfoMgr.GetGatewayInfo(gp.gwId); gwInfo != nil {
			gp.PushData(MESSAGE, []byte(gp.excProc.EncodeWanBroadcastSlot(gwInfo)))
		}

	}
}

// uplinkRun
func (gp *GatewayProcess) uplinkRun() {
	gp.uplinkClientId = fmt.Sprintf("turmass-wan-ns-gateway-%s-uplink-%s", gp.gwId, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05"))
	uplinkOpts := mqtt.NewClientOptions()
	uplinkOpts.AddBroker(gp.url)
	uplinkOpts.SetClientID(gp.uplinkClientId)
	uplinkOpts.SetUsername(gp.userName)
	uplinkOpts.SetPassword(gp.password)
	uplinkOpts.SetKeepAlive(5 * time.Second)
	uplinkOpts.SetPingTimeout(2 * time.Second)
	uplinkOpts.SetDefaultPublishHandler(gp.uplinkRecvFunction)
	uplinkOpts.SetProcessErrorHandler(gp.uplinkErrorFunction)
	gp.uplinkClient = mqtt.NewClient(uplinkOpts)
	if uplinkToken := gp.uplinkClient.Connect(); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
		gp.uplinkErrorFunction(gp.uplinkClient, gp.uplinkClientId)
	} else if uplinkToken = gp.uplinkClient.Subscribe(fmt.Sprintf("tkg%s/mgr/up", gp.gwId), 0, nil); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
		gp.uplinkErrorFunction(gp.uplinkClient, gp.uplinkClientId)
	} else if uplinkToken = gp.uplinkClient.Subscribe(fmt.Sprintf("tkg%s/msg/up", gp.gwId), 0, nil); uplinkToken.Wait() && (uplinkToken.Error() != nil) {
		gp.uplinkErrorFunction(gp.uplinkClient, gp.uplinkClientId)
	} else {
		logrus.Infof("网关消息处理单元(%s)上行连接%s成功", gp.gwId, gp.url)
	}
}

// uplinkErrorFunction
func (gp *GatewayProcess) uplinkErrorFunction(client mqtt.Client, oldClientId string) {
	if gp.runFlag {
		gp.restartRWMutex.Lock()
		if oldClientId == gp.uplinkClientId {
			gp.runFlag = false
			gp.restartRWMutex.Unlock()
			restartGatewayProcess(gp.gwId)
		} else {
			gp.restartRWMutex.Unlock()
		}
	}
}

// uplinkRecvFunction
func (gp *GatewayProcess) uplinkRecvFunction(client mqtt.Client, msg mqtt.Message) {
	go gp.processUplinkRecv(msg.Payload())
}

// processUplinkRecv
func (gp *GatewayProcess) processUplinkRecv(data []byte) {
	uplinkReq := GatewayUplinkRequest{}
	uplinkReqs := []GatewayUplink{}

	if uplinkErr := json.Unmarshal(data, &uplinkReq); uplinkErr == nil {
		if len(uplinkReq.Msg) > 0 {
			logrus.Tracef("接收到网关上行消息(%s)(%s)", gp.gwId, string(data))
			gp.processWanMac(uplinkReq.Tdd, uplinkReq.Rate, uplinkReq.Rssi, uplinkReq.Snr, uplinkReq.FreqOffset, uplinkReq.Msg)
		} else if uplinkReq.Get.Config {
			if gwInfo := gp.gwInfoMgr.GetGatewayInfo(gp.gwId); gwInfo != nil {
				logrus.Tracef("接收到网关上行管理(%s)(%s)", gp.gwId, string(data))
				gp.PushData(MESSAGE, []byte(gp.excProc.EncodeWanConfig(gwInfo)))
				time.Sleep(100 * time.Millisecond)
				gp.PushData(MESSAGE, []byte(gp.excProc.EncodeWanBroadcastSlot(gwInfo)))
			} else {
				logrus.Errorf("获取网关信息失败(%s)", gp.gwId)
			}
		} else if uplinkReq.Status == "online" {
			logrus.Tracef("接收到网关上线(%s)(%s)", gp.gwId, string(data))
			if gwInfo := gp.gwInfoMgr.GetGatewayInfo(gp.gwId); gwInfo != nil {
				gp.PushData(MESSAGE, []byte(gp.excProc.EncodeWanBroadcastSlot(gwInfo)))
			}
		} else if len(uplinkReq.Alive.Ver) > 0 {
			logrus.Tracef("接收到网关保活消息(%s)(%s)", gp.gwId, string(data))
			if !utf8.ValidString(string(data)) {
				data = bytes.ToValidUTF8(data, []byte("?"))
			}
			gp.gwInfoMgr.UpdateGatewayAlive(memctrl.StandardAliveGateway{GwId: gp.gwId, Ver: uplinkReq.Alive.Ver, Uptime: uplinkReq.Alive.Uptime}, strings.ReplaceAll(string(data), "\uFFFD", "?"))
		} else if len(uplinkReq.ScanResult.ReqId) > 0 {
			logrus.Tracef("接收到扫频结果(%s)(%s)", uplinkReq.ScanResult.ReqId, string(data))
			if !utf8.ValidString(string(data)) {
				data = bytes.ToValidUTF8(data, []byte("?"))
			}
			gp.gwInfoMgr.UpdateGatewayScanResult(strings.Split(uplinkReq.ScanResult.ReqId, "-")[0], strings.ReplaceAll(string(data), "\uFFFD", "?"))
			gp.PushData(MESSAGE, []byte(fmt.Sprintf("{\"scan_result_ack\":{\"request_id\":\"%s\"}}", uplinkReq.ScanResult.ReqId)))
		}
	} else if uplinkErr = json.Unmarshal(data, &uplinkReqs); uplinkErr == nil {
		for _, uplinkReq := range uplinkReqs {
			logrus.Tracef("接收到网关上行消息(%s)(%s)", gp.gwId, string(data))
			gp.processWanMac(uplinkReq.Tdd, uplinkReq.Rate, uplinkReq.Rssi, uplinkReq.Snr, uplinkReq.FreqOffset, uplinkReq.Msg)
		}
	} else {
		logrus.Errorf("网关上行消息错误(%s)(%s)", gp.gwId, string(data))
	}
}

// processWanMac
func (gp *GatewayProcess) processWanMac(tdd, rate uint8, rssi, snr, freqOffset int, msg string) {
	if macByte, baseErr := base64.StdEncoding.DecodeString(msg); baseErr != nil {
		logrus.Errorf("MAC报文base64解码失败(%s)(%s)", baseErr.Error(), msg)
	} else if len(macByte) < 3 {
		logrus.Errorf("MAC报文长度错误(%s)", strings.ToUpper(hex.EncodeToString(macByte)))
	} else {
		macHeader := gp.excProc.DecodeWanMacHeader(macByte)

		if macHeader.Part1.DevType != uint8(excproc.MAC_TERMINAL) {
			logrus.Debugf("设备类型错误(%d)(%s)", macHeader.Part1.DevType, strings.ToUpper(hex.EncodeToString(macByte)))
		} else if macHeader.Part2.HopCnt > macHeader.Part2.HopLimit {
			logrus.Debugf("跳数错误(%d:%d)(%s)", macHeader.Part2.HopCnt, macHeader.Part2.HopLimit, strings.ToUpper(hex.EncodeToString(macByte)))
		} else if macHeader.Part3.SecurityMode > uint8(excproc.MAC_MIC_AES) {
			logrus.Debugf("安全模式错误(%d)(%s)", macHeader.Part3.SecurityMode, strings.ToUpper(hex.EncodeToString(macByte)))
		} else {
			switch excproc.FrameType(macHeader.Part1.FrameType) {
			case excproc.JOIN_REQUEST:
				gp.processWanJoinRequest(macHeader.Part1.Version, macByte[3:], uint8(tdd), uint8(rate), rssi, snr)
			case excproc.DISASSOCIATION:
				gp.processWanDisassociation(macByte[3:])
			case excproc.CONFIRM_DATA, excproc.UNCONFIRM_DATA, excproc.LOOPBACK_REQUEST, excproc.LOOPBACK_RESPONSE:
				gp.processWanData(macHeader, macByte[3:], uint8(tdd), uint8(rate), rssi, snr, freqOffset)
			default:
				logrus.Debugf("MAC帧类型错误(%d)(%s)", macHeader.Part1.FrameType, strings.ToUpper(hex.EncodeToString(macByte)))
			}
		}
	}
}

// processWanJoinRequest
func (gp *GatewayProcess) processWanJoinRequest(version uint8, macPayload []byte, tddIdx, rateIdx uint8, rssi, snr int) {
	if len(macPayload) >= 12 {
		devEui16 := ""
		devEui20 := ""
		joinPayload := gp.excProc.DecodeWanJoinPayload(macPayload)

		for i := 0; i < 8; i++ {
			devEui16 += fmt.Sprintf("%02X", joinPayload.DeviceEui[7-i])
		}
		devEui20 += devEui16 + fmt.Sprintf("%04X", gp.userId)
		if _, tmlInfo := gp.tmlInfoMgr.GetTerminalInfoByDevEui20(devEui20); tmlInfo != nil {
			if (tmlInfo.BasicInfo.RelatedId == "") || (tmlInfo.BasicInfo.RelatedId == gp.gwId) {
				if gwInfo := gp.gwInfoMgr.UpdateGatewayJoinCnt(gp.gwId); (gwInfo != nil) && (tmlInfo.BasicInfo.UserId == gwInfo.BasicInfo.UserId) {
					tddIdx = uint8(gwInfo.JoinCnt%uint(gwInfo.BasicInfo.TddNum)) + 1
					joinNonce := (((uint32(joinPayload.DeviceNonce[0])<<16 | uint32(joinPayload.DeviceNonce[1])<<24) + tmlInfo.BasicInfo.NwkAddr) >> 3) % (256 * 256 * 256)
					joinNonceByte := [3]byte{byte(joinNonce & 0xFF), byte((joinNonce >> 8) & 0xFF), byte((joinNonce >> 16) & 0xFF)}
					nwkIdByte := [2]byte{byte((tmlInfo.BasicInfo.NwkId) >> 8 & 0xFF), 0x00}
					teaNwkSkey := security.CreateTeaNwkSkey(tmlInfo.BasicInfo.RootKey, joinNonceByte, nwkIdByte, joinPayload.DeviceNonce)
					aesNwkSkey := security.CreateAesNwkSkey(tmlInfo.BasicInfo.RootKey, joinNonceByte, nwkIdByte, joinPayload.DeviceNonce)
					joinAccept := gp.excProc.EncodeWanJoinAccept(tmlInfo, gwInfo, version, tddIdx, rateIdx, joinNonce)
					joinInfo := common.TerminalJoinInfo{
						DevEui20:  devEui20,
						DevType:   tmlInfo.BasicInfo.DevType,
						DevMode:   tmlInfo.BasicInfo.DevMode,
						JoinType:  joinPayload.Capacity.JoinType,
						DevNonce:  uint16(joinPayload.DeviceNonce[0]) | uint16(joinPayload.DeviceNonce[1])<<8,
						JoinNonce: joinNonce,
						RateIdx:   rateIdx,
						UpSlotIdx: tddIdx,
						GwId:      gp.gwId,
						Rssi:      rssi,
						Snr:       snr,
						JoinVer:   version,
						UserId:    tmlInfo.BasicInfo.UserId,
					}

					pktLen := uint16(excproc.WAN_LOW_PACKET_LEN)
					if rateIdx == 7 {
						pktLen = excproc.WAN_HIGH_PACKET_LEN
					}
					if (gwInfo.BasicInfo.RateNum >= 1) && (rateIdx == gwInfo.BasicInfo.RateMode1) {
						joinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen1 + excproc.WAN_HEADER_LEN + pktLen - 1) / pktLen * pktLen
					} else if (gwInfo.BasicInfo.RateNum >= 2) && (rateIdx == gwInfo.BasicInfo.RateMode2) {
						joinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen2 + excproc.WAN_HEADER_LEN + pktLen - 1) / pktLen * pktLen
					} else if (gwInfo.BasicInfo.RateNum >= 3) && (rateIdx == gwInfo.BasicInfo.RateMode3) {
						joinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen3 + excproc.WAN_HEADER_LEN + pktLen - 1) / pktLen * pktLen
					} else if (gwInfo.BasicInfo.RateNum >= 4) && (rateIdx == gwInfo.BasicInfo.RateMode4) {
						joinInfo.DownLen = (gwInfo.BasicInfo.DownlinkLen4 + excproc.WAN_HEADER_LEN + pktLen - 1) / pktLen * pktLen
					} else {
						logrus.Tracef("入网失败，因为速率序号错误(%s:%d)", gp.gwId, rateIdx)

						return
					}
					gp.PushData(MESSAGE, []byte(joinAccept))
					gp.tmlInfoMgr.UpdateTerminalJoinInfo(&joinInfo, teaNwkSkey, aesNwkSkey, true)
					gp.lossRateMapRWMutex.Lock()
					if gp.lossRateMap[devEui20] != nil {
						gp.lossRateMap[devEui20].rssis = []int{}
						gp.lossRateMap[devEui20].snrs = []int{}
					}
					gp.lossRateMapRWMutex.Unlock()
				}
			} else {
				logrus.Tracef("入网失败，因为非指定网关%s(%s)", tmlInfo.BasicInfo.RelatedId, gp.gwId)
			}
		}
	} else {
		logrus.Errorf("MAC入网请求Payload长度错误(%s)", strings.ToUpper(hex.EncodeToString(macPayload)))
	}
}

// processWanDisassociation
func (gp *GatewayProcess) processWanDisassociation(macPayload []byte) {
	if len(macPayload) >= 9 {
		devEui20 := ""
		disassociationPayload := gp.excProc.DecodeWanDisassociationPayload(macPayload)

		for i := 0; i < 8; i++ {
			devEui20 += fmt.Sprintf("%02X", disassociationPayload.DeviceEui[7-i])
		}
		devEui20 += fmt.Sprintf("%04X", gp.userId)
		if _, tmlInfo := gp.tmlInfoMgr.GetTerminalInfoByDevEui20(devEui20); tmlInfo != nil {
			gp.tmlInfoMgr.UpdateTerminalDisassociationInfo(devEui20)
		}
	} else {
		logrus.Errorf("MAC离网请求Payload长度错误(%s)", strings.ToUpper(hex.EncodeToString(macPayload)))
	}
}

// processWanData
func (gp *GatewayProcess) processWanData(macHeader *excproc.WanMacHeader, macPayload []byte, tddIdx, rateIdx uint8, rssi, snr, freqOffset int) {
	if ((excproc.AddrMode(macHeader.Part3.AddrMode) == excproc.ADDR_SHORT) && (len(macPayload) >= 8)) ||
		((excproc.AddrMode(macHeader.Part3.AddrMode) == excproc.ADDR_LONG) && (len(macPayload) >= 9)) {
		if dataPayload, dataPayloadErr := gp.excProc.DecodeWanDataPayload(macPayload, excproc.AddrMode(macHeader.Part3.AddrMode), excproc.SecurityMode(macHeader.Part3.SecurityMode), excproc.PowerCtrl(macHeader.Part3.PowerCtrl)); dataPayloadErr == nil {
			if gwInfo := gp.gwInfoMgr.GetGatewayInfo(gp.gwId); gwInfo != nil {
				if tmlInfo := gp.tmlInfoMgr.GetTerminalInfoByDevAddr(dataPayload.FrameHeader.SrcAddr); tmlInfo != nil {
					if len(tmlInfo.JoinInfo.GwId) == 16 {
						if (tmlInfo.BasicInfo.UserId == gwInfo.BasicInfo.UserId) &&
							((tmlInfo.BasicInfo.RelatedId == "") || (tmlInfo.BasicInfo.RelatedId == gp.gwId)) {
							if len(dataPayload.Payload) > 0 {
								lossRateStr := ""
								if (gp.testMode > 0) && (len(dataPayload.Payload) >= 23) {
									gp.lossRateMapRWMutex.Lock()
									sendNum := uint(binary.BigEndian.Uint32(dataPayload.Payload[4:8]))
									if sendNum > 0 {
										rssiSum := 0
										snrSum := 0
										if gp.lossRateMap[tmlInfo.BasicInfo.DevEui20] == nil {
											gp.lossRateMap[tmlInfo.BasicInfo.DevEui20] = &lossRate{tmlInfo.UplinkCnt, []int{rssi}, []int{snr}}
										} else {
											gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].rssis = append(gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].rssis, rssi)
											gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].snrs = append(gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].snrs, snr)
										}
										for _, rssi := range gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].rssis {
											rssiSum += rssi
										}
										for _, snr := range gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].snrs {
											snrSum += snr
										}
										recvNum := tmlInfo.UplinkCnt - gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].startCnt + 1
										if recvNum > sendNum {
											recvNum = sendNum
											gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].startCnt = tmlInfo.UplinkCnt - recvNum + 1
										}
										if (gp.testMode == 2) && (len(dataPayload.Payload) >= 27) && (sendNum > 1) &&
											(uint(binary.BigEndian.Uint32(dataPayload.Payload[23:27])) < sendNum) {
											ack := uint(binary.BigEndian.Uint32(dataPayload.Payload[23:27]))
											lossRateStr = fmt.Sprintf("%.2f%%/%.2f%%/%.1f/%.1f,uplink:%d/uplink_loss:%d/downlink_loss:%d", float64(sendNum-recvNum)*100/float64(sendNum),
												float64(sendNum-1-ack)*100/float64(sendNum-1),
												float64(rssiSum)/float64(len(gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].rssis)),
												float64(snrSum)/float64(len(gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].snrs)),
												sendNum, sendNum-recvNum, sendNum-1-ack)
										} else {
											lossRateStr = fmt.Sprintf("%.2f%%/%.1f/%.1f,uplink:%d/loss:%d", float64(sendNum-recvNum)*100/float64(sendNum),
												float64(rssiSum)/float64(len(gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].rssis)),
												float64(snrSum)/float64(len(gp.lossRateMap[tmlInfo.BasicInfo.DevEui20].snrs)),
												sendNum, sendNum-recvNum)
										}
									}
									gp.lossRateMapRWMutex.Unlock()
								}
								loc, _ := time.LoadLocation("Asia/Shanghai")
								gp.tmlInfoMgr.AddWanTerminalUplinkData(macHeader, dataPayload, freqOffset, memctrl.RouteInfo{gp.gwId, tddIdx, rateIdx, rssi, snr, time.Now().In(loc)}, lossRateStr)
							}
							if dataPayload.FrameHeader.FrameCtrl.Ack == 1 {
								gp.tmlInfoMgr.UpdateTerminalAck(dataPayload.FrameHeader.SrcAddr)
							}
						}
					} else {
						logrus.Tracef("上行数据失败，因为终端(%08X)未入网", dataPayload.FrameHeader.SrcAddr)
						gp.PushData(MESSAGE, []byte(gp.excProc.EncodeWanDisassociationWithNwkAddr(gwInfo.BasicInfo.SlotCfg, 255, rateIdx, macPayload[:4])))
					}
				} else {
					logrus.Tracef("上行数据失败，因为终端(%08X)未注册", dataPayload.FrameHeader.SrcAddr)
					gp.PushData(MESSAGE, []byte(gp.excProc.EncodeWanDisassociationWithNwkAddr(gwInfo.BasicInfo.SlotCfg, 255, rateIdx, macPayload[:4])))
				}
			}
		} else {
			logrus.Errorf("MAC数据报文Payload解析错误，因为%s", dataPayloadErr.Error())
		}
	} else {
		logrus.Errorf("MAC数据报文Payload长度错误(%s)", strings.ToUpper(hex.EncodeToString(macPayload)))
	}
}

// gatewayProcessMessage
type gatewayProcessMessage struct {
	procType gatewayProcessType
	data     []byte
}

type GatewayUplinkRequest struct {
	Chan       uint8  `json:"chan"`        // 网关通道，取值范围0~3
	Slot       uint8  `json:"slot"`        // 时隙号
	Tdd        uint8  `json:"tdd"`         // TDD序号，取值范围0~255
	Rate       uint8  `json:"rate"`        // 速率序号，取值范围0~3
	Rssi       int    `json:"rssi"`        // RSSI，信号质量
	Snr        int    `json:"snr"`         // 信噪比
	FreqOffset int    `json:"freq_offset"` // 频偏
	Msg        string `json:"msg"`         // 消息
	Status     string `json:"status"`      // 网关状态，online或offline
	Get        struct {
		RfCfg  bool `json:"rf_cfg"` // 获取RF配置
		Config bool `json:"config"` // 获取配置
	} `json:"get"`
	Alive struct {
		Num     uint8  `json:"num"` // 通道数量
		McuVer  string `json:"mcu_ver"`
		Tur1Ver string `json:"tur1_ver"`
		Tur2Ver string `json:"tur2_ver"`
		Rf1     string `json:"rf1"`
		Rf2     string `json:"rf2"`
		Ver     string `json:"ver"`
		Uptime  uint   `json:"uptime"`
	} `json:"alive"`
	ScanResult struct {
		ReqId string `json:"request_id"`
	} `json:"scan_result"`
	Upgrade struct {
		Data string `json:"data"`
	} `json:"upgrade"`
}

type GatewayMessageRequest struct {
	Chan uint8  `json:"chan"` // 网关通道，取值范围0~3
	Slot uint8  `json:"slot"` // 时隙号
	Rssi int    `json:"rssi"` // RSSI，信号质量
	Snr  int    `json:"snr"`  // 信噪比
	Msg  string `json:"msg"`  // 消息
}

type GatewayUplink struct {
	Tdd        uint8  `json:"tdd"`         // TDD序号，取值范围0~255
	Rate       uint8  `json:"rate"`        // 速率序号，取值范围0~3
	Rssi       int    `json:"rssi"`        // RSSI，信号质量
	Snr        int    `json:"snr"`         // 信噪比
	FreqOffset int    `json:"freq_offset"` // 频偏
	Msg        string `json:"msg"`         // 消息
}

// lossRate
type lossRate struct {
	startCnt uint
	rssis    []int
	snrs     []int
}

// ManagerUpgradeGateway
type ManagerUpgradeGateway struct {
	UserId uint                  `json:"user_id"`
	Req    UpgradeGatewayRequest `json:"req"`
}

// UpgradeGatewayRequest
type UpgradeGatewayRequest struct {
	ReqOpt  string `json:"req_opt"`  // 请求操作，固定填充“upgrade_gateway”
	ReqBody []byte `json:"req_body"` // 请求体
}
