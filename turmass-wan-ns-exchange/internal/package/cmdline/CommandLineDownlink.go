package cmdline

import (
	"encoding/hex"
	"fmt"
	"strconv"
	"strings"
	"turmass-wan-ns-exchange/internal/package/mgrproc/mgrdownlink"
)

// CommandLineDownlink
type CommandLineDownlink struct {
	mgrDownlink mgrdownlink.ManagerDownlinkIntf
}

// Execute
func (cld *CommandLineDownlink) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 7 {
		if devAddr, devAddrErr := strconv.ParseUint(cmdSplit[1], 10, 32); devAddrErr == nil {
			if port, portErr := strconv.Atoi(cmdSplit[6]); portErr == nil {
				if dataByte, dataErr := hex.DecodeString(cmdSplit[7]); (dataErr == nil) && (len(dataByte) > 0) {
					cld.mgrDownlink.DownlinkData(uint32(devAddr), cmdSplit[2] == "1", cmdSplit[3] == "1", cmdSplit[4] == "1", cmdSplit[5] == "1", 1, 2, 3, uint8(port), cmdSplit[7])
				} else {
					fmt.Println("data error")
				}
			} else {
				fmt.Println("port error")
			}
		} else {
			fmt.Println("devAddr error")
		}
	} else {
		fmt.Println("please input devAddr, wakeupFlag, delayFlag, freeSlot, loopBack, port and data")
	}
}
