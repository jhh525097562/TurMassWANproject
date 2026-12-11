package log

import (
	"errors"
	"os"
	"time"
	"turmass-wan-ns-exchange/internal/package/config"

	"github.com/sirupsen/logrus"
)

// EOutputType
type EOutputType int

const (
	EOutputStdout EOutputType = iota
)

// EFormatType
type EFormatType int

const (
	EFormatAscii EFormatType = iota
	EFormatJson
)

var logInitFlag bool = false

// LogInit
func LogInit(logFormat int, logOutput int, logLevel int, svrCfg *config.Config) error {
	if logInitFlag {
		return errors.New("Already inited")
	}
	cfg := NewLogConfigHandle()
	cfg.initCfg(logFormat, logOutput, logLevel)
	logInitFlag = true

	go refreshLogConfigFunc(svrCfg)

	return nil
}

// setLog
func setLog(logFormat int, logOutput int, logLevel int) {
	//fmt.Println("setlog", logcfg)

	// Log as JSON instead of the default ASCII formatter.
	format := EFormatType(logFormat)
	if format == EFormatJson {
		logrus.SetFormatter(&logrus.JSONFormatter{})
	} else if format == EFormatAscii {
		logrus.SetFormatter(&logrus.TextFormatter{})
	}

	// Output to stdout instead of the default stderr
	// Can be any io.Writer, see below for File example
	output := EOutputType(logOutput)
	if output == EOutputStdout {
		logrus.SetOutput(os.Stdout)
	}

	logrus.SetReportCaller(true)
	// Only log the warning severity or above.
	level := logrus.Level(logLevel)
	logrus.SetLevel(level)
}

// LogUnInit
func LogUnInit() {
	logInitFlag = false
}

// refreshLogConfigFunc
func refreshLogConfigFunc(svrCfg *config.Config) {
	logFormat, logOutput, logLevel := svrCfg.ChangedCfg.LogFormat, svrCfg.ChangedCfg.LogOutput, svrCfg.ChangedCfg.LogLevel
	for {
		if logInitFlag {
			if (logFormat != svrCfg.ChangedCfg.LogFormat) ||
				(logOutput != svrCfg.ChangedCfg.LogOutput) ||
				(logLevel != svrCfg.ChangedCfg.LogLevel) {
				logFormat, logOutput, logLevel = svrCfg.ChangedCfg.LogFormat, svrCfg.ChangedCfg.LogOutput, svrCfg.ChangedCfg.LogLevel
				setLog(logFormat, logOutput, logLevel)
			}
			time.Sleep(3 * 1000 * 1000 * 1000)
		} else {
			break
		}
	}
}
