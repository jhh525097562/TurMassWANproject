package userapp

import (
	"fmt"
	"sync"
	"time"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/system"
)

var updateChanNum int
var updateChan chan uint

// UserApplicationManage
type UserApplicationManage struct {
	userAppMap        map[uint]UserApplication
	userAppMapRWMutex *sync.RWMutex
}

// Init
func (uam *UserApplicationManage) Init() error {
	var err error = nil
	var parms []system.UserApplication
	uam.userAppMap = make(map[uint]UserApplication)
	uam.userAppMapRWMutex = new(sync.RWMutex)
	updateChanNum = 1000
	updateChan = make(chan uint, updateChanNum)

	if err = global.GVA_DB.Find(&parms).Error; err == nil {
		for _, parm := range parms {
			if ApplicationMode(parm.Mode) != CLOSE {
				if userApp := CreateUserApplication(ApplicationMode(parm.Mode)); userApp == nil {
					global.GVA_LOG.Error(fmt.Sprintf("新建用户(%d)应用失败(%#v)，因为应用类型错误", parm.UserId, parm))
				} else if initErr := userApp.Init(parm, 0); initErr != nil {
					global.GVA_LOG.Error(fmt.Sprintf("用户(%d)应用初始化失败(%#v)，因为%s", parm.UserId, parm, initErr.Error()))
				} else {
					uam.userAppMap[parm.UserId] = userApp
					global.GVA_LOG.Error(fmt.Sprintf("成功添加用户(%d)应用(%#v)", parm.UserId, parm))
				}
			}
		}

		go uam.procRestartUserApplication()
	}

	return err
}

// Uninit
func (uam *UserApplicationManage) Uninit() {
	uam.userAppMapRWMutex.Lock()
	for _, userApp := range uam.userAppMap {
		userApp.Uninit()
	}
	uam.userAppMap = make(map[uint]UserApplication)
	uam.userAppMapRWMutex.Unlock()
}

// DeleteUserApplicationManage
func (uam *UserApplicationManage) DeleteUserApplication(userId uint) {
	uam.userAppMapRWMutex.Lock()
	if uam.userAppMap[userId] != nil {
		uam.userAppMap[userId].Uninit()
		delete(uam.userAppMap, userId)
		global.GVA_LOG.Error(fmt.Sprintf("成功删除用户(%d)应用", userId))
	}
	uam.userAppMapRWMutex.Unlock()
}

// UpdateUserApplicationManage
func (uam *UserApplicationManage) UpdateUserApplication(parm system.UserApplication) error {
	var err error = nil

	uam.userAppMapRWMutex.Lock()
	if uam.userAppMap[parm.UserId] != nil {
		uam.userAppMap[parm.UserId].Uninit()
		delete(uam.userAppMap, parm.UserId)
		global.GVA_LOG.Error(fmt.Sprintf("成功删除用户(%d)应用", parm.UserId))
	}

	if ApplicationMode(parm.Mode) != CLOSE {
		if userApp := CreateUserApplication(ApplicationMode(parm.Mode)); userApp == nil {
			err = fmt.Errorf("用户(%d)应用类型错误(%s)", parm.UserId, parm.Mode)
		} else if initErr := userApp.Init(parm, 0); initErr != nil {
			err = fmt.Errorf("用户(%d)应用初始化失败(%s)", parm.UserId, initErr.Error())
		} else {
			uam.userAppMap[parm.UserId] = userApp
			global.GVA_LOG.Error(fmt.Sprintf("成功添加用户(%d)应用(%#v)", parm.UserId, parm))
		}
	}
	uam.userAppMapRWMutex.Unlock()

	return err
}

// PushData
func (uam *UserApplicationManage) PushData(userId uint, infos []ApplicationDataInfo) {
	uam.userAppMapRWMutex.RLock()
	if uam.userAppMap[userId] != nil {
		uam.userAppMap[userId].PushData(infos)
	}
	uam.userAppMapRWMutex.RUnlock()
}

// PushAliveGateway
func (uam *UserApplicationManage) PushAliveGateway(userId uint, aliveGws []ApplicationAliveGateway) {
	uam.userAppMapRWMutex.RLock()
	if uam.userAppMap[userId] != nil {
		uam.userAppMap[userId].PushAliveGateway(aliveGws)
	}
	uam.userAppMapRWMutex.RUnlock()
}

// PushUpgradeGateway
func (uam *UserApplicationManage) PushUpgradeGateway(userId uint, upgradeGws []ApplicationUpgradeGateway) {
	uam.userAppMapRWMutex.RLock()
	if uam.userAppMap[userId] != nil {
		uam.userAppMap[userId].PushUpgradeGateway(upgradeGws)
	}
	uam.userAppMapRWMutex.RUnlock()
}

// procRestartUserApplication
func (uam *UserApplicationManage) procRestartUserApplication() {
	for {
		userId := <-updateChan
		restartCount := uint(0)

		uam.userAppMapRWMutex.RLock()
		if uam.userAppMap[userId] != nil {
			_, restartCount = uam.userAppMap[userId].GetUserApplication()
		}
		uam.userAppMapRWMutex.RUnlock()
		if restartCount > 0 {
			go func() {
				delayTime := time.Duration(restartCount) * 100 * time.Millisecond
				if delayTime > 5*time.Second {
					delayTime = 5 * time.Second
				}
				time.Sleep(delayTime)
				uam.userAppMapRWMutex.Lock()
				if uam.userAppMap[userId] != nil {
					app, restartCount := uam.userAppMap[userId].GetUserApplication()
					uam.userAppMap[app.UserId].Uninit()
					delete(uam.userAppMap, app.UserId)
					// global.GVA_LOG.Error(fmt.Sprintf("重启用户(%d)应用，删除成功", app.UserId))

					if userApp := CreateUserApplication(ApplicationMode(app.Mode)); userApp == nil {
						global.GVA_LOG.Error(fmt.Sprintf("重启用户(%d)应用，类型错误(%s)", app.UserId, app.Mode))
					} else if initErr := userApp.Init(app, restartCount); initErr != nil {
						global.GVA_LOG.Error(fmt.Sprintf("重启用户(%d)应用，初始化失败(%s)", app.UserId, initErr.Error()))
					} else {
						uam.userAppMap[app.UserId] = userApp
						// global.GVA_LOG.Error(fmt.Sprintf("重启用户(%d)应用成功(%s)", app.UserId, time.Now().UTC().Add(8*time.Hour).Format("2006-01-02-15:04:05")))
					}
				}
				uam.userAppMapRWMutex.Unlock()
			}()
		}
	}
}

// restartUserApplication
func restartUserApplication(userId uint) {
	if len(updateChan) >= updateChanNum {
		global.GVA_LOG.Error(fmt.Sprintf("重启用户应用的缓存已积压超过%d个，现丢弃", updateChanNum))
	} else {
		updateChan <- userId
	}
}
