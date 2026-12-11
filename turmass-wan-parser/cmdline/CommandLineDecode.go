package cmdline

import (
	"encoding/base64"
	"encoding/hex"
	"fmt"
	"strings"
	"turmass-wan-parser/common"
)

// CommandLineDecode
type CommandLineDecode struct {
}

// Execute
func (cld *CommandLineDecode) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		if macByte, err := hex.DecodeString(cmdSplit[1]); err == nil {
			common.DecodeBytePrint(macByte)
		} else if macByte, err = base64.StdEncoding.DecodeString(cmdSplit[1]); err == nil {
			common.DecodeBytePrint(macByte)
		} else if macByte, err = base64.StdEncoding.DecodeString(strings.ReplaceAll(cmdSplit[1], "\\", "")); err == nil {
			common.DecodeBytePrint(macByte)
		} else {
			fmt.Println("data error")
		}
	} else {
		fmt.Println("Please enter data")
	}
}
