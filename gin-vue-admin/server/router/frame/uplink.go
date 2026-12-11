package frame

import (
	v1 "github.com/flipped-aurora/gin-vue-admin/server/api/v1"
	"github.com/gin-gonic/gin"
)

type UplinkRouter struct {
}

func (ur *UplinkRouter) InitUplinkRouter(router *gin.RouterGroup) {
	uplinkRouterGroup := router.Group("uplink")
	api := v1.ApiGroupApp.FrameApiGroup.UplinkApi
	{
		uplinkRouterGroup.GET("list", api.ListUplink)
		uplinkRouterGroup.POST("export", api.ExportUplink)
		uplinkRouterGroup.POST("exportAll", api.ExportAllUplink)
		uplinkRouterGroup.DELETE("delete", api.DeleteUplink)
	}
}
