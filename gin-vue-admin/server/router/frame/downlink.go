package frame

import (
	v1 "github.com/flipped-aurora/gin-vue-admin/server/api/v1"
	"github.com/gin-gonic/gin"
)

type DownlinkRouter struct {
}

func (dr *DownlinkRouter) InitDownlinkRouter(router *gin.RouterGroup) {
	downlinkRouterGroup := router.Group("downlink")
	api := v1.ApiGroupApp.FrameApiGroup.DownlinkApi
	{
		downlinkRouterGroup.GET("list", api.ListDownlink)
		downlinkRouterGroup.POST("export", api.ExportDownlink)
		downlinkRouterGroup.POST("exportAll", api.ExportAllDownlink)
		downlinkRouterGroup.DELETE("delete", api.DeleteDownlink)
	}
}
