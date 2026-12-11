package cmdline

import (
	"encoding/base64"
	"encoding/hex"
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/excproc"
)

// CommandLineDecode
type CommandLineDecode struct {
}

// Execute
func (cld *CommandLineDecode) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		if macByte, err := hex.DecodeString(cmdSplit[1]); err == nil {
			if (macByte[0] == 0xA4) && (macByte[1] == 0xD6) {
				excproc.DecodeWanTestPrint(macByte)
			} else if (excproc.NwkMode((macByte[2]>>2)&0x03) == excproc.MAC_WAN) ||
				(excproc.NwkMode((macByte[2]>>2)&0x03) == excproc.MAC_SATELLITE) {
				excproc.DecodeWanBytePrint(macByte)
			} else {
				excproc.DecodeBytePrint(macByte)
			}
		} else if macByte, err = base64.StdEncoding.DecodeString(cmdSplit[1]); err == nil {
			if (excproc.NwkMode((macByte[2]>>2)&0x03) == excproc.MAC_WAN) ||
				(excproc.NwkMode((macByte[2]>>2)&0x03) == excproc.MAC_SATELLITE) {
				excproc.DecodeWanBytePrint(macByte)
			} else {
				excproc.DecodeBytePrint(macByte)
			}
		} else {
			fmt.Println("data error")
		}
	} else {
		fmt.Println("Please enter data")
	}
}
