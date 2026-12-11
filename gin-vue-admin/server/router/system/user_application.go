package system

import (
	v1 "github.com/flipped-aurora/gin-vue-admin/server/api/v1"
	"github.com/gin-gonic/gin"
)

type UserApplicationRouter struct {
}

func (uar *UserApplicationRouter) InitUserApplicationRouter(router *gin.RouterGroup) {
	UserApplicationRouterGroup := router.Group("user_application")
	api := v1.ApiGroupApp.SystemApiGroup.UserApplicationApi
	{
		UserApplicationRouterGroup.GET("get", api.GetUserApplication)
		UserApplicationRouterGroup.PUT("update", api.UpdateUserApplication)
	}
}
