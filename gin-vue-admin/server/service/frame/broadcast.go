package frame

import (
	"encoding/hex"
	"fmt"
	"strconv"
	"strings"
	"time"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame/request"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame/response"
	"github.com/xuri/excelize/v2"
)

type BroadcastService struct {
}

func (bs *BroadcastService) ListBroadcast(listBrdReq request.ListBroadcastRequest, userId uint) (list interface{}, total int64, err error) {
	limit := listBrdReq.PageInfo.PageSize
	offset := listBrdReq.PageInfo.PageSize * (listBrdReq.PageInfo.Page - 1)
	brdDb := global.GVA_DB.Table(fmt.Sprintf("t_broadcast_data_%d", userId)).Model(&frame.Broadcast{})
	var brds []frame.Broadcast
	var brdList []response.ListBroadcastResponse

	if (len(listBrdReq.StartDate) != 0) && (len(listBrdReq.EndDate) != 0) {
		if startDate, startDateErr := time.Parse("2006-01-02", listBrdReq.StartDate); startDateErr != nil {
			return brdList, total, fmt.Errorf("开始日期格式错误(%s)", startDateErr.Error())
		} else if endDate, endDateErr := time.Parse("2006-01-02", listBrdReq.EndDate); endDateErr != nil {
			return brdList, total, fmt.Errorf("结束日期格式错误(%s)", endDateErr.Error())
		} else {
			startDate = time.Date(startDate.Year(), startDate.Month(), startDate.Day(), 0, 0, 0, 0, time.UTC)
			endDate = time.Date(endDate.Year(), endDate.Month(), endDate.Day(), 23, 59, 59, 999999999, time.UTC)
			brdDb = brdDb.Where("broadcast_time >= ?", startDate).Where("broadcast_time <= ?", endDate)
		}
	}

	if listBrdReq.GwId != "" {
		brdDb = brdDb.Where("gw_id LIKE ?", "%"+listBrdReq.GwId+"%")
	}

	if listBrdReq.Data != "" {
		brdDb = brdDb.Where("data LIKE ?", "%"+listBrdReq.Data+"%")
	}
	brdDb = brdDb.Order("id desc")

	if err = brdDb.Count(&total).Error; err != nil {
		return brdList, total, err
	} else {
		brdDb = brdDb.Limit(limit).Offset(offset)
		err = brdDb.Find(&brds).Error
	}
	for _, brd := range brds {
		var listBrdRsp response.ListBroadcastResponse
		listBrdRsp.Id = brd.Id
		listBrdRsp.GwId = brd.GwId
		listBrdRsp.Cnt = fmt.Sprintf("%d", brd.Cnt)
		listBrdRsp.Port = fmt.Sprintf("%d", brd.Port)
		listBrdRsp.Len = fmt.Sprintf("%d", len(brd.Data)/2)
		if listBrdReq.DataType == "1" {
			dataStr, _ := hex.DecodeString(brd.Data)
			listBrdRsp.Data = string(dataStr)
		} else {
			listBrdRsp.Data = brd.Data
		}
		listBrdRsp.BroadcastTime = brd.BroadcastTime.Format("2006-01-02 15:04:05")

		brdList = append(brdList, listBrdRsp)
	}

	return brdList, total, err
}

func (bs *BroadcastService) ListAllBroadcast(expBrdReq request.ExportAllBroadcastRequest, userId uint) ([]response.ListBroadcastResponse, error) {
	brdDb := global.GVA_DB.Table(fmt.Sprintf("t_broadcast_data_%d", userId)).Model(&frame.Broadcast{})
	var brds []frame.Broadcast
	var brdList []response.ListBroadcastResponse

	if (len(expBrdReq.StartDate) != 0) && (len(expBrdReq.EndDate) != 0) {
		if startDate, startDateErr := time.Parse("2006-01-02", expBrdReq.StartDate); startDateErr != nil {
			return brdList, fmt.Errorf("开始日期格式错误(%s)", startDateErr.Error())
		} else if endDate, endDateErr := time.Parse("2006-01-02", expBrdReq.EndDate); endDateErr != nil {
			return brdList, fmt.Errorf("结束日期格式错误(%s)", endDateErr.Error())
		} else {
			startDate = time.Date(startDate.Year(), startDate.Month(), startDate.Day(), 0, 0, 0, 0, time.UTC)
			endDate = time.Date(endDate.Year(), endDate.Month(), endDate.Day(), 23, 59, 59, 999999999, time.UTC)
			brdDb = brdDb.Where("broadcast_time >= ?", startDate).Where("broadcast_time <= ?", endDate)
		}
	}

	if expBrdReq.GwId != "" {
		brdDb = brdDb.Where("gw_id LIKE ?", "%"+expBrdReq.GwId+"%")
	}

	if expBrdReq.Data != "" {
		brdDb = brdDb.Where("data LIKE ?", "%"+expBrdReq.Data+"%")
	}
	brdDb = brdDb.Order("id desc")

	err := brdDb.Find(&brds).Error
	for _, brd := range brds {
		var listBrdRsp response.ListBroadcastResponse
		listBrdRsp.Id = brd.Id
		listBrdRsp.GwId = brd.GwId
		listBrdRsp.Cnt = fmt.Sprintf("%d", brd.Cnt)
		listBrdRsp.Port = fmt.Sprintf("%d", brd.Port)
		listBrdRsp.Len = fmt.Sprintf("%d", len(brd.Data)/2)
		listBrdRsp.Data = brd.Data
		listBrdRsp.BroadcastTime = brd.BroadcastTime.Format("2006-01-02 15:04:05")
		listBrdRsp.DevType = "WAN"

		brdList = append(brdList, listBrdRsp)
	}

	return brdList, err
}

func (bs *BroadcastService) ParseInfoList2Excel(infoList []response.ListBroadcastResponse, filePath string) error {
	excel := excelize.NewFile()
	excel.SetSheetRow("Sheet1", "A1", &[]string{"广播时间", "网关ID", "设备类型", "广播计数", "广播数据端口", "广播数据长度", "广播数据"})

	for i, brd := range infoList {
		axis := fmt.Sprintf("A%d", i+2)
		excel.SetSheetRow("Sheet1", axis, &[]interface{}{
			brd.BroadcastTime,
			brd.GwId,
			brd.DevType,
			brd.Cnt,
			brd.Port,
			brd.Len,
			brd.Data,
		})
	}

	err := excel.SaveAs(filePath)
	return err
}

func (bs *BroadcastService) DeleteBroadcast(delBrdReq request.DeleteBroadcastRequest, userId uint) error {
	var err error = nil

	if len(delBrdReq.Ids) > 0 {
		idStr := make([]string, len(delBrdReq.Ids))
		for i, id := range delBrdReq.Ids {
			idStr[i] = fmt.Sprintf("%d", id)
		}
		idList := strings.Join(idStr, ",")
		content := fmt.Sprintf("DELETE FROM t_broadcast_data_%d WHERE id IN (%s)", userId, idList)
		err = global.GVA_DB.Exec(content).Error
	} else if len(delBrdReq.Day) > 0 {
		if day, dayError := strconv.Atoi(delBrdReq.Day); (dayError != nil) || (day < 0) {
			err = fmt.Errorf("保留数据天数输入错误")
		} else {
			if delBrdReq.GwId != "" {
				content := fmt.Sprintf("DELETE FROM t_broadcast_data_%d WHERE broadcast_time < NOW() - INTERVAL %d DAY AND gw_id LIKE ?", userId, day)
				err = global.GVA_DB.Exec(content, "%"+delBrdReq.GwId+"%").Error
			} else {
				content := fmt.Sprintf("DELETE FROM t_broadcast_data_%d WHERE broadcast_time < NOW() - INTERVAL %d DAY", userId, day)
				err = global.GVA_DB.Exec(content).Error
			}
		}
	} else {
		err = fmt.Errorf("输入错误")
	}

	return err
}
