package gateway

import (
	v1 "github.com/flipped-aurora/gin-vue-admin/server/api/v1"
	"github.com/gin-gonic/gin"
)

type GatewayProfileRouter struct {
}

func (gpr *GatewayProfileRouter) InitGatewayProfileRouter(router *gin.RouterGroup) {
	profileRouterGroup := router.Group("gateway_profile")
	api := v1.ApiGroupApp.GatewayApiGroup.GatewayProfileApi
	{
		profileRouterGroup.POST("add", api.AddGatewayProfile)
		profileRouterGroup.DELETE("delete", api.DeleteGatewayProfile)
		profileRouterGroup.PUT("update", api.UpdateGatewayProfile)
		profileRouterGroup.GET("get", api.GetGatewayProfile)
		profileRouterGroup.GET("list", api.ListGatewayProfile)
	}
}
