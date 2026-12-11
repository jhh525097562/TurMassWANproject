package cmdline

import (
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/gwproc"
)

// CommandLineWanAlive
type CommandLineWanAlive struct {
	gwProcMgr gwproc.GatewayProcessManageIntf
}

// Execute
func (clwa *CommandLineWanAlive) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		clwa.gwProcMgr.TestWanAlive(cmdSplit[1])
	} else {
		fmt.Println("please input gwId")
	}
}
