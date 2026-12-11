package cmdline

import (
	"fmt"
	"os"
)

// CommandLineQuit
type CommandLineQuit struct {
}

// Execute
func (clq *CommandLineQuit) Execute(buf string) {
	fmt.Println("服务正常退出")
	os.Exit(1)
}
