package response

type ListBroadcastResponse struct {
	Id            uint   `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	GwId          string `json:"gw_id" gorm:"comment:网关ID;size:16"`
	DevType       string `json:"dev_type" gorm:"comment:设备类型"`
	DevMode       string `json:"dev_mode" gorm:"comment:设备模式"`
	Cnt           string `json:"cnt" gorm:"comment:广播计数"`
	Port          string `json:"port" gorm:"comment:广播数据端口"`
	Len           string `json:"len" gorm:"comment:广播数据长度"`
	Data          string `json:"data" gorm:"comment:广播数据"`
	BroadcastTime string `json:"broadcast_time" gorm:"comment:广播时间"`
}

type BroadcastExportInfo struct {
	FileName string                  `json:"fileName"` // 文件名
	InfoList []ListBroadcastResponse `json:"infoList"`
}
