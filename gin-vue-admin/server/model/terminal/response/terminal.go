package response

type GetTerminalResponse struct {
	DevEui       string `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:16"`
	DevType      uint   `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      uint   `json:"dev_mode" gorm:"comment:设备模式"`
	AddrMode     uint   `json:"addr_mode" gorm:"comment:地址模式"`
	NwkId        string `json:"nwk_id" gorm:"comment:网络ID;size:4"`
	NwkAddr      string `json:"nwk_addr" gorm:"comment:网络地址;size:4"`
	SecurityMode uint   `json:"security_mode" gorm:"comment:安全模式"`
	RootKey      string `json:"root_key" gorm:"comment:根密钥;size:32"`
	WorId        uint   `json:"wor_id" gorm:"comment:唤醒ID"`
	RelatedId    string `json:"related_id" gorm:"comment:指定网关ID"`
	Description  string `json:"description" gorm:"comment:终端描述"`
	GwId         string `json:"gw_id" gorm:"comment:入网网关ID;size:16"`
	UserId       uint   `json:"user_id" gorm:"comment:用户ID"`
}

type ListTerminalResponse struct {
	DevEui       string `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:16"`
	DevType      uint   `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      string `json:"dev_mode" gorm:"comment:设备模式"`
	AddrMode     string `json:"addr_mode" gorm:"comment:地址模式"`
	NwkId        string `json:"nwk_id" gorm:"comment:网络ID;size:4"`
	NwkAddr      string `json:"nwk_addr" gorm:"comment:网络地址;size:4"`
	SecurityMode string `json:"security_mode" gorm:"comment:安全模式"`
	RootKey      string `json:"root_key" gorm:"comment:根密钥;size:32"`
	WorId        string `json:"wor_id" gorm:"comment:唤醒ID"`
	RelatedId    string `json:"related_id" gorm:"comment:指定网关ID"`
	Description  string `json:"description" gorm:"comment:终端描述"`
	RateIdx      string `json:"rate_idx" gorm:"comment:速率序号"`
	UpSlotIdx    string `json:"up_slot_idx" gorm:"comment:上行时隙号"`
	DownlinkLen  string `json:"downlink_len" gorm:"comment:下行时隙长度"`
	GwId         string `json:"gw_id" gorm:"comment:入网网关ID;size:16"`
	GwFreq       string `json:"gw_freq" gorm:"comment:网关频率"`
	Rssi         string `json:"rssi" gorm:"comment:RSSI"`
	Snr          string `json:"snr" gorm:"comment:信噪比"`
	LossRate     string `json:"loss_rate" gorm:"comment:丢包率"`
	LossInfo     string `json:"loss_info" gorm:"comment:丢包信息"`
	LastData     string `json:"last_data" gorm:"comment:最后一包数据"`
	LastDataTime string `json:"last_data_time" gorm:"comment:最后一包数据的时间"`
	DelayData    string `json:"delay_data" gorm:"comment:延时发送的数据"`
	UserId       uint   `json:"user_id" gorm:"comment:用户ID"`
}

type ExportInfo struct {
	FileName string                 `json:"fileName"`
	DevType  string                 `json:"devType"`
	InfoList []ListTerminalResponse `json:"infoList"`
}
