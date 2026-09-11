# [tbl_lock_phonekey](https://registry.code.tuya-inc.top/embtuyaoscategory/bt/components/tbl_smartlock_nfc)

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

BEACON开锁能力组件

### 依赖条件

实现上述功能所依赖的软硬件

## 设计细节

```c

/**
 * @brief tbl_lock_phonekey_beacon_report_handler
 *
 * @param[in] p_adv_info: p_adv_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_beacon_report_handler(TAL_BLE_ADV_REPORT_T *p_adv_info);


/**
 * @brief tbl_lock_phonekey_app_passthrough_data_handler
 *
 * @param[in] void: void
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_app_passthrough_data_handler(UINT8_T *pdata, UINT16_T data_len);

/**
 * @brief tbl_phonekey_send_msg_to_application
 *
 * @param[in] event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_phonekey_send_msg_to_application(phonekey_msg_t *phonekey_msg);

/**
 * @brief tbl_lock_phonekey_event_handler
 *
 * @param[in] event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_phonekey_event_handler(VOID_T *event);

/**
 * @brief tbl_lock_phonekey_init
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_init(VOID_T);
```



## 使用场景

### 场景1

描述具体的使用步骤

### 场景2

描述具体的使用步骤

