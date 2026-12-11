package config

import (
	"encoding/xml"
	"fmt"
	"io/ioutil"
	"os"
	"strconv"
	"time"

	"github.com/sirupsen/logrus"
)

// ConfigXML
type ConfigXML struct {
	XMLName         xml.Name `xml:"TurMassWanNsExCfg"`
	MqttUserName    string   `xml:"MqttUserName"`
	MqttPassword    string   `xml:"MqttPassword"`
	GatewayMqttUrl  string   `xml:"GatewayMqttUrl"`
	NsMqttUrl       string   `xml:"NsMqttUrl"`
	NsDownlinkTopic string   `xml:"NsDownlinkTopic"`
	NsUplinkTopic   string   `xml:"NsUplinkTopic"`
	DbUrl           string   `xml:"DbUrl"` // IP:Port
	DbDataSource    string   `xml:"DbDataSource"`
	DbUserName      string   `xml:"DbUserName"`
	DbPassword      string   `xml:"DbPassword"`
	DbTimeout       string   `xml:"DbTimeout"`
	MergeTimeout    string   `xml:"MergeTimeout"`
	SynDbInterval   string   `xml:"SynDbInterval"` // 单位：分
	LogFormat       string   `xml:"LogFormat"`
	LogOutput       string   `xml:"LogOutput"`
	LogLevel        string   `xml:"LogLevel"`
}

// FixedConfig
type FixedConfig struct {
	MqttUserName    string
	MqttPassword    string
	GatewayMqttUrl  string
	NsMqttUrl       string
	NsDownlinkTopic string
	NsUplinkTopic   string
	DbUrl           string
	DbDataSource    string
	DbUserName      string
	DbPassword      string
	DbTimeout       int
	MergeTimeout    int
	SynDbInterval   int
}

// ChangedConfig
type ChangedConfig struct {
	LogFormat int
	LogOutput int
	LogLevel  int
}

// Config
type Config struct {
	FixedCfg   FixedConfig
	ChangedCfg ChangedConfig
}

// Init
func (cfg *Config) Init() error {
	cfgXML := ConfigXML{}

	cfg.FixedCfg.MqttUserName = ""
	cfg.FixedCfg.MqttPassword = ""
	cfg.FixedCfg.GatewayMqttUrl = "tcp://127.0.0.1:1883"
	cfg.FixedCfg.NsMqttUrl = "tcp://127.0.0.1:1883"
	cfg.FixedCfg.NsDownlinkTopic = "turmasswan/ns/downlink"
	cfg.FixedCfg.NsUplinkTopic = "turmasswan/ns/uplink"
	cfg.FixedCfg.DbUrl = "127.0.0.1:3306"
	cfg.FixedCfg.DbDataSource = "turmasswan"
	cfg.FixedCfg.DbUserName = ""
	cfg.FixedCfg.DbPassword = ""
	cfg.FixedCfg.DbTimeout = 5
	cfg.FixedCfg.MergeTimeout = 250
	cfg.FixedCfg.SynDbInterval = 10
	cfg.ChangedCfg.LogFormat = 1
	cfg.ChangedCfg.LogOutput = 0
	cfg.ChangedCfg.LogLevel = 4

	file, openErr := os.Open("../../configs/exchange_config.xml")
	if openErr != nil {
		file, openErr = os.Open("./exchange_config.xml")
	}
	if openErr == nil {
		defer file.Close()
		if fileData, readErr := ioutil.ReadAll(file); readErr != nil {
			logrus.Errorf("本地配置文件读取失败，因为%s", readErr.Error())
		} else if parseErr := xml.Unmarshal(fileData, &cfgXML); parseErr != nil {
			logrus.Errorf("本地配置文件解析失败%s", parseErr.Error())
		} else {
			cfg.FixedCfg.MqttUserName = cfg.getXmlStringFormat(cfgXML.MqttUserName, "")
			cfg.FixedCfg.MqttPassword = cfg.getXmlStringFormat(cfgXML.MqttPassword, "")
			cfg.FixedCfg.GatewayMqttUrl = cfg.getXmlStringFormat(cfgXML.GatewayMqttUrl, "tcp://127.0.0.1:1883")
			cfg.FixedCfg.NsMqttUrl = cfg.getXmlStringFormat(cfgXML.NsMqttUrl, "tcp://127.0.0.1:1883")
			cfg.FixedCfg.NsDownlinkTopic = cfg.getXmlStringFormat(cfgXML.NsDownlinkTopic, "turmasswan/ns/downlink")
			cfg.FixedCfg.NsUplinkTopic = cfg.getXmlStringFormat(cfgXML.NsUplinkTopic, "turmasswan/ns/uplink")
			cfg.FixedCfg.DbUrl = cfg.getXmlStringFormat(cfgXML.DbUrl, "127.0.0.1:3306")
			cfg.FixedCfg.DbDataSource = cfg.getXmlStringFormat(cfgXML.DbDataSource, "turmasswan")
			cfg.FixedCfg.DbUserName = cfg.getXmlStringFormat(cfgXML.DbUserName, "")
			cfg.FixedCfg.DbPassword = cfg.getXmlStringFormat(cfgXML.DbPassword, "")
			cfg.FixedCfg.DbTimeout = cfg.getXmlIntFormat(cfgXML.DbTimeout, 5)
			cfg.FixedCfg.MergeTimeout = cfg.getXmlIntFormat(cfgXML.MergeTimeout, 250)
			cfg.FixedCfg.SynDbInterval = cfg.getXmlIntFormat(cfgXML.SynDbInterval, 10)
			cfg.ChangedCfg.LogFormat = cfg.getXmlIntFormat(cfgXML.LogFormat, 1)
			cfg.ChangedCfg.LogOutput = cfg.getXmlIntFormat(cfgXML.LogOutput, 0)
			cfg.ChangedCfg.LogLevel = cfg.getXmlIntFormat(cfgXML.LogLevel, 4)
		}
	}

	fmt.Printf("%#v\n", cfg)
	go cfg.Refresh()

	return nil
}

// Refresh
func (cfg *Config) Refresh() {
	var logFormat, logOutput, logLevel int = cfg.ChangedCfg.LogFormat, cfg.ChangedCfg.LogOutput, cfg.ChangedCfg.LogLevel
	cfgXML := ConfigXML{}

	for {
		time.Sleep(5 * time.Second)

		file, openErr := os.Open("../../configs/exchange_config.xml")
		if openErr != nil {
			file, openErr = os.Open("./exchange_config.xml")
		}
		if openErr == nil {
			if fileData, readErr := ioutil.ReadAll(file); readErr != nil {
				logrus.Errorf("本地配置文件读取失败，因为%s", readErr.Error())
			} else if parseErr := xml.Unmarshal(fileData, &cfgXML); parseErr != nil {
				logrus.Errorf("本地配置文件解析失败，因为%s", parseErr.Error())
			} else {
				logFormat = cfg.getXmlIntFormat(cfgXML.LogFormat, cfg.ChangedCfg.LogFormat)
				logOutput = cfg.getXmlIntFormat(cfgXML.LogOutput, cfg.ChangedCfg.LogOutput)
				logLevel = cfg.getXmlIntFormat(cfgXML.LogLevel, cfg.ChangedCfg.LogLevel)

				if logFormat != cfg.ChangedCfg.LogFormat {
					cfg.ChangedCfg.LogFormat = logFormat
				}
				if logOutput != cfg.ChangedCfg.LogOutput {
					cfg.ChangedCfg.LogOutput = logOutput
				}
				if logLevel != cfg.ChangedCfg.LogLevel {
					cfg.ChangedCfg.LogLevel = logLevel
				}
			}

			file.Close()
		}
	}
}

// getXmlStringFormat
func (cfg *Config) getXmlStringFormat(xmlParm string, defaultValue string) string {
	if xmlParm == "" {
		return defaultValue
	}

	return xmlParm
}

// getXmlIntFormat
func (cfg *Config) getXmlIntFormat(xmlParm string, defaultValue int) int {
	getValue, err := strconv.Atoi(xmlParm)
	if err != nil {
		return defaultValue
	}

	return getValue
}
