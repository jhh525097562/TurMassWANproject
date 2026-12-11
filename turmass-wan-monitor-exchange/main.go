package main

import (
	"bytes"
	"os"
	"os/exec"
	"strconv"
	"strings"
	"time"
)

// LicenseInfo 存储授权信息
type LicenseInfo struct {
	IsValid        bool
	ExpirationDate string
	RemainingDays  int64
}

// main
func main() {
	var index int
	psStdoutSplit, psStdoutSplitLen := psCmd()

	for index = 0; index < psStdoutSplitLen; index++ {
		if strings.Index(psStdoutSplit[index], "turmass-wan-monitor-exchange") >= 0 {
			monitorCmdSplit := strings.Split(psStdoutSplit[index], " ")
			for _, monitorCmdItem := range monitorCmdSplit {
				if monitorCmdPid, _ := strconv.Atoi(monitorCmdItem); monitorCmdPid > 0 {
					if monitorCmdPid != os.Getpid() {
						killCmd := exec.Command("kill", "-9", monitorCmdItem)
						killCmd.Run()
					}
					break
				}
			}
		}
	}

	for index = 0; index < psStdoutSplitLen; index++ {
		if strings.Index(psStdoutSplit[index], "turmass-wan-ns-exchange") >= 0 {
			monitorCmdSplit := strings.Split(psStdoutSplit[index], " ")
			for _, monitorCmdItem := range monitorCmdSplit {
				if monitorCmdPid, _ := strconv.Atoi(monitorCmdItem); monitorCmdPid > 0 {
					if monitorCmdPid != os.Getpid() {
						killCmd := exec.Command("kill", "-9", monitorCmdItem)
						killCmd.Run()
					}
					break
				}
			}
		}
	}

	for {
		psStdoutSplit, psStdoutSplitLen = psCmd()

		for index = 0; index < psStdoutSplitLen; index++ {
			if strings.Index(psStdoutSplit[index], "turmass-wan-ns-exchange") >= 0 {
				break
			}
		}

		if index == psStdoutSplitLen {
			nsCmd := exec.Command("./turmass-wan-ns-exchange")
			nsCmd.Dir = "./turmass-wan-ns-exchange/cmd/turmass-wan-ns-exchange"
			nsCmd.Stdout = os.Stdout
			nsCmd.Stderr = os.Stderr
			nsCmd.Run()
		}

		time.Sleep(time.Second)
	}
}

// psCmd
func psCmd() ([]string, int) {
	var stdout bytes.Buffer
	cmd := exec.Command("ps", "-ef")
	cmd.Stdout = &stdout
	cmd.Run()

	stdoutSplit := strings.Split(stdout.String(), "\n")
	stdoutSplitLen := len(stdoutSplit)

	return stdoutSplit, stdoutSplitLen
}
