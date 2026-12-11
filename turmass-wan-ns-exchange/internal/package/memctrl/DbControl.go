package memctrl

import (
	"context"
	"database/sql"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"strconv"
	"strings"
	"time"
	"turmass-wan-ns-exchange/internal/package/common"
	"turmass-wan-ns-exchange/internal/package/security"

	_ "github.com/go-sql-driver/mysql"
	"github.com/sirupsen/logrus"
)

// 数据库控制器
type DbControl struct {
	initParm *DbInitParm
}

type GatewayAliveDetail struct {
	Alive struct {
		Num uint8 `json:"num"` // 通道数量
	} `json:"alive"`
}

// 初始化
func (dc *DbControl) Init(initParm *DbInitParm) error {
	var err error = nil
	dc.initParm = initParm
	if dc.initParm.Timeout < 1 {
		dc.initParm.Timeout = 5
	}

	return err
}

// 反初始化
func (dc *DbControl) Uninit() {
}

// 更新数据库的终端入网信息
func (dc *DbControl) UpdateTerminalJoinInfo(info *common.TerminalJoinInfo) error {
	var err error = nil
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		loc, _ := time.LoadLocation("Asia/Shanghai")
		content := fmt.Sprintf(
			"UPDATE t_terminal_join_info SET join_type = %d, dev_nonce = %d, join_nonce = %d, rate_idx = %d, up_slot_idx = %d, down_slot_idx = %d, down_len = %d, gw_id = '%s', gw_chan = %d, gw_freq = %d, rssi = %d, snr = %d, join_ver = %d, join_time = '%s' WHERE dev_eui = '%s';",
			info.JoinType, info.DevNonce, info.JoinNonce, info.RateIdx, info.UpSlotIdx, info.DownSlotIdx,
			info.DownLen, info.GwId, info.GwChan, info.GwFreq, info.Rssi, info.Snr, info.JoinVer,
			time.Now().In(loc).Format("2006-01-02 15:04:05"), info.DevEui20)

		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			err = fmt.Errorf("更新终端入网信息失败(%s)(%s)", erro.Error(), content)
		}
	}

	return err
}

// 更新数据库的终端离网信息
func (dc *DbControl) UpdateTerminalDisassociationInfo(devEui20 string) error {
	var err error = nil
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		content := fmt.Sprintf(
			"UPDATE t_terminal_join_info SET down_len = 0 WHERE dev_eui = '%s';", devEui20)

		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			err = fmt.Errorf("更新终端离网信息失败(%s)(%s)", erro.Error(), content)
		}
	}

	return err
}

// 清空终端延时发送数据
func (dc *DbControl) CleanTerminalDelayData(devEui20 string) error {
	var err error = nil
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		content := fmt.Sprintf(
			"UPDATE t_terminal_join_info SET delay_data = '' WHERE dev_eui = '%s';", devEui20)

		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			err = fmt.Errorf("清空终端入网网关信息失败(%s)(%s)", erro.Error(), content)
		}
	}

	return err
}

// 获取指定终端的基础信息（批量）
func (dc *DbControl) GetTerminalInfos(devEui20s []string) (map[string]*common.TerminalInfo, error) {
	var err error = nil
	tmlInfoMap := make(map[string]*common.TerminalInfo)
	dbUrl := fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()

		// 构造IN查询
		if len(devEui20s) == 0 {
			return tmlInfoMap, nil
		}
		placeholders := make([]string, len(devEui20s))
		args := make([]interface{}, len(devEui20s))
		for i, devEui20 := range devEui20s {
			placeholders[i] = "?"
			args[i] = devEui20
		}
		query := fmt.Sprintf(
			`SELECT dev_eui, dev_type, dev_mode, addr_mode, nwk_id, nwk_addr, security_mode, root_key, wor_id, related_id, description, user_id 
			FROM t_terminal_basic_info WHERE dev_eui IN (%s);`,
			strings.Join(placeholders, ","),
		)

		if devRows, devErr := dbClient.QueryContext(ctx, query, args...); devErr != nil {
			err = fmt.Errorf("查询终端基础信息表失败(%s)(%s)", devErr.Error(), query)
		} else {
			defer devRows.Close()
			var devEui20Sql, rootKeySql, relatedIdSql, descriptionSql sql.NullString
			var devTypeSql, devModeSql, addrModeSql, securityModeSql sql.NullInt16
			var nwkIdSql, nwkAddrSql, worIdSql, userIdSql sql.NullInt32

			for devRows.Next() {
				if scanErr := devRows.Scan(
					&devEui20Sql, &devTypeSql, &devModeSql, &addrModeSql, &nwkIdSql, &nwkAddrSql, &securityModeSql,
					&rootKeySql, &worIdSql, &relatedIdSql, &descriptionSql, &userIdSql,
				); scanErr != nil {
					logrus.Errorf("处理查询终端基础信息表反馈数据失败(%s)", scanErr.Error())
					continue
				} else {
					var tmlInfo common.TerminalInfo

					tmlInfo.BasicInfo = common.TerminalBasicInfo{
						DevEui20:     devEui20Sql.String,
						DevType:      uint8(devTypeSql.Int16),
						DevMode:      uint8(devModeSql.Int16),
						AddrMode:     uint8(addrModeSql.Int16),
						NwkId:        uint32(nwkIdSql.Int32),
						NwkAddr:      uint32(nwkAddrSql.Int32),
						SecurityMode: uint8(securityModeSql.Int16),
						WorId:        uint16(worIdSql.Int32),
						RelatedId:    relatedIdSql.String,
						Description:  descriptionSql.String,
						UserId:       uint(userIdSql.Int32),
					}

					// root_key 16字节转换
					if len(rootKeySql.String) == 32 {
						for i := 0; i < 16; i++ {
							if rootKeyUint, rootKeyErr := strconv.ParseUint(rootKeySql.String[i*2:i*2+2], 16, 8); rootKeyErr == nil {
								tmlInfo.BasicInfo.RootKey[i] = byte(rootKeyUint)
							} else {
								logrus.Errorf("终端基础信息表里root_key错误(%s)", rootKeySql.String)
								continue
							}
						}
					} else {
						logrus.Errorf("终端基础信息表里root_key错误(%s)", rootKeySql.String)
						continue
					}

					if joinInfo, joinInfoErr := dc.getTerminalJoinInfo(tmlInfo.BasicInfo.DevEui20); joinInfoErr == nil {
						tmlInfo.JoinInfo = *joinInfo
						tmlInfoMap[tmlInfo.BasicInfo.DevEui20] = &tmlInfo
					} else {
						logrus.Errorf("查询终端入网信息表失败(%s)", joinInfoErr.Error())
						continue
					}
				}
			}
		}
	}

	return tmlInfoMap, err
}

// 获取数据库的所有终端信息
func (dc *DbControl) GetAllTerminalInfo() (map[uint32]*common.TerminalInfo, error) {
	var err error = nil
	var tmlInfoMap map[uint32]*common.TerminalInfo = make(map[uint32]*common.TerminalInfo)
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		content := "SELECT dev_eui, dev_type, dev_mode, addr_mode, nwk_id, nwk_addr, security_mode, root_key, wor_id, related_id, description, user_id FROM t_terminal_basic_info;"

		if devRows, devErr := dbClient.QueryContext(ctx, content); devErr != nil {
			err = fmt.Errorf("查询终端基础信息表失败(%s)(%s)", devErr.Error(), content)
		} else {
			defer devRows.Close()
			var devEui20Sql, rootKeySql, relatedIdSql, descriptionSql sql.NullString
			var devTypeSql, devModeSql, addrModeSql, securityModeSql sql.NullInt16
			var nwkIdSql, nwkAddrSql, worIdSql, userIdSql sql.NullInt32

			for devRows.Next() {
				if scanErr := devRows.Scan(
					&devEui20Sql, &devTypeSql, &devModeSql, &addrModeSql, &nwkIdSql, &nwkAddrSql, &securityModeSql,
					&rootKeySql, &worIdSql, &relatedIdSql, &descriptionSql, &userIdSql,
				); scanErr != nil {
					logrus.Errorf("处理查询终端基础信息表反馈数据失败(%s)", scanErr.Error())
					continue
				} else {
					var tmlInfo common.TerminalInfo

					tmlInfo.BasicInfo = common.TerminalBasicInfo{
						DevEui20:     devEui20Sql.String,
						DevType:      uint8(devTypeSql.Int16),
						DevMode:      uint8(devModeSql.Int16),
						AddrMode:     uint8(addrModeSql.Int16),
						NwkId:        uint32(nwkIdSql.Int32),
						NwkAddr:      uint32(nwkAddrSql.Int32),
						SecurityMode: uint8(securityModeSql.Int16),
						WorId:        uint16(worIdSql.Int32),
						RelatedId:    relatedIdSql.String,
						Description:  descriptionSql.String,
						UserId:       uint(userIdSql.Int32),
					}

					// root_key 16字节转换
					if len(rootKeySql.String) == 32 {
						for i := 0; i < 16; i++ {
							if rootKeyUint, rootKeyErr := strconv.ParseUint(rootKeySql.String[i*2:i*2+2], 16, 8); rootKeyErr == nil {
								tmlInfo.BasicInfo.RootKey[i] = byte(rootKeyUint)
							} else {
								logrus.Errorf("终端基础信息表里root_key错误(%s)", rootKeySql.String)
								continue
							}
						}
					} else {
						logrus.Errorf("终端基础信息表里root_key错误(%s)", rootKeySql.String)
						continue
					}

					if joinInfo, joinInfoErr := dc.getTerminalJoinInfo(tmlInfo.BasicInfo.DevEui20); joinInfoErr == nil {
						var devAddr uint32

						tmlInfo.JoinInfo = *joinInfo
						if len(joinInfo.GwId) == 16 {
							var nwkIdByte [2]byte
							joinNonceByte := [3]byte{byte(joinInfo.JoinNonce & 0xFF), byte((joinInfo.JoinNonce >> 8) & 0xFF), byte((joinInfo.JoinNonce >> 16) & 0xFF)}
							nwkIdByte = [2]byte{byte((tmlInfo.BasicInfo.NwkId) >> 8 & 0xFF), 0x00}
							devNonceByte := [2]byte{byte(joinInfo.DevNonce & 0xFF), byte((joinInfo.DevNonce >> 8) & 0xFF)}
							tmlInfo.TeaNwkSkey = security.CreateTeaNwkSkey(tmlInfo.BasicInfo.RootKey, joinNonceByte, nwkIdByte, devNonceByte)
							tmlInfo.AesNwkSkey = security.CreateAesNwkSkey(tmlInfo.BasicInfo.RootKey, joinNonceByte, nwkIdByte, devNonceByte)
						}
						if tmlInfo.BasicInfo.AddrMode == 1 {
							devAddr = tmlInfo.BasicInfo.NwkAddr + (tmlInfo.BasicInfo.NwkId << 16)
						} else {
							devAddr = ((tmlInfo.BasicInfo.NwkId & 0xFF) << 16) + tmlInfo.BasicInfo.NwkAddr
						}
						tmlInfoMap[devAddr] = &tmlInfo
					} else {
						logrus.Errorf("查询终端入网信息表失败(%s)", joinInfoErr.Error())
						continue
					}
				}
			}
		}
	}

	return tmlInfoMap, err
}

// 更新数据库的网关测试模式
func (dc *DbControl) UpdateGatewayTestMode(gwId string, testMode uint8) error {
	var err error = nil
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		content := fmt.Sprintf(
			"UPDATE t_gateway_slot_use_info SET test_mode = %d WHERE gw_id = '%s';", testMode, gwId)

		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			err = fmt.Errorf("更新网关测试模式失败(%s)(%s)", erro.Error(), content)
		}
	}

	return err
}

// 更新数据库的网关保活时间
func (dc *DbControl) UpdateGatewayAliveTime(gwId, aliveDetail string) error {
	var err error = nil
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		loc, _ := time.LoadLocation("Asia/Shanghai")
		content := fmt.Sprintf(
			"UPDATE t_gateway_slot_use_info SET alive_time = '%s', alive_detail = '%s' WHERE gw_id = '%s';", time.Now().In(loc).Format("2006-01-02 15:04:05"), aliveDetail, gwId)

		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			err = fmt.Errorf("更新网关保活时间失败(%s)(%s)", erro.Error(), content)
		}
	}

	return err
}

// 更新数据库的网关扫频结果
func (dc *DbControl) UpdateGatewayScanResult(gwId, scanResult string) error {
	var err error = nil
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		content := fmt.Sprintf(
			"UPDATE t_gateway_slot_use_info SET scan_result = '%s' WHERE gw_id = '%s';", scanResult, gwId)

		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			err = fmt.Errorf("更新网关扫频结果失败(%s)(%s)", erro.Error(), content)
		}
	}

	return err
}

// 获取指定网关的基础信息（批量）
func (dc *DbControl) GetGatewayInfos(gwIds []string) (map[string]*common.GatewayInfo, error) {
	var err error = nil
	gwInfoMap := make(map[string]*common.GatewayInfo)
	dbUrl := fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()

		// 构造IN查询
		if len(gwIds) == 0 {
			return gwInfoMap, nil
		}
		placeholders := make([]string, len(gwIds))
		args := make([]interface{}, len(gwIds))
		for i, id := range gwIds {
			placeholders[i] = "?"
			args[i] = id
		}
		query := fmt.Sprintf(
			`SELECT gw_id, dev_type, dev_mode, nwk_num, bcn_freq, chan0_freq, chan1_freq, chan2_freq, chan3_freq, 
			freq_major, freq_minor, txp, slot_cfg, gps_enable, rate_num, rate_mode1, uplink_len1, downlink_len1, rate_mode2, 
			uplink_len2, downlink_len2, rate_mode3, uplink_len3, downlink_len3, rate_mode4, uplink_len4, downlink_len4, 
			frame_len, tdd_num, wor_mode, wor_freq, wor_period, related_id, description, user_id 
			FROM t_gateway_basic_info WHERE gw_id IN (%s);`,
			strings.Join(placeholders, ","),
		)

		if gwRows, gwErr := dbClient.QueryContext(ctx, query, args...); gwErr != nil {
			err = fmt.Errorf("查询网关基础信息表失败(%s)(%s)", gwErr.Error(), query)
		} else {
			defer gwRows.Close()
			var gwIdSql, slotCfgSql, relatedIdSql, descriptionSql sql.NullString
			var devTypeSql, devModeSql, nwkNumSql, txpSql, gpsEnableSql, worModeSql sql.NullInt16
			var bcnFreqSql, chan0FreqSql, chan1FreqSql, chan2FreqSql, chan3FreqSql, freqMajorSql, freqMinorSql sql.NullInt32
			var rateNumSql, rateMode1Sql, uplinkLen1Sql, downlinkLen1Sql, rateMode2Sql, uplinkLen2Sql, downlinkLen2Sql sql.NullInt32
			var rateMode3Sql, uplinkLen3Sql, downlinkLen3Sql, rateMode4Sql, uplinkLen4Sql, downlinkLen4Sql sql.NullInt32
			var frameLenSql, tddNumSql, worFreqSql, worPeriodSql, userIdSql sql.NullInt32

			for gwRows.Next() {
				if scanErr := gwRows.Scan(
					&gwIdSql, &devTypeSql, &devModeSql, &nwkNumSql, &bcnFreqSql, &chan0FreqSql, &chan1FreqSql, &chan2FreqSql,
					&chan3FreqSql, &freqMajorSql, &freqMinorSql, &txpSql, &slotCfgSql, &gpsEnableSql, &rateNumSql, &rateMode1Sql, &uplinkLen1Sql,
					&downlinkLen1Sql, &rateMode2Sql, &uplinkLen2Sql, &downlinkLen2Sql, &rateMode3Sql, &uplinkLen3Sql, &downlinkLen3Sql,
					&rateMode4Sql, &uplinkLen4Sql, &downlinkLen4Sql, &frameLenSql, &tddNumSql, &worModeSql, &worFreqSql, &worPeriodSql,
					&relatedIdSql, &descriptionSql, &userIdSql,
				); scanErr != nil {
					logrus.Errorf("处理查询网关基础信息表反馈数据失败(%s)", scanErr.Error())
					continue
				} else {
					var gwInfo common.GatewayInfo

					gwInfo.BasicInfo = common.GatewayBasicInfo{
						GwId:         gwIdSql.String,
						DevType:      uint8(devTypeSql.Int16),
						DevMode:      uint8(devModeSql.Int16),
						NwkNum:       uint8(nwkNumSql.Int16),
						BcnFreq:      uint(bcnFreqSql.Int32),
						Chan0Freq:    uint(chan0FreqSql.Int32),
						Chan1Freq:    uint(chan1FreqSql.Int32),
						Chan2Freq:    uint(chan2FreqSql.Int32),
						Chan3Freq:    uint(chan3FreqSql.Int32),
						FreqMajor:    uint8(freqMajorSql.Int32),
						FreqMinor:    uint8(freqMinorSql.Int32),
						Txp:          int(txpSql.Int16),
						GpsEnable:    uint8(gpsEnableSql.Int16),
						RateNum:      uint8(rateNumSql.Int32),
						RateMode1:    uint8(rateMode1Sql.Int32),
						UplinkLen1:   uint16(uplinkLen1Sql.Int32),
						DownlinkLen1: uint16(downlinkLen1Sql.Int32),
						RateMode2:    uint8(rateMode2Sql.Int32),
						UplinkLen2:   uint16(uplinkLen2Sql.Int32),
						DownlinkLen2: uint16(downlinkLen2Sql.Int32),
						RateMode3:    uint8(rateMode3Sql.Int32),
						UplinkLen3:   uint16(uplinkLen3Sql.Int32),
						DownlinkLen3: uint16(downlinkLen3Sql.Int32),
						RateMode4:    uint8(rateMode4Sql.Int32),
						UplinkLen4:   uint16(uplinkLen4Sql.Int32),
						DownlinkLen4: uint16(downlinkLen4Sql.Int32),
						FrameLen:     uint(frameLenSql.Int32),
						TddNum:       uint8(tddNumSql.Int32),
						WorMode:      uint8(worModeSql.Int16),
						WorFreq:      uint(worFreqSql.Int32),
						WorPeriod:    uint(worPeriodSql.Int32),
						RelatedId:    relatedIdSql.String,
						Description:  descriptionSql.String,
						UserId:       uint(userIdSql.Int32),
					}
					if gwInfo.BasicInfo.TddNum == 0 {
						gwInfo.BasicInfo.TddNum = 1
					}
					gwInfo.BasicInfo.SlotCfg, _ = hex.DecodeString(slotCfgSql.String)

					if slotUseInfo, slotUseInfoErr := dc.getGatewaySlotUseInfo(gwInfo.BasicInfo.GwId); slotUseInfoErr == nil {
						gwInfo.SlotUseInfo = *slotUseInfo
						gwInfoMap[gwInfo.BasicInfo.GwId] = &gwInfo
					} else {
						logrus.Errorf("查询网关时隙使用信息表失败(%s)", slotUseInfoErr.Error())
						continue
					}
				}
			}
		}
	}

	return gwInfoMap, err
}

// 获取数据库的所有网关信息
func (dc *DbControl) GetAllGatewayInfo() (map[string]*common.GatewayInfo, error) {
	var err error = nil
	var gwInfoMap map[string]*common.GatewayInfo = make(map[string]*common.GatewayInfo)
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		content := `SELECT gw_id, dev_type, dev_mode, nwk_num, bcn_freq, chan0_freq, chan1_freq, chan2_freq, chan3_freq, 
			freq_major, freq_minor, txp, slot_cfg, gps_enable, rate_num, rate_mode1, uplink_len1, downlink_len1, rate_mode2, 
			uplink_len2, downlink_len2, rate_mode3, uplink_len3, downlink_len3, rate_mode4, uplink_len4, downlink_len4, 
			frame_len, tdd_num, wor_mode, wor_freq, wor_period, related_id, description, user_id 
			FROM t_gateway_basic_info;`

		if gwRows, gwErr := dbClient.QueryContext(ctx, content); gwErr != nil {
			err = fmt.Errorf("查询网关基础信息表失败(%s)(%s)", gwErr.Error(), content)
		} else {
			defer gwRows.Close()
			var gwIdSql, slotCfgSql, relatedIdSql, descriptionSql sql.NullString
			var devTypeSql, devModeSql, nwkNumSql, txpSql, gpsEnableSql, worModeSql sql.NullInt16
			var bcnFreqSql, chan0FreqSql, chan1FreqSql, chan2FreqSql, chan3FreqSql, freqMajorSql, freqMinorSql sql.NullInt32
			var rateNumSql, rateMode1Sql, uplinkLen1Sql, downlinkLen1Sql, rateMode2Sql, uplinkLen2Sql, downlinkLen2Sql sql.NullInt32
			var rateMode3Sql, uplinkLen3Sql, downlinkLen3Sql, rateMode4Sql, uplinkLen4Sql, downlinkLen4Sql sql.NullInt32
			var frameLenSql, tddNumSql, worFreqSql, worPeriodSql, userIdSql sql.NullInt32

			for gwRows.Next() {
				if scanErr := gwRows.Scan(
					&gwIdSql, &devTypeSql, &devModeSql, &nwkNumSql, &bcnFreqSql, &chan0FreqSql, &chan1FreqSql, &chan2FreqSql,
					&chan3FreqSql, &freqMajorSql, &freqMinorSql, &txpSql, &slotCfgSql, &gpsEnableSql, &rateNumSql, &rateMode1Sql, &uplinkLen1Sql,
					&downlinkLen1Sql, &rateMode2Sql, &uplinkLen2Sql, &downlinkLen2Sql, &rateMode3Sql, &uplinkLen3Sql, &downlinkLen3Sql,
					&rateMode4Sql, &uplinkLen4Sql, &downlinkLen4Sql, &frameLenSql, &tddNumSql, &worModeSql, &worFreqSql, &worPeriodSql,
					&relatedIdSql, &descriptionSql, &userIdSql,
				); scanErr != nil {
					logrus.Errorf("处理查询网关基础信息表反馈数据失败(%s)", scanErr.Error())
					continue
				} else {
					var gwInfo common.GatewayInfo

					gwInfo.BasicInfo = common.GatewayBasicInfo{
						GwId:         gwIdSql.String,
						DevType:      uint8(devTypeSql.Int16),
						DevMode:      uint8(devModeSql.Int16),
						NwkNum:       uint8(nwkNumSql.Int16),
						BcnFreq:      uint(bcnFreqSql.Int32),
						Chan0Freq:    uint(chan0FreqSql.Int32),
						Chan1Freq:    uint(chan1FreqSql.Int32),
						Chan2Freq:    uint(chan2FreqSql.Int32),
						Chan3Freq:    uint(chan3FreqSql.Int32),
						FreqMajor:    uint8(freqMajorSql.Int32),
						FreqMinor:    uint8(freqMinorSql.Int32),
						Txp:          int(txpSql.Int16),
						GpsEnable:    uint8(gpsEnableSql.Int16),
						RateNum:      uint8(rateNumSql.Int32),
						RateMode1:    uint8(rateMode1Sql.Int32),
						UplinkLen1:   uint16(uplinkLen1Sql.Int32),
						DownlinkLen1: uint16(downlinkLen1Sql.Int32),
						RateMode2:    uint8(rateMode2Sql.Int32),
						UplinkLen2:   uint16(uplinkLen2Sql.Int32),
						DownlinkLen2: uint16(downlinkLen2Sql.Int32),
						RateMode3:    uint8(rateMode3Sql.Int32),
						UplinkLen3:   uint16(uplinkLen3Sql.Int32),
						DownlinkLen3: uint16(downlinkLen3Sql.Int32),
						RateMode4:    uint8(rateMode4Sql.Int32),
						UplinkLen4:   uint16(uplinkLen4Sql.Int32),
						DownlinkLen4: uint16(downlinkLen4Sql.Int32),
						FrameLen:     uint(frameLenSql.Int32),
						TddNum:       uint8(tddNumSql.Int32),
						WorMode:      uint8(worModeSql.Int16),
						WorFreq:      uint(worFreqSql.Int32),
						WorPeriod:    uint(worPeriodSql.Int32),
						RelatedId:    relatedIdSql.String,
						Description:  descriptionSql.String,
						UserId:       uint(userIdSql.Int32),
					}
					if gwInfo.BasicInfo.TddNum == 0 {
						gwInfo.BasicInfo.TddNum = 1
					}
					gwInfo.BasicInfo.SlotCfg, _ = hex.DecodeString(slotCfgSql.String)

					if slotUseInfo, slotUseInfoErr := dc.getGatewaySlotUseInfo(gwInfo.BasicInfo.GwId); slotUseInfoErr == nil {
						gwInfo.SlotUseInfo = *slotUseInfo
						gwInfoMap[gwInfo.BasicInfo.GwId] = &gwInfo
					} else {
						logrus.Errorf("查询网关时隙使用信息表失败(%s)(%s)", gwInfo.BasicInfo.GwId, slotUseInfoErr.Error())
						continue
					}
				}
			}
		}
	}

	return gwInfoMap, err
}

// 添加上行数据
func (dc *DbControl) AddUplinkData(uplinkDatas []UplinkDataDb, userId uint) {
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		logrus.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		loc, _ := time.LoadLocation("Asia/Shanghai")
		now := time.Now().In(loc)
		index := uint(now.Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 1
		uplinkDataLen := len(uplinkDatas)
		content := fmt.Sprintf("INSERT INTO t_uplink_data_%d_%d(`dev_eui`,`dev_type`,`dev_mode`,`nwk_id`,`nwk_addr`,`gw_id`,`rssi`,`snr`,`txp`,`freq_offset`,`cnt`,`port`,`data`,`route_infos`,`uplink_time`) VALUES ", userId, index)

		for uplinkIndex, uplinkData := range uplinkDatas {
			routeInfosStr := ""
			routeInfosByte, _ := json.Marshal(uplinkData.RouteInfos)
			routeInfosStr = string(routeInfosByte)
			optimalRouteInfo := uplinkData.RouteInfos[0]
			for i := 1; i < len(uplinkData.RouteInfos); i++ {
				if uplinkData.RouteInfos[i].Rssi > optimalRouteInfo.Rssi {
					optimalRouteInfo = uplinkData.RouteInfos[i]
				}
			}
			uplinkData.GwId, uplinkData.Rssi, uplinkData.Snr = optimalRouteInfo.GwId, optimalRouteInfo.Rssi, optimalRouteInfo.Snr
			uplinkDatas[uplinkIndex].Rssi, uplinkDatas[uplinkIndex].Snr = optimalRouteInfo.Rssi, optimalRouteInfo.Snr

			content += fmt.Sprintf("('%s',%d,%d,%d,%d,'%s',%d,%d,%d,%d,%d,%d,'%s','%s','%s')", uplinkData.DevEui20[:16], uplinkData.DevType,
				uplinkData.DevMode, uplinkData.NwkId, uplinkData.NwkAddr, uplinkData.GwId, uplinkData.Rssi, uplinkData.Snr,
				uplinkData.Txp, uplinkData.FreqOffset, uplinkData.Cnt, uplinkData.Port, uplinkData.Data, routeInfosStr,
				now.Format("2006-01-02 15:04:05"))
			if uplinkIndex+1 < uplinkDataLen {
				content += ","
			} else {
				content += ";"
			}
		}
		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			logrus.Errorf("添加上行数据失败(%s)(%s)", erro.Error(), content)
		} else {
			logrus.Tracef("添加上行数据成功(%s)", content)
		}

		content = "UPDATE t_terminal_join_info SET rssi = CASE dev_eui "
		for _, uplinkData := range uplinkDatas {
			content += fmt.Sprintf("WHEN '%s' THEN %d ", uplinkData.DevEui20, uplinkData.Rssi)
		}
		content += "END, snr = CASE dev_eui "
		for _, uplinkData := range uplinkDatas {
			content += fmt.Sprintf("WHEN '%s' THEN %d ", uplinkData.DevEui20, uplinkData.Snr)
		}
		lossRateContent := ""
		for _, uplinkData := range uplinkDatas {
			if len(uplinkData.LossRate) > 0 {
				lossRateContent += fmt.Sprintf("WHEN '%s' THEN '%s' ", uplinkData.DevEui20, uplinkData.LossRate)
			}
		}
		if len(lossRateContent) > 0 {
			content += "END, loss_rate = CASE dev_eui " + lossRateContent
		}
		content += "END, last_data = CASE dev_eui "
		for _, uplinkData := range uplinkDatas {
			content += fmt.Sprintf("WHEN '%s' THEN '%s' ", uplinkData.DevEui20, uplinkData.Data)
		}
		content += "END, join_time = CASE dev_eui "
		for _, uplinkData := range uplinkDatas {
			content += fmt.Sprintf("WHEN '%s' THEN '%s' ", uplinkData.DevEui20, now.Format("2006-01-02 15:04:05"))
		}
		content += "END WHERE dev_eui IN ("
		for i, uplinkData := range uplinkDatas {
			if i > 0 {
				content += ","
			}
			content += fmt.Sprintf("'%s'", uplinkData.DevEui20)
		}
		content += ");"
		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			logrus.Errorf("更新终端数据信息失败(%s)(%s)", erro.Error(), content)
		} else {
			logrus.Tracef("更新终端数据信息成功(%s)", content)
		}
	}
}

// 添加下行数据
func (dc *DbControl) AddDownlinkData(downlinkDatas []DownlinkDataDb, userId uint) {
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		logrus.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		loc, _ := time.LoadLocation("Asia/Shanghai")
		now := time.Now().In(loc)
		index := uint(now.Sub(time.Date(2000, 1, 1, 0, 0, 0, 0, loc)).Hours()/24)%90 + 1
		downlinkDataLen := len(downlinkDatas)
		content := fmt.Sprintf("INSERT INTO t_downlink_data_%d_%d(`dev_eui`,`dev_type`,`dev_mode`,`nwk_id`,`nwk_addr`,`gw_id`,`cnt`,`port`,`data`,`downlink_time`) VALUES ", userId, index)

		for downlinkIndex, downlinkData := range downlinkDatas {
			content += fmt.Sprintf("('%s',%d,%d,%d,%d,'%s',%d,%d,'%s','%s')", downlinkData.DevEui20[:16], downlinkData.DevType,
				downlinkData.DevMode, downlinkData.NwkId, downlinkData.NwkAddr, downlinkData.GwId, downlinkData.Cnt,
				downlinkData.Port, downlinkData.Data, now.Format("2006-01-02 15:04:05"))
			if downlinkIndex+1 < downlinkDataLen {
				content += ","
			} else {
				content += ";"
			}
		}

		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			logrus.Errorf("添加下行数据失败(%s)(%s)", erro.Error(), content)
		}
	}
}

// 添加广播数据
func (dc *DbControl) AddBroadcastData(broadcastDatas []BroadcastDataDb, userId uint) error {
	var err error = nil
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		loc, _ := time.LoadLocation("Asia/Shanghai")
		broadcastDataLen := len(broadcastDatas)
		content := fmt.Sprintf("INSERT INTO t_broadcast_data_%d(`gw_id`,`dev_type`,`dev_mode`,`cnt`,`port`,`data`,`broadcast_time`) VALUES ", userId)

		for broadcastIndex, broadcastData := range broadcastDatas {
			content += fmt.Sprintf("('%s',%d,%d,%d,%d,'%s','%s')", broadcastData.GwId, broadcastData.DevType,
				broadcastData.DevMode, broadcastData.Cnt, broadcastData.Port, broadcastData.Data,
				time.Now().In(loc).Format("2006-01-02 15:04:05"))
			if broadcastIndex+1 < broadcastDataLen {
				content += ","
			} else {
				content += ";"
			}
		}

		if _, erro := dbClient.ExecContext(ctx, content); erro != nil {
			err = fmt.Errorf("(%s)(%s)", erro.Error(), content)
		}
	}

	return err
}

// 获取数据库的终端入网信息
func (dc *DbControl) getTerminalJoinInfo(devEui20 string) (*common.TerminalJoinInfo, error) {
	var err error = nil
	var info *common.TerminalJoinInfo
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		content := fmt.Sprintf(
			"SELECT dev_eui, dev_type, dev_mode, join_type, dev_nonce, join_nonce, rate_idx, up_slot_idx, down_slot_idx, down_len, gw_id, gw_chan, gw_freq, rssi, snr, delay_data, join_ver, user_id FROM t_terminal_join_info WHERE dev_eui = '%s';",
			devEui20)

		if rows, queryErr := dbClient.QueryContext(ctx, content); queryErr != nil {
			err = fmt.Errorf("查询终端入网信息表失败(%s)(%s)", queryErr.Error(), content)
		} else {
			defer rows.Close()
			var devEui20Sql, gwIdSql, delayDataSql sql.NullString
			var devTypeSql, devModeSql, joinTypeSql, rateIdxSql, gwChanSql, joinVerSql sql.NullInt16
			var devNonceSql, joinNonceSql, upSlotIdxSql, downSlotIdxSql, downLenSql, gwFreqSql, rssiSql, snrSql, userIdSql sql.NullInt32

			if rows.Next() {
				if scanErr := rows.Scan(
					&devEui20Sql, &devTypeSql, &devModeSql, &joinTypeSql, &devNonceSql, &joinNonceSql, &rateIdxSql,
					&upSlotIdxSql, &downSlotIdxSql, &downLenSql, &gwIdSql, &gwChanSql, &gwFreqSql, &rssiSql, &snrSql,
					&delayDataSql, &joinVerSql, &userIdSql,
				); scanErr != nil {
					err = fmt.Errorf("处理查询终端入网信息表反馈数据失败(%s)", scanErr.Error())
				} else {
					info = &common.TerminalJoinInfo{
						DevEui20:    devEui20Sql.String,
						DevType:     uint8(devTypeSql.Int16),
						DevMode:     uint8(devModeSql.Int16),
						JoinType:    uint8(joinTypeSql.Int16),
						DevNonce:    uint16(devNonceSql.Int32),
						JoinNonce:   uint32(joinNonceSql.Int32),
						RateIdx:     uint8(rateIdxSql.Int16),
						UpSlotIdx:   uint8(upSlotIdxSql.Int32),
						DownSlotIdx: uint8(downSlotIdxSql.Int32),
						DownLen:     uint16(downLenSql.Int32),
						GwId:        gwIdSql.String,
						GwChan:      uint8(gwChanSql.Int16),
						GwFreq:      uint(gwFreqSql.Int32),
						Rssi:        int(rssiSql.Int32),
						Snr:         int(snrSql.Int32),
						DelayData:   delayDataSql.String,
						JoinVer:     uint8(joinVerSql.Int16),
						UserId:      uint(userIdSql.Int32),
					}
				}
			} else {
				err = errors.New("数据库中不存在该终端入网信息")
			}
		}
	}

	return info, err
}

// 获取数据库的网关时隙使用信息
func (dc *DbControl) getGatewaySlotUseInfo(gwId string) (*common.GatewaySlotUseInfo, error) {
	var err error = nil
	var info *common.GatewaySlotUseInfo
	var dbUrl string = fmt.Sprintf("%s:%s@tcp(%s)/%s?charset=utf8", dc.initParm.UserName, dc.initParm.Password, dc.initParm.Url, dc.initParm.DataSource)
	ctx, _ := context.WithTimeout(context.Background(), dc.initParm.Timeout*time.Second)

	if dbClient, dbClientErr := sql.Open("mysql", dbUrl); dbClientErr != nil {
		err = fmt.Errorf("连接数据库失败(%s)(%s)", dbUrl, dbClientErr.Error())
	} else {
		defer dbClient.Close()
		content := fmt.Sprintf(
			"SELECT gw_id, dev_type, chan0_slot_use_tab, chan1_slot_use_tab, chan2_slot_use_tab, chan3_slot_use_tab, test_mode, alive_detail, user_id FROM t_gateway_slot_use_info WHERE gw_id = '%s';",
			gwId)

		if rows, queryErr := dbClient.QueryContext(ctx, content); queryErr != nil {
			err = fmt.Errorf("查询网关时隙使用信息表失败(%s)(%s)", queryErr.Error(), content)
		} else {
			defer rows.Close()
			var gwIdSql, chan0Sql, chan1Sql, chan2Sql, chan3Sql, aliveDetailSql sql.NullString
			var devTypeSql, testModeSql sql.NullInt16
			var userIdSql sql.NullInt32

			if rows.Next() {
				if scanErr := rows.Scan(
					&gwIdSql, &devTypeSql, &chan0Sql, &chan1Sql, &chan2Sql, &chan3Sql, &testModeSql, &aliveDetailSql, &userIdSql,
				); scanErr != nil {
					err = fmt.Errorf("处理查询网关时隙使用信息表反馈数据失败(%s)", scanErr.Error())
				} else {
					var decodeErr error
					gwAlive := GatewayAliveDetail{}
					info = &common.GatewaySlotUseInfo{
						GwId:     gwIdSql.String,
						DevType:  uint8(devTypeSql.Int16),
						TestMode: uint8(testModeSql.Int16),
						UserId:   uint(userIdSql.Int32),
						ChanNum:  0,
					}
					if _, decodeErr = hex.DecodeString(chan0Sql.String); (decodeErr != nil) || (len(chan0Sql.String)%16 != 0) {
						return nil, fmt.Errorf("Chan0SlotUseTab错误(%s)", chan0Sql.String)
					} else {
						for i := 0; i < len(chan0Sql.String)/16; i++ {
							info.Chan0SlotUseTab = append(info.Chan0SlotUseTab, chan0Sql.String[i*16:i*16+16])
						}
					}
					if _, decodeErr = hex.DecodeString(chan1Sql.String); (decodeErr != nil) || (len(chan1Sql.String)%16 != 0) {
						return nil, fmt.Errorf("Chan1SlotUseTab错误(%s)", chan1Sql.String)
					} else {
						for i := 0; i < len(chan1Sql.String)/16; i++ {
							info.Chan1SlotUseTab = append(info.Chan1SlotUseTab, chan1Sql.String[i*16:i*16+16])
						}
					}
					if _, decodeErr = hex.DecodeString(chan2Sql.String); (decodeErr != nil) || (len(chan2Sql.String)%16 != 0) {
						return nil, fmt.Errorf("Chan2SlotUseTab错误(%s)", chan2Sql.String)
					} else {
						for i := 0; i < len(chan2Sql.String)/16; i++ {
							info.Chan2SlotUseTab = append(info.Chan2SlotUseTab, chan2Sql.String[i*16:i*16+16])
						}
					}
					if _, decodeErr = hex.DecodeString(chan3Sql.String); (decodeErr != nil) || (len(chan3Sql.String)%16 != 0) {
						return nil, fmt.Errorf("Chan3SlotUseTab错误(%s)", chan3Sql.String)
					} else {
						for i := 0; i < len(chan3Sql.String)/16; i++ {
							info.Chan3SlotUseTab = append(info.Chan3SlotUseTab, chan3Sql.String[i*16:i*16+16])
						}
					}
					if aliveErr := json.Unmarshal([]byte(aliveDetailSql.String), &gwAlive); aliveErr == nil {
						info.ChanNum = gwAlive.Alive.Num
					}
				}
			} else {
				err = errors.New("数据库中不存在该网关时隙使用信息")
			}
		}
	}

	return info, err
}
