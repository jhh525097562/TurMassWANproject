package cmdline

import (
	"fmt"
)

// CommandLineHelp
type CommandLineHelp struct {
}

// Execute
func (clh *CommandLineHelp) Execute(buf string) {
	fmt.Printf("The commands are:\n\n")
	fmt.Printf("showconfig\t\t\n")
	fmt.Printf("showtml\t\n")
	fmt.Printf("showgw\t\t\n")
}
