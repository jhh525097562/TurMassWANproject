package terminal

import (
	"encoding/hex"
	"fmt"
	"time"
)

type Terminal struct {
	DevEui       string `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:20"`
	DevType      uint   `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      uint   `json:"dev_mode" gorm:"comment:设备模式"`
	AddrMode     uint   `json:"addr_mode" gorm:"comment:地址模式"`
	NwkId        uint   `json:"nwk_id" gorm:"comment:网络ID"`
	NwkAddr      uint   `json:"nwk_addr" gorm:"comment:网络地址"`
	SecurityMode uint   `json:"security_mode" gorm:"comment:安全模式"`
	RootKey      string `json:"root_key" gorm:"comment:根密钥;size:32"`
	WorId        uint   `json:"wor_id" gorm:"comment:唤醒ID"`
	RelatedId    string `json:"related_id" gorm:"comment:指定网关ID"`
	Description  string `json:"description" gorm:"comment:终端描述"`
	UserId       uint   `json:"user_id" gorm:"comment:用户ID"`
}

func (t Terminal) TableName() string {
	return "t_terminal_basic_info"
}

func (t Terminal) Verify() error {
	if len(t.DevEui) == 20 {
		if _, devEuiErr := hex.DecodeString(t.DevEui); devEuiErr != nil {
			return fmt.Errorf("设备EUI错误(%s)(%s)", devEuiErr.Error(), t.DevEui[:16])
		}
	} else {
		return fmt.Errorf("设备EUI长度错误(%s)", t.DevEui[:16])
	}

	if t.DevMode > 1 {
		return fmt.Errorf("设备模式错误(%d)", t.DevMode)
	}

	if t.SecurityMode > 5 {
		return fmt.Errorf("安全模式错误(%d)", t.SecurityMode)
	}

	if len(t.RootKey) == 32 {
		if _, rootKeyErr := hex.DecodeString(t.RootKey); rootKeyErr != nil {
			return fmt.Errorf("根密钥错误(%s)(%s)", rootKeyErr.Error(), t.RootKey)
		}
	} else {
		return fmt.Errorf("根密钥长度错误(%s)", t.RootKey)
	}

	if len(t.RelatedId) == 16 {
		if _, relatedIdErr := hex.DecodeString(t.RelatedId); relatedIdErr != nil {
			return fmt.Errorf("指定网关ID错误(%s)(%s)", relatedIdErr.Error(), t.RelatedId)
		}
	} else if len(t.RelatedId) != 0 {
		return fmt.Errorf("指定网关ID长度错误(%s)", t.RelatedId)
	}

	return nil
}

type TerminalJoinInfo struct {
	DevEui      string    `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:20"`
	DevType     uint      `json:"dev_type" gorm:"comment:设备类型"`
	DevMode     uint      `json:"dev_mode" gorm:"comment:设备模式"`
	JoinType    uint      `json:"join_type" gorm:"comment:入网类型"`
	DevNonce    uint      `json:"dev_nonce" gorm:"comment:设备随机数，由终端产生"`
	JoinNonce   uint      `json:"join_nonce" gorm:"comment:应用层随机数，由NS产生"`
	RateIdx     uint      `json:"rate_idx" gorm:"comment:速率序号"`
	UpSlotIdx   uint      `json:"up_slot_idx" gorm:"comment:上行时隙号"`
	DownSlotIdx uint      `json:"down_slot_idx" gorm:"comment:下行时隙号"`
	DownLen     uint      `json:"down_len" gorm:"comment:下行时隙长度"`
	GwId        string    `json:"gw_id" gorm:"comment:网关ID;size:16"`
	GwChan      uint      `json:"gw_chan" gorm:"comment:网关通道"`
	GwFreq      uint      `json:"gw_freq" gorm:"comment:网关频率"`
	Rssi        int       `json:"rssi" gorm:"comment:RSSI"`
	Snr         int       `json:"snr" gorm:"comment:信噪比"`
	LossRate    string    `json:"loss_rate" gorm:"comment:丢包率"`
	LastData    string    `json:"last_data" gorm:"comment:最后一包数据"`
	DelayData   string    `json:"delay_data" gorm:"comment:延时发送的数据"`
	JoinVer     uint      `json:"join_ver" gorm:"comment:入网版本"`
	JoinTime    time.Time `json:"join_time" gorm:"comment:入网时间"`
	UserId      uint      `json:"user_id" gorm:"comment:用户ID"`
}

func (tji TerminalJoinInfo) TableName() string {
	return "t_terminal_join_info"
}
