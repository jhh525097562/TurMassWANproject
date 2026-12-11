package cmdline

import (
	"encoding/base64"
	"fmt"
	"strings"
	"turmass-wan-parser/common"
)

// CommandLineDecodeBase
type CommandLineDecodeBase struct {
}

// Execute
func (cldb *CommandLineDecodeBase) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		if macByte, baseErr := base64.StdEncoding.DecodeString(cmdSplit[1]); baseErr == nil {
			common.DecodeBytePrint(macByte)
		} else if macByte, baseErr = base64.StdEncoding.DecodeString(strings.ReplaceAll(cmdSplit[1], "\\", "")); baseErr == nil {
			common.DecodeBytePrint(macByte)
		} else {
			fmt.Printf("base64解码失败(%s)\n", baseErr.Error())
		}
	} else {
		fmt.Println("Please enter base64 text")
	}
}
