package cleandata

import (
	"fmt"
	"time"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/system"
	"go.uber.org/zap"
)

// CleanData
type CleanData struct {
}

// Init
func (cd *CleanData) Init() error {
	go cd.run()

	return nil
}

// Uninit
func (cd *CleanData) Uninit() {
}

// Init
func (cd *CleanData) run() {
	cleanFlag := true
	loc, _ := time.LoadLocation("Asia/Shanghai")

	for {
		if cleanFlag {
			current := time.Now().In(loc)

			if current.Hour() == 23 {
				var users []system.SysUser
				cleanFlag = false

				if findErr := global.GVA_DB.Model(&system.SysUser{}).Find(&users).Error; findErr != nil {
					global.GVA_LOG.Error("获取用户信息失败!", zap.Error(findErr))
				} else {
					index := int(time.Now().In(loc).Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 2
					if index > 90 {
						index -= 90
					}

					prefix := fmt.Sprintf("TRUNCATE TABLE")
					for _, user := range users {
						if user.ID != 1 {
							content := prefix + fmt.Sprintf(" t_uplink_data_%d_%d;", user.ID, index)
							if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
								global.GVA_LOG.Error(fmt.Sprintf("失败清空上行数据表(%s)", content), zap.Error(execErr))
							} else {
								global.GVA_LOG.Info(fmt.Sprintf("成功清空上行数据表(%s)", content))
							}

							content = prefix + fmt.Sprintf(" t_downlink_data_%d_%d;", user.ID, index)
							if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
								global.GVA_LOG.Error(fmt.Sprintf("失败清空下行数据表(%s)", content), zap.Error(execErr))
							} else {
								global.GVA_LOG.Info(fmt.Sprintf("成功清空下行数据表(%s)", content))
							}
						}
					}
				}
			}
		} else {
			if time.Now().In(loc).Hour() != 23 {
				cleanFlag = true
			}
		}

		time.Sleep(time.Minute)
	}
}
