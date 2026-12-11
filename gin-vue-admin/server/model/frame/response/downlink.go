package response

type ListDownlinkResponse struct {
	Id           uint   `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	DevEui       string `json:"dev_eui" gorm:"comment:终端EUI;size:16"`
	DevType      string `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      string `json:"dev_mode" gorm:"comment:设备模式"`
	NwkId        string `json:"nwk_id" gorm:"comment:网络ID"`
	NwkAddr      string `json:"nwk_addr" gorm:"comment:网络地址"`
	GwId         string `json:"gw_id" gorm:"comment:网关ID;size:16"`
	Cnt          string `json:"cnt" gorm:"comment:下行计数"`
	Port         string `json:"port" gorm:"comment:下行数据端口"`
	Len          string `json:"len" gorm:"comment:下行数据长度"`
	Data         string `json:"data" gorm:"comment:下行数据"`
	DownlinkTime string `json:"downlink_time" gorm:"comment:下行时间"`
	TableIndex   int    `json:"table_index" gorm:"comment:数据库表序号"`
}

type DownlinkExportInfo struct {
	FileName string                 `json:"fileName"` // 文件名
	InfoList []ListDownlinkResponse `json:"infoList"`
}
