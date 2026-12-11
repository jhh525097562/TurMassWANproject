package cmdline

import (
	"bufio"
	"fmt"
	"os"
)

// CommandLine
type CommandLine struct {
	cmdLineMap map[string]CommandLineIntf
}

// CommandLineProc
func (cl *CommandLine) CommandLineProc() {
	cl.cmdLineMap = make(map[string]CommandLineIntf)
	cl.cmdLineMap["exit"] = &CommandLineExit{}
	cl.cmdLineMap["quit"] = &CommandLineQuit{}
	cl.cmdLineMap["help"] = &CommandLineHelp{}
	cl.cmdLineMap["decodebase"] = &CommandLineDecodeBase{}
	cl.cmdLineMap["decodedata"] = &CommandLineDecodeData{}
	cl.cmdLineMap["decode"] = &CommandLineDecode{}
	cl.cmdLineMap["d"] = &CommandLineDecode{}

	cl.cmdLineProcThreadFunc()
}

// cmdLineProcThreadFunc
func (cl *CommandLine) cmdLineProcThreadFunc() {
	foundFlag := false
	for {
		reader := bufio.NewReader(os.Stdin)
		input, _, _ := reader.ReadLine()
		inputStr := string(input)
		inputLen := len(inputStr)
		for key, value := range cl.cmdLineMap {
			if inputStr == key {
				value.Execute(inputStr)
				foundFlag = true
				break
			} else if inputStr == "" {
				foundFlag = true
				break
			} else if keyLen := len(key); inputLen > keyLen && string([]byte(inputStr)[:keyLen]) == key && []byte(inputStr)[keyLen] == ' ' {
				value.Execute(inputStr)
				foundFlag = true
				break
			}
		}

		if !foundFlag {
			fmt.Println("Command Error")
		}

		foundFlag = false
	}
}
