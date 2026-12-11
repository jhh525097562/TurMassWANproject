package gwproc

import (
	"turmass-wan-ns-exchange/internal/package/config"
	"turmass-wan-ns-exchange/internal/package/excproc"
	"turmass-wan-ns-exchange/internal/package/memctrl"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgruplink"
)

type gatewayProcessType int

const (
	RELEASE gatewayProcessType = 0 // 释放
	MANAGE  gatewayProcessType = 1 // 控制类
	MESSAGE gatewayProcessType = 2 // 消息类
)

// GatewayProcessManageIntf
type GatewayProcessManageIntf interface {
	Init(cfg *config.Config, mgrUplink mgruplink.ManagerUplinkIntf, tmlInfoMgr *memctrl.TerminalInfoManage, gwInfoMgr *memctrl.GatewayInfoManage, excProc excproc.ExchangeProcessIntf) error
	Uninit()
	AddGatewayProcess(gwIds []string, devTypes []uint8, userIds []uint)
	DeleteGatewayProcess(gwIds []string)
	PushWanBroadcast(gwId string, data []byte)
	PushData(gwId string, procType gatewayProcessType, data []byte)
	PushScan(gwIds []string, scanMode, scanCnt, startFreq, endFreq uint)
	PushTestMode(gwIds []string, testMode, testCnt uint8)
	TestWanJoin(gwId string, macPayload []byte, rateIdx uint8)
	TestWanUplink(gwId string, ackFlag bool, macPayload []byte, rateIdx uint8)
	TestWanAlive(gwId string)
	TestScanResult(gwId, scanResult string)
}

// NewGatewayProcessManage
func NewGatewayProcessManage() GatewayProcessManageIntf {
	return &GatewayProcessManage{}
}
