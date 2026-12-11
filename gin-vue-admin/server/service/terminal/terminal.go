package terminal

import (
	"errors"
	"fmt"
	"strconv"
	"strings"
	"time"

	"github.com/flipped-aurora/gin-vue-admin/server/common"
	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal/request"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal/response"
	"github.com/flipped-aurora/gin-vue-admin/server/utils"
	"github.com/xuri/excelize/v2"
)

type TerminalService struct {
}

func (ts *TerminalService) AddTerminal(tml terminal.Terminal) error {
	var err error = nil
	tml.DevEui = strings.ToUpper(tml.DevEui)
	tml.RootKey = strings.ToUpper(tml.RootKey)
	tml.RelatedId = strings.ToUpper(tml.RelatedId)

	if err = global.GVA_DB.Create(&tml).Error; (err != nil) && strings.HasPrefix(err.Error(), "Error 1062: Duplicate entry") {
		err = fmt.Errorf("设备EUI冲突")
	} else if err == nil {
		loc, _ := time.LoadLocation("Asia/Shanghai")
		joinInfo := terminal.TerminalJoinInfo{tml.DevEui, tml.DevType, tml.DevMode, 0, 0, 0, 0, 0, 0, 0, "", 0, 0, 0, 0, "", "", "", 0, time.Now().In(loc), tml.UserId}
		if err = global.GVA_DB.Create(&joinInfo).Error; err == nil {
			data := fmt.Sprintf("{\"req_opt\":\"add_terminal\",\"dev_euis\":[\"%s\"]}", tml.DevEui)
			common.ExcDownlink.Process([]byte(data))
		}
	}

	return err
}

func (ts *TerminalService) DeleteTerminal(devEuis []string) error {
	var err error = nil
	var tmls []terminal.Terminal
	devAddrs := ""

	global.GVA_DB.Where("dev_eui in ?", devEuis).Find(&tmls)
	for tmlIndex, tml := range tmls {
		devAddr := 0
		if tml.AddrMode == 1 {
			devAddr = int(tml.NwkAddr) + (int(tml.NwkId) << 16)
		} else {
			devAddr = int(tml.NwkAddr)
		}
		if tmlIndex > 0 {
			devAddrs += fmt.Sprintf(",%d", devAddr)
		} else {
			devAddrs += fmt.Sprintf("%d", devAddr)
		}
	}
	if err = global.GVA_DB.Delete(&[]terminal.Terminal{}, "dev_eui in ?", devEuis).Error; err == nil {
		if err = global.GVA_DB.Delete(&[]terminal.TerminalJoinInfo{}, "dev_eui in ?", devEuis).Error; err == nil {
			data := fmt.Sprintf("{\"req_opt\":\"delete_terminal\",\"dev_addrs\":[%s]}", devAddrs)
			common.ExcDownlink.Process([]byte(data))
		}
	}

	return err
}

func (ts *TerminalService) UpdateTerminal(newTml terminal.Terminal) error {
	newTml.DevEui = strings.ToUpper(newTml.DevEui)
	newTml.RootKey = strings.ToUpper(newTml.RootKey)
	newTml.RelatedId = strings.ToUpper(newTml.RelatedId)

	return global.GVA_DB.Save(&newTml).Error
}

func (ts *TerminalService) GetTerminal(devEui string) (terminal.Terminal, terminal.TerminalJoinInfo, error) {
	var err error = nil
	var tml terminal.Terminal
	var tmljoinInfo terminal.TerminalJoinInfo

	if err = global.GVA_DB.Where("dev_eui = ?", devEui).First(&tml).Error; err == nil {
		err = global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("dev_eui = ?", devEui).First(&tmljoinInfo).Error
	}

	return tml, tmljoinInfo, err
}

func (ts *TerminalService) ListTerminal(listTmlReq request.ListTerminalRequest) (list interface{}, total int64, err error) {
	limit := listTmlReq.PageInfo.PageSize
	offset := listTmlReq.PageInfo.PageSize * (listTmlReq.PageInfo.Page - 1)
	tmlDb := global.GVA_DB.Model(&terminal.Terminal{}).Where("user_id = ?", listTmlReq.UserId).Where("dev_type = ?", listTmlReq.DevType)
	var tmls []terminal.Terminal
	var tmlList []response.ListTerminalResponse

	if listTmlReq.DevEui != "" {
		tmlDb = tmlDb.Where("dev_eui LIKE ?", "%"+listTmlReq.DevEui+"%"+fmt.Sprintf("%04X", listTmlReq.UserId))
	}

	if listTmlReq.Description != "" {
		tmlDb = tmlDb.Where("description LIKE ?", "%"+listTmlReq.Description+"%")
	}

	err = tmlDb.Count(&total).Error

	if err != nil {
		return tmlList, total, err
	} else {
		tmlDb = tmlDb.Limit(limit).Offset(offset)
		if listTmlReq.OrderKey != "" {
			var OrderStr string
			orderMap := make(map[string]bool, 3)
			orderMap["dev_eui"] = true
			orderMap["dev_mode"] = true
			orderMap["description"] = true
			if orderMap[listTmlReq.OrderKey] {
				if listTmlReq.Desc {
					OrderStr = listTmlReq.OrderKey + " desc"
				} else {
					OrderStr = listTmlReq.OrderKey
				}
			} else { // didn't matched any order key in `orderMap`
				err = fmt.Errorf("非法的排序字段: %v", listTmlReq.OrderKey)
				return tmlList, total, err
			}

			err = tmlDb.Order(OrderStr).Find(&tmls).Error
		} else {
			err = tmlDb.Order("dev_eui").Find(&tmls).Error
		}
	}
	for _, tml := range tmls {
		var listTmlRsp response.ListTerminalResponse
		var tmljoinInfo terminal.TerminalJoinInfo
		global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("dev_eui = ?", tml.DevEui).First(&tmljoinInfo)
		listTmlRsp.DevEui = tml.DevEui[:16]
		listTmlRsp.NwkId = fmt.Sprintf("%04X", tml.NwkId)
		listTmlRsp.NwkAddr = fmt.Sprintf("%04X", tml.NwkAddr)
		listTmlRsp.RootKey = tml.RootKey
		listTmlRsp.RelatedId = tml.RelatedId
		listTmlRsp.Description = tml.Description
		listTmlRsp.GwId = tmljoinInfo.GwId
		listTmlRsp.DownlinkLen = fmt.Sprintf("%d", tmljoinInfo.DownLen)
		if len(tmljoinInfo.GwId) > 0 {
			listTmlRsp.UpSlotIdx = fmt.Sprintf("%d", tmljoinInfo.UpSlotIdx)
			listTmlRsp.RateIdx = fmt.Sprintf("%d", tmljoinInfo.RateIdx)
		} else {
			listTmlRsp.UpSlotIdx = ""
			listTmlRsp.RateIdx = ""
		}
		if (tmljoinInfo.Rssi == 0) && (tmljoinInfo.Snr == 0) {
			listTmlRsp.Rssi = ""
			listTmlRsp.Snr = ""
		} else {
			listTmlRsp.Rssi = fmt.Sprintf("%d", tmljoinInfo.Rssi)
			listTmlRsp.Snr = fmt.Sprintf("%d", tmljoinInfo.Snr)
		}
		lossRateSplit := strings.Split(tmljoinInfo.LossRate, ",")
		listTmlRsp.LossRate = lossRateSplit[0]
		if len(lossRateSplit) > 1 {
			listTmlRsp.LossInfo = lossRateSplit[1]
		}
		listTmlRsp.LastData = tmljoinInfo.LastData
		if len(tmljoinInfo.LastData) > 0 {
			listTmlRsp.LastDataTime = tmljoinInfo.JoinTime.Format("2006-01-02 15:04:05")
		}
		listTmlRsp.DelayData = tmljoinInfo.DelayData
		listTmlRsp.UserId = tml.UserId
		if tml.DevMode == 0 {
			listTmlRsp.DevMode = "CLASS A"
		} else {
			listTmlRsp.DevMode = "CLASS C"
		}
		if tml.AddrMode == 0 {
			listTmlRsp.AddrMode = "短地址"
		} else {
			listTmlRsp.AddrMode = "长地址"
		}
		if tml.SecurityMode == 0 {
			listTmlRsp.SecurityMode = "无"
		} else if tml.SecurityMode == 1 {
			listTmlRsp.SecurityMode = "MIC校验"
		} else if tml.SecurityMode == 2 {
			listTmlRsp.SecurityMode = "TEA加密"
		} else if tml.SecurityMode == 3 {
			listTmlRsp.SecurityMode = "MIC校验+TEA加密"
		} else if tml.SecurityMode == 4 {
			listTmlRsp.SecurityMode = "AES128加密"
		} else {
			listTmlRsp.SecurityMode = "MIC校验+AES128加密"
		}

		tmlList = append(tmlList, listTmlRsp)
	}

	return tmlList, total, err
}

func (ts *TerminalService) DownlinkTerminal(downTmlReq request.DownlinkTerminalRequest) error {
	if downTmlReq.Disassociation == 0 {
		delayFlag := false
		if ((downTmlReq.DevType == 1) && ((downTmlReq.DevMode == "0") || (downTmlReq.DevMode == "CLASS A"))) ||
			((downTmlReq.DevType == 0) && (downTmlReq.DelayFlag == 1)) {
			var tmljoinInfo terminal.TerminalJoinInfo
			if global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("dev_eui = ?", downTmlReq.DevEui+fmt.Sprintf("%04X", downTmlReq.UserId)).First(&tmljoinInfo).Error == nil {
				tmljoinInfo.DelayData = downTmlReq.Data
				global.GVA_DB.Save(&tmljoinInfo)
			}
			delayFlag = true
		}
		devAddr := 0
		nwkId, _ := strconv.ParseInt(downTmlReq.NwkId, 16, 64)
		nwkAddr, _ := strconv.ParseInt(downTmlReq.NwkAddr, 16, 64)
		downTmlReq.Data = strings.ToUpper(downTmlReq.Data)

		if downTmlReq.AddrMode == "长地址" {
			devAddr = int(nwkAddr) + (int(nwkId) << 16)
		} else {
			devAddr = int(nwkAddr)
		}
		data := fmt.Sprintf("{\"req_opt\":\"push_downlink\",\"downlink_data_parm\":{\"dev_addr\":%d,\"wakeup_flag\":%t,\"delay_flag\":%t,\"port\":%d,\"data\":\"%s\"}}",
			devAddr, downTmlReq.WakeupFlag == 1, delayFlag, downTmlReq.Port, downTmlReq.Data)
		common.ExcDownlink.Process([]byte(data))
	} else {
		data := fmt.Sprintf("{\"req_opt\":\"disassociation_terminal\",\"dev_euis\":[\"%s\"]}", downTmlReq.DevEui+fmt.Sprintf("%04X", downTmlReq.UserId))
		common.ExcDownlink.Process([]byte(data))
	}

	return nil
}

func (ts *TerminalService) ParseExcel2InfoList(devType, userId uint, fileName string) ([]terminal.Terminal, error) {
	skipHeader := true
	fixedHeader := []string{"设备EUI", "设备类型", "网络ID", "网络地址", "安全模式", "根密钥", "指定网关", "设备描述"}
	fixedHeaderLen := len(fixedHeader)
	file, err := excelize.OpenFile(fileName)
	if err != nil {
		return nil, err
	}

	tmls := make([]terminal.Terminal, 0)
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
		tml := terminal.Terminal{
			DevEui:      row[0] + fmt.Sprintf("%04X", userId),
			DevType:     1,
			RootKey:     row[5],
			RelatedId:   row[6],
			Description: row[7],
		}
		nwkId, _ := strconv.ParseInt(row[2], 16, 64)
		tml.NwkId = uint(nwkId & 0xFF)
		nwkAddr, _ := strconv.ParseInt(row[3], 16, 64)
		tml.NwkAddr = uint(nwkAddr & 0xFFFFFF)
		if row[1] == "CLASS A" {
			tml.DevMode = 0
		} else if row[1] == "CLASS C" {
			tml.DevMode = 1
		} else {
			devMode, _ := strconv.Atoi(row[1])
			tml.DevMode = uint(devMode)
		}
		if row[4] == "无" {
			tml.SecurityMode = 0
		} else if row[4] == "MIC校验" {
			tml.SecurityMode = 1
		} else if row[4] == "TEA加密" {
			tml.SecurityMode = 2
		} else if row[4] == "MIC校验+TEA加密" {
			tml.SecurityMode = 3
		} else if row[4] == "AES128加密" {
			tml.SecurityMode = 4
		} else if row[4] == "MIC校验+AES128加密" {
			tml.SecurityMode = 5
		} else {
			securityMode, _ := strconv.Atoi(row[4])
			tml.SecurityMode = uint(securityMode)
		}
		tmls = append(tmls, tml)
	}

	return tmls, nil
}

func (ts *TerminalService) ParseInfoList2Excel(devType string, infoList []response.ListTerminalResponse, filePath string) error {
	excel := excelize.NewFile()
	excel.SetSheetRow("Sheet1", "A1", &[]string{"设备EUI", "设备类型", "网络ID", "网络地址", "安全模式", "根密钥", "指定网关", "设备描述"})

	devMode := excelize.NewDataValidation(true)
	devMode.SetSqref("B2:B1000")
	devMode.SetDropList([]string{"CLASS A", "CLASS C"})
	excel.AddDataValidation("Sheet1", devMode)

	securityMode := excelize.NewDataValidation(true)
	securityMode.SetSqref("E2:E1000")
	securityMode.SetDropList([]string{"无", "MIC校验", "TEA加密", "MIC校验+TEA加密", "AES128加密", "MIC校验+AES128加密"})
	excel.AddDataValidation("Sheet1", securityMode)

	for i, tml := range infoList {
		axis := fmt.Sprintf("A%d", i+2)
		excel.SetSheetRow("Sheet1", axis, &[]interface{}{
			tml.DevEui[:16],
			tml.DevMode,
			tml.NwkId,
			tml.NwkAddr,
			tml.SecurityMode,
			tml.RootKey,
			tml.RelatedId,
			tml.Description,
		})
	}

	return excel.SaveAs(filePath)
}

func (ts *TerminalService) TemplateExcel(devType, filePath string) error {
	excel := excelize.NewFile()
	excel.SetSheetRow("Sheet1", "A1", &[]string{"设备EUI", "设备类型", "网络ID", "网络地址", "安全模式", "根密钥", "指定网关", "设备描述"})

	devMode := excelize.NewDataValidation(true)
	devMode.SetSqref("B2:B1000")
	devMode.SetDropList([]string{"CLASS A", "CLASS C"})
	excel.AddDataValidation("Sheet1", devMode)

	securityMode := excelize.NewDataValidation(true)
	securityMode.SetSqref("E2:E1000")
	securityMode.SetDropList([]string{"无", "MIC校验", "TEA加密", "MIC校验+TEA加密", "AES128加密", "MIC校验+AES128加密"})
	excel.AddDataValidation("Sheet1", securityMode)

	return excel.SaveAs(filePath)
}

func GetTerminalTotalInfo(currentUserId uint) (utils.TerminalTotalInfo, error) {
	var err error = nil
	total := utils.TerminalTotalInfo{0, 0, 0, 0, 0, 0}

	if currentUserId != 1 {
		global.GVA_DB.Model(&terminal.Terminal{}).Where("user_id = ?", currentUserId).Where("dev_type = ?", 0).Count(&total.LanSum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("user_id = ?", currentUserId).Where("dev_type = ?", 0).Where("dev_mode = ?", 0).Count(&total.LanSyncNum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("user_id = ?", currentUserId).Where("dev_type = ?", 0).Where("dev_mode = ?", 1).Count(&total.LanAsyncNum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("user_id = ?", currentUserId).Where("dev_type = ?", 1).Count(&total.WanSum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("user_id = ?", currentUserId).Where("dev_type = ?", 1).Where("dev_mode = ?", 0).Count(&total.WanClassANum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("user_id = ?", currentUserId).Where("dev_type = ?", 1).Where("dev_mode = ?", 1).Count(&total.WanClassCNum)
	} else {
		global.GVA_DB.Model(&terminal.Terminal{}).Where("dev_type = ?", 0).Count(&total.LanSum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("dev_type = ?", 0).Where("dev_mode = ?", 0).Count(&total.LanSyncNum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("dev_type = ?", 0).Where("dev_mode = ?", 1).Count(&total.LanAsyncNum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("dev_type = ?", 1).Count(&total.WanSum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("dev_type = ?", 1).Where("dev_mode = ?", 0).Count(&total.WanClassANum)
		global.GVA_DB.Model(&terminal.Terminal{}).Where("dev_type = ?", 1).Where("dev_mode = ?", 1).Count(&total.WanClassCNum)
	}

	return total, err
}
