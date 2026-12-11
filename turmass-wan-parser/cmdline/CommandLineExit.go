package cmdline

import (
	"fmt"
	"os"
)

// CommandLineExit
type CommandLineExit struct {
}

// Execute
func (cle *CommandLineExit) Execute(buf string) {
	fmt.Println("服务正常退出")
	os.Exit(1)
}
