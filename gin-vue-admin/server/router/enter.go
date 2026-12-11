package router

import (
	"github.com/flipped-aurora/gin-vue-admin/server/router/example"
	"github.com/flipped-aurora/gin-vue-admin/server/router/frame"
	"github.com/flipped-aurora/gin-vue-admin/server/router/gateway"
	"github.com/flipped-aurora/gin-vue-admin/server/router/system"
	"github.com/flipped-aurora/gin-vue-admin/server/router/terminal"
)

type RouterGroup struct {
	System   system.RouterGroup
	Example  example.RouterGroup
	Terminal terminal.RouterGroup
	Gateway  gateway.RouterGroup
	Frame    frame.RouterGroup
}

var RouterGroupApp = new(RouterGroup)
