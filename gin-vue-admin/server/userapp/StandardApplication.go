package userapp

import (
	"crypto/tls"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"net"
	"strconv"
	"strings"
	"sync"
	"time"
	"unicode/utf8"

	mqtt "github.com/eclipse/paho.mqtt.golang"
	"github.com/flipped-aurora/gin-vue-admin/server/common"
	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway"
	gatewayRequest "github.com/flipped-aurora/gin-vue-admin/server/model/gateway/request"
	gatewayResponse "github.com/flipped-aurora/gin-vue-admin/server/model/gateway/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/system"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal"
	terminalRequest "github.com/flipped-aurora/gin-vue-admin/server/model/terminal/request"
	"golang.org/x/text/encoding/simplifiedchinese"
	"golang.org/x/text/transform"
)

// StandardApplication
type StandardApplication struct {
	userId           uint
	protocol         string
	ip               string
	port             uint
	userName         string
	password         string
	uplinkTopic      string
	downlinkTopic    string
	appChanNum       int
	appChan          chan ApplicationMessage
	runFlag          bool
	mqttRWMutex      *sync.RWMutex
	uplinkClientId   string
	uplinkClient     mqtt.Client
	downlinkClientId string
	downlinkClient   mqtt.Client
	restartCount     uint
	reqId            uint
}

// Init
func (sa *StandardApplication) Init(parm system.UserApplication, restartCount uint) error {
	var err error = nil
	sa.userId = parm.UserId
	sa.protocol = parm.Protocol
	sa.ip = parm.Ip
	sa.port = parm.Port
	sa.userName = parm.UserName
	sa.password = parm.Password
	sa.uplinkTopic = parm.UplinkTopic
	sa.downlinkTopic = parm.DownlinkTopic
	sa.appChanNum = 1000
	sa.appChan = make(chan ApplicationMessage, sa.appChanNum)
	sa.runFlag = true
	sa.mqttRWMutex = new(sync.RWMutex)
	sa.restartCount = restartCount
	sa.reqId = 1

	switch sa.protocol {
	case "TCP":
		if tcpAddr, addrErr := net.ResolveTCPAddr("tcp4", fmt.Sprintf("%s:%d", sa.ip, sa.port)); addrErr != nil {
			err = fmt.Errorf("链接(%s:%d)错误(%s)", sa.ip, sa.port, addrErr.Error())
		} else {
			go sa.tcpRun(tcpAddr)
		}
	case "UDP":
		if ipSplit := strings.Split(sa.ip, "."); len(ipSplit) != 4 {
			err = fmt.Errorf("IP(%s)错误", sa.ip)
		} else {
			var uplinkIpByte [4]byte
			for i := 0; i < 4; i++ {
				ipNum, _ := strconv.Atoi(ipSplit[i])
				uplinkIpByte[i] = byte(ipNum)
			}
			go sa.udpRun(uplinkIpByte)
		}
	default:
		go sa.mqttUplinkRun()
		go sa.mqttDownlinkRun()
	}

	return err
}

// Uninit
func (sa *StandardApplication) Uninit() {
	sa.runFlag = false
	sa.appChan <- ApplicationMessage{RELEASE, nil, ""}
	if sa.uplinkClient != nil {
		sa.uplinkClient.Disconnect(0)
	}
	if sa.downlinkClient != nil {
		sa.downlinkClient.Disconnect(0)
	}
}

// PushData
func (sa *StandardApplication) PushData(infos []ApplicationDataInfo) {
	if len(sa.appChan) >= sa.appChanNum {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用上行数据已积压超过%d个，现重启应用", sa.userId, sa.appChanNum))
		restartUserApplication(sa.userId)
	} else {
		var contents [][]byte
		gwId := ""
		for _, info := range infos {
			info.ReqId = sa.reqId
			if content, marshalErr := json.Marshal(info); marshalErr != nil {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用上行数据串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), info))
			} else {
				contents = append(contents, content)
				gwId = info.ReqBody.GwId
				sa.reqId++
			}
		}
		sa.appChan <- ApplicationMessage{PROCESS, contents, gwId}
	}
}

// PushAliveGateway
func (sa *StandardApplication) PushAliveGateway(aliveGws []ApplicationAliveGateway) {
	if len(sa.appChan) >= sa.appChanNum {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用上行数据已积压超过%d个，现重启应用", sa.userId, sa.appChanNum))
		restartUserApplication(sa.userId)
	} else {
		var contents [][]byte
		gwId := ""
		for _, aliveGw := range aliveGws {
			var content []byte
			var marshalErr error
			if aliveGw.ReqBody.Num > 0 {
				lanAlive := PushLanGatewayAlive{sa.reqId, "alive_gateway",
					LanGatewayAlive{aliveGw.ReqBody.GwId, aliveGw.ReqBody.Num, aliveGw.ReqBody.McuVer, aliveGw.ReqBody.RfVer}}
				content, marshalErr = json.Marshal(lanAlive)
			} else {
				wanAlive := PushWanGatewayAlive{sa.reqId, "alive_gateway",
					WanGatewayAlive{aliveGw.ReqBody.GwId, aliveGw.ReqBody.Ver, aliveGw.ReqBody.Uptime}}
				content, marshalErr = json.Marshal(wanAlive)
			}

			if marshalErr != nil {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关保活串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), aliveGw))
			} else {
				contents = append(contents, content)
				gwId = aliveGw.ReqBody.GwId
				sa.reqId++
			}
		}
		sa.appChan <- ApplicationMessage{PROCESS, contents, gwId}
	}
}

// PushUpgradeGateway
func (sa *StandardApplication) PushUpgradeGateway(upgradeGws []ApplicationUpgradeGateway) {
	if len(sa.appChan) >= sa.appChanNum {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用上行数据已积压超过%d个，现重启应用", sa.userId, sa.appChanNum))
		restartUserApplication(sa.userId)
	} else {
		var contents [][]byte
		for _, upgradeGw := range upgradeGws {
			contents = append(contents, upgradeGw.ReqBody)
		}
		sa.appChan <- ApplicationMessage{PROCESS, contents, ""}
	}
}

// GetUserApplication
func (sa *StandardApplication) GetUserApplication() (system.UserApplication, uint) {
	return system.UserApplication{sa.userId, string(STANDARD), sa.protocol, sa.ip, sa.port, sa.userName, sa.password, sa.uplinkTopic,
		sa.downlinkTopic}, sa.restartCount
}

// tcpRun
func (sa *StandardApplication) tcpRun(tcpAddr *net.TCPAddr) {
	first := true

	for sa.runFlag {
		if first {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用开始连接tcp://%s:%d", sa.userId, sa.ip, sa.port))
			first = false
		}
		if tcpConn, connErr := net.DialTCP("tcp", nil, tcpAddr); connErr == nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用连接tcp://%s:%d成功", sa.userId, sa.ip, sa.port))
			tcpConn.SetKeepAlivePeriod(60 * time.Second)
			tcpConn.SetKeepAlive(true)
			sa.tcpProcess(tcpConn)
			first = true
		}
		time.Sleep(time.Second)
	}
}

// tcpProcess
func (sa *StandardApplication) tcpProcess(tcpConn *net.TCPConn) {
	go sa.tcpRead(tcpConn)
	for {
		msg := <-sa.appChan
		switch msg.Type {
		case PROCESS:
			if sa.tcpWrite(tcpConn, msg.Contents) {
				tcpConn.Close()
				return
			}
		case RELEASE:
			tcpConn.Close()
			return
		}
	}
}

// tcpRead
func (sa *StandardApplication) tcpRead(tcpConn *net.TCPConn) {
	for {
		buf := make([]byte, 4096)
		if num, readErr := tcpConn.Read(buf); readErr != nil {
			if !strings.Contains(readErr.Error(), "use of closed network connection") {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用TCP接收错误(%s)", sa.userId, readErr.Error()))
			}
			sa.appChan <- ApplicationMessage{RELEASE, nil, ""}
			return
		} else {
			go sa.processRecv(buf[:num])
		}
	}
}

// tcpWrite
func (sa *StandardApplication) tcpWrite(tcpConn *net.TCPConn, contents [][]byte) bool {
	for _, content := range contents {
		if _, writeErr := tcpConn.Write(content); writeErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用TCP发送错误(%s)(%s)", sa.userId, writeErr.Error(), string(content)))
			return true
		}
	}

	return false
}

// udpRun
func (sa *StandardApplication) udpRun(uplinkIpByte [4]byte) {
	first := true

	for sa.runFlag {
		if first {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用开始连接udp://%s:%d", sa.userId, sa.ip, sa.port))
			first = false
		}
		if udpConn, connErr := net.DialUDP("udp4", &net.UDPAddr{net.ParseIP("0.0.0.0"), int(sa.port), ""},
			&net.UDPAddr{net.IPv4(uplinkIpByte[0], uplinkIpByte[1], uplinkIpByte[2], uplinkIpByte[3]), int(sa.port), ""}); connErr == nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用行连接udp://%s:%d成功", sa.userId, sa.ip, sa.port))
			aliveFlag := true
			go sa.aliveProcess(&aliveFlag)
			sa.udpProcess(udpConn)
			aliveFlag = false
			first = true
		}
		time.Sleep(time.Second)
	}
}

// aliveProcess
func (sa *StandardApplication) aliveProcess(aliveFlag *bool) {
	for *aliveFlag {
		sa.appChan <- ApplicationMessage{ALIVE, nil, ""}
		time.Sleep(60 * time.Second)
	}
}

// udpProcess
func (sa *StandardApplication) udpProcess(udpConn *net.UDPConn) {
	go sa.udpRead(udpConn)
	for {
		msg := <-sa.appChan
		switch msg.Type {
		case PROCESS:
			if sa.udpWrite(udpConn, msg.Contents) {
				udpConn.Close()
				return
			}
		case ALIVE:
			udpConn.Write(nil)
		case RELEASE:
			udpConn.Close()
			return
		}
	}
}

// udpRead
func (sa *StandardApplication) udpRead(udpConn *net.UDPConn) {
	for {
		buf := make([]byte, 4096)
		if num, readErr := udpConn.Read(buf); readErr != nil {
			if !strings.Contains(readErr.Error(), "use of closed network connection") {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用UDP接收错误(%s)", sa.userId, readErr.Error()))
			}
			sa.appChan <- ApplicationMessage{RELEASE, nil, ""}
			return
		} else {
			go sa.processRecv(buf[:num])
		}
	}
}

// udpWrite
func (sa *StandardApplication) udpWrite(udpConn *net.UDPConn, contents [][]byte) bool {
	for _, content := range contents {
		if _, writeErr := udpConn.Write(content); writeErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用UDP发送错误(%s)(%s)", sa.userId, writeErr.Error(), string(content)))
			return true
		}
	}

	return false
}

// mqttUplinkRun
func (sa *StandardApplication) mqttUplinkRun() {
	sa.uplinkClientId = fmt.Sprintf("turmass-wan-ns-application-%d-uplink-%s", sa.userId, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05"))
	uplinkOpts := mqtt.NewClientOptions()
	if sa.protocol == "MQTTS" {
		uplinkOpts.AddBroker(fmt.Sprintf("ssl://%s:%d", sa.ip, sa.port))
		uplinkOpts.SetTLSConfig(&tls.Config{InsecureSkipVerify: true}) // 跳过证书验证
	} else {
		uplinkOpts.AddBroker(fmt.Sprintf("tcp://%s:%d", sa.ip, sa.port))
	}
	uplinkOpts.SetClientID(sa.uplinkClientId)
	uplinkOpts.SetUsername(sa.userName)
	uplinkOpts.SetPassword(sa.password)
	uplinkOpts.SetKeepAlive(5 * time.Second)
	uplinkOpts.SetPingTimeout(2 * time.Second)
	uplinkOpts.SetProcessErrorHandler(sa.uplinkErrorFunction)
	sa.uplinkClient = mqtt.NewClient(uplinkOpts)
	if token := sa.uplinkClient.Connect(); token.Wait() && (token.Error() != nil) {
		sa.uplinkErrorFunction(sa.uplinkClient, sa.uplinkClientId)
	} else {
		if sa.restartCount == 0 {
			global.GVA_LOG.Info(fmt.Sprintf("用户(%d)标准应用上行连接mqtt://%s:%d成功", sa.userId, sa.ip, sa.port))
		} else {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用上行重连第%d次mqtt://%s:%d成功", sa.userId, sa.restartCount, sa.ip, sa.port))
			sa.restartCount = 0
		}
	}

	for sa.runFlag {
		msg := <-sa.appChan
		switch msg.Type {
		case PROCESS:
			go func() {
				for _, content := range msg.Contents {
					if token := sa.uplinkClient.Publish(sa.uplinkTopic, 0, false, content); token.Wait() && (token.Error() != nil) {
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用上行发布MQTT消息失败(mqtt://%s:%d)(%s)(%s)", sa.userId, sa.ip, sa.port, token.Error().Error(), string(content)))
					}
				}
			}()
		case RELEASE:
			return
		}
	}
}

// uplinkErrorFunction
func (sa *StandardApplication) uplinkErrorFunction(client mqtt.Client, oldClientId string) {
	if sa.runFlag {
		// global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用上行连接mqtt://%s:%d出现错误，断开MQTT(%s)", sa.userId, sa.uplinkIp, sa.uplinkPort, oldClientId))
		sa.mqttRWMutex.Lock()
		if oldClientId == sa.uplinkClientId {
			sa.runFlag = false
			sa.mqttRWMutex.Unlock()
			sa.restartCount++
			if (sa.restartCount % 100) == 1 {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用由于上行连接错误，开始第%d次重启应用(%s)", sa.userId, sa.restartCount, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")))
			}
			restartUserApplication(sa.userId)
		} else {
			sa.mqttRWMutex.Unlock()
		}
	}
}

// mqttDownlinkRun
func (sa *StandardApplication) mqttDownlinkRun() {
	sa.downlinkClientId = fmt.Sprintf("turmass-wan-ns-application-%d-downlink-%s", sa.userId, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05"))
	downlinkOpts := mqtt.NewClientOptions()
	if sa.protocol == "MQTTS" {
		downlinkOpts.AddBroker(fmt.Sprintf("ssl://%s:%d", sa.ip, sa.port))
		downlinkOpts.SetTLSConfig(&tls.Config{InsecureSkipVerify: true}) // 跳过证书验证
	} else {
		downlinkOpts.AddBroker(fmt.Sprintf("tcp://%s:%d", sa.ip, sa.port))
	}
	downlinkOpts.SetClientID(sa.downlinkClientId)
	downlinkOpts.SetUsername(sa.userName)
	downlinkOpts.SetPassword(sa.password)
	downlinkOpts.SetKeepAlive(5 * time.Second)
	downlinkOpts.SetPingTimeout(2 * time.Second)
	downlinkOpts.SetDefaultPublishHandler(sa.downlinkRecvFunction)
	downlinkOpts.SetProcessErrorHandler(sa.downlinkErrorFunction)
	sa.downlinkClient = mqtt.NewClient(downlinkOpts)
	if token := sa.downlinkClient.Connect(); token.Wait() && (token.Error() != nil) {
		sa.downlinkErrorFunction(sa.downlinkClient, sa.downlinkClientId)
	} else if token = sa.downlinkClient.Subscribe(sa.downlinkTopic, 0, nil); token.Wait() && (token.Error() != nil) {
		sa.downlinkErrorFunction(sa.downlinkClient, sa.downlinkClientId)
	} else {
		if sa.restartCount == 0 {
			global.GVA_LOG.Info(fmt.Sprintf("用户(%d)标准应用下行连接mqtt://%s:%d成功", sa.userId, sa.ip, sa.port))
		} else {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用下行重连第%d次mqtt://%s:%d成功", sa.userId, sa.restartCount, sa.ip, sa.port))
			sa.restartCount = 0
		}
	}
}

// downlinkErrorFunction
func (sa *StandardApplication) downlinkErrorFunction(client mqtt.Client, oldClientId string) {
	if sa.runFlag {
		// global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用下行连接mqtt://%s:%d出现错误，断开MQTT(%s)", sa.userId, sa.downlinkIp, sa.downlinkPort, oldClientId))
		sa.mqttRWMutex.Lock()
		if oldClientId == sa.downlinkClientId {
			sa.runFlag = false
			sa.mqttRWMutex.Unlock()
			sa.restartCount++
			if (sa.restartCount % 100) == 1 {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用由于下行连接错误，开始第%d次重启应用(%s)", sa.userId, sa.restartCount, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")))
			}
			restartUserApplication(sa.userId)
		} else {
			sa.mqttRWMutex.Unlock()
		}
	}
}

// downlinkRecvFunction
func (sa *StandardApplication) downlinkRecvFunction(client mqtt.Client, msg mqtt.Message) {
	go sa.processRecv(msg.Payload())
}

// processRecv
func (sa *StandardApplication) processRecv(data []byte) {
	req := CommonRequest{}
	upgradeGwParm := UpgradeGatewayParm{}

	if !utf8.Valid(data) {
		data, _, _ = transform.Bytes(simplifiedchinese.GBK.NewDecoder(), data)
	}

	if parmErr := json.Unmarshal(data, &req); parmErr == nil && len(req.ReqOpt) > 0 {
		switch req.ReqOpt {
		case "add_gateway":
			sa.processAddGateway(data)
		case "delete_gateway":
			sa.processDeleteGateway(data)
		case "get_gateway":
			sa.processGetGateway(data)
		case "scan_gateway":
			sa.processScanGateway(data)
		case "test_gateway":
			sa.processTestGateway(data)
		case "add_terminal":
			sa.processAddTerminal(data)
		case "delete_terminal":
			sa.processDeleteTerminal(data)
		case "get_terminal":
			sa.processGetTerminal(data)
		case "push_downlink":
			sa.processPushDownlink(data)
		case "push_broadcast":
			sa.processPushBroadcast(data)
		default:
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)", sa.userId, string(data)))
		}
	} else if parmErr = json.Unmarshal(data, &upgradeGwParm); parmErr == nil {
		upgradeGwReq := UpgradeGatewayRequest{ReqOpt: "upgrade_gateway", GwId: upgradeGwParm.GwId, ReqBody: data}

		if upgradeGwReqByte, upgradeGwReqErr := json.Marshal(upgradeGwReq); upgradeGwReqErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("转发网关升级消息失败，因为%s", upgradeGwReqErr.Error()))
		} else {
			common.ExcDownlink.Process(upgradeGwReqByte)
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), parmErr.Error()))
	}
}

// processAddGateway
func (sa *StandardApplication) processAddGateway(data []byte) {
	addGwReq := AddGatewayRequest{}

	if err := json.Unmarshal(data, &addGwReq); err == nil {
		rsp := AddGatewayResponse{ReqId: addGwReq.ReqId, ReqOpt: addGwReq.ReqOpt}
		for _, addGw := range addGwReq.ReqBody {
			addGw.GwId = strings.ToUpper(addGw.GwId)
			addGw.DevType = 1
			if addGw.NwkNum == 0 {
				addGw.NwkNum = 1
			}
			if addGw.TddNum == 0 {
				addGw.TddNum = 1
			}
			if addGw.RateNum == 0 {
				addGw.RateNum = 1
			}
			if err = addGw.Verify(); err != nil {
				rsp.RspCode = append(rsp.RspCode, 1)
				rsp.RspDesc = append(rsp.RspDesc, err.Error())
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关添加消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
				continue
			} else {
				var gw gateway.Gateway
				slots := [][3]uint{{addGw.RateCfgs[0].RateMode, addGw.RateCfgs[0].UplinkLen, addGw.RateCfgs[0].DownlinkLen}}
				gw.GwId = addGw.GwId
				gw.DevType = addGw.DevType
				gw.FreqMajor = addGw.FreqMajor
				gw.FreqMinor = addGw.FreqMinor
				gw.NwkNum = addGw.NwkNum
				if addGw.SlotCfgNum == 2 {
					gw.SlotCfg = "1011"
				} else if addGw.SlotCfgNum == 3 {
					gw.SlotCfg = "1110"
				} else if addGw.SlotCfgNum == 4 {
					gw.SlotCfg = "1100"
				} else if addGw.SlotCfgNum == 5 {
					gw.SlotCfg = "1010"
				} else if addGw.SlotCfgNum == 6 {
					gw.SlotCfg = "1001"
				} else if addGw.SlotCfgNum == 7 {
					gw.SlotCfg = "1000"
				} else {
					gw.SlotCfg = "1111"
				}
				gw.TddNum = addGw.TddNum
				gw.GpsEnable = addGw.GpsEnable
				gw.RateNum = addGw.RateNum
				gw.RateMode1 = addGw.RateCfgs[0].RateMode
				gw.UplinkLen1 = addGw.RateCfgs[0].UplinkLen
				gw.DownlinkLen1 = addGw.RateCfgs[0].DownlinkLen
				if addGw.RateNum > 1 {
					gw.RateMode2 = addGw.RateCfgs[1].RateMode
					gw.UplinkLen2 = addGw.RateCfgs[1].UplinkLen
					gw.DownlinkLen2 = addGw.RateCfgs[1].DownlinkLen
					slots = append(slots, [3]uint{addGw.RateCfgs[1].RateMode, addGw.RateCfgs[1].UplinkLen, addGw.RateCfgs[1].DownlinkLen})
				}
				if addGw.RateNum > 2 {
					gw.RateMode3 = addGw.RateCfgs[2].RateMode
					gw.UplinkLen3 = addGw.RateCfgs[2].UplinkLen
					gw.DownlinkLen3 = addGw.RateCfgs[2].DownlinkLen
					slots = append(slots, [3]uint{addGw.RateCfgs[2].RateMode, addGw.RateCfgs[2].UplinkLen, addGw.RateCfgs[2].DownlinkLen})
				}
				if addGw.RateNum > 3 {
					gw.RateMode4 = addGw.RateCfgs[3].RateMode
					gw.UplinkLen4 = addGw.RateCfgs[3].UplinkLen
					gw.DownlinkLen4 = addGw.RateCfgs[3].DownlinkLen
					slots = append(slots, [3]uint{addGw.RateCfgs[3].RateMode, addGw.RateCfgs[3].UplinkLen, addGw.RateCfgs[3].DownlinkLen})
				}
				gw.Description = addGw.Description
				gw.UserId = sa.userId
				if gw.FrameLen, err = global.WanFrameLenCalculate(slots, gw.SlotCfg, gw.TddNum); err != nil {
					rsp.RspCode = append(rsp.RspCode, 1)
					rsp.RspDesc = append(rsp.RspDesc, err.Error())
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关添加消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
					continue
				} else if err = global.GVA_DB.Create(&gw).Error; err != nil {
					rsp.RspCode = append(rsp.RspCode, 1)
					rsp.RspDesc = append(rsp.RspDesc, err.Error())
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关添加消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
					continue
				} else {
					slotUseInfo := gateway.GatewaySlotUseInfo{gw.GwId, gw.DevType, "", "", "", "", 0, "", "", "", gw.UserId}
					if err = global.GVA_DB.Create(&slotUseInfo).Error; err != nil {
						rsp.RspCode = append(rsp.RspCode, 1)
						rsp.RspDesc = append(rsp.RspDesc, err.Error())
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关添加消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
						continue
					} else {
						data := fmt.Sprintf("{\"req_opt\":\"add_gateway\",\"gw_ids\":[\"%s\"]}", gw.GwId)
						common.ExcDownlink.Process([]byte(data))
						rsp.RspCode = append(rsp.RspCode, 0)
						rsp.RspDesc = append(rsp.RspDesc, "网关添加成功")
					}
				}
			}
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关添加反馈串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), rsp))
		} else {
			sa.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// processDeleteGateway
func (sa *StandardApplication) processDeleteGateway(data []byte) {
	delGwReq := DeleteGatewayRequest{}

	if err := json.Unmarshal(data, &delGwReq); err == nil {
		var gwIds []string
		var gws []gateway.Gateway
		rsp := DeleteGatewayResponse{ReqId: delGwReq.ReqId, ReqOpt: delGwReq.ReqOpt}
		global.GVA_DB.Where("gw_id in ?", delGwReq.ReqBody.GwIds).Where("user_id = ?", sa.userId).Find(&gws)
		for _, gw := range gws {
			gwIds = append(gwIds, gw.GwId)
		}
		if err = global.GVA_DB.Delete(&[]gateway.Gateway{}, "gw_id in ?", gwIds).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = err.Error()
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关删除消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
		} else if err = global.GVA_DB.Delete(&[]gateway.GatewaySlotUseInfo{}, "gw_id in ?", gwIds).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = err.Error()
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关删除消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
		} else {
			gwIdsLen := len(gwIds)
			data := "{\"req_opt\":\"delete_gateway\",\"gw_ids\":["
			for i := 0; i < gwIdsLen; i++ {
				if i < (gwIdsLen - 1) {
					data += fmt.Sprintf("\"%s\",", gwIds[i])
				} else {
					data += fmt.Sprintf("\"%s\"]}", gwIds[i])
				}
			}
			common.ExcDownlink.Process([]byte(data))

			devEuis := ""
			var tmljoinInfos []terminal.TerminalJoinInfo
			global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("gw_id in ?", gwIds).Find(&tmljoinInfos)
			for _, tmljoinInfo := range tmljoinInfos {
				tmljoinInfo.DownLen = 0
				global.GVA_DB.Save(&tmljoinInfo)
				devEuis += "\"" + tmljoinInfo.DevEui + "\","
			}
			if len(devEuis) > 0 {
				data := fmt.Sprintf("{\"req_opt\":\"update_terminal\",\"dev_euis\":[%s]}", devEuis[:len(devEuis)-1])
				common.ExcDownlink.Process([]byte(data))
			}

			rsp.RspCode = 0
			rsp.RspDesc = "网关删除成功"
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关删除反馈串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), rsp))
		} else {
			sa.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// processGetGateway
func (sa *StandardApplication) processGetGateway(data []byte) {
	getGwReq := GetGatewayRequest{}

	if err := json.Unmarshal(data, &getGwReq); err == nil {
		var gws []gateway.Gateway
		rsp := GetGatewayResponse{ReqId: getGwReq.ReqId, ReqOpt: getGwReq.ReqOpt, RspBody: make([]interface{}, 0)}
		if len(getGwReq.ReqBody.GwIds) == 0 {
			global.GVA_DB.Where("user_id = ?", sa.userId).Find(&gws)
		} else {
			global.GVA_DB.Where("gw_id in ?", getGwReq.ReqBody.GwIds).Where("user_id = ?", sa.userId).Find(&gws)
		}
		rsp.RspCode = 0
		rsp.RspDesc = "网关查询成功"
		for _, gw := range gws {
			slotCfgNum := uint(1)
			if gw.SlotCfg == "1011" {
				slotCfgNum = 2
			} else if gw.SlotCfg == "1110" {
				slotCfgNum = 3
			} else if gw.SlotCfg == "1100" {
				slotCfgNum = 4
			} else if gw.SlotCfg == "1010" {
				slotCfgNum = 5
			} else if gw.SlotCfg == "1001" {
				slotCfgNum = 6
			} else if gw.SlotCfg == "1000" {
				slotCfgNum = 7
			}
			rateCfgs := []gatewayResponse.RateCfgResponse{{gw.RateMode1, gw.UplinkLen1, gw.DownlinkLen1}}
			if gw.RateNum > 1 {
				rateCfgs = append(rateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode2, gw.UplinkLen2, gw.DownlinkLen2})
			}
			if gw.RateNum > 2 {
				rateCfgs = append(rateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode3, gw.UplinkLen3, gw.DownlinkLen3})
			}
			if gw.RateNum > 3 {
				rateCfgs = append(rateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode4, gw.UplinkLen4, gw.DownlinkLen4})
			}

			rsp.RspBody = append(rsp.RspBody, WanGatewayResponse{GwId: gw.GwId, NwkNum: gw.NwkNum, FreqMajor: gw.FreqMajor,
				FreqMinor: gw.FreqMinor, SlotCfgNum: slotCfgNum, GpsEnable: gw.GpsEnable, RateNum: gw.RateNum, RateCfgs: rateCfgs, TddNum: gw.TddNum,
				FrameLen: gw.FrameLen, Description: gw.Description})
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关查询反馈串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), rsp))
		} else {
			sa.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// processScanGateway
func (sa *StandardApplication) processScanGateway(data []byte) {
	scanGwReq := ScanGatewayRequest{}

	if err := json.Unmarshal(data, &scanGwReq); err == nil {
		var gw gateway.Gateway
		rsp := ScanGatewayResponse{ReqId: scanGwReq.ReqId, ReqOpt: scanGwReq.ReqOpt}
		if err = global.GVA_DB.Where("gw_id = ?", scanGwReq.ReqBody.GwId).First(&gw).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = "网关不存在"
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关扫频消息错误(网关不存在)(%s)", sa.userId, string(data)))
		} else if gw.UserId != sa.userId {
			rsp.RspCode = 2
			rsp.RspDesc = "非本用户网关"
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关扫频消息错误(非本用户网关)(%s)", sa.userId, string(data)))
		} else {
			downGwReq := gatewayRequest.DownlinkGatewayRequest{GwId: scanGwReq.ReqBody.GwId, DevType: gw.DevType, ScanMode: fmt.Sprintf("%d", scanGwReq.ReqBody.ScanMode), StartFreq: scanGwReq.ReqBody.StartFreq, EndFreq: scanGwReq.ReqBody.EndFreq}
			if err = downGwReq.Verify(); err != nil {
				rsp.RspCode = 3
				rsp.RspDesc = err.Error()
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关扫频消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
			} else {
				data := fmt.Sprintf("{\"req_opt\":\"scan_gateway\",\"scan_parm\":{\"gw_ids\":[\"%s\"],\"scan_mode\":%s,\"scan_cnt\":%d,\"start_freq\":%d,\"end_freq\":%d}}", downGwReq.GwId, downGwReq.ScanMode, common.ScanCnt, downGwReq.StartFreq, downGwReq.EndFreq)
				common.ExcDownlink.Process([]byte(data))
				common.ScanCnt++
				rsp.RspCode = 0
				rsp.RspDesc = "网关扫频触发成功"
			}
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关扫频反馈串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), rsp))
		} else {
			sa.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// processTestGateway
func (sa *StandardApplication) processTestGateway(data []byte) {
	testGwReq := TestGatewayRequest{}

	if err := json.Unmarshal(data, &testGwReq); err == nil {
		var gw gateway.Gateway
		rsp := TestGatewayResponse{ReqId: testGwReq.ReqId, ReqOpt: testGwReq.ReqOpt}
		if err = global.GVA_DB.Where("gw_id = ?", testGwReq.ReqBody.GwId).First(&gw).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = "网关不存在"
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关测试消息错误(网关不存在)(%s)", sa.userId, string(data)))
		} else if gw.UserId != sa.userId {
			rsp.RspCode = 2
			rsp.RspDesc = "非本用户网关"
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关测试消息错误(非本用户网关)(%s)", sa.userId, string(data)))
		} else {
			downGwReq := gatewayRequest.DownlinkGatewayRequest{GwId: testGwReq.ReqBody.GwId, DevType: gw.DevType, TestMode: fmt.Sprintf("%d", testGwReq.ReqBody.TestMode)}
			if err = downGwReq.Verify(); err != nil {
				rsp.RspCode = 3
				rsp.RspDesc = err.Error()
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关测试消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
			} else {
				var data string
				if downGwReq.TestMode != "0" {
					if ((downGwReq.TestMode == "1") && (common.TestCnt%2 == 0)) || ((downGwReq.TestMode == "2") && (common.TestCnt%2 == 1)) {
						common.TestCnt++
					}
					data = fmt.Sprintf("{\"req_opt\":\"test_gateway\",\"test_parm\":{\"gw_ids\":[\"%s\"],\"test_mode\":%s,\"test_cnt\":%d}}", downGwReq.GwId, downGwReq.TestMode, common.TestCnt)
					common.TestCnt++
				} else {
					data = fmt.Sprintf("{\"req_opt\":\"test_gateway\",\"test_parm\":{\"gw_ids\":[\"%s\"],\"test_mode\":%s}}", downGwReq.GwId, downGwReq.TestMode)
				}
				common.ExcDownlink.Process([]byte(data))
				rsp.RspCode = 0
				rsp.RspDesc = "网关测试控制成功"
			}
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用网关测试反馈串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), rsp))
		} else {
			sa.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// processAddTerminal
func (sa *StandardApplication) processAddTerminal(data []byte) {
	addTmlReq := AddTerminalRequest{}

	if err := json.Unmarshal(data, &addTmlReq); err == nil {
		var getTmls []terminal.Terminal
		rsp := AddTerminalResponse{ReqId: addTmlReq.ReqId, ReqOpt: addTmlReq.ReqOpt}
		tmlDevAddrMax := uint(0)
		global.GVA_DB.Find(&getTmls)
		for _, getTml := range getTmls {
			tmlDevAddr := getTml.NwkAddr + (getTml.NwkId << 16)
			if tmlDevAddr > tmlDevAddrMax {
				tmlDevAddrMax = tmlDevAddr
			}
		}

		for _, tmlReq := range addTmlReq.ReqBody {
			addTml := terminalRequest.AddTerminalRequest{DevEui: strings.ToUpper(tmlReq.DevEui), DevType: tmlReq.DevType,
				DevMode: tmlReq.DevMode, SecurityMode: tmlReq.SecurityMode, RootKey: strings.ToUpper(tmlReq.RootKey),
				RelatedId: strings.ToUpper(tmlReq.RelatedId), Description: tmlReq.Description}
			addTml.DevType = 1
			if len(addTml.RootKey) == 0 {
				addTml.RootKey = "00000000000000000000000000000000"
			}

			if err = addTml.Verify(); err != nil {
				rsp.RspCode = append(rsp.RspCode, 1)
				rsp.RspDesc = append(rsp.RspDesc, err.Error())
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用终端添加消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
				continue
			} else {
				var tml terminal.Terminal
				tml.DevEui = addTml.DevEui + fmt.Sprintf("%04X", sa.userId)
				tml.DevType = addTml.DevType
				tml.DevMode = addTml.DevMode
				tml.AddrMode = 1
				tml.SecurityMode = addTml.SecurityMode
				tml.RootKey = addTml.RootKey
				tml.WorId = addTml.WorId
				tml.RelatedId = strings.ToUpper(addTml.RelatedId)
				tml.Description = addTml.Description
				tml.UserId = sa.userId

				tmlDevAddrMax++
				tml.NwkAddr = tmlDevAddrMax & 0xFFFF
				tml.NwkId = (tmlDevAddrMax >> 16) & 0xFFFF

				if err = global.GVA_DB.Create(&tml).Error; err != nil {
					rsp.RspCode = append(rsp.RspCode, 1)
					rsp.RspDesc = append(rsp.RspDesc, err.Error())
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用终端添加消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
					continue
				} else if err == nil {
					loc, _ := time.LoadLocation("Asia/Shanghai")
					joinInfo := terminal.TerminalJoinInfo{tml.DevEui, tml.DevType, tml.DevMode, 0, 0, 0, 0, 0, 0, 0, "", 0, 0, 0, 0, "", "", "", 0, time.Now().In(loc), tml.UserId}
					if err = global.GVA_DB.Create(&joinInfo).Error; err != nil {
						rsp.RspCode = append(rsp.RspCode, 1)
						rsp.RspDesc = append(rsp.RspDesc, err.Error())
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用终端添加消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
						continue
					} else {
						data := fmt.Sprintf("{\"req_opt\":\"add_terminal\",\"dev_euis\":[\"%s\"]}", tml.DevEui)
						common.ExcDownlink.Process([]byte(data))
						rsp.RspCode = append(rsp.RspCode, 0)
						rsp.RspDesc = append(rsp.RspDesc, "终端添加成功")
					}
				}
			}
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用终端添加反馈串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), rsp))
		} else {
			sa.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	}
}

// processDeleteTerminal
func (sa *StandardApplication) processDeleteTerminal(data []byte) {
	delTmlReq := DeleteTerminalRequest{}

	if err := json.Unmarshal(data, &delTmlReq); err == nil {
		var devEuis []string
		var tmls []terminal.Terminal
		devAddrs := ""
		rsp := DeleteTerminalResponse{ReqId: delTmlReq.ReqId, ReqOpt: delTmlReq.ReqOpt}
		for _, devEui := range delTmlReq.ReqBody.DevEuis {
			devEuis = append(devEuis, devEui+fmt.Sprintf("%04X", sa.userId))
		}
		global.GVA_DB.Where("dev_eui in ?", devEuis).Where("user_id = ?", sa.userId).Find(&tmls)
		devEuis = []string{}
		for tmlIndex, tml := range tmls {
			devAddr := 0
			if tml.AddrMode == 1 {
				devAddr = int(tml.NwkAddr) + (int(tml.NwkId) << 16)
			} else {
				devAddr = int(tml.NwkAddr)
			}
			if tmlIndex > 0 {
				devAddrs += fmt.Sprintf(",%d", devAddr)
			} else {
				devAddrs += fmt.Sprintf("%d", devAddr)
			}
			devEuis = append(devEuis, tml.DevEui)
		}
		if err = global.GVA_DB.Delete(&[]terminal.Terminal{}, "dev_eui in ?", devEuis).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = err.Error()
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用终端删除消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
		} else if err = global.GVA_DB.Delete(&[]terminal.TerminalJoinInfo{}, "dev_eui in ?", devEuis).Error; err != nil {
			rsp.RspCode = 1
			rsp.RspDesc = err.Error()
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用终端删除消息错误(%s)(%s)", sa.userId, err.Error(), string(data)))
		} else {
			data := fmt.Sprintf("{\"req_opt\":\"delete_terminal\",\"dev_addrs\":[%s]}", devAddrs)
			common.ExcDownlink.Process([]byte(data))
			rsp.RspCode = 0
			rsp.RspDesc = "终端删除成功"
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用终端删除反馈串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), rsp))
		} else {
			sa.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// processGetTerminal
func (sa *StandardApplication) processGetTerminal(data []byte) {
	getTmlReq := GetTerminalRequest{}

	if err := json.Unmarshal(data, &getTmlReq); err == nil {
		var tmls []terminal.Terminal
		rsp := GetTerminalResponse{ReqId: getTmlReq.ReqId, ReqOpt: getTmlReq.ReqOpt, RspBody: make([]interface{}, 0)}
		if len(getTmlReq.ReqBody.DevEuis) == 0 {
			global.GVA_DB.Where("user_id = ?", sa.userId).Find(&tmls)
		} else {
			var devEuis []string
			for _, devEui := range getTmlReq.ReqBody.DevEuis {
				devEuis = append(devEuis, devEui+fmt.Sprintf("%04X", sa.userId))
			}
			global.GVA_DB.Where("dev_eui in ?", devEuis).Where("user_id = ?", sa.userId).Find(&tmls)
		}
		rsp.RspCode = 0
		rsp.RspDesc = "终端查询成功"
		for _, tml := range tmls {
			if tml.SecurityMode == 0 {
				tml.RootKey = ""
			}
			rsp.RspBody = append(rsp.RspBody, WanTerminalResponse{tml.DevEui[:16], tml.DevMode, tml.SecurityMode,
				tml.RootKey, tml.RelatedId, tml.Description})
		}
		if content, marshalErr := json.Marshal(rsp); marshalErr != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用终端查询反馈串行化失败(%s)(%v)", sa.userId, marshalErr.Error(), rsp))
		} else {
			sa.appChan <- ApplicationMessage{PROCESS, [][]byte{content}, ""}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// processPushDownlink
func (sa *StandardApplication) processPushDownlink(data []byte) {
	pushDownReq := PushDownlinkRequest{}

	if err := json.Unmarshal(data, &pushDownReq); err == nil {
		pushDownReq.ReqBody.DevEui = strings.ToUpper(pushDownReq.ReqBody.DevEui)
		if pushDownReq.ReqBody.Port > 255 {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用下行消息错误(端口错误)(%s)", sa.userId, string(data)))
		} else if _, err = hex.DecodeString(pushDownReq.ReqBody.Data); err != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用下行消息错误(数据错误)(%s)", sa.userId, string(data)))
		} else if len(pushDownReq.ReqBody.Data)/2 > 2048 {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用下行数据长度%d错误，不能超过2048(%s)", sa.userId, len(pushDownReq.ReqBody.Data)/2, string(data)))
		} else {
			var tmljoinInfo terminal.TerminalJoinInfo
			if err = global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("dev_eui = ?", pushDownReq.ReqBody.DevEui+fmt.Sprintf("%04X", sa.userId)).First(&tmljoinInfo).Error; err == nil {
				if ((tmljoinInfo.DevType == 0) && (pushDownReq.ReqBody.DelayFlag == 1)) ||
					((tmljoinInfo.DevType == 1) && (tmljoinInfo.DevMode == 0)) {
					tmljoinInfo.DelayData = pushDownReq.ReqBody.Data
					pushDownReq.ReqBody.DelayFlag = 1
					if err = global.GVA_DB.Save(&tmljoinInfo).Error; err != nil {
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用下行消息错误(保存终端信息失败)(%s)(%s)", err.Error(), sa.userId, string(data)))
					}
				}
			} else {
				global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用下行消息错误(查询终端信息失败)(%s)(%s)", err.Error(), sa.userId, string(data)))
			}

			if pushDownReq.ReqBody.QosTtl > 3 {
				pushDownReq.ReqBody.QosTtl = 3
			}
			if pushDownReq.ReqBody.QosPri > 3 {
				pushDownReq.ReqBody.QosPri = 3
			}
			if pushDownReq.ReqBody.ArqNum > 3 {
				pushDownReq.ReqBody.ArqNum = 3
			}
			data := fmt.Sprintf("{\"req_opt\":\"push_downlink\",\"downlink_data_parm\":{\"dev_eui\":\"%s\",\"wakeup_flag\":%t,\"delay_flag\":%t,\"free_slot\":%t,\"loop_back\":%t,\"qos_ttl\":%d,\"qos_pri\":%d,\"arq_num\":%d,\"port\":%d,\"data\":\"%s\",\"user_id\":%d}}",
				pushDownReq.ReqBody.DevEui+fmt.Sprintf("%04X", sa.userId), pushDownReq.ReqBody.WakeupFlag == 1, pushDownReq.ReqBody.DelayFlag == 1,
				pushDownReq.ReqBody.FreeSlot == 1, pushDownReq.ReqBody.LoopBack == 1, pushDownReq.ReqBody.QosTtl,
				pushDownReq.ReqBody.QosPri, pushDownReq.ReqBody.ArqNum, pushDownReq.ReqBody.Port, pushDownReq.ReqBody.Data, sa.userId)
			common.ExcDownlink.Process([]byte(data))
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// processPushBroadcast
func (sa *StandardApplication) processPushBroadcast(data []byte) {
	pushBrdReq := PushBroadcastRequest{}

	if err := json.Unmarshal(data, &pushBrdReq); err == nil {
		if pushBrdReq.ReqBody.Port > 255 {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用广播消息错误(端口错误)(%s)", sa.userId, string(data)))
		} else if _, err = hex.DecodeString(pushBrdReq.ReqBody.Data); err != nil {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用广播消息错误(数据错误)(%s)", sa.userId, string(data)))
		} else if len(pushBrdReq.ReqBody.Data)/2 > 2048 {
			global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用广播数据长度%d错误，不能超过2048(%s)", sa.userId, len(pushBrdReq.ReqBody.Data)/2, string(data)))
		} else {
			mgrDownReq := ManagerDownlinkRequest{pushBrdReq.ReqOpt, BroadcastDataParm{GwChan: pushBrdReq.ReqBody.GwChan,
				Slot: pushBrdReq.ReqBody.Slot, Port: pushBrdReq.ReqBody.Port, Data: pushBrdReq.ReqBody.Data, UserId: sa.userId}}
			if len(pushBrdReq.ReqBody.GwId) > 0 {
				var gw gateway.Gateway
				pushBrdReq.ReqBody.GwId = strings.ToUpper(pushBrdReq.ReqBody.GwId)
				if err = global.GVA_DB.Where("gw_id = ?", pushBrdReq.ReqBody.GwId).First(&gw).Error; err != nil {
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用广播消息错误(网关不存在)(%s)", sa.userId, string(data)))
				} else if gw.UserId != sa.userId {
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用广播消息错误(非本用户网关)(%s)", sa.userId, string(data)))
				} else {
					mgrDownReq.Parm.GwIds = []string{pushBrdReq.ReqBody.GwId}
					if mgrDownReqByte, mgrDownReqErr := json.Marshal(mgrDownReq); mgrDownReqErr != nil {
						global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用广播消息失败，因为%s", sa.userId, mgrDownReqErr.Error()))
					} else {
						common.ExcDownlink.Process(mgrDownReqByte)
					}
				}
			} else {
				if len(mgrDownReq.Parm.GwIds) > 0 {
					var gws []gateway.Gateway
					global.GVA_DB.Where("gw_id in ?", pushBrdReq.ReqBody.GwIds).Find(&gws)
					mgrDownReq.Parm.GwIds = []string{}
					for _, gw := range gws {
						if ((gw.DevType == 1) || (gw.DevMode == 0)) && (gw.UserId == sa.userId) {
							mgrDownReq.Parm.GwIds = append(mgrDownReq.Parm.GwIds, gw.GwId)
						}
					}
					if len(mgrDownReq.Parm.GwIds) == 0 {
						return
					}
				} else {
					var gws []gateway.Gateway
					global.GVA_DB.Where("user_id = ?", sa.userId).Find(&gws)
					mgrDownReq.Parm.GwIds = []string{}
					for _, gw := range gws {
						if gw.DevMode == 0 {
							mgrDownReq.Parm.GwIds = append(mgrDownReq.Parm.GwIds, gw.GwId)
						}
					}
					if len(mgrDownReq.Parm.GwIds) == 0 {
						return
					}
				}
				if mgrDownReqByte, mgrDownReqErr := json.Marshal(mgrDownReq); mgrDownReqErr != nil {
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用广播消息失败，因为%s", sa.userId, mgrDownReqErr.Error()))
				} else {
					common.ExcDownlink.Process(mgrDownReqByte)
				}
			}
		}
	} else {
		global.GVA_LOG.Error(fmt.Sprintf("用户(%d)标准应用消息错误(%s)(%s)", sa.userId, string(data), err.Error()))
	}
}

// CommonRequest
type CommonRequest struct {
	ReqOpt string `json:"req_opt"` // 请求操作
}

// AddGatewayRequest
type AddGatewayRequest struct {
	ReqId   uint                               `json:"req_id"`   // 请求ID
	ReqOpt  string                             `json:"req_opt"`  // 请求操作，固定填充“add_gateway”
	ReqBody []gatewayRequest.AddGatewayRequest `json:"req_body"` // 请求体
}

// AddGatewayResponse
type AddGatewayResponse struct {
	ReqId   uint     `json:"req_id"`   // 请求ID
	ReqOpt  string   `json:"req_opt"`  // 请求操作，固定填充“add_gateway”
	RspCode []int    `json:"rsp_code"` // 响应码，0为成功，其他为失败
	RspDesc []string `json:"rsp_desc"` // 响应描述
}

// DeleteGatewayRequest
type DeleteGatewayRequest struct {
	ReqId   uint                                `json:"req_id"`   // 请求ID
	ReqOpt  string                              `json:"req_opt"`  // 请求操作，固定填充“delete_gateway”
	ReqBody gatewayRequest.DeleteGatewayRequest `json:"req_body"` // 请求体
}

// DeleteGatewayResponse
type DeleteGatewayResponse struct {
	ReqId   uint   `json:"req_id"`   // 请求ID
	ReqOpt  string `json:"req_opt"`  // 请求操作，固定填充“delete_gateway”
	RspCode int    `json:"rsp_code"` // 响应码，0为成功，其他为失败
	RspDesc string `json:"rsp_desc"` // 响应描述
}

// GetGatewayRequest
type GetGatewayRequest struct {
	ReqId   uint                                `json:"req_id"`   // 请求ID
	ReqOpt  string                              `json:"req_opt"`  // 请求操作，固定填充“get_gateway”
	ReqBody gatewayRequest.DeleteGatewayRequest `json:"req_body"` // 请求体
}

// GetGatewayResponse
type GetGatewayResponse struct {
	ReqId   uint          `json:"req_id"`   // 请求ID
	ReqOpt  string        `json:"req_opt"`  // 请求操作，固定填充“get_gateway”
	RspCode int           `json:"rsp_code"` // 响应码，0为成功，其他为失败
	RspDesc string        `json:"rsp_desc"` // 响应描述
	RspBody []interface{} `json:"rsp_body"` // 请求体
}

// ScanGatewayRequest
type ScanGatewayRequest struct {
	ReqId   uint        `json:"req_id"`   // 请求ID
	ReqOpt  string      `json:"req_opt"`  // 请求操作，固定填充“scan_gateway”
	ReqBody ScanGateway `json:"req_body"` // 请求体
}

// ScanGateway
type ScanGateway struct {
	GwId      string `json:"gw_id"`
	ScanMode  uint   `json:"scan_mode"`
	StartFreq uint   `json:"start_freq"`
	EndFreq   uint   `json:"end_freq"`
}

// ScanGatewayResponse
type ScanGatewayResponse struct {
	ReqId   uint   `json:"req_id"`   // 请求ID
	ReqOpt  string `json:"req_opt"`  // 请求操作，固定填充“scan_gateway”
	RspCode int    `json:"rsp_code"` // 响应码，0为成功，其他为失败
	RspDesc string `json:"rsp_desc"` // 响应描述
}

// TestGatewayRequest
type TestGatewayRequest struct {
	ReqId   uint        `json:"req_id"`   // 请求ID
	ReqOpt  string      `json:"req_opt"`  // 请求操作，固定填充“test_gateway”
	ReqBody TestGateway `json:"req_body"` // 请求体
}

// TestGatewayResponse
type TestGatewayResponse struct {
	ReqId   uint   `json:"req_id"`   // 请求ID
	ReqOpt  string `json:"req_opt"`  // 请求操作，固定填充“test_gateway”
	RspCode int    `json:"rsp_code"` // 响应码，0为成功，其他为失败
	RspDesc string `json:"rsp_desc"` // 响应描述
}

// TestGateway
type TestGateway struct {
	GwId     string `json:"gw_id"`
	TestMode uint   `json:"test_mode"`
}

// LanGatewayResponse
type LanGatewayResponse struct {
	GwId         string `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
	GwType       uint   `json:"gw_type" gorm:"comment:网关类型"`
	Chan0Freq    uint   `json:"chan0_freq" gorm:"comment:通道0频率"`
	RateMode     uint   `json:"rate_mode" gorm:"comment:速率模式"`
	UplinkNum    uint   `json:"uplink_num" gorm:"comment:上行个数"`
	DownlinkNum  uint   `json:"downlink_num" gorm:"comment:下行个数"`
	BrdLen       uint   `json:"brd_len" gorm:"comment:广播长度"`
	UplinkLen    uint   `json:"uplink_len" gorm:"comment:上行长度"`
	DownlinkLen  uint   `json:"downlink_len" gorm:"comment:下行长度"`
	SlotCfgValue string `json:"slot_cfg_value" gorm:"comment:时隙配置组合"`
	TddNum       uint   `json:"tdd_num" gorm:"comment:TDD个数"`
	FrameLen     uint   `json:"frame_len" gorm:"comment:帧长"` // 超帧长度，区别于网关的单帧长度
	WorMode      uint   `json:"wor_mode" gorm:"comment:唤醒模式"`
	WorFreq      uint   `json:"wor_freq" gorm:"comment:唤醒频率"`
	WorPeriod    uint   `json:"wor_period" gorm:"comment:唤醒周期"`
	RelatedId    string `json:"related_id" gorm:"comment:关联网关ID"`
	Description  string `json:"description" gorm:"comment:网关描述"`
}

// WanGatewayResponse
type WanGatewayResponse struct {
	GwId        string                            `json:"gw_id" gorm:"not null;unique;primary_key;comment:网关ID;size:16"`
	NwkNum      uint                              `json:"nwk_num" gorm:"comment:网络编号"`
	FreqMajor   uint                              `json:"freq_major" gorm:"comment:信道主号"`
	FreqMinor   uint                              `json:"freq_minor" gorm:"comment:信道次号"`
	SlotCfgNum  uint                              `json:"slot_cfg_num" gorm:"comment:时隙配置序号"`
	GpsEnable   uint                              `json:"gps_enable" gorm:"comment:GPS同步开关"`
	RateNum     uint                              `json:"rate_num" gorm:"comment:速率个数"`
	RateCfgs    []gatewayResponse.RateCfgResponse `json:"rate_cfgs" gorm:"comment:速率配置"`
	TddNum      uint                              `json:"tdd_num" gorm:"comment:TDD个数"`
	FrameLen    uint                              `json:"frame_len" gorm:"comment:帧长"` // 超帧长度，区别于网关的单帧长度
	Description string                            `json:"description" gorm:"comment:网关描述"`
}

// PushLanGatewayAlive
type PushLanGatewayAlive struct {
	ReqId   uint            `json:"req_id"`   // 请求ID
	ReqOpt  string          `json:"req_opt"`  // 请求操作，固定填充“alive_gateway”
	ReqBody LanGatewayAlive `json:"req_body"` // 请求体
}

type LanGatewayAlive struct {
	GwId   string   `json:"gw_id"`
	Num    int      `json:"num"`
	McuVer []string `json:"mcu_ver"`
	RfVer  []string `json:"rf_ver"`
}

// PushWanGatewayAlive
type PushWanGatewayAlive struct {
	ReqId   uint            `json:"req_id"`   // 请求ID
	ReqOpt  string          `json:"req_opt"`  // 请求操作，固定填充“alive_gateway”
	ReqBody WanGatewayAlive `json:"req_body"` // 请求体
}

type WanGatewayAlive struct {
	GwId   string `json:"gw_id"`
	Ver    string `json:"ver"`
	Uptime uint   `json:"uptime"`
}

// AddTerminalRequest
type AddTerminalRequest struct {
	ReqId   uint              `json:"req_id"`   // 请求ID
	ReqOpt  string            `json:"req_opt"`  // 请求操作，固定填充“add_terminal”
	ReqBody []TerminalRequest `json:"req_body"` // 请求体
}

type TerminalRequest struct {
	DevEui       string `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:16"`
	DevType      uint   `json:"dev_type" gorm:"comment:设备类型"`
	DevMode      uint   `json:"dev_mode" gorm:"comment:设备模式"`
	AddrMode     uint   `json:"addr_mode" gorm:"comment:地址模式"`
	NwkId        string `json:"nwk_id" gorm:"comment:网络ID;size:4"`
	NwkAddr      string `json:"nwk_addr" gorm:"comment:网络地址;size:4"`
	SecurityMode uint   `json:"security_mode" gorm:"comment:安全模式"`
	RootKey      string `json:"root_key" gorm:"comment:根密钥;size:32"`
	WorId        *uint  `json:"wor_id" gorm:"comment:唤醒ID"`
	RelatedId    string `json:"related_id" gorm:"comment:指定网关ID"`
	Description  string `json:"description" gorm:"comment:终端描述"`
	UserId       uint   `json:"user_id" gorm:"comment:用户ID"`
}

// AddTerminalResponse
type AddTerminalResponse struct {
	ReqId   uint     `json:"req_id"`   // 请求ID
	ReqOpt  string   `json:"req_opt"`  // 请求操作，固定填充“add_terminal”
	RspCode []int    `json:"rsp_code"` // 响应码，0为成功，其他为失败
	RspDesc []string `json:"rsp_desc"` // 响应描述
}

// DeleteTerminalRequest
type DeleteTerminalRequest struct {
	ReqId   uint                                  `json:"req_id"`   // 请求ID
	ReqOpt  string                                `json:"req_opt"`  // 请求操作，固定填充“delete_terminal”
	ReqBody terminalRequest.DeleteTerminalRequest `json:"req_body"` // 请求体
}

// DeleteTerminalResponse
type DeleteTerminalResponse struct {
	ReqId   uint   `json:"req_id"`   // 请求ID
	ReqOpt  string `json:"req_opt"`  // 请求操作，固定填充“delete_terminal”
	RspCode int    `json:"rsp_code"` // 响应码，0为成功，其他为失败
	RspDesc string `json:"rsp_desc"` // 响应描述
}

// GetTerminalRequest
type GetTerminalRequest struct {
	ReqId   uint                                  `json:"req_id"`   // 请求ID
	ReqOpt  string                                `json:"req_opt"`  // 请求操作，固定填充“get_terminal”
	ReqBody terminalRequest.DeleteTerminalRequest `json:"req_body"` // 请求体
}

// GetTerminalResponse
type GetTerminalResponse struct {
	ReqId   uint          `json:"req_id"`   // 请求ID
	ReqOpt  string        `json:"req_opt"`  // 请求操作，固定填充“get_terminal”
	RspCode int           `json:"rsp_code"` // 响应码，0为成功，其他为失败
	RspDesc string        `json:"rsp_desc"` // 响应描述
	RspBody []interface{} `json:"rsp_body"` // 请求体
}

// LanTerminalResponse
type LanTerminalResponse struct {
	DevEui       string `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:16"`
	DevMode      uint   `json:"dev_mode" gorm:"comment:设备模式"`
	SecurityMode uint   `json:"security_mode" gorm:"comment:安全模式"`
	RootKey      string `json:"root_key" gorm:"comment:根密钥;size:32"`
	WorId        uint   `json:"wor_id" gorm:"comment:唤醒ID"`
	RelatedId    string `json:"related_id" gorm:"comment:指定网关ID"`
	Description  string `json:"description" gorm:"comment:终端描述"`
}

// WanTerminalResponse
type WanTerminalResponse struct {
	DevEui       string `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:16"`
	DevMode      uint   `json:"dev_mode" gorm:"comment:设备模式"`
	SecurityMode uint   `json:"security_mode" gorm:"comment:安全模式"`
	RootKey      string `json:"root_key" gorm:"comment:根密钥;size:32"`
	RelatedId    string `json:"related_id" gorm:"comment:指定网关ID"`
	Description  string `json:"description" gorm:"comment:终端描述"`
}

// PushDownlinkRequest
type PushDownlinkRequest struct {
	ReqId   uint            `json:"req_id"`   // 请求ID
	ReqOpt  string          `json:"req_opt"`  // 请求操作，固定填充“push_downlink”
	ReqBody DownlinkRequest `json:"req_body"` // 请求体
}

type DownlinkRequest struct {
	DevEui     string `json:"dev_eui" gorm:"not null;unique;primary_key;comment:设备EUI;size:16"`
	WakeupFlag uint   `json:"wakeup_flag" gorm:"comment:唤醒发送标志"`
	DelayFlag  uint   `json:"delay_flag" gorm:"comment:延时发送标志"`
	FreeSlot   uint   `json:"free_slot" gorm:"comment:空闲时隙发送标志"`
	LoopBack   uint   `json:"loop_back" gorm:"comment:回环标志"`
	QosTtl     uint   `json:"qos_ttl" gorm:"comment:QoS生存时间等级"`
	QosPri     uint   `json:"qos_pri" gorm:"comment:QoS优先级"`
	ArqNum     uint   `json:"arq_num" gorm:"comment:自动重发次数"`
	Port       uint   `json:"port" gorm:"comment:下行数据端口"`
	Data       string `json:"data" gorm:"comment:下行数据"`
}

// PushBroadcastRequest
type PushBroadcastRequest struct {
	ReqId   uint             `json:"req_id"`   // 请求ID
	ReqOpt  string           `json:"req_opt"`  // 请求操作，固定填充“push_broadcast”
	ReqBody BroadcastRequest `json:"req_body"` // 请求体
}

// BroadcastRequest
type BroadcastRequest struct {
	GwId   string   `json:"gw_id"`
	GwIds  []string `json:"gw_ids"`
	GwChan int      `json:"gw_chan"`
	Slot   uint     `json:"slot"`
	Port   uint     `json:"port"`
	Data   string   `json:"data"`
}

type ManagerDownlinkRequest struct {
	ReqOpt string            `json:"req_opt"`
	Parm   BroadcastDataParm `json:"broadcast_data_parm"`
}

type BroadcastDataParm struct {
	GwIds  []string `json:"gw_ids"`
	GwChan int      `json:"gw_chan"`
	Slot   uint     `json:"slot"`
	Port   uint     `json:"port"`
	Data   string   `json:"data"`
	UserId uint     `json:"user_id"`
}

// UpgradeGatewayRequest
type UpgradeGatewayRequest struct {
	ReqOpt  string `json:"req_opt"` // 请求操作，固定填充“upgrade_gateway”
	GwId    string `json:"gw_id"`
	ReqBody []byte `json:"req_body"` // 请求体
}

// UpgradeGatewayParm
type UpgradeGatewayParm struct {
	GwId    string `json:"gw_id"`
	Upgrade struct {
		Data string `json:"data"`
	} `json:"upgrade"`
}
