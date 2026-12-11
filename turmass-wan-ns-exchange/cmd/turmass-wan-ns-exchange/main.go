package main

import (
	"fmt"
	"time"
	"turmass-wan-ns-exchange/internal/package/cmdline"
	"turmass-wan-ns-exchange/internal/package/config"
	"turmass-wan-ns-exchange/internal/package/excproc"
	"turmass-wan-ns-exchange/internal/package/gwproc"
	"turmass-wan-ns-exchange/internal/package/memctrl"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgrdownlink"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgruplink"
	loginst "turmass-wan-ns-exchange/pkg/log"

	"github.com/sirupsen/logrus"
)

// main
func main() {
	cfg := &config.Config{}
	if err := cfg.Init(); err != nil {
		fmt.Println(err)
		return
	}

	if err := loginst.LogInit(cfg.ChangedCfg.LogFormat, cfg.ChangedCfg.LogOutput, cfg.ChangedCfg.LogLevel, cfg); err != nil {
		fmt.Println(err)
		return
	}

	logrus.Info("服务版本号=turmass-wan-ns-exchange_V1.2_2026.09.24")
	logrus.Info("第一步：初始化数据库控制器")
	dbCtrl := memctrl.NewDbControl()
	initParm := &memctrl.DbInitParm{cfg.FixedCfg.DbUrl, cfg.FixedCfg.DbDataSource, cfg.FixedCfg.DbUserName, cfg.FixedCfg.DbPassword, time.Duration(cfg.FixedCfg.DbTimeout)}
	if err := dbCtrl.Init(initParm); err != nil {
		logrus.Errorf("服务异常退出(%s)", err.Error())
		return
	}

	logrus.Info("第二步：初始化管理服务上行消息处理单元")
	mgrUplink := mgruplink.NewManagerUplink()
	if err := mgrUplink.Init(cfg); err != nil {
		dbCtrl.Uninit()
		logrus.Errorf("服务异常退出(%s)", err.Error())
		return
	}

	logrus.Info("第三步：初始化终端信息管理器")
	tmlInfoMgr := memctrl.TerminalInfoManage{}
	if err := tmlInfoMgr.Init(cfg, dbCtrl, mgrUplink); err != nil {
		mgrUplink.Uninit()
		dbCtrl.Uninit()
		logrus.Errorf("服务异常退出(%s)", err.Error())
		return
	}

	logrus.Info("第四步：初始化网关信息管理器")
	gwInfoMgr := memctrl.GatewayInfoManage{}
	if err := gwInfoMgr.Init(cfg, dbCtrl, mgrUplink); err != nil {
		tmlInfoMgr.Uninit()
		mgrUplink.Uninit()
		dbCtrl.Uninit()
		logrus.Errorf("服务异常退出(%s)", err.Error())
		return
	}

	logrus.Info("第五步：初始化交换数据处理单元")
	excProc := excproc.NewExchangeProcess()
	if err := excProc.Init(); err != nil {
		gwInfoMgr.Uninit()
		tmlInfoMgr.Uninit()
		mgrUplink.Uninit()
		dbCtrl.Uninit()
		logrus.Errorf("服务异常退出(%s)", err.Error())
		return
	}

	logrus.Info("第六步：初始化网关消息处理单元")
	gwProcMgr := gwproc.NewGatewayProcessManage()
	if err := gwProcMgr.Init(cfg, mgrUplink, &tmlInfoMgr, &gwInfoMgr, excProc); err != nil {
		excProc.Uninit()
		gwInfoMgr.Uninit()
		tmlInfoMgr.Uninit()
		mgrUplink.Uninit()
		dbCtrl.Uninit()
		logrus.Errorf("服务异常退出(%s)", err.Error())
		return
	}

	logrus.Info("第七步：初始化管理服务下行消息处理单元")
	mgrDownlink := mgrdownlink.NewManagerDownlink()
	if err := mgrDownlink.Init(cfg, &tmlInfoMgr, &gwInfoMgr, excProc, gwProcMgr); err != nil {
		gwProcMgr.Uninit()
		excProc.Uninit()
		gwInfoMgr.Uninit()
		tmlInfoMgr.Uninit()
		mgrUplink.Uninit()
		dbCtrl.Uninit()
		logrus.Errorf("服务异常退出(%s)", err.Error())
		return
	}

	logrus.Info("第八步：初始化命令行")
	cmd := &(cmdline.CommandLine{Cfg: cfg})
	logrus.Info("服务正常启动")
	cmd.CommandLineProcess(&tmlInfoMgr, &gwInfoMgr, gwProcMgr, mgrDownlink)
}
