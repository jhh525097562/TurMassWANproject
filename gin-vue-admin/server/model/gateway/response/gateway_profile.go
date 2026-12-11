package response

type RateCfgProfileResponse struct {
	RateMode    uint `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkLen   uint `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen uint `json:"downlink_len" gorm:"comment:下行长度"`
}

type GetGatewayProfileResponse struct {
	Id           int                      `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	ProfileName  string                   `json:"profile_name" gorm:"comment:模板名;size:128"`
	DevType      uint                     `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      uint                     `json:"dev_mode" gorm:"comment:设备模式"`
	NwkNum       uint                     `json:"nwk_num" gorm:"comment:网络编号"`
	FreqMajor    uint                     `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor    uint                     `json:"freq_minor" gorm:"comment:信道次号"`
	RateMode     uint                     `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkNum    uint                     `json:"uplink_num" gorm:"comment:上行个数"`
	DownlinkNum  uint                     `json:"downlink_num" gorm:"comment:下行个数"`
	BrdLen       uint                     `json:"brd_len" gorm:"comment:广播长度"`
	UplinkLen    uint                     `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen  uint                     `json:"downlink_len" gorm:"comment:下行长度"`
	SlotCfgValue string                   `json:"slot_cfg_value" gorm:"comment:时隙配置组合"`
	RateNum      uint                     `json:"rate_num" gorm:"comment:速率个数"`
	RateCfgs     []RateCfgProfileResponse `json:"rate_cfgs" gorm:"comment:速率配置"`
	TddNum       uint                     `json:"tdd_num" gorm:"comment:TDD个数"`
	UserId       uint                     `json:"user_id" gorm:"comment:用户ID"`
}

type RateCfgProfileList struct {
	RateMode    uint `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkLen   uint `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen uint `json:"downlink_len" gorm:"comment:下行长度"`
}

type ListGatewayProfileResponse struct {
	Id              int                  `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	ProfileName     string               `json:"profile_name" gorm:"comment:模板名;size:128"`
	DevType         uint                 `json:"dev_type" gorm:"comment:设备类型"`
	DevMode         uint                 `json:"dev_mode" gorm:"comment:设备模式"`
	DevModeDesc     string               `json:"dev_mode_desc" gorm:"comment:设备模式说明"`
	NwkNum          uint                 `json:"nwk_num" gorm:"comment:网络编号"`
	FreqMajor       uint                 `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor       uint                 `json:"freq_minor" gorm:"comment:信道次号"`
	RateMode        uint                 `json:"rate_mode" gorm:"comment:速率模式"`
	RateModeDesc    string               `json:"rate_mode_desc" gorm:"comment:速率模式说明"`
	UplinkNum       uint                 `json:"uplink_num" gorm:"comment:上行个数"`
	UplinkNumDesc   string               `json:"uplink_num_desc" gorm:"comment:上行个数说明"`
	DownlinkNum     uint                 `json:"downlink_num" gorm:"comment:下行个数"`
	DownlinkNumDesc string               `json:"downlink_num_desc" gorm:"comment:下行个数说明"`
	BrdLen          uint                 `json:"brd_len" gorm:"comment:广播长度"`
	BrdLenDesc      string               `json:"brd_len_desc" gorm:"comment:广播长度说明"`
	UplinkLen       uint                 `json:"uplink_len" gorm:"comment:上行长度"`
	UplinkLenDesc   string               `json:"uplink_len_desc" gorm:"comment:上行长度说明"`
	DownlinkLen     uint                 `json:"downlink_len" gorm:"comment:下行长度"`
	DownlinkLenDesc string               `json:"downlink_len_desc" gorm:"comment:下行长度说明"`
	SlotCfg         string               `json:"slot_cfg" gorm:"comment:时隙配置"`
	RateNum         uint                 `json:"rate_num" gorm:"comment:速率个数"`
	RateCfgs        []RateCfgProfileList `json:"rate_cfgs" gorm:"comment:速率配置"`
	RateCfgDesc     string               `json:"rate_cfg_desc" gorm:"comment:速率配置说明"`
	TddNum          uint                 `json:"tdd_num" gorm:"comment:TDD个数"`
	TddNumDesc      string               `json:"tdd_num_desc" gorm:"comment:TDD个数说明"`
	FrameLen        string               `json:"frame_len" gorm:"comment:帧长"`
	UserId          uint                 `json:"user_id" gorm:"comment:用户ID"`
}
