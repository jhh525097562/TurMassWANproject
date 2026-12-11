package main

import (
	"fmt"
	"os"

	"github.com/flipped-aurora/gin-vue-admin/server/cleandata"
	"github.com/flipped-aurora/gin-vue-admin/server/common"
	"github.com/flipped-aurora/gin-vue-admin/server/core"
	"github.com/flipped-aurora/gin-vue-admin/server/excproc/excdownlink"
	"github.com/flipped-aurora/gin-vue-admin/server/excproc/excuplink"
	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/initialize"
	"github.com/flipped-aurora/gin-vue-admin/server/userapp"
	"go.uber.org/zap"
)

//go:generate go env -w GO111MODULE=on
//go:generate go env -w GOPROXY=https://goproxy.cn,direct
//go:generate go mod tidy
//go:generate go mod download

// @title Swagger Example API
// @version 0.0.1
// @description This is a sample Server pets
// @securityDefinitions.apikey ApiKeyAuth
// @in header
// @name x-token
// @BasePath /

func main() {
	global.GVA_VP = core.Viper() // 初始化Viper
	global.GVA_LOG = core.Zap()  // 初始化zap日志库
	zap.ReplaceGlobals(global.GVA_LOG)
	global.GVA_DB = initialize.Gorm() // gorm连接数据库
	initialize.Timer()
	initialize.DBList()
	if global.GVA_DB != nil {
		initialize.RegisterTables(global.GVA_DB) // 初始化表
		// 程序结束前关闭数据库链接
		db, _ := global.GVA_DB.DB()
		defer db.Close()
	}
	common.ExcDownlink = excdownlink.NewExchangeDownlink()
	if err := common.ExcDownlink.Init(); err != nil {
		fmt.Println(err)
		os.Exit(1)
	}
	excUplink := excuplink.NewExchangeUplink()
	if err := excUplink.Init(); err != nil {
		fmt.Println(err)
		os.Exit(1)
	}
	userapp.UserAppMgr = userapp.NewUserApplicationManage()
	if err := userapp.UserAppMgr.Init(); err != nil {
		fmt.Println(err)
		os.Exit(1)
	}
	clean := cleandata.NewCleanData()
	if err := clean.Init(); err != nil {
		fmt.Println(err)
	}
	fmt.Println("服务版本号=turmass-wan-ns-manager_V1.2_2026.09.24")
	core.RunWindowsServer()
}
