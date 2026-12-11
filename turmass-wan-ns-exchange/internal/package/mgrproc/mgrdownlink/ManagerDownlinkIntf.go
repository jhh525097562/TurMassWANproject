package mgrdownlink

import (
	"turmass-wan-ns-exchange/internal/package/config"
	"turmass-wan-ns-exchange/internal/package/excproc"
	"turmass-wan-ns-exchange/internal/package/gwproc"
	"turmass-wan-ns-exchange/internal/package/memctrl"
)

// 管理服务下行消息处理接口
type ManagerDownlinkIntf interface {
	Init(cfg *config.Config, tmlInfoMgr *memctrl.TerminalInfoManage, gwInfoMgr *memctrl.GatewayInfoManage, excProc excproc.ExchangeProcessIntf, gwProcMgr gwproc.GatewayProcessManageIntf) error
	Uninit()
	DownlinkData(devAddr uint32, wakeupFlag, delayFlag, freeSlot, loopBack bool, qosTtl, qosPri, arqNum, port uint8, data string)
	BroadcastData(gwIds []string, userId uint, port uint8, data string)
}

// 新建管理服务下行消息处理
func NewManagerDownlink() ManagerDownlinkIntf {
	return &ManagerDownlink{}
}
