package memctrl

import (
	"bytes"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"strings"
	"sync"
	"time"
	"turmass-wan-ns-exchange/internal/package/common"
	"turmass-wan-ns-exchange/internal/package/config"
	"turmass-wan-ns-exchange/internal/package/excproc"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgruplink"
	"turmass-wan-ns-exchange/internal/package/security"

	"github.com/sirupsen/logrus"
)

// 终端信息管理器
type TerminalInfoManage struct {
	dbCtrl                DbControlIntf
	mgrUplink             mgruplink.ManagerUplinkIntf
	tmlInfoMap            map[uint32]*common.TerminalInfo
	tmlInfoMapRWMutex     *sync.RWMutex
	pushUplinkReqId       uint
	mergeUplinkFlag       bool
	mergeUplinkMap        map[uint32]*UplinkChanParameter
	mergeUplinkMapRWMutex *sync.RWMutex
	mergeTimeout          int
	uplinkFlag            bool
	uplinkChanNum         int
	uplinkChan            chan *UplinkChanParameter
	downlinkFlag          bool
	downlinkChanNum       int
	downlinkChan          chan *DownlinkChanParameter
}

// 初始化
func (tim *TerminalInfoManage) Init(cfg *config.Config, dbCtrl DbControlIntf, mgrUplink mgruplink.ManagerUplinkIntf) error {
	var err error = nil
	tim.dbCtrl = dbCtrl
	tim.mgrUplink = mgrUplink
	tim.tmlInfoMap = make(map[uint32]*common.TerminalInfo)
	tim.tmlInfoMapRWMutex = new(sync.RWMutex)
	tim.pushUplinkReqId = 1
	tim.mergeUplinkFlag = true
	tim.mergeUplinkMap = make(map[uint32]*UplinkChanParameter)
	tim.mergeUplinkMapRWMutex = new(sync.RWMutex)
	tim.mergeTimeout = cfg.FixedCfg.MergeTimeout
	tim.uplinkFlag = true
	tim.uplinkChanNum = 1000
	tim.uplinkChan = make(chan *UplinkChanParameter, tim.uplinkChanNum)
	tim.downlinkFlag = true
	tim.downlinkChanNum = 1000
	tim.downlinkChan = make(chan *DownlinkChanParameter, tim.downlinkChanNum)

	if err = tim.SynDb(); err == nil {
		tim.initDelayData()
		go func() {
			for {
				time.Sleep(time.Duration(cfg.FixedCfg.SynDbInterval) * time.Minute)

				if synErr := tim.SynDb(); synErr != nil {
					logrus.Error(synErr)
				}
			}
		}()

		go tim.mergeUplinkData()
		go tim.delayAddUplinkData()
		go tim.delayAddDownlinkData()
	}

	return err
}

// 反初始化
func (tim *TerminalInfoManage) Uninit() {
	tim.mergeUplinkFlag = false
	tim.uplinkFlag = false
	tim.downlinkFlag = false
}

// 添加多个终端信息
func (tim *TerminalInfoManage) AddTerminalInfos(devEui20s []string) {
	if tmlInfoMap, tmlInfoErr := tim.dbCtrl.GetTerminalInfos(devEui20s); tmlInfoErr == nil {
		tim.tmlInfoMapRWMutex.Lock()
		for _, tmlInfo := range tmlInfoMap {
			var devAddr uint32

			if tmlInfo.BasicInfo.AddrMode == 1 {
				devAddr = tmlInfo.BasicInfo.NwkAddr + (tmlInfo.BasicInfo.NwkId << 16)
			} else {
				devAddr = ((tmlInfo.BasicInfo.NwkId & 0xFF) << 16) + tmlInfo.BasicInfo.NwkAddr
			}
			tim.tmlInfoMap[devAddr] = tmlInfo
		}
		tim.tmlInfoMapRWMutex.Unlock()
	} else {
		logrus.Errorf("添加终端信息失败(%s)(%#v)", tmlInfoErr.Error(), devEui20s)
	}
}

// 删除终端信息
func (tim *TerminalInfoManage) DeleteTerminalInfos(devAddrs []uint32) []common.TerminalJoinInfo {
	tim.tmlInfoMapRWMutex.Lock()
	defer tim.tmlInfoMapRWMutex.Unlock()
	joinInfos := []common.TerminalJoinInfo{}

	for _, devAddr := range devAddrs {
		if tim.tmlInfoMap[devAddr] != nil {
			joinInfos = append(joinInfos, tim.tmlInfoMap[devAddr].JoinInfo)
			delete(tim.tmlInfoMap, devAddr)
		}
	}

	return joinInfos
}

// 更新终端信息
func (tim *TerminalInfoManage) UpdateTerminalInfos(devEui20s []string) {
	if tmlInfoMap, tmlInfoErr := tim.dbCtrl.GetTerminalInfos(devEui20s); tmlInfoErr == nil {
		tim.tmlInfoMapRWMutex.Lock()
		for _, tmlInfo := range tmlInfoMap {
			var devAddr uint32

			if tmlInfo.BasicInfo.AddrMode == 1 {
				devAddr = tmlInfo.BasicInfo.NwkAddr + (tmlInfo.BasicInfo.NwkId << 16)
			} else {
				devAddr = ((tmlInfo.BasicInfo.NwkId & 0xFF) << 16) + tmlInfo.BasicInfo.NwkAddr
			}
			if tim.tmlInfoMap[devAddr] != nil {
				tim.tmlInfoMap[devAddr].BasicInfo = tmlInfo.BasicInfo
				tim.tmlInfoMap[devAddr].JoinInfo = tmlInfo.JoinInfo
			} else {
				tim.tmlInfoMap[devAddr] = tmlInfo
			}
		}
		tim.tmlInfoMapRWMutex.Unlock()
	} else {
		logrus.Errorf("更新终端信息失败(%s)(%#v)", tmlInfoErr.Error(), devEui20s)
	}
}

// 更新终端入网信息
func (tim *TerminalInfoManage) UpdateTerminalJoinInfo(joinInfo *common.TerminalJoinInfo, teaNwkSkey, aesNwkSkey [16]byte, resetUplinkCheck bool) {
	tim.tmlInfoMapRWMutex.Lock()
	defer tim.tmlInfoMapRWMutex.Unlock()
	loc, _ := time.LoadLocation("Asia/Shanghai")

	for devAddr, _ := range tim.tmlInfoMap {
		if tim.tmlInfoMap[devAddr].BasicInfo.DevEui20 == joinInfo.DevEui20 {
			tim.tmlInfoMap[devAddr].JoinInfo = *joinInfo
			tim.tmlInfoMap[devAddr].TeaNwkSkey = teaNwkSkey
			tim.tmlInfoMap[devAddr].AesNwkSkey = aesNwkSkey
			if resetUplinkCheck {
				tim.tmlInfoMap[devAddr].UplinkFrameCntCheck = 0xFF
				tim.tmlInfoMap[devAddr].UplinkPayloadCheck = []byte{}
				tim.tmlInfoMap[devAddr].UplinkTimeCheck = time.Now().In(loc)
			}
			tim.tmlInfoMap[devAddr].DownlinkAlive = time.Time{}
			tim.tmlInfoMap[devAddr].DownlinkTime = time.Now().In(loc).Add(-24 * time.Hour)
			tim.dbCtrl.UpdateTerminalJoinInfo(joinInfo)
			break
		}
	}
}

// 更新终端离网信息
func (tim *TerminalInfoManage) UpdateTerminalDisassociationInfo(devEui20 string) {
	tim.tmlInfoMapRWMutex.Lock()
	defer tim.tmlInfoMapRWMutex.Unlock()

	for devAddr, _ := range tim.tmlInfoMap {
		if tim.tmlInfoMap[devAddr].BasicInfo.DevEui20 == devEui20 {
			tim.tmlInfoMap[devAddr].JoinInfo.DownLen = 0
			tim.dbCtrl.UpdateTerminalDisassociationInfo(devEui20)
			break
		}
	}
}

// 添加WAN终端上行数据
func (tim *TerminalInfoManage) AddWanTerminalUplinkData(macHeader *excproc.WanMacHeader, dataPayload *excproc.WanDataPayload, freqOffset int, routeInfo RouteInfo, lossRate string) {
	var tmlInfo *common.TerminalInfo
	srcAddr := dataPayload.FrameHeader.SrcAddr

	tim.tmlInfoMapRWMutex.RLock()
	tmlInfo = tim.tmlInfoMap[srcAddr]
	tim.tmlInfoMapRWMutex.RUnlock()
	if tmlInfo != nil {
		if len(tmlInfo.JoinInfo.GwId) == 16 {
			loc, _ := time.LoadLocation("Asia/Shanghai")
			now := time.Now().In(loc)

			if (dataPayload.FrameHeader.FrameCnt == tmlInfo.UplinkFrameCnt) &&
				(dataPayload.FrameHeader.FrameCnt == tmlInfo.UplinkFrameCntCheck) {
				mergeFlag := false
				tim.mergeUplinkMapRWMutex.Lock()
				if tim.mergeUplinkMap[srcAddr] != nil {
					tim.mergeUplinkMap[srcAddr].data.RouteInfos = append(tim.mergeUplinkMap[srcAddr].data.RouteInfos, routeInfo)
					mergeFlag = true
				}
				tim.mergeUplinkMapRWMutex.Unlock()
				if mergeFlag {
					return
				}
			}

			tim.tmlInfoMapRWMutex.Lock()
			if tim.tmlInfoMap[srcAddr] != nil {
				if dataPayload.FrameHeader.FrameCnt != tim.tmlInfoMap[srcAddr].UplinkFrameCnt {
					tim.tmlInfoMap[srcAddr].UplinkFrameCnt = dataPayload.FrameHeader.FrameCnt
					tim.tmlInfoMap[srcAddr].UplinkSubPkts = []common.UplinkSubPkt{}
				}
				if dataPayload.FrameHeader.SubPkt.Idx == 1 {
					tim.tmlInfoMap[srcAddr].UplinkPort = dataPayload.Port
					tim.tmlInfoMap[srcAddr].UplinkLen = dataPayload.PayloadLen
				}
				if dataPayload.FrameHeader.SubPkt.Num > 1 {
					find := false
					for idx, _ := range tim.tmlInfoMap[srcAddr].UplinkSubPkts {
						if tim.tmlInfoMap[srcAddr].UplinkSubPkts[idx].Idx == dataPayload.FrameHeader.SubPkt.Idx {
							tim.tmlInfoMap[srcAddr].UplinkSubPkts[idx].Payload = dataPayload.Payload
							find = true
							break
						}
					}
					if !find {
						tim.tmlInfoMap[srcAddr].UplinkSubPkts = append(tim.tmlInfoMap[srcAddr].UplinkSubPkts, common.UplinkSubPkt{dataPayload.FrameHeader.SubPkt.Idx, dataPayload.Payload})
					}
				}
				tim.tmlInfoMap[srcAddr].DownlinkAlive = now
			}
			tim.tmlInfoMapRWMutex.Unlock()

			if (dataPayload.FrameHeader.SubPkt.Idx == dataPayload.FrameHeader.SubPkt.Num) ||
				(uint8(len(tmlInfo.UplinkSubPkts)) == dataPayload.FrameHeader.SubPkt.Num) {
				finish := false
				idxFlags := []bool{}
				payload := []byte{}
				if dataPayload.FrameHeader.SubPkt.Num == 1 {
					finish = true
					payload = dataPayload.Payload
				} else {
					for idx := uint8(1); idx <= dataPayload.FrameHeader.SubPkt.Num; idx++ {
						idxFlags = append(idxFlags, false)
						for _, uplinkSubPkt := range tmlInfo.UplinkSubPkts {
							if uplinkSubPkt.Idx == idx {
								idxFlags[idx-1] = true
								payload = append(payload, uplinkSubPkt.Payload...)
								break
							}
						}
					}

					finish = true
					for _, idxFlag := range idxFlags {
						finish = (finish && idxFlag)
					}
				}

				if finish {
					mic := [2]byte{}
					securityMode := excproc.SecurityMode(macHeader.Part3.SecurityMode)
					payloadLen := uint16(len(payload))
					if (payloadLen < tmlInfo.UplinkLen) ||
						(((securityMode == excproc.MAC_MIC) || (securityMode == excproc.MAC_MIC_TEA) ||
							(securityMode == excproc.MAC_MIC_AES)) && (payloadLen < tmlInfo.UplinkLen+2)) {
						logrus.Debugf("上行数据长度错误(%s，%d:%d，%d，%s)", tmlInfo.BasicInfo.DevEui20[:16],
							payloadLen, tmlInfo.UplinkLen, securityMode, strings.ToUpper(hex.EncodeToString(payload)))
					} else {
						if (securityMode == excproc.MAC_MIC) || (securityMode == excproc.MAC_MIC_TEA) || (securityMode == excproc.MAC_MIC_AES) {
							mic = [2]byte{payload[tmlInfo.UplinkLen], payload[tmlInfo.UplinkLen+1]}
						}
						payload = payload[:tmlInfo.UplinkLen]
						if (securityMode == excproc.MAC_TEA) || (securityMode == excproc.MAC_MIC_TEA) {
							security.TeaDecrypt(payload, tmlInfo.TeaNwkSkey[:])
						} else if (securityMode == excproc.MAC_AES) || (securityMode == excproc.MAC_MIC_AES) {
							plain, _ := security.AesDecrypt(tmlInfo.AesNwkSkey, 0,
								[4]byte{byte(tmlInfo.BasicInfo.NwkAddr & 0xFF), byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF), 0x00, 0x00},
								[2]byte{tmlInfo.UplinkFrameCnt, 0x00}, payload)
							payload = plain
						}
						tim.tmlInfoMapRWMutex.Lock()
						if tim.tmlInfoMap[srcAddr] == nil {
							tim.tmlInfoMapRWMutex.Unlock()
							return
						}
						duration := now.Sub(tim.tmlInfoMap[srcAddr].UplinkTimeCheck).Seconds()
						if (tim.tmlInfoMap[srcAddr].UplinkFrameCntCheck != dataPayload.FrameHeader.FrameCnt) ||
							(duration > 60) || !bytes.Equal(tim.tmlInfoMap[srcAddr].UplinkPayloadCheck, payload) {
							if ((securityMode != excproc.MAC_MIC) && (securityMode != excproc.MAC_MIC_TEA) && (securityMode != excproc.MAC_MIC_AES)) ||
								(security.CreateMic(payload, tim.tmlInfoMap[srcAddr].AesNwkSkey, 0, uint16(tim.tmlInfoMap[srcAddr].BasicInfo.NwkAddr), tim.tmlInfoMap[srcAddr].UplinkFrameCnt) == mic) {
								tim.tmlInfoMap[srcAddr].UplinkFrameCntCheck = dataPayload.FrameHeader.FrameCnt
								tim.tmlInfoMap[srcAddr].UplinkPayloadCheck = payload
								tim.tmlInfoMap[srcAddr].UplinkTimeCheck = now
								tim.tmlInfoMap[srcAddr].UplinkCnt++
								tmlInfo.UplinkPort = tim.tmlInfoMap[srcAddr].UplinkPort
								tim.tmlInfoMapRWMutex.Unlock()
								uplinkData := UplinkDataDb{DevEui20: tmlInfo.BasicInfo.DevEui20,
									DevType:    tmlInfo.BasicInfo.DevType,
									NwkId:      tmlInfo.BasicInfo.NwkId,
									NwkAddr:    tmlInfo.BasicInfo.NwkAddr,
									Txp:        int(dataPayload.FrameHeader.SendCtrl.TxPowerIdx)*4 - 40,
									FreqOffset: freqOffset,
									Cnt:        tmlInfo.UplinkCnt,
									Port:       tmlInfo.UplinkPort,
									Data:       strings.ToUpper(hex.EncodeToString(payload)),
									LossRate:   lossRate,
									FirstTime:  now,
									RouteInfos: []RouteInfo{routeInfo}}
								tim.mergeUplinkMapRWMutex.Lock()
								if tim.mergeUplinkMap[srcAddr] != nil {
									go tim.procUplinkData(tim.mergeUplinkMap[srcAddr])
								}
								tim.mergeUplinkMap[srcAddr] = &UplinkChanParameter{uplinkData, tmlInfo.BasicInfo.UserId,
									common.UplinkAckInfo{routeInfo.GwId, routeInfo.RateIdx, routeInfo.TddIdx, srcAddr,
										(excproc.FrameType(macHeader.Part1.FrameType) == excproc.CONFIRM_DATA), 0x0F, dataPayload.FrameHeader.FrameCnt},
									(tmlInfo.JoinInfo.RateIdx != routeInfo.RateIdx) || (tmlInfo.JoinInfo.GwId != routeInfo.GwId) || (len(tmlInfo.DelayData) > 0)}
								tim.mergeUplinkMapRWMutex.Unlock()
							} else if (securityMode == excproc.MAC_MIC) || (securityMode == excproc.MAC_MIC_TEA) || (securityMode == excproc.MAC_MIC_AES) {
								tim.tmlInfoMapRWMutex.Unlock()
								logrus.Debugf("上行数据MIC错误(%s，%d，%v，%s)", tmlInfo.BasicInfo.DevEui20[:16],
									tmlInfo.UplinkFrameCnt, mic,
									strings.ToUpper(hex.EncodeToString(payload)))
							} else {
								tim.tmlInfoMapRWMutex.Unlock()
							}
						} else if excproc.FrameType(macHeader.Part1.FrameType) == excproc.CONFIRM_DATA {
							tim.tmlInfoMapRWMutex.Unlock()
							select {
							case common.UplinkAckInfoChan <- &common.UplinkAckInfo{routeInfo.GwId, routeInfo.RateIdx,
								routeInfo.TddIdx, srcAddr, true, 0x0F, dataPayload.FrameHeader.FrameCnt}:
							default:
								logrus.Errorf("ACK信息处理的缓存已积压超过%d个，现丢弃", common.UplinkAckInfoChanNum)
							}
						} else {
							tim.tmlInfoMapRWMutex.Unlock()
						}
					}
				} else {
					if excproc.FrameType(macHeader.Part1.FrameType) == excproc.CONFIRM_DATA {
						ackValue := uint8(0x0F)
						subPktNum := dataPayload.FrameHeader.SubPkt.Num
						if !idxFlags[0] ||
							((subPktNum > 4) && !idxFlags[1]) ||
							((subPktNum > 8) && !idxFlags[2]) ||
							((subPktNum > 12) && !idxFlags[3]) {
							ackValue -= 0x01
						}
						if ((subPktNum >= 2) && (subPktNum <= 4) && !idxFlags[1]) ||
							((subPktNum >= 5) && (subPktNum <= 8) && !idxFlags[2]) ||
							((subPktNum >= 5) && (subPktNum <= 12) && !idxFlags[3]) ||
							((subPktNum >= 9) && (!idxFlags[4] || !idxFlags[5])) ||
							((subPktNum >= 13) && (!idxFlags[6] || !idxFlags[7])) {
							ackValue -= 0x02
						}
						if ((subPktNum >= 3) && (subPktNum <= 4) && !idxFlags[2]) ||
							((subPktNum >= 5) && (subPktNum <= 8) && !idxFlags[4]) ||
							((subPktNum >= 6) && (subPktNum <= 8) && !idxFlags[5]) ||
							((subPktNum >= 9) && (subPktNum <= 12) && (!idxFlags[6] || !idxFlags[7])) ||
							((subPktNum >= 9) && !idxFlags[8]) ||
							((subPktNum >= 13) && (!idxFlags[9] || !idxFlags[10] || !idxFlags[11])) {
							ackValue -= 0x04
						}
						if ((subPktNum == 4) && !idxFlags[3]) ||
							((subPktNum >= 7) && (subPktNum <= 8) && !idxFlags[6]) ||
							((subPktNum == 8) && !idxFlags[7]) ||
							((subPktNum >= 10) && (subPktNum <= 12) && !idxFlags[9]) ||
							((subPktNum >= 11) && (subPktNum <= 12) && !idxFlags[10]) ||
							((subPktNum == 12) && !idxFlags[11]) ||
							((subPktNum >= 13) && !idxFlags[12]) ||
							((subPktNum >= 14) && !idxFlags[13]) ||
							((subPktNum == 15) && !idxFlags[14]) {
							ackValue -= 0x08
						}
						select {
						case common.UplinkAckInfoChan <- &common.UplinkAckInfo{routeInfo.GwId, routeInfo.RateIdx,
							routeInfo.TddIdx, srcAddr, true, ackValue, dataPayload.FrameHeader.FrameCnt}:
						default:
							logrus.Errorf("ACK信息处理的缓存已积压超过%d个，现丢弃", common.UplinkAckInfoChanNum)
						}
					}
				}
			}
		} else {
			logrus.Tracef("上行数据失败，因为终端(%08X)未入网", srcAddr)
		}
	} else {
		logrus.Tracef("上行数据失败，因为终端(%08X)未注册", srcAddr)
	}
}

// 添加终端下行数据
func (tim *TerminalInfoManage) AddTerminalDownlinkData(devAddr uint32, qosTtl, qosPri, arqNum, port uint8, data string) *common.TerminalInfo {
	tim.tmlInfoMapRWMutex.Lock()
	defer tim.tmlInfoMapRWMutex.Unlock()

	if tim.tmlInfoMap[devAddr] != nil {
		if len(tim.tmlInfoMap[devAddr].JoinInfo.GwId) == 16 {
			tim.tmlInfoMap[devAddr].DownlinkCnt++
			tim.tmlInfoMap[devAddr].QosTtl = qosTtl
			tim.tmlInfoMap[devAddr].QosPri = qosPri
			tim.tmlInfoMap[devAddr].ArqNum = arqNum
			downlinkData := DownlinkDataDb{DevEui20: tim.tmlInfoMap[devAddr].BasicInfo.DevEui20,
				DevType: tim.tmlInfoMap[devAddr].BasicInfo.DevType,
				DevMode: tim.tmlInfoMap[devAddr].BasicInfo.DevMode,
				NwkId:   tim.tmlInfoMap[devAddr].BasicInfo.NwkId,
				NwkAddr: tim.tmlInfoMap[devAddr].BasicInfo.NwkAddr,
				GwId:    tim.tmlInfoMap[devAddr].JoinInfo.GwId,
				Cnt:     tim.tmlInfoMap[devAddr].DownlinkCnt,
				Port:    port,
				Data:    data}
			tim.downlinkChan <- &DownlinkChanParameter{downlinkData, tim.tmlInfoMap[devAddr].BasicInfo.UserId}

			var retTmlInfo common.TerminalInfo
			retTmlInfo.BasicInfo = tim.tmlInfoMap[devAddr].BasicInfo
			retTmlInfo.JoinInfo = tim.tmlInfoMap[devAddr].JoinInfo
			retTmlInfo.TeaNwkSkey = tim.tmlInfoMap[devAddr].TeaNwkSkey
			retTmlInfo.AesNwkSkey = tim.tmlInfoMap[devAddr].AesNwkSkey
			retTmlInfo.UplinkPort = tim.tmlInfoMap[devAddr].UplinkPort
			retTmlInfo.UplinkLen = tim.tmlInfoMap[devAddr].UplinkLen
			retTmlInfo.UplinkFrameCnt = tim.tmlInfoMap[devAddr].UplinkFrameCnt
			retTmlInfo.UplinkFrameCntCheck = tim.tmlInfoMap[devAddr].UplinkFrameCntCheck
			retTmlInfo.UplinkCnt = tim.tmlInfoMap[devAddr].UplinkCnt
			retTmlInfo.UplinkSubPktIdx = tim.tmlInfoMap[devAddr].UplinkSubPktIdx
			retTmlInfo.UplinkSubPktNum = tim.tmlInfoMap[devAddr].UplinkSubPktNum
			retTmlInfo.UplinkSubPkts = tim.tmlInfoMap[devAddr].UplinkSubPkts
			retTmlInfo.UplinkPayload = tim.tmlInfoMap[devAddr].UplinkPayload
			retTmlInfo.UplinkPayloadCheck = tim.tmlInfoMap[devAddr].UplinkPayloadCheck
			retTmlInfo.UplinkTimeCheck = tim.tmlInfoMap[devAddr].UplinkTimeCheck
			retTmlInfo.DownlinkAlive = tim.tmlInfoMap[devAddr].DownlinkAlive
			retTmlInfo.DownlinkCnt = tim.tmlInfoMap[devAddr].DownlinkCnt
			retTmlInfo.DownlinkTime = tim.tmlInfoMap[devAddr].DownlinkTime
			retTmlInfo.QosTtl = tim.tmlInfoMap[devAddr].QosTtl
			retTmlInfo.QosPri = tim.tmlInfoMap[devAddr].QosPri
			retTmlInfo.ArqNum = tim.tmlInfoMap[devAddr].ArqNum
			retTmlInfo.DelayPort = tim.tmlInfoMap[devAddr].DelayPort
			retTmlInfo.DelayPayload = tim.tmlInfoMap[devAddr].DelayPayload
			retTmlInfo.DelayData = tim.tmlInfoMap[devAddr].DelayData

			return &retTmlInfo
		} else {
			logrus.Tracef("下行数据失败，因为终端(%08X)未入网", devAddr)
		}
	} else {
		logrus.Tracef("下行数据失败，因为终端(%08X)未注册", devAddr)
	}

	return nil
}

// 更新终端延时发送数据
func (tim *TerminalInfoManage) UpdateTerminalDelayData(devAddr uint32, qosTtl, qosPri, arqNum, port uint8, payload string, data []byte) {
	tim.tmlInfoMapRWMutex.Lock()
	defer tim.tmlInfoMapRWMutex.Unlock()

	if tim.tmlInfoMap[devAddr] != nil {
		tim.tmlInfoMap[devAddr].QosTtl = qosTtl
		tim.tmlInfoMap[devAddr].QosPri = qosPri
		tim.tmlInfoMap[devAddr].ArqNum = arqNum
		tim.tmlInfoMap[devAddr].DelayPort = port
		tim.tmlInfoMap[devAddr].DelayPayload = payload
		tim.tmlInfoMap[devAddr].DelayData = data
	}
}

// 清空终端延时发送数据
func (tim *TerminalInfoManage) CleanTerminalDelayData(devAddr uint32) bool {
	tim.tmlInfoMapRWMutex.Lock()
	defer tim.tmlInfoMapRWMutex.Unlock()

	if tim.tmlInfoMap[devAddr] != nil {
		if len(tim.tmlInfoMap[devAddr].DelayPayload) > 0 {
			tim.tmlInfoMap[devAddr].DownlinkCnt++
			downlinkData := DownlinkDataDb{DevEui20: tim.tmlInfoMap[devAddr].BasicInfo.DevEui20,
				DevMode: tim.tmlInfoMap[devAddr].BasicInfo.DevMode,
				NwkId:   tim.tmlInfoMap[devAddr].BasicInfo.NwkId,
				NwkAddr: tim.tmlInfoMap[devAddr].BasicInfo.NwkAddr,
				GwId:    tim.tmlInfoMap[devAddr].JoinInfo.GwId,
				Cnt:     tim.tmlInfoMap[devAddr].DownlinkCnt,
				Port:    uint8(tim.tmlInfoMap[devAddr].DelayPort),
				Data:    tim.tmlInfoMap[devAddr].DelayPayload}
			tim.downlinkChan <- &DownlinkChanParameter{downlinkData, tim.tmlInfoMap[devAddr].BasicInfo.UserId}

			tim.tmlInfoMap[devAddr].QosTtl = 0
			tim.tmlInfoMap[devAddr].QosPri = 0
			tim.tmlInfoMap[devAddr].DelayPort = 0
			tim.tmlInfoMap[devAddr].DelayPayload = ""
			tim.tmlInfoMap[devAddr].DelayData = []byte{}

			if cleanErr := tim.dbCtrl.CleanTerminalDelayData(tim.tmlInfoMap[devAddr].BasicInfo.DevEui20); cleanErr != nil {
				logrus.Errorf("清空终端延时发送数据失败，因为%s", cleanErr.Error())
			}

			return true
		}
	}

	return false
}

func (tim *TerminalInfoManage) UpdateTerminalAck(devAddr uint32) {
	tim.tmlInfoMapRWMutex.Lock()
	defer tim.tmlInfoMapRWMutex.Unlock()

	if tim.tmlInfoMap[devAddr] != nil {
		tim.tmlInfoMap[devAddr].ArqNum = 0
	}
}

// 通过DevAddr获取终端信息
func (tim *TerminalInfoManage) GetTerminalInfoByDevAddr(devAddr uint32) *common.TerminalInfo {
	tim.tmlInfoMapRWMutex.RLock()
	defer tim.tmlInfoMapRWMutex.RUnlock()

	if tmlInfo := tim.tmlInfoMap[devAddr]; tmlInfo != nil {
		var retTmlInfo common.TerminalInfo

		retTmlInfo.BasicInfo = tmlInfo.BasicInfo
		retTmlInfo.JoinInfo = tmlInfo.JoinInfo
		retTmlInfo.TeaNwkSkey = tmlInfo.TeaNwkSkey
		retTmlInfo.AesNwkSkey = tmlInfo.AesNwkSkey
		retTmlInfo.UplinkPort = tmlInfo.UplinkPort
		retTmlInfo.UplinkLen = tmlInfo.UplinkLen
		retTmlInfo.UplinkFrameCnt = tmlInfo.UplinkFrameCnt
		retTmlInfo.UplinkFrameCntCheck = tmlInfo.UplinkFrameCntCheck
		retTmlInfo.UplinkCnt = tmlInfo.UplinkCnt
		retTmlInfo.UplinkSubPktIdx = tmlInfo.UplinkSubPktIdx
		retTmlInfo.UplinkSubPktNum = tmlInfo.UplinkSubPktNum
		retTmlInfo.UplinkSubPkts = tmlInfo.UplinkSubPkts
		retTmlInfo.UplinkPayload = tmlInfo.UplinkPayload
		retTmlInfo.UplinkPayloadCheck = tmlInfo.UplinkPayloadCheck
		retTmlInfo.UplinkTimeCheck = tmlInfo.UplinkTimeCheck
		retTmlInfo.DownlinkAlive = tmlInfo.DownlinkAlive
		retTmlInfo.DownlinkCnt = tmlInfo.DownlinkCnt
		retTmlInfo.DownlinkTime = tmlInfo.DownlinkTime
		retTmlInfo.QosTtl = tmlInfo.QosTtl
		retTmlInfo.QosPri = tmlInfo.QosPri
		retTmlInfo.ArqNum = tmlInfo.ArqNum
		retTmlInfo.DelayPort = tmlInfo.DelayPort
		retTmlInfo.DelayPayload = tmlInfo.DelayPayload
		retTmlInfo.DelayData = tmlInfo.DelayData

		return &retTmlInfo
	} else {
		return nil
	}
}

// 通过DevEui获取终端信息
func (tim *TerminalInfoManage) GetTerminalInfoByDevEui20(devEui20 string) (uint32, *common.TerminalInfo) {
	tim.tmlInfoMapRWMutex.RLock()
	defer tim.tmlInfoMapRWMutex.RUnlock()

	for devAddr, tmlInfo := range tim.tmlInfoMap {
		if tmlInfo.BasicInfo.DevEui20 == devEui20 {
			var retTmlInfo common.TerminalInfo

			retTmlInfo.BasicInfo = tmlInfo.BasicInfo
			retTmlInfo.JoinInfo = tmlInfo.JoinInfo
			retTmlInfo.TeaNwkSkey = tmlInfo.TeaNwkSkey
			retTmlInfo.AesNwkSkey = tmlInfo.AesNwkSkey
			retTmlInfo.UplinkPort = tmlInfo.UplinkPort
			retTmlInfo.UplinkLen = tmlInfo.UplinkLen
			retTmlInfo.UplinkFrameCnt = tmlInfo.UplinkFrameCnt
			retTmlInfo.UplinkFrameCntCheck = tmlInfo.UplinkFrameCntCheck
			retTmlInfo.UplinkCnt = tmlInfo.UplinkCnt
			retTmlInfo.UplinkSubPktIdx = tmlInfo.UplinkSubPktIdx
			retTmlInfo.UplinkSubPktNum = tmlInfo.UplinkSubPktNum
			retTmlInfo.UplinkSubPkts = tmlInfo.UplinkSubPkts
			retTmlInfo.UplinkPayload = tmlInfo.UplinkPayload
			retTmlInfo.UplinkPayloadCheck = tmlInfo.UplinkPayloadCheck
			retTmlInfo.UplinkTimeCheck = tmlInfo.UplinkTimeCheck
			retTmlInfo.DownlinkAlive = tmlInfo.DownlinkAlive
			retTmlInfo.DownlinkCnt = tmlInfo.DownlinkCnt
			retTmlInfo.DownlinkTime = tmlInfo.DownlinkTime
			retTmlInfo.QosTtl = tmlInfo.QosTtl
			retTmlInfo.QosPri = tmlInfo.QosPri
			retTmlInfo.ArqNum = tmlInfo.ArqNum
			retTmlInfo.DelayPort = tmlInfo.DelayPort
			retTmlInfo.DelayPayload = tmlInfo.DelayPayload
			retTmlInfo.DelayData = tmlInfo.DelayData

			return devAddr, &retTmlInfo
		}
	}

	return 0, nil
}

// 获取所有终端信息
func (tim *TerminalInfoManage) GetAllTerminalInfo() map[uint32]*common.TerminalInfo {
	tim.tmlInfoMapRWMutex.RLock()
	defer tim.tmlInfoMapRWMutex.RUnlock()
	var tmlInfoMap map[uint32]*common.TerminalInfo = make(map[uint32]*common.TerminalInfo)

	for devAddr, tmlInfo := range tim.tmlInfoMap {
		var retTmlInfo common.TerminalInfo

		retTmlInfo.BasicInfo = tmlInfo.BasicInfo
		retTmlInfo.JoinInfo = tmlInfo.JoinInfo
		retTmlInfo.TeaNwkSkey = tmlInfo.TeaNwkSkey
		retTmlInfo.AesNwkSkey = tmlInfo.AesNwkSkey
		retTmlInfo.UplinkPort = tmlInfo.UplinkPort
		retTmlInfo.UplinkLen = tmlInfo.UplinkLen
		retTmlInfo.UplinkFrameCnt = tmlInfo.UplinkFrameCnt
		retTmlInfo.UplinkFrameCntCheck = tmlInfo.UplinkFrameCntCheck
		retTmlInfo.UplinkCnt = tmlInfo.UplinkCnt
		retTmlInfo.UplinkSubPktIdx = tmlInfo.UplinkSubPktIdx
		retTmlInfo.UplinkSubPktNum = tmlInfo.UplinkSubPktNum
		retTmlInfo.UplinkSubPkts = tmlInfo.UplinkSubPkts
		retTmlInfo.UplinkPayload = tmlInfo.UplinkPayload
		retTmlInfo.UplinkPayloadCheck = tmlInfo.UplinkPayloadCheck
		retTmlInfo.UplinkTimeCheck = tmlInfo.UplinkTimeCheck
		retTmlInfo.DownlinkAlive = tmlInfo.DownlinkAlive
		retTmlInfo.DownlinkCnt = tmlInfo.DownlinkCnt
		retTmlInfo.DownlinkTime = tmlInfo.DownlinkTime
		retTmlInfo.QosTtl = tmlInfo.QosTtl
		retTmlInfo.QosPri = tmlInfo.QosPri
		retTmlInfo.ArqNum = tmlInfo.ArqNum
		retTmlInfo.DelayPort = tmlInfo.DelayPort
		retTmlInfo.DelayPayload = tmlInfo.DelayPayload
		retTmlInfo.DelayData = tmlInfo.DelayData

		tmlInfoMap[devAddr] = &retTmlInfo
	}

	return tmlInfoMap
}

func (tim *TerminalInfoManage) CheckTerminalAck(devAddr uint32, downlinkCnt uint) bool {
	tim.tmlInfoMapRWMutex.RLock()
	defer tim.tmlInfoMapRWMutex.RUnlock()

	if tmlInfo := tim.tmlInfoMap[devAddr]; (tmlInfo != nil) && (tmlInfo.DownlinkCnt == downlinkCnt) && (tmlInfo.ArqNum > 0) {
		return false
	} else {
		return true
	}
}

// 同步数据库
func (tim *TerminalInfoManage) SynDb() error {
	logrus.Tracef("同步终端信息")
	var err error = nil

	if tmlInfoMap, tmlInfoErr := tim.dbCtrl.GetAllTerminalInfo(); tmlInfoErr == nil {
		tim.tmlInfoMapRWMutex.Lock()
		for devAddr, tmlInfo := range tmlInfoMap {
			if tim.tmlInfoMap[devAddr] != nil {
				tim.tmlInfoMap[devAddr].BasicInfo = tmlInfo.BasicInfo
			} else {
				tim.tmlInfoMap[devAddr] = tmlInfo
			}
		}
		for devAddr, _ := range tim.tmlInfoMap {
			if tmlInfoMap[devAddr] == nil {
				delete(tim.tmlInfoMap, devAddr)
			}
		}
		tim.tmlInfoMapRWMutex.Unlock()
	} else {
		err = fmt.Errorf("终端信息同步数据库失败，因为%s", tmlInfoErr.Error())
	}

	return err
}

// initDelayData
func (tim *TerminalInfoManage) initDelayData() {
	tim.tmlInfoMapRWMutex.Lock()
	defer tim.tmlInfoMapRWMutex.Unlock()

	for devAddr, tmlInfo := range tim.tmlInfoMap {
		if len(tmlInfo.JoinInfo.DelayData) > 0 {
			if dataByte, dataErr := hex.DecodeString(tmlInfo.JoinInfo.DelayData); (len(dataByte) > 0) && (dataErr == nil) {
				tim.tmlInfoMap[devAddr].QosTtl = 0
				tim.tmlInfoMap[devAddr].QosPri = 0
				tim.tmlInfoMap[devAddr].ArqNum = 0
				tim.tmlInfoMap[devAddr].DelayPort = 0
				tim.tmlInfoMap[devAddr].DelayPayload = tmlInfo.JoinInfo.DelayData
				tim.tmlInfoMap[devAddr].DelayData = dataByte
			}
		}
	}
}

// mergeUplinkData
func (tim *TerminalInfoManage) mergeUplinkData() {
	for tim.uplinkFlag {
		loc, _ := time.LoadLocation("Asia/Shanghai")
		now := time.Now().In(loc)

		tim.mergeUplinkMapRWMutex.Lock()
		for devAddr, mergeUplink := range tim.mergeUplinkMap {
			if now.Sub(mergeUplink.data.FirstTime).Milliseconds() > int64(tim.mergeTimeout) {
				go tim.procUplinkData(mergeUplink)
				delete(tim.mergeUplinkMap, devAddr)
			}
		}
		tim.mergeUplinkMapRWMutex.Unlock()

		time.Sleep(50 * time.Millisecond)
	}
}

// procUplinkData
func (tim *TerminalInfoManage) procUplinkData(parm *UplinkChanParameter) {
	optimalRouteInfo := parm.data.RouteInfos[0]

	for i := 1; i < len(parm.data.RouteInfos); i++ {
		if parm.data.RouteInfos[i].Rssi > optimalRouteInfo.Rssi {
			optimalRouteInfo = parm.data.RouteInfos[i]
		}
	}

	routeInfoLen := len(parm.data.RouteInfos)
	if routeInfoLen > 1 {
		logrus.Tracef("MERGE: %s:%d, %s:%d, %d\n", parm.data.RouteInfos[0].GwId, parm.data.RouteInfos[0].Rssi,
			parm.data.RouteInfos[routeInfoLen-1].GwId, parm.data.RouteInfos[routeInfoLen-1].Rssi,
			parm.data.RouteInfos[routeInfoLen-1].Time.Sub(parm.data.RouteInfos[0].Time).Milliseconds())
	}

	tim.uplinkChan <- parm
	if len(parm.data.Data) > 0 {
		mgrUplinkData := ManagerUplinkData{UserId: parm.userId,
			Req: PushUplinkRequest{ReqId: tim.pushUplinkReqId, ReqOpt: "push_uplink",
				ReqBody: StandardUplinkParm{DevEui16: parm.data.DevEui20[:16], GwId: optimalRouteInfo.GwId,
					Rssi: optimalRouteInfo.Rssi, Snr: optimalRouteInfo.Snr, Port: parm.data.Port, Data: parm.data.Data}}}
		if mgrUplinkDataByte, mgrUplinkDataErr := json.Marshal(mgrUplinkData); mgrUplinkDataErr != nil {
			logrus.Errorf("转发上行数据失败，因为%s", mgrUplinkDataErr.Error())
		} else {
			tim.mgrUplink.Process(mgrUplinkDataByte)
			tim.pushUplinkReqId++
		}
	}

	parm.ackInfo.GwId = optimalRouteInfo.GwId
	parm.ackInfo.RateIdx = optimalRouteInfo.RateIdx
	parm.ackInfo.UpSlotIdx = optimalRouteInfo.TddIdx
	if parm.ackInfo.AckFlag || parm.uplinkAckInfoChanFlag {
		select {
		case common.UplinkAckInfoChan <- &parm.ackInfo:
		default:
			logrus.Errorf("ACK信息处理的缓存已积压超过%d个，现丢弃", common.UplinkAckInfoChanNum)
		}
	}
}

// delayAddUplinkData
func (tim *TerminalInfoManage) delayAddUplinkData() {
	var uplinksMap map[uint][]UplinkDataDb = make(map[uint][]UplinkDataDb)
	loc, _ := time.LoadLocation("Asia/Shanghai")
	last := time.Now().In(loc).UnixNano()

	for tim.uplinkFlag {
		select {
		case parm := <-tim.uplinkChan:
			uplinksMap[parm.userId] = append(uplinksMap[parm.userId], parm.data)
			if len(uplinksMap[parm.userId]) >= 1000 {
				go tim.dbCtrl.AddUplinkData(uplinksMap[parm.userId], parm.userId)
				delete(uplinksMap, parm.userId)
			}
		default:
			current := time.Now().In(loc).UnixNano()
			if current-last > 500*int64(time.Millisecond) {
				for userId, uplinks := range uplinksMap {
					go tim.dbCtrl.AddUplinkData(uplinks, userId)
				}
				uplinksMap = make(map[uint][]UplinkDataDb)
				last = current
			}

			time.Sleep(50 * time.Millisecond)
		}
	}
}

// delayAddDownlinkData
func (tim *TerminalInfoManage) delayAddDownlinkData() {
	var downlinksMap map[uint][]DownlinkDataDb = make(map[uint][]DownlinkDataDb)
	loc, _ := time.LoadLocation("Asia/Shanghai")
	last := time.Now().In(loc).UnixNano()

	for tim.downlinkFlag {
		select {
		case parm := <-tim.downlinkChan:
			downlinksMap[parm.userId] = append(downlinksMap[parm.userId], parm.data)
			if len(downlinksMap[parm.userId]) >= 1000 {
				go tim.dbCtrl.AddDownlinkData(downlinksMap[parm.userId], parm.userId)
				delete(downlinksMap, parm.userId)
			}
		default:
			current := time.Now().In(loc).UnixNano()
			if current-last > 500*int64(time.Millisecond) {
				for userId, downlinks := range downlinksMap {
					go tim.dbCtrl.AddDownlinkData(downlinks, userId)
				}
				downlinksMap = make(map[uint][]DownlinkDataDb)
				last = current
			}

			time.Sleep(50 * time.Millisecond)
		}
	}
}

// UplinkChanParameter
type UplinkChanParameter struct {
	data                  UplinkDataDb
	userId                uint
	ackInfo               common.UplinkAckInfo
	uplinkAckInfoChanFlag bool
}

// DownlinkChanParameter
type DownlinkChanParameter struct {
	data   DownlinkDataDb
	userId uint
}

// ManagerUplinkData
type ManagerUplinkData struct {
	UserId uint              `json:"user_id"`
	Req    PushUplinkRequest `json:"req"`
}

// PushUplinkRequest
type PushUplinkRequest struct {
	ReqId   uint               `json:"req_id"`   // 请求ID
	ReqOpt  string             `json:"req_opt"`  // 请求操作，固定填充“push_uplink”
	ReqBody StandardUplinkParm `json:"req_body"` // 请求体
}

// StandardUplinkParm
type StandardUplinkParm struct {
	DevEui16 string `json:"dev_eui"`
	GwId     string `json:"gw_id"`
	Rssi     int    `json:"rssi"`
	Snr      int    `json:"snr"`
	Port     uint8  `json:"port"`
	Data     string `json:"data"`
}
