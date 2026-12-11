package cmdline

import (
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/excproc"
)

// CommandLineDecodeBase
type CommandLineDecodeBase struct {
}

// Execute
func (cldb *CommandLineDecodeBase) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		excproc.DecodeBase64Print(cmdSplit[1])
	} else {
		fmt.Println("Please enter base64 text")
	}
}
