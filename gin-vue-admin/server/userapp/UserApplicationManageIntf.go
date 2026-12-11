package userapp

import "github.com/flipped-aurora/gin-vue-admin/server/model/system"

var UserAppMgr UserApplicationManageIntf

// UserApplicationManageIntf
type UserApplicationManageIntf interface {
	Init() error
	Uninit()
	DeleteUserApplication(userId uint)
	UpdateUserApplication(app system.UserApplication) error
	PushData(userId uint, infos []ApplicationDataInfo)
	PushAliveGateway(userId uint, aliveGws []ApplicationAliveGateway)
	PushUpgradeGateway(userId uint, upgradeGws []ApplicationUpgradeGateway)
}

// NewUserApplicationManage
func NewUserApplicationManage() UserApplicationManageIntf {
	return &UserApplicationManage{}
}
