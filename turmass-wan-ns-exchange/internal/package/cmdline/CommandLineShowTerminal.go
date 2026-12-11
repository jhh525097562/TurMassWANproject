package cmdline

import (
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/memctrl"
)

// CommandLineShowTerminal
type CommandLineShowTerminal struct {
	tmlInfoMgr *memctrl.TerminalInfoManage
}

// Execute
func (clst *CommandLineShowTerminal) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		devAddr, tmlInfo := clst.tmlInfoMgr.GetTerminalInfoByDevEui20(cmdSplit[1])

		fmt.Printf("%08X:%#v\n", devAddr, tmlInfo)
	} else {
		tmlInfos := clst.tmlInfoMgr.GetAllTerminalInfo()

		for _, tmlInfo := range tmlInfos {
			fmt.Printf("%#v\n", tmlInfo)
		}
	}
}
