package request

import (
	"encoding/hex"
	"fmt"

	"github.com/flipped-aurora/gin-vue-admin/server/model/common/request"
)

const (
	FREQ_MIN            = 50000000
	FREQ_MAX            = 1040000000
	LOW_RATE_LEN_MAX    = 245
	MIDDLE_RATE_LEN_MAX = 401
	HIGH_RATE_LEN_MAX   = 505
)

type RateCfgRequest struct {
	RateMode    uint `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkLen   uint `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen uint `json:"downlink_len" gorm:"comment:下行长度"`
}

type AddGatewayRequest struct {
	GwId          string           `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
	DevType       uint             `json:"dev_type" gorm:"comment:设备类型"`
	GwType        uint             `json:"gw_type" gorm:"comment:网关类型"`
	NwkNum        uint             `json:"nwk_num" gorm:"comment:网络编号"`
	Chan0Freq     uint             `json:"chan0_freq" gorm:"comment:通道0频率"`
	Chan1Freq     uint             `json:"chan1_freq" gorm:"comment:通道1频率"`
	Chan2Freq     uint             `json:"chan2_freq" gorm:"comment:通道2频率"`
	Chan3Freq     uint             `json:"chan3_freq" gorm:"comment:通道3频率"`
	FreqMajor     uint             `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor     uint             `json:"freq_minor" gorm:"comment:信道次号"`
	Txp           *int             `json:"txp" gorm:"comment:发射功率挡位"`
	SlotCfgMethod uint             `json:"slot_cfg_method" gorm:"comment:时隙配置方式"`
	RateMode      uint             `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkNum     uint             `json:"uplink_num" gorm:"comment:上行个数"`
	DownlinkNum   uint             `json:"downlink_num" gorm:"comment:下行个数"`
	BrdLen        uint             `json:"brd_len" gorm:"comment:广播长度"`
	UplinkLen     uint             `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen   uint             `json:"downlink_len" gorm:"comment:下行长度"`
	SlotCfgNum    uint             `json:"slot_cfg_num" gorm:"comment:时隙配置序号"`
	SlotCfgValue  string           `json:"slot_cfg_value" gorm:"comment:时隙配置组合"`
	GpsEnable     uint             `json:"gps_enable" gorm:"comment:GPS同步开关"`
	RateNum       uint             `json:"rate_num" gorm:"comment:速率个数"`
	RateCfgs      []RateCfgRequest `json:"rate_cfgs" gorm:"comment:速率配置"`
	TddNum        uint             `json:"tdd_num" gorm:"comment:TDD个数"`
	WorCfgMethod  uint             `json:"wor_cfg_method" gorm:"comment:唤醒配置方式"`
	WorMode       uint             `json:"wor_mode" gorm:"comment:唤醒模式"`
	WorFreq       uint             `json:"wor_freq" gorm:"comment:唤醒频率"`
	WorPeriod     uint             `json:"wor_period" gorm:"comment:唤醒周期"`
	RelatedId     string           `json:"related_id" gorm:"comment:关联网关ID"`
	Description   string           `json:"description" gorm:"comment:网关描述"`
	Force         uint             `json:"force" gorm:"comment:强制添加"`
	UserId        uint             `json:"user_id" gorm:"comment:用户ID"`
}

func (agr AddGatewayRequest) Verify() error {
	if len(agr.GwId) == 16 {
		if _, gwIdErr := hex.DecodeString(agr.GwId); gwIdErr != nil {
			return fmt.Errorf("网关ID错误(%s)(%s)", gwIdErr.Error(), agr.GwId)
		}
	} else {
		return fmt.Errorf("网关ID长度错误(%s)", agr.GwId)
	}

	if (agr.FreqMajor == 0) || (agr.FreqMajor > 10) {
		return fmt.Errorf("信道主号错误(%d)", agr.FreqMajor)
	}

	if (agr.FreqMinor == 0) || (agr.FreqMinor > 8) {
		return fmt.Errorf("信道次号错误(%d)", agr.FreqMinor)
	}

	if (agr.NwkNum == 0) || (agr.NwkNum > 32) {
		return fmt.Errorf("网络编号错误(%d)", agr.NwkNum)
	}

	if (agr.TddNum == 0) || (agr.TddNum > 100) {
		return fmt.Errorf("TDD个数错误(%d)", agr.TddNum)
	}

	if agr.GpsEnable > 1 {
		return fmt.Errorf("GPS同步开关错误(%d)", agr.GpsEnable)
	}

	if (agr.RateNum == 0) || (agr.RateNum > 4) {
		return fmt.Errorf("速率个数错误(%d)", agr.RateNum)
	} else if len(agr.RateCfgs) < int(agr.RateNum) {
		return fmt.Errorf("速率配置个数错误(%d)", agr.RateNum)
	}

	for rateCfgIndex, rateCfg := range agr.RateCfgs {
		if rateCfgIndex < int(agr.RateNum) {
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

type DeleteGatewayRequest struct {
	GwIds []string `json:"gw_ids" form:"gw_ids"`
}

type GetGatewayRequest struct {
	GwId string `json:"gw_id" form:"gw_id"`
}

type ListGatewayRequest struct {
	request.PageInfo
	UserId      uint   `json:"user_id" form:"user_id"`
	GwId        string `json:"gw_id" form:"gw_id"`
	DevType     uint   `json:"dev_type" form:"dev_type"`
	Description string `json:"description" form:"description"`
	OrderKey    string `json:"orderKey" form:"orderKey"` // 排序
	Desc        bool   `json:"desc" form:"desc"`         // 排序方式:升序false(默认)|降序true
}

type DownlinkGatewayRequest struct {
	GwId           string `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
	DevType        uint   `json:"dev_type" gorm:"comment:设备类型"`
	Slot           uint   `json:"slot" gorm:"comment:广播数据时隙序号"`
	Port           uint   `json:"port" gorm:"comment:广播数据端口"`
	Data           string `json:"data" gorm:"comment:广播数据"`
	Disassociation uint   `json:"disassociation" gorm:"comment:释放"`
	TestMode       string `json:"test_mode" gorm:"comment:测试模式"`
	ScanMode       string `json:"scan_mode" gorm:"comment:扫频模式"`
	StartFreq      uint   `json:"start_freq" gorm:"comment:开始频率"`
	EndFreq        uint   `json:"end_freq" gorm:"comment:结束频率"`
}

func (dgr DownlinkGatewayRequest) Verify() error {
	if len(dgr.GwId) == 16 {
		if _, gwIdErr := hex.DecodeString(dgr.GwId); gwIdErr != nil {
			return fmt.Errorf("网关ID错误(%s)(%s)", gwIdErr.Error(), dgr.GwId)
		}
	} else {
		return fmt.Errorf("网关ID长度错误(%s)", dgr.GwId)
	}

	if len(dgr.TestMode) > 0 {
		if ((dgr.DevType == 0) && (dgr.TestMode != "0") && (dgr.TestMode != "1") && (dgr.TestMode != "2")) ||
			((dgr.DevType == 1) && (dgr.TestMode != "0") && (dgr.TestMode != "1") && (dgr.TestMode != "2") && (dgr.TestMode != "3") && (dgr.TestMode != "4")) {
			return fmt.Errorf("测试模式错误(%s)", dgr.TestMode)
		}
	} else if len(dgr.ScanMode) > 0 {
		if dgr.DevType != 1 {
			return fmt.Errorf("设备类型错误(%d)", dgr.DevType)
		} else if (dgr.ScanMode != "0") && (dgr.ScanMode != "1") && (dgr.ScanMode != "2") && (dgr.ScanMode != "3") {
			return fmt.Errorf("扫频模式错误(%s)", dgr.ScanMode)
		} else if (dgr.StartFreq < FREQ_MIN) || (dgr.StartFreq > FREQ_MAX) {
			return fmt.Errorf("开始频率错误(%d)", dgr.StartFreq)
		} else if (dgr.EndFreq < FREQ_MIN) || (dgr.EndFreq > FREQ_MAX) || (dgr.EndFreq < dgr.StartFreq) {
			return fmt.Errorf("结束频率错误(%d)", dgr.EndFreq)
		}
	} else {
		if _, dataErr := hex.DecodeString(dgr.Data); dataErr != nil {
			return fmt.Errorf("广播数据错误(%s)(%s)", dataErr.Error(), dgr.Data)
		} else if len(dgr.Data)/2 > 35 {
			return fmt.Errorf("广播数据长度%d错误，不能超过%d", len(dgr.Data)/2, 35)
		}
	}

	return nil
}

type ConfigGatewayRequest struct {
	GwId string `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
}

type ImportGatewayRequest struct {
	DevType uint `json:"dev_type" form:"dev_type"`
	UserId  uint `json:"user_id" form:"user_id"`
}
