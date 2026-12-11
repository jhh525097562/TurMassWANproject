package system

import (
	"errors"
	"fmt"

	"github.com/flipped-aurora/gin-vue-admin/server/global"
	"github.com/flipped-aurora/gin-vue-admin/server/model/common/request"
	"github.com/flipped-aurora/gin-vue-admin/server/model/gateway"
	"github.com/flipped-aurora/gin-vue-admin/server/model/system"
	"github.com/flipped-aurora/gin-vue-admin/server/model/terminal"
	"github.com/flipped-aurora/gin-vue-admin/server/userapp"
	"github.com/flipped-aurora/gin-vue-admin/server/utils"
	uuid "github.com/satori/go.uuid"
	"gorm.io/gorm"
)

//@author: [piexlmax](https://github.com/piexlmax)
//@function: Register
//@description: 用户注册
//@param: u model.SysUser
//@return: userInter system.SysUser, err error

type UserService struct{}

func (userService *UserService) Register(u system.SysUser) (userInter system.SysUser, err error) {
	var user system.SysUser
	if !errors.Is(global.GVA_DB.Where("username = ?", u.Username).First(&user).Error, gorm.ErrRecordNotFound) { // 判断用户名是否注册
		return userInter, errors.New("用户名已注册")
	}
	// 否则 附加uuid 密码hash加密 注册
	u.Password = utils.BcryptHash(u.Password)
	u.UUID = uuid.NewV4()
	if err = global.GVA_DB.Create(&u).Error; err == nil {
		var content string
		for index := 1; index <= 90; index++ {
			content = fmt.Sprintf(`
		CREATE TABLE IF NOT EXISTS t_uplink_data_%d_%d (
			id BIGINT NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
			dev_eui VARCHAR(16) COMMENT '设备EUI',
			dev_type TINYINT COMMENT '设备类型',
			dev_mode TINYINT COMMENT '设备模式',
			nwk_id INT COMMENT '网络ID',
			nwk_addr INT COMMENT '网络地址',
			gw_id VARCHAR(16) COMMENT '网关ID',
			rssi INT COMMENT 'RSSI',
			snr INT COMMENT '信噪比',
			txp INT COMMENT '发射功率',
			freq_offset INT COMMENT '频偏',
			cnt INT COMMENT '上行数据计数',
			port INT COMMENT '上行数据端口',
			data VARCHAR(4096) COMMENT '上行数据',
			route_infos VARCHAR(1000) COMMENT '路由信息',
			uplink_time TIMESTAMP COMMENT '上行数据时间',
			PRIMARY KEY (id)
		) ENGINE=MyISAM DEFAULT CHARSET=utf8;`, u.ID, index)
			if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
				fmt.Printf("失败查询或生成数据表t_uplink_data_%d_%d，因为%s(%s)\n", u.ID, index, execErr.Error(), content)
			}
		}
		for index := 1; index <= 90; index++ {
			content = fmt.Sprintf(`
		CREATE TABLE IF NOT EXISTS t_downlink_data_%d_%d (
			id BIGINT NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
			dev_eui VARCHAR(16) COMMENT '设备EUI',
			dev_type TINYINT COMMENT '设备类型',
			dev_mode TINYINT COMMENT '设备模式',
			nwk_id INT COMMENT '网络ID',
			nwk_addr INT COMMENT '网络地址',
			gw_id VARCHAR(16) COMMENT '网关ID',
			cnt INT COMMENT '下行数据计数',
			port INT COMMENT '下行数据端口',
			data VARCHAR(4096) COMMENT '下行数据',
			downlink_time TIMESTAMP COMMENT '下行数据时间',
			PRIMARY KEY (id)
		) ENGINE=MyISAM DEFAULT CHARSET=utf8;`, u.ID, index)
			if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
				fmt.Printf("失败查询或生成数据表t_downlink_data_%d_%d，因为%s(%s)\n", u.ID, index, execErr.Error(), content)
			}
		}
		content = fmt.Sprintf(`
		CREATE TABLE IF NOT EXISTS t_broadcast_data_%d (
			id BIGINT NOT NULL AUTO_INCREMENT COMMENT '广播数据ID',
			gw_id VARCHAR(16) COMMENT '网关ID',
			dev_type TINYINT COMMENT '设备类型',
			dev_mode TINYINT COMMENT '设备模式',
			cnt INT COMMENT '广播数据计数',
			port INT COMMENT '广播数据端口',
			data VARCHAR(4096) COMMENT '广播数据',
			broadcast_time TIMESTAMP COMMENT '广播数据时间',
			PRIMARY KEY (id)
		) ENGINE=MyISAM DEFAULT CHARSET=utf8;`, u.ID)
		if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
			fmt.Printf("失败查询或生成数据表t_broadcast_data_%d，因为%s(%s)\n", u.ID, execErr.Error(), content)
		}
		if createErr := global.GVA_DB.Create(&system.UserApplication{u.ID, "Close", "MQTT", "", 0, "", "", "", ""}).Error; createErr != nil {
			fmt.Printf("失败添加t_user_application数据库数据，因为%s\n", createErr.Error())
		}
	}
	return u, err
}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: Login
//@description: 用户登录
//@param: u *model.SysUser
//@return: err error, userInter *model.SysUser

func (userService *UserService) Login(u *system.SysUser) (userInter *system.SysUser, err error) {
	if nil == global.GVA_DB {
		return nil, fmt.Errorf("db not init")
	}

	var user system.SysUser
	err = global.GVA_DB.Where("username = ?", u.Username).Preload("Authorities").Preload("Authority").First(&user).Error
	if err == nil {
		if ok := utils.BcryptCheck(u.Password, user.Password); !ok {
			return nil, errors.New("密码错误")
		}

		var SysAuthorityMenus []system.SysAuthorityMenu
		err = global.GVA_DB.Where("sys_authority_authority_id = ?", user.AuthorityId).Find(&SysAuthorityMenus).Error
		if err != nil {
			return
		}

		var MenuIds []string

		for i := range SysAuthorityMenus {
			MenuIds = append(MenuIds, SysAuthorityMenus[i].MenuId)
		}

		var am system.SysBaseMenu
		ferr := global.GVA_DB.First(&am, "name = ? and id in (?)", user.Authority.DefaultRouter, MenuIds).Error
		if errors.Is(ferr, gorm.ErrRecordNotFound) {
			user.Authority.DefaultRouter = "404"
		}
	}

	return &user, err
}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: ChangePassword
//@description: 修改用户密码
//@param: u *model.SysUser, newPassword string
//@return: userInter *model.SysUser,err error

func (userService *UserService) ChangePassword(u *system.SysUser, newPassword string) (userInter *system.SysUser, err error) {
	var user system.SysUser
	if err = global.GVA_DB.Where("id = ?", u.ID).First(&user).Error; err != nil {
		return nil, err
	}
	if ok := utils.BcryptCheck(u.Password, user.Password); !ok {
		return nil, errors.New("原密码错误")
	}
	user.Password = utils.BcryptHash(newPassword)
	err = global.GVA_DB.Save(&user).Error
	return &user, err

}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: GetUserInfoList
//@description: 分页获取数据
//@param: info request.PageInfo
//@return: err error, list interface{}, total int64

func (userService *UserService) GetUserInfoList(info request.PageInfo) (list interface{}, total int64, err error) {
	limit := info.PageSize
	offset := info.PageSize * (info.Page - 1)
	db := global.GVA_DB.Model(&system.SysUser{})
	var userList []system.SysUser
	err = db.Count(&total).Error
	if err != nil {
		return
	}
	err = db.Limit(limit).Offset(offset).Preload("Authorities").Preload("Authority").Find(&userList).Error
	return userList, total, err
}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: SetUserAuthority
//@description: 设置一个用户的权限
//@param: uuid uuid.UUID, authorityId string
//@return: err error

func (userService *UserService) SetUserAuthority(id uint, authorityId uint) (err error) {
	assignErr := global.GVA_DB.Where("sys_user_id = ? AND sys_authority_authority_id = ?", id, authorityId).First(&system.SysUserAuthority{}).Error
	if errors.Is(assignErr, gorm.ErrRecordNotFound) {
		return errors.New("该用户无此角色")
	}
	err = global.GVA_DB.Where("id = ?", id).First(&system.SysUser{}).Update("authority_id", authorityId).Error
	return err
}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: SetUserAuthorities
//@description: 设置一个用户的权限
//@param: id uint, authorityIds []string
//@return: err error

func (userService *UserService) SetUserAuthorities(id uint, authorityIds []uint) (err error) {
	return global.GVA_DB.Transaction(func(tx *gorm.DB) error {
		TxErr := tx.Delete(&[]system.SysUserAuthority{}, "sys_user_id = ?", id).Error
		if TxErr != nil {
			return TxErr
		}
		var useAuthority []system.SysUserAuthority
		for _, v := range authorityIds {
			useAuthority = append(useAuthority, system.SysUserAuthority{
				SysUserId: id, SysAuthorityAuthorityId: v,
			})
		}
		TxErr = tx.Create(&useAuthority).Error
		if TxErr != nil {
			return TxErr
		}
		TxErr = tx.Where("id = ?", id).First(&system.SysUser{}).Update("authority_id", authorityIds[0]).Error
		if TxErr != nil {
			return TxErr
		}
		// 返回 nil 提交事务
		return nil
	})
}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: DeleteUser
//@description: 删除用户
//@param: id float64
//@return: err error

func (userService *UserService) DeleteUser(id int) (err error) {
	var user system.SysUser
	err = global.GVA_DB.Where("id = ?", id).Delete(&user).Error
	if err != nil {
		return err
	} else {
		var content string
		for index := 1; index <= 90; index++ {
			content = fmt.Sprintf("DROP TABLE t_uplink_data_%d_%d;", id, index)
			if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
				fmt.Printf("失败删除数据表t_uplink_data_%d_%d，因为%s(%s)\n", id, index, execErr.Error(), content)
			}
		}
		for index := 1; index <= 90; index++ {
			content = fmt.Sprintf("DROP TABLE t_downlink_data_%d_%d;", id, index)
			if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
				fmt.Printf("失败删除数据表t_downlink_data_%d_%d，因为%s(%s)\n", id, index, execErr.Error(), content)
			}
		}
		content = fmt.Sprintf("DROP TABLE t_broadcast_data_%d;", id)
		if execErr := global.GVA_DB.Exec(content).Error; execErr != nil {
			fmt.Printf("失败删除数据表t_broadcast_data_%d，因为%s(%s)\n", id, execErr.Error(), content)
		}

		if delErr := global.GVA_DB.Delete(&[]terminal.Terminal{}, "user_id = ?", id).Error; delErr != nil {
			fmt.Printf("失败删除终端基础信息数据，因为%s\n", delErr.Error())
		}
		if delErr := global.GVA_DB.Delete(&[]terminal.TerminalJoinInfo{}, "user_id = ?", id).Error; delErr != nil {
			fmt.Printf("失败删除终端入网信息数据，因为%s\n", delErr.Error())
		}
		if delErr := global.GVA_DB.Delete(&[]gateway.Gateway{}, "user_id = ?", id).Error; delErr != nil {
			fmt.Printf("失败删除网关基础信息数据，因为%s\n", delErr.Error())
		}
		if delErr := global.GVA_DB.Delete(&[]gateway.GatewaySlotUseInfo{}, "user_id = ?", id).Error; delErr != nil {
			fmt.Printf("失败删除网关时隙使用信息数据，因为%s\n", delErr.Error())
		}
		if delErr := global.GVA_DB.Delete(&[]system.UserApplication{}, "user_id = ?", id).Error; delErr != nil {
			fmt.Printf("失败删除t_user_application数据，因为%s\n", delErr.Error())
		}
		userapp.UserAppMgr.DeleteUserApplication(uint(id))
	}
	err = global.GVA_DB.Delete(&[]system.SysUserAuthority{}, "sys_user_id = ?", id).Error
	return err
}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: SetUserInfo
//@description: 设置用户信息
//@param: reqUser model.SysUser
//@return: err error, user model.SysUser

func (userService *UserService) SetUserInfo(req system.SysUser) error {
	return global.GVA_DB.Updates(&req).Error
}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: GetUserInfo
//@description: 获取用户信息
//@param: uuid uuid.UUID
//@return: err error, user system.SysUser

func (userService *UserService) GetUserInfo(uuid uuid.UUID) (user system.SysUser, err error) {
	var reqUser system.SysUser
	err = global.GVA_DB.Preload("Authorities").Preload("Authority").First(&reqUser, "uuid = ?", uuid).Error
	if err != nil {
		return reqUser, err
	}

	var SysAuthorityMenus []system.SysAuthorityMenu
	err = global.GVA_DB.Where("sys_authority_authority_id = ?", reqUser.AuthorityId).Find(&SysAuthorityMenus).Error
	if err != nil {
		return
	}

	var MenuIds []string

	for i := range SysAuthorityMenus {
		MenuIds = append(MenuIds, SysAuthorityMenus[i].MenuId)
	}

	var am system.SysBaseMenu
	ferr := global.GVA_DB.First(&am, "name = ? and id in (?)", reqUser.Authority.DefaultRouter, MenuIds).Error
	if errors.Is(ferr, gorm.ErrRecordNotFound) {
		reqUser.Authority.DefaultRouter = "404"
	}
	return reqUser, err
}

//@author: [SliverHorn](https://github.com/SliverHorn)
//@function: FindUserById
//@description: 通过id获取用户信息
//@param: id int
//@return: err error, user *model.SysUser

func (userService *UserService) FindUserById(id int) (user *system.SysUser, err error) {
	var u system.SysUser
	err = global.GVA_DB.Where("`id` = ?", id).First(&u).Error
	return &u, err
}

//@author: [SliverHorn](https://github.com/SliverHorn)
//@function: FindUserByUuid
//@description: 通过uuid获取用户信息
//@param: uuid string
//@return: err error, user *model.SysUser

func (userService *UserService) FindUserByUuid(uuid string) (user *system.SysUser, err error) {
	var u system.SysUser
	if err = global.GVA_DB.Where("`uuid` = ?", uuid).First(&u).Error; err != nil {
		return &u, errors.New("用户不存在")
	}
	return &u, nil
}

//@author: [piexlmax](https://github.com/piexlmax)
//@function: resetPassword
//@description: 修改用户密码
//@param: ID uint
//@return: err error

func (userService *UserService) ResetPassword(ID uint) (err error) {
	err = global.GVA_DB.Model(&system.SysUser{}).Where("id = ?", ID).Update("password", utils.BcryptHash("123456")).Error
	return err
}
