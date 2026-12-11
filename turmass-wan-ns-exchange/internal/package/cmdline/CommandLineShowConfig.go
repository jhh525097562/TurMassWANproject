package cmdline

import (
	"fmt"
	"turmass-wan-ns-exchange/internal/package/config"
)

// CommandLineShowConfig
type CommandLineShowConfig struct {
	cfg *config.Config
}

// Execute
func (clsc *CommandLineShowConfig) Execute(buf string) {
	fmt.Println("服务配置为:")
	fmt.Println(*clsc.cfg)
}
