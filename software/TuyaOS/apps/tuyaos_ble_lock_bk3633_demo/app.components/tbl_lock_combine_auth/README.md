# [tbl_lock_combine_auth](https://registry.code.tuya-inc.top/embtuyaoscategory/bt/components/tbl_smartlock_combine_auth)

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

门锁双重验证开锁逻辑

### 依赖条件

实现上述功能所依赖的软硬件

## 设计细节

```c
//!< Any two unlocking modes or Appoint two unlocking modes 
#define COMBINE_AUTH_TYPE                                       ( COMBINE_AUTH_APPOINT_TYPE )    

//!< The restriction must be different user
#define COMBINE_AUTH_RESTRICT_MUST_BE_DIFFERENT_ACCOUNT         ( 1 )        

//!< Combine auth record used ned DP74, otherwise DP57
#define COMBINE_AUTH_RECORD_WITH_MORE_INFO                      ( 1 )                               
```

```c
/**
 * @brief tbl_lock_combine_auth_clear_mark_stu
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_combine_auth_clear_mark_stu(VOID_T);

/**
 * @brief tbl_lock_combine_auth_pending
 *
 * @param[in] auth_type: auth_type
 * @param[in] user_id: user_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_COMBINE_AUTH_STAGE tbl_lock_combine_auth_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T  user_id);

/**
 * @brief tbl_lock_combine_auth_record_report
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_combine_auth_record_report(VOID_T);

/**
 * @brief tbl_lock_combine_mode_get_another_auth_type
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_OPEN_LOCK_METHOD_TYPE tbl_lock_combine_mode_get_another_auth_type(ENUM_OPEN_LOCK_METHOD_TYPE current_auth);
```



## 使用场景

### 场景1

双重验证开锁鉴权，提示和日志上报

### 场景2

双重验证开锁鉴权窗口时间

