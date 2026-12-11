package cmdline

import (
	"encoding/hex"
	"fmt"
	"strconv"
	"strings"
	"turmass-wan-ns-exchange/internal/package/gwproc"
)

// CommandLineWanJoin
type CommandLineWanJoin struct {
	gwProcMgr gwproc.GatewayProcessManageIntf
}

// Execute
func (clwj *CommandLineWanJoin) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 3 {
		if devEuiByte, devEuiByteErr := hex.DecodeString(cmdSplit[1]); (devEuiByteErr == nil) && (len(devEuiByte) == 8) {
			if rateIdx, rateIdxErr := strconv.Atoi(cmdSplit[3]); rateIdxErr == nil {
				var macPayload []byte
				macPayload = append(macPayload, 0)
				for i := 7; i >= 0; i-- {
					macPayload = append(macPayload, devEuiByte[i])
				}
				macPayload = append(macPayload, 0x1A)
				macPayload = append(macPayload, 0x2B)
				macPayload = append(macPayload, 0)
				clwj.gwProcMgr.TestWanJoin(cmdSplit[2], macPayload, uint8(rateIdx))
			} else {
				fmt.Println("rateIdx error")
			}
		} else {
			fmt.Println("devEui error")
		}
	} else {
		fmt.Println("please input devEui, gwId and rateIdx")
	}
}
