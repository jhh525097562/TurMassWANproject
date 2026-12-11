package gateway

import (
	v1 "github.com/flipped-aurora/gin-vue-admin/server/api/v1"
	"github.com/gin-gonic/gin"
)

type GatewayRouter struct {
}

func (gr *GatewayRouter) InitGatewayRouter(router *gin.RouterGroup) {
	gwRouterGroup := router.Group("gateway")
	api := v1.ApiGroupApp.GatewayApiGroup.GatewayApi
	{
		gwRouterGroup.POST("add", api.AddGateway)
		gwRouterGroup.DELETE("delete", api.DeleteGateway)
		gwRouterGroup.PUT("update", api.UpdateGateway)
		gwRouterGroup.GET("get", api.GetGateway)
		gwRouterGroup.GET("list", api.ListGateway)
		gwRouterGroup.POST("downlink", api.DownlinkGateway)
		gwRouterGroup.POST("config", api.ConfigGateway)
		gwRouterGroup.POST("import", api.ImportGateway)
		gwRouterGroup.POST("export", api.ExportGateway)
		gwRouterGroup.GET("template", api.TemplateGateway)
	}
}
