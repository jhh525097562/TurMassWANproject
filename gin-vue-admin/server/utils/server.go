package utils

import (
	"fmt"
	"runtime"
	"strings"
	"time"

	"github.com/shirou/gopsutil/v3/cpu"
	"github.com/shirou/gopsutil/v3/disk"
	"github.com/shirou/gopsutil/v3/mem"
)

const (
	B  = 1
	KB = 1024 * B
	MB = 1024 * KB
	GB = 1024 * MB
)

type Server struct {
	// Os       Os       `json:"os"`
	// Cpu      Cpu      `json:"cpu"`
	// Ram      Ram      `json:"ram"`
	// Disk     Disk     `json:"disk"`
	Gateway  GatewayTotalInfo  `json:"gateway"`
	Relay    RelayTotalInfo    `json:"relay"`
	Terminal TerminalTotalInfo `json:"terminal"`
	System   SystemTotalInfo   `json:"system"`
}

type Os struct {
	GOOS         string `json:"goos"`
	NumCPU       int    `json:"numCpu"`
	Compiler     string `json:"compiler"`
	GoVersion    string `json:"goVersion"`
	NumGoroutine int    `json:"numGoroutine"`
}

type Cpu struct {
	Cpus  []float64 `json:"cpus"`
	Cores int       `json:"cores"`
}

type Ram struct {
	UsedMB      int `json:"usedMb"`
	TotalMB     int `json:"totalMb"`
	UsedPercent int `json:"usedPercent"`
}

type Disk struct {
	UsedMB      int `json:"usedMb"`
	UsedGB      int `json:"usedGb"`
	TotalMB     int `json:"totalMb"`
	TotalGB     int `json:"totalGb"`
	UsedPercent int `json:"usedPercent"`
}

type GatewayTotalInfo struct {
	LanSum      int64 `json:"lan_sum"`
	WanSum      int64 `json:"wan_sum"`
	UplinkSum   int64 `json:"uplink_sum"`
	DownlinkSum int64 `json:"downlink_sum"`
}

type RelayTotalInfo struct {
	Sum         int `json:"sum"`
	UplinkSum   int `json:"uplink_sum"`
	DownlinkSum int `json:"downlink_sum"`
}

type TerminalTotalInfo struct {
	LanSum       int64 `json:"lan_sum"`
	LanSyncNum   int64 `json:"lan_sync_num"`
	LanAsyncNum  int64 `json:"lan_asyn_num"`
	WanSum       int64 `json:"wan_sum"`
	WanClassANum int64 `json:"wan_class_a_num"`
	WanClassCNum int64 `json:"wan_class_c_num"`
}

type SystemTotalInfo struct {
	Os          string `json:"os"`
	CpuNum      int    `json:"cpu_num"`
	CpuUsed     string `json:"cpu_used"`
	CpuUsedDesc string `json:"cpu_used_desc"`
	MemTotal    string `json:"mem_total"`
	MemUsed     string `json:"mem_used"`
	DiskTotal   string `json:"disk_total"`
	DiskUsed    string `json:"disk_used"`
}

//@author: [SliverHorn](https://github.com/SliverHorn)
//@function: InitCPU
//@description: OS信息
//@return: o Os, err error

func InitOS() (o Os) {
	o.GOOS = runtime.GOOS
	o.NumCPU = runtime.NumCPU()
	o.Compiler = runtime.Compiler
	o.GoVersion = runtime.Version()
	o.NumGoroutine = runtime.NumGoroutine()
	return o
}

//@author: [SliverHorn](https://github.com/SliverHorn)
//@function: InitCPU
//@description: CPU信息
//@return: c Cpu, err error

func InitCPU() (c Cpu, err error) {
	if cores, err := cpu.Counts(false); err != nil {
		return c, err
	} else {
		c.Cores = cores
	}
	if cpus, err := cpu.Percent(time.Duration(200)*time.Millisecond, true); err != nil {
		return c, err
	} else {
		c.Cpus = cpus
	}
	return c, nil
}

//@author: [SliverHorn](https://github.com/SliverHorn)
//@function: InitRAM
//@description: RAM信息
//@return: r Ram, err error

func InitRAM() (r Ram, err error) {
	if u, err := mem.VirtualMemory(); err != nil {
		return r, err
	} else {
		r.UsedMB = int(u.Used) / MB
		r.TotalMB = int(u.Total) / MB
		r.UsedPercent = int(u.UsedPercent)
	}
	return r, nil
}

//@author: [SliverHorn](https://github.com/SliverHorn)
//@function: InitDisk
//@description: 硬盘信息
//@return: d Disk, err error

func InitDisk() (d Disk, err error) {
	if u, err := disk.Usage("/"); err != nil {
		return d, err
	} else {
		d.UsedMB = int(u.Used) / MB
		d.UsedGB = int(u.Used) / GB
		d.TotalMB = int(u.Total) / MB
		d.TotalGB = int(u.Total) / GB
		d.UsedPercent = int(u.UsedPercent)
	}
	return d, nil
}

func GetSystemInfo() SystemTotalInfo {
	var total SystemTotalInfo
	var cpuUsedSum float64

	total.Os = runtime.GOOS
	total.CpuNum = runtime.NumCPU()
	if cpuUseds, err := cpu.Percent(time.Duration(400)*time.Millisecond, true); err == nil {
		total.CpuUsedDesc = "CPU占用率分别为:["
		for index, cpuUsed := range cpuUseds {
			cpuUsedSum += cpuUsed
			if cpuUsed == 0 {
				total.CpuUsedDesc += "0"
			} else {
				total.CpuUsedDesc += fmt.Sprintf("%.02f", cpuUsed)
			}
			if index != len(cpuUseds)-1 {
				total.CpuUsedDesc += ", "
			}
		}
		total.CpuUsed = fmt.Sprintf("%.02f%%", cpuUsedSum/float64(total.CpuNum))
		total.CpuUsedDesc += "]"
	}
	if memInfo, err := mem.VirtualMemory(); err == nil {
		memTotal := float32(memInfo.Total) / GB
		memUsed := float32(memInfo.Used) / GB
		total.MemTotal = float32ToString(memTotal)
		total.MemUsed = fmt.Sprintf("%s (%.02f%%)", float32ToString(memUsed), memUsed*100/memTotal)
	}
	if diskInfo, err := disk.Usage("/"); err == nil {
		diskTotal := float32(diskInfo.Total) / GB
		diskUsed := float32(diskInfo.Used) / GB
		total.DiskTotal = float32ToString(diskTotal)
		total.DiskUsed = fmt.Sprintf("%s (%.02f%%)", float32ToString(diskUsed), diskUsed*100/diskTotal)
	}

	return total
}

func float32ToString(num float32) string {
	numString := fmt.Sprintf("%.01f", num)
	if strings.HasSuffix(numString, ".0") {
		numString = numString[:len(numString)-2]
	}

	return numString
}
