/*
Navicat MySQL Data Transfer

Source Server         : 192.168.110.36
Source Server Version : 80029
Source Database       : turmasslink

Target Server Type    : MYSQL
Target Server Version : 80029
File Encoding         : 65001

Date: 2026-05-08 00:32:31
*/

SET NAMES utf8mb4;
SET CHARACTER SET utf8mb4;
SET FOREIGN_KEY_CHECKS=0;

-- ----------------------------
-- Table structure for casbin_rule
-- ----------------------------
DROP TABLE IF EXISTS `casbin_rule`;
CREATE TABLE `casbin_rule` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `ptype` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `v0` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `v1` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `v2` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `v3` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `v4` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `v5` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `v6` varchar(25) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `v7` varchar(25) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  PRIMARY KEY (`id`) USING BTREE,
  UNIQUE KEY `idx_casbin_rule` (`ptype`,`v0`,`v1`,`v2`,`v3`,`v4`,`v5`,`v6`,`v7`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=3756 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of casbin_rule
-- ----------------------------

-- ----------------------------
-- Table structure for exa_customers
-- ----------------------------
DROP TABLE IF EXISTS `exa_customers`;
CREATE TABLE `exa_customers` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `customer_name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '客户名',
  `customer_phone_data` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '客户手机号',
  `sys_user_id` bigint unsigned DEFAULT NULL COMMENT '管理ID',
  `sys_user_authority_id` bigint unsigned DEFAULT NULL COMMENT '管理角色ID',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_exa_customers_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of exa_customers
-- ----------------------------

-- ----------------------------
-- Table structure for exa_file_chunks
-- ----------------------------
DROP TABLE IF EXISTS `exa_file_chunks`;
CREATE TABLE `exa_file_chunks` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `exa_file_id` bigint unsigned DEFAULT NULL,
  `file_chunk_number` bigint DEFAULT NULL,
  `file_chunk_path` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_exa_file_chunks_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of exa_file_chunks
-- ----------------------------

-- ----------------------------
-- Table structure for exa_file_upload_and_downloads
-- ----------------------------
DROP TABLE IF EXISTS `exa_file_upload_and_downloads`;
CREATE TABLE `exa_file_upload_and_downloads` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '文件名',
  `url` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '文件地址',
  `tag` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '文件标签',
  `key` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '编号',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_exa_file_upload_and_downloads_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=3 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of exa_file_upload_and_downloads
-- ----------------------------

-- ----------------------------
-- Table structure for exa_files
-- ----------------------------
DROP TABLE IF EXISTS `exa_files`;
CREATE TABLE `exa_files` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `file_name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `file_md5` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `file_path` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `chunk_total` bigint DEFAULT NULL,
  `is_finish` tinyint(1) DEFAULT NULL,
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_exa_files_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of exa_files
-- ----------------------------

-- ----------------------------
-- Table structure for jwt_blacklists
-- ----------------------------
DROP TABLE IF EXISTS `jwt_blacklists`;
CREATE TABLE `jwt_blacklists` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `jwt` text CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci COMMENT 'jwt',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_jwt_blacklists_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=238 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of jwt_blacklists
-- ----------------------------

-- ----------------------------
-- Table structure for sys_apis
-- ----------------------------
DROP TABLE IF EXISTS `sys_apis`;
CREATE TABLE `sys_apis` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `path` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT 'api路径',
  `description` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT 'api中文描述',
  `api_group` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT 'api组',
  `method` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT 'POST' COMMENT '方法',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_apis_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=174 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_apis
-- ----------------------------

-- ----------------------------
-- Table structure for sys_authorities
-- ----------------------------
DROP TABLE IF EXISTS `sys_authorities`;
CREATE TABLE `sys_authorities` (
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `authority_id` bigint unsigned NOT NULL AUTO_INCREMENT COMMENT '角色ID',
  `authority_name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '角色名',
  `parent_id` bigint unsigned DEFAULT NULL COMMENT '父角色ID',
  `default_router` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT 'dashboard' COMMENT '默认菜单',
  PRIMARY KEY (`authority_id`) USING BTREE,
  UNIQUE KEY `authority_id` (`authority_id`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=9529 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_authorities
-- ----------------------------

-- ----------------------------
-- Table structure for sys_authority_btns
-- ----------------------------
DROP TABLE IF EXISTS `sys_authority_btns`;
CREATE TABLE `sys_authority_btns` (
  `authority_id` bigint unsigned DEFAULT NULL COMMENT '角色ID',
  `sys_menu_id` bigint unsigned DEFAULT NULL COMMENT '菜单ID',
  `sys_base_menu_btn_id` bigint unsigned DEFAULT NULL COMMENT '菜单按钮ID'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_authority_btns
-- ----------------------------

-- ----------------------------
-- Table structure for sys_authority_menus
-- ----------------------------
DROP TABLE IF EXISTS `sys_authority_menus`;
CREATE TABLE `sys_authority_menus` (
  `sys_base_menu_id` bigint unsigned NOT NULL,
  `sys_authority_authority_id` bigint unsigned NOT NULL COMMENT '角色ID',
  PRIMARY KEY (`sys_base_menu_id`,`sys_authority_authority_id`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_authority_menus
-- ----------------------------

-- ----------------------------
-- Table structure for sys_auto_code_histories
-- ----------------------------
DROP TABLE IF EXISTS `sys_auto_code_histories`;
CREATE TABLE `sys_auto_code_histories` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `package` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `table_name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `request_meta` text CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci,
  `auto_code_path` text CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci,
  `injection_meta` text CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci,
  `struct_name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `struct_cn_name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `api_ids` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `flag` bigint DEFAULT NULL,
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_auto_code_histories_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_auto_code_histories
-- ----------------------------

-- ----------------------------
-- Table structure for sys_auto_codes
-- ----------------------------
DROP TABLE IF EXISTS `sys_auto_codes`;
CREATE TABLE `sys_auto_codes` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `package_name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '包名',
  `label` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '展示名',
  `desc` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '描述',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_auto_codes_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=12 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_auto_codes
-- ----------------------------

-- ----------------------------
-- Table structure for sys_base_menu_btns
-- ----------------------------
DROP TABLE IF EXISTS `sys_base_menu_btns`;
CREATE TABLE `sys_base_menu_btns` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '按钮关键key',
  `desc` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `sys_base_menu_id` bigint unsigned DEFAULT NULL COMMENT '菜单ID',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_base_menu_btns_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_base_menu_btns
-- ----------------------------

-- ----------------------------
-- Table structure for sys_base_menu_parameters
-- ----------------------------
DROP TABLE IF EXISTS `sys_base_menu_parameters`;
CREATE TABLE `sys_base_menu_parameters` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `sys_base_menu_id` bigint unsigned DEFAULT NULL,
  `type` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '地址栏携带参数为params还是query',
  `key` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '地址栏携带参数的key',
  `value` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '地址栏携带参数的值',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_base_menu_parameters_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_base_menu_parameters
-- ----------------------------

-- ----------------------------
-- Table structure for sys_base_menus
-- ----------------------------
DROP TABLE IF EXISTS `sys_base_menus`;
CREATE TABLE `sys_base_menus` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `menu_level` bigint unsigned DEFAULT NULL,
  `parent_id` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '父菜单ID',
  `path` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '路由path',
  `name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '路由name',
  `hidden` tinyint(1) DEFAULT NULL COMMENT '是否在列表隐藏',
  `component` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '对应前端文件路径',
  `sort` bigint DEFAULT NULL COMMENT '排序标记',
  `keep_alive` tinyint(1) DEFAULT NULL COMMENT '附加属性',
  `default_menu` tinyint(1) DEFAULT NULL COMMENT '附加属性',
  `title` varchar(191) COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '附加属性',
  `icon` varchar(191) COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '附加属性',
  `close_tab` tinyint(1) DEFAULT NULL COMMENT '附加属性',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_base_menus_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=64 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_base_menus
-- ----------------------------

-- ----------------------------
-- Table structure for sys_data_authority_id
-- ----------------------------
DROP TABLE IF EXISTS `sys_data_authority_id`;
CREATE TABLE `sys_data_authority_id` (
  `sys_authority_authority_id` bigint unsigned NOT NULL COMMENT '角色ID',
  `data_authority_id_authority_id` bigint unsigned NOT NULL COMMENT '角色ID',
  PRIMARY KEY (`sys_authority_authority_id`,`data_authority_id_authority_id`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_data_authority_id
-- ----------------------------

-- ----------------------------
-- Table structure for sys_dictionaries
-- ----------------------------
DROP TABLE IF EXISTS `sys_dictionaries`;
CREATE TABLE `sys_dictionaries` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '字典名（中）',
  `type` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '字典名（英）',
  `status` tinyint(1) DEFAULT NULL COMMENT '状态',
  `desc` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '描述',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_dictionaries_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=7 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_dictionaries
-- ----------------------------

-- ----------------------------
-- Table structure for sys_dictionary_details
-- ----------------------------
DROP TABLE IF EXISTS `sys_dictionary_details`;
CREATE TABLE `sys_dictionary_details` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `label` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '展示值',
  `value` bigint DEFAULT NULL COMMENT '字典值',
  `status` tinyint(1) DEFAULT NULL COMMENT '启用状态',
  `sort` bigint DEFAULT NULL COMMENT '排序标记',
  `sys_dictionary_id` bigint unsigned DEFAULT NULL COMMENT '关联标记',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_dictionary_details_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=26 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_dictionary_details
-- ----------------------------

-- ----------------------------
-- Table structure for sys_operation_records
-- ----------------------------
DROP TABLE IF EXISTS `sys_operation_records`;
CREATE TABLE `sys_operation_records` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `ip` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '请求ip',
  `method` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '请求方法',
  `path` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '请求路径',
  `status` bigint DEFAULT NULL COMMENT '请求状态',
  `latency` bigint DEFAULT NULL COMMENT '延迟',
  `agent` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '代理',
  `error_message` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '错误信息',
  `body` text CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci COMMENT '请求Body',
  `resp` text CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci COMMENT '响应Body',
  `user_id` bigint unsigned DEFAULT NULL COMMENT '用户id',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_operation_records_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=2099 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_operation_records
-- ----------------------------

-- ----------------------------
-- Table structure for sys_user_authority
-- ----------------------------
DROP TABLE IF EXISTS `sys_user_authority`;
CREATE TABLE `sys_user_authority` (
  `sys_user_id` bigint unsigned NOT NULL,
  `sys_authority_authority_id` bigint unsigned NOT NULL COMMENT '角色ID',
  PRIMARY KEY (`sys_user_id`,`sys_authority_authority_id`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_user_authority
-- ----------------------------

-- ----------------------------
-- Table structure for sys_users
-- ----------------------------
DROP TABLE IF EXISTS `sys_users`;
CREATE TABLE `sys_users` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `created_at` datetime(3) DEFAULT NULL,
  `updated_at` datetime(3) DEFAULT NULL,
  `deleted_at` datetime(3) DEFAULT NULL,
  `uuid` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '用户UUID',
  `username` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '用户登录名',
  `password` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '用户登录密码',
  `nick_name` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT '系统用户' COMMENT '用户昵称',
  `side_mode` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT 'dark' COMMENT '用户侧边主题',
  `header_img` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '用户头像',
  `base_color` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT '#fff' COMMENT '基础颜色',
  `active_color` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT '#1890ff' COMMENT '活跃颜色',
  `authority_id` bigint unsigned DEFAULT '888' COMMENT '用户角色ID',
  `phone` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '用户手机号',
  `email` varchar(191) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL COMMENT '用户邮箱',
  `enable` bigint DEFAULT '1' COMMENT '用户是否被冻结 1正常 2冻结',
  PRIMARY KEY (`id`) USING BTREE,
  KEY `idx_sys_users_deleted_at` (`deleted_at`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=29 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of sys_users
-- ----------------------------

-- ----------------------------
-- Table structure for t_broadcast_data_28
-- ----------------------------
DROP TABLE IF EXISTS `t_broadcast_data_28`;
CREATE TABLE `t_broadcast_data_28` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '广播数据ID',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `cnt` int DEFAULT NULL COMMENT '广播数据计数',
  `port` int DEFAULT NULL COMMENT '广播数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '广播数据',
  `broadcast_time` timestamp NULL DEFAULT NULL COMMENT '广播数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_broadcast_data_28
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_1
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_1`;
CREATE TABLE `t_downlink_data_28_1` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_1
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_10
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_10`;
CREATE TABLE `t_downlink_data_28_10` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_10
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_11
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_11`;
CREATE TABLE `t_downlink_data_28_11` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_11
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_12
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_12`;
CREATE TABLE `t_downlink_data_28_12` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_12
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_13
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_13`;
CREATE TABLE `t_downlink_data_28_13` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_13
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_14
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_14`;
CREATE TABLE `t_downlink_data_28_14` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_14
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_15
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_15`;
CREATE TABLE `t_downlink_data_28_15` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_15
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_16
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_16`;
CREATE TABLE `t_downlink_data_28_16` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_16
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_17
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_17`;
CREATE TABLE `t_downlink_data_28_17` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_17
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_18
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_18`;
CREATE TABLE `t_downlink_data_28_18` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_18
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_19
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_19`;
CREATE TABLE `t_downlink_data_28_19` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_19
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_2
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_2`;
CREATE TABLE `t_downlink_data_28_2` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_2
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_20
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_20`;
CREATE TABLE `t_downlink_data_28_20` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_20
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_21
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_21`;
CREATE TABLE `t_downlink_data_28_21` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_21
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_22
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_22`;
CREATE TABLE `t_downlink_data_28_22` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_22
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_23
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_23`;
CREATE TABLE `t_downlink_data_28_23` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_23
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_24
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_24`;
CREATE TABLE `t_downlink_data_28_24` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_24
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_25
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_25`;
CREATE TABLE `t_downlink_data_28_25` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_25
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_26
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_26`;
CREATE TABLE `t_downlink_data_28_26` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_26
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_27
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_27`;
CREATE TABLE `t_downlink_data_28_27` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_27
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_28
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_28`;
CREATE TABLE `t_downlink_data_28_28` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_28
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_29
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_29`;
CREATE TABLE `t_downlink_data_28_29` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_29
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_3
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_3`;
CREATE TABLE `t_downlink_data_28_3` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_3
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_30
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_30`;
CREATE TABLE `t_downlink_data_28_30` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_30
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_31
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_31`;
CREATE TABLE `t_downlink_data_28_31` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_31
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_32
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_32`;
CREATE TABLE `t_downlink_data_28_32` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_32
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_33
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_33`;
CREATE TABLE `t_downlink_data_28_33` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_33
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_34
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_34`;
CREATE TABLE `t_downlink_data_28_34` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_34
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_35
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_35`;
CREATE TABLE `t_downlink_data_28_35` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_35
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_36
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_36`;
CREATE TABLE `t_downlink_data_28_36` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_36
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_37
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_37`;
CREATE TABLE `t_downlink_data_28_37` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_37
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_38
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_38`;
CREATE TABLE `t_downlink_data_28_38` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_38
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_39
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_39`;
CREATE TABLE `t_downlink_data_28_39` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_39
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_4
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_4`;
CREATE TABLE `t_downlink_data_28_4` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_4
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_40
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_40`;
CREATE TABLE `t_downlink_data_28_40` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_40
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_41
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_41`;
CREATE TABLE `t_downlink_data_28_41` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_41
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_42
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_42`;
CREATE TABLE `t_downlink_data_28_42` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_42
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_43
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_43`;
CREATE TABLE `t_downlink_data_28_43` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_43
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_44
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_44`;
CREATE TABLE `t_downlink_data_28_44` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_44
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_45
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_45`;
CREATE TABLE `t_downlink_data_28_45` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_45
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_46
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_46`;
CREATE TABLE `t_downlink_data_28_46` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_46
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_47
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_47`;
CREATE TABLE `t_downlink_data_28_47` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_47
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_48
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_48`;
CREATE TABLE `t_downlink_data_28_48` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_48
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_49
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_49`;
CREATE TABLE `t_downlink_data_28_49` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_49
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_5
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_5`;
CREATE TABLE `t_downlink_data_28_5` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_5
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_50
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_50`;
CREATE TABLE `t_downlink_data_28_50` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_50
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_51
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_51`;
CREATE TABLE `t_downlink_data_28_51` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_51
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_52
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_52`;
CREATE TABLE `t_downlink_data_28_52` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_52
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_53
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_53`;
CREATE TABLE `t_downlink_data_28_53` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_53
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_54
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_54`;
CREATE TABLE `t_downlink_data_28_54` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_54
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_55
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_55`;
CREATE TABLE `t_downlink_data_28_55` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_55
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_56
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_56`;
CREATE TABLE `t_downlink_data_28_56` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_56
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_57
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_57`;
CREATE TABLE `t_downlink_data_28_57` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_57
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_58
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_58`;
CREATE TABLE `t_downlink_data_28_58` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_58
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_59
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_59`;
CREATE TABLE `t_downlink_data_28_59` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_59
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_6
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_6`;
CREATE TABLE `t_downlink_data_28_6` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_6
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_60
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_60`;
CREATE TABLE `t_downlink_data_28_60` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_60
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_61
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_61`;
CREATE TABLE `t_downlink_data_28_61` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_61
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_62
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_62`;
CREATE TABLE `t_downlink_data_28_62` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_62
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_63
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_63`;
CREATE TABLE `t_downlink_data_28_63` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_63
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_64
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_64`;
CREATE TABLE `t_downlink_data_28_64` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_64
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_65
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_65`;
CREATE TABLE `t_downlink_data_28_65` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_65
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_66
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_66`;
CREATE TABLE `t_downlink_data_28_66` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_66
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_67
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_67`;
CREATE TABLE `t_downlink_data_28_67` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_67
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_68
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_68`;
CREATE TABLE `t_downlink_data_28_68` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_68
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_69
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_69`;
CREATE TABLE `t_downlink_data_28_69` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_69
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_7
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_7`;
CREATE TABLE `t_downlink_data_28_7` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_7
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_70
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_70`;
CREATE TABLE `t_downlink_data_28_70` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_70
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_71
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_71`;
CREATE TABLE `t_downlink_data_28_71` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_71
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_72
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_72`;
CREATE TABLE `t_downlink_data_28_72` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_72
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_73
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_73`;
CREATE TABLE `t_downlink_data_28_73` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_73
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_74
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_74`;
CREATE TABLE `t_downlink_data_28_74` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_74
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_75
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_75`;
CREATE TABLE `t_downlink_data_28_75` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_75
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_76
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_76`;
CREATE TABLE `t_downlink_data_28_76` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_76
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_77
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_77`;
CREATE TABLE `t_downlink_data_28_77` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_77
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_78
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_78`;
CREATE TABLE `t_downlink_data_28_78` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_78
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_79
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_79`;
CREATE TABLE `t_downlink_data_28_79` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_79
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_8
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_8`;
CREATE TABLE `t_downlink_data_28_8` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_8
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_80
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_80`;
CREATE TABLE `t_downlink_data_28_80` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_80
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_81
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_81`;
CREATE TABLE `t_downlink_data_28_81` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_81
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_82
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_82`;
CREATE TABLE `t_downlink_data_28_82` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_82
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_83
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_83`;
CREATE TABLE `t_downlink_data_28_83` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_83
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_84
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_84`;
CREATE TABLE `t_downlink_data_28_84` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_84
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_85
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_85`;
CREATE TABLE `t_downlink_data_28_85` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_85
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_86
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_86`;
CREATE TABLE `t_downlink_data_28_86` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_86
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_87
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_87`;
CREATE TABLE `t_downlink_data_28_87` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_87
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_88
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_88`;
CREATE TABLE `t_downlink_data_28_88` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_88
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_89
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_89`;
CREATE TABLE `t_downlink_data_28_89` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_89
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_9
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_9`;
CREATE TABLE `t_downlink_data_28_9` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_9
-- ----------------------------

-- ----------------------------
-- Table structure for t_downlink_data_28_90
-- ----------------------------
DROP TABLE IF EXISTS `t_downlink_data_28_90`;
CREATE TABLE `t_downlink_data_28_90` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '下行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `cnt` int DEFAULT NULL COMMENT '下行数据计数',
  `port` int DEFAULT NULL COMMENT '下行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '下行数据',
  `downlink_time` timestamp NULL DEFAULT NULL COMMENT '下行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_downlink_data_28_90
-- ----------------------------

-- ----------------------------
-- Table structure for t_gateway_basic_info
-- ----------------------------
DROP TABLE IF EXISTS `t_gateway_basic_info`;
CREATE TABLE `t_gateway_basic_info` (
  `gw_id` varchar(16) CHARACTER SET utf8mb3 COLLATE utf8_general_ci NOT NULL,
  `dev_type` tinyint DEFAULT NULL,
  `dev_mode` tinyint DEFAULT NULL,
  `nwk_num` int DEFAULT NULL,
  `bcn_freq` int DEFAULT NULL,
  `chan0_freq` int DEFAULT NULL,
  `chan1_freq` int DEFAULT NULL,
  `chan2_freq` int DEFAULT NULL,
  `chan3_freq` int DEFAULT NULL,
  `freq_major` int DEFAULT NULL,
  `freq_minor` int DEFAULT NULL,
  `txp` tinyint DEFAULT NULL,
  `slot_cfg` varchar(840) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `gps_enable` tinyint DEFAULT NULL,
  `rate_num` int DEFAULT NULL,
  `rate_mode1` int DEFAULT NULL,
  `uplink_len1` int DEFAULT NULL,
  `downlink_len1` int DEFAULT NULL,
  `rate_mode2` int DEFAULT NULL,
  `uplink_len2` int DEFAULT NULL,
  `downlink_len2` int DEFAULT NULL,
  `rate_mode3` int DEFAULT NULL,
  `uplink_len3` int DEFAULT NULL,
  `downlink_len3` int DEFAULT NULL,
  `rate_mode4` int DEFAULT NULL,
  `uplink_len4` int DEFAULT NULL,
  `downlink_len4` int DEFAULT NULL,
  `frame_len` int DEFAULT NULL,
  `tdd_num` int DEFAULT NULL,
  `wor_mode` tinyint DEFAULT NULL,
  `wor_freq` int DEFAULT NULL,
  `wor_period` int DEFAULT NULL,
  `related_id` varchar(16) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `description` varchar(64) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `user_id` int DEFAULT NULL,
  PRIMARY KEY (`gw_id`) USING BTREE
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3 ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of t_gateway_basic_info
-- ----------------------------

-- ----------------------------
-- Table structure for t_gateway_profile_info
-- ----------------------------
DROP TABLE IF EXISTS `t_gateway_profile_info`;
CREATE TABLE `t_gateway_profile_info` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '网关Profile的ID',
  `profile_name` varchar(128) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `dev_type` tinyint DEFAULT NULL,
  `dev_mode` tinyint DEFAULT NULL,
  `nwk_num` int DEFAULT NULL,
  `freq_major` int DEFAULT NULL,
  `freq_minor` int DEFAULT NULL,
  `slot_cfg` varchar(840) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `rate_num` int DEFAULT NULL,
  `rate_mode1` int DEFAULT NULL,
  `uplink_len1` int DEFAULT NULL,
  `downlink_len1` int DEFAULT NULL,
  `rate_mode2` int DEFAULT NULL,
  `uplink_len2` int DEFAULT NULL,
  `downlink_len2` int DEFAULT NULL,
  `rate_mode3` int DEFAULT NULL,
  `uplink_len3` int DEFAULT NULL,
  `downlink_len3` int DEFAULT NULL,
  `rate_mode4` int DEFAULT NULL,
  `uplink_len4` int DEFAULT NULL,
  `downlink_len4` int DEFAULT NULL,
  `tdd_num` int DEFAULT NULL,
  `user_id` int DEFAULT NULL,
  PRIMARY KEY (`id`) USING BTREE
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3 ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of t_gateway_profile_info
-- ----------------------------

-- ----------------------------
-- Table structure for t_gateway_slot_use_info
-- ----------------------------
DROP TABLE IF EXISTS `t_gateway_slot_use_info`;
CREATE TABLE `t_gateway_slot_use_info` (
  `gw_id` varchar(16) CHARACTER SET utf8mb3 COLLATE utf8_general_ci NOT NULL,
  `dev_type` tinyint DEFAULT NULL,
  `chan0_slot_use_tab` varchar(1600) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `chan1_slot_use_tab` varchar(1600) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `chan2_slot_use_tab` varchar(1600) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `chan3_slot_use_tab` varchar(1600) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `test_mode` tinyint DEFAULT NULL,
  `alive_time` varchar(32) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `alive_detail` varchar(512) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `scan_result` text CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `user_id` int DEFAULT NULL,
  PRIMARY KEY (`gw_id`) USING BTREE
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3 ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of t_gateway_slot_use_info
-- ----------------------------

-- ----------------------------
-- Table structure for t_terminal_basic_info
-- ----------------------------
DROP TABLE IF EXISTS `t_terminal_basic_info`;
CREATE TABLE `t_terminal_basic_info` (
  `dev_eui` varchar(20) CHARACTER SET utf8mb3 COLLATE utf8_general_ci NOT NULL,
  `dev_type` tinyint DEFAULT NULL,
  `dev_mode` tinyint DEFAULT NULL,
  `addr_mode` tinyint DEFAULT NULL,
  `nwk_id` int DEFAULT NULL,
  `nwk_addr` int DEFAULT NULL,
  `security_mode` tinyint DEFAULT NULL,
  `root_key` varchar(32) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `wor_id` int DEFAULT NULL,
  `related_id` varchar(16) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `description` varchar(64) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `user_id` int DEFAULT NULL,
  PRIMARY KEY (`dev_eui`) USING BTREE
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3 ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of t_terminal_basic_info
-- ----------------------------

-- ----------------------------
-- Table structure for t_terminal_join_info
-- ----------------------------
DROP TABLE IF EXISTS `t_terminal_join_info`;
CREATE TABLE `t_terminal_join_info` (
  `dev_eui` varchar(20) CHARACTER SET utf8mb3 COLLATE utf8_general_ci NOT NULL,
  `dev_type` tinyint DEFAULT NULL,
  `dev_mode` tinyint DEFAULT NULL,
  `join_type` tinyint DEFAULT NULL,
  `dev_nonce` int DEFAULT NULL,
  `join_nonce` int DEFAULT NULL,
  `rate_idx` int DEFAULT NULL,
  `up_slot_idx` int DEFAULT NULL,
  `down_slot_idx` int DEFAULT NULL,
  `down_len` int DEFAULT NULL,
  `gw_id` varchar(16) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `gw_chan` tinyint DEFAULT NULL,
  `gw_freq` int DEFAULT NULL,
  `rssi` int DEFAULT NULL,
  `snr` int DEFAULT NULL,
  `loss_rate` varchar(100) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `last_data` varchar(4096) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `delay_data` varchar(4096) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `join_ver` tinyint DEFAULT NULL,
  `join_time` timestamp NULL DEFAULT NULL,
  `user_id` int DEFAULT NULL,
  PRIMARY KEY (`dev_eui`) USING BTREE
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3 ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of t_terminal_join_info
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_1
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_1`;
CREATE TABLE `t_uplink_data_28_1` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_1
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_10
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_10`;
CREATE TABLE `t_uplink_data_28_10` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_10
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_11
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_11`;
CREATE TABLE `t_uplink_data_28_11` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_11
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_12
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_12`;
CREATE TABLE `t_uplink_data_28_12` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_12
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_13
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_13`;
CREATE TABLE `t_uplink_data_28_13` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_13
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_14
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_14`;
CREATE TABLE `t_uplink_data_28_14` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_14
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_15
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_15`;
CREATE TABLE `t_uplink_data_28_15` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_15
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_16
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_16`;
CREATE TABLE `t_uplink_data_28_16` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_16
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_17
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_17`;
CREATE TABLE `t_uplink_data_28_17` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_17
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_18
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_18`;
CREATE TABLE `t_uplink_data_28_18` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_18
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_19
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_19`;
CREATE TABLE `t_uplink_data_28_19` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_19
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_2
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_2`;
CREATE TABLE `t_uplink_data_28_2` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_2
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_20
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_20`;
CREATE TABLE `t_uplink_data_28_20` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_20
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_21
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_21`;
CREATE TABLE `t_uplink_data_28_21` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_21
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_22
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_22`;
CREATE TABLE `t_uplink_data_28_22` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_22
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_23
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_23`;
CREATE TABLE `t_uplink_data_28_23` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_23
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_24
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_24`;
CREATE TABLE `t_uplink_data_28_24` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_24
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_25
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_25`;
CREATE TABLE `t_uplink_data_28_25` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_25
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_26
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_26`;
CREATE TABLE `t_uplink_data_28_26` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_26
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_27
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_27`;
CREATE TABLE `t_uplink_data_28_27` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_27
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_28
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_28`;
CREATE TABLE `t_uplink_data_28_28` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_28
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_29
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_29`;
CREATE TABLE `t_uplink_data_28_29` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_29
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_3
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_3`;
CREATE TABLE `t_uplink_data_28_3` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_3
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_30
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_30`;
CREATE TABLE `t_uplink_data_28_30` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_30
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_31
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_31`;
CREATE TABLE `t_uplink_data_28_31` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_31
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_32
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_32`;
CREATE TABLE `t_uplink_data_28_32` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_32
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_33
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_33`;
CREATE TABLE `t_uplink_data_28_33` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_33
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_34
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_34`;
CREATE TABLE `t_uplink_data_28_34` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_34
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_35
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_35`;
CREATE TABLE `t_uplink_data_28_35` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_35
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_36
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_36`;
CREATE TABLE `t_uplink_data_28_36` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_36
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_37
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_37`;
CREATE TABLE `t_uplink_data_28_37` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_37
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_38
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_38`;
CREATE TABLE `t_uplink_data_28_38` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_38
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_39
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_39`;
CREATE TABLE `t_uplink_data_28_39` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_39
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_4
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_4`;
CREATE TABLE `t_uplink_data_28_4` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_4
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_40
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_40`;
CREATE TABLE `t_uplink_data_28_40` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_40
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_41
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_41`;
CREATE TABLE `t_uplink_data_28_41` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_41
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_42
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_42`;
CREATE TABLE `t_uplink_data_28_42` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_42
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_43
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_43`;
CREATE TABLE `t_uplink_data_28_43` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_43
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_44
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_44`;
CREATE TABLE `t_uplink_data_28_44` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_44
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_45
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_45`;
CREATE TABLE `t_uplink_data_28_45` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_45
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_46
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_46`;
CREATE TABLE `t_uplink_data_28_46` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_46
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_47
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_47`;
CREATE TABLE `t_uplink_data_28_47` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_47
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_48
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_48`;
CREATE TABLE `t_uplink_data_28_48` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_48
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_49
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_49`;
CREATE TABLE `t_uplink_data_28_49` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_49
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_5
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_5`;
CREATE TABLE `t_uplink_data_28_5` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_5
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_50
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_50`;
CREATE TABLE `t_uplink_data_28_50` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_50
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_51
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_51`;
CREATE TABLE `t_uplink_data_28_51` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_51
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_52
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_52`;
CREATE TABLE `t_uplink_data_28_52` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_52
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_53
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_53`;
CREATE TABLE `t_uplink_data_28_53` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_53
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_54
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_54`;
CREATE TABLE `t_uplink_data_28_54` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_54
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_55
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_55`;
CREATE TABLE `t_uplink_data_28_55` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_55
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_56
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_56`;
CREATE TABLE `t_uplink_data_28_56` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_56
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_57
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_57`;
CREATE TABLE `t_uplink_data_28_57` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_57
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_58
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_58`;
CREATE TABLE `t_uplink_data_28_58` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_58
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_59
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_59`;
CREATE TABLE `t_uplink_data_28_59` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_59
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_6
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_6`;
CREATE TABLE `t_uplink_data_28_6` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_6
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_60
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_60`;
CREATE TABLE `t_uplink_data_28_60` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_60
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_61
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_61`;
CREATE TABLE `t_uplink_data_28_61` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_61
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_62
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_62`;
CREATE TABLE `t_uplink_data_28_62` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_62
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_63
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_63`;
CREATE TABLE `t_uplink_data_28_63` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_63
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_64
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_64`;
CREATE TABLE `t_uplink_data_28_64` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_64
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_65
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_65`;
CREATE TABLE `t_uplink_data_28_65` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_65
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_66
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_66`;
CREATE TABLE `t_uplink_data_28_66` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_66
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_67
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_67`;
CREATE TABLE `t_uplink_data_28_67` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_67
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_68
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_68`;
CREATE TABLE `t_uplink_data_28_68` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_68
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_69
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_69`;
CREATE TABLE `t_uplink_data_28_69` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_69
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_7
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_7`;
CREATE TABLE `t_uplink_data_28_7` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_7
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_70
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_70`;
CREATE TABLE `t_uplink_data_28_70` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_70
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_71
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_71`;
CREATE TABLE `t_uplink_data_28_71` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_71
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_72
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_72`;
CREATE TABLE `t_uplink_data_28_72` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_72
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_73
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_73`;
CREATE TABLE `t_uplink_data_28_73` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_73
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_74
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_74`;
CREATE TABLE `t_uplink_data_28_74` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_74
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_75
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_75`;
CREATE TABLE `t_uplink_data_28_75` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_75
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_76
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_76`;
CREATE TABLE `t_uplink_data_28_76` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_76
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_77
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_77`;
CREATE TABLE `t_uplink_data_28_77` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_77
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_78
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_78`;
CREATE TABLE `t_uplink_data_28_78` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_78
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_79
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_79`;
CREATE TABLE `t_uplink_data_28_79` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_79
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_8
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_8`;
CREATE TABLE `t_uplink_data_28_8` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_8
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_80
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_80`;
CREATE TABLE `t_uplink_data_28_80` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_80
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_81
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_81`;
CREATE TABLE `t_uplink_data_28_81` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_81
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_82
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_82`;
CREATE TABLE `t_uplink_data_28_82` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_82
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_83
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_83`;
CREATE TABLE `t_uplink_data_28_83` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_83
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_84
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_84`;
CREATE TABLE `t_uplink_data_28_84` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_84
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_85
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_85`;
CREATE TABLE `t_uplink_data_28_85` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_85
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_86
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_86`;
CREATE TABLE `t_uplink_data_28_86` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_86
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_87
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_87`;
CREATE TABLE `t_uplink_data_28_87` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_87
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_88
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_88`;
CREATE TABLE `t_uplink_data_28_88` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_88
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_89
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_89`;
CREATE TABLE `t_uplink_data_28_89` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_89
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_9
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_9`;
CREATE TABLE `t_uplink_data_28_9` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_9
-- ----------------------------

-- ----------------------------
-- Table structure for t_uplink_data_28_90
-- ----------------------------
DROP TABLE IF EXISTS `t_uplink_data_28_90`;
CREATE TABLE `t_uplink_data_28_90` (
  `id` bigint NOT NULL AUTO_INCREMENT COMMENT '上行数据ID',
  `dev_eui` varchar(16) DEFAULT NULL COMMENT '设备EUI',
  `dev_type` tinyint DEFAULT NULL COMMENT '设备类型',
  `dev_mode` tinyint DEFAULT NULL COMMENT '设备模式',
  `nwk_id` int DEFAULT NULL COMMENT '网络ID',
  `nwk_addr` int DEFAULT NULL COMMENT '网络地址',
  `gw_id` varchar(16) DEFAULT NULL COMMENT '网关ID',
  `rssi` int DEFAULT NULL COMMENT '上行数据RSSI',
  `snr` int DEFAULT NULL COMMENT '上行数据SNR',
  `txp` int DEFAULT NULL COMMENT '发射功率',
  `freq_offset` int DEFAULT NULL COMMENT '频偏',
  `cnt` int DEFAULT NULL COMMENT '上行数据计数',
  `port` int DEFAULT NULL COMMENT '上行数据端口',
  `data` varchar(4096) DEFAULT NULL COMMENT '上行数据',
  `route_infos` varchar(1000) DEFAULT NULL COMMENT '路由信息',
  `uplink_time` timestamp NULL DEFAULT NULL COMMENT '上行数据时间',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3;

-- ----------------------------
-- Records of t_uplink_data_28_90
-- ----------------------------

-- ----------------------------
-- Table structure for t_user_application
-- ----------------------------
DROP TABLE IF EXISTS `t_user_application`;
CREATE TABLE `t_user_application` (
  `user_id` int NOT NULL,
  `mode` varchar(32) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `protocol` varchar(8) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `ip` varchar(128) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `port` int DEFAULT NULL,
  `user_name` varchar(32) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `password` varchar(32) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `uplink_topic` varchar(128) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  `downlink_topic` varchar(128) CHARACTER SET utf8mb3 COLLATE utf8_general_ci DEFAULT NULL,
  PRIMARY KEY (`user_id`) USING BTREE
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3 ROW_FORMAT=DYNAMIC;

-- ----------------------------
-- Records of t_user_application
-- ----------------------------
SET FOREIGN_KEY_CHECKS=1;
