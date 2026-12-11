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

type UplinkService struct {
}

func (us *UplinkService) ListUplink(listUpReq request.ListUplinkRequest, userId uint) (list interface{}, total int64, err error) {
	loc, _ := time.LoadLocation("Asia/Shanghai")
	now := time.Now().In(loc)
	nowIndex := int(now.Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 1
	var ups []frame.Uplink
	var upList []response.ListUplinkResponse
	var tableIndexs []int

	if len(listUpReq.StartDate) == 0 {
		listUpReq.StartDate = now.Format("2006-01-02")
	}
	if len(listUpReq.EndDate) == 0 {
		listUpReq.EndDate = now.Format("2006-01-02")
	}
	if startDate, startDateErr := time.Parse("2006-01-02", listUpReq.StartDate); startDateErr != nil {
		return upList, total, fmt.Errorf("开始日期格式错误(%s)", startDateErr.Error())
	} else if endDate, endDateErr := time.Parse("2006-01-02", listUpReq.EndDate); endDateErr != nil {
		return upList, total, fmt.Errorf("结束日期格式错误(%s)", endDateErr.Error())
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

		if listUpReq.PageInfo.Page == 0 {
			offset := 0
			for _, tableIndex := range tableIndexs {
				upDb := global.GVA_DB.Table(fmt.Sprintf("t_uplink_data_%d_%d", userId, tableIndex)).Model(&frame.Uplink{})
				upDb = upDb.Where("dev_eui = ?", listUpReq.DevEui).Order("id desc").Limit(listUpReq.PageInfo.PageSize - offset)

				if err = upDb.Find(&ups).Error; err != nil {
					return upList, total, err
				} else {
					for _, up := range ups {
						var listUpRsp response.ListUplinkResponse
						listUpRsp.Id = up.Id
						listUpRsp.DevEui = up.DevEui
						listUpRsp.NwkId = fmt.Sprintf("%04X", up.NwkId)
						listUpRsp.NwkAddr = fmt.Sprintf("%04X", up.NwkAddr)
						listUpRsp.GwId = up.GwId
						listUpRsp.Rssi = fmt.Sprintf("%d", up.Rssi)
						listUpRsp.Snr = fmt.Sprintf("%d", up.Snr)
						listUpRsp.Txp = fmt.Sprintf("%d", up.Txp)
						listUpRsp.FreqOffset = fmt.Sprintf("%d", up.FreqOffset)
						listUpRsp.Cnt = fmt.Sprintf("%d", up.Cnt)
						listUpRsp.Port = fmt.Sprintf("%d", up.Port)
						listUpRsp.Len = fmt.Sprintf("%d", len(up.Data)/2)
						if listUpReq.DataType == "1" {
							dataStr, _ := hex.DecodeString(up.Data)
							listUpRsp.Data = string(dataStr)
						} else {
							listUpRsp.Data = up.Data
						}
						listUpRsp.RouteInfos = up.RouteInfos
						listUpRsp.UplinkTime = up.UplinkTime.Format("2006-01-02 15:04:05")
						listUpRsp.TableIndex = tableIndex
						listUpRsp.DevType = "WAN"
						if up.DevMode == 0 {
							listUpRsp.DevMode = "CLASS A"
						} else {
							listUpRsp.DevMode = "CLASS C"
						}

						upList = append(upList, listUpRsp)
					}
					offset += len(ups)
				}
				if offset >= listUpReq.PageInfo.PageSize {
					break
				}
			}
		} else {
			limit := listUpReq.PageInfo.PageSize
			offset := listUpReq.PageInfo.PageSize * (listUpReq.PageInfo.Page - 1)
			begin, end := 0, 0
			var tableTotals []int

			for _, tableIndex := range tableIndexs {
				var tableTotal int64
				upDb := global.GVA_DB.Table(fmt.Sprintf("t_uplink_data_%d_%d", userId, tableIndex)).Model(&frame.Uplink{})

				if listUpReq.DevEui != "" {
					upDb = upDb.Where("dev_eui LIKE ?", "%"+listUpReq.DevEui+"%")
				}

				if listUpReq.Data != "" {
					upDb = upDb.Where("data LIKE ?", "%"+listUpReq.Data+"%")
				}

				if err = upDb.Count(&tableTotal).Error; err != nil {
					return upList, total, err
				} else {
					total += tableTotal
					tableTotals = append(tableTotals, int(tableTotal))
				}
			}

			for index, tableIndex := range tableIndexs {
				if tableTotals[index] > 0 {
					upDb := global.GVA_DB.Table(fmt.Sprintf("t_uplink_data_%d_%d", userId, tableIndex)).Model(&frame.Uplink{})

					if listUpReq.DevEui != "" {
						upDb = upDb.Where("dev_eui LIKE ?", "%"+listUpReq.DevEui+"%")
					}

					if listUpReq.Data != "" {
						upDb = upDb.Where("data LIKE ?", "%"+listUpReq.Data+"%")
					}
					upDb = upDb.Order("id desc")

					begin = end
					end = end + tableTotals[index]
					if (begin < offset) && (end > offset) {
						if end <= (offset + limit) {
							upDb = upDb.Limit(end - offset).Offset(offset - begin)
						} else {
							upDb = upDb.Limit(limit).Offset(offset - begin)
						}
					} else if (begin >= offset) && (begin < (offset + limit)) {
						if end <= (offset + limit) {
							upDb = upDb.Limit(int(tableTotals[index])).Offset(0)
						} else if end > (offset + limit) {
							upDb = upDb.Limit(offset + limit - begin).Offset(0)
						}
					} else {
						continue
					}

					if err = upDb.Find(&ups).Error; err != nil {
						return upList, total, err
					} else {
						for _, up := range ups {
							var listUpRsp response.ListUplinkResponse
							listUpRsp.Id = up.Id
							listUpRsp.DevEui = up.DevEui
							listUpRsp.NwkId = fmt.Sprintf("%04X", up.NwkId)
							listUpRsp.NwkAddr = fmt.Sprintf("%04X", up.NwkAddr)
							listUpRsp.GwId = up.GwId
							listUpRsp.Rssi = fmt.Sprintf("%d", up.Rssi)
							listUpRsp.Snr = fmt.Sprintf("%d", up.Snr)
							listUpRsp.Txp = fmt.Sprintf("%d", up.Txp)
							listUpRsp.FreqOffset = fmt.Sprintf("%d", up.FreqOffset)
							listUpRsp.Cnt = fmt.Sprintf("%d", up.Cnt)
							listUpRsp.Port = fmt.Sprintf("%d", up.Port)
							listUpRsp.Len = fmt.Sprintf("%d", len(up.Data)/2)
							if listUpReq.DataType == "1" {
								dataStr, _ := hex.DecodeString(up.Data)
								listUpRsp.Data = string(dataStr)
							} else {
								listUpRsp.Data = up.Data
							}
							listUpRsp.RouteInfos = up.RouteInfos
							listUpRsp.UplinkTime = up.UplinkTime.Format("2006-01-02 15:04:05")
							listUpRsp.TableIndex = tableIndex
							listUpRsp.DevType = "WAN"
							if up.DevMode == 0 {
								listUpRsp.DevMode = "CLASS A"
							} else {
								listUpRsp.DevMode = "CLASS C"
							}

							upList = append(upList, listUpRsp)
						}
					}
				}
			}
		}

		return upList, total, err
	}
}

func (us *UplinkService) ListAllUplink(expUpReq request.ExportAllUplinkRequest, userId uint) ([]response.ListUplinkResponse, error) {
	loc, _ := time.LoadLocation("Asia/Shanghai")
	now := time.Now().In(loc)
	nowIndex := int(now.Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 1
	var err error
	var ups []frame.Uplink
	var upList []response.ListUplinkResponse
	var tableIndexs []int

	if len(expUpReq.StartDate) == 0 {
		expUpReq.StartDate = now.Format("2006-01-02")
	}
	if len(expUpReq.EndDate) == 0 {
		expUpReq.EndDate = now.Format("2006-01-02")
	}
	if startDate, startDateErr := time.Parse("2006-01-02", expUpReq.StartDate); startDateErr != nil {
		return upList, fmt.Errorf("开始日期格式错误(%s)", startDateErr.Error())
	} else if endDate, endDateErr := time.Parse("2006-01-02", expUpReq.EndDate); endDateErr != nil {
		return upList, fmt.Errorf("结束日期格式错误(%s)", endDateErr.Error())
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
			upDb := global.GVA_DB.Table(fmt.Sprintf("t_uplink_data_%d_%d", userId, tableIndex)).Model(&frame.Uplink{})

			if expUpReq.DevEui != "" {
				upDb = upDb.Where("dev_eui LIKE ?", "%"+expUpReq.DevEui+"%")
			}

			if expUpReq.Data != "" {
				upDb = upDb.Where("data LIKE ?", "%"+expUpReq.Data+"%")
			}
			upDb = upDb.Order("id desc")

			if err = upDb.Find(&ups).Error; err != nil {
				return upList, err
			} else {
				for _, up := range ups {
					var listUpRsp response.ListUplinkResponse
					listUpRsp.Id = up.Id
					listUpRsp.DevEui = up.DevEui
					listUpRsp.NwkId = fmt.Sprintf("%04X", up.NwkId)
					listUpRsp.NwkAddr = fmt.Sprintf("%04X", up.NwkAddr)
					listUpRsp.GwId = up.GwId
					listUpRsp.Rssi = fmt.Sprintf("%d", up.Rssi)
					listUpRsp.Snr = fmt.Sprintf("%d", up.Snr)
					listUpRsp.Txp = fmt.Sprintf("%d", up.Txp)
					listUpRsp.FreqOffset = fmt.Sprintf("%d", up.FreqOffset)
					listUpRsp.Cnt = fmt.Sprintf("%d", up.Cnt)
					listUpRsp.Port = fmt.Sprintf("%d", up.Port)
					listUpRsp.Len = fmt.Sprintf("%d", len(up.Data)/2)
					listUpRsp.Data = up.Data
					listUpRsp.UplinkTime = up.UplinkTime.Format("2006-01-02 15:04:05")
					listUpRsp.TableIndex = tableIndex
					listUpRsp.DevType = "WAN"
					if up.DevMode == 0 {
						listUpRsp.DevMode = "CLASS A"
					} else {
						listUpRsp.DevMode = "CLASS C"
					}

					upList = append(upList, listUpRsp)
				}
			}
		}

		return upList, err
	}
}

func (us *UplinkService) ParseInfoList2Excel(infoList []response.ListUplinkResponse, filePath string) error {
	excel := excelize.NewFile()
	excel.SetSheetRow("Sheet1", "A1", &[]string{"上行时间", "终端EUI", "设备类型", "网络ID", "网络地址", "网关ID", "RSSI",
		"SNR", "发射功率", "频偏", "上行计数", "上行数据端口", "上行数据长度", "上行数据"})

	for i, up := range infoList {
		axis := fmt.Sprintf("A%d", i+2)
		excel.SetSheetRow("Sheet1", axis, &[]interface{}{
			up.UplinkTime,
			up.DevEui,
			up.DevType,
			up.NwkId,
			up.NwkAddr,
			up.GwId,
			up.Rssi,
			up.Snr,
			up.Txp,
			up.FreqOffset,
			up.Cnt,
			up.Port,
			up.Len,
			up.Data,
		})
	}

	err := excel.SaveAs(filePath)
	return err
}

func (us *UplinkService) DeleteUplink(delUpReq request.DeleteUplinkRequest, userId uint) error {
	var err error = nil

	if len(delUpReq.Ids) > 0 {
		if len(delUpReq.Ids) != len(delUpReq.TableIndexs) {
			err = fmt.Errorf("Id与TableIndex不相等(%d:%d)", len(delUpReq.Ids), len(delUpReq.TableIndexs))
		} else {
			idsLen := len(delUpReq.Ids)
			for i := 0; i < idsLen; i++ {
				global.GVA_DB.Table(fmt.Sprintf("t_uplink_data_%d_%d", userId, delUpReq.TableIndexs[i])).Delete(&[]frame.Uplink{}, "id = ?", delUpReq.Ids[i])
			}
		}
	} else if len(delUpReq.Day) > 0 {
		if day, dayError := strconv.Atoi(delUpReq.Day); (dayError != nil) || (day < 0) {
			err = fmt.Errorf("保留数据天数输入错误")
		} else {
			var content string
			loc, _ := time.LoadLocation("Asia/Shanghai")
			startIndex := int(time.Now().In(loc).Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 1
			for index := 90 - day; index > 0; index-- {
				if delUpReq.DevEui != "" {
					content = "DELETE FROM"
					if startIndex+index > 90 {
						content += fmt.Sprintf(" t_uplink_data_%d_%d WHERE dev_eui LIKE ?", userId, startIndex+index-90)
					} else {
						content += fmt.Sprintf(" t_uplink_data_%d_%d WHERE dev_eui LIKE ?", userId, startIndex+index)
					}
					if execErr := global.GVA_DB.Exec(content, "%"+delUpReq.DevEui+"%").Error; execErr != nil {
						global.GVA_LOG.Error(fmt.Sprintf("失败清空上行数据(%s)", content), zap.Error(execErr))
					} else {
						global.GVA_LOG.Debug(fmt.Sprintf("成功清空上行数据(%s)", content))
					}
				} else {
					content = "TRUNCATE TABLE"
					if startIndex+index > 90 {
						content += fmt.Sprintf(" t_uplink_data_%d_%d", userId, startIndex+index-90)
					} else {
						content += fmt.Sprintf(" t_uplink_data_%d_%d", userId, startIndex+index)
					}
					if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
						global.GVA_LOG.Error(fmt.Sprintf("失败清空上行数据(%s)", content), zap.Error(execErr))
					} else {
						global.GVA_LOG.Debug(fmt.Sprintf("成功清空上行数据(%s)", content))
					}
				}
			}
		}
	} else {
		err = fmt.Errorf("输入错误")
	}

	return err
}
