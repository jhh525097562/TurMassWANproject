package cmdline

import (
	"fmt"
	"strings"
	"turmass-wan-ns-exchange/internal/package/gwproc"
)

// CommandLineScan
type CommandLineScan struct {
	gwProcMgr gwproc.GatewayProcessManageIntf
}

// Execute
func (cls *CommandLineScan) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 1 {
		cls.gwProcMgr.TestScanResult(cmdSplit[1], `{"scan_result":{"request_id":"`+cmdSplit[1]+`-001","state":"completed","start_freq_hz":470000000,"end_freq_hz":510000000,"mode":"500k","point_count":81,"antenna_count":8,"points":[{"freq_hz":470000000,"noise_dbm":[-120,-121,-122,-123,-124,-125,-126,-127]}]}}`)
	} else {
		fmt.Println("please input gwId")
	}
}
