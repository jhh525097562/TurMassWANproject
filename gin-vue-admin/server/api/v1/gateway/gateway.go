package gateway

import (
	"errors"
	"fmt"
	"os"
	"strings"
	"time"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway/request"
	gatewayResponse "github.com/flipped-aurora/gin-vue-admin/server/model/gateway/response"
	"github.com/flipped-aurora/gin-vue-admin/server/utils"
	"github.com/gin-gonic/gin"
	"go.uber.org/zap"
)

type GatewayApi struct {
}

func (ga *GatewayApi) AddGateway(ctx *gin.Context) {
	var addGw request.AddGatewayRequest
	_ = ctx.ShouldBindJSON(&addGw)

	var gw gateway.Gateway
	if err := addGw.Verify(); err != nil {
		response.FailWithMessage(err.Error(), ctx)
	} else {
		if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
			addGw.UserId = userId.(uint)
		}

		slots := [][3]uint{{addGw.RateCfgs[0].RateMode, addGw.RateCfgs[0].UplinkLen, addGw.RateCfgs[0].DownlinkLen}}
		gw.GwId = addGw.GwId
		gw.DevType = addGw.DevType
		gw.FreqMajor = addGw.FreqMajor
		gw.FreqMinor = addGw.FreqMinor
		gw.NwkNum = addGw.NwkNum
		gw.SlotCfg = addGw.SlotCfgValue
		gw.TddNum = addGw.TddNum
		gw.GpsEnable = addGw.GpsEnable
		gw.RateNum = addGw.RateNum
		gw.RateMode1 = addGw.RateCfgs[0].RateMode
		gw.UplinkLen1 = addGw.RateCfgs[0].UplinkLen
		gw.DownlinkLen1 = addGw.RateCfgs[0].DownlinkLen
		if addGw.RateNum > 1 {
			gw.RateMode2 = addGw.RateCfgs[1].RateMode
			gw.UplinkLen2 = addGw.RateCfgs[1].UplinkLen
			gw.DownlinkLen2 = addGw.RateCfgs[1].DownlinkLen
			slots = append(slots, [3]uint{addGw.RateCfgs[1].RateMode, addGw.RateCfgs[1].UplinkLen, addGw.RateCfgs[1].DownlinkLen})
		}
		if addGw.RateNum > 2 {
			gw.RateMode3 = addGw.RateCfgs[2].RateMode
			gw.UplinkLen3 = addGw.RateCfgs[2].UplinkLen
			gw.DownlinkLen3 = addGw.RateCfgs[2].DownlinkLen
			slots = append(slots, [3]uint{addGw.RateCfgs[2].RateMode, addGw.RateCfgs[2].UplinkLen, addGw.RateCfgs[2].DownlinkLen})
		}
		if addGw.RateNum > 3 {
			gw.RateMode4 = addGw.RateCfgs[3].RateMode
			gw.UplinkLen4 = addGw.RateCfgs[3].UplinkLen
			gw.DownlinkLen4 = addGw.RateCfgs[3].DownlinkLen
			slots = append(slots, [3]uint{addGw.RateCfgs[3].RateMode, addGw.RateCfgs[3].UplinkLen, addGw.RateCfgs[3].DownlinkLen})
		}
		gw.Description = addGw.Description
		gw.UserId = addGw.UserId

		if gw.FrameLen, err = global.WanFrameLenCalculate(slots, gw.SlotCfg, gw.TddNum); err != nil {
			global.GVA_LOG.Error("创建失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("创建失败(%s)", err.Error()), ctx)
		} else if err = gatewayService.AddGateway(gw); err != nil {
			global.GVA_LOG.Error("创建失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("创建失败(%s)", err.Error()), ctx)
		} else {
			response.OkWithMessage("创建成功", ctx)
		}
	}
}

func (ga *GatewayApi) DeleteGateway(ctx *gin.Context) {
	var delGwReq request.DeleteGatewayRequest
	_ = ctx.ShouldBindJSON(&delGwReq)

	if len(delGwReq.GwIds) == 0 {
		response.FailWithMessage("网关ID为空", ctx)
	} else if err := gatewayService.DeleteGateway(delGwReq.GwIds); err != nil {
		global.GVA_LOG.Error("删除失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("删除失败(%s)", err.Error()), ctx)
	} else {
		response.OkWithMessage("删除成功", ctx)
	}
}

func (ga *GatewayApi) UpdateGateway(ctx *gin.Context) {
	var gw gateway.Gateway
	var updateGw request.AddGatewayRequest
	_ = ctx.ShouldBindJSON(&updateGw)

	if err := updateGw.Verify(); err != nil {
		response.FailWithMessage(err.Error(), ctx)
	} else {
		if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
			updateGw.UserId = userId.(uint)
		}
		gw.GwId = updateGw.GwId

		slots := [][3]uint{{updateGw.RateCfgs[0].RateMode, updateGw.RateCfgs[0].UplinkLen, updateGw.RateCfgs[0].DownlinkLen}}
		gw.DevType = updateGw.DevType
		gw.FreqMajor = updateGw.FreqMajor
		gw.FreqMinor = updateGw.FreqMinor
		gw.NwkNum = updateGw.NwkNum
		gw.SlotCfg = updateGw.SlotCfgValue
		gw.TddNum = updateGw.TddNum
		gw.GpsEnable = updateGw.GpsEnable
		gw.RateNum = updateGw.RateNum
		gw.RateMode1 = updateGw.RateCfgs[0].RateMode
		gw.UplinkLen1 = updateGw.RateCfgs[0].UplinkLen
		gw.DownlinkLen1 = updateGw.RateCfgs[0].DownlinkLen
		if updateGw.RateNum > 1 {
			gw.RateMode2 = updateGw.RateCfgs[1].RateMode
			gw.UplinkLen2 = updateGw.RateCfgs[1].UplinkLen
			gw.DownlinkLen2 = updateGw.RateCfgs[1].DownlinkLen
			slots = append(slots, [3]uint{updateGw.RateCfgs[1].RateMode, updateGw.RateCfgs[1].UplinkLen, updateGw.RateCfgs[1].DownlinkLen})
		}
		if updateGw.RateNum > 2 {
			gw.RateMode3 = updateGw.RateCfgs[2].RateMode
			gw.UplinkLen3 = updateGw.RateCfgs[2].UplinkLen
			gw.DownlinkLen3 = updateGw.RateCfgs[2].DownlinkLen
			slots = append(slots, [3]uint{updateGw.RateCfgs[2].RateMode, updateGw.RateCfgs[2].UplinkLen, updateGw.RateCfgs[2].DownlinkLen})
		}
		if updateGw.RateNum > 3 {
			gw.RateMode4 = updateGw.RateCfgs[3].RateMode
			gw.UplinkLen4 = updateGw.RateCfgs[3].UplinkLen
			gw.DownlinkLen4 = updateGw.RateCfgs[3].DownlinkLen
			slots = append(slots, [3]uint{updateGw.RateCfgs[3].RateMode, updateGw.RateCfgs[3].UplinkLen, updateGw.RateCfgs[3].DownlinkLen})
		}
		gw.Description = updateGw.Description
		gw.UserId = updateGw.UserId
		if gw.FrameLen, err = global.WanFrameLenCalculate(slots, gw.SlotCfg, gw.TddNum); err != nil {
			global.GVA_LOG.Error("修改失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("修改失败(%s)", err.Error()), ctx)
			return
		}

		if err = gatewayService.UpdateGateway(gw); err != nil {
			global.GVA_LOG.Error("修改失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("修改失败(%s)", err.Error()), ctx)
		} else {
			response.OkWithMessage("修改成功", ctx)
		}
	}
}

func (ga *GatewayApi) GetGateway(ctx *gin.Context) {
	var getGwReq request.GetGatewayRequest
	var getGwRsp gatewayResponse.GetGatewayResponse
	_ = ctx.ShouldBindQuery(&getGwReq)

	if gw, err := gatewayService.GetGateway(getGwReq.GwId); err != nil {
		global.GVA_LOG.Error("获取失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", err.Error()), ctx)
	} else {
		getGwRsp.GwId = gw.GwId
		getGwRsp.DevType = gw.DevType
		getGwRsp.FreqMajor = gw.FreqMajor
		getGwRsp.FreqMinor = gw.FreqMinor
		getGwRsp.NwkNum = gw.NwkNum
		if gw.SlotCfg == "" {
			getGwRsp.SlotCfgValue = "1111"
		} else {
			getGwRsp.SlotCfgValue = gw.SlotCfg
		}
		getGwRsp.TddNum = gw.TddNum
		getGwRsp.GpsEnable = gw.GpsEnable
		getGwRsp.RateNum = gw.RateNum
		getGwRsp.RateCfgs = []gatewayResponse.RateCfgResponse{{gw.RateMode1, gw.UplinkLen1, gw.DownlinkLen1}}
		if gw.RateNum > 1 {
			getGwRsp.RateCfgs = append(getGwRsp.RateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode2, gw.UplinkLen2, gw.DownlinkLen2})
		}
		if gw.RateNum > 2 {
			getGwRsp.RateCfgs = append(getGwRsp.RateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode3, gw.UplinkLen3, gw.DownlinkLen3})
		}
		if gw.RateNum > 3 {
			getGwRsp.RateCfgs = append(getGwRsp.RateCfgs, gatewayResponse.RateCfgResponse{gw.RateMode4, gw.UplinkLen4, gw.DownlinkLen4})
		}
		getGwRsp.Description = gw.Description
		getGwRsp.UserId = gw.UserId

		response.OkWithDetailed(getGwRsp, "获取成功", ctx)
	}
}

func (ga *GatewayApi) ListGateway(ctx *gin.Context) {
	var listGwReq request.ListGatewayRequest
	_ = ctx.ShouldBindQuery(&listGwReq)

	if listGwReq.UserId == 1 {
		listGwReq.UserId = 0
	}
	if err := utils.Verify(listGwReq.PageInfo, utils.PageInfoVerify); err != nil {
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", err.Error()), ctx)
	} else if list, total, listErr := gatewayService.ListGateway(listGwReq); listErr != nil {
		global.GVA_LOG.Error("获取失败!", zap.Error(listErr))
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", listErr.Error()), ctx)
	} else {
		response.OkWithDetailed(response.PageResult{
			List:     list,
			Total:    total,
			Page:     listGwReq.Page,
			PageSize: listGwReq.PageSize,
		}, "获取成功", ctx)
	}
}

func (ga *GatewayApi) DownlinkGateway(ctx *gin.Context) {
	var downGwReq request.DownlinkGatewayRequest
	_ = ctx.ShouldBindJSON(&downGwReq)

	err := downGwReq.Verify()
	if (len(downGwReq.TestMode) > 0) || (len(downGwReq.ScanMode) > 0) {
		if err != nil {
			response.FailWithMessage(fmt.Sprintf("操作失败(%s)", err.Error()), ctx)
		} else if err = gatewayService.DownlinkGateway(downGwReq); err != nil {
			global.GVA_LOG.Error("操作失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("操作失败(%s)", err.Error()), ctx)
		} else {
			time.Sleep(time.Millisecond * 10)
			response.OkWithMessage("操作成功", ctx)
		}
	} else {
		if err != nil {
			response.FailWithMessage(fmt.Sprintf("广播数据失败(%s)", err.Error()), ctx)
		} else if err = gatewayService.DownlinkGateway(downGwReq); err != nil {
			global.GVA_LOG.Error("广播数据失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("广播数据失败(%s)", err.Error()), ctx)
		} else {
			response.OkWithMessage("广播数据成功", ctx)
		}
	}
}

func (ga *GatewayApi) ConfigGateway(ctx *gin.Context) {
	var cfgGwReq request.ConfigGatewayRequest
	_ = ctx.ShouldBindJSON(&cfgGwReq)

	if err := gatewayService.ConfigGateway(cfgGwReq); err != nil {
		global.GVA_LOG.Error("推送配置失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("推送配置失败(%s)", err.Error()), ctx)
	} else {
		response.OkWithMessage("推送配置成功", ctx)
	}
}

func (ga *GatewayApi) ImportGateway(ctx *gin.Context) {
	var importGwReq request.ImportGatewayRequest
	_ = ctx.ShouldBindQuery(&importGwReq)

	if _, header, importErr := ctx.Request.FormFile("file"); importErr != nil {
		global.GVA_LOG.Error("接收文件失败!", zap.Error(importErr))
		response.FailWithMessage("接收文件失败", ctx)
	} else {
		fileName := fmt.Sprintf("./GatewayExcel_%d.xlsx", importGwReq.UserId)
		_ = ctx.SaveUploadedFile(header, fileName)
		if msg, loadErr := ga.loadGateway(importGwReq.DevType, importGwReq.UserId, fileName); loadErr != nil {
			global.GVA_LOG.Error(msg, zap.Error(loadErr))
			response.FailWithMessage(msg, ctx)
		} else {
			response.OkWithMessage("导入成功", ctx)
		}
		os.Remove(fileName)
	}
}

func (ga *GatewayApi) ExportGateway(ctx *gin.Context) {
	var exportInfo gatewayResponse.ExportInfo
	_ = ctx.ShouldBindJSON(&exportInfo)

	if strings.Index(exportInfo.FileName, "..") > -1 {
		response.FailWithMessage("包含非法字符", ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + exportInfo.FileName
		if err := gatewayService.ParseInfoList2Excel(exportInfo.DevType, exportInfo.InfoList, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (ga *GatewayApi) TemplateGateway(ctx *gin.Context) {
	fileName := ctx.Query("fileName")
	devType := ctx.Query("devType")

	if strings.Index(fileName, "..") > -1 {
		response.FailWithMessage("包含非法字符", ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + fileName
		if err := gatewayService.TemplateExcel(devType, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (ga *GatewayApi) loadGateway(devType, userId uint, fileName string) (string, error) {
	if gws, err := gatewayService.ParseExcel2InfoListWan(userId, fileName); err != nil {
		return "加载数据失败!", err
	} else {
		errLog := ""
		for _, gw := range gws {
			gw.UserId = userId
			gw.GpsEnable = 1
			if err = gw.Verify(); err != nil {
				global.GVA_LOG.Error("创建失败!", zap.Error(err))
				errLog = errLog + fmt.Sprintf("%s:%s<br/>", gw.GwId, err.Error())
			} else {
				if err = gatewayService.AddGateway(gw); err != nil {
					global.GVA_LOG.Error("创建失败!", zap.Error(err))
					errLog = errLog + fmt.Sprintf("%s:%s<br/>", gw.GwId, err.Error())
				}
			}
		}

		if errLog != "" {
			return errLog, errors.New("部分网关导入成功")
		} else {
			return "", nil
		}
	}
}
