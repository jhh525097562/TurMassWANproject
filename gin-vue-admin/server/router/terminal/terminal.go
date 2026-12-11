package terminal

import (
	v1 "github.com/flipped-aurora/gin-vue-admin/server/api/v1"
	"github.com/gin-gonic/gin"
)

type TerminalRouter struct {
}

func (tr *TerminalRouter) InitTerminalRouter(router *gin.RouterGroup) {
	tmlRouterGroup := router.Group("terminal")
	api := v1.ApiGroupApp.TerminalApiGroup.TerminalApi
	{
		tmlRouterGroup.POST("add", api.AddTerminal)
		tmlRouterGroup.DELETE("delete", api.DeleteTerminal)
		tmlRouterGroup.PUT("update", api.UpdateTerminal)
		tmlRouterGroup.GET("get", api.GetTerminal)
		tmlRouterGroup.GET("list", api.ListTerminal)
		tmlRouterGroup.POST("downlink", api.DownlinkTerminal)
		tmlRouterGroup.POST("import", api.ImportTerminal)
		tmlRouterGroup.POST("export", api.ExportTerminal)
		tmlRouterGroup.GET("template", api.TemplateTerminal)
	}
}
