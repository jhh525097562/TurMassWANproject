package common

import "time"

const (
	SLOT_MAX uint8 = 100

	SYNC_DELAY_TIME int = 20000
	ASYN_DELAY_TIME int = 50000
	WAN_DELAY_TIME  int = 20000

	WAN_FREQ_OFFSET    int  = 8000
	WAN_RECV_FRAME_NUM uint = 20
)

// 上行子包
type UplinkSubPkt struct {
	Idx     uint8
	Payload []byte
}

// 终端信息
type TerminalInfo struct {
	BasicInfo           TerminalBasicInfo
	JoinInfo            TerminalJoinInfo
	TeaNwkSkey          [16]byte
	AesNwkSkey          [16]byte
	UplinkPort          uint8
	UplinkLen           uint16
	UplinkFrameCnt      uint8
	UplinkFrameCntCheck uint8
	UplinkCnt           uint
	UplinkSubPktIdx     uint8
	UplinkSubPktNum     uint8
	UplinkSubPkts       []UplinkSubPkt
	UplinkPayload       []byte
	UplinkPayloadCheck  []byte
	UplinkTimeCheck     time.Time
	DownlinkAlive       time.Time
	DownlinkCnt         uint
	DownlinkTime        time.Time
	QosTtl              uint8
	QosPri              uint8
	ArqNum              uint8
	DelayPort           uint8
	DelayPayload        string
	DelayData           []byte
}

// 数据库的终端基础信息
type TerminalBasicInfo struct {
	DevEui20     string
	DevType      uint8
	DevMode      uint8
	AddrMode     uint8
	NwkId        uint32
	NwkAddr      uint32
	SecurityMode uint8
	RootKey      [16]byte
	WorId        uint16
	RelatedId    string
	Description  string
	UserId       uint
}

// 数据库的终端入网信息
type TerminalJoinInfo struct {
	DevEui20    string
	DevType     uint8
	DevMode     uint8
	JoinType    uint8
	DevNonce    uint16
	JoinNonce   uint32
	RateIdx     uint8
	UpSlotIdx   uint8
	DownSlotIdx uint8
	DownLen     uint16
	GwId        string
	GwChan      uint8
	GwFreq      uint
	Rssi        int
	Snr         int
	LossRate    string
	DelayData   string
	JoinVer     uint8
	UserId      uint
}

// 网关信息
type GatewayInfo struct {
	BasicInfo    GatewayBasicInfo
	SlotUseInfo  GatewaySlotUseInfo
	JoinCnt      uint
	BroadcastCnt uint
}

// 数据库的网关基础信息
type GatewayBasicInfo struct {
	GwId         string
	DevType      uint8
	DevMode      uint8
	NwkNum       uint8
	BcnFreq      uint
	Chan0Freq    uint
	Chan1Freq    uint
	Chan2Freq    uint
	Chan3Freq    uint
	FreqMajor    uint8
	FreqMinor    uint8
	Txp          int
	SlotCfg      []byte
	GpsEnable    uint8
	RateNum      uint8
	RateMode1    uint8
	UplinkLen1   uint16
	DownlinkLen1 uint16
	RateMode2    uint8
	UplinkLen2   uint16
	DownlinkLen2 uint16
	RateMode3    uint8
	UplinkLen3   uint16
	DownlinkLen3 uint16
	RateMode4    uint8
	UplinkLen4   uint16
	DownlinkLen4 uint16
	FrameLen     uint
	TddNum       uint8
	WorMode      uint8
	WorFreq      uint
	WorPeriod    uint
	RelatedId    string
	Description  string
	UserId       uint
}

// 数据库的网关时隙使用信息
type GatewaySlotUseInfo struct {
	GwId            string
	DevType         uint8
	Chan0SlotUseTab []string
	Chan1SlotUseTab []string
	Chan2SlotUseTab []string
	Chan3SlotUseTab []string
	TestMode        uint8
	UserId          uint
	ChanNum         uint8
}

// 上行ACK信息
type UplinkAckInfo struct {
	GwId      string
	RateIdx   uint8
	UpSlotIdx uint8
	SrcAddr   uint32
	AckFlag   bool
	AckValue  uint8
	FrameCnt  uint8
}

var UplinkAckInfoChanNum int = 1000
var UplinkAckInfoChan chan *UplinkAckInfo = make(chan *UplinkAckInfo, UplinkAckInfoChanNum)
