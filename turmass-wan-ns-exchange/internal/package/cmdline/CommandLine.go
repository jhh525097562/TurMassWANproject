package cmdline

import (
	"bufio"
	"fmt"
	"os"
	"time"
	"turmass-wan-ns-exchange/internal/package/config"
	"turmass-wan-ns-exchange/internal/package/gwproc"
	"turmass-wan-ns-exchange/internal/package/memctrl"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgrdownlink"
)

// CommandLine
type CommandLine struct {
	Cfg        *config.Config
	cmdLineMap map[string]CommandLineIntf
}

// CommandLineProcess
func (cl *CommandLine) CommandLineProcess(tmlInfoMgr *memctrl.TerminalInfoManage, gwInfoMgr *memctrl.GatewayInfoManage, gwProcMgr gwproc.GatewayProcessManageIntf, mgrDownlink mgrdownlink.ManagerDownlinkIntf) {
	cl.cmdLineMap = make(map[string]CommandLineIntf)
	cl.cmdLineMap["quit"] = &CommandLineQuit{}
	cl.cmdLineMap["exit"] = &CommandLineExit{}
	cl.cmdLineMap["help"] = &CommandLineHelp{}
	cl.cmdLineMap["showconfig"] = &CommandLineShowConfig{cl.Cfg}
	cl.cmdLineMap["showtml"] = &CommandLineShowTerminal{tmlInfoMgr}
	cl.cmdLineMap["showgw"] = &CommandLineShowGateway{gwInfoMgr}
	cl.cmdLineMap["decodebase"] = &CommandLineDecodeBase{}
	cl.cmdLineMap["decodedata"] = &CommandLineDecodeData{}
	cl.cmdLineMap["d"] = &CommandLineDecode{}
	cl.cmdLineMap["wanjoin"] = &CommandLineWanJoin{gwProcMgr}
	cl.cmdLineMap["wandis"] = &CommandLineWanDisassociation{tmlInfoMgr, gwInfoMgr}
	cl.cmdLineMap["wandisassociation"] = &CommandLineWanDisassociation{tmlInfoMgr, gwInfoMgr}
	cl.cmdLineMap["wanuplink"] = &CommandLineWanUplink{gwProcMgr}
	cl.cmdLineMap["downlink"] = &CommandLineDownlink{mgrDownlink}
	cl.cmdLineMap["broadcast"] = &CommandLineBroadcast{mgrDownlink}
	cl.cmdLineMap["wanalive"] = &CommandLineWanAlive{gwProcMgr}
	cl.cmdLineMap["scan"] = &CommandLineScan{gwProcMgr}
	cl.cmdLineProcessFunc()
}

// cmdLineProcessFunc
func (cl *CommandLine) cmdLineProcessFunc() {
	foundFlag := false
	for {
		reader := bufio.NewReader(os.Stdin)
		input, _, _ := reader.ReadLine()
		inputStr := string(input)
		inputLen := len(inputStr)
		for key, value := range cl.cmdLineMap {
			if inputStr == key {
				value.Execute(inputStr)
				foundFlag = true
				break
			} else if inputStr == "" {
				foundFlag = true
				break
			} else if keyLen := len(key); inputLen > keyLen && string([]byte(inputStr)[:keyLen]) == key && []byte(inputStr)[keyLen] == ' ' {
				value.Execute(inputStr)
				foundFlag = true
				break
			}
		}

		if !foundFlag {
			fmt.Println("输入命令错误")
		}

		foundFlag = false

		time.Sleep(500 * time.Millisecond)
	}
}
