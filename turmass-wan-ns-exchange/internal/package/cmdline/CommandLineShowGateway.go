package cmdline

import (
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/memctrl"
)

// CommandLineShowGateway
type CommandLineShowGateway struct {
	gwInfoMgr *memctrl.GatewayInfoManage
}

// Execute
func (clsg *CommandLineShowGateway) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		gwInfo := clsg.gwInfoMgr.GetGatewayInfo(cmdSplit[1])

		fmt.Printf("%#v\n", gwInfo)
	} else {
		gwInfos := clsg.gwInfoMgr.GetAllGatewayInfo()

		for _, gwInfo := range gwInfos {
			fmt.Printf("%#v\n", gwInfo)
		}
	}
}
