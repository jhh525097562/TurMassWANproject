package cmdline

import (
	"encoding/hex"
	"fmt"
	"strconv"
	"strings"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgrdownlink"
)

// CommandLineBroadcast
type CommandLineBroadcast struct {
	mgrDownlink mgrdownlink.ManagerDownlinkIntf
}

// Execute
func (clb *CommandLineBroadcast) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 4 {
		if userId, userIdErr := strconv.Atoi(cmdSplit[2]); userIdErr == nil {
			if port, portErr := strconv.Atoi(cmdSplit[3]); portErr == nil {
				if dataByte, dataErr := hex.DecodeString(cmdSplit[4]); (dataErr == nil) && (len(dataByte) > 0) {
					if cmdSplit[1] == "" {
						clb.mgrDownlink.BroadcastData([]string{}, uint(userId), uint8(port), cmdSplit[4])
					} else {
						clb.mgrDownlink.BroadcastData([]string{cmdSplit[1]}, uint(userId), uint8(port), cmdSplit[4])
					}
				} else {
					fmt.Println("data error")
				}
			} else {
				fmt.Println("port error")
			}
		} else {
			fmt.Println("userId error")
		}
	} else {
		fmt.Println("please input gwId, userId, port and data")
	}
}
