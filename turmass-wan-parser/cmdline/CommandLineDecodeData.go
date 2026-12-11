package cmdline

import (
	"encoding/hex"
	"fmt"
	"strings"
	"turmass-wan-parser/common"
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
			common.DecodeBytePrint(macByte)
		}
	} else {
		fmt.Println("Please enter data")
	}
}
