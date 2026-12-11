package memctrl

import (
	"time"
	"turmass-wan-ns-exchange/internal/package/common"
)

// 卸载
// sudo apt purge mysql-* -y
// sudo apt autoremove -y
// sudo apt autoclean

// 安装
// sudo apt-get update
// sudo apt-get install mysql-server -y
// sudo cat /etc/mysql/debian.cnf
// mysql -udebian-sys-maint -pXXXXXX   // -p后面密钥需要根据上一条明天查询结果填充
// use mysql;
// create database turmasswan;
// ALTER USER 'root'@'localhost' IDENTIFIED WITH mysql_native_password BY 'REPLACE_WITH_DATABASE_PASSWORD';
// flush privileges;
// exit;
// sudo vi /etc/mysql/mysql.conf.d/mysqld.cnf // 注释掉bind-address行，例如：#bind-address = 127.0.0.1
// sudo service mysql restart

// 设置root的host为%
// use mysql;
// update user set host='%' where user='root';
// select user, host from user;
// sudo service mysql restart

// 如果部署阿里云，还需要增加3306的nat规则

// 数据库连接参数
type DbInitParm struct {
	Url        string
	DataSource string
	UserName   string
	Password   string
	Timeout    time.Duration
}

// 路由信息
type RouteInfo struct {
	GwId    string `json:"gw_id"`
	TddIdx  uint8  `json:"tdd_idx"`
	RateIdx uint8  `json:"rate_idx"`
	Rssi    int    `json:"rssi"`
	Snr     int    `json:"snr"`
	Time    time.Time
}

// 上行数据
type UplinkDataDb struct {
	DevEui20   string
	DevType    uint8
	DevMode    uint8
	NwkId      uint32
	NwkAddr    uint32
	GwId       string
	Rssi       int
	Snr        int
	Txp        int
	FreqOffset int
	Cnt        uint
	Port       uint8
	Data       string
	LossRate   string
	FirstTime  time.Time
	RouteInfos []RouteInfo
}

// 下行数据
type DownlinkDataDb struct {
	DevEui20 string
	DevType  uint8
	DevMode  uint8
	NwkId    uint32
	NwkAddr  uint32
	GwId     string
	Cnt      uint
	Port     uint8
	Data     string
}

// 广播数据
type BroadcastDataDb struct {
	GwId    string
	DevType uint8
	DevMode uint8
	Cnt     uint
	Port    uint8
	Data    string
}

// 数据库控制器接口
type DbControlIntf interface {
	Init(initParm *DbInitParm) error
	Uninit()
	UpdateTerminalJoinInfo(info *common.TerminalJoinInfo) error
	UpdateTerminalDisassociationInfo(devEui20 string) error
	CleanTerminalDelayData(devEui20 string) error
	GetTerminalInfos(devEui20s []string) (map[string]*common.TerminalInfo, error)
	GetAllTerminalInfo() (map[uint32]*common.TerminalInfo, error)

	UpdateGatewayTestMode(gwId string, testMode uint8) error
	UpdateGatewayAliveTime(gwId, aliveDetail string) error
	UpdateGatewayScanResult(gwId, scanResult string) error
	GetGatewayInfos(gwIds []string) (map[string]*common.GatewayInfo, error)
	GetAllGatewayInfo() (map[string]*common.GatewayInfo, error)

	AddUplinkData(uplinkDatas []UplinkDataDb, userId uint)
	AddDownlinkData(downlinkDatas []DownlinkDataDb, userId uint)
	AddBroadcastData(broadcastDatas []BroadcastDataDb, userId uint) error
}

// 新建数据库控制器
func NewDbControl() DbControlIntf {
	return &DbControl{}
}
