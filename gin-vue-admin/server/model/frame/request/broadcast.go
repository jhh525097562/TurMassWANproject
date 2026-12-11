package request

import (
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/request"
)

type ListBroadcastRequest struct {
	request.PageInfo
	StartDate string `json:"start_date" form:"start_date"`
	EndDate   string `json:"end_date" form:"end_date"`
	GwId      string `json:"gw_id" form:"gw_id"`
	Data      string `json:"data" form:"data"`
	DataType  string `json:"data_type" form:"data_type"`
	OrderKey  string `json:"orderKey" form:"orderKey"` // 排序
	Desc      bool   `json:"desc" form:"desc"`         // 排序方式:升序false(默认)|降序true
}

type DeleteBroadcastRequest struct {
	Ids  []uint `json:"ids" form:"ids"`
	Day  string `json:"day" form:"day"`
	GwId string `json:"gw_id" form:"gw_id"`
}

type ExportAllBroadcastRequest struct {
	StartDate string `json:"start_date" form:"start_date"`
	EndDate   string `json:"end_date" form:"end_date"`
	GwId      string `json:"gw_id" form:"gw_id"`
	Data      string `json:"data" form:"data"`
	OrderKey  string `json:"orderKey" form:"orderKey"`
	Desc      bool   `json:"desc" form:"desc"`
	FileName  string `json:"fileName" form:"fileName"`
}
