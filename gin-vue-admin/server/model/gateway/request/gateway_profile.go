package request

import (
	"fmt"

	"github.com/flipped-aurora/gin-vue-admin/server/model/common/request"
)

type RateCfgProfileRequest struct {
	RateMode    uint `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkLen   uint `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen uint `json:"downlink_len" gorm:"comment:下行长度"`
}

type AddGatewayProfileRequest struct {
	Id           int                     `json:"id" gorm:"not null;unique;primary_key;comment:ID"`
	ProfileName  string                  `json:"profile_name" gorm:"comment:模板名;size:128"`
	DevType      uint                    `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      uint                    `json:"dev_mode" gorm:"comment:设备模式"`
	NwkNum       uint                    `json:"nwk_num" gorm:"comment:网络编号"`
	FreqMajor    uint                    `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor    uint                    `json:"freq_minor" gorm:"comment:信道次号"`
	RateMode     uint                    `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkNum    uint                    `json:"uplink_num" gorm:"comment:上行个数"`
	DownlinkNum  uint                    `json:"downlink_num" gorm:"comment:下行个数"`
	BrdLen       uint                    `json:"brd_len" gorm:"comment:广播长度"`
	UplinkLen    uint                    `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen  uint                    `json:"downlink_len" gorm:"comment:下行长度"`
	SlotCfgValue string                  `json:"slot_cfg_value" gorm:"comment:时隙配置组合"`
	RateNum      uint                    `json:"rate_num" gorm:"comment:速率个数"`
	RateCfgs     []RateCfgProfileRequest `json:"rate_cfgs" gorm:"comment:速率配置"`
	TddNum       uint                    `json:"tdd_num" gorm:"comment:TDD个数"`
	UserId       uint                    `json:"user_id" gorm:"comment:用户ID"`
}

func (agpr AddGatewayProfileRequest) Verify() error {
	if len(agpr.ProfileName) > 128 {
		return fmt.Errorf("模板名长度错误(%s)", agpr.ProfileName)
	}

	if (agpr.FreqMajor == 0) || (agpr.FreqMajor > 10) {
		return fmt.Errorf("信道主号错误(%d)", agpr.FreqMajor)
	}

	if (agpr.FreqMinor == 0) || (agpr.FreqMinor > 8) {
		return fmt.Errorf("信道次号错误(%d)", agpr.FreqMinor)
	}

	if (agpr.NwkNum == 0) || (agpr.NwkNum > 32) {
		return fmt.Errorf("网络编号错误(%d)", agpr.NwkNum)
	}

	if (agpr.TddNum == 0) || (agpr.TddNum > 100) {
		return fmt.Errorf("TDD个数错误(%d)", agpr.TddNum)
	}

	if (agpr.RateNum == 0) || (agpr.RateNum > 4) {
		return fmt.Errorf("速率个数错误(%d)", agpr.RateNum)
	} else if len(agpr.RateCfgs) < int(agpr.RateNum) {
		return fmt.Errorf("速率配置个数错误(%d)", agpr.RateNum)
	}

	for rateCfgIndex, rateCfg := range agpr.RateCfgs {
		if rateCfgIndex < int(agpr.RateNum) {
			if rateCfg.RateMode > 7 {
				return fmt.Errorf("第%d个速率模式错误(%d)", rateCfgIndex+1, rateCfg.RateMode)
			} else if rateCfg.RateMode < 4 {
				if (rateCfg.UplinkLen == 0) || (rateCfg.UplinkLen > LOW_RATE_LEN_MAX) {
					return fmt.Errorf("第%d个上行长度错误(%d)", rateCfgIndex+1, rateCfg.UplinkLen)
				}

				if (rateCfg.DownlinkLen == 0) || (rateCfg.DownlinkLen > LOW_RATE_LEN_MAX) {
					return fmt.Errorf("第%d个下行长度错误(%d)", rateCfgIndex+1, rateCfg.DownlinkLen)
				}
			} else if rateCfg.RateMode < 7 {
				if (rateCfg.UplinkLen == 0) || (rateCfg.UplinkLen > MIDDLE_RATE_LEN_MAX) {
					return fmt.Errorf("第%d个上行长度错误(%d)", rateCfgIndex+1, rateCfg.UplinkLen)
				}

				if (rateCfg.DownlinkLen == 0) || (rateCfg.DownlinkLen > MIDDLE_RATE_LEN_MAX) {
					return fmt.Errorf("第%d个下行长度错误(%d)", rateCfgIndex+1, rateCfg.DownlinkLen)
				}
			} else {
				if (rateCfg.UplinkLen == 0) || (rateCfg.UplinkLen > HIGH_RATE_LEN_MAX) {
					return fmt.Errorf("第%d个上行长度错误(%d)", rateCfgIndex+1, rateCfg.UplinkLen)
				}

				if (rateCfg.DownlinkLen == 0) || (rateCfg.DownlinkLen > HIGH_RATE_LEN_MAX) {
					return fmt.Errorf("第%d个下行长度错误(%d)", rateCfgIndex+1, rateCfg.DownlinkLen)
				}
			}
		} else {
			break
		}
	}

	return nil
}

type DeleteGatewayProfileRequest struct {
	Ids []int `json:"ids" form:"ids"`
}

type GetGatewayProfileRequest struct {
	Id int `json:"id" form:"id"`
}

type ListGatewayProfileRequest struct {
	request.PageInfo
	UserId      uint   `json:"user_id" form:"user_id"`
	DevType     uint   `json:"dev_type" form:"dev_type"`
	ProfileName string `json:"profile_name" form:"profile_name"`
}
