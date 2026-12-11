package frame

import (
	v1 "github.com/flipped-aurora/gin-vue-admin/server/api/v1"
	"github.com/gin-gonic/gin"
)

type BroadcastRouter struct {
}

func (br *BroadcastRouter) InitBroadcastRouter(router *gin.RouterGroup) {
	broadcastRouterGroup := router.Group("broadcast")
	api := v1.ApiGroupApp.FrameApiGroup.BroadcastApi
	{
		broadcastRouterGroup.GET("list", api.ListBroadcast)
		broadcastRouterGroup.POST("export", api.ExportBroadcast)
		broadcastRouterGroup.POST("exportAll", api.ExportAllBroadcast)
		broadcastRouterGroup.DELETE("delete", api.DeleteBroadcast)
	}
}
