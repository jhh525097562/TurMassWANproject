// ConfigHandle
package log

var defaultLogConfigHandle *LogConfigHandle = nil

// LogConfigHandle
type LogConfigHandle struct {
}

// initCfg
func (handle *LogConfigHandle) initCfg(logFormat int, logOutput int, logLevel int) {
	setLog(logFormat, logOutput, logLevel)
}

// LogConfigHandle
func NewLogConfigHandle() *LogConfigHandle {
	if defaultLogConfigHandle == nil {
		defaultLogConfigHandle = &LogConfigHandle{}
	}
	return defaultLogConfigHandle
}
