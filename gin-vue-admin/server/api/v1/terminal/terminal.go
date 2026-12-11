package terminal

import (
	"errors"
	"fmt"
	"os"
	"strings"

	"github.com/flipped-aurora/gin-vue-admin/server/common"
	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal/request"
	terminalResponse "github.com/flipped-aurora/gin-vue-admin/server/model/terminal/response"
	"github.com/flipped-aurora/gin-vue-admin/server/utils"
	"github.com/gin-gonic/gin"
	"go.uber.org/zap"
)

type TerminalApi struct {
}

func (ta *TerminalApi) AddTerminal(ctx *gin.Context) {
	var tml terminal.Terminal
	var addTml request.AddTerminalRequest
	_ = ctx.ShouldBindJSON(&addTml)

	if len(addTml.RootKey) == 0 {
		addTml.RootKey = "00000000000000000000000000000000"
	}
	if err := addTml.Verify(); err != nil {
		response.FailWithMessage(err.Error(), ctx)
	} else {
		if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
			addTml.UserId = userId.(uint)
		}
		var getTmls []terminal.Terminal
		tml.DevEui = addTml.DevEui + fmt.Sprintf("%04X", addTml.UserId)
		tml.DevType = addTml.DevType
		tml.DevMode = addTml.DevMode
		tml.AddrMode = 1
		tml.SecurityMode = addTml.SecurityMode
		tml.RootKey = addTml.RootKey
		tml.RelatedId = addTml.RelatedId
		tml.Description = addTml.Description
		tml.UserId = addTml.UserId
		tml.WorId = addTml.WorId
		tmlDevAddrMax := uint(0)
		global.GVA_DB.Find(&getTmls)
		for _, getTml := range getTmls {
			tmlDevAddr := getTml.NwkAddr + (getTml.NwkId << 16)
			if tmlDevAddr > tmlDevAddrMax {
				tmlDevAddrMax = tmlDevAddr
			}
		}
		tmlDevAddrMax++
		tml.NwkAddr = tmlDevAddrMax & 0xFFFF
		tml.NwkId = (tmlDevAddrMax >> 16) & 0xFFFF

		if err = terminalService.AddTerminal(tml); err != nil {
			global.GVA_LOG.Error("创建失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("创建失败(%s)", err.Error()), ctx)
		} else {
			response.OkWithMessage("创建成功", ctx)
		}
	}
}

func (ta *TerminalApi) DeleteTerminal(ctx *gin.Context) {
	var delTmlReq request.DeleteTerminalRequest
	_ = ctx.ShouldBindJSON(&delTmlReq)

	if len(delTmlReq.DevEuis) == 0 {
		response.FailWithMessage("设备EUI为空", ctx)
	} else {
		devEuis := []string{}
		if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
			delTmlReq.UserId = userId.(uint)
		}
		for _, devEui := range delTmlReq.DevEuis {
			devEuis = append(devEuis, devEui+fmt.Sprintf("%04X", delTmlReq.UserId))
		}

		if err := terminalService.DeleteTerminal(devEuis); err != nil {
			global.GVA_LOG.Error("删除失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("删除失败(%s)", err.Error()), ctx)
		} else {
			response.OkWithMessage("删除成功", ctx)
		}
	}
}

func (ta *TerminalApi) UpdateTerminal(ctx *gin.Context) {
	var tml terminal.Terminal
	var getTml terminal.Terminal
	var updateTml request.AddTerminalRequest
	_ = ctx.ShouldBindJSON(&updateTml)

	if err := updateTml.Verify(); err != nil {
		response.FailWithMessage(err.Error(), ctx)
	} else {
		if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
			updateTml.UserId = userId.(uint)
		}

		if err = global.GVA_DB.Where("dev_eui = ?", updateTml.DevEui+fmt.Sprintf("%04X", updateTml.UserId)).First(&getTml).Error; err == nil {
			devModeFlag := getTml.DevMode != updateTml.DevMode
			tml.DevEui = updateTml.DevEui + fmt.Sprintf("%04X", updateTml.UserId)
			tml.DevType = updateTml.DevType
			tml.DevMode = updateTml.DevMode
			tml.AddrMode = updateTml.AddrMode
			tml.NwkId = getTml.NwkId
			tml.NwkAddr = getTml.NwkAddr
			tml.SecurityMode = updateTml.SecurityMode
			tml.RootKey = updateTml.RootKey
			tml.RelatedId = updateTml.RelatedId
			tml.Description = updateTml.Description
			tml.UserId = updateTml.UserId

			if err = terminalService.UpdateTerminal(tml); err != nil {
				global.GVA_LOG.Error("修改失败!", zap.Error(err))
				response.FailWithMessage(fmt.Sprintf("修改失败(%s)", err.Error()), ctx)
			} else {
				if devModeFlag {
					var tmljoinInfo terminal.TerminalJoinInfo
					if err = global.GVA_DB.Model(&terminal.TerminalJoinInfo{}).Where("dev_eui = ?", tml.DevEui).First(&tmljoinInfo).Error; err != nil {
						global.GVA_LOG.Error("修改失败!", zap.Error(err))
						response.FailWithMessage(fmt.Sprintf("修改失败(%s)", err.Error()), ctx)

						return
					} else {
						tmljoinInfo.DevMode = tml.DevMode
						global.GVA_DB.Save(&tmljoinInfo)
					}
				}
				data := fmt.Sprintf("{\"req_opt\":\"update_terminal\",\"dev_euis\":[\"%s\"]}", tml.DevEui)
				common.ExcDownlink.Process([]byte(data))

				response.OkWithMessage("修改成功", ctx)
			}
		} else {
			global.GVA_LOG.Error("修改失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("修改失败(%s)", err.Error()), ctx)
		}
	}
}

func (ta *TerminalApi) GetTerminal(ctx *gin.Context) {
	var getTmlReq request.GetTerminalRequest
	var getTmlRsp terminalResponse.GetTerminalResponse
	_ = ctx.ShouldBindQuery(&getTmlReq)
	if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
		getTmlReq.UserId = userId.(uint)
	}
	if tml, tmlJoinInfo, err := terminalService.GetTerminal(getTmlReq.DevEui + fmt.Sprintf("%04X", getTmlReq.UserId)); err != nil {
		global.GVA_LOG.Error(fmt.Sprintf("获取失败(%s)", err.Error()), zap.Error(err))
		response.FailWithMessage("获取失败", ctx)
	} else {
		getTmlRsp.DevEui = getTmlReq.DevEui
		getTmlRsp.DevType = tml.DevType
		getTmlRsp.DevMode = tml.DevMode
		getTmlRsp.AddrMode = tml.AddrMode
		getTmlRsp.SecurityMode = tml.SecurityMode
		getTmlRsp.RootKey = tml.RootKey
		getTmlRsp.RelatedId = tml.RelatedId
		getTmlRsp.Description = tml.Description
		getTmlRsp.GwId = tmlJoinInfo.GwId
		getTmlRsp.UserId = tml.UserId
		getTmlRsp.NwkId = fmt.Sprintf("%02X", tml.NwkId>>8)
		getTmlRsp.NwkAddr = fmt.Sprintf("%06X", ((tml.NwkId&0x00FF)<<16)+tml.NwkAddr)
		getTmlRsp.WorId = tml.WorId
		response.OkWithDetailed(getTmlRsp, "获取成功", ctx)
	}
}

func (ta *TerminalApi) ListTerminal(ctx *gin.Context) {
	var listTmlReq request.ListTerminalRequest
	_ = ctx.ShouldBindQuery(&listTmlReq)

	if listTmlReq.UserId == 1 {
		listTmlReq.UserId = 0
	}
	if err := utils.Verify(listTmlReq.PageInfo, utils.PageInfoVerify); err != nil {
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", err.Error()), ctx)
	} else if list, total, listErr := terminalService.ListTerminal(listTmlReq); listErr != nil {
		global.GVA_LOG.Error("获取失败!", zap.Error(listErr))
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", listErr.Error()), ctx)
	} else {
		response.OkWithDetailed(response.PageResult{
			List:     list,
			Total:    total,
			Page:     listTmlReq.Page,
			PageSize: listTmlReq.PageSize,
		}, "获取成功", ctx)
	}
}

func (ta *TerminalApi) DownlinkTerminal(ctx *gin.Context) {
	var downTmlReq request.DownlinkTerminalRequest
	_ = ctx.ShouldBindJSON(&downTmlReq)

	if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
		downTmlReq.UserId = userId.(uint)
	}
	err := downTmlReq.Verify()
	if downTmlReq.Disassociation == 0 {
		if err != nil {
			response.FailWithMessage(fmt.Sprintf("下行数据失败(%s)", err.Error()), ctx)
		} else if err = terminalService.DownlinkTerminal(downTmlReq); err != nil {
			global.GVA_LOG.Error("下行数据失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("下行数据失败(%s)", err.Error()), ctx)
		} else {
			if ((downTmlReq.DevType == 1) && ((downTmlReq.DevMode == "0") || (downTmlReq.DevMode == "CLASS A"))) ||
				((downTmlReq.DevType == 0) && (downTmlReq.DelayFlag == 1)) {
				response.OkWithMessage("下行缓存成功", ctx)
			} else {
				response.OkWithMessage("下行发送成功", ctx)
			}
		}
	} else {
		if err != nil {
			response.FailWithMessage(fmt.Sprintf("下线失败(%s)", err.Error()), ctx)
		} else if err = terminalService.DownlinkTerminal(downTmlReq); err != nil {
			global.GVA_LOG.Error("下线失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("下线失败(%s)", err.Error()), ctx)
		} else {
			global.GVA_LOG.Info(fmt.Sprintf("%s被踢下线", downTmlReq.DevEui))
			response.OkWithMessage("下线成功", ctx)
		}
	}
}

func (ta *TerminalApi) ImportTerminal(ctx *gin.Context) {
	var importTmlReq request.ImportTerminalRequest
	_ = ctx.ShouldBindQuery(&importTmlReq)

	if _, header, importErr := ctx.Request.FormFile("file"); importErr != nil {
		global.GVA_LOG.Error("接收文件失败!", zap.Error(importErr))
		response.FailWithMessage("接收文件失败", ctx)
	} else {
		fileName := fmt.Sprintf("./TerminalExcel_%d.xlsx", importTmlReq.UserId)
		_ = ctx.SaveUploadedFile(header, fileName)
		if msg, loadErr := ta.loadTerminal(importTmlReq.DevType, importTmlReq.UserId, fileName); loadErr != nil {
			global.GVA_LOG.Error(msg, zap.Error(loadErr))
			response.FailWithMessage(msg, ctx)
		} else {
			response.OkWithMessage("导入成功", ctx)
		}
		os.Remove(fileName)
	}
}

func (ta *TerminalApi) ExportTerminal(ctx *gin.Context) {
	var exportInfo terminalResponse.ExportInfo
	_ = ctx.ShouldBindJSON(&exportInfo)

	if strings.Index(exportInfo.FileName, "..") > -1 {
		response.FailWithMessage("包含非法字符", ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + exportInfo.FileName
		if err := terminalService.ParseInfoList2Excel(exportInfo.DevType, exportInfo.InfoList, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (ta *TerminalApi) TemplateTerminal(ctx *gin.Context) {
	fileName := ctx.Query("fileName")
	devType := ctx.Query("devType")

	if strings.Index(fileName, "..") > -1 {
		response.FailWithMessage("包含非法字符", ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + fileName
		if err := terminalService.TemplateExcel(devType, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (ta *TerminalApi) loadTerminal(devType, userId uint, fileName string) (string, error) {
	if tmls, err := terminalService.ParseExcel2InfoList(devType, userId, fileName); err != nil {
		return "加载数据失败!", err
	} else {
		var getTmls []terminal.Terminal
		errLog := ""
		tmlDevAddrMax := uint(0)
		global.GVA_DB.Find(&getTmls)
		for _, getTml := range getTmls {
			tmlDevAddr := getTml.NwkAddr + (getTml.NwkId << 16)
			if tmlDevAddr > tmlDevAddrMax {
				tmlDevAddrMax = tmlDevAddr
			}
		}

		for _, tml := range tmls {
			tml.AddrMode = 1
			if len(tml.RootKey) == 0 {
				tml.RootKey = "00000000000000000000000000000000"
			}
			tml.UserId = userId
			if err = tml.Verify(); err != nil {
				global.GVA_LOG.Error("创建失败!", zap.Error(err))
				errLog = errLog + fmt.Sprintf("%s:%s<br/>", tml.DevEui[:16], err.Error())
			} else {
				tmlDevAddrMax++
				tml.NwkAddr = tmlDevAddrMax & 0xFFFF
				tml.NwkId = (tmlDevAddrMax >> 16) & 0xFFFF

				if err = terminalService.AddTerminal(tml); err != nil {
					global.GVA_LOG.Error("创建失败!", zap.Error(err))
					errLog = errLog + fmt.Sprintf("%s:%s<br/>", tml.DevEui[:16], err.Error())
				}
			}
		}

		if errLog != "" {
			return errLog, errors.New("部分终端导入成功")
		} else {
			return "", nil
		}
	}
}
