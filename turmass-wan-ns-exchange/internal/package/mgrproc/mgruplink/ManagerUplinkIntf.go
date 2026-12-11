package mgruplink

import (
	"turmass-wan-ns-exchange/internal/package/config"
)

// 管理服务上行消息处理接口
type ManagerUplinkIntf interface {
	Init(cfg *config.Config) error
	Uninit()
	Process(data []byte)
}

// 新建管理服务上行消息处理
func NewManagerUplink() ManagerUplinkIntf {
	return &ManagerUplink{}
}
