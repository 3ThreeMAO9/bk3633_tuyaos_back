# [tbl_lock_ble_gw](https://registry.code.tuya-inc.top/embtuyaoscategory/bt/components/tbl_smartlock_ble_gw)

[CDE](https://cde.tuya-inc.com:7799/projects/200846/summary?projectId=200846) 

## 文件列表

| 名称     | 是否必须 | 说明      |
| -------- | ------- | --------- |
| include  | 必选  | 头文件目录，存放对外头文件，可以有子文件夹 |
| src      | 可选    | 源文件目录，存放源文件和对内头文件，可以有子文件夹 |
| config.json | 必选 | 组件依赖描述文件（保留，暂不使用） |
| IoTOSconfig | 可选 | 组件能力配置文件，通过宏定义配置组件的能力 |
| local.mk | 必选  | 组件编译描述文件（选择编译的源文件/头文件时依赖IoTOSconfig文件） |
| README.md | 必选 | 描述文档 |
| .git/.gitignore | 可选 | 忽略 |

## 功能描述

门锁支持网关连接能力

### 依赖条件

实现上述功能所依赖的软硬件

## 设计细节

```c
/**
 * @brief tbl_lock_hold_ble_gw_conn_request
 *
 * @param[in] keep_period: keep_period
 * @param[in] ble_adv_interval: ble_adv_interval
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_hold_ble_gw_conn_request(UINT32_T keep_period, UINT32_T ble_adv_interval);

/**
 * @brief tbl_lock_release_ble_gw_conn_request
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_release_ble_gw_conn_request(VOID_T);

/**
 * @brief tbl_lock_disconnect_ble_gw_conn
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_disconnect_ble_gw_conn(VOID_T);
```



## 使用场景

### 场景1

本地产生开关锁/告警记录时，若设备未联云，则请求网关连接

当蓝牙连接成功或超时未连接，则取消请求网关连接状态

### 场景2

网关处于连接状态超时状态时，则主动断开网关连接以降低功耗

