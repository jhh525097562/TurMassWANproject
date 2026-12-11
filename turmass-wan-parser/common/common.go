package common

import (
	"encoding/base64"
	"fmt"
)

type FrameType uint8

const (
	JOIN_REQUEST   FrameType = iota // 入网请求
	JOIN_ACCEPT                     // 入网响应
	DISASSOCIATION                  // 离网
	CONFIRM_DATA                    // 带确认的上下行数据
	UNCONFIRM_DATA                  // 不带确认的上下行数据
	BROADCAST                       // 广播
	MAC_COMMAND                     // MAC命令
)

type LeaveMode uint8 // 离网模式

const (
	ACTIVE_LEAVE  LeaveMode = iota // 主动离网
	PASSIVE_LEAVE                  // 被动离网
)

type SecurityMode uint8

const (
	MAC_SECURITY_NONE SecurityMode = iota // 不带MIC且不加密
	MAC_MIC                               // MIC校验且不加密
	MAC_TEA                               // 不带MIC且TEA加密
	MAC_MIC_TEA                           // MIC校验且TEA加密
	MAC_AES                               // 不带MIC且AES128加密
	MAC_MIC_AES                           // MIC校验且AES128加密
)

type AddrMode uint8

const (
	ADDR_SHORT AddrMode = iota // 短地址模式
	ADDR_LONG                  // 长地址模式
)

type DeviceType uint8

const (
	MAC_TERMINAL          DeviceType = iota // 终端
	MAC_MULTICHAN_GATEWAY                   // 多通道网关
	MAC_MULTIANT_GATEWAY                    // 多天线网关
	MAC_RELAY                               // 中继
)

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

/***************************** MacHeader ********************************/
// MacHeaderPart1 结构体
type MacHeaderPart1 struct {
	Version   uint8 // 2bit 版本号
	DevType   uint8 // 2bit 设备类型
	FrameType uint8 // 4bit 帧类型
}

func (p MacHeaderPart1) ToByte() byte {
	return (p.Version & 0x03) | ((p.DevType & 0x03) << 2) | ((p.FrameType & 0x0F) << 4)
}

// MacHeaderPart2 结构体
type MacHeaderPart2 struct {
	HopCnt   uint8 // 2bit 当前跳数
	HopLimit uint8 // 2bit 最大跳数
	QosTtl   uint8 // 2bit QoS生存时间等级
	QosPri   uint8 // 2bit QoS优先级
}

func (p MacHeaderPart2) ToByte() byte {
	return (p.HopCnt & 0x03) | ((p.HopLimit & 0x03) << 2) | ((p.QosTtl & 0x03) << 4) | ((p.QosPri & 0x03) << 6)
}

// MacHeaderPart3 结构体
type MacHeaderPart3 struct {
	Rfu          uint8 // 1bit 保留
	PowerCtrl    uint8 // 1bit 功控类型
	NwkMode      uint8 // 2bit 网络模式
	AddrMode     uint8 // 1bit 地址模式
	SecurityMode uint8 // 3bit 安全模式
}

func (p MacHeaderPart3) ToByte() byte {
	return (p.Rfu & 0x01) | ((p.PowerCtrl & 0x01) << 1) | ((p.NwkMode & 0x03) << 2) | ((p.AddrMode & 0x01) << 4) | ((p.SecurityMode & 0x07) << 5)
}

// MacHeader 结构体
type MacHeader struct {
	Part1 MacHeaderPart1
	Part2 MacHeaderPart2
	Part3 MacHeaderPart3
}

/***************************** MacJoinRequest ********************************/
// DeviceCapacity 结构体
type DeviceCapacity struct {
	Rfu      uint8 // 2bit 保留
	ResNum   uint8 // 4bit 申请资源数
	JoinType uint8 // 2bit 入网类型
}

// DevicePower 结构体
type DevicePower struct {
	Rfu        uint8 // 6bit 保留
	PowerClass uint8 // 2bit 功率等级。0-正常功率设备，1-功率提升4dB设备，2-功率提升8dB设备，3-功率提升12dB设备
}

// JoinRequestPayload 结构体
type JoinRequestPayload struct {
	Capacity    DeviceCapacity
	DeviceEui   [8]byte
	DeviceNonce [2]byte
	Power       DevicePower
}

// MacJoinRequest 结构体
type MacJoinRequest struct {
	MacHeader MacHeader
	Payload   JoinRequestPayload
}

/***************************** MacJoinAccept ********************************/
// JoinResult 结构体
type JoinResult struct {
	Rfu      uint8 // 2bit 保留
	ResNum   uint8 // 4bit 分配资源数
	AddrMode uint8 // 1bit 地址模式
	Status   uint8 // 1bit 申请结果
}

func (j JoinResult) ToByte() byte {
	return (j.Rfu & 0x03) | ((j.ResNum & 0x0F) << 2) | ((j.AddrMode & 0x01) << 6) | ((j.Status & 0x01) << 7)
}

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

// JoinAcceptPayload 结构体
type JoinAcceptPayload struct {
	Result    JoinResult
	DeviceEui [8]byte
	JoinNonce [3]byte
	NwkId     uint16
	NwkAddr   uint16
	ResCfg    ResCfg
}

// MacJoinAccept 结构体
type MacJoinAccept struct {
	MacHeader MacHeader
	Payload   JoinAcceptPayload
}

/***************************** MacDisassociation ********************************/
// DisassociationStatus 结构体
type DisassociationStatus struct {
	Rfu       uint8 // 6bit 保留
	LeaveMode uint8 // 2bit 退出模式
}

func (d DisassociationStatus) ToByte() byte {
	return (d.Rfu & 0x3F) | ((d.LeaveMode & 0x03) << 6)
}

// DisassociationPayload 结构体
type DisassociationPayload struct {
	DeviceEui [8]byte
	Status    DisassociationStatus
}

// MacDisassociation 结构体
type MacDisassociation struct {
	MacHeader MacHeader
	Payload   DisassociationPayload
}

/***************************** MacData ********************************/
// FrameCtrl 结构体
type FrameCtrl struct {
	Rfu         uint8 // 1bit 保留
	SubPktFlag  uint8 // 1bit 分包域标示
	RetransFlag uint8 // 1bit 重传域标示
	FOptsNum    uint8 // 4bit 扩展信息数量
	Ack         uint8 // 1bit 确认标示
}

func (f FrameCtrl) ToByte() byte {
	return (f.Rfu & 0x01) | ((f.SubPktFlag & 0x01) << 1) | ((f.RetransFlag & 0x01) << 2) | ((f.FOptsNum & 0x0F) << 3) | ((f.Ack & 0x01) << 7)
}

// SubPkt 结构体
type SubPkt struct {
	Num uint8 // 4bit 总分包数
	Idx uint8 // 4bit 分包序号
}

func (s SubPkt) ToByte() byte {
	return (s.Idx << 4) | (s.Num & 0x0F)
}

// Retrans 结构体
type Retrans struct {
	Num uint8 // 4bit 总重传数
	Idx uint8 // 4bit 当前重传序号
}

func (r Retrans) ToByte() byte {
	return (r.Idx << 4) | (r.Num & 0x0F)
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

// BroadcastFrameHeader 结构体
type BroadcastFrameHeader struct {
	TddNum     uint8      // TDD总数
	TddIdx     uint8      // TDD序号
	FreqNum    uint8      // 指定频点总数
	AccessCtrl AccessCtrl // 多址接入控制
	RateCtrl   RateCtrl   // 速率模式控制
	PacketNum1 PacketNum  // 速率模式1的包块个数
	PacketNum2 PacketNum  // 速率模式2的包块个数
	PacketNum3 PacketNum  // 速率模式3的包块个数
	PacketNum4 PacketNum  // 速率模式4的包块个数
	Rfu1       uint8      // 保留
	Rfu2       uint8      // 保留
	Rfu3       uint8      // 保留
}

// DataFrameHeader 结构体
type DataFrameHeader struct {
	SrcAddr   uint32
	DstAddr   uint32
	FrameCtrl FrameCtrl
	FrameCnt  uint8
	SubPkt    SubPkt
	Retrans   Retrans
	SendCtrl  SendCtrl
}

// BroadcastPayload 结构体
type BroadcastPayload struct {
	FrameHeader BroadcastFrameHeader
	Payload     []byte
}

// MacBroadcast 结构体
type MacBroadcast struct {
	MacHeader MacHeader
	Payload   BroadcastPayload
}

// DataPayload 结构体
type DataPayload struct {
	FrameHeader DataFrameHeader
	Port        uint8
	PayloadLen  uint16
	Payload     []byte
}

// MacData 结构体
type MacData struct {
	MacHeader MacHeader
	Payload   DataPayload
}

func DecodeBase64Print(macStr string) {
	if macByte, baseErr := base64.StdEncoding.DecodeString(macStr); baseErr != nil {
		fmt.Printf("base64解码失败(%s)\n", baseErr.Error())
	} else {
		DecodeBytePrint(macByte)
	}
}

func DecodeBytePrint(macByte []byte) {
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
			decodeJoinRequest(macByte[3:])
		case JOIN_ACCEPT:
			decodeJoinAccept(macByte[3:])
		case DISASSOCIATION:
			decodeDisassociation(macByte[3:])
		case BROADCAST:
			decodeBroadcast(macByte[3:])
		case CONFIRM_DATA, UNCONFIRM_DATA:
			decodeData(macByte[3:], addrMode, frameType, ((securityMode == MAC_MIC) || (securityMode == MAC_MIC_TEA) || (securityMode == MAC_MIC_AES)))
		default:
		}
	}
}

func decodeJoinRequest(macPayload []byte) {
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

func decodeJoinAccept(macPayload []byte) {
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

func decodeDisassociation(macPayload []byte) {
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

func decodeBroadcast(macPayload []byte) {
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
		fmt.Printf("MACPayload.Rfu1:%d\n", macPayload[10])
		fmt.Printf("MACPayload.Rfu2:%d\n", macPayload[11])
		fmt.Printf("MACPayload.Rfu3:%d\n", macPayload[12])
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

func decodeData(macPayload []byte, addrMode AddrMode, frameType FrameType, micFlag bool) {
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

func (f DeviceType) String() string {
	switch f {
	case MAC_TERMINAL:
		return "TERMINAL"
	case MAC_MULTICHAN_GATEWAY:
		return "MULTICHAN_GATEWAY"
	case MAC_MULTIANT_GATEWAY:
		return "MULTIANT_GATEWAY"
	case MAC_RELAY:
		return "RELAY"
	default:
		return "UNKNOWN"
	}
}

func (f FrameType) String() string {
	switch f {
	case JOIN_REQUEST:
		return "JOIN_REQUEST"
	case JOIN_ACCEPT:
		return "JOIN_ACCEPT"
	case DISASSOCIATION:
		return "DISASSOCIATION"
	case CONFIRM_DATA:
		return "CONFIRM_DATA"
	case UNCONFIRM_DATA:
		return "UNCONFIRM_DATA"
	case BROADCAST:
		return "BROADCAST"
	case MAC_COMMAND:
		return "MAC_COMMAND"
	default:
		return "UNKNOWN"
	}
}

func (f SecurityMode) String() string {
	switch f {
	case MAC_SECURITY_NONE:
		return "SECURITY_NONE"
	case MAC_MIC:
		return "MIC"
	case MAC_TEA:
		return "TEA"
	case MAC_MIC_TEA:
		return "MIC_TEA"
	case MAC_AES:
		return "AES"
	case MAC_MIC_AES:
		return "MIC_AES"
	default:
		return "UNKNOWN"
	}
}

func (f AddrMode) String() string {
	switch f {
	case ADDR_SHORT:
		return "ADDR_SHORT"
	case ADDR_LONG:
		return "ADDR_LONG"
	default:
		return "UNKNOWN"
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

func (f LeaveMode) String() string {
	switch f {
	case ACTIVE_LEAVE:
		return "ACTIVE_LEAVE"
	case PASSIVE_LEAVE:
		return "PASSIVE_LEAVE"
	default:
		return "UNKNOWN"
	}
}
