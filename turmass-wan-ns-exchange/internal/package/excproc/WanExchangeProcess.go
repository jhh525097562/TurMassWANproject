package excproc

import (
	"bytes"
	"encoding/base64"
	"encoding/hex"
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/common"
)

const TEST_TDD_NUM uint8 = 6

// 交换处理单元
type ExchangeProcess struct {
}

// 初始化
func (ep *ExchangeProcess) Init() error {
	return nil
}

// 反初始化
func (ep *ExchangeProcess) Uninit() {
}

// EncodeWanConfig
func (ep *ExchangeProcess) EncodeWanConfig(gwInfo *common.GatewayInfo) string {
	rateCfgs := ""

	if gwInfo.BasicInfo.RateMode1 < 7 {
		rateCfgs = fmt.Sprintf("[{\"rate\":%d,\"uplink_pkt\":%d,\"downlink_pkt\":%d}", gwInfo.BasicInfo.RateMode1,
			(gwInfo.BasicInfo.UplinkLen1+WAN_HEADER_LEN+WAN_LOW_PACKET_LEN-1)/WAN_LOW_PACKET_LEN, (gwInfo.BasicInfo.DownlinkLen1+WAN_HEADER_LEN+WAN_LOW_PACKET_LEN-1)/WAN_LOW_PACKET_LEN)
	} else {
		rateCfgs = fmt.Sprintf("[{\"rate\":%d,\"uplink_pkt\":%d,\"downlink_pkt\":%d}", gwInfo.BasicInfo.RateMode1,
			(gwInfo.BasicInfo.UplinkLen1+WAN_HEADER_LEN+WAN_HIGH_PACKET_LEN-1)/WAN_HIGH_PACKET_LEN, (gwInfo.BasicInfo.DownlinkLen1+WAN_HEADER_LEN+WAN_HIGH_PACKET_LEN-1)/WAN_HIGH_PACKET_LEN)
	}

	if gwInfo.BasicInfo.RateNum > 1 {
		if gwInfo.BasicInfo.RateMode2 < 7 {
			rateCfgs += fmt.Sprintf(",{\"rate\":%d,\"uplink_pkt\":%d,\"downlink_pkt\":%d}", gwInfo.BasicInfo.RateMode2,
				(gwInfo.BasicInfo.UplinkLen2+WAN_HEADER_LEN+WAN_LOW_PACKET_LEN-1)/WAN_LOW_PACKET_LEN, (gwInfo.BasicInfo.DownlinkLen2+WAN_HEADER_LEN+WAN_LOW_PACKET_LEN-1)/WAN_LOW_PACKET_LEN)
		} else {
			rateCfgs += fmt.Sprintf(",{\"rate\":%d,\"uplink_pkt\":%d,\"downlink_pkt\":%d}", gwInfo.BasicInfo.RateMode2,
				(gwInfo.BasicInfo.UplinkLen2+WAN_HEADER_LEN+WAN_HIGH_PACKET_LEN-1)/WAN_HIGH_PACKET_LEN, (gwInfo.BasicInfo.DownlinkLen2+WAN_HEADER_LEN+WAN_HIGH_PACKET_LEN-1)/WAN_HIGH_PACKET_LEN)
		}
	}

	if gwInfo.BasicInfo.RateNum > 2 {
		if gwInfo.BasicInfo.RateMode3 < 7 {
			rateCfgs += fmt.Sprintf(",{\"rate\":%d,\"uplink_pkt\":%d,\"downlink_pkt\":%d}", gwInfo.BasicInfo.RateMode3,
				(gwInfo.BasicInfo.UplinkLen3+WAN_HEADER_LEN+WAN_LOW_PACKET_LEN-1)/WAN_LOW_PACKET_LEN, (gwInfo.BasicInfo.DownlinkLen3+WAN_HEADER_LEN+WAN_LOW_PACKET_LEN-1)/WAN_LOW_PACKET_LEN)
		} else {
			rateCfgs += fmt.Sprintf(",{\"rate\":%d,\"uplink_pkt\":%d,\"downlink_pkt\":%d}", gwInfo.BasicInfo.RateMode3,
				(gwInfo.BasicInfo.UplinkLen3+WAN_HEADER_LEN+WAN_HIGH_PACKET_LEN-1)/WAN_HIGH_PACKET_LEN, (gwInfo.BasicInfo.DownlinkLen3+WAN_HEADER_LEN+WAN_HIGH_PACKET_LEN-1)/WAN_HIGH_PACKET_LEN)
		}
	}

	if gwInfo.BasicInfo.RateNum > 3 {
		if gwInfo.BasicInfo.RateMode4 < 7 {
			rateCfgs += fmt.Sprintf(",{\"rate\":%d,\"uplink_pkt\":%d,\"downlink_pkt\":%d}", gwInfo.BasicInfo.RateMode4,
				(gwInfo.BasicInfo.UplinkLen4+WAN_HEADER_LEN+WAN_LOW_PACKET_LEN-1)/WAN_LOW_PACKET_LEN, (gwInfo.BasicInfo.DownlinkLen4+WAN_HEADER_LEN+WAN_LOW_PACKET_LEN-1)/WAN_LOW_PACKET_LEN)
		} else {
			rateCfgs += fmt.Sprintf(",{\"rate\":%d,\"uplink_pkt\":%d,\"downlink_pkt\":%d}", gwInfo.BasicInfo.RateMode4,
				(gwInfo.BasicInfo.UplinkLen4+WAN_HEADER_LEN+WAN_HIGH_PACKET_LEN-1)/WAN_HIGH_PACKET_LEN, (gwInfo.BasicInfo.DownlinkLen4+WAN_HEADER_LEN+WAN_HIGH_PACKET_LEN-1)/WAN_HIGH_PACKET_LEN)
		}
	}
	rateCfgs += "]"

	if gwInfo.SlotUseInfo.TestMode == 2 {
		return fmt.Sprintf("{\"set\":{\"config\":{\"gps_enable\":%d,\"freq\":%d,\"nwk_num\":%d,\"tdd_num\":%d,\"slot_cfg\":0,\"rate_num\":%d,\"rate_cfgs\":%s}}}",
			gwInfo.BasicInfo.GpsEnable, ep.generateWanFreq(gwInfo.BasicInfo.FreqMajor, gwInfo.BasicInfo.FreqMinor),
			gwInfo.BasicInfo.NwkNum-1, TEST_TDD_NUM, gwInfo.BasicInfo.RateNum, rateCfgs)
	} else {
		return fmt.Sprintf("{\"set\":{\"config\":{\"gps_enable\":%d,\"freq\":%d,\"nwk_num\":%d,\"tdd_num\":%d,\"slot_cfg\":0,\"rate_num\":%d,\"rate_cfgs\":%s}}}",
			gwInfo.BasicInfo.GpsEnable, ep.generateWanFreq(gwInfo.BasicInfo.FreqMajor, gwInfo.BasicInfo.FreqMinor),
			gwInfo.BasicInfo.NwkNum-1, gwInfo.BasicInfo.TddNum, gwInfo.BasicInfo.RateNum, rateCfgs)
	}
}

// EncodeWanBroadcastSlot
func (ep *ExchangeProcess) EncodeWanBroadcastSlot(gwInfo *common.GatewayInfo) string {
	return fmt.Sprintf("{\"tdd\":0,\"rate\":0,\"slot\":1,\"msg\":\"%s\"}", base64.StdEncoding.EncodeToString(append(ep.encodeWanBroadcastSlotByte(gwInfo), 0)))
}

// EncodeWanBroadcastData
func (ep *ExchangeProcess) EncodeWanBroadcastData(gwInfo *common.GatewayInfo, payload []byte) string {
	buf := ep.encodeWanBroadcastSlotByte(gwInfo)

	buf = append(buf, uint8(len(payload)))
	buf = append(buf, payload...)

	return fmt.Sprintf("{\"tdd\":0,\"rate\":0,\"slot\":1,\"msg\":\"%s\"}", base64.StdEncoding.EncodeToString(buf))
}

// DecodeWanMacHeader
func (ep *ExchangeProcess) DecodeWanMacHeader(macByte []byte) *WanMacHeader {
	return &WanMacHeader{
		Part1: WanMacHeaderPart1{Version: macByte[0] & 0x03, DevType: (macByte[0] >> 2) & 0x03, FrameType: (macByte[0] >> 4) & 0x0F},
		Part2: WanMacHeaderPart2{HopCnt: macByte[1] & 0x03, HopLimit: (macByte[1] >> 2) & 0x03, QosTtl: (macByte[1] >> 4) & 0x03, QosPri: (macByte[1] >> 6) & 0x03},
		Part3: WanMacHeaderPart3{Rfu: macByte[2] & 0x01, PowerCtrl: (macByte[2] >> 1) & 0x01, NwkMode: (macByte[2] >> 2) & 0x03, AddrMode: (macByte[2] >> 4) & 0x01, SecurityMode: (macByte[2] >> 5) & 0x07}}
}

// DecodeWanJoinPayload
func (ep *ExchangeProcess) DecodeWanJoinPayload(macPayload []byte) *WanJoinRequestPayload {
	var devEuiByte [8]byte
	var devNonce [2]byte

	copy(devEuiByte[:], macPayload[1:9])
	copy(devNonce[:], macPayload[9:11])

	return &WanJoinRequestPayload{
		Capacity:    DeviceCapacity{Rfu: macPayload[0] & 0x03, ResNum: (macPayload[0] >> 2) & 0x0F, JoinType: (macPayload[0] >> 6) & 0x03},
		DeviceEui:   devEuiByte,
		DeviceNonce: devNonce,
		Power:       DevicePower{Rfu: macPayload[11] & 0x3F, PowerClass: (macPayload[11] >> 6) & 0x03},
	}
}

// EncodeWanJoinAccept
func (ep *ExchangeProcess) EncodeWanJoinAccept(tmlInfo *common.TerminalInfo, gwInfo *common.GatewayInfo, version, tddIdx, rateIdx uint8, joinNonce uint32) string {
	devEui16 := tmlInfo.BasicInfo.DevEui20[:16]
	buf := bytes.Buffer{}
	macHeader := WanMacHeader{
		Part1: WanMacHeaderPart1{Version: version, DevType: uint8(MAC_MULTIANT_GATEWAY), FrameType: uint8(JOIN_ACCEPT)},
		Part2: WanMacHeaderPart2{HopCnt: 0, HopLimit: 3, QosTtl: 0, QosPri: 0},
		Part3: WanMacHeaderPart3{Rfu: 0, PowerCtrl: uint8(OPEN_POWER_CTRL), NwkMode: uint8(MAC_WAN), AddrMode: tmlInfo.BasicInfo.AddrMode, SecurityMode: tmlInfo.BasicInfo.SecurityMode},
	}
	if bytes.Equal(gwInfo.BasicInfo.SlotCfg, []byte{0x10, 0x11}) {
		macHeader.Part3.NwkMode = uint8(MAC_SATELLITE)
	}

	// WanMacHeader
	buf.WriteByte(macHeader.Part1.ToByte())
	buf.WriteByte(macHeader.Part2.ToByte())
	buf.WriteByte(macHeader.Part3.ToByte())

	result := JoinResult{Rfu: 0, ResNum: 1, AddrMode: tmlInfo.BasicInfo.AddrMode, Status: 0}
	buf.WriteByte(result.ToByte())

	devEuiByte, _ := hex.DecodeString(devEui16)
	for i := len(devEuiByte) - 1; i >= 0; i-- {
		buf.WriteByte(devEuiByte[i])
	}

	buf.WriteByte(byte(joinNonce & 0xFF))         // 低字节
	buf.WriteByte(byte((joinNonce >> 8) & 0xFF))  // 中字节
	buf.WriteByte(byte((joinNonce >> 16) & 0xFF)) // 高字节
	buf.WriteByte(byte((tmlInfo.BasicInfo.NwkId >> 8) & 0xFF))
	buf.WriteByte(byte(tmlInfo.BasicInfo.NwkAddr & 0xFF))        // 低字节
	buf.WriteByte(byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF)) // 中字节
	buf.WriteByte(byte(tmlInfo.BasicInfo.NwkId & 0xFF))          // 高字节

	ResCfg := ResCfg{TddNum: gwInfo.BasicInfo.TddNum, UplinkTddIdx: tddIdx, DownlinkTddIdx: 0xFF, FreqIdx: 0, ResCtrl: ResCtrl{Rfu: 0, PowerIdx: 0, FreqGroupIdx: 0}, ResRate: ResRate{Rfu: 0, RateMode: rateIdx}, Rfu: 0}
	if gwInfo.SlotUseInfo.TestMode == 2 {
		ResCfg.TddNum = TEST_TDD_NUM
	}
	buf.WriteByte(ResCfg.TddNum)
	buf.WriteByte(ResCfg.UplinkTddIdx)
	buf.WriteByte(ResCfg.DownlinkTddIdx)
	buf.WriteByte(ResCfg.FreqIdx)
	buf.WriteByte(ResCfg.ResCtrl.ToByte())
	buf.WriteByte(ResCfg.ResRate.ToByte())
	buf.WriteByte(ResCfg.Rfu)

	return fmt.Sprintf("{\"tdd\":255,\"rate\":%d,\"slot\":3,\"msg\":\"%s\"}", rateIdx, base64.StdEncoding.EncodeToString(buf.Bytes()))
}

// DecodeWanDisassociationPayload
func (ep *ExchangeProcess) DecodeWanDisassociationPayload(macPayload []byte) *DisassociationPayload {
	var devEuiByte [8]byte

	copy(devEuiByte[:], macPayload[0:8])

	return &DisassociationPayload{
		DeviceEui: devEuiByte,
		Status:    DisassociationStatus{Rfu: macPayload[8] & 0x3F, LeaveMode: (macPayload[8] >> 6) & 0x03},
	}
}

// EncodeWanDisassociation
func (ep *ExchangeProcess) EncodeWanDisassociation(tmlInfo *common.TerminalInfo, slotCfg []byte, brdFreqFlag bool) string {
	buf := bytes.Buffer{}
	macHeader := WanMacHeader{
		Part1: WanMacHeaderPart1{Version: tmlInfo.JoinInfo.JoinVer, DevType: uint8(MAC_MULTIANT_GATEWAY), FrameType: uint8(DISASSOCIATION)},
		Part2: WanMacHeaderPart2{HopCnt: 0, HopLimit: 3, QosTtl: 0, QosPri: 0},
		Part3: WanMacHeaderPart3{Rfu: 0, PowerCtrl: uint8(OPEN_POWER_CTRL), NwkMode: uint8(MAC_WAN), AddrMode: uint8(ADDR_LONG), SecurityMode: tmlInfo.BasicInfo.SecurityMode},
	}
	if bytes.Equal(slotCfg, []byte{0x10, 0x11}) {
		macHeader.Part3.NwkMode = uint8(MAC_SATELLITE)
	}
	tdd := 255
	if brdFreqFlag {
		tdd = 0
	}

	// WanMacHeader
	buf.WriteByte(macHeader.Part1.ToByte())
	buf.WriteByte(macHeader.Part2.ToByte())
	buf.WriteByte(macHeader.Part3.ToByte())

	buf.WriteByte(byte((tmlInfo.BasicInfo.NwkId >> 8) & 0xFF))
	buf.WriteByte(byte(tmlInfo.BasicInfo.NwkAddr & 0xFF))        // 低字节
	buf.WriteByte(byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF)) // 中字节
	buf.WriteByte(byte(tmlInfo.BasicInfo.NwkId & 0xFF))          // 高字节
	for i := 0; i < 4; i++ {
		buf.WriteByte(0x00)
	}
	status := DisassociationStatus{Rfu: 0, LeaveMode: uint8(PASSIVE_LEAVE)}
	buf.WriteByte(status.ToByte())

	return fmt.Sprintf("{\"tdd\":%d,\"rate\":%d,\"slot\":3,\"msg\":\"%s\"}", tdd, tmlInfo.JoinInfo.RateIdx, base64.StdEncoding.EncodeToString(buf.Bytes()))
}

// EncodeWanDisassociationWithNwkAddr
func (ep *ExchangeProcess) EncodeWanDisassociationWithNwkAddr(slotCfg []byte, tddIdx, rateIdx uint8, srcAddr []byte) string {
	buf := bytes.Buffer{}
	macHeader := WanMacHeader{
		Part1: WanMacHeaderPart1{Version: 0, DevType: uint8(MAC_MULTIANT_GATEWAY), FrameType: uint8(DISASSOCIATION)},
		Part2: WanMacHeaderPart2{HopCnt: 0, HopLimit: 3, QosTtl: 0, QosPri: 0},
		Part3: WanMacHeaderPart3{Rfu: 0, PowerCtrl: uint8(OPEN_POWER_CTRL), NwkMode: uint8(MAC_WAN), AddrMode: uint8(ADDR_LONG), SecurityMode: uint8(MAC_SECURITY_NONE)},
	}
	if bytes.Equal(slotCfg, []byte{0x10, 0x11}) {
		macHeader.Part3.NwkMode = uint8(MAC_SATELLITE)
	}

	// WanMacHeader
	buf.WriteByte(macHeader.Part1.ToByte())
	buf.WriteByte(macHeader.Part2.ToByte())
	buf.WriteByte(macHeader.Part3.ToByte())

	for i := 0; i < 4; i++ {
		buf.WriteByte(srcAddr[i])
	}
	for i := 0; i < 4; i++ {
		buf.WriteByte(0x00)
	}
	status := DisassociationStatus{Rfu: 0, LeaveMode: uint8(ILLEGAL_LEAVE)}
	buf.WriteByte(status.ToByte())

	return fmt.Sprintf("{\"tdd\":%d,\"rate\":%d,\"slot\":3,\"msg\":\"%s\"}", tddIdx, rateIdx, base64.StdEncoding.EncodeToString(buf.Bytes()))
}

// DecodeWanDataPayload
func (ep *ExchangeProcess) DecodeWanDataPayload(macPayload []byte, addrMode AddrMode, securityMode SecurityMode, powerCtrl PowerCtrl) (*WanDataPayload, error) {
	var dataPayload WanDataPayload
	macPayloadLen := len(macPayload)
	offset := 0

	if addrMode == AddrMode(ADDR_SHORT) {
		dataPayload.FrameHeader.SrcAddr = uint32(macPayload[0])
		dataPayload.FrameHeader.SrcAddr += uint32(macPayload[1]) << 8
		dataPayload.FrameHeader.SrcAddr += uint32(macPayload[2]) << 16
		dataPayload.FrameHeader.DstAddr = 0
		offset = 3
	} else {
		dataPayload.FrameHeader.SrcAddr = uint32(macPayload[0]) << 24
		dataPayload.FrameHeader.SrcAddr += uint32(macPayload[1])
		dataPayload.FrameHeader.SrcAddr += uint32(macPayload[2]) << 8
		dataPayload.FrameHeader.SrcAddr += uint32(macPayload[3]) << 16
		dataPayload.FrameHeader.DstAddr = 0
		offset = 4
	}

	dataPayload.FrameHeader.FrameCtrl = WanFrameCtrl{Rfu: macPayload[offset] & 0x01, SubPktFlag: (macPayload[offset] >> 1) & 0x01, RetransFlag: (macPayload[offset] >> 2) & 0x01, FOptsNum: (macPayload[offset] >> 3) & 0x0F, Ack: (macPayload[offset] >> 7) & 0x01}
	dataPayload.FrameHeader.FrameCnt = macPayload[offset+1]
	offset += 2

	if dataPayload.FrameHeader.FrameCtrl.SubPktFlag == 1 {
		dataPayload.FrameHeader.SubPkt = SubPkt{Num: macPayload[offset] & 0x0F, Idx: (macPayload[offset] >> 4) & 0x0F}
		offset++
	} else {
		dataPayload.FrameHeader.SubPkt = SubPkt{1, 1}
	}
	if dataPayload.FrameHeader.FrameCtrl.RetransFlag == 1 {
		dataPayload.FrameHeader.Retrans = Retrans{Num: macPayload[offset] & 0x0F, Idx: (macPayload[offset] >> 4) & 0x0F}
		offset++
	} else {
		dataPayload.FrameHeader.Retrans = Retrans{Num: 1, Idx: 0}
	}
	dataPayload.FrameHeader.SendCtrl = SendCtrl{Ack: macPayload[offset] & 0x0F, TxPowerIdx: (macPayload[offset] >> 4) & 0x0F}
	offset++

	if dataPayload.FrameHeader.SubPkt.Idx == 1 {
		if macPayloadLen >= offset+3 {
			dataPayload.Port = macPayload[offset]
			dataPayload.PayloadLen = uint16(macPayload[offset+1]) + uint16(macPayload[offset+2])<<8
			offset += 3
		} else {
			return nil, fmt.Errorf("MAC数据报文Payload长度错误(%s)", strings.ToUpper(hex.EncodeToString(macPayload)))
		}
	}
	dataPayload.Payload = macPayload[offset:]

	return &dataPayload, nil
}

// EncodeWanAck
func (ep *ExchangeProcess) EncodeWanAck(tmlInfo *common.TerminalInfo, slotCfg []byte, ackValue uint8, frameCnt uint8) string {
	buf := bytes.Buffer{}
	macHeader := WanMacHeader{
		Part1: WanMacHeaderPart1{Version: tmlInfo.JoinInfo.JoinVer, DevType: uint8(MAC_MULTIANT_GATEWAY), FrameType: uint8(UNCONFIRM_DATA)},
		Part2: WanMacHeaderPart2{HopCnt: 0, HopLimit: 3, QosTtl: 0, QosPri: 0},
		Part3: WanMacHeaderPart3{Rfu: 0, PowerCtrl: uint8(OPEN_POWER_CTRL), NwkMode: uint8(MAC_WAN), AddrMode: tmlInfo.BasicInfo.AddrMode, SecurityMode: tmlInfo.BasicInfo.SecurityMode},
	}
	frameHeader := WanDataFrameHeader{
		SrcAddr:   0,
		DstAddr:   0,
		FrameCtrl: WanFrameCtrl{Rfu: 0, SubPktFlag: 0, RetransFlag: 0, FOptsNum: 0, Ack: 1},
		FrameCnt:  frameCnt,
		SubPkt:    SubPkt{Num: 1, Idx: 1},
		Retrans:   Retrans{Num: 1, Idx: 0},
		SendCtrl:  SendCtrl{Ack: ackValue, TxPowerIdx: 0},
	}
	if bytes.Equal(slotCfg, []byte{0x10, 0x11}) {
		macHeader.Part3.NwkMode = uint8(MAC_SATELLITE)
	}

	// WanMacHeader
	buf.WriteByte(macHeader.Part1.ToByte())
	buf.WriteByte(macHeader.Part2.ToByte())
	buf.WriteByte(macHeader.Part3.ToByte())
	// DataFrameHeader
	if tmlInfo.BasicInfo.AddrMode == uint8(ADDR_SHORT) {
		buf.WriteByte(byte(tmlInfo.BasicInfo.NwkAddr & 0xFF))        // 低字节
		buf.WriteByte(byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF)) // 中字节
		buf.WriteByte(byte(tmlInfo.BasicInfo.NwkId & 0xFF))          // 高字节
	} else {
		buf.WriteByte(byte((tmlInfo.BasicInfo.NwkId >> 8) & 0xFF))
		buf.WriteByte(byte(tmlInfo.BasicInfo.NwkAddr & 0xFF))        // 低字节
		buf.WriteByte(byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF)) // 中字节
		buf.WriteByte(byte(tmlInfo.BasicInfo.NwkId & 0xFF))          // 高字节
	}
	buf.WriteByte(frameHeader.FrameCtrl.ToByte())
	buf.WriteByte(frameHeader.FrameCnt)
	buf.WriteByte(frameHeader.SendCtrl.ToByte())
	buf.WriteByte(0)
	buf.WriteByte(0)
	buf.WriteByte(0)

	return fmt.Sprintf("{\"tdd\":255,\"rate\":%d,\"slot\":3,\"msg\":\"%s\"}", tmlInfo.JoinInfo.RateIdx, base64.StdEncoding.EncodeToString(buf.Bytes()))
}

// EncodeWanData
func (ep *ExchangeProcess) EncodeWanData(tmlInfo *common.TerminalInfo, slotCfg []byte, confirm, loopBack bool, qosTtl, qosPri, ackFlag, ackValue, frameCnt, port uint8, payload []byte, mic [2]byte, brdFreqFlag bool) []string {
	payloadLen := len(payload)
	singlePktLen := WAN_HEADER_LEN + payloadLen
	sendLenMax := int(tmlInfo.JoinInfo.DownLen)
	macHeader := WanMacHeader{
		Part1: WanMacHeaderPart1{Version: 0, DevType: uint8(MAC_MULTIANT_GATEWAY)},
		Part2: WanMacHeaderPart2{HopCnt: 0, HopLimit: 3, QosTtl: qosTtl, QosPri: qosPri},
		Part3: WanMacHeaderPart3{Rfu: 0, PowerCtrl: uint8(OPEN_POWER_CTRL), NwkMode: uint8(MAC_WAN), AddrMode: tmlInfo.BasicInfo.AddrMode, SecurityMode: tmlInfo.BasicInfo.SecurityMode},
	}
	frameHeader := WanDataFrameHeader{
		SrcAddr:   0,
		FrameCtrl: WanFrameCtrl{Rfu: 0, SubPktFlag: 0, RetransFlag: 0, FOptsNum: 0, Ack: ackFlag},
		FrameCnt:  frameCnt,
		SubPkt:    SubPkt{Num: 1, Idx: 1},
		Retrans:   Retrans{Num: 1, Idx: 0},
		SendCtrl:  SendCtrl{Ack: ackValue, TxPowerIdx: 0},
	}
	if bytes.Equal(slotCfg, []byte{0x10, 0x11}) {
		macHeader.Part3.NwkMode = uint8(MAC_SATELLITE)
	}
	tdd := 255
	if brdFreqFlag {
		tdd = 0
	}

	if confirm {
		macHeader.Part1.FrameType = uint8(CONFIRM_DATA)
	} else if loopBack {
		macHeader.Part1.FrameType = uint8(LOOPBACK_REQUEST)
	} else {
		macHeader.Part1.FrameType = uint8(UNCONFIRM_DATA)
	}
	if tmlInfo.BasicInfo.AddrMode == uint8(ADDR_SHORT) {
		singlePktLen--
	}
	if (tmlInfo.BasicInfo.SecurityMode == uint8(MAC_MIC)) || (tmlInfo.BasicInfo.SecurityMode == uint8(MAC_MIC_TEA)) || (tmlInfo.BasicInfo.SecurityMode == uint8(MAC_MIC_AES)) {
		payload = append(payload, mic[:]...)
	} else {
		singlePktLen -= 2
	}

	if singlePktLen <= sendLenMax {
		buf := bytes.Buffer{}
		// WanMacHeader
		buf.WriteByte(macHeader.Part1.ToByte())
		buf.WriteByte(macHeader.Part2.ToByte())
		buf.WriteByte(macHeader.Part3.ToByte())
		// DataFrameHeader
		if tmlInfo.BasicInfo.AddrMode == uint8(ADDR_SHORT) {
			buf.WriteByte(byte(tmlInfo.BasicInfo.NwkAddr & 0xFF))        // 低字节
			buf.WriteByte(byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF)) // 中字节
			buf.WriteByte(byte(tmlInfo.BasicInfo.NwkId & 0xFF))          // 高字节
		} else {
			buf.WriteByte(byte((tmlInfo.BasicInfo.NwkId >> 8) & 0xFF))
			buf.WriteByte(byte(tmlInfo.BasicInfo.NwkAddr & 0xFF))        // 低字节
			buf.WriteByte(byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF)) // 中字节
			buf.WriteByte(byte(tmlInfo.BasicInfo.NwkId & 0xFF))          // 高字节
		}
		buf.WriteByte(frameHeader.FrameCtrl.ToByte())
		buf.WriteByte(frameHeader.FrameCnt)
		buf.WriteByte(frameHeader.SendCtrl.ToByte())
		buf.WriteByte(port)
		buf.WriteByte(uint8(payloadLen))
		buf.WriteByte(uint8(payloadLen >> 8))
		buf.Write(payload[:])

		return []string{fmt.Sprintf("{\"tdd\":%d,\"rate\":%d,\"slot\":3,\"msg\":\"%s\"}", tdd, tmlInfo.JoinInfo.RateIdx, base64.StdEncoding.EncodeToString(buf.Bytes()))}
	} else {
		firstPayloadLen := sendLenMax - (WAN_HEADER_LEN - 2 + 1)
		middlePayloadLen := sendLenMax - (WAN_HEADER_LEN - 5 + 1)
		sendPayloadMax := firstPayloadLen + middlePayloadLen*14
		if (tmlInfo.BasicInfo.SecurityMode == uint8(MAC_MIC)) || (tmlInfo.BasicInfo.SecurityMode == uint8(MAC_MIC_TEA)) || (tmlInfo.BasicInfo.SecurityMode == uint8(MAC_MIC_AES)) {
			sendPayloadMax -= 2
		}
		multiPktNum := (len(payload)-firstPayloadLen+middlePayloadLen-1)/middlePayloadLen + 1
		if (payloadLen <= 2048) && (payloadLen <= sendPayloadMax) {
			macDatas := []string{}
			frameHeader.FrameCtrl.SubPktFlag = 1
			frameHeader.SubPkt.Num = uint8(multiPktNum)

			for frameHeader.SubPkt.Idx = 1; frameHeader.SubPkt.Idx <= frameHeader.SubPkt.Num; frameHeader.SubPkt.Idx++ {
				buf := bytes.Buffer{}
				// WanMacHeader
				buf.WriteByte(macHeader.Part1.ToByte())
				buf.WriteByte(macHeader.Part2.ToByte())
				buf.WriteByte(macHeader.Part3.ToByte())
				// DataFrameHeader
				if tmlInfo.BasicInfo.AddrMode == uint8(ADDR_SHORT) {
					buf.WriteByte(byte(tmlInfo.BasicInfo.NwkAddr & 0xFF))        // 低字节
					buf.WriteByte(byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF)) // 中字节
					buf.WriteByte(byte(tmlInfo.BasicInfo.NwkId & 0xFF))          // 高字节
				} else {
					buf.WriteByte(byte((tmlInfo.BasicInfo.NwkId >> 8) & 0xFF))
					buf.WriteByte(byte(tmlInfo.BasicInfo.NwkAddr & 0xFF))        // 低字节
					buf.WriteByte(byte((tmlInfo.BasicInfo.NwkAddr >> 8) & 0xFF)) // 中字节
					buf.WriteByte(byte(tmlInfo.BasicInfo.NwkId & 0xFF))          // 高字节
				}
				if frameHeader.SubPkt.Idx > 1 {
					frameHeader.FrameCtrl.Ack = 0
					frameHeader.SendCtrl.Ack = 0
				}
				buf.WriteByte(frameHeader.FrameCtrl.ToByte())
				buf.WriteByte(frameHeader.FrameCnt)
				buf.WriteByte(frameHeader.SubPkt.ToByte())
				buf.WriteByte(frameHeader.SendCtrl.ToByte())
				if frameHeader.SubPkt.Idx == 1 {
					buf.WriteByte(port)
					buf.WriteByte(uint8(payloadLen))
					buf.WriteByte(uint8(payloadLen >> 8))
					buf.Write(payload[:firstPayloadLen])
				} else if frameHeader.SubPkt.Idx == frameHeader.SubPkt.Num {
					buf.Write(payload[(firstPayloadLen + (int(frameHeader.SubPkt.Idx)-2)*middlePayloadLen):])
				} else {
					buf.Write(payload[(firstPayloadLen + (int(frameHeader.SubPkt.Idx)-2)*middlePayloadLen):(firstPayloadLen + (int(frameHeader.SubPkt.Idx)-1)*middlePayloadLen)])
				}
				macDatas = append(macDatas, fmt.Sprintf("{\"tdd\":%d,\"rate\":%d,\"slot\":3,\"msg\":\"%s\"}", tdd, tmlInfo.JoinInfo.RateIdx, base64.StdEncoding.EncodeToString(buf.Bytes())))
			}

			return macDatas
		} else {
			return []string{}
		}
	}
}

// generateWanFreq
func (ep *ExchangeProcess) generateWanFreq(freqMajor, freqMinor uint8) int {
	freq := 0

	switch freqMajor {
	case 1:
		freq = 470300000
	case 2:
		freq = 472800000
	case 3:
		freq = 470800000
	case 4:
		freq = 473300000
	case 5:
		freq = 471300000
	case 6:
		freq = 473800000
	case 7:
		freq = 471800000
	case 8:
		freq = 474300000
	case 9:
		freq = 472300000
	default:
		freq = 474800000
	}
	freq = freq + (int(freqMinor)-1)*5000000 + common.WAN_FREQ_OFFSET

	return freq
}

// encodeWanBroadcastSlotByte
func (ep *ExchangeProcess) encodeWanBroadcastSlotByte(gwInfo *common.GatewayInfo) []byte {
	buf := bytes.Buffer{}
	macHeader := WanMacHeader{
		Part1: WanMacHeaderPart1{Version: 0, DevType: uint8(MAC_MULTIANT_GATEWAY), FrameType: uint8(BROADCAST)},
		Part2: WanMacHeaderPart2{HopCnt: 0, HopLimit: 3, QosTtl: 0, QosPri: 0},
		Part3: WanMacHeaderPart3{Rfu: 0, PowerCtrl: uint8(OPEN_POWER_CTRL), NwkMode: uint8(MAC_WAN), AddrMode: uint8(ADDR_LONG), SecurityMode: uint8(MAC_SECURITY_NONE)}}
	if bytes.Equal(gwInfo.BasicInfo.SlotCfg, []byte{0x10, 0x11}) {
		macHeader.Part3.NwkMode = uint8(MAC_SATELLITE)
	}
	frameHeader := WanBroadcastFrameHeader{
		TddNum:     gwInfo.BasicInfo.TddNum,
		TddIdx:     0,
		FreqNum:    0,
		AccessCtrl: AccessCtrl{RateNum: gwInfo.BasicInfo.RateNum - 1, FreqGroupNum: 0, MultiAccessIdx: 0, MultiAccessNum: 0},
		RateCtrl: RateCtrl{Part1: RateCtrlPart1{gwInfo.BasicInfo.RateMode2, gwInfo.BasicInfo.RateMode1},
			Part2: RateCtrlPart2{gwInfo.BasicInfo.RateMode4, gwInfo.BasicInfo.RateMode3}},
		TestCtrl: TestCtrl{gwInfo.SlotUseInfo.TestMode, 0},
		Rfu1:     0,
		Rfu2:     0,
	}
	if gwInfo.SlotUseInfo.TestMode == 2 {
		frameHeader.TddNum = TEST_TDD_NUM
	}

	if gwInfo.BasicInfo.RateMode1 < 7 {
		frameHeader.PacketNum1 = PacketNum{uint8((gwInfo.BasicInfo.DownlinkLen1 + WAN_HEADER_LEN - 1) / WAN_LOW_PACKET_LEN), uint8((gwInfo.BasicInfo.UplinkLen1 + WAN_HEADER_LEN - 1) / WAN_LOW_PACKET_LEN)}
	} else {
		frameHeader.PacketNum1 = PacketNum{uint8((gwInfo.BasicInfo.DownlinkLen1 + WAN_HEADER_LEN - 1) / WAN_HIGH_PACKET_LEN), uint8((gwInfo.BasicInfo.UplinkLen1 + WAN_HEADER_LEN - 1) / WAN_HIGH_PACKET_LEN)}
	}
	if gwInfo.BasicInfo.RateMode2 < 7 {
		frameHeader.PacketNum2 = PacketNum{uint8((gwInfo.BasicInfo.DownlinkLen2 + WAN_HEADER_LEN - 1) / WAN_LOW_PACKET_LEN), uint8((gwInfo.BasicInfo.UplinkLen2 + WAN_HEADER_LEN - 1) / WAN_LOW_PACKET_LEN)}
	} else {
		frameHeader.PacketNum2 = PacketNum{uint8((gwInfo.BasicInfo.DownlinkLen2 + WAN_HEADER_LEN - 1) / WAN_HIGH_PACKET_LEN), uint8((gwInfo.BasicInfo.UplinkLen2 + WAN_HEADER_LEN - 1) / WAN_HIGH_PACKET_LEN)}
	}
	if gwInfo.BasicInfo.RateMode3 < 7 {
		frameHeader.PacketNum3 = PacketNum{uint8((gwInfo.BasicInfo.DownlinkLen3 + WAN_HEADER_LEN - 1) / WAN_LOW_PACKET_LEN), uint8((gwInfo.BasicInfo.UplinkLen3 + WAN_HEADER_LEN - 1) / WAN_LOW_PACKET_LEN)}
	} else {
		frameHeader.PacketNum3 = PacketNum{uint8((gwInfo.BasicInfo.DownlinkLen3 + WAN_HEADER_LEN - 1) / WAN_HIGH_PACKET_LEN), uint8((gwInfo.BasicInfo.UplinkLen3 + WAN_HEADER_LEN - 1) / WAN_HIGH_PACKET_LEN)}
	}
	if gwInfo.BasicInfo.RateMode4 < 7 {
		frameHeader.PacketNum4 = PacketNum{uint8((gwInfo.BasicInfo.DownlinkLen4 + WAN_HEADER_LEN - 1) / WAN_LOW_PACKET_LEN), uint8((gwInfo.BasicInfo.UplinkLen4 + WAN_HEADER_LEN - 1) / WAN_LOW_PACKET_LEN)}
	} else {
		frameHeader.PacketNum4 = PacketNum{uint8((gwInfo.BasicInfo.DownlinkLen4 + WAN_HEADER_LEN - 1) / WAN_HIGH_PACKET_LEN), uint8((gwInfo.BasicInfo.UplinkLen4 + WAN_HEADER_LEN - 1) / WAN_HIGH_PACKET_LEN)}
	}

	// WanMacHeader
	buf.WriteByte(macHeader.Part1.ToByte())
	buf.WriteByte(macHeader.Part2.ToByte())
	buf.WriteByte(macHeader.Part3.ToByte())
	// WanBroadcastFrameHeader
	buf.WriteByte(frameHeader.TddNum)
	buf.WriteByte(frameHeader.TddIdx)
	buf.WriteByte(frameHeader.FreqNum)
	buf.WriteByte(frameHeader.AccessCtrl.ToByte())
	buf.WriteByte(frameHeader.RateCtrl.Part1.ToByte())
	buf.WriteByte(frameHeader.RateCtrl.Part2.ToByte())
	buf.WriteByte(frameHeader.PacketNum1.ToByte())
	buf.WriteByte(frameHeader.PacketNum2.ToByte())
	buf.WriteByte(frameHeader.PacketNum3.ToByte())
	buf.WriteByte(frameHeader.PacketNum4.ToByte())
	buf.WriteByte(frameHeader.TestCtrl.ToByte())
	buf.WriteByte(frameHeader.Rfu1)
	buf.WriteByte(frameHeader.Rfu2)

	return buf.Bytes()
}
