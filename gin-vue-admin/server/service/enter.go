package service

import (
	"github.com/flipped-aurora/gin-vue-admin/server/service/example"
	"github.com/flipped-aurora/gin-vue-admin/server/service/frame"
	"github.com/flipped-aurora/gin-vue-admin/server/service/gateway"
	"github.com/flipped-aurora/gin-vue-admin/server/service/system"
	"github.com/flipped-aurora/gin-vue-admin/server/service/terminal"
)

type ServiceGroup struct {
	SystemServiceGroup   system.ServiceGroup
	ExampleServiceGroup  example.ServiceGroup
	TerminalServiceGroup terminal.ServiceGroup
	GatewayServiceGroup  gateway.ServiceGroup
	FrameServiceGroup    frame.ServiceGroup
}

var ServiceGroupApp = new(ServiceGroup)
