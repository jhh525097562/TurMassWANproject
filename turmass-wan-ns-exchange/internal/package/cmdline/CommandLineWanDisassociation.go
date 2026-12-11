package cmdline

import (
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/memctrl"
)

// CommandLineWanDisassociation
type CommandLineWanDisassociation struct {
	tmlInfoMgr *memctrl.TerminalInfoManage
	gwInfoMgr  *memctrl.GatewayInfoManage
}

// Execute
func (clwd *CommandLineWanDisassociation) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		if _, tmlInfo := clwd.tmlInfoMgr.GetTerminalInfoByDevEui20(cmdSplit[1]); tmlInfo != nil {
			clwd.tmlInfoMgr.UpdateTerminalDisassociationInfo(tmlInfo.JoinInfo.DevEui20)
		}
	} else {
		fmt.Println("please input devEui")
	}
}
