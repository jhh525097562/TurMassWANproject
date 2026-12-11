package gateway

import (
	"errors"
	"fmt"
	"strconv"
	"strings"

	"github.com/flipped-aurora/gin-vue-admin/server/common"
	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway/request"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/system"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal"
	"github.com/flipped-aurora/gin-vue-admin/server/utils"
	"github.com/xuri/excelize/v2"
)

type GatewayService struct {
}

func (gs *GatewayService) AddGateway(gw gateway.Gateway) error {
	var err error = nil
	gw.GwId = strings.ToUpper(gw.GwId)

	if err = global.GVA_DB.Create(&gw).Error; (err != nil) && strings.HasPrefix(err.Error(), "Error 1062: Duplicate entry") {
		var gws []gateway.Gateway
		if global.GVA_DB.Where("gw_id = ?", gw.GwId).Find(&gws); len(gws) > 0 {
			var user system.SysUser
			if global.GVA_DB.Where("id = ?", gws[0].UserId).First(&user).Error == nil {
				err = fmt.Errorf("网关ID冲突(%s已被用户%s添加)", gw.GwId, user.Username)
			} else {
				err = fmt.Errorf("网关ID冲突(%s)", gw.GwId)
			}
		} else {
			err = fmt.Errorf("网关ID冲突(%s)", gw.GwId)
		}
	} else if err == nil {
		slotUseInfo := gateway.GatewaySlotUseInfo{gw.GwId, gw.DevType, "", "", "", "", 0, "", "", "", gw.UserId}
		if err = global.GVA_DB.Create(&slotUseInfo).Error; err == nil {
			data := fmt.Sprintf("{\"req_opt\":\"add_gateway\",\"gw_ids\":[\"%s\"]}", gw.GwId)
			common.ExcDownlink.Process([]byte(data))
		}
	}

	return err
}

func (gs *GatewayService) DeleteGateway(gwIds []string) error {
	var err error = nil

	if err = global.GVA_DB.Delete(&[]gateway.Gateway{}, "gw_id in ?", gwIds).Error; err == nil {
		if err = global.GVA_DB.Delete(&[]gateway.GatewaySlotUseInfo{}, "gw_id in ?", gwIds).Error; err == nil {
			gwIdsLen := len(gwIds)
			data := "{\"req_opt\":\"delete_gateway\",\"gw_ids\":["
			for i := 0; i < gwIdsLen; i++ {
				if i < (gwIdsLen - 1) {
					data += fmt.Sprintf("\"%s\",", gwIds[i])
				} else {
					data += fmt.Sprintf("\"%s\"]}", gwIds[i])
				}
			}
			common.ExcDownlink.Process([]byte(data))

			devEuis := ""
			var tmljoinInfos []terminal.TerminalJoinInfo
			global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("gw_id in ?", gwIds).Find(&tmljoinInfos)
			for _, tmljoinInfo := range tmljoinInfos {
				tmljoinInfo.DownLen = 0
				global.GVA_DB.Save(&tmljoinInfo)
				devEuis += "\"" + tmljoinInfo.DevEui + "\","
			}
			if len(devEuis) > 0 {
				data := fmt.Sprintf("{\"req_opt\":\"update_terminal\",\"dev_euis\":[%s]}", devEuis[:len(devEuis)-1])
				common.ExcDownlink.Process([]byte(data))
			}
		}
	}

	return err
}

func (gs *GatewayService) UpdateGateway(newGw gateway.Gateway) error {
	var err error = nil
	newGw.GwId = strings.ToUpper(newGw.GwId)

	if err = global.GVA_DB.Save(&newGw).Error; err == nil {
		data := fmt.Sprintf("{\"req_opt\":\"update_gateway\",\"gw_ids\":[\"%s\"]}", newGw.GwId)
		common.ExcDownlink.Process([]byte(data))
	}

	return err
}

func (gs *GatewayService) GetGateway(gwId string) (gateway.Gateway, error) {
	var err error = nil
	var gw gateway.Gateway

	err = global.GVA_DB.Where("gw_id = ?", gwId).First(&gw).Error

	return gw, err
}

func (gs *GatewayService) ListGateway(listGwReq request.ListGatewayRequest) (list interface{}, total int64, err error) {
	limit := listGwReq.PageInfo.PageSize
	offset := listGwReq.PageInfo.PageSize * (listGwReq.PageInfo.Page - 1)
	gwDb := global.GVA_DB.Model(&gateway.Gateway{}).Where("user_id = ?", listGwReq.UserId).Where("dev_type = ?", listGwReq.DevType)
	var gws []gateway.Gateway
	var gwList []response.ListGatewayResponse

	if listGwReq.GwId != "" {
		gwDb = gwDb.Where("gw_id LIKE ?", "%"+listGwReq.GwId+"%")
	}

	if listGwReq.Description != "" {
		gwDb = gwDb.Where("description LIKE ?", "%"+listGwReq.Description+"%")
	}

	err = gwDb.Count(&total).Error

	if err != nil {
		return gwList, total, err
	} else {
		gwDb = gwDb.Limit(limit).Offset(offset)
		if listGwReq.OrderKey != "" {
			var OrderStr string
			orderMap := make(map[string]bool, 11)
			orderMap["gw_id"] = true
			orderMap["dev_mode"] = true
			orderMap["bcn_freq"] = true
			orderMap["chan0_freq"] = true
			orderMap["related_id"] = true
			orderMap["freq_major"] = true
			orderMap["freq_minor"] = true
			orderMap["nwk_num"] = true
			orderMap["tdd_num"] = true
			orderMap["rate_num"] = true
			orderMap["description"] = true
			if orderMap[listGwReq.OrderKey] {
				if listGwReq.Desc {
					OrderStr = listGwReq.OrderKey + " desc"
				} else {
					OrderStr = listGwReq.OrderKey
				}
			} else { // didn't matched any order key in `orderMap`
				err = fmt.Errorf("非法的排序字段: %v", listGwReq.OrderKey)
				return gwList, total, err
			}

			err = gwDb.Order(OrderStr).Find(&gws).Error
		} else {
			err = gwDb.Order("gw_id").Find(&gws).Error
		}
	}
	for _, gw := range gws {
		var listGwRsp response.ListGatewayResponse
		var slotUseInfo gateway.GatewaySlotUseInfo
		global.GVA_DB.Model(&gateway.GatewaySlotUseInfo{}).Where("gw_id = ?", gw.GwId).First(&slotUseInfo)
		listGwRsp.GwId = gw.GwId
		listGwRsp.FreqMajor = fmt.Sprintf("%d", gw.FreqMajor)
		listGwRsp.FreqMinor = fmt.Sprintf("%d", gw.FreqMinor)
		listGwRsp.NwkNum = fmt.Sprintf("%d", gw.NwkNum)
		listGwRsp.TddNum = fmt.Sprintf("%d", gw.TddNum)
		if gw.SlotCfg == "1011" {
			listGwRsp.SlotCfg = "BCN+UP+DOWN"
		} else if gw.SlotCfg == "1110" {
			listGwRsp.SlotCfg = "BCN+BRD+UP"
		} else if gw.SlotCfg == "1100" {
			listGwRsp.SlotCfg = "BCN+BRD"
		} else if gw.SlotCfg == "1010" {
			listGwRsp.SlotCfg = "BCN+UP"
		} else if gw.SlotCfg == "1001" {
			listGwRsp.SlotCfg = "BCN+DOWN"
		} else if gw.SlotCfg == "1000" {
			listGwRsp.SlotCfg = "BCN"
		} else {
			listGwRsp.SlotCfg = "BCN+BRD+UP+DOWN"
		}
		listGwRsp.RateNum = fmt.Sprintf("%d", gw.RateNum)
		if gw.RateMode1 < 7 {
			listGwRsp.RateCfgs = []response.RateCfgList{{fmt.Sprintf("速率模式%d", gw.RateMode1+5), fmt.Sprintf("%d", gw.UplinkLen1), fmt.Sprintf("%d", gw.DownlinkLen1)}}
			listGwRsp.RateCfgDesc = fmt.Sprintf("速率模式%d/上行%d/下行%d", gw.RateMode1+5, gw.UplinkLen1, gw.DownlinkLen1)
		} else {
			listGwRsp.RateCfgs = []response.RateCfgList{{"速率模式18", fmt.Sprintf("%d", gw.UplinkLen1), fmt.Sprintf("%d", gw.DownlinkLen1)}}
			listGwRsp.RateCfgDesc = fmt.Sprintf("速率模式18/上行%d/下行%d", gw.UplinkLen1, gw.DownlinkLen1)
		}
		if gw.RateNum > 1 {
			if gw.RateMode2 < 7 {
				listGwRsp.RateCfgs = append(listGwRsp.RateCfgs, response.RateCfgList{fmt.Sprintf("速率模式%d", gw.RateMode2+5), fmt.Sprintf("%d", gw.UplinkLen2), fmt.Sprintf("%d", gw.DownlinkLen2)})
				listGwRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式%d/上行%d/下行%d", gw.RateMode2+5, gw.UplinkLen2, gw.DownlinkLen2)
			} else {
				listGwRsp.RateCfgs = append(listGwRsp.RateCfgs, response.RateCfgList{"速率模式18", fmt.Sprintf("%d", gw.UplinkLen2), fmt.Sprintf("%d", gw.DownlinkLen2)})
				listGwRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式18/上行%d/下行%d", gw.UplinkLen2, gw.DownlinkLen2)
			}
		}
		if gw.RateNum > 2 {
			if gw.RateMode3 < 7 {
				listGwRsp.RateCfgs = append(listGwRsp.RateCfgs, response.RateCfgList{fmt.Sprintf("速率模式%d", gw.RateMode3+5), fmt.Sprintf("%d", gw.UplinkLen3), fmt.Sprintf("%d", gw.DownlinkLen3)})
				listGwRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式%d/上行%d/下行%d", gw.RateMode3+5, gw.UplinkLen3, gw.DownlinkLen3)
			} else {
				listGwRsp.RateCfgs = append(listGwRsp.RateCfgs, response.RateCfgList{"速率模式18", fmt.Sprintf("%d", gw.UplinkLen3), fmt.Sprintf("%d", gw.DownlinkLen3)})
				listGwRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式18/上行%d/下行%d", gw.UplinkLen3, gw.DownlinkLen3)
			}
		}
		if gw.RateNum > 3 {
			if gw.RateMode4 < 7 {
				listGwRsp.RateCfgs = append(listGwRsp.RateCfgs, response.RateCfgList{fmt.Sprintf("速率模式%d", gw.RateMode4+5), fmt.Sprintf("%d", gw.UplinkLen4), fmt.Sprintf("%d", gw.DownlinkLen4)})
				listGwRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式%d/上行%d/下行%d", gw.RateMode4+5, gw.UplinkLen4, gw.DownlinkLen4)
			} else {
				listGwRsp.RateCfgs = append(listGwRsp.RateCfgs, response.RateCfgList{"速率模式18", fmt.Sprintf("%d", gw.UplinkLen4), fmt.Sprintf("%d", gw.DownlinkLen4)})
				listGwRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式18/上行%d/下行%d", gw.UplinkLen4, gw.DownlinkLen4)
			}
		}
		listGwRsp.TestMode = fmt.Sprintf("%d", slotUseInfo.TestMode)
		listGwRsp.AliveTime = slotUseInfo.AliveTime
		listGwRsp.AliveDetail = slotUseInfo.AliveDetail + "<br/>" + slotUseInfo.ScanResult
		listGwRsp.FrameLen = fmt.Sprintf("%d.%03d", gw.FrameLen*gw.TddNum/1000, gw.FrameLen*gw.TddNum%1000)
		listGwRsp.Description = gw.Description
		listGwRsp.UserId = gw.UserId

		gwList = append(gwList, listGwRsp)
	}

	return gwList, total, err
}

func (gs *GatewayService) DownlinkGateway(downGwReq request.DownlinkGatewayRequest) error {
	if len(downGwReq.TestMode) > 0 {
		var data string
		if downGwReq.TestMode != "0" {
			if ((downGwReq.TestMode == "1") && (common.TestCnt%2 == 0)) || ((downGwReq.TestMode == "2") && (common.TestCnt%2 == 1)) {
				common.TestCnt++
			}
			data = fmt.Sprintf("{\"req_opt\":\"test_gateway\",\"test_parm\":{\"gw_ids\":[\"%s\"],\"test_mode\":%s,\"test_cnt\":%d}}", downGwReq.GwId, downGwReq.TestMode, common.TestCnt)
			common.TestCnt++
		} else {
			data = fmt.Sprintf("{\"req_opt\":\"test_gateway\",\"test_parm\":{\"gw_ids\":[\"%s\"],\"test_mode\":%s}}", downGwReq.GwId, downGwReq.TestMode)
		}
		common.ExcDownlink.Process([]byte(data))
	} else if len(downGwReq.ScanMode) > 0 {
		data := fmt.Sprintf("{\"req_opt\":\"scan_gateway\",\"scan_parm\":{\"gw_ids\":[\"%s\"],\"scan_mode\":%s,\"scan_cnt\":%d,\"start_freq\":%d,\"end_freq\":%d}}", downGwReq.GwId, downGwReq.ScanMode, common.ScanCnt, downGwReq.StartFreq, downGwReq.EndFreq)
		common.ExcDownlink.Process([]byte(data))
		common.ScanCnt++
	} else if downGwReq.Disassociation == 0 {
		data := fmt.Sprintf("{\"req_opt\":\"push_broadcast\",\"broadcast_data_parm\":{\"gw_ids\":[\"%s\"],\"port\":%d,\"data\":\"%s\"}}", downGwReq.GwId, downGwReq.Port, downGwReq.Data)
		common.ExcDownlink.Process([]byte(data))
	}

	return nil
}

func (gs *GatewayService) ConfigGateway(cfgGwReq request.ConfigGatewayRequest) error {
	data := fmt.Sprintf("{\"req_opt\":\"config_gateway\",\"gw_ids\":[\"%s\"]}", cfgGwReq.GwId)
	common.ExcDownlink.Process([]byte(data))

	return nil
}

func (gs *GatewayService) ParseExcel2InfoListWan(userId uint, fileName string) ([]gateway.Gateway, error) {
	skipHeader := true
	fixedHeader := []string{"网关ID", "信道主号", "信道次号", "时隙结构", "TDD个数", "速率个数", "1号速率模式", "1号上行长度",
		"1号下行长度", "2号速率模式", "2号上行长度", "2号下行长度", "3号速率模式", "3号上行长度", "3号下行长度", "4号速率模式",
		"4号上行长度", "4号下行长度", "网关描述"}
	fixedHeaderLen := len(fixedHeader)
	file, err := excelize.OpenFile(fileName)
	if err != nil {
		return nil, err
	}

	gws := make([]gateway.Gateway, 0)
	rows, err := file.Rows("Sheet1")
	if err != nil {
		return nil, err
	}
	for rows.Next() {
		row, err := rows.Columns()
		if err != nil {
			return nil, err
		}
		if skipHeader {
			if global.CompareStrSlice(row, fixedHeader) {
				fixedHeaderLen = len(fixedHeader)
				skipHeader = false
				continue
			} else {
				return nil, errors.New("Excel格式错误")
			}
		}
		rowLen := len(row)
		if rowLen == 0 {
			break
		} else if rowLen < fixedHeaderLen {
			for addIndex := 0; addIndex < fixedHeaderLen-rowLen; addIndex++ {
				row = append(row, "")
			}
		}
		gw := gateway.Gateway{
			GwId:        row[0],
			DevType:     1,
			NwkNum:      1,
			Description: row[18],
		}
		freqMajor, _ := strconv.Atoi(row[1])
		gw.FreqMajor = uint(freqMajor)
		freqMinor, _ := strconv.Atoi(row[2])
		gw.FreqMinor = uint(freqMinor)
		if (row[3] == "BCN+UP+DOWN") || (row[3] == "2") {
			gw.SlotCfg = "1011"
		} else if (row[3] == "BCN+BRD+UP") || (row[3] == "3") {
			gw.SlotCfg = "1110"
		} else if (row[3] == "BCN+BRD") || (row[3] == "4") {
			gw.SlotCfg = "1100"
		} else if (row[3] == "BCN+UP") || (row[3] == "5") {
			gw.SlotCfg = "1010"
		} else if (row[3] == "BCN+DOWN") || (row[3] == "6") {
			gw.SlotCfg = "1001"
		} else if (row[3] == "BCN") || (row[3] == "7") {
			gw.SlotCfg = "1000"
		} else {
			gw.SlotCfg = "1111"
		}
		tddNum, _ := strconv.Atoi(row[4])
		gw.TddNum = uint(tddNum)
		rateNum, _ := strconv.Atoi(row[5])
		gw.RateNum = uint(rateNum)
		if strings.HasPrefix(row[6], "速率模式5") || (row[6] == "0") {
			gw.RateMode1 = 0
		} else if strings.HasPrefix(row[6], "速率模式6") || (row[6] == "1") {
			gw.RateMode1 = 1
		} else if strings.HasPrefix(row[6], "速率模式7") || (row[6] == "2") {
			gw.RateMode1 = 2
		} else if strings.HasPrefix(row[6], "速率模式8") || (row[6] == "3") {
			gw.RateMode1 = 3
		} else if strings.HasPrefix(row[6], "速率模式9") || (row[6] == "4") {
			gw.RateMode1 = 4
		} else if strings.HasPrefix(row[6], "速率模式10") || (row[6] == "5") {
			gw.RateMode1 = 5
		} else if strings.HasPrefix(row[6], "速率模式11") || (row[6] == "6") {
			gw.RateMode1 = 6
		} else {
			gw.RateMode1 = 7
		}
		uplinkLen1, _ := strconv.Atoi(row[7])
		gw.UplinkLen1 = uint(uplinkLen1)
		downlinkLen1, _ := strconv.Atoi(row[8])
		gw.DownlinkLen1 = uint(downlinkLen1)
		if strings.HasPrefix(row[9], "速率模式5") || (row[9] == "0") {
			gw.RateMode2 = 0
		} else if strings.HasPrefix(row[9], "速率模式6") || (row[9] == "1") {
			gw.RateMode2 = 1
		} else if strings.HasPrefix(row[9], "速率模式7") || (row[9] == "2") {
			gw.RateMode2 = 2
		} else if strings.HasPrefix(row[9], "速率模式8") || (row[9] == "3") {
			gw.RateMode2 = 3
		} else if strings.HasPrefix(row[9], "速率模式9") || (row[9] == "4") {
			gw.RateMode2 = 4
		} else if strings.HasPrefix(row[9], "速率模式10") || (row[9] == "5") {
			gw.RateMode2 = 5
		} else if strings.HasPrefix(row[9], "速率模式11") || (row[9] == "6") {
			gw.RateMode2 = 6
		} else {
			gw.RateMode2 = 7
		}
		uplinkLen2, _ := strconv.Atoi(row[10])
		gw.UplinkLen2 = uint(uplinkLen2)
		downlinkLen2, _ := strconv.Atoi(row[11])
		gw.DownlinkLen2 = uint(downlinkLen2)
		if strings.HasPrefix(row[12], "速率模式5") || (row[12] == "0") {
			gw.RateMode3 = 0
		} else if strings.HasPrefix(row[12], "速率模式6") || (row[12] == "1") {
			gw.RateMode3 = 1
		} else if strings.HasPrefix(row[12], "速率模式7") || (row[12] == "2") {
			gw.RateMode3 = 2
		} else if strings.HasPrefix(row[12], "速率模式8") || (row[12] == "3") {
			gw.RateMode3 = 3
		} else if strings.HasPrefix(row[12], "速率模式9") || (row[12] == "4") {
			gw.RateMode3 = 4
		} else if strings.HasPrefix(row[12], "速率模式10") || (row[12] == "5") {
			gw.RateMode3 = 5
		} else if strings.HasPrefix(row[12], "速率模式11") || (row[12] == "6") {
			gw.RateMode3 = 6
		} else {
			gw.RateMode3 = 7
		}
		uplinkLen3, _ := strconv.Atoi(row[13])
		gw.UplinkLen3 = uint(uplinkLen3)
		downlinkLen3, _ := strconv.Atoi(row[14])
		gw.DownlinkLen3 = uint(downlinkLen3)
		if strings.HasPrefix(row[15], "速率模式5") || (row[15] == "0") {
			gw.RateMode4 = 0
		} else if strings.HasPrefix(row[15], "速率模式6") || (row[15] == "1") {
			gw.RateMode4 = 1
		} else if strings.HasPrefix(row[15], "速率模式7") || (row[15] == "2") {
			gw.RateMode4 = 2
		} else if strings.HasPrefix(row[15], "速率模式8") || (row[15] == "3") {
			gw.RateMode4 = 3
		} else if strings.HasPrefix(row[15], "速率模式9") || (row[15] == "4") {
			gw.RateMode4 = 4
		} else if strings.HasPrefix(row[15], "速率模式10") || (row[15] == "5") {
			gw.RateMode4 = 5
		} else if strings.HasPrefix(row[15], "速率模式11") || (row[15] == "6") {
			gw.RateMode4 = 6
		} else {
			gw.RateMode4 = 7
		}
		uplinkLen4, _ := strconv.Atoi(row[16])
		gw.UplinkLen4 = uint(uplinkLen4)
		downlinkLen4, _ := strconv.Atoi(row[17])
		gw.DownlinkLen4 = uint(downlinkLen4)
		gws = append(gws, gw)
	}

	return gws, nil
}

func (gs *GatewayService) ParseInfoList2Excel(devType string, infoList []response.ListGatewayResponse, filePath string) error {
	excel := excelize.NewFile()
	excel.SetSheetRow("Sheet1", "A1", &[]string{"网关ID", "信道主号", "信道次号", "时隙结构", "TDD个数", "速率个数", "1号速率模式",
		"1号上行长度", "1号下行长度", "2号速率模式", "2号上行长度", "2号下行长度", "3号速率模式", "3号上行长度", "3号下行长度", "4号速率模式",
		"4号上行长度", "4号下行长度", "网关描述"})

	freqMajor := excelize.NewDataValidation(true)
	freqMajor.SetSqref("B2:B1000")
	freqMajor.SetDropList([]string{"1", "2", "3", "4", "5", "6", "7", "8", "9", "10"})
	excel.AddDataValidation("Sheet1", freqMajor)

	freqMinor := excelize.NewDataValidation(true)
	freqMinor.SetSqref("C2:C1000")
	freqMinor.SetDropList([]string{"1", "2", "3", "4", "5", "6", "7", "8"})
	excel.AddDataValidation("Sheet1", freqMinor)

	slotCfg := excelize.NewDataValidation(true)
	slotCfg.SetSqref("D2:D1000")
	slotCfg.SetDropList([]string{"BCN+BRD+UP+DOWN", "BCN+UP+DOWN", "BCN+BRD+UP", "BCN+BRD", "BCN+UP", "BCN+DOWN", "BCN"})
	excel.AddDataValidation("Sheet1", slotCfg)

	tddNum := excelize.NewDataValidation(true)
	tddNum.SetSqref("E2:E1000")
	tddNum.SetDropList([]string{"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16",
		"17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35",
		"36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "54",
		"55", "56", "57", "58", "59", "60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "70", "71", "72", "73",
		"74", "75", "76", "77", "78", "79", "80", "81", "82", "83", "84", "85"})
	excel.AddDataValidation("Sheet1", tddNum)

	rateNum := excelize.NewDataValidation(true)
	rateNum.SetSqref("F2:F1000")
	rateNum.SetDropList([]string{"1", "2", "3", "4"})
	excel.AddDataValidation("Sheet1", rateNum)

	rateMode1 := excelize.NewDataValidation(true)
	rateMode1.SetSqref("G2:G1000")
	rateMode1.SetDropList([]string{"速率模式5", "速率模式6", "速率模式7", "速率模式8", "速率模式9", "速率模式10", "速率模式11", "速率模式18"})
	excel.AddDataValidation("Sheet1", rateMode1)

	rateMode2 := excelize.NewDataValidation(true)
	rateMode2.SetSqref("J2:J1000")
	rateMode2.SetDropList([]string{"速率模式5", "速率模式6", "速率模式7", "速率模式8", "速率模式9", "速率模式10", "速率模式11", "速率模式18"})
	excel.AddDataValidation("Sheet1", rateMode2)

	rateMode3 := excelize.NewDataValidation(true)
	rateMode3.SetSqref("M2:M1000")
	rateMode3.SetDropList([]string{"速率模式5", "速率模式6", "速率模式7", "速率模式8", "速率模式9", "速率模式10", "速率模式11", "速率模式18"})
	excel.AddDataValidation("Sheet1", rateMode3)

	rateMode4 := excelize.NewDataValidation(true)
	rateMode4.SetSqref("P2:P1000")
	rateMode4.SetDropList([]string{"速率模式5", "速率模式6", "速率模式7", "速率模式8", "速率模式9", "速率模式10", "速率模式11", "速率模式18"})
	excel.AddDataValidation("Sheet1", rateMode4)

	for i, gw := range infoList {
		axis := fmt.Sprintf("A%d", i+2)
		var rateMode1, uplinkLen1, downlinkLen1, rateMode2, uplinkLen2, downlinkLen2, rateMode3, uplinkLen3, downlinkLen3,
			rateMode4, uplinkLen4, downlinkLen4 string
		rateNum, _ := strconv.Atoi(gw.RateNum)

		rateMode1 = gw.RateCfgs[0].RateMode
		uplinkLen1 = gw.RateCfgs[0].UplinkLen
		downlinkLen1 = gw.RateCfgs[0].DownlinkLen
		if rateNum > 1 {
			rateMode2 = gw.RateCfgs[1].RateMode
			uplinkLen2 = gw.RateCfgs[1].UplinkLen
			downlinkLen2 = gw.RateCfgs[1].DownlinkLen
		}
		if rateNum > 2 {
			rateMode3 = gw.RateCfgs[2].RateMode
			uplinkLen3 = gw.RateCfgs[2].UplinkLen
			downlinkLen3 = gw.RateCfgs[2].DownlinkLen
		}
		if rateNum > 3 {
			rateMode4 = gw.RateCfgs[3].RateMode
			uplinkLen4 = gw.RateCfgs[3].UplinkLen
			downlinkLen4 = gw.RateCfgs[3].DownlinkLen
		}
		excel.SetSheetRow("Sheet1", axis, &[]interface{}{
			gw.GwId,
			gw.FreqMajor,
			gw.FreqMinor,
			gw.SlotCfg,
			gw.TddNum,
			gw.RateNum,
			rateMode1,
			uplinkLen1,
			downlinkLen1,
			rateMode2,
			uplinkLen2,
			downlinkLen2,
			rateMode3,
			uplinkLen3,
			downlinkLen3,
			rateMode4,
			uplinkLen4,
			downlinkLen4,
			gw.Description,
		})
	}

	return excel.SaveAs(filePath)
}

func (gs *GatewayService) TemplateExcel(devType, filePath string) error {
	excel := excelize.NewFile()

	excel.SetSheetRow("Sheet1", "A1", &[]string{"网关ID", "信道主号", "信道次号", "时隙结构", "TDD个数", "速率个数", "1号速率模式",
		"1号上行长度", "1号下行长度", "2号速率模式", "2号上行长度", "2号下行长度", "3号速率模式", "3号上行长度", "3号下行长度", "4号速率模式",
		"4号上行长度", "4号下行长度", "网关描述"})

	freqMajor := excelize.NewDataValidation(true)
	freqMajor.SetSqref("B2:B1000")
	freqMajor.SetDropList([]string{"1", "2", "3", "4", "5", "6", "7", "8", "9", "10"})
	excel.AddDataValidation("Sheet1", freqMajor)

	freqMinor := excelize.NewDataValidation(true)
	freqMinor.SetSqref("C2:C1000")
	freqMinor.SetDropList([]string{"1", "2", "3", "4", "5", "6", "7", "8"})
	excel.AddDataValidation("Sheet1", freqMinor)

	slotCfg := excelize.NewDataValidation(true)
	slotCfg.SetSqref("D2:D1000")
	slotCfg.SetDropList([]string{"BCN+BRD+UP+DOWN", "BCN+UP+DOWN", "BCN+BRD+UP", "BCN+BRD", "BCN+UP", "BCN+DOWN", "BCN"})
	excel.AddDataValidation("Sheet1", slotCfg)

	tddNum := excelize.NewDataValidation(true)
	tddNum.SetSqref("E2:E1000")
	tddNum.SetDropList([]string{"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16",
		"17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35",
		"36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "54",
		"55", "56", "57", "58", "59", "60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "70", "71", "72", "73",
		"74", "75", "76", "77", "78", "79", "80", "81", "82", "83", "84", "85"})
	excel.AddDataValidation("Sheet1", tddNum)

	rateNum := excelize.NewDataValidation(true)
	rateNum.SetSqref("F2:F1000")
	rateNum.SetDropList([]string{"1", "2", "3", "4"})
	excel.AddDataValidation("Sheet1", rateNum)

	rateMode1 := excelize.NewDataValidation(true)
	rateMode1.SetSqref("G2:G1000")
	rateMode1.SetDropList([]string{"速率模式5", "速率模式6", "速率模式7", "速率模式8", "速率模式9", "速率模式10", "速率模式11", "速率模式18"})
	excel.AddDataValidation("Sheet1", rateMode1)

	rateMode2 := excelize.NewDataValidation(true)
	rateMode2.SetSqref("J2:J1000")
	rateMode2.SetDropList([]string{"速率模式5", "速率模式6", "速率模式7", "速率模式8", "速率模式9", "速率模式10", "速率模式11", "速率模式18"})
	excel.AddDataValidation("Sheet1", rateMode2)

	rateMode3 := excelize.NewDataValidation(true)
	rateMode3.SetSqref("M2:M1000")
	rateMode3.SetDropList([]string{"速率模式5", "速率模式6", "速率模式7", "速率模式8", "速率模式9", "速率模式10", "速率模式11", "速率模式18"})
	excel.AddDataValidation("Sheet1", rateMode3)

	rateMode4 := excelize.NewDataValidation(true)
	rateMode4.SetSqref("P2:P1000")
	rateMode4.SetDropList([]string{"速率模式5", "速率模式6", "速率模式7", "速率模式8", "速率模式9", "速率模式10", "速率模式11", "速率模式18"})
	excel.AddDataValidation("Sheet1", rateMode4)

	return excel.SaveAs(filePath)
}

func GetGatewayTotalInfo(currentUserId uint) (utils.GatewayTotalInfo, error) {
	var err error = nil
	var userList []system.SysUser
	uplinkNum := int64(0)
	downlinkNum := int64(0)
	total := utils.GatewayTotalInfo{0, 0, 0, 0}

	if currentUserId != 1 {
		global.GVA_DB.Model(&gateway.Gateway{}).Where("user_id = ?", currentUserId).Where("dev_type = ?", 0).Count(&total.LanSum)
		global.GVA_DB.Model(&gateway.Gateway{}).Where("user_id = ?", currentUserId).Where("dev_type = ?", 1).Count(&total.WanSum)
	} else {
		global.GVA_DB.Model(&gateway.Gateway{}).Where("dev_type = ?", 0).Count(&total.LanSum)
		global.GVA_DB.Model(&gateway.Gateway{}).Where("dev_type = ?", 1).Count(&total.WanSum)
	}

	if currentUserId != 1 {
		for index := 1; index <= 90; index++ {
			global.GVA_DB.Table(fmt.Sprintf("t_uplink_data_%d_%d", currentUserId, index)).Model(&frame.Uplink{}).Count(&uplinkNum)
			total.UplinkSum += uplinkNum
		}
		for index := 1; index <= 90; index++ {
			global.GVA_DB.Table(fmt.Sprintf("t_downlink_data_%d_%d", currentUserId, index)).Model(&frame.Downlink{}).Count(&downlinkNum)
			total.DownlinkSum += downlinkNum
		}
	} else {
		global.GVA_DB.Model(&system.SysUser{}).Find(&userList)
		for _, user := range userList {
			if user.ID != 1 {
				for index := 1; index <= 90; index++ {
					global.GVA_DB.Table(fmt.Sprintf("t_uplink_data_%d_%d", user.ID, index)).Model(&frame.Uplink{}).Count(&uplinkNum)
					total.UplinkSum += uplinkNum
				}
				for index := 1; index <= 90; index++ {
					global.GVA_DB.Table(fmt.Sprintf("t_downlink_data_%d_%d", user.ID, index)).Model(&frame.Downlink{}).Count(&downlinkNum)
					total.DownlinkSum += downlinkNum
				}
			}
		}
	}

	return total, err
}
