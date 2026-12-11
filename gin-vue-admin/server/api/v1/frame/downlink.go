package frame

import (
	"fmt"
	"strings"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame/request"
	downlinkResponse "github.com/flipped-aurora/gin-vue-admin/server/model/frame/response"
	"github.com/gin-gonic/gin"
	"go.uber.org/zap"
)

type DownlinkApi struct {
}

func (da *DownlinkApi) ListDownlink(ctx *gin.Context) {
	var listDownReq request.ListDownlinkRequest
	_ = ctx.ShouldBindQuery(&listDownReq)
	userId, _ := ctx.Get("user_id")

	if list, total, listErr := downlinkService.ListDownlink(listDownReq, userId.(uint)); listErr != nil {
		global.GVA_LOG.Error("获取失败!", zap.Error(listErr))
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", listErr.Error()), ctx)
	} else {
		response.OkWithDetailed(response.PageResult{
			List:     list,
			Total:    total,
			Page:     listDownReq.Page,
			PageSize: listDownReq.PageSize,
		}, "获取成功", ctx)
	}
}

func (da *DownlinkApi) ExportDownlink(ctx *gin.Context) {
	var exportInfo downlinkResponse.DownlinkExportInfo
	_ = ctx.ShouldBindJSON(&exportInfo)

	if strings.Index(exportInfo.FileName, "..") > -1 {
		response.FailWithMessage("包含非法字符", ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + exportInfo.FileName
		if err := downlinkService.ParseInfoList2Excel(exportInfo.InfoList, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (da *DownlinkApi) ExportAllDownlink(ctx *gin.Context) {
	var expDownReq request.ExportAllDownlinkRequest
	_ = ctx.ShouldBindJSON(&expDownReq)
	userId, _ := ctx.Get("user_id")

	if list, err := downlinkService.ListAllDownlink(expDownReq, userId.(uint)); err != nil {
		global.GVA_LOG.Error("导出查询失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("导出查询失败(%s)", err.Error()), ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + expDownReq.FileName
		if err = downlinkService.ParseInfoList2Excel(list, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (da *DownlinkApi) DeleteDownlink(ctx *gin.Context) {
	var delDownReq request.DeleteDownlinkRequest
	_ = ctx.ShouldBindJSON(&delDownReq)
	userId, _ := ctx.Get("user_id")

	if err := downlinkService.DeleteDownlink(delDownReq, userId.(uint)); err != nil {
		global.GVA_LOG.Error("删除失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("删除失败(%s)", err.Error()), ctx)
	} else {
		response.OkWithMessage("删除成功", ctx)
	}
}
