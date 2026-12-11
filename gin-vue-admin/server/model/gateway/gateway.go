package gateway

import (
	"encoding/hex"
	"fmt"
)

const (
	FREQ_MIN            = 50000000
	FREQ_MAX            = 1040000000
	LOW_RATE_LEN_MAX    = 245
	MIDDLE_RATE_LEN_MAX = 401
	HIGH_RATE_LEN_MAX   = 505
)

type Gateway struct {
	GwId         string `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
	DevType      uint   `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      uint   `json:"dev_mode" gorm:"comment:设备模式"`
	NwkNum       uint   `json:"nwk_num" gorm:"comment:网络编号"`
	BcnFreq      uint   `json:"bcn_freq" gorm:"comment:BCN频率"`
	Chan0Freq    uint   `json:"chan0_freq" gorm:"comment:通道0频率"`
	Chan1Freq    uint   `json:"chan1_freq" gorm:"comment:通道1频率"`
	Chan2Freq    uint   `json:"chan2_freq" gorm:"comment:通道2频率"`
	Chan3Freq    uint   `json:"chan3_freq" gorm:"comment:通道3频率"`
	FreqMajor    uint   `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor    uint   `json:"freq_minor" gorm:"comment:信道次号"`
	Txp          int    `json:"txp" gorm:"comment:发射功率挡位"`
	SlotCfg      string `json:"slot_cfg" gorm:"comment:时隙配置"`
	GpsEnable    uint   `json:"gps_enable" gorm:"comment:GPS同步开关"`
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
	FrameLen     uint   `json:"frame_len" gorm:"comment:帧长"`
	TddNum       uint   `json:"tdd_num" gorm:"comment:TDD个数"`
	WorMode      uint   `json:"wor_mode" gorm:"comment:唤醒模式"`
	WorFreq      uint   `json:"wor_freq" gorm:"comment:唤醒频率"`
	WorPeriod    uint   `json:"wor_period" gorm:"comment:唤醒周期"`
	RelatedId    string `json:"related_id" gorm:"comment:关联网关ID"`
	Description  string `json:"description" gorm:"comment:网关描述"`
	UserId       uint   `json:"user_id" gorm:"comment:用户ID"`
}

func (g Gateway) TableName() string {
	return "t_gateway_basic_info"
}

func (g Gateway) Verify() error {
	if len(g.GwId) == 16 {
		if _, gwIdErr := hex.DecodeString(g.GwId); gwIdErr != nil {
			return fmt.Errorf("网关ID错误(%s)(%s)", gwIdErr.Error(), g.GwId)
		}
	} else {
		return fmt.Errorf("网关ID长度错误(%s)", g.GwId)
	}

	if (g.FreqMajor == 0) || (g.FreqMajor > 10) {
		return fmt.Errorf("信道主号错误(%d)", g.FreqMajor)
	}

	if (g.FreqMinor == 0) || (g.FreqMinor > 8) {
		return fmt.Errorf("信道次号错误(%d)", g.FreqMinor)
	}

	if (g.NwkNum == 0) || (g.NwkNum > 32) {
		return fmt.Errorf("网络编号错误(%d)", g.NwkNum)
	}

	if (g.TddNum == 0) || (g.TddNum > 100) {
		return fmt.Errorf("TDD个数错误(%d)", g.TddNum)
	}

	if (g.RateNum == 0) || (g.RateNum > 4) {
		return fmt.Errorf("速率个数错误(%d)", g.RateNum)
	}

	if g.RateMode1 > 7 {
		return fmt.Errorf("1号速率模式错误(%d)", g.RateMode1)
	} else if g.RateMode1 < 4 {
		if (g.UplinkLen1 == 0) || (g.UplinkLen1 > LOW_RATE_LEN_MAX) {
			return fmt.Errorf("1号上行长度错误(%d)", g.UplinkLen1)
		}

		if (g.DownlinkLen1 == 0) || (g.DownlinkLen1 > LOW_RATE_LEN_MAX) {
			return fmt.Errorf("1号下行长度错误(%d)", g.DownlinkLen1)
		}
	} else if g.RateMode1 < 7 {
		if (g.UplinkLen1 == 0) || (g.UplinkLen1 > MIDDLE_RATE_LEN_MAX) {
			return fmt.Errorf("1号上行长度错误(%d)", g.UplinkLen1)
		}

		if (g.DownlinkLen1 == 0) || (g.DownlinkLen1 > MIDDLE_RATE_LEN_MAX) {
			return fmt.Errorf("1号下行长度错误(%d)", g.DownlinkLen1)
		}
	} else {
		if (g.UplinkLen1 == 0) || (g.UplinkLen1 > HIGH_RATE_LEN_MAX) {
			return fmt.Errorf("1号上行长度错误(%d)", g.UplinkLen1)
		}

		if (g.DownlinkLen1 == 0) || (g.DownlinkLen1 > HIGH_RATE_LEN_MAX) {
			return fmt.Errorf("1号下行长度错误(%d)", g.DownlinkLen1)
		}
	}

	if g.RateNum > 1 {
		if g.RateMode2 > 7 {
			return fmt.Errorf("2号速率模式错误(%d)", g.RateMode2)
		} else if g.RateMode2 < 4 {
			if (g.UplinkLen2 == 0) || (g.UplinkLen2 > LOW_RATE_LEN_MAX) {
				return fmt.Errorf("2号上行长度错误(%d)", g.UplinkLen2)
			}

			if (g.DownlinkLen2 == 0) || (g.DownlinkLen2 > LOW_RATE_LEN_MAX) {
				return fmt.Errorf("2号下行长度错误(%d)", g.DownlinkLen2)
			}
		} else if g.RateMode2 < 7 {
			if (g.UplinkLen2 == 0) || (g.UplinkLen2 > MIDDLE_RATE_LEN_MAX) {
				return fmt.Errorf("2号上行长度错误(%d)", g.UplinkLen2)
			}

			if (g.DownlinkLen2 == 0) || (g.DownlinkLen2 > MIDDLE_RATE_LEN_MAX) {
				return fmt.Errorf("2号下行长度错误(%d)", g.DownlinkLen2)
			}
		} else {
			if (g.UplinkLen2 == 0) || (g.UplinkLen2 > HIGH_RATE_LEN_MAX) {
				return fmt.Errorf("2号上行长度错误(%d)", g.UplinkLen2)
			}

			if (g.DownlinkLen2 == 0) || (g.DownlinkLen2 > HIGH_RATE_LEN_MAX) {
				return fmt.Errorf("2号下行长度错误(%d)", g.DownlinkLen2)
			}
		}
	}

	if g.RateNum > 2 {
		if g.RateMode3 > 7 {
			return fmt.Errorf("3号速率模式错误(%d)", g.RateMode3)
		} else if g.RateMode3 < 4 {
			if (g.UplinkLen3 == 0) || (g.UplinkLen3 > LOW_RATE_LEN_MAX) {
				return fmt.Errorf("3号上行长度错误(%d)", g.UplinkLen3)
			}

			if (g.DownlinkLen3 == 0) || (g.DownlinkLen3 > LOW_RATE_LEN_MAX) {
				return fmt.Errorf("3号下行长度错误(%d)", g.DownlinkLen3)
			}
		} else if g.RateMode3 < 7 {
			if (g.UplinkLen3 == 0) || (g.UplinkLen3 > MIDDLE_RATE_LEN_MAX) {
				return fmt.Errorf("3号上行长度错误(%d)", g.UplinkLen3)
			}

			if (g.DownlinkLen3 == 0) || (g.DownlinkLen3 > MIDDLE_RATE_LEN_MAX) {
				return fmt.Errorf("3号下行长度错误(%d)", g.DownlinkLen3)
			}
		} else {
			if (g.UplinkLen3 == 0) || (g.UplinkLen3 > HIGH_RATE_LEN_MAX) {
				return fmt.Errorf("3号上行长度错误(%d)", g.UplinkLen3)
			}

			if (g.DownlinkLen3 == 0) || (g.DownlinkLen3 > HIGH_RATE_LEN_MAX) {
				return fmt.Errorf("3号下行长度错误(%d)", g.DownlinkLen3)
			}
		}
	}

	if g.RateNum > 3 {
		if g.RateMode4 > 7 {
			return fmt.Errorf("4号速率模式错误(%d)", g.RateMode4)
		} else if g.RateMode4 < 4 {
			if (g.UplinkLen4 == 0) || (g.UplinkLen4 > LOW_RATE_LEN_MAX) {
				return fmt.Errorf("4号上行长度错误(%d)", g.UplinkLen4)
			}

			if (g.DownlinkLen4 == 0) || (g.DownlinkLen4 > LOW_RATE_LEN_MAX) {
				return fmt.Errorf("4号下行长度错误(%d)", g.DownlinkLen4)
			}
		} else if g.RateMode4 < 7 {
			if (g.UplinkLen4 == 0) || (g.UplinkLen4 > MIDDLE_RATE_LEN_MAX) {
				return fmt.Errorf("4号上行长度错误(%d)", g.UplinkLen4)
			}

			if (g.DownlinkLen4 == 0) || (g.DownlinkLen4 > MIDDLE_RATE_LEN_MAX) {
				return fmt.Errorf("4号下行长度错误(%d)", g.DownlinkLen4)
			}
		} else {
			if (g.UplinkLen4 == 0) || (g.UplinkLen4 > HIGH_RATE_LEN_MAX) {
				return fmt.Errorf("4号上行长度错误(%d)", g.UplinkLen4)
			}

			if (g.DownlinkLen4 == 0) || (g.DownlinkLen4 > HIGH_RATE_LEN_MAX) {
				return fmt.Errorf("4号下行长度错误(%d)", g.DownlinkLen4)
			}
		}
	}

	return nil
}

type GatewaySlotUseInfo struct {
	GwId            string `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
	DevType         uint   `json:"dev_type" gorm:"comment:设备类型"`
	Chan0SlotUseTab string `json:"chan0_slot_use_tab" gorm:"comment:通道0的上行时隙使用表"`
	Chan1SlotUseTab string `json:"chan1_slot_use_tab" gorm:"comment:通道1的上行时隙使用表"`
	Chan2SlotUseTab string `json:"chan2_slot_use_tab" gorm:"comment:通道2的上行时隙使用表"`
	Chan3SlotUseTab string `json:"chan3_slot_use_tab" gorm:"comment:通道3的上行时隙使用表"`
	TestMode        uint   `json:"test_mode" gorm:"comment:测试模式"`
	AliveTime       string `json:"alive_time" gorm:"comment:保活时间"`
	AliveDetail     string `json:"alive_detail" gorm:"comment:保活详情"`
	ScanResult      string `json:"scan_result" gorm:"comment:扫频结果"`
	UserId          uint   `json:"user_id" gorm:"comment:用户ID"`
}

func (gsui GatewaySlotUseInfo) TableName() string {
	return "t_gateway_slot_use_info"
}
