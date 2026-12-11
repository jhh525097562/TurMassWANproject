package gateway

type GatewayProfile struct {
	Id           int    `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	ProfileName  string `json:"profile_name" gorm:"comment:模板名;size:128"`
	DevType      uint   `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      uint   `json:"dev_mode" gorm:"comment:设备模式"`
	NwkNum       uint   `json:"nwk_num" gorm:"comment:网络编号"`
	FreqMajor    uint   `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor    uint   `json:"freq_minor" gorm:"comment:信道次号"`
	SlotCfg      string `json:"slot_cfg" gorm:"comment:时隙配置"`
	RateNum      uint   `json:"rate_num" gorm:"comment:速率个数"`
	RateMode1    uint   `json:"rate_mode1" gorm:"comment:1号速率模式"`
	UplinkLen1   uint   `json:"uplink_len1" gorm:"comment:1号上行长度"`
	DownlinkLen1 uint   `json:"downlink_len1" gorm:"comment:1号下行长度"`
	RateMode2    uint   `json:"rate_mode2" gorm:"comment:2号速率模式"`
	UplinkLen2   uint   `json:"uplink_len2" gorm:"comment:2号上行长度"`
	DownlinkLen2 uint   `json:"downlink_len2" gorm:"comment:2号下行长度"`
	RateMode3    uint   `json:"rate_mode3" gorm:"comment:3号速率模式"`
	UplinkLen3   uint   `json:"uplink_len3" gorm:"comment:3号上行长度"`
	DownlinkLen3 uint   `json:"downlink_len3" gorm:"comment:3号下行长度"`
	RateMode4    uint   `json:"rate_mode4" gorm:"comment:4号速率模式"`
	UplinkLen4   uint   `json:"uplink_len4" gorm:"comment:4号上行长度"`
	DownlinkLen4 uint   `json:"downlink_len4" gorm:"comment:4号下行长度"`
	TddNum       uint   `json:"tdd_num" gorm:"comment:TDD个数"`
	UserId       uint   `json:"user_id" gorm:"comment:用户ID"`
}

func (gp GatewayProfile) TableName() string {
	return "t_gateway_profile_info"
}
