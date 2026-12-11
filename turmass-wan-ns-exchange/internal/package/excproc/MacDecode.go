package excproc

import (
	"encoding/base64"
	"encoding/binary"
	"fmt"
)

const DOWNLINK_SLOT_LEN = 600
const MAC_HEADER_LEN = 18

type FrameType uint8

const (
	JOIN_REQUEST      FrameType = iota // 入网请求
	JOIN_ACCEPT                        // 入网响应
	DISASSOCIATION                     // 离网
	CONFIRM_DATA                       // 带确认的上下行数据
	UNCONFIRM_DATA                     // 不带确认的上下行数据
	BROADCAST                          // 广播
	MAC_COMMAND                        // MAC命令
	LOOPBACK_REQUEST                   // 回环测试请求
	LOOPBACK_RESPONSE                  // 回环测试响应
)

type OptsType uint8 // 扩展域类型

const (
	OPTS_SET_SLOT         OptsType = iota // 设置时隙结构
	OPTS_MASTER_CHAN_FREQ                 // 主通道频点列表
	OPTS_SLAVE_CHAN_FREQ                  // 从通道频点列表
	OPTS_UP_REMAIN_TAB                    // 全时隙占位bit表，其中上行空闲bit为1，否则bit为0
	OPTS_WAKEUP                           // 唤醒配置
	OPTS_TEST_MODE                        // 测试模式
	OPTS_SET_TXP                          // 设置发射功率挡位
)

type OptsSlotType uint8 // 扩展时隙域的类型

const (
	OPTS_TX_BCN    OptsSlotType = iota // TX_BCN
	OPTS_RX_BCN                        // RX_BCN
	OPTS_TX_DATA                       // TX_DATA
	OPTS_RX_DATA                       // RX_DATA
	OPTS_MS_IDLE                       // IDLE长度采用毫秒单位，此时时隙长度单位是毫秒
	OPTS_BCN_IDLE                      // IDLE长度采用对应速率的BCN时间长度，此时时隙长度无效
	OPTS_DATA_IDLE                     // IDLE长度采用对应速率的字节长度计算时间，此时时隙长度单位是字节
	OPTS_BRD_DATA
)

type OptsSlotRate uint8 // 扩展时隙域的速率模式

const (
	OPTS_RATE_MODE_6  OptsSlotRate = iota // 速率模式6，传输速率1868bps
	OPTS_RATE_MODE_7                      // 速率模式7，传输速率3736bps
	OPTS_RATE_MODE_8                      // 速率模式8，传输速率7472bps
	OPTS_RATE_MODE_9                      // 速率模式9，传输速率14946bps
	OPTS_RATE_MODE_10                     // 速率模式10，传输速率29891bps
	OPTS_RATE_MODE_11                     // 速率模式11，传输速率59783bps
	OPTS_RATE_MODE_18                     // 速率模式18，传输速率85106bps
	OPTS_RATE_MODE_24                     // 速率模式24，传输速率155761bps
)

type LeaveMode uint8 // 离网模式

const (
	ACTIVE_LEAVE  LeaveMode = iota // 主动离网
	PASSIVE_LEAVE                  // 被动离网
	ILLEGAL_LEAVE                  // 非法离网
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

type MacJoinType uint8

const (
	NORMAL_TERMINAL_JOIN MacJoinType = iota // 常供电终端入网
	SLEEP_TERMINAL_JOIN                     // 低功耗终端入网
	MOBILE_TERMINAL_JOIN                    // 移动终端入网
	RELAY_JOIN                              // 中继入网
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
	HopCnt   uint8 // 4bit 当前跳数
	HopLimit uint8 // 4bit 最大跳数
}

func (p MacHeaderPart2) ToByte() byte {
	return (p.HopCnt & 0x0F) | ((p.HopLimit & 0x0F) << 4)
}

// MacHeaderPart3 结构体
type MacHeaderPart3 struct {
	Rfu          uint8 // 3bit 保留
	NwkMode      uint8 // 1bit 网络模式
	AddrMode     uint8 // 1bit 地址模式
	SecurityMode uint8 // 3bit 安全模式
}

func (p MacHeaderPart3) ToByte() byte {
	return (p.Rfu & 0x07) | ((p.NwkMode & 0x01) << 3) | ((p.AddrMode & 0x01) << 4) | ((p.SecurityMode & 0x07) << 5)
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

// JoinRequestPayload 结构体
type JoinRequestPayload struct {
	Capacity    DeviceCapacity
	DeviceEui   [8]byte
	DeviceNonce [2]byte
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

// MacWORCfg 结构体
type MacWORCfg struct {
	Mode   uint8
	Id     uint8
	Freq   uint32
	Period uint32
}

// JoinAcceptPayload 结构体
type JoinAcceptPayload struct {
	Result    JoinResult
	UpIdx     [15]byte
	DownIdx   [15]byte
	DeviceEui [8]byte
	GatewayId [8]byte
	JoinNonce [3]byte
	NwkId     uint16
	NwkAddr   uint16
	WORCfg    MacWORCfg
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
	Rfu      uint8 // 3bit 保留
	FOptsNum uint8 // 4bit 扩展信息数量
	Ack      uint8 // 1bit 确认标识
}

func (f FrameCtrl) ToByte() byte {
	return (f.Rfu & 0x07) | ((f.FOptsNum & 0x0F) << 3) | ((f.Ack & 0x01) << 7)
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

// OptsCtrl 结构体
type OptsCtrl struct {
	Len  uint16 // 9bit 扩展信息长度
	Type uint16 // 7bit 扩展信息类型
}

func (o OptsCtrl) ToBytes() [2]byte {
	// 低9位是Len，高7位是Type
	val := (o.Len & 0x1FF) | ((o.Type & 0x7F) << 9)
	// 小端序
	return [2]byte{byte(val & 0xFF), byte((val >> 8) & 0xFF)}
}

// OptsSetSlotValue 结构体
type OptsSetSlotValue struct {
	Len  uint16 // 10bit 时隙长度
	Rate uint16 // 3bit 时隙速率
	Type uint16 // 3bit 时隙类型
}

func (o OptsSetSlotValue) ToBytes() [2]byte {
	// 低10位是Len，接着3位Rate，最高3位Type
	val := (o.Len & 0x3FF) | ((o.Rate & 0x7) << 10) | ((o.Type & 0x7) << 13)
	// 小端序
	return [2]byte{byte(val & 0xFF), byte((val >> 8) & 0xFF)}
}

// OptsWakeupCtrl 结构体
type OptsWakeupCtrl struct {
	Rfu  uint16 // 2bit 保留
	Id   uint16 // 10bit 唤醒ID
	Mode uint16 // 4bit 唤醒模式
}

func (o OptsWakeupCtrl) ToBytes() [2]byte {
	val := (o.Rfu & 0x03) | ((o.Id & 0x3FF) << 2) | ((o.Mode & 0x0F) << 12)
	return [2]byte{byte(val & 0xFF), byte((val >> 8) & 0xFF)}
}

// OptsWakeupValue 结构体
type OptsWakeupValue struct {
	Ctrl   OptsWakeupCtrl
	Period uint16
	Freq   uint32
}

// Opts 结构体
type Opts struct {
	Ctrl  OptsCtrl
	Value []byte
}

// BroadcastFrameHeader 结构体
type BroadcastFrameHeader struct {
	SrcAddr   uint32
	DstAddr   uint32
	FrameCtrl FrameCtrl
	FrameCnt  uint8
}

// DataFrameHeader 结构体
type DataFrameHeader struct {
	SrcAddr   uint32
	DstAddr   uint32
	FrameCtrl FrameCtrl
	FrameCnt  uint8
	SubPkt    SubPkt
	Retrans   Retrans
}

// BroadcastPayload 结构体
type BroadcastPayload struct {
	FrameHeader BroadcastFrameHeader
	Port        uint8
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
	Mic         [2]byte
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
		if NwkMode((macByte[2]>>2)&0x03) == MAC_WAN {
			DecodeWanBytePrint(macByte)
		} else {
			DecodeBytePrint(macByte)
		}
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
		fmt.Printf("MHDR.HopLimit:%d\n", (macByte[1]>>4)&0x0F)
		fmt.Printf("MHDR.HopCnt:%d\n", macByte[1]&0x0F)
		var securityMode SecurityMode = SecurityMode((macByte[2] >> 5) & 0x07)
		fmt.Printf("MHDR.SecurityMode:%v\n", securityMode)
		var addrMode AddrMode = AddrMode((macByte[2] >> 4) & 0x01)
		fmt.Printf("MHDR.AddrMode:%v\n", addrMode)
		var nwkMode NwkMode = NwkMode((macByte[2] >> 3) & 0x01)
		fmt.Printf("MHDR.NwkMode:%v\n", nwkMode)
		fmt.Printf("MHDR.RFU:%d\n", macByte[2]&0x07)

		switch frameType {
		case JOIN_REQUEST:
			decodeJoinRequest(macByte[3:])
		case JOIN_ACCEPT:
			decodeJoinAccept(macByte[3:])
		case DISASSOCIATION:
			decodeDisassociation(macByte[3:])
		case CONFIRM_DATA, UNCONFIRM_DATA, BROADCAST, LOOPBACK_REQUEST, LOOPBACK_RESPONSE:
			decodeData(macByte[3:], addrMode, frameType)
		default:
		}
	}
}

func decodeJoinRequest(macPayload []byte) {
	if len(macPayload) == 11 {
		var joinType MacJoinType = MacJoinType((macPayload[0] >> 6) & 0x03)
		fmt.Printf("MACPayload.Capacity.JoinType:%v\n", joinType)
		fmt.Printf("MACPayload.Capacity.ResNum:%d\n", (macPayload[0]>>2)&0x0F)
		fmt.Printf("MACPayload.Capacity.RFU:%d\n", macPayload[0]&0x03)
		fmt.Printf("MACPayload.DevEUI:")
		for i := 0; i < 8; i++ {
			fmt.Printf("%02X", macPayload[8-i])
		}
		fmt.Printf("\n")
		fmt.Printf("MACPayload.DevNonce:%02X%02X\n", macPayload[10], macPayload[9])
	}
}

func decodeJoinAccept(macPayload []byte) {
	if len(macPayload) >= 1 {
		offset := 0
		if ((macPayload[0] >> 7) & 0x01) > 0 {
			fmt.Printf("MACPayload.JoinResult.Status:JOIN_FAILED\n")
		} else {
			fmt.Printf("MACPayload.JoinResult.Status:JOIN_SUCCESS\n")
		}
		var addrMode AddrMode = AddrMode((macPayload[0] >> 6) & 0x01)
		fmt.Printf("MACPayload.JoinResult.AddrMode:%v\n", addrMode)
		fmt.Printf("MACPayload.JoinResult.ResNum:%d\n", (macPayload[0]>>2)&0x0F)
		fmt.Printf("MACPayload.JoinResult.RFU:%d\n", macPayload[0]&0x03)
		offset += 1

		for i := 0; i < int((macPayload[0]>>2)&0x0F); i++ {
			if len(macPayload) >= offset+2 {
				fmt.Printf("MACPayload.ULSlotIdx%d:%d\n", i+1, macPayload[offset])
				fmt.Printf("MACPayload.DLSlotIdx%d:%d\n", i+1, macPayload[offset+1])
				offset += 2
			} else {
				return
			}
		}

		if len(macPayload) >= offset+8 {
			fmt.Printf("MACPayload.DevEUI:")
			for i := 0; i < 8; i++ {
				fmt.Printf("%02X", macPayload[offset+7-i])
			}
			fmt.Printf("\n")
			offset += 8
		} else {
			return
		}

		if len(macPayload) >= offset+8 {
			fmt.Printf("MACPayload.GWID:")
			for i := 0; i < 8; i++ {
				fmt.Printf("%02X", macPayload[offset+7-i])
			}
			fmt.Printf("\n")
			offset += 8
		} else {
			return
		}

		if len(macPayload) >= offset+3 {
			fmt.Printf("MACPayload.JoinNonce:%02X%02X%02X\n", macPayload[offset+2], macPayload[offset+1], macPayload[offset])
			offset += 3
		} else {
			return
		}

		if len(macPayload) >= offset+2 {
			fmt.Printf("MACPayload.NwkID:%02X%02X\n", macPayload[offset+1], macPayload[offset])
			offset += 2
		} else {
			return
		}

		if len(macPayload) >= offset+2 {
			fmt.Printf("MACPayload.NwkAddr:%02X%02X\n", macPayload[offset+1], macPayload[offset])
			offset += 2
		} else {
			return
		}

		if len(macPayload) >= offset+8 {
			var wakeUpCtrl uint16 = binary.LittleEndian.Uint16(macPayload[offset : offset+2])
			fmt.Printf("MACPayload.WakeUpCfg.WakeUpCtrl.WakeUpMode:%d\n", ((wakeUpCtrl>>12)&0x0F)+1)
			fmt.Printf("MACPayload.WakeUpCfg.WakeUpCtrl.WakeUpID:%d\n", (wakeUpCtrl>>2)&0x3FF)
			fmt.Printf("MACPayload.WakeUpCfg.WakeUpCtrl.RFU:%d\n", wakeUpCtrl&0x03)
			var wakeUpTime uint16 = binary.LittleEndian.Uint16(macPayload[offset+2 : offset+4])
			fmt.Printf("MACPayload.WakeUpCfg.WakeUpTime:%d\n", wakeUpTime)
			var wakeUpFreq uint32 = binary.LittleEndian.Uint32(macPayload[offset+4 : offset+8])
			fmt.Printf("MACPayload.WakeUpCfg.WakeUpFreq:%d\n", wakeUpFreq)
		}
	}
}

func decodeDisassociation(macPayload []byte) {
	if len(macPayload) == 9 {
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

func decodeData(macPayload []byte, addrMode AddrMode, frameType FrameType) {
	offset := 0
	optsNum := 0
	if frameType == BROADCAST {
		if addrMode == ADDR_SHORT {
			if len(macPayload) >= 4 {
				fmt.Printf("MACPayload.SrcAddr:%04X\n", binary.LittleEndian.Uint16(macPayload[0:2]))
				fmt.Printf("MACPayload.DestAddr:%04X\n", binary.LittleEndian.Uint16(macPayload[2:4]))
				offset += 4
			} else {
				return
			}
		} else {
			if len(macPayload) >= 8 {
				fmt.Printf("MACPayload.SrcAddr:%08X\n", binary.LittleEndian.Uint32(macPayload[0:4]))
				fmt.Printf("MACPayload.DestAddr:%08X\n", binary.LittleEndian.Uint32(macPayload[4:8]))
				offset += 8
			} else {
				return
			}
		}
	} else {
		if addrMode == ADDR_SHORT {
			if len(macPayload) >= 2 {
				fmt.Printf("MACPayload.Addr:%04X\n", binary.LittleEndian.Uint16(macPayload[0:2]))
				offset += 2
			} else {
				return
			}
		} else {
			if len(macPayload) >= 4 {
				fmt.Printf("MACPayload.Addr:%08X\n", binary.LittleEndian.Uint32(macPayload[0:4]))
				offset += 4
			} else {
				return
			}
		}
	}

	if len(macPayload) >= offset+2 {
		fmt.Printf("MACPayload.FCtrl.ACK:%d\n", (macPayload[offset]>>7)&0x01)
		fmt.Printf("MACPayload.FCtrl.FOptsNum:%d\n", (macPayload[offset]>>3)&0x0F)
		fmt.Printf("MACPayload.FCtrl.RFU:%d\n", macPayload[offset]&0x07)
		fmt.Printf("MACPayload.FCnt:%d\n", macPayload[offset+1])
		optsNum = int((macPayload[offset] >> 3) & 0x0F)
		offset += 2
	} else {
		return
	}

	if frameType != BROADCAST {
		if len(macPayload) >= offset+2 {
			fmt.Printf("MACPayload.SubPkg.Idx:%d\n", (macPayload[offset]>>4)&0x0F)
			fmt.Printf("MACPayload.SubPkg.Num:%d\n", macPayload[offset]&0x0F)
			fmt.Printf("MACPayload.Retrans.Idx:%d\n", (macPayload[offset+1]>>4)&0x0F)
			fmt.Printf("MACPayload.Retrans.Num:%d\n", macPayload[offset+1]&0x0F)
			offset += 2
		} else {
			return
		}
	}

	for i := 0; i < optsNum; i++ {
		if len(macPayload) >= offset+3 {
			var optsCtrl uint16 = binary.LittleEndian.Uint16(macPayload[offset : offset+2])
			var optsType OptsType = OptsType((macPayload[offset+1] >> 1) & 0x7F)
			var optsLen uint16 = optsCtrl & 0x1FF
			offset += 2
			if len(macPayload) >= offset+int(optsLen) {
				switch optsType {
				case OPTS_SET_SLOT:
					if optsSetSlot := DecodeOptsSetSlot(macPayload[offset : offset+int(optsLen)]); len(optsSetSlot) > 0 {
						fmt.Printf("MACPayload.OptsSetSlot:\n")
						for slotIndex, slot := range optsSetSlot {
							fmt.Printf("SlotCfg%d:", slotIndex+1)
							var slotType OptsSlotType = OptsSlotType(slot[0])
							fmt.Printf("%v, ", slotType)
							var slotRate OptsSlotRate = OptsSlotRate(slot[1])
							fmt.Printf("%v, %d\n", slotRate, slot[2])
						}
					}
				case OPTS_MASTER_CHAN_FREQ:
					decodeOptsMasterFreq(macPayload[offset : offset+int(optsLen)])
				case OPTS_SLAVE_CHAN_FREQ:
					decodeOptsSlaveFreq(macPayload[offset : offset+int(optsLen)])
				case OPTS_UP_REMAIN_TAB:
					decodeOptsUpRemainTab(macPayload[offset : offset+int(optsLen)])
				case OPTS_WAKEUP:
					decodeOptsWakeUp(macPayload[offset : offset+int(optsLen)])
				case OPTS_TEST_MODE:
					decodeOptsTestMode(macPayload[offset : offset+int(optsLen)])
				case OPTS_SET_TXP:
					decodeOptsTxp(macPayload[offset : offset+int(optsLen)])
				default:
					return
				}
				offset += int(optsLen)
			} else {
				return
			}
		} else {
			return
		}
	}

	if len(macPayload) >= offset+2 {
		fmt.Printf("MACPayload.FPort:%d\n", macPayload[offset])
		fmt.Printf("MACPayload.FPayload:")
		for i := offset + 1; i < len(macPayload); i++ {
			fmt.Printf("%02X", macPayload[i])
		}
		fmt.Printf("\n")
	}
}

func DecodeOptsSetSlot(optsPayload []byte) [][3]uint16 {
	if len(optsPayload)%2 == 0 {
		optsSetSlot := [][3]uint16{}

		for i := 0; i < len(optsPayload)/2; i++ {
			slot := [3]uint16{uint16((optsPayload[i*2+1] >> 5) & 0x7), uint16((optsPayload[i*2+1] >> 2) & 0x7),
				(binary.LittleEndian.Uint16(optsPayload[i*2 : i*2+2])) & 0x3FF}
			optsSetSlot = append(optsSetSlot, slot)
		}

		return optsSetSlot
	} else {
		return nil
	}
}

func decodeOptsMasterFreq(optsPayload []byte) {
	if len(optsPayload)%4 == 0 {
		fmt.Printf("MACPayload.OptsMasterChanFreq:")
		for i := 0; i < len(optsPayload)/4; i++ {
			fmt.Printf("%d", binary.LittleEndian.Uint32(optsPayload[i*4:i*4+4]))
			if i < len(optsPayload)/4-1 {
				fmt.Printf(", ")
			} else {
				fmt.Printf("\n")
			}
		}
	}
}

func decodeOptsSlaveFreq(optsPayload []byte) {
	if len(optsPayload)%4 == 0 {
		fmt.Printf("MACPayload.OptsSlaveChanFreq:")
		for i := 0; i < len(optsPayload)/4; i++ {
			fmt.Printf("%d", binary.LittleEndian.Uint32(optsPayload[i*4:i*4+4]))
			if i < len(optsPayload)/4-1 {
				fmt.Printf(", ")
			} else {
				fmt.Printf("\n")
			}
		}
	}
}

func decodeOptsUpRemainTab(optsPayload []byte) {
	fmt.Printf("MACPayload.OptsUpRemainTab:")
	for i := 0; i < len(optsPayload); i++ {
		for j := 0; j < 8; j++ {
			if (optsPayload[i] & (1 << j)) > 0 {
				fmt.Printf("1")
			} else {
				fmt.Printf("0")
			}
			if (i == len(optsPayload)-1) && (j == 7) {
				fmt.Printf("\n")
			} else {
				fmt.Printf(", ")
			}
		}
	}
}

func decodeOptsWakeUp(optsPayload []byte) {
	if len(optsPayload) == 8 {
		fmt.Printf("MACPayload.OptsWakeUp:")
		var wakeUpCtrl uint16 = binary.LittleEndian.Uint16(optsPayload[0:2])
		fmt.Printf("Mode-%d, ", ((wakeUpCtrl>>12)&0x0F)+1)
		fmt.Printf("ID-%d, ", (wakeUpCtrl>>2)&0x3FF)
		var wakeUpTime uint16 = binary.LittleEndian.Uint16(optsPayload[2:4])
		fmt.Printf("Time-%d, ", wakeUpTime)
		var wakeUpFreq uint32 = binary.LittleEndian.Uint32(optsPayload[4:8])
		fmt.Printf("Freq-%d\n", wakeUpFreq)
	}
}

func decodeOptsTestMode(optsPayload []byte) {
	if len(optsPayload) == 2 {
		fmt.Printf("MACPayload.OptsTestMode:Mode-%d, Cnt-%d\n", optsPayload[0], optsPayload[1])
	}
}

func decodeOptsTxp(optsPayload []byte) {
	if len(optsPayload) == 1 {
		fmt.Printf("MACPayload.OptsTxp:TXP-%d\n", optsPayload[0])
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
	case LOOPBACK_REQUEST:
		return "LOOPBACK_REQUEST"
	case LOOPBACK_RESPONSE:
		return "LOOPBACK_RESPONSE"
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

func (f MacJoinType) String() string {
	switch f {
	case NORMAL_TERMINAL_JOIN:
		return "NORMAL_TERMINAL_JOIN"
	case SLEEP_TERMINAL_JOIN:
		return "SLEEP_TERMINAL_JOIN"
	case MOBILE_TERMINAL_JOIN:
		return "MOBILE_TERMINAL_JOIN"
	case RELAY_JOIN:
		return "RELAY_JOIN"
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
	case ILLEGAL_LEAVE:
		return "ILLEGAL_LEAVE"
	default:
		return "UNKNOWN"
	}
}

func (f OptsSlotType) String() string {
	switch f {
	case OPTS_TX_BCN:
		return "TX_BCN"
	case OPTS_RX_BCN:
		return "RX_BCN"
	case OPTS_TX_DATA:
		return "TX_DATA"
	case OPTS_RX_DATA:
		return "RX_DATA"
	case OPTS_MS_IDLE:
		return "MS_IDLE"
	case OPTS_BCN_IDLE:
		return "BCN_IDLE"
	case OPTS_DATA_IDLE:
		return "DATA_IDLE"
	case OPTS_BRD_DATA:
		return "BRD_DATA"
	default:
		return "UNKNOWN"
	}
}

func (f OptsSlotRate) String() string {
	switch f {
	case OPTS_RATE_MODE_6:
		return "RATE_6"
	case OPTS_RATE_MODE_7:
		return "RATE_7"
	case OPTS_RATE_MODE_8:
		return "RATE_8"
	case OPTS_RATE_MODE_9:
		return "RATE_9"
	case OPTS_RATE_MODE_10:
		return "RATE_10"
	case OPTS_RATE_MODE_11:
		return "RATE_11"
	case OPTS_RATE_MODE_18:
		return "RATE_18"
	case OPTS_RATE_MODE_24:
		return "RATE_24"
	default:
		return "UNKNOWN"
	}
}
