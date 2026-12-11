package response

type RateCfgResponse struct {
	RateMode    uint `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkLen   uint `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen uint `json:"downlink_len" gorm:"comment:下行长度"`
}

type GetGatewayResponse struct {
	GwId            string            `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
	DevType         uint              `json:"dev_type" gorm:"comment:设备类型"`
	GwType          uint              `json:"gw_type" gorm:"comment:网关类型"`
	NwkNum          uint              `json:"nwk_num" gorm:"comment:网络编号"`
	BcnFreq         uint              `json:"bcn_freq" gorm:"comment:BCN频率"`
	Chan0Freq       uint              `json:"chan0_freq" gorm:"comment:通道0频率"`
	OtherChanMethod uint              `json:"other_chan_method" gorm:"comment:其他通道配置方式"`
	Chan1Freq       uint              `json:"chan1_freq" gorm:"comment:通道1频率"`
	Chan2Freq       uint              `json:"chan2_freq" gorm:"comment:通道2频率"`
	Chan3Freq       uint              `json:"chan3_freq" gorm:"comment:通道3频率"`
	FreqMajor       uint              `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor       uint              `json:"freq_minor" gorm:"comment:信道次号"`
	Txp             int               `json:"txp" gorm:"comment:发射功率挡位"`
	SlotCfgMethod   uint              `json:"slot_cfg_method" gorm:"comment:时隙配置方式"`
	RateMode        uint              `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkNum       uint              `json:"uplink_num" gorm:"comment:上行个数"`
	DownlinkNum     uint              `json:"downlink_num" gorm:"comment:下行个数"`
	BrdLen          uint              `json:"brd_len" gorm:"comment:广播长度"`
	UplinkLen       uint              `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen     uint              `json:"downlink_len" gorm:"comment:下行长度"`
	SlotCfgValue    string            `json:"slot_cfg_value" gorm:"comment:时隙配置组合"`
	GpsEnable       uint              `json:"gps_enable" gorm:"comment:GPS同步开关"`
	RateNum         uint              `json:"rate_num" gorm:"comment:速率个数"`
	RateCfgs        []RateCfgResponse `json:"rate_cfgs" gorm:"comment:速率配置"`
	TddNum          uint              `json:"tdd_num" gorm:"comment:TDD个数"`
	WorCfgMethod    uint              `json:"wor_cfg_method" gorm:"comment:唤醒配置方式"`
	WorMode         uint              `json:"wor_mode" gorm:"comment:唤醒模式"`
	WorFreq         uint              `json:"wor_freq" gorm:"comment:唤醒频率"`
	WorPeriod       uint              `json:"wor_period" gorm:"comment:唤醒周期"`
	RelatedId       string            `json:"related_id" gorm:"comment:关联网关ID"`
	Description     string            `json:"description" gorm:"comment:网关描述"`
	UserId          uint              `json:"user_id" gorm:"comment:用户ID"`
}

type RateCfgList struct {
	RateMode    string `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkLen   string `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen string `json:"downlink_len" gorm:"comment:下行长度"`
}

type ListGatewayResponse struct {
	GwId          string        `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
	DevType       uint          `json:"dev_type" gorm:"comment:设备类型"`
	DevMode       string        `json:"dev_mode" gorm:"comment:设备模式"`
	NwkNum        string        `json:"nwk_num" gorm:"comment:网络编号"`
	BcnFreq       string        `json:"bcn_freq" gorm:"comment:BCN频率"`
	Chan0Freq     string        `json:"chan0_freq" gorm:"comment:通道0频率"`
	Chan1Freq     string        `json:"chan1_freq" gorm:"comment:通道1频率"`
	Chan2Freq     string        `json:"chan2_freq" gorm:"comment:通道2频率"`
	Chan3Freq     string        `json:"chan3_freq" gorm:"comment:通道3频率"`
	FreqMajor     string        `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor     string        `json:"freq_minor" gorm:"comment:信道次号"`
	Txp           string        `json:"txp" gorm:"comment:发射功率挡位"`
	SlotCfg       string        `json:"slot_cfg" gorm:"comment:时隙配置"`
	RateNum       string        `json:"rate_num" gorm:"comment:速率个数"`
	RateCfgs      []RateCfgList `json:"rate_cfgs" gorm:"comment:速率配置"`
	RateCfgDesc   string        `json:"rate_cfg_desc" gorm:"comment:速率配置说明"`
	TddNum        string        `json:"tdd_num" gorm:"comment:TDD个数"`
	WorMode       string        `json:"wor_mode" gorm:"comment:唤醒模式"`
	WorFreq       string        `json:"wor_freq" gorm:"comment:唤醒频率"`
	WorPeriod     string        `json:"wor_period" gorm:"comment:唤醒周期"`
	RelatedId     string        `json:"related_id" gorm:"comment:关联网关ID"`
	TestMode      string        `json:"test_mode" gorm:"comment:测试模式"`
	SlotUseBrief  string        `json:"slot_use_brief" gorm:"comment:时隙使用摘要"`
	SlotUseDetail string        `json:"slot_use_detail" gorm:"comment:时隙使用详情"`
	AliveTime     string        `json:"alive_time" gorm:"comment:保活时间"`
	AliveDetail   string        `json:"alive_detail" gorm:"comment:保活详情"`
	FrameLen      string        `json:"frame_len" gorm:"comment:帧长"`
	Description   string        `json:"description" gorm:"comment:网关描述"`
	UserId        uint          `json:"user_id" gorm:"comment:用户ID"`
}

type ExportInfo struct {
	FileName string                `json:"fileName"`
	DevType  string                `json:"devType""`
	InfoList []ListGatewayResponse `json:"infoList"`
}
