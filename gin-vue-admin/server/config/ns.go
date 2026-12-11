package config

type Ns struct {
	MqttUrl           string `mapstructure:"mqtt-url" json:"mqtt-url" yaml:"mqtt-url"`                                  // MQTT的URL
	MqttUserName      string `mapstructure:"mqtt-user-name" json:"mqtt-user-name" yaml:"mqtt-user-name"`                // MQTT的用户名
	MqttPassword      string `mapstructure:"mqtt-password" json:"mqtt-password" yaml:"mqtt-password"`                   // MQTT的密钥
	MqttUplinkTopic   string `mapstructure:"mqtt-uplink-topic" json:"mqtt-uplink-topic" yaml:"mqtt-uplink-topic"`       // MQTT的上行Topic
	MqttDownlinkTopic string `mapstructure:"mqtt-downlink-topic" json:"mqtt-downlink-topic" yaml:"mqtt-downlink-topic"` // MQTT的下行Topic
}
