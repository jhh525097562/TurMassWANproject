package system

import (
	"fmt"
)

type UserApplication struct {
	UserId        uint   `json:"user_id" gorm:"not null;unique;primary_key;comment:用户ID"` // 用户ID
	Mode          string `json:"mode" gorm:"not null;comment:应用模式;size:32"`               // 应用模式
	Protocol      string `json:"protocol" gorm:"not null;comment:协议;size:8"`              // 协议
	Ip            string `json:"ip" gorm:"not null;comment:IP;size:16"`                   // IP
	Port          uint   `json:"port" gorm:"not null;comment:端口"`                         // 端口
	UserName      string `json:"user_name" gorm:"not null;comment:帐号;size:32"`            // 帐号
	Password      string `json:"password" gorm:"not null;comment:密码;size:32"`             // 密码
	UplinkTopic   string `json:"uplink_topic" gorm:"not null;comment:上行主题;size:128"`      // 上行主题
	DownlinkTopic string `json:"downlink_topic" gorm:"not null;comment:下行主题;size:128"`    // 下行主题
}

func (ua UserApplication) TableName() string {
	return "t_user_application"
}

type GetByUser struct {
	UserId uint `json:"user_id" form:"user_id"`
}

func (ua UserApplication) Verify() error {
	if ua.Mode != "Close" {
		if (ua.Port < 1) || (ua.Port > 65535) {
			return fmt.Errorf("端口错误(%d)", ua.Port)
		}

		if (ua.UplinkTopic == "turmasswan/ns/uplink") || (ua.DownlinkTopic == "turmasswan/ns/uplink") {
			return fmt.Errorf("turmasswan/ns/uplink已被NS内部使用")
		}

		if (ua.UplinkTopic == "turmasswan/ns/downlink") || (ua.DownlinkTopic == "turmasswan/ns/downlink") {
			return fmt.Errorf("turmasswan/ns/downlink已被NS内部使用")
		}
	}

	return nil
}
