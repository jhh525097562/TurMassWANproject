package memctrl

import (
	"encoding/json"
	"fmt"
	"sync"
	"turmass-wan-ns-exchange/internal/package/common"
	"turmass-wan-ns-exchange/internal/package/config"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgruplink"

	"github.com/sirupsen/logrus"
)

// 网关信息管理器
type GatewayInfoManage struct {
	dbCtrl           DbControlIntf
	mgrUplink        mgruplink.ManagerUplinkIntf
	gwInfoMap        map[string]*common.GatewayInfo
	gwInfoMapRWMutex *sync.RWMutex
	pushUplinkReqId  uint
}

// 初始化
func (gim *GatewayInfoManage) Init(cfg *config.Config, dbCtrl DbControlIntf, mgrUplink mgruplink.ManagerUplinkIntf) error {
	var err error = nil

	gim.dbCtrl = dbCtrl
	gim.mgrUplink = mgrUplink
	gim.gwInfoMap = make(map[string]*common.GatewayInfo)
	gim.gwInfoMapRWMutex = new(sync.RWMutex)
	gim.pushUplinkReqId = 1

	return err
}

// 反初始化
func (gim *GatewayInfoManage) Uninit() {
}

// 添加多个网关信息
func (gim *GatewayInfoManage) AddGatewayInfos(gwIds []string) ([]string, []uint8, []uint) {
	addGwIds := []string{}
	addDevTypes := []uint8{}
	addUserIds := []uint{}

	if gwInfoMap, gwInfoErr := gim.dbCtrl.GetGatewayInfos(gwIds); gwInfoErr == nil {
		gim.gwInfoMapRWMutex.Lock()
		for gwId, gwInfo := range gwInfoMap {
			gim.gwInfoMap[gwId] = gwInfo
			addGwIds = append(addGwIds, gwId)
			addDevTypes = append(addDevTypes, gwInfo.BasicInfo.DevType)
			addUserIds = append(addUserIds, gwInfo.BasicInfo.UserId)
		}
		gim.gwInfoMapRWMutex.Unlock()
	} else {
		logrus.Errorf("添加网关信息失败(%s)(%#v)", gwInfoErr.Error(), gwIds)
	}

	return addGwIds, addDevTypes, addUserIds
}

// 删除网关信息
func (gim *GatewayInfoManage) DeleteGatewayInfos(gwIds []string) {
	gim.gwInfoMapRWMutex.Lock()
	defer gim.gwInfoMapRWMutex.Unlock()

	for _, gwId := range gwIds {
		if gim.gwInfoMap[gwId] != nil {
			delete(gim.gwInfoMap, gwId)
		}
	}
}

// 更新网关信息
func (gim *GatewayInfoManage) UpdateGatewayInfos(gwIds []string) ([]string, []uint8, []uint) {
	addGwIds := []string{}
	addDevTypes := []uint8{}
	addUserIds := []uint{}

	if gwInfoMap, gwInfoErr := gim.dbCtrl.GetGatewayInfos(gwIds); gwInfoErr == nil {
		gim.gwInfoMapRWMutex.Lock()
		for gwId, gwInfo := range gwInfoMap {
			if gim.gwInfoMap[gwId] != nil {
				gim.gwInfoMap[gwId].BasicInfo = gwInfo.BasicInfo
				gim.gwInfoMap[gwId].SlotUseInfo = gwInfo.SlotUseInfo
			} else {
				gim.gwInfoMap[gwId] = gwInfo
				addGwIds = append(addGwIds, gwId)
				addDevTypes = append(addDevTypes, gwInfo.BasicInfo.DevType)
				addUserIds = append(addUserIds, gwInfo.BasicInfo.UserId)
			}
		}
		gim.gwInfoMapRWMutex.Unlock()
	} else {
		logrus.Errorf("更新网关信息失败(%s)(%#v)", gwInfoErr.Error(), gwIds)
	}

	return addGwIds, addDevTypes, addUserIds
}

// 更新网关入网终端数量
func (gim *GatewayInfoManage) UpdateGatewayJoinCnt(gwId string) *common.GatewayInfo {
	gim.gwInfoMapRWMutex.Lock()
	defer gim.gwInfoMapRWMutex.Unlock()

	if gwInfo := gim.gwInfoMap[gwId]; gwInfo != nil {
		retGwInfo := common.GatewayInfo{
			BasicInfo: gwInfo.BasicInfo,
			JoinCnt:   gim.gwInfoMap[gwId].JoinCnt,
		}
		gim.gwInfoMap[gwId].JoinCnt++

		return &retGwInfo
	} else {
		return nil
	}
}

// 更新网关测试模式
func (gim *GatewayInfoManage) UpdateGatewayTestMode(gwIds []string, testMode uint8) {
	gim.gwInfoMapRWMutex.Lock()
	defer gim.gwInfoMapRWMutex.Unlock()

	for _, gwId := range gwIds {
		if gim.gwInfoMap[gwId] != nil {
			gim.gwInfoMap[gwId].SlotUseInfo.TestMode = testMode
			gim.dbCtrl.UpdateGatewayTestMode(gwId, testMode)
		}
	}
}

// 更新网关保活时间
func (gim *GatewayInfoManage) UpdateGatewayAlive(aliveGw StandardAliveGateway, aliveDetail string) {
	gim.gwInfoMapRWMutex.Lock()
	defer gim.gwInfoMapRWMutex.Unlock()

	if gim.gwInfoMap[aliveGw.GwId] != nil {
		gim.gwInfoMap[aliveGw.GwId].SlotUseInfo.ChanNum = 1
		if updateGwAliveErr := gim.dbCtrl.UpdateGatewayAliveTime(aliveGw.GwId, aliveDetail); updateGwAliveErr != nil {
			logrus.Errorf("更新网关保活时间失败，因为%s", updateGwAliveErr.Error())
		}
		mgrAliveGw := ManagerAliveGateway{UserId: gim.gwInfoMap[aliveGw.GwId].BasicInfo.UserId,
			Req: AliveGatewayRequest{ReqId: gim.pushUplinkReqId, ReqOpt: "alive_gateway", ReqBody: aliveGw}}
		if mgrAliveGwByte, mgrAliveGwErr := json.Marshal(mgrAliveGw); mgrAliveGwErr != nil {
			logrus.Errorf("转发网关保活失败，因为%s", mgrAliveGwErr.Error())
		} else {
			gim.mgrUplink.Process(mgrAliveGwByte)
			gim.pushUplinkReqId++
		}
	}
}

// 更新扫频结果
func (gim *GatewayInfoManage) UpdateGatewayScanResult(gwId, scanResult string) {
	gim.gwInfoMapRWMutex.Lock()
	defer gim.gwInfoMapRWMutex.Unlock()

	if gim.gwInfoMap[gwId] != nil {
		if updateGwScanResultErr := gim.dbCtrl.UpdateGatewayScanResult(gwId, scanResult); updateGwScanResultErr != nil {
			logrus.Errorf("更新网关扫频结果失败，因为%s", updateGwScanResultErr.Error())
		}
	}
}

// 添加网关广播数据
func (gim *GatewayInfoManage) AddGatewayBroadcastData(gwId string, port uint8, data string) {
	gim.gwInfoMapRWMutex.Lock()
	defer gim.gwInfoMapRWMutex.Unlock()

	if gim.gwInfoMap[gwId] != nil {
		gim.gwInfoMap[gwId].BroadcastCnt++
		broadcastData := BroadcastDataDb{
			GwId:    gim.gwInfoMap[gwId].BasicInfo.GwId,
			DevType: gim.gwInfoMap[gwId].BasicInfo.DevType,
			DevMode: gim.gwInfoMap[gwId].BasicInfo.DevMode,
			Cnt:     gim.gwInfoMap[gwId].BroadcastCnt,
			Port:    port,
			Data:    data}
		if addBroadcastDataErr := gim.dbCtrl.AddBroadcastData([]BroadcastDataDb{broadcastData}, gim.gwInfoMap[gwId].BasicInfo.UserId); addBroadcastDataErr != nil {
			logrus.Errorf("添加广播数据失败，因为%s", addBroadcastDataErr.Error())
		}
	} else {
		logrus.Tracef("广播数据失败，因为网关(%s)未注册", gwId)
	}
}

// 获取网关信息
func (gim *GatewayInfoManage) GetGatewayInfo(gwId string) *common.GatewayInfo {
	gim.gwInfoMapRWMutex.RLock()
	defer gim.gwInfoMapRWMutex.RUnlock()

	if gwInfo := gim.gwInfoMap[gwId]; gwInfo != nil {
		var retGwInfo common.GatewayInfo

		retGwInfo.BasicInfo = gwInfo.BasicInfo
		retGwInfo.SlotUseInfo = gwInfo.SlotUseInfo
		retGwInfo.BasicInfo.SlotCfg = make([]byte, len(gwInfo.BasicInfo.SlotCfg))
		copy(retGwInfo.BasicInfo.SlotCfg, gwInfo.BasicInfo.SlotCfg)
		retGwInfo.SlotUseInfo.Chan0SlotUseTab = make([]string, len(gwInfo.SlotUseInfo.Chan0SlotUseTab))
		copy(retGwInfo.SlotUseInfo.Chan0SlotUseTab, gwInfo.SlotUseInfo.Chan0SlotUseTab)
		retGwInfo.SlotUseInfo.Chan1SlotUseTab = make([]string, len(gwInfo.SlotUseInfo.Chan1SlotUseTab))
		copy(retGwInfo.SlotUseInfo.Chan1SlotUseTab, gwInfo.SlotUseInfo.Chan1SlotUseTab)
		retGwInfo.SlotUseInfo.Chan2SlotUseTab = make([]string, len(gwInfo.SlotUseInfo.Chan2SlotUseTab))
		copy(retGwInfo.SlotUseInfo.Chan2SlotUseTab, gwInfo.SlotUseInfo.Chan2SlotUseTab)
		retGwInfo.SlotUseInfo.Chan3SlotUseTab = make([]string, len(gwInfo.SlotUseInfo.Chan3SlotUseTab))
		copy(retGwInfo.SlotUseInfo.Chan3SlotUseTab, gwInfo.SlotUseInfo.Chan3SlotUseTab)

		return &retGwInfo
	} else {
		return nil
	}
}

// 获取所有网关信息
func (gim *GatewayInfoManage) GetAllGatewayInfo() map[string]*common.GatewayInfo {
	gim.gwInfoMapRWMutex.RLock()
	defer gim.gwInfoMapRWMutex.RUnlock()
	var gwInfoMap map[string]*common.GatewayInfo = make(map[string]*common.GatewayInfo)

	for gwId, gwInfo := range gim.gwInfoMap {
		var retGwInfo common.GatewayInfo

		retGwInfo.BasicInfo = gwInfo.BasicInfo
		retGwInfo.SlotUseInfo = gwInfo.SlotUseInfo
		retGwInfo.BasicInfo.SlotCfg = make([]byte, len(gwInfo.BasicInfo.SlotCfg))
		copy(retGwInfo.BasicInfo.SlotCfg, gwInfo.BasicInfo.SlotCfg)
		retGwInfo.SlotUseInfo.Chan0SlotUseTab = make([]string, len(gwInfo.SlotUseInfo.Chan0SlotUseTab))
		copy(retGwInfo.SlotUseInfo.Chan0SlotUseTab, gwInfo.SlotUseInfo.Chan0SlotUseTab)
		retGwInfo.SlotUseInfo.Chan1SlotUseTab = make([]string, len(gwInfo.SlotUseInfo.Chan1SlotUseTab))
		copy(retGwInfo.SlotUseInfo.Chan1SlotUseTab, gwInfo.SlotUseInfo.Chan1SlotUseTab)
		retGwInfo.SlotUseInfo.Chan2SlotUseTab = make([]string, len(gwInfo.SlotUseInfo.Chan2SlotUseTab))
		copy(retGwInfo.SlotUseInfo.Chan2SlotUseTab, gwInfo.SlotUseInfo.Chan2SlotUseTab)
		retGwInfo.SlotUseInfo.Chan3SlotUseTab = make([]string, len(gwInfo.SlotUseInfo.Chan3SlotUseTab))
		copy(retGwInfo.SlotUseInfo.Chan3SlotUseTab, gwInfo.SlotUseInfo.Chan3SlotUseTab)

		gwInfoMap[gwId] = &retGwInfo
	}

	return gwInfoMap
}

// 同步数据库
func (gim *GatewayInfoManage) SynDb() ([]string, []uint8, []uint, []string, error) {
	logrus.Tracef("同步网关信息")
	var err error = nil
	var addGwIds, delGwIds []string
	var addDevTypes []uint8
	var addUserIds []uint

	if gwInfoMap, gwInfoErr := gim.dbCtrl.GetAllGatewayInfo(); gwInfoErr == nil {
		gim.gwInfoMapRWMutex.Lock()
		for gwId, gwInfo := range gwInfoMap {
			if gim.gwInfoMap[gwId] != nil {
				gim.gwInfoMap[gwId].BasicInfo = gwInfo.BasicInfo
			} else {
				gim.gwInfoMap[gwId] = gwInfo
				addGwIds = append(addGwIds, gwId)
				addDevTypes = append(addDevTypes, gwInfo.BasicInfo.DevType)
				addUserIds = append(addUserIds, gwInfo.BasicInfo.UserId)
			}
		}
		for gwId, _ := range gim.gwInfoMap {
			if gwInfoMap[gwId] == nil {
				delete(gim.gwInfoMap, gwId)
				delGwIds = append(delGwIds, gwId)
			}
		}
		gim.gwInfoMapRWMutex.Unlock()
	} else {
		err = fmt.Errorf("网关信息同步数据库失败，因为%s", gwInfoErr.Error())
	}

	return addGwIds, addDevTypes, addUserIds, delGwIds, err
}

// ManagerAliveGateway
type ManagerAliveGateway struct {
	UserId uint                `json:"user_id"`
	Req    AliveGatewayRequest `json:"req"`
}

// AliveGatewayRequest
type AliveGatewayRequest struct {
	ReqId   uint                 `json:"req_id"`   // 请求ID
	ReqOpt  string               `json:"req_opt"`  // 请求操作，固定填充“alive_gateway”
	ReqBody StandardAliveGateway `json:"req_body"` // 请求体
}

// StandardAliveGateway
type StandardAliveGateway struct {
	GwId   string   `json:"gw_id"`
	Num    uint8    `json:"num"`
	McuVer []string `json:"mcu_ver"`
	RfVer  []string `json:"rf_ver"`
	Ver    string   `json:"ver"`
	Uptime uint     `json:"uptime"`
}
