package system

import (
	"fmt"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/system"
	appRsp "github.com/flipped-aurora/gin-vue-admin/server/model/system/response"
	"github.com/gin-gonic/gin"
	"go.uber.org/zap"
)

type UserApplicationApi struct {
}

func (uaa *UserApplicationApi) UpdateUserApplication(ctx *gin.Context) {
	var app system.UserApplication
	_ = ctx.ShouldBindJSON(&app)
	if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
		app.UserId = userId.(uint)
	}

	if err := app.Verify(); err != nil {
		response.FailWithMessage(err.Error(), ctx)
	} else {
		if err := userApplicationService.UpdateUserApplication(app); err != nil {
			global.GVA_LOG.Error("修改失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("修改失败(%s)", err.Error()), ctx)
		} else {
			response.OkWithMessage("修改成功", ctx)
		}
	}
}

func (uaa *UserApplicationApi) GetUserApplication(ctx *gin.Context) {
	var userInfo system.GetByUser
	_ = ctx.ShouldBindQuery(&userInfo)
	if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
		userInfo.UserId = userId.(uint)
	}

	if app, err := userApplicationService.GetUserApplication(userInfo.UserId); err != nil {
		global.GVA_LOG.Error(fmt.Sprintf("获取失败(%s)", err.Error()), zap.Error(err))
		response.FailWithMessage("获取失败", ctx)
	} else {
		response.OkWithDetailed(appRsp.UserApplicationResponse{app}, "获取成功", ctx)
	}
}
