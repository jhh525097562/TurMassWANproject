package frame

import (
	"encoding/hex"
	"fmt"
	"strconv"
	"time"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame/request"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame/response"
	"github.com/xuri/excelize/v2"
	"go.uber.org/zap"
)

type DownlinkService struct {
}

func (ds *DownlinkService) ListDownlink(listDownReq request.ListDownlinkRequest, userId uint) (list interface{}, total int64, err error) {
	loc, _ := time.LoadLocation("Asia/Shanghai")
	now := time.Now().In(loc)
	nowIndex := int(now.Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 1
	var downs []frame.Downlink
	var downList []response.ListDownlinkResponse
	var tableIndexs []int

	if len(listDownReq.StartDate) == 0 {
		listDownReq.StartDate = now.Format("2006-01-02")
	}
	if len(listDownReq.EndDate) == 0 {
		listDownReq.EndDate = now.Format("2006-01-02")
	}
	if startDate, startDateErr := time.Parse("2006-01-02", listDownReq.StartDate); startDateErr != nil {
		return downList, total, fmt.Errorf("开始日期格式错误(%s)", startDateErr.Error())
	} else if endDate, endDateErr := time.Parse("2006-01-02", listDownReq.EndDate); endDateErr != nil {
		return downList, total, fmt.Errorf("结束日期格式错误(%s)", endDateErr.Error())
	} else {
		startIndex := nowIndex + int(startDate.Sub(now).Hours()/24)
		endIndex := nowIndex + int(endDate.Sub(now).Hours()/24)
		for index := endIndex; index >= startIndex; index-- {
			if index < 1 {
				tableIndexs = append(tableIndexs, index+90)
			} else {
				tableIndexs = append(tableIndexs, index)
			}
		}

		if listDownReq.PageInfo.Page == 0 {
			offset := 0

			for _, tableIndex := range tableIndexs {
				downDb := global.GVA_DB.Table(fmt.Sprintf("t_downlink_data_%d_%d", userId, tableIndex)).Model(&frame.Downlink{})
				downDb = downDb.Where("dev_eui = ?", listDownReq.DevEui).Order("id desc").Limit(listDownReq.PageInfo.PageSize - offset)

				if err = downDb.Find(&downs).Error; err != nil {
					return downList, total, err
				} else {
					for _, down := range downs {
						var listDownRsp response.ListDownlinkResponse
						listDownRsp.Id = down.Id
						listDownRsp.DevEui = down.DevEui
						listDownRsp.NwkId = fmt.Sprintf("%04X", down.NwkId)
						listDownRsp.NwkAddr = fmt.Sprintf("%04X", down.NwkAddr)
						listDownRsp.GwId = down.GwId
						listDownRsp.Cnt = fmt.Sprintf("%d", down.Cnt)
						listDownRsp.Port = fmt.Sprintf("%d", down.Port)
						listDownRsp.Len = fmt.Sprintf("%d", len(down.Data)/2)
						if listDownReq.DataType == "1" {
							dataStr, _ := hex.DecodeString(down.Data)
							listDownRsp.Data = string(dataStr)
						} else {
							listDownRsp.Data = down.Data
						}
						listDownRsp.DownlinkTime = down.DownlinkTime.Format("2006-01-02 15:04:05")
						listDownRsp.TableIndex = tableIndex
						listDownRsp.DevType = "WAN"
						if down.DevMode == 0 {
							listDownRsp.DevMode = "CLASS A"
						} else {
							listDownRsp.DevMode = "CLASS C"
						}

						downList = append(downList, listDownRsp)
					}
					offset += len(downs)
				}
				if offset >= listDownReq.PageInfo.PageSize {
					break
				}
			}
		} else {
			limit := listDownReq.PageInfo.PageSize
			offset := listDownReq.PageInfo.PageSize * (listDownReq.PageInfo.Page - 1)
			begin, end := 0, 0
			var tableTotals []int

			for _, tableIndex := range tableIndexs {
				var tableTotal int64
				downDb := global.GVA_DB.Table(fmt.Sprintf("t_downlink_data_%d_%d", userId, tableIndex)).Model(&frame.Downlink{})

				if listDownReq.DevEui != "" {
					downDb = downDb.Where("dev_eui LIKE ?", "%"+listDownReq.DevEui+"%")
				}

				if listDownReq.Data != "" {
					downDb = downDb.Where("data LIKE ?", "%"+listDownReq.Data+"%")
				}

				if err = downDb.Count(&tableTotal).Error; err != nil {
					return downList, total, err
				} else {
					total += tableTotal
					tableTotals = append(tableTotals, int(tableTotal))
				}
			}

			for index, tableIndex := range tableIndexs {
				if tableTotals[index] > 0 {
					downDb := global.GVA_DB.Table(fmt.Sprintf("t_downlink_data_%d_%d", userId, tableIndex)).Model(&frame.Downlink{})

					if listDownReq.DevEui != "" {
						downDb = downDb.Where("dev_eui LIKE ?", "%"+listDownReq.DevEui+"%")
					}

					if listDownReq.Data != "" {
						downDb = downDb.Where("data LIKE ?", "%"+listDownReq.Data+"%")
					}
					downDb = downDb.Order("id desc")

					begin = end
					end = end + tableTotals[index]
					if (begin < offset) && (end > offset) {
						if end <= (offset + limit) {
							downDb = downDb.Limit(end - offset).Offset(offset - begin)
						} else {
							downDb = downDb.Limit(limit).Offset(offset - begin)
						}
					} else if (begin >= offset) && (begin < (offset + limit)) {
						if end <= (offset + limit) {
							downDb = downDb.Limit(int(tableTotals[index])).Offset(0)
						} else if end > (offset + limit) {
							downDb = downDb.Limit(offset + limit - begin).Offset(0)
						}
					} else {
						continue
					}

					if err = downDb.Find(&downs).Error; err != nil {
						return downList, total, err
					} else {
						for _, down := range downs {
							var listDownRsp response.ListDownlinkResponse
							listDownRsp.Id = down.Id
							listDownRsp.DevEui = down.DevEui
							listDownRsp.NwkId = fmt.Sprintf("%04X", down.NwkId)
							listDownRsp.NwkAddr = fmt.Sprintf("%04X", down.NwkAddr)
							listDownRsp.GwId = down.GwId
							listDownRsp.Cnt = fmt.Sprintf("%d", down.Cnt)
							listDownRsp.Port = fmt.Sprintf("%d", down.Port)
							listDownRsp.Len = fmt.Sprintf("%d", len(down.Data)/2)
							if listDownReq.DataType == "1" {
								dataStr, _ := hex.DecodeString(down.Data)
								listDownRsp.Data = string(dataStr)
							} else {
								listDownRsp.Data = down.Data
							}
							listDownRsp.DownlinkTime = down.DownlinkTime.Format("2006-01-02 15:04:05")
							listDownRsp.TableIndex = tableIndex
							listDownRsp.DevType = "WAN"
							if down.DevMode == 0 {
								listDownRsp.DevMode = "CLASS A"
							} else {
								listDownRsp.DevMode = "CLASS C"
							}

							downList = append(downList, listDownRsp)
						}
					}
				}
			}
		}

		return downList, total, err
	}
}

func (ds *DownlinkService) ListAllDownlink(expDownReq request.ExportAllDownlinkRequest, userId uint) ([]response.ListDownlinkResponse, error) {
	loc, _ := time.LoadLocation("Asia/Shanghai")
	now := time.Now().In(loc)
	nowIndex := int(now.Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 1
	var err error
	var downs []frame.Downlink
	var downList []response.ListDownlinkResponse
	var tableIndexs []int

	if len(expDownReq.StartDate) == 0 {
		expDownReq.StartDate = now.Format("2006-01-02")
	}
	if len(expDownReq.EndDate) == 0 {
		expDownReq.EndDate = now.Format("2006-01-02")
	}
	if startDate, startDateErr := time.Parse("2006-01-02", expDownReq.StartDate); startDateErr != nil {
		return downList, fmt.Errorf("开始日期格式错误(%s)", startDateErr.Error())
	} else if endDate, endDateErr := time.Parse("2006-01-02", expDownReq.EndDate); endDateErr != nil {
		return downList, fmt.Errorf("结束日期格式错误(%s)", endDateErr.Error())
	} else {
		startIndex := nowIndex + int(startDate.Sub(now).Hours()/24)
		endIndex := nowIndex + int(endDate.Sub(now).Hours()/24)
		for index := endIndex; index >= startIndex; index-- {
			if index < 1 {
				tableIndexs = append(tableIndexs, index+90)
			} else {
				tableIndexs = append(tableIndexs, index)
			}
		}

		for _, tableIndex := range tableIndexs {
			downDb := global.GVA_DB.Table(fmt.Sprintf("t_downlink_data_%d_%d", userId, tableIndex)).Model(&frame.Downlink{})

			if expDownReq.DevEui != "" {
				downDb = downDb.Where("dev_eui LIKE ?", "%"+expDownReq.DevEui+"%")
			}

			if expDownReq.Data != "" {
				downDb = downDb.Where("data LIKE ?", "%"+expDownReq.Data+"%")
			}
			downDb = downDb.Order("id desc")

			if err = downDb.Find(&downs).Error; err != nil {
				return downList, err
			} else {
				for _, down := range downs {
					var listDownRsp response.ListDownlinkResponse
					listDownRsp.Id = down.Id
					listDownRsp.DevEui = down.DevEui
					listDownRsp.NwkId = fmt.Sprintf("%04X", down.NwkId)
					listDownRsp.NwkAddr = fmt.Sprintf("%04X", down.NwkAddr)
					listDownRsp.GwId = down.GwId
					listDownRsp.Cnt = fmt.Sprintf("%d", down.Cnt)
					listDownRsp.Port = fmt.Sprintf("%d", down.Port)
					listDownRsp.Len = fmt.Sprintf("%d", len(down.Data)/2)
					listDownRsp.Data = down.Data
					listDownRsp.DownlinkTime = down.DownlinkTime.Format("2006-01-02 15:04:05")
					listDownRsp.TableIndex = tableIndex
					listDownRsp.DevType = "WAN"
					if down.DevMode == 0 {
						listDownRsp.DevMode = "CLASS A"
					} else {
						listDownRsp.DevMode = "CLASS C"
					}

					downList = append(downList, listDownRsp)
				}
			}
		}

		return downList, err
	}
}

func (ds *DownlinkService) ParseInfoList2Excel(infoList []response.ListDownlinkResponse, filePath string) error {
	excel := excelize.NewFile()
	excel.SetSheetRow("Sheet1", "A1", &[]string{"下行时间", "终端EUI", "设备类型", "网络ID", "网络地址", "网关ID", "下行计数",
		"下行数据端口", "下行数据长度", "下行数据"})

	for i, down := range infoList {
		axis := fmt.Sprintf("A%d", i+2)
		excel.SetSheetRow("Sheet1", axis, &[]interface{}{
			down.DownlinkTime,
			down.DevEui,
			down.DevType,
			down.NwkId,
			down.NwkAddr,
			down.GwId,
			down.Cnt,
			down.Port,
			down.Len,
			down.Data,
		})
	}

	err := excel.SaveAs(filePath)
	return err
}

func (ds *DownlinkService) DeleteDownlink(delDownReq request.DeleteDownlinkRequest, userId uint) error {
	var err error = nil

	if len(delDownReq.Ids) > 0 {
		if len(delDownReq.Ids) != len(delDownReq.TableIndexs) {
			err = fmt.Errorf("Id与TableIndex不相等(%d:%d)", len(delDownReq.Ids), len(delDownReq.TableIndexs))
		} else {
			idsLen := len(delDownReq.Ids)
			for i := 0; i < idsLen; i++ {
				global.GVA_DB.Table(fmt.Sprintf("t_downlink_data_%d_%d", userId, delDownReq.TableIndexs[i])).Delete(&[]frame.Downlink{}, "id = ?", delDownReq.Ids[i])
			}
		}
	} else if len(delDownReq.Day) > 0 {
		if day, dayError := strconv.Atoi(delDownReq.Day); (dayError != nil) || (day < 0) {
			err = fmt.Errorf("保留数据天数输入错误")
		} else {
			var content string
			loc, _ := time.LoadLocation("Asia/Shanghai")
			startIndex := int(time.Now().In(loc).Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 1
			for index := 90 - day; index > 0; index-- {
				if delDownReq.DevEui != "" {
					content = "DELETE FROM"
					if startIndex+index > 90 {
						content += fmt.Sprintf(" t_downlink_data_%d_%d WHERE dev_eui LIKE ?", userId, startIndex+index-90)
					} else {
						content += fmt.Sprintf(" t_downlink_data_%d_%d WHERE dev_eui LIKE ?", userId, startIndex+index)
					}
					if execErr := global.GVA_DB.Exec(content, "%"+delDownReq.DevEui+"%").Error; execErr != nil {
						global.GVA_LOG.Error(fmt.Sprintf("失败清空下行数据(%s)", content), zap.Error(execErr))
					} else {
						global.GVA_LOG.Debug(fmt.Sprintf("成功清空下行数据(%s)", content))
					}
				} else {
					content = "TRUNCATE TABLE"
					if startIndex+index > 90 {
						content += fmt.Sprintf(" t_downlink_data_%d_%d", userId, startIndex+index-90)
					} else {
						content += fmt.Sprintf(" t_downlink_data_%d_%d", userId, startIndex+index)
					}
					if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
						global.GVA_LOG.Error(fmt.Sprintf("失败清空下行数据(%s)", content), zap.Error(execErr))
					} else {
						global.GVA_LOG.Debug(fmt.Sprintf("成功清空下行数据(%s)", content))
					}
				}
			}
		}
	} else {
		err = fmt.Errorf("输入错误")
	}

	return err
}
