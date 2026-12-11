package frame

import (
	"fmt"
	"strings"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame/request"
	uplinkResponse "github.com/flipped-aurora/gin-vue-admin/server/model/frame/response"
	"github.com/gin-gonic/gin"
	"go.uber.org/zap"
)

type UplinkApi struct {
}

func (ua *UplinkApi) ListUplink(ctx *gin.Context) {
	var listUpReq request.ListUplinkRequest
	_ = ctx.ShouldBindQuery(&listUpReq)
	userId, _ := ctx.Get("user_id")

	if list, total, listErr := uplinkService.ListUplink(listUpReq, userId.(uint)); listErr != nil {
		global.GVA_LOG.Error("获取失败!", zap.Error(listErr))
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", listErr.Error()), ctx)
	} else {
		response.OkWithDetailed(response.PageResult{
			List:     list,
			Total:    total,
			Page:     listUpReq.Page,
			PageSize: listUpReq.PageSize,
		}, "获取成功", ctx)
	}
}

func (ua *UplinkApi) ExportUplink(ctx *gin.Context) {
	var exportInfo uplinkResponse.UplinkExportInfo
	_ = ctx.ShouldBindJSON(&exportInfo)

	if strings.Index(exportInfo.FileName, "..") > -1 {
		response.FailWithMessage("包含非法字符", ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + exportInfo.FileName
		if err := uplinkService.ParseInfoList2Excel(exportInfo.InfoList, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (ua *UplinkApi) ExportAllUplink(ctx *gin.Context) {
	var expUpReq request.ExportAllUplinkRequest
	_ = ctx.ShouldBindJSON(&expUpReq)
	userId, _ := ctx.Get("user_id")

	if list, err := uplinkService.ListAllUplink(expUpReq, userId.(uint)); err != nil {
		global.GVA_LOG.Error("导出查询失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("导出查询失败(%s)", err.Error()), ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + expUpReq.FileName
		if err = uplinkService.ParseInfoList2Excel(list, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (ua *UplinkApi) DeleteUplink(ctx *gin.Context) {
	var delUpReq request.DeleteUplinkRequest
	_ = ctx.ShouldBindJSON(&delUpReq)
	userId, _ := ctx.Get("user_id")

	if err := uplinkService.DeleteUplink(delUpReq, userId.(uint)); err != nil {
		global.GVA_LOG.Error("删除失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("删除失败(%s)", err.Error()), ctx)
	} else {
		response.OkWithMessage("删除成功", ctx)
	}
}
