package global

import "fmt"

const HEADER_LEN = uint16(15) // MHDR(3) + Addr(4) + FCtrl(1) + FCnt(1) + SendCtrl(1) + Fport(1) + PayLoadLen(2) + MIC(2)
const IDLE_TIME_SECOND_NUM_MAX = uint32(10)
const IDLE_TIME_FRAME_NUM_MAX = uint32(64)

var WanBcnLens = [8]uint32{69583, 36340, 19129, 10732, 6510, 6510, 6510, 6510}

func WanFrameLenCalculate(slots [][3]uint, slotCfg string, tddNum uint) (uint, error) {
	frameLen := uint32(0)
	packetLen := uint16(26)

	for _, slot := range slots {
		rate := uint16(5 + slot[0])
		if slot[0] == 7 {
			rate = 18
			packetLen = 40
		}

		frameLen += WanBcnLens[slot[0]]
		if slotCfg == "1011" {
			frameLen += WanByteLenCalculate((uint16(slot[1])+HEADER_LEN+packetLen-1)/packetLen*packetLen, rate, false) + 1024
			frameLen += WanByteLenCalculate((uint16(slot[2])+HEADER_LEN+packetLen-1)/packetLen*packetLen, rate, true) + 1024
			if rate == 7 {
				frameLen += 20000
			} else if rate == 8 {
				frameLen += 30000
			}
		} else if slotCfg == "1110" {
			frameLen += WanByteLenCalculate(packetLen*2, rate, false) + 1024
			frameLen += WanByteLenCalculate((uint16(slot[1])+HEADER_LEN+packetLen-1)/packetLen*packetLen, rate, true) + 1024
		} else if slotCfg == "1100" {
			frameLen += WanByteLenCalculate(packetLen*2, rate, true) + 1024
		} else if slotCfg == "1010" {
			frameLen += WanByteLenCalculate((uint16(slot[1])+HEADER_LEN+packetLen-1)/packetLen*packetLen, rate, true) + 1024
		} else if slotCfg == "1001" {
			frameLen += WanByteLenCalculate((uint16(slot[2])+HEADER_LEN+packetLen-1)/packetLen*packetLen, rate, true) + 1024
		} else if slotCfg == "1000" {

		} else {
			frameLen += WanByteLenCalculate(packetLen*2, rate, false) + 1024
			frameLen += WanByteLenCalculate((uint16(slot[1])+HEADER_LEN+packetLen-1)/packetLen*packetLen, rate, false) + 1024
			frameLen += WanByteLenCalculate((uint16(slot[2])+HEADER_LEN+packetLen-1)/packetLen*packetLen, rate, true) + 1024
		}
	}
	if frameLen*uint32(tddNum) > 10000000 {
		return 0, fmt.Errorf("帧长超限(%d微秒)", frameLen*uint32(tddNum))
	} else if gap, err := WanGapTimeCalculate(frameLen, uint32(tddNum)); err != nil {
		return 0, err
	} else {
		frameLen += gap

		return uint(frameLen), nil
	}
}

func WanByteLenCalculate(byteLen uint16, rate uint16, lastSlot bool) uint32 {
	var slot_len uint32
	pkt_block := uint32(byteLen / 26)
	if rate == 18 {
		pkt_block = uint32(byteLen / 40)
	}

	slot_len = pkt_block * wan_revisable_data_param[rate].txdata_agclen * 2 // 包体长度
	slot_len += wan_revisable_data_param[rate].txdata_agclen + wan_revisable_data_param[rate].data_hwdelay + wan_revisable_data_param[rate].data_swdelay
	if 5 == rate {
		slot_len += pkt_block*2 + 1
	}
	if lastSlot {
		if 5 == rate {
			slot_len += 65000 - 21492
		} else if 6 == rate {
			slot_len += 31500 - 19728
		} else if 7 == rate {
			slot_len += 14500 - 12000
		} else if 8 == rate {
			slot_len += 8000 - 5600
		} else if 9 == rate {
			slot_len += 4500 - 2800
		}
	}

	return slot_len
}

func WanGapTimeCalculate(frameLen, tddNum uint32) (uint32, error) {
	err := fmt.Errorf("帧长凑整失败")
	minGap := uint32(0)

	if tddNum == 0 {
		tddNum = 1
	}
	for secondNum := uint32(1); secondNum <= IDLE_TIME_SECOND_NUM_MAX; secondNum++ {
		totalTime := secondNum * 1000000
		for frameNum := uint32(1); frameNum <= IDLE_TIME_FRAME_NUM_MAX; frameNum++ {
			if (totalTime%frameNum == 0) && (frameNum%tddNum == 0) {
				period := totalTime / frameNum
				if period == frameLen {
					return 0, nil
				} else if period > frameLen {
					gap := period - frameLen
					if (0 == minGap) || (gap < minGap) {
						minGap = gap
					}
					err = nil
				}
			}
		}
	}

	return minGap, err
}

type wan_revisable_data_param_t struct {
	mode          uint8
	toscope       uint8  // sync模块纠时偏的范围
	len_freqcomp  uint8  // sync模块的频偏补偿次数
	txdata_agclen uint32 // 发送数据的AGC长度，单位(us)
	data_hwdelay  uint32 // 发送数据的硬件延时，单位(us)
	data_swdelay  uint32 // 发送数据的硬件延时，单位(us)
	data_intv     uint32 // 数据时隙的interval长度，单位(us)
	demod_dly     int32  // 从包块开始到解码之间的时间间隔，（agc+filter delay）
}

var wan_revisable_data_param = [25]wan_revisable_data_param_t{
	{mode: 0, toscope: 0, len_freqcomp: 5, txdata_agclen: 16384, data_hwdelay: 130000, data_swdelay: 0, data_intv: 1024, demod_dly: 4052},
	{mode: 1, toscope: 1, len_freqcomp: 4, txdata_agclen: 8192, data_hwdelay: 130000, data_swdelay: 0, data_intv: 1024, demod_dly: 3402},
	{mode: 2, toscope: 2, len_freqcomp: 4, txdata_agclen: 5120, data_hwdelay: 125070, data_swdelay: 0, data_intv: 1024, demod_dly: 1348},
	{mode: 3, toscope: 2, len_freqcomp: 5, txdata_agclen: 5120, data_hwdelay: 39290, data_swdelay: 0, data_intv: 1024, demod_dly: 1752},
	{mode: 4, toscope: 2, len_freqcomp: 6, txdata_agclen: 5120, data_hwdelay: 36324, data_swdelay: 0, data_intv: 1024, demod_dly: 2252},
	{mode: 5, toscope: 2, len_freqcomp: 6, txdata_agclen: 131071, data_hwdelay: 21492, data_swdelay: 0, data_intv: 1024, demod_dly: 1330},
	{mode: 6, toscope: 3, len_freqcomp: 5, txdata_agclen: 65536, data_hwdelay: 19728, data_swdelay: 0, data_intv: 1024, demod_dly: -336},
	{mode: 7, toscope: 3, len_freqcomp: 4, txdata_agclen: 32768, data_hwdelay: 12000, data_swdelay: 0, data_intv: 1024, demod_dly: -138},
	{mode: 8, toscope: 3, len_freqcomp: 3, txdata_agclen: 16384, data_hwdelay: 5600, data_swdelay: 0, data_intv: 1024, demod_dly: -66},
	{mode: 9, toscope: 3, len_freqcomp: 2, txdata_agclen: 8192, data_hwdelay: 2800, data_swdelay: 0, data_intv: 1024, demod_dly: -20},
	{mode: 10, toscope: 3, len_freqcomp: 1, txdata_agclen: 4096, data_hwdelay: 1400, data_swdelay: 0, data_intv: 1024, demod_dly: -42},
	{mode: 11, toscope: 3, len_freqcomp: 0, txdata_agclen: 2048, data_hwdelay: 800, data_swdelay: 0, data_intv: 1024, demod_dly: 0},
	{mode: 12, toscope: 2, len_freqcomp: 6, txdata_agclen: 5120, data_hwdelay: 25000, data_swdelay: 0, data_intv: 1024, demod_dly: 1152},
	{mode: 13, toscope: 3, len_freqcomp: 5, txdata_agclen: 3072, data_hwdelay: 20000, data_swdelay: 0, data_intv: 1024, demod_dly: -448},
	{mode: 14, toscope: 3, len_freqcomp: 4, txdata_agclen: 3072, data_hwdelay: 20000, data_swdelay: 0, data_intv: 1024, demod_dly: -1250},
	{mode: 15, toscope: 4, len_freqcomp: 3, txdata_agclen: 2560, data_hwdelay: 20000, data_swdelay: 0, data_intv: 1024, demod_dly: -1600},
	{mode: 16, toscope: 4, len_freqcomp: 2, txdata_agclen: 1536, data_hwdelay: 10000, data_swdelay: 0, data_intv: 1024, demod_dly: -600},
	{mode: 17, toscope: 4, len_freqcomp: 1, txdata_agclen: 1536, data_hwdelay: 4000, data_swdelay: 0, data_intv: 1024, demod_dly: -350},
	{mode: 18, toscope: 3, len_freqcomp: 0, txdata_agclen: 2048, data_hwdelay: 800, data_swdelay: 0, data_intv: 1024, demod_dly: 0},
	{mode: 19, toscope: 3, len_freqcomp: 5, txdata_agclen: 1536, data_hwdelay: 20000, data_swdelay: 0, data_intv: 1024, demod_dly: -648},
	{mode: 20, toscope: 3, len_freqcomp: 5, txdata_agclen: 3072, data_hwdelay: 20000, data_swdelay: 0, data_intv: 1024, demod_dly: -398},
	{mode: 21, toscope: 3, len_freqcomp: 5, txdata_agclen: 1536, data_hwdelay: 20000, data_swdelay: 0, data_intv: 1024, demod_dly: -498},
	{mode: 22, toscope: 3, len_freqcomp: 5, txdata_agclen: 3072, data_hwdelay: 20000, data_swdelay: 0, data_intv: 1024, demod_dly: -498},
	{mode: 23, toscope: 2, len_freqcomp: 5, txdata_agclen: 5120, data_hwdelay: 65000, data_swdelay: 0, data_intv: 1024, demod_dly: 1252},
	{mode: 24, toscope: 4, len_freqcomp: 0, txdata_agclen: 512, data_hwdelay: 1200, data_swdelay: 0, data_intv: 1024, demod_dly: 0},
}
