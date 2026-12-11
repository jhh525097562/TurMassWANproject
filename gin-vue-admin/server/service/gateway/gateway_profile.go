package gateway

import (
	"fmt"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway/request"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway/response"
)

type GatewayProfileService struct {
}

func (gps *GatewayProfileService) AddGatewayProfile(gwProf gateway.GatewayProfile) error {
	return global.GVA_DB.Create(&gwProf).Error
}

func (gps *GatewayProfileService) DeleteGatewayProfile(ids []int) error {
	return global.GVA_DB.Delete(&[]gateway.GatewayProfile{}, "id in ?", ids).Error
}

func (gps *GatewayProfileService) UpdateGatewayProfile(newGwProf gateway.GatewayProfile) error {
	return global.GVA_DB.Save(&newGwProf).Error
}

func (gps *GatewayProfileService) GetGatewayProfile(id int) (gateway.GatewayProfile, error) {
	var gwProf gateway.GatewayProfile

	err := global.GVA_DB.Where("id = ?", id).First(&gwProf).Error

	return gwProf, err
}

func (gps *GatewayProfileService) ListGatewayProfile(listGwProfReq request.ListGatewayProfileRequest) (list interface{}, total int64, err error) {
	var gwProfs []gateway.GatewayProfile
	var gwProfList []response.ListGatewayProfileResponse
	limit := listGwProfReq.PageInfo.PageSize
	offset := listGwProfReq.PageInfo.PageSize * (listGwProfReq.PageInfo.Page - 1)
	gwProfDb := global.GVA_DB.Model(&gateway.GatewayProfile{}).Where("user_id = ? Or user_id = ?", 1, listGwProfReq.UserId).Where("dev_type = ?", listGwProfReq.DevType)
	if listGwProfReq.UserId == 1 {
		gwProfDb = global.GVA_DB.Model(&gateway.GatewayProfile{}).Where("user_id = ?", 1)
	}

	if listGwProfReq.ProfileName != "" {
		gwProfDb = gwProfDb.Where("profile_name LIKE ?", "%"+listGwProfReq.ProfileName+"%")
	}

	err = gwProfDb.Count(&total).Error

	if err != nil {
		return gwProfList, total, err
	} else {
		err = gwProfDb.Limit(limit).Offset(offset).Order("profile_name").Find(&gwProfs).Error
	}
	for _, gwProf := range gwProfs {
		var listGwProfRsp response.ListGatewayProfileResponse
		listGwProfRsp.Id = gwProf.Id
		listGwProfRsp.ProfileName = gwProf.ProfileName
		listGwProfRsp.FreqMajor = gwProf.FreqMajor
		listGwProfRsp.FreqMinor = gwProf.FreqMinor
		listGwProfRsp.NwkNum = gwProf.NwkNum
		listGwProfRsp.TddNum = gwProf.TddNum
		if gwProf.SlotCfg == "1011" {
			listGwProfRsp.SlotCfg = "BCN+UP+DOWN"
		} else if gwProf.SlotCfg == "1110" {
			listGwProfRsp.SlotCfg = "BCN+BRD+UP"
		} else if gwProf.SlotCfg == "1100" {
			listGwProfRsp.SlotCfg = "BCN+BRD"
		} else if gwProf.SlotCfg == "1010" {
			listGwProfRsp.SlotCfg = "BCN+UP"
		} else if gwProf.SlotCfg == "1001" {
			listGwProfRsp.SlotCfg = "BCN+DOWN"
		} else if gwProf.SlotCfg == "1000" {
			listGwProfRsp.SlotCfg = "BCN"
		} else {
			listGwProfRsp.SlotCfg = "BCN+BRD+UP+DOWN"
		}
		listGwProfRsp.RateNum = gwProf.RateNum
		listGwProfRsp.RateCfgs = []response.RateCfgProfileList{{gwProf.RateMode1, gwProf.UplinkLen1, gwProf.DownlinkLen1}}
		if gwProf.RateMode1 < 7 {
			listGwProfRsp.RateCfgDesc = fmt.Sprintf("速率模式%d/上行%d/下行%d", gwProf.RateMode1+5, gwProf.UplinkLen1, gwProf.DownlinkLen1)
		} else {
			listGwProfRsp.RateCfgDesc = fmt.Sprintf("速率模式18/上行%d/下行%d", gwProf.UplinkLen1, gwProf.DownlinkLen1)
		}
		if gwProf.RateNum > 1 {
			listGwProfRsp.RateCfgs = append(listGwProfRsp.RateCfgs, response.RateCfgProfileList{gwProf.RateMode2, gwProf.UplinkLen2, gwProf.DownlinkLen2})
			if gwProf.RateMode2 < 7 {
				listGwProfRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式%d/上行%d/下行%d", gwProf.RateMode2+5, gwProf.UplinkLen2, gwProf.DownlinkLen2)
			} else {
				listGwProfRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式18/上行%d/下行%d", gwProf.UplinkLen2, gwProf.DownlinkLen2)
			}
		}
		if gwProf.RateNum > 2 {
			listGwProfRsp.RateCfgs = append(listGwProfRsp.RateCfgs, response.RateCfgProfileList{gwProf.RateMode3, gwProf.UplinkLen3, gwProf.DownlinkLen3})
			if gwProf.RateMode3 < 7 {
				listGwProfRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式%d/上行%d/下行%d", gwProf.RateMode3+5, gwProf.UplinkLen3, gwProf.DownlinkLen3)
			} else {
				listGwProfRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式18/上行%d/下行%d", gwProf.UplinkLen3, gwProf.DownlinkLen3)
			}
		}
		if gwProf.RateNum > 3 {
			listGwProfRsp.RateCfgs = append(listGwProfRsp.RateCfgs, response.RateCfgProfileList{gwProf.RateMode4, gwProf.UplinkLen4, gwProf.DownlinkLen4})
			if gwProf.RateMode4 < 7 {
				listGwProfRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式%d/上行%d/下行%d", gwProf.RateMode4+5, gwProf.UplinkLen4, gwProf.DownlinkLen4)
			} else {
				listGwProfRsp.RateCfgDesc += fmt.Sprintf("<br>速率模式18/上行%d/下行%d", gwProf.UplinkLen4, gwProf.DownlinkLen4)
			}
		}
		listGwProfRsp.UserId = gwProf.UserId

		gwProfList = append(gwProfList, listGwProfRsp)
	}

	return gwProfList, total, err
}
