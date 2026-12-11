package cmdline

import (
	"bytes"
	"encoding/hex"
	"fmt"
	"strconv"
	"strings"
	"turmass-wan-ns-exchange/internal/package/excproc"
	"turmass-wan-ns-exchange/internal/package/gwproc"
)

var frameCnt uint8 = 0

// CommandLineWanUplink
type CommandLineWanUplink struct {
	gwProcMgr gwproc.GatewayProcessManageIntf
}

// Execute
func (clwu *CommandLineWanUplink) Execute(buf string) {
	cmdSplit := strings.Split(buf, " ")
	if len(cmdSplit) > 5 {
		if nwkId, nwkIdErr := strconv.ParseUint(cmdSplit[1], 16, 64); nwkIdErr == nil {
			if nwkAddr, nwkAddrErr := strconv.ParseUint(cmdSplit[2], 16, 64); nwkAddrErr == nil {
				if rateIdx, rateIdxErr := strconv.Atoi(cmdSplit[4]); rateIdxErr == nil {
					if dataByte, dataByteErr := hex.DecodeString(cmdSplit[5]); dataByteErr == nil {
						frameCnt++
						macPayload := bytes.Buffer{}
						frameHeader := excproc.WanDataFrameHeader{
							FrameCtrl: excproc.WanFrameCtrl{Rfu: 0, SubPktFlag: 0, RetransFlag: 0, FOptsNum: 0, Ack: 0},
							FrameCnt:  frameCnt,
							SubPkt:    excproc.SubPkt{Num: 1, Idx: 1},
							Retrans:   excproc.Retrans{Num: 1, Idx: 0},
							SendCtrl:  excproc.SendCtrl{Ack: 0, TxPowerIdx: 0x0F},
						}
						if len(cmdSplit) > 8 {
							frameCnt, _ := strconv.Atoi(cmdSplit[6])
							frameHeader.FrameCnt = uint8(frameCnt)
							subPktNum, _ := strconv.Atoi(cmdSplit[7])
							frameHeader.SubPkt.Num = uint8(subPktNum)
							subPktIdx, _ := strconv.Atoi(cmdSplit[8])
							frameHeader.SubPkt.Idx = uint8(subPktIdx)
						}
						macPayload.WriteByte(byte(nwkId & 0xFF))
						macPayload.WriteByte(byte(nwkAddr & 0xFF))         // 低字节
						macPayload.WriteByte(byte((nwkAddr >> 8) & 0xFF))  // 中字节
						macPayload.WriteByte(byte((nwkAddr >> 16) & 0xFF)) // 高字节
						if frameHeader.SubPkt.Num > 1 {
							frameHeader.FrameCtrl.SubPktFlag = 1
							macPayload.WriteByte(frameHeader.FrameCtrl.ToByte())
							macPayload.WriteByte(frameHeader.FrameCnt)
							macPayload.WriteByte(frameHeader.SubPkt.ToByte())
							macPayload.WriteByte(frameHeader.SendCtrl.ToByte())
							if frameHeader.SubPkt.Idx == 1 {
								macPayload.WriteByte(0)
								if len(cmdSplit) > 9 {
									payloadLen, _ := strconv.Atoi(cmdSplit[9])
									macPayload.WriteByte(uint8(payloadLen))
								} else {
									macPayload.WriteByte(uint8(len(dataByte)))
								}
								macPayload.WriteByte(0)
							}
						} else {
							macPayload.WriteByte(frameHeader.FrameCtrl.ToByte())
							macPayload.WriteByte(frameHeader.FrameCnt)
							macPayload.WriteByte(frameHeader.SendCtrl.ToByte())
							macPayload.WriteByte(0)
							macPayload.WriteByte(uint8(len(dataByte)))
							macPayload.WriteByte(0)
						}
						macPayload.Write(dataByte[:])
						clwu.gwProcMgr.TestWanUplink(cmdSplit[3], true, macPayload.Bytes(), uint8(rateIdx))
					} else {
						fmt.Println("data error")
					}
				} else {
					fmt.Println("rateIdx error")
				}
			} else {
				fmt.Println("nwkAddr error")
			}
		} else {
			fmt.Println("nwkId error")
		}
	} else {
		fmt.Println("please input nwkId, nwkAddr, gwId, rateIdx and data")
	}
}
