package userapp

import "github.com/flipped-aurora/gin-vue-admin/server/model/system"

type ApplicationMode string

const (
	CLOSE      ApplicationMode = "Close"      // 关闭
	STANDARD   ApplicationMode = "Standard"   // 标准
	MQTT_ROUTE ApplicationMode = "Mqtt_Route" // MQTT+网关路由
)

type MessageType int

const (
	RELEASE MessageType = 0 // 释放
	PROCESS MessageType = 1 // 处理
	ALIVE   MessageType = 2 // 保活
)

// ApplicationDataInfo
type ApplicationDataInfo struct {
	ReqId   uint               `json:"req_id"`   // 请求ID
	ReqOpt  string             `json:"req_opt"`  // 请求操作，固定填充“push_uplink”
	ReqBody StandardUplinkParm `json:"req_body"` // 请求体
}

// ApplicationAliveGateway
type ApplicationAliveGateway struct {
	ReqId   uint                 `json:"req_id"`   // 请求ID
	ReqOpt  string               `json:"req_opt"`  // 请求操作，固定填充“alive_gateway”
	ReqBody StandardAliveGateway `json:"req_body"` // 请求体
}

// ApplicationUpgradeGateway
type ApplicationUpgradeGateway struct {
	ReqOpt  string `json:"req_opt"`  // 请求操作，固定填充“upgrade_gateway”
	ReqBody []byte `json:"req_body"` // 请求体
}

// StandardUplinkParm
type StandardUplinkParm struct {
	DevEui string `json:"dev_eui"`
	GwId   string `json:"gw_id"`
	Rssi   int    `json:"rssi"`
	Snr    int    `json:"snr"`
	Port   int    `json:"port"`
	Data   string `json:"data"`
}

// StandardAliveGateway
type StandardAliveGateway struct {
	GwId   string   `json:"gw_id"`
	Num    int      `json:"num"`
	McuVer []string `json:"mcu_ver"`
	RfVer  []string `json:"rf_ver"`
	Ver    string   `json:"ver"`
	Uptime uint     `json:"uptime"`
}

// ApplicationMessage
type ApplicationMessage struct {
	Type     MessageType
	Contents [][]byte
	GwId     string
}

// UserApplication
type UserApplication interface {
	Init(parm system.UserApplication, restartCount uint) error
	Uninit()
	PushData(infos []ApplicationDataInfo)
	PushAliveGateway(aliveGws []ApplicationAliveGateway)
	PushUpgradeGateway(upgradeGws []ApplicationUpgradeGateway)
	GetUserApplication() (system.UserApplication, uint)
}

// NewStandardApplication
func NewStandardApplication() UserApplication {
	return &StandardApplication{}
}

// NewMqttRoute
func NewMqttRoute() UserApplication {
	return &MqttRoute{}
}
