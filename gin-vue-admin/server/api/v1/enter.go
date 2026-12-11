package v1

import (
	"github.com/flipped-aurora/gin-vue-admin/server/api/v1/example"
	"github.com/flipped-aurora/gin-vue-admin/server/api/v1/frame"
	"github.com/flipped-aurora/gin-vue-admin/server/api/v1/gateway"
	"github.com/flipped-aurora/gin-vue-admin/server/api/v1/system"
	"github.com/flipped-aurora/gin-vue-admin/server/api/v1/terminal"
)

type ApiGroup struct {
	SystemApiGroup   system.ApiGroup
	ExampleApiGroup  example.ApiGroup
	TerminalApiGroup terminal.ApiGroup
	GatewayApiGroup  gateway.ApiGroup
	FrameApiGroup    frame.ApiGroup
}

var ApiGroupApp = new(ApiGroup)
