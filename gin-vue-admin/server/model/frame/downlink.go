package frame

import "time"

type Downlink struct {
	Id           uint      `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	DevEui       string    `json:"dev_eui" gorm:"comment:终端EUI;size:16"`
	DevType      uint      `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      uint      `json:"dev_mode" gorm:"comment:设备模式"`
	NwkId        uint      `json:"nwk_id" gorm:"comment:网络ID"`
	NwkAddr      uint      `json:"nwk_addr" gorm:"comment:网络地址"`
	GwId         string    `json:"gw_id" gorm:"comment:网关ID;size:16"`
	Cnt          uint      `json:"cnt" gorm:"comment:下行计数"`
	Port         uint      `json:"port" gorm:"comment:下行数据端口"`
	Data         string    `json:"data" gorm:"comment:下行数据"`
	DownlinkTime time.Time `json:"downlink_time" gorm:"comment:下行时间"`
}
