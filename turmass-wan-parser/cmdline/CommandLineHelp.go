package cmdline

import (
	"fmt"
)

// CommandLineHelp
type CommandLineHelp struct {
}

// Execute
func (clh *CommandLineHelp) Execute(buf string) {
	fmt.Printf("The commands are:\n")
	fmt.Printf("decode\t\tdata\n")
}
