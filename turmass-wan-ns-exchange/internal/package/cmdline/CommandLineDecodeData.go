package cmdline

import (
	"encoding/hex"
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/excproc"
)

// CommandLineDecodeData
type CommandLineDecodeData struct {
}

// Execute
func (cldd *CommandLineDecodeData) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		if macByte, err := hex.DecodeString(cmdSplit[1]); err != nil {
			fmt.Println("data error")
		} else {
			if (macByte[0] == 0xA4) && (macByte[1] == 0xD6) {
				excproc.DecodeWanTestPrint(macByte)
			} else if excproc.NwkMode((macByte[2]>>2)&0x03) == excproc.MAC_WAN {
				excproc.DecodeWanBytePrint(macByte)
			} else {
				excproc.DecodeBytePrint(macByte)
			}
		}
	} else {
		fmt.Println("Please enter data")
	}
}
