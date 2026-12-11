package main

import (
	cmdline "turmass-wan-parser/cmdline"
)

// main
func main() {
	cmd := &(cmdline.CommandLine{})
	cmd.CommandLineProc()
}
