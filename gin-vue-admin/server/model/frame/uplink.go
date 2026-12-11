package frame

import "time"

type Uplink struct {
	Id         uint      `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	DevEui     string    `json:"dev_eui" gorm:"comment:终端EUI;size:16"`
	DevType    uint      `json:"dev_type" gorm:"comment:设备类型"`
	DevMode    uint      `json:"dev_mode" gorm:"comment:设备模式"`
	NwkId      uint      `json:"nwk_id" gorm:"comment:网络ID"`
	NwkAddr    uint      `json:"nwk_addr" gorm:"comment:网络地址"`
	GwId       string    `json:"gw_id" gorm:"comment:网关ID;size:16"`
	Rssi       int       `json:"rssi" gorm:"comment:RSSI"`
	Snr        int       `json:"snr" gorm:"comment:信噪比"`
	Txp        int       `json:"txp" gorm:"comment:发射功率"`
	FreqOffset int       `json:"freq_offset" gorm:"comment:频偏"`
	Cnt        uint      `json:"cnt" gorm:"comment:上行计数"`
	Port       uint      `json:"port" gorm:"comment:上行数据端口"`
	Data       string    `json:"data" gorm:"comment:上行数据"`
	RouteInfos string    `json:"route_infos" gorm:"comment:路由信息"`
	UplinkTime time.Time `json:"uplink_time" gorm:"comment:上行时间"`
}
