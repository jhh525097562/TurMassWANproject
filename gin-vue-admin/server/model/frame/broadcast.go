package frame

import "time"

type Broadcast struct {
	Id            uint      `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	GwId          string    `json:"gw_id" gorm:"comment:网关ID;size:16"`
	DevType       uint      `json:"dev_type" gorm:"comment:设备类型"`
	DevMode       uint      `json:"dev_mode" gorm:"comment:设备模式"`
	Cnt           uint      `json:"cnt" gorm:"comment:广播计数"`
	Port          uint      `json:"port" gorm:"comment:广播数据端口"`
	Data          string    `json:"data" gorm:"comment:广播数据"`
	BroadcastTime time.Time `json:"broadcast_time" gorm:"comment:广播时间"`
}
