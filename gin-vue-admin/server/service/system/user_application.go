package system

import (
	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/system"
	"github.com/flipped-aurora/gin-vue-admin/server/userapp"
)

type UserApplicationService struct {
}

func (uas *UserApplicationService) UpdateUserApplication(newApp system.UserApplication) error {
	var err error = nil

	if err = global.GVA_DB.Save(&newApp).Error; err == nil {
		err = userapp.UserAppMgr.UpdateUserApplication(newApp)
	}

	return err
}

func (uas *UserApplicationService) GetUserApplication(userId uint) (app system.UserApplication, err error) {
	err = global.GVA_DB.Where("user_id = ?", userId).First(&app).Error
	return
}
