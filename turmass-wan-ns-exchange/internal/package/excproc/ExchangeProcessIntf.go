package excproc

import "turmass-wan-ns-exchange/internal/package/common"

// 交换处理接口
type ExchangeProcessIntf interface {
	Init() error
	Uninit()
	EncodeWanConfig(gwInfo *common.GatewayInfo) string
	EncodeWanBroadcastSlot(gwInfo *common.GatewayInfo) string
	EncodeWanBroadcastData(gwInfo *common.GatewayInfo, payload []byte) string
	DecodeWanMacHeader(macByte []byte) *WanMacHeader
	DecodeWanJoinPayload(macPayload []byte) *WanJoinRequestPayload
	EncodeWanJoinAccept(tmlInfo *common.TerminalInfo, gwInfo *common.GatewayInfo, version, tddIdx, rateIdx uint8, joinNonce uint32) string
	DecodeWanDisassociationPayload(macPayload []byte) *DisassociationPayload
	EncodeWanDisassociation(tmlInfo *common.TerminalInfo, slotCfg []byte, brdFreqFlag bool) string
	EncodeWanDisassociationWithNwkAddr(slotCfg []byte, tddIdx, rateIdx uint8, srcAddr []byte) string
	DecodeWanDataPayload(macPayload []byte, addrMode AddrMode, securityMode SecurityMode, powerCtrl PowerCtrl) (*WanDataPayload, error)
	EncodeWanAck(tmlInfo *common.TerminalInfo, slotCfg []byte, ackValue uint8, frameCnt uint8) string
	EncodeWanData(tmlInfo *common.TerminalInfo, slotCfg []byte, confirm, loopBack bool, qosTtl, qosPri, ackFlag, ackValue, frameCnt, port uint8, payload []byte, mic [2]byte, brdFreqFlag bool) []string
}

// 新建交换处理
func NewExchangeProcess() ExchangeProcessIntf {
	return &ExchangeProcess{}
}
