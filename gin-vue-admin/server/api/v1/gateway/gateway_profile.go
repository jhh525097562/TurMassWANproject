package gateway

import (
	"fmt"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/response"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway/request"
	gatewayProfileResponse "github.com/flipped-aurora/gin-vue-admin/server/model/gateway/response"
	"github.com/flipped-aurora/gin-vue-admin/server/utils"
	"github.com/gin-gonic/gin"
	"go.uber.org/zap"
)

type GatewayProfileApi struct {
}

func (gpa *GatewayProfileApi) AddGatewayProfile(ctx *gin.Context) {
	var gwProf gateway.GatewayProfile
	var addGwProf request.AddGatewayProfileRequest
	_ = ctx.ShouldBindJSON(&addGwProf)

	if err := addGwProf.Verify(); err != nil {
		response.FailWithMessage(err.Error(), ctx)
	} else {
		if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
			addGwProf.UserId = userId.(uint)
		}

		gwProf.ProfileName = addGwProf.ProfileName
		gwProf.DevType = addGwProf.DevType
		gwProf.FreqMajor = addGwProf.FreqMajor
		gwProf.FreqMinor = addGwProf.FreqMinor
		gwProf.NwkNum = addGwProf.NwkNum
		gwProf.SlotCfg = addGwProf.SlotCfgValue
		gwProf.TddNum = addGwProf.TddNum
		gwProf.RateNum = addGwProf.RateNum
		gwProf.RateMode1 = addGwProf.RateCfgs[0].RateMode
		gwProf.UplinkLen1 = addGwProf.RateCfgs[0].UplinkLen
		gwProf.DownlinkLen1 = addGwProf.RateCfgs[0].DownlinkLen
		if addGwProf.RateNum > 1 {
			gwProf.RateMode2 = addGwProf.RateCfgs[1].RateMode
			gwProf.UplinkLen2 = addGwProf.RateCfgs[1].UplinkLen
			gwProf.DownlinkLen2 = addGwProf.RateCfgs[1].DownlinkLen
		}
		if addGwProf.RateNum > 2 {
			gwProf.RateMode3 = addGwProf.RateCfgs[2].RateMode
			gwProf.UplinkLen3 = addGwProf.RateCfgs[2].UplinkLen
			gwProf.DownlinkLen3 = addGwProf.RateCfgs[2].DownlinkLen
		}
		if addGwProf.RateNum > 3 {
			gwProf.RateMode4 = addGwProf.RateCfgs[3].RateMode
			gwProf.UplinkLen4 = addGwProf.RateCfgs[3].UplinkLen
			gwProf.DownlinkLen4 = addGwProf.RateCfgs[3].DownlinkLen
		}
		gwProf.UserId = addGwProf.UserId

		if err = gatewayProfileService.AddGatewayProfile(gwProf); err != nil {
			global.GVA_LOG.Error("创建失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("创建失败(%s)", err.Error()), ctx)
		} else {
			response.OkWithMessage("创建成功", ctx)
		}
	}
}

func (gpa *GatewayProfileApi) DeleteGatewayProfile(ctx *gin.Context) {
	var delGwProf request.DeleteGatewayProfileRequest
	_ = ctx.ShouldBindJSON(&delGwProf)

	if err := gatewayProfileService.DeleteGatewayProfile(delGwProf.Ids); err != nil {
		global.GVA_LOG.Error("删除失败!", zap.Error(err))
		response.FailWithMessage(fmt.Sprintf("删除失败(%s)", err.Error()), ctx)
	} else {
		response.OkWithMessage("删除成功", ctx)
	}
}

func (gpa *GatewayProfileApi) UpdateGatewayProfile(ctx *gin.Context) {
	var gwProf gateway.GatewayProfile
	var updateGwProf request.AddGatewayProfileRequest
	_ = ctx.ShouldBindJSON(&updateGwProf)

	if err := updateGwProf.Verify(); err != nil {
		response.FailWithMessage(err.Error(), ctx)
	} else {
		if userId, _ := ctx.Get("user_id"); userId.(uint) != 1 {
			updateGwProf.UserId = userId.(uint)
		}

		gwProf.Id = updateGwProf.Id
		gwProf.ProfileName = updateGwProf.ProfileName
		gwProf.DevType = updateGwProf.DevType
		gwProf.FreqMajor = updateGwProf.FreqMajor
		gwProf.FreqMinor = updateGwProf.FreqMinor
		gwProf.NwkNum = updateGwProf.NwkNum
		gwProf.SlotCfg = updateGwProf.SlotCfgValue
		gwProf.TddNum = updateGwProf.TddNum
		gwProf.RateNum = updateGwProf.RateNum
		gwProf.RateMode1 = updateGwProf.RateCfgs[0].RateMode
		gwProf.UplinkLen1 = updateGwProf.RateCfgs[0].UplinkLen
		gwProf.DownlinkLen1 = updateGwProf.RateCfgs[0].DownlinkLen
		if updateGwProf.RateNum > 1 {
			gwProf.RateMode2 = updateGwProf.RateCfgs[1].RateMode
			gwProf.UplinkLen2 = updateGwProf.RateCfgs[1].UplinkLen
			gwProf.DownlinkLen2 = updateGwProf.RateCfgs[1].DownlinkLen
		}
		if updateGwProf.RateNum > 2 {
			gwProf.RateMode3 = updateGwProf.RateCfgs[2].RateMode
			gwProf.UplinkLen3 = updateGwProf.RateCfgs[2].UplinkLen
			gwProf.DownlinkLen3 = updateGwProf.RateCfgs[2].DownlinkLen
		}
		if updateGwProf.RateNum > 3 {
			gwProf.RateMode4 = updateGwProf.RateCfgs[3].RateMode
			gwProf.UplinkLen4 = updateGwProf.RateCfgs[3].UplinkLen
			gwProf.DownlinkLen4 = updateGwProf.RateCfgs[3].DownlinkLen
		}
		gwProf.UserId = updateGwProf.UserId

		if err = gatewayProfileService.UpdateGatewayProfile(gwProf); err != nil {
			global.GVA_LOG.Error("修改失败!", zap.Error(err))
			response.FailWithMessage(fmt.Sprintf("修改失败(%s)", err.Error()), ctx)
		} else {
			response.OkWithMessage("修改成功", ctx)
		}
	}
}

func (gpa *GatewayProfileApi) GetGatewayProfile(ctx *gin.Context) {
	var getGwProfReq request.GetGatewayProfileRequest
	var getGwProfRsp gatewayProfileResponse.GetGatewayProfileResponse
	_ = ctx.ShouldBindQuery(&getGwProfReq)

	if gwProf, err := gatewayProfileService.GetGatewayProfile(getGwProfReq.Id); err != nil {
		global.GVA_LOG.Error(fmt.Sprintf("获取失败(%s)", err.Error()), zap.Error(err))
		response.FailWithMessage("获取失败", ctx)
	} else {
		getGwProfRsp.Id = gwProf.Id
		getGwProfRsp.ProfileName = gwProf.ProfileName
		getGwProfRsp.DevType = gwProf.DevType
		getGwProfRsp.FreqMajor = gwProf.FreqMajor
		getGwProfRsp.FreqMinor = gwProf.FreqMinor
		getGwProfRsp.NwkNum = gwProf.NwkNum
		if gwProf.SlotCfg == "" {
			getGwProfRsp.SlotCfgValue = "1111"
		} else {
			getGwProfRsp.SlotCfgValue = gwProf.SlotCfg
		}
		getGwProfRsp.TddNum = gwProf.TddNum
		getGwProfRsp.RateNum = gwProf.RateNum
		getGwProfRsp.RateCfgs = []gatewayProfileResponse.RateCfgProfileResponse{{gwProf.RateMode1, gwProf.UplinkLen1, gwProf.DownlinkLen1}}
		if gwProf.RateNum > 1 {
			getGwProfRsp.RateCfgs = append(getGwProfRsp.RateCfgs, gatewayProfileResponse.RateCfgProfileResponse{gwProf.RateMode2, gwProf.UplinkLen2, gwProf.DownlinkLen2})
		}
		if gwProf.RateNum > 2 {
			getGwProfRsp.RateCfgs = append(getGwProfRsp.RateCfgs, gatewayProfileResponse.RateCfgProfileResponse{gwProf.RateMode3, gwProf.UplinkLen3, gwProf.DownlinkLen3})
		}
		if gwProf.RateNum > 3 {
			getGwProfRsp.RateCfgs = append(getGwProfRsp.RateCfgs, gatewayProfileResponse.RateCfgProfileResponse{gwProf.RateMode4, gwProf.UplinkLen4, gwProf.DownlinkLen4})
		}
		getGwProfRsp.UserId = gwProf.UserId
		response.OkWithDetailed(getGwProfRsp, "获取成功", ctx)
	}
}

func (gpa *GatewayProfileApi) ListGatewayProfile(ctx *gin.Context) {
	var listGwProf request.ListGatewayProfileRequest
	_ = ctx.ShouldBindQuery(&listGwProf)

	if err := utils.Verify(listGwProf.PageInfo, utils.PageInfoVerify); err != nil {
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", err.Error()), ctx)
	} else if list, total, listErr := gatewayProfileService.ListGatewayProfile(listGwProf); listErr != nil {
		global.GVA_LOG.Error("获取失败!", zap.Error(listErr))
		response.FailWithMessage(fmt.Sprintf("获取失败(%s)", listErr.Error()), ctx)
	} else {
		response.OkWithDetailed(response.PageResult{
			List:     list,
			Total:    total,
			Page:     listGwProf.Page,
			PageSize: listGwProf.PageSize,
		}, "获取成功", ctx)
	}
}
