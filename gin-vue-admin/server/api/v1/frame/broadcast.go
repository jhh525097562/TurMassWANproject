package frame

import (
	"fmt"
	"strings"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/frame/request"
	broadcastResponse "github.com/flipped-aurora/gin-vue-admin/server/model/frame/response"
	"github.com/flipped-aurora/gin-vue-admin/server/utils"
	"github.com/gin-gonic/gin"
	"go.uber.org/zap"
)

type BroadcastApi struct {
}

func (ba *BroadcastApi) ListBroadcast(ctx *gin.Context) {
	var listBrdReq request.ListBroadcastRequest
	_ = ctx.ShouldBindQuery(&listBrdReq)
	userId, _ := ctx.Get("user_id")

	if err := utils.Verify(listBrdReq.PageInfo, utils.PageInfoVerify); err != nil {
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", err.Error()), ctx)
	} else if list, total, listErr := broadcastService.ListBroadcast(listBrdReq, userId.(uint)); listErr != nil {
		global.GVA_LOG.Error("获取失败!", zap.Error(listErr))
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", listErr.Error()), ctx)
	} else {
		response.OkWithDetailed(response.PageResult{
			List:     list,
			Total:    total,
			Page:     listBrdReq.Page,
			PageSize: listBrdReq.PageSize,
		}, "获取成功", ctx)
	}
}

func (ba *BroadcastApi) ExportBroadcast(ctx *gin.Context) {
	var exportInfo broadcastResponse.BroadcastExportInfo
	_ = ctx.ShouldBindJSON(&exportInfo)

	if strings.Index(exportInfo.FileName, "..") > -1 {
		response.FailWithMessage("包含非法字符", ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + exportInfo.FileName
		if err := broadcastService.ParseInfoList2Excel(exportInfo.InfoList, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (ba *BroadcastApi) ExportAllBroadcast(ctx *gin.Context) {
	var expBrdReq request.ExportAllBroadcastRequest
	_ = ctx.ShouldBindJSON(&expBrdReq)
	userId, _ := ctx.Get("user_id")

	if list, err := broadcastService.ListAllBroadcast(expBrdReq, userId.(uint)); err != nil {
		global.GVA_LOG.Error("导出查询失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("导出查询失败(%s)", err.Error()), ctx)
	} else {
		filePath := global.GVA_CONFIG.Excel.Dir + expBrdReq.FileName
		if err = broadcastService.ParseInfoList2Excel(list, filePath); err != nil {
			global.GVA_LOG.Error("转换Excel失败!", zap.Error(err))
			response.FailWithMessage("转换Excel失败", ctx)
		} else {
			ctx.Writer.Header().Add("success", "true")
			ctx.File(filePath)
		}
	}
}

func (ba *BroadcastApi) DeleteBroadcast(ctx *gin.Context) {
	var delBrdReq request.DeleteBroadcastRequest
	_ = ctx.ShouldBindJSON(&delBrdReq)
	userId, _ := ctx.Get("user_id")

	if err := broadcastService.DeleteBroadcast(delBrdReq, userId.(uint)); err != nil {
		global.GVA_LOG.Error("删除失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("删除失败(%s)", err.Error()), ctx)
	} else {
		response.OkWithMessage("删除成功", ctx)
	}
}
