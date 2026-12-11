package excproc

import (
	"encoding/binary"
	"fmt"
)

const WAN_HEADER_LEN = 15 // MHDR(3) + Addr(4) + FCtrl(1) + FCnt(1) + SendCtrl(1) + Fport(1) + PayLoadLen(2) + MIC(2)
const WAN_LOW_PACKET_LEN = 26
const WAN_HIGH_PACKET_LEN = 40

type NwkMode uint8

const (
	MAC_LAN       NwkMode = iota // LAN网络
	MAC_WAN                      // WAN网络
	MAC_SATELLITE                // 卫星网络
	MAC_MESH                     // MESH网络
)

type PowerCtrl uint8

const (
	OPEN_POWER_CTRL  PowerCtrl = iota // 开环功控
	CLOSE_POWER_CTRL                  // 闭环功控
)

/***************************** WanMacHeader ********************************/
// WanMacHeaderPart1 结构体
type WanMacHeaderPart1 struct {
	Version   uint8 // 2bit 版本号
	DevType   uint8 // 2bit 设备类型
	FrameType uint8 // 4bit 帧类型
}

func (p WanMacHeaderPart1) ToByte() byte {
	return (p.Version & 0x03) | ((p.DevType & 0x03) << 2) | ((p.FrameType & 0x0F) << 4)
}

// WanMacHeaderPart2 结构体
type WanMacHeaderPart2 struct {
	HopCnt   uint8 // 2bit 当前跳数
	HopLimit uint8 // 2bit 最大跳数
	QosTtl   uint8 // 2bit QoS生存时间等级
	QosPri   uint8 // 2bit QoS优先级
}

func (p WanMacHeaderPart2) ToByte() byte {
	return (p.HopCnt & 0x03) | ((p.HopLimit & 0x03) << 2) | ((p.QosTtl & 0x03) << 4) | ((p.QosPri & 0x03) << 6)
}

// WanMacHeaderPart3 结构体
type WanMacHeaderPart3 struct {
	Rfu          uint8 // 1bit 保留
	PowerCtrl    uint8 // 1bit 功控类型
	NwkMode      uint8 // 2bit 网络模式
	AddrMode     uint8 // 1bit 地址模式
	SecurityMode uint8 // 3bit 安全模式
}

func (p WanMacHeaderPart3) ToByte() byte {
	return (p.Rfu & 0x01) | ((p.PowerCtrl & 0x01) << 1) | ((p.NwkMode & 0x03) << 2) | ((p.AddrMode & 0x01) << 4) | ((p.SecurityMode & 0x07) << 5)
}

// WanMacHeader 结构体
type WanMacHeader struct {
	Part1 WanMacHeaderPart1
	Part2 WanMacHeaderPart2
	Part3 WanMacHeaderPart3
}

/***************************** WanMacJoinRequest ********************************/
// DevicePower 结构体
type DevicePower struct {
	Rfu        uint8 // 6bit 保留
	PowerClass uint8 // 2bit 功率等级。0-正常功率设备，1-功率提升4dB设备，2-功率提升8dB设备，3-功率提升12dB设备
}

// WanJoinRequestPayload 结构体
type WanJoinRequestPayload struct {
	Capacity    DeviceCapacity
	DeviceEui   [8]byte
	DeviceNonce [2]byte
	Power       DevicePower
}

// WanMacJoinRequest 结构体
type WanMacJoinRequest struct {
	MacHeader WanMacHeader
	Payload   WanJoinRequestPayload
}

/***************************** WanMacJoinAccept ********************************/
// ResCtrl 结构体
type ResCtrl struct {
	Rfu          uint8 // 2bit 保留
	PowerIdx     uint8 // 4bit 功率序号
	FreqGroupIdx uint8 // 2bit 频域分组序号
}

func (r ResCtrl) ToByte() byte {
	return (r.Rfu & 0x03) | ((r.PowerIdx & 0x0F) << 2) | ((r.FreqGroupIdx & 0x03) << 6)
}

// ResRate 结构体
type ResRate struct {
	Rfu      uint8 // 4bit 保留
	RateMode uint8 // 4bit 功率序号
}

func (r ResRate) ToByte() byte {
	return (r.Rfu & 0x0F) | ((r.RateMode & 0x0F) << 4)
}

// ResCfg 结构体
type ResCfg struct {
	TddNum         uint8   // TDD总数
	UplinkTddIdx   uint8   // 上行TDD序号
	DownlinkTddIdx uint8   // 下行TDD序号
	FreqIdx        uint8   // 指定频点序号
	ResCtrl        ResCtrl // 资源控制
	ResRate        ResRate // 资源速率
	Rfu            uint8   // 保留
}

// WanJoinAcceptPayload 结构体
type WanJoinAcceptPayload struct {
	Result    JoinResult
	DeviceEui [8]byte
	JoinNonce [3]byte
	NwkId     uint8
	NwkAddr   uint32
	ResCfg    ResCfg
}

// WanMacJoinAccept 结构体
type WanMacJoinAccept struct {
	MacHeader WanMacHeader
	Payload   WanJoinAcceptPayload
}

/***************************** WanMacDisassociation ********************************/
// WanMacDisassociation 结构体
type WanMacDisassociation struct {
	MacHeader WanMacHeader
	Payload   DisassociationPayload
}

/***************************** WanMacData ********************************/
// WanFrameCtrl 结构体
type WanFrameCtrl struct {
	Rfu         uint8 // 1bit 保留
	SubPktFlag  uint8 // 1bit 分包域标示
	RetransFlag uint8 // 1bit 重传域标示
	FOptsNum    uint8 // 4bit 扩展信息数量
	Ack         uint8 // 1bit 确认标示
}

func (f WanFrameCtrl) ToByte() byte {
	return (f.Rfu & 0x01) | ((f.SubPktFlag & 0x01) << 1) | ((f.RetransFlag & 0x01) << 2) | ((f.FOptsNum & 0x0F) << 3) | ((f.Ack & 0x01) << 7)
}

// SendCtrl
type SendCtrl struct {
	Ack        uint8 // 4bit ACK
	TxPowerIdx uint8 // 4bit 发射功率，-40+TxPowerIdx*4
}

func (s SendCtrl) ToByte() byte {
	return (s.TxPowerIdx << 4) | (s.Ack & 0x0F)
}

// AccessCtrl 结构体
type AccessCtrl struct {
	RateNum        uint8 // 2bit 速率个数
	FreqGroupNum   uint8 // 2bit 频域分组总数
	MultiAccessIdx uint8 // 2bit 当前多址的序号
	MultiAccessNum uint8 // 2bit 多址接入的总数
}

func (a AccessCtrl) ToByte() byte {
	return (a.RateNum & 0x03) | ((a.FreqGroupNum & 0x03) << 2) | ((a.MultiAccessIdx & 0x03) << 4) | ((a.MultiAccessNum & 0x03) << 6)
}

// RateCtrl 结构体
type RateCtrl struct {
	Part1 RateCtrlPart1
	Part2 RateCtrlPart2
}

// RateCtrlPart1 结构体
type RateCtrlPart1 struct {
	RateMode2 uint8 // 4bit 速率模式2
	RateMode1 uint8 // 4bit 速率模式1
}

func (r RateCtrlPart1) ToByte() byte {
	return (r.RateMode2 & 0x0F) | ((r.RateMode1 & 0x0F) << 4)
}

// RateCtrlPart2 结构体
type RateCtrlPart2 struct {
	RateMode4 uint8 // 4bit 速率模式4
	RateMode3 uint8 // 4bit 速率模式3
}

func (r RateCtrlPart2) ToByte() byte {
	return (r.RateMode4 & 0x0F) | ((r.RateMode3 & 0x0F) << 4)
}

// PacketNum 结构体
type PacketNum struct {
	DownlinkNum uint8 // 4bit 下行包块个数
	UplinkNum   uint8 // 4bit 上行包块个数
}

func (p PacketNum) ToByte() byte {
	return (p.DownlinkNum & 0x0F) | ((p.UplinkNum & 0x0F) << 4)
}

// TestCtrl 结构体
type TestCtrl struct {
	Mode    uint8 // 4bit 测试模式
	Version uint8 // 4bit 测试版本
}

func (p TestCtrl) ToByte() byte {
	return (p.Mode & 0x0F) | ((p.Version & 0x0F) << 4)
}

// WanBroadcastFrameHeader 结构体
type WanBroadcastFrameHeader struct {
	TddNum     uint8      // TDD总数
	TddIdx     uint8      // TDD序号
	FreqNum    uint8      // 指定频点总数
	AccessCtrl AccessCtrl // 多址接入控制
	RateCtrl   RateCtrl   // 速率模式控制
	PacketNum1 PacketNum  // 速率模式1的包块个数
	PacketNum2 PacketNum  // 速率模式2的包块个数
	PacketNum3 PacketNum  // 速率模式3的包块个数
	PacketNum4 PacketNum  // 速率模式4的包块个数
	TestCtrl   TestCtrl   // 测试控制
	Rfu1       uint8      // 保留
	Rfu2       uint8      // 保留
}

// WanDataFrameHeader 结构体
type WanDataFrameHeader struct {
	SrcAddr   uint32
	DstAddr   uint32
	FrameCtrl WanFrameCtrl
	FrameCnt  uint8
	SubPkt    SubPkt
	Retrans   Retrans
	SendCtrl  SendCtrl
}

// WanBroadcastPayload 结构体
type WanBroadcastPayload struct {
	FrameHeader WanBroadcastFrameHeader
	Payload     []byte
}

// WanMacBroadcast 结构体
type WanMacBroadcast struct {
	MacHeader WanMacHeader
	Payload   WanBroadcastPayload
}

// WanDataPayload 结构体
type WanDataPayload struct {
	FrameHeader WanDataFrameHeader
	Port        uint8
	PayloadLen  uint16
	Payload     []byte
}

// WanMacData 结构体
type WanMacData struct {
	MacHeader WanMacHeader
	Payload   WanDataPayload
}

func DecodeWanBytePrint(macByte []byte) {
	fmt.Printf("%#v\n", macByte)
	if len(macByte) > 3 {
		var frameType FrameType = FrameType((macByte[0] >> 4) & 0x0F)
		fmt.Printf("MHDR.FrameType:%v\n", frameType)
		var devType DeviceType = DeviceType((macByte[0] >> 2) & 0x03)
		fmt.Printf("MHDR.DevType:%v\n", devType)
		fmt.Printf("MHDR.Version:%d\n", macByte[0]&0x03)
		fmt.Printf("MHDR.HopLimit:%d\n", (macByte[1]>>2)&0x03)
		fmt.Printf("MHDR.HopCnt:%d\n", macByte[1]&0x03)
		fmt.Printf("MHDR.QosPri:%d\n", (macByte[1]>>6)&0x03)
		fmt.Printf("MHDR.QosTtl:%d\n", (macByte[1]>>4)&0x03)
		var securityMode SecurityMode = SecurityMode((macByte[2] >> 5) & 0x07)
		fmt.Printf("MHDR.SecurityMode:%v\n", securityMode)
		var addrMode AddrMode = AddrMode((macByte[2] >> 4) & 0x01)
		fmt.Printf("MHDR.AddrMode:%v\n", addrMode)
		var nwkMode NwkMode = NwkMode((macByte[2] >> 2) & 0x03)
		fmt.Printf("MHDR.NwkMode:%v\n", nwkMode)
		var powerCtrl PowerCtrl = PowerCtrl((macByte[2] >> 1) & 0x01)
		fmt.Printf("MHDR.PowerCtrl:%v\n", powerCtrl)
		fmt.Printf("MHDR.RFU:%d\n", macByte[2]&0x01)

		switch frameType {
		case JOIN_REQUEST:
			decodeWanJoinRequest(macByte[3:])
		case JOIN_ACCEPT:
			decodeWanJoinAccept(macByte[3:])
		case DISASSOCIATION:
			decodeWanDisassociation(macByte[3:])
		case BROADCAST:
			decodeWanBroadcast(macByte[3:])
		case CONFIRM_DATA, UNCONFIRM_DATA, LOOPBACK_REQUEST, LOOPBACK_RESPONSE:
			decodeWanData(macByte[3:], addrMode, frameType, ((securityMode == MAC_MIC) || (securityMode == MAC_MIC_TEA) || (securityMode == MAC_MIC_AES)))
		default:
		}
	}
}

func decodeWanJoinRequest(macPayload []byte) {
	if len(macPayload) >= 12 {
		fmt.Printf("MACPayload.Capacity.JoinType:%d\n", (macPayload[0]>>6)&0x03)
		fmt.Printf("MACPayload.Capacity.ResNum:%d\n", (macPayload[0]>>2)&0x0F)
		fmt.Printf("MACPayload.Capacity.RFU:%d\n", macPayload[0]&0x03)
		fmt.Printf("MACPayload.DevEUI:")
		for i := 0; i < 8; i++ {
			fmt.Printf("%02X", macPayload[8-i])
		}
		fmt.Printf("\n")
		fmt.Printf("MACPayload.DevNonce:%02X%02X\n", macPayload[10], macPayload[9])
		fmt.Printf("MACPayload.DevPower.PowerClass:%d\n", (macPayload[11]>>6)&0x03)
		fmt.Printf("MACPayload.DevPower.RFU:%d\n", (macPayload[11]>>2)&0x3F)
	}
}

func decodeWanJoinAccept(macPayload []byte) {
	if len(macPayload) >= 23 {
		if ((macPayload[0] >> 7) & 0x01) > 0 {
			fmt.Printf("MACPayload.JoinResult.Status:JOIN_FAILED\n")
		} else {
			fmt.Printf("MACPayload.JoinResult.Status:JOIN_SUCCESS\n")
		}
		var addrMode AddrMode = AddrMode((macPayload[0] >> 6) & 0x01)
		fmt.Printf("MACPayload.JoinResult.AddrMode:%v\n", addrMode)
		fmt.Printf("MACPayload.JoinResult.ResNum:%d\n", (macPayload[0]>>2)&0x0F)
		fmt.Printf("MACPayload.JoinResult.RFU:%d\n", macPayload[0]&0x03)
		fmt.Printf("MACPayload.DevEUI:")
		for i := 0; i < 8; i++ {
			fmt.Printf("%02X", macPayload[8-i])
		}
		fmt.Printf("\n")
		fmt.Printf("MACPayload.JoinNonce:%02X%02X%02X\n", macPayload[11], macPayload[10], macPayload[9])
		fmt.Printf("MACPayload.NwkID:%02X\n", macPayload[12])
		fmt.Printf("MACPayload.NwkAddr:%02X%02X%02X\n", macPayload[15], macPayload[14], macPayload[13])
		fmt.Printf("MACPayload.ResCfg.TddNum:%d\n", macPayload[16])
		fmt.Printf("MACPayload.ResCfg.UplinkTddIdx:%d\n", macPayload[17])
		fmt.Printf("MACPayload.ResCfg.DownlinkTddIdx:%d\n", macPayload[18])
		fmt.Printf("MACPayload.ResCfg.FreqIdx:%d\n", macPayload[19])
		fmt.Printf("MACPayload.ResCfg.ResCtrl.FreqGroupIdx:%d\n", (macPayload[20]>>6)&0x03)
		fmt.Printf("MACPayload.ResCfg.ResCtrl.PowerIdx:%d\n", (macPayload[20]>>2)&0x0F)
		fmt.Printf("MACPayload.ResCfg.ResCtrl.Rfu:%d\n", macPayload[20]&0x03)
		fmt.Printf("MACPayload.ResCfg.ResCtrl.RateMode:%d\n", (macPayload[21]>>4)&0x0F)
		fmt.Printf("MACPayload.ResCfg.ResCtrl.Rfu:%d\n", macPayload[21]&0x0F)
		fmt.Printf("MACPayload.ResCfg.Rfu:%d\n", macPayload[22])
	}
}

func decodeWanDisassociation(macPayload []byte) {
	if len(macPayload) >= 9 {
		fmt.Printf("MACPayload.DevEUI:")
		for i := 0; i < 8; i++ {
			fmt.Printf("%02X", macPayload[7-i])
		}
		fmt.Printf("\n")

		var leaveMode LeaveMode = LeaveMode((macPayload[8] >> 6) & 0x03)
		fmt.Printf("MACPayload.Status.LeaveMode:%v\n", leaveMode)
		fmt.Printf("MACPayload.Status.RFU:%d\n", macPayload[8]&0x3F)
	}
}

func decodeWanBroadcast(macPayload []byte) {
	if len(macPayload) >= 13 {
		fmt.Printf("MACPayload.TddNum:%d\n", macPayload[0])
		fmt.Printf("MACPayload.TddIdx:%d\n", macPayload[1])
		fmt.Printf("MACPayload.FreqNum:%d\n", macPayload[2])
		fmt.Printf("MACPayload.AccessCtrl.MultiAccessNum:%d\n", (macPayload[3]>>6)&0x03)
		fmt.Printf("MACPayload.AccessCtrl.MultiAccessIdx:%d\n", (macPayload[3]>>4)&0x03)
		fmt.Printf("MACPayload.AccessCtrl.FreqGroupNum:%d\n", (macPayload[3]>>2)&0x03)
		fmt.Printf("MACPayload.AccessCtrl.RateNum:%d\n", macPayload[3]&0x03)
		fmt.Printf("MACPayload.RateCtrl.RateMode1:%d\n", (macPayload[4]>>4)&0x0F)
		fmt.Printf("MACPayload.RateCtrl.RateMode2:%d\n", macPayload[4]&0x0F)
		fmt.Printf("MACPayload.RateCtrl.RateMode3:%d\n", (macPayload[5]>>4)&0x0F)
		fmt.Printf("MACPayload.RateCtrl.RateMode4:%d\n", macPayload[5]&0x0F)
		fmt.Printf("MACPayload.PacketNum1.DownlinkNum:%d\n", macPayload[6]&0x0F)
		fmt.Printf("MACPayload.PacketNum1.UplinkNum:%d\n", (macPayload[6]>>4)&0x0F)
		fmt.Printf("MACPayload.PacketNum2.DownlinkNum:%d\n", macPayload[7]&0x0F)
		fmt.Printf("MACPayload.PacketNum2.UplinkNum:%d\n", (macPayload[7]>>4)&0x0F)
		fmt.Printf("MACPayload.PacketNum3.DownlinkNum:%d\n", macPayload[8]&0x0F)
		fmt.Printf("MACPayload.PacketNum3.UplinkNum:%d\n", (macPayload[8]>>4)&0x0F)
		fmt.Printf("MACPayload.PacketNum4.DownlinkNum:%d\n", macPayload[9]&0x0F)
		fmt.Printf("MACPayload.PacketNum4.UplinkNum:%d\n", (macPayload[9]>>4)&0x0F)
		fmt.Printf("MACPayload.TestCtrl.Mode:%d\n", macPayload[10]&0x0F)
		fmt.Printf("MACPayload.TestCtrl.Version:%d\n", (macPayload[10]>>4)&0x0F)
		fmt.Printf("MACPayload.Rfu1:%d\n", macPayload[11])
		fmt.Printf("MACPayload.Rfu2:%d\n", macPayload[12])
		if len(macPayload) > 14 {
			fmt.Printf("MACPayload.Len:%d\n", macPayload[13])
			fmt.Printf("MACPayload.FPayload:")
			for i := 14; i < len(macPayload); i++ {
				fmt.Printf("%02X", macPayload[i])
			}
			fmt.Printf("\n")
		}
	}
}

func decodeWanData(macPayload []byte, addrMode AddrMode, frameType FrameType, micFlag bool) {
	offset := 0
	macPayloadLen := len(macPayload)
	if addrMode == ADDR_SHORT {
		if macPayloadLen >= 3 {
			addr := uint32(macPayload[0])
			addr += uint32(macPayload[1]) << 8
			addr += uint32(macPayload[2]) << 16
			fmt.Printf("MACPayload.Addr:%06X\n", addr)
			offset += 3
		} else {
			return
		}
	} else {
		if macPayloadLen >= 4 {
			addr := uint32(macPayload[0]) << 24
			addr += uint32(macPayload[1])
			addr += uint32(macPayload[2]) << 8
			addr += uint32(macPayload[3]) << 16
			fmt.Printf("MACPayload.Addr:%08X\n", addr)
			offset += 4
		} else {
			return
		}
	}

	if macPayloadLen >= offset+2 {
		fmt.Printf("MACPayload.FCtrl.ACK:%d\n", (macPayload[offset]>>7)&0x01)
		fmt.Printf("MACPayload.FCtrl.FOptsNum:%d\n", (macPayload[offset]>>3)&0x0F)
		fmt.Printf("MACPayload.FCtrl.RetransFlag:%d\n", (macPayload[offset]>>2)&0x01)
		fmt.Printf("MACPayload.FCtrl.SubPktFlag:%d\n", (macPayload[offset]>>1)&0x01)
		fmt.Printf("MACPayload.FCtrl.RFU:%d\n", macPayload[offset]&0x01)
		fmt.Printf("MACPayload.FCnt:%d\n", macPayload[offset+1])
		offset += 2
	} else {
		return
	}

	subPktFlag := (((macPayload[offset-2] >> 1) & 0x01) == 1)
	retransFlag := (((macPayload[offset-2] >> 2) & 0x01) == 1)
	firstSubPktFlag := true
	if macPayloadLen >= offset+3 {
		if subPktFlag {
			fmt.Printf("MACPayload.SubPkg.Idx:%d\n", (macPayload[offset]>>4)&0x0F)
			fmt.Printf("MACPayload.SubPkg.Num:%d\n", macPayload[offset]&0x0F)
			firstSubPktFlag = (((macPayload[offset] >> 4) & 0x0F) == 1)
			offset++
		}

		if retransFlag {
			fmt.Printf("MACPayload.Retrans.Idx:%d\n", (macPayload[offset]>>4)&0x0F)
			fmt.Printf("MACPayload.Retrans.Num:%d\n", macPayload[offset]&0x0F)
			offset++
		}

		fmt.Printf("MACPayload.SendCtrl.TxPowerIdx:%d\n", (macPayload[offset]>>4)&0x0F)
		fmt.Printf("MACPayload.SendCtrl.Ack:%d\n", macPayload[offset]&0x0F)
		offset++

		if macPayloadLen > offset {
			if firstSubPktFlag {
				fmt.Printf("MACPayload.FPort:%d\n", macPayload[offset])
				fmt.Printf("MACPayload.Len:%d\n", int(macPayload[offset+1])+int(macPayload[offset+2])<<8)
				offset += 3
			}
			if macPayloadLen > offset {
				fmt.Printf("MACPayload.FPayload:")
				for i := offset; i < macPayloadLen; i++ {
					fmt.Printf("%02X", macPayload[i])
				}
				fmt.Printf("\n")
			}
		}
	}
}

func (f NwkMode) String() string {
	switch f {
	case MAC_LAN:
		return "MAC_LAN"
	case MAC_WAN:
		return "MAC_WAN"
	case MAC_SATELLITE:
		return "MAC_SATELLITE"
	case MAC_MESH:
		return "MAC_MESH"
	default:
		return "UNKNOWN"
	}
}

func DecodeWanTestPrint(macByte []byte) {
	if len(macByte) > 3 {
		fmt.Printf("TestCtrl.Version:%d\n", (macByte[2]>>4)&0x0F)
		fmt.Printf("TestCtrl.Mode:%d\n", macByte[2]&0x0F)
		fmt.Printf("TestTurn:%d\n", macByte[3])
		switch macByte[2] & 0x0F {
		case 1:
			decodeWanOneTest(macByte[4:])
		case 2:
			decodeWanTwoTest(macByte[4:])
		case 3:
			decodeWanJoinTest(macByte[4:])
		case 4:
			decodeWanStabTest(macByte[4:])
		}
	}
}

func decodeWanOneTest(testPayload []byte) {
	if len(testPayload) >= 19 {
		fmt.Printf("SendDataNum:%d\n", binary.BigEndian.Uint32(testPayload[:4]))
		fmt.Printf("RecvBcnNum:%d\n", binary.BigEndian.Uint32(testPayload[4:8]))
		fmt.Printf("RecvBrdNum:%d\n", binary.BigEndian.Uint32(testPayload[8:12]))
		fmt.Printf("ContLossBcnNum:%d\n", testPayload[12])
		fmt.Printf("JoinNum:%d\n", testPayload[13])
		if testPayload[14] < 60 {
			fmt.Printf("BrdRssi:%d\n", testPayload[14])
		} else {
			fmt.Printf("BrdRssi:%d\n", int(testPayload[14])-256)
		}
		fmt.Printf("BrdSnr:%d\n", int8(testPayload[15]))
		fmt.Printf("BrdCfo:%d\n", int16(binary.BigEndian.Uint16(testPayload[16:18])))
		fmt.Printf("RateMode:%d\n", testPayload[18])
	}
}

func decodeWanTwoTest(testPayload []byte) {
	if len(testPayload) >= 25 {
		fmt.Printf("SendDataNum:%d\n", binary.BigEndian.Uint32(testPayload[:4]))
		fmt.Printf("RecvBcnNum:%d\n", binary.BigEndian.Uint32(testPayload[4:8]))
		fmt.Printf("RecvBrdNum:%d\n", binary.BigEndian.Uint32(testPayload[8:12]))
		fmt.Printf("ContLossBcnNum:%d\n", testPayload[12])
		fmt.Printf("JoinNum:%d\n", testPayload[13])
		if testPayload[14] < 60 {
			fmt.Printf("BrdRssi:%d\n", testPayload[14])
		} else {
			fmt.Printf("BrdRssi:%d\n", int(testPayload[14])-256)
		}
		fmt.Printf("BrdSnr:%d\n", int8(testPayload[15]))
		fmt.Printf("BrdCfo:%d\n", int16(binary.BigEndian.Uint16(testPayload[16:18])))
		fmt.Printf("RateMode:%d\n", testPayload[18])
		fmt.Printf("RecvDataNum:%d\n", binary.BigEndian.Uint32(testPayload[19:23]))
		if testPayload[14] < 60 {
			fmt.Printf("DataRssi:%d\n", testPayload[23])
		} else {
			fmt.Printf("DataRssi:%d\n", int(testPayload[23])-256)
		}
		fmt.Printf("DataSnr:%d\n", int8(testPayload[24]))
	}
}

func decodeWanJoinTest(testPayload []byte) {
	if len(testPayload) >= 16 {
		fmt.Printf("JoinNum:%d\n", testPayload[0])
		fmt.Printf("JoinSuccess:%d\n", testPayload[1])
		fmt.Printf("JoinAvgTime:%d\n", binary.BigEndian.Uint16(testPayload[2:4]))
		fmt.Printf("JoinMaxTime:%d\n", binary.BigEndian.Uint16(testPayload[4:6]))
		fmt.Printf("RecvBcnNum:%d\n", binary.BigEndian.Uint32(testPayload[6:10]))
		fmt.Printf("RecvBrdNum:%d\n", binary.BigEndian.Uint32(testPayload[10:14]))
		if testPayload[14] < 60 {
			fmt.Printf("BrdRssi:%d\n", testPayload[14])
		} else {
			fmt.Printf("BrdRssi:%d\n", int(testPayload[14])-256)
		}
		fmt.Printf("BrdSnr:%d\n", int8(testPayload[15]))
	}
}

func decodeWanStabTest(testPayload []byte) {
	if len(testPayload) >= 34 {
		fmt.Printf("SendDataNum:%d\n", binary.BigEndian.Uint32(testPayload[:4]))
		fmt.Printf("RecvDataNum:%d\n", binary.BigEndian.Uint32(testPayload[4:8]))
		fmt.Printf("OfflineNum:%d\n", testPayload[8])
		fmt.Printf("JoinNum:%d\n", testPayload[9])
		fmt.Printf("RecoveryMaxTime:%d\n", binary.BigEndian.Uint16(testPayload[10:12]))
		fmt.Printf("FrameNum:%d\n", binary.BigEndian.Uint32(testPayload[12:16]))
		fmt.Printf("RecvBcnNum:%d\n", binary.BigEndian.Uint32(testPayload[16:20]))
		fmt.Printf("RecvBrdNum:%d\n", binary.BigEndian.Uint32(testPayload[20:24]))
		if testPayload[24] < 60 {
			fmt.Printf("BrdRssi:%d\n", testPayload[24])
		} else {
			fmt.Printf("BrdRssi:%d\n", int(testPayload[24])-256)
		}
		fmt.Printf("BrdSnr:%d\n", int8(testPayload[25]))
		fmt.Printf("BrdMaxCfo:%d\n", int16(binary.BigEndian.Uint16(testPayload[26:28])))
		fmt.Printf("BrdAvgCfo:%d\n", int16(binary.BigEndian.Uint16(testPayload[28:30])))
		fmt.Printf("BrdMinCfo:%d\n", int16(binary.BigEndian.Uint16(testPayload[30:32])))
		fmt.Printf("RstNum:%d\n", testPayload[32])
		fmt.Printf("RateMode:%d\n", testPayload[33])
	}
}
