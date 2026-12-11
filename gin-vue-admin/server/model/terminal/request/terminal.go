package request

import (
	"encoding/hex"
	"fmt"

	"github.com/flipped-aurora/gin-vue-admin/server/model/common/request"
)

type AddTerminalRequest struct {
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
	UserId       uint   `json:"user_id" gorm:"comment:用户ID"`
}

func (atr AddTerminalRequest) Verify() error {
	if len(atr.DevEui) == 16 {
		if atr.DevEui == "0000000000000000" {
			return fmt.Errorf("设备EUI不能为全0")
		} else if _, devEuiErr := hex.DecodeString(atr.DevEui); devEuiErr != nil {
			return fmt.Errorf("设备EUI错误(%s)(%s)", devEuiErr.Error(), atr.DevEui)
		}
	} else {
		return fmt.Errorf("设备EUI长度错误(%s)", atr.DevEui)
	}

	if atr.DevMode > 1 {
		return fmt.Errorf("设备模式错误(%d)", atr.DevMode)
	}

	if atr.SecurityMode > 5 {
		return fmt.Errorf("安全模式错误(%d)", atr.SecurityMode)
	}

	if len(atr.RootKey) == 32 {
		if _, rootKeyErr := hex.DecodeString(atr.RootKey); rootKeyErr != nil {
			return fmt.Errorf("根密钥错误(%s)(%s)", rootKeyErr.Error(), atr.RootKey)
		}
	} else {
		return fmt.Errorf("根密钥长度错误(%s)", atr.RootKey)
	}

	if len(atr.RelatedId) == 16 {
		if _, relatedIdErr := hex.DecodeString(atr.RelatedId); relatedIdErr != nil {
			return fmt.Errorf("指定网关ID错误(%s)(%s)", relatedIdErr.Error(), atr.RelatedId)
		}
	} else if len(atr.RelatedId) != 0 {
		return fmt.Errorf("指定网关ID长度错误(%s)", atr.RelatedId)
	}

	return nil
}

type DeleteTerminalRequest struct {
	DevEuis []string `json:"dev_euis" form:"dev_euis"`
	UserId  uint     `json:"user_id" form:"user_id"`
}

type GetTerminalRequest struct {
	DevEui string `json:"dev_eui" form:"dev_eui"`
	UserId uint   `json:"user_id" form:"user_id"`
}

type ListTerminalRequest struct {
	request.PageInfo
	UserId      uint   `json:"user_id" form:"user_id"`
	DevEui      string `json:"dev_eui" form:"dev_eui"`
	DevType     uint   `json:"dev_type" form:"dev_type"`
	Description string `json:"description" form:"description"`
	OrderKey    string `json:"orderKey" form:"orderKey"` // 排序
	Desc        bool   `json:"desc" form:"desc"`         // 排序方式:升序false(默认)|降序true
}

type DownlinkTerminalRequest struct {
	DevEui         string `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:16"`
	DevType        uint   `json:"dev_type" gorm:"comment:设备类型"`
	DevMode        string `json:"dev_mode" gorm:"comment:设备模式"`
	AddrMode       string `json:"addr_mode" gorm:"comment:地址模式"`
	NwkId          string `json:"nwk_id" gorm:"comment:网络ID"`
	NwkAddr        string `json:"nwk_addr" gorm:"comment:网络地址"`
	DownlinkLen    string `json:"downlink_len" gorm:"comment:下行时隙长度"`
	WakeupFlag     uint   `json:"wakeup_flag" gorm:"comment:唤醒发送标志"`
	DelayFlag      uint   `json:"delay_flag" gorm:"comment:延时发送标志"`
	Port           uint   `json:"port" gorm:"comment:下行数据端口"`
	Data           string `json:"data" gorm:"comment:下行数据"`
	Disassociation uint   `json:"disassociation" gorm:"comment:下线"`
	UserId         uint   `json:"user_id" gorm:"comment:用户ID"`
}

func (dtr DownlinkTerminalRequest) Verify() error {
	if len(dtr.DevEui) == 16 {
		if _, devEuiErr := hex.DecodeString(dtr.DevEui); devEuiErr != nil {
			return fmt.Errorf("设备EUI错误(%s)(%s)", devEuiErr.Error(), dtr.DevEui)
		}
	} else {
		return fmt.Errorf("设备EUI长度错误(%s)", dtr.DevEui)
	}

	if dtr.Disassociation == 0 {
		if len(dtr.NwkId) == 4 {
			if _, nwkIdErr := hex.DecodeString(dtr.NwkId); nwkIdErr != nil {
				return fmt.Errorf("网络ID错误(%s)(%s)", nwkIdErr.Error(), dtr.NwkId)
			}
		} else {
			return fmt.Errorf("网络ID长度错误(%s)", dtr.NwkId)
		}

		if len(dtr.NwkAddr) == 4 {
			if _, nwkAddrErr := hex.DecodeString(dtr.NwkAddr); nwkAddrErr != nil {
				return fmt.Errorf("网络地址错误(%s)(%s)", nwkAddrErr.Error(), dtr.NwkAddr)
			}
		} else {
			return fmt.Errorf("网络地址长度错误(%s)", dtr.NwkAddr)
		}

		if (dtr.DevMode != "0") && (dtr.DevMode != "CLASS A") && (dtr.DevMode != "1") && (dtr.DevMode != "CLASS C") {
			return fmt.Errorf("设备类型错误(%s)", dtr.DevType)
		}

		if dtr.Port > 201 {
			return fmt.Errorf("Port错误(%d)", dtr.Port)
		}

		if _, dataErr := hex.DecodeString(dtr.Data); dataErr != nil {
			return fmt.Errorf("下行数据错误(%s)(%s)", dataErr.Error(), dtr.Data)
		} else if len(dtr.Data)/2 > 2048 {
			return fmt.Errorf("下行数据长度%d错误，不能超过2048", len(dtr.Data)/2)
		}
	}

	return nil
}

type ImportTerminalRequest struct {
	DevType uint `json:"dev_type" form:"dev_type"`
	UserId  uint `json:"user_id" form:"user_id"`
}
