package excuplink

import "github.com/flipped-aurora/gin-vue-admin/server/userapp"

// 交换服务上行消息处理接口
type ExchangeUplinkIntf interface {
	Init() error
	Uninit()
}

// 新建交换服务上行消息处理
func NewExchangeUplink() ExchangeUplinkIntf {
	return &ExchangeUplink{}
}

// ManagerUplinkRequest
type ManagerUplinkRequest struct {
	UserId uint                  `json:"user_id"`
	Req    userapp.CommonRequest `json:"req"`
}

// ManagerUplinkData
type ManagerUplinkData struct {
	UserId uint                        `json:"user_id"`
	Req    userapp.ApplicationDataInfo `json:"req"`
}

// ManagerAliveGateway
type ManagerAliveGateway struct {
	UserId uint                            `json:"user_id"`
	Req    userapp.ApplicationAliveGateway `json:"req"`
}

// ManagerUpgradeGateway
type ManagerUpgradeGateway struct {
	UserId uint                              `json:"user_id"`
	Req    userapp.ApplicationUpgradeGateway `json:"req"`
}
