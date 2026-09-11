/**
 * @file tdl_lock_phonekey_port.h
 * @brief This is tdl_lock_phonekey_port file
 * @version 1.0
 * @date 2024-08-21
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDL_LOCK_PHONEKEY_PORT_H__
#define __TDL_LOCK_PHONEKEY_PORT_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "app_config.h"

#if (!IS_INTEGRATED_WITH_LOCK_SDK)
#include "tbl_lock_phonekey_def.h"
#include "tal_sw_timer.h"
#include "tal_log.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TUYA_LOCK_CHECK_NULL_RETURN(x, y)\
    do{\
        if (NULL == (x)) {\
            tbl_lock_log_info("%s malloc failed.", __func__);\
            return (y);\
        }\
    }while (0)

#define global_err_log_info(...)            TAL_PR_ERR(__VA_ARGS__)
#define global_err_log_hexdump_info(...)    TAL_PR_HEXDUMP_ERR(__VA_ARGS__)

#define tbl_lock_log_info(...)              TAL_PR_INFO(__VA_ARGS__)
#define tbl_lock_log_hexdump_info(...)      TAL_PR_HEXDUMP_INFO(__VA_ARGS__)

/**@brief    open doorlock authentication type */
typedef enum {
    AUTHENTICATION_TYPE_NONE = 0,
    AUTHENTICATION_TYPE_PWD,                    //!< user/common password auth
    AUTHENTICATION_TYPE_NFC,                    //!< nfc auth
    AUTHENTICATION_TYPE_FP,                     //!< fingerprint auth
    AUTHENTICATION_TYPE_BLE,                    //!< local ble auth, unlock via ble near field
    AUTHENTICATION_TYPE_APP_REMOTE,             //!< remote ble auth, unlock via ble gataway
    AUTHENTICATION_TYPE_AUDIO_REMOTE,           //!< remote audio auth, unlock via alexa/google audio dev
    AUTHENTICATION_TYPE_DYNAMIC_PWD,            //!< dynamic password
    AUTHENTICATION_TYPE_OFFLINE_PWD,            //!< offline password
    AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ONE,  //!< clear single offline password
    AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ALL,  //!< clear all offline passwords
    AUTHENTICATION_TYPE_TEMPORARY_PWD,          //!< temporary password
    AUTHENTICATION_TYPE_MECHANICAL_KEY,         //!< mechanical key
    AUTHENTICATION_TYPE_COMBINE,                //!< Combined auth, such as password+fingerprint

    AUTHENTICATION_TYPE_FACEID,                 //!< Face recognition auth
    AUTHENTICATION_TYPE_IRIS,                   //!< iris recognition auth
    AUTHENTICATION_TYPE_PALM_VEIN,              //!< palm vein / palm print auth
    AUTHENTICATION_TYPE_FINGER_VEIN,            //!< Finger vein auth
    AUTHENTICATION_TYPE_INSIDE_HANDLE,          //!< Inner handle
    AUTHENTICATION_TYPE_BLE_NEAR_FIELD,         //!< ble near field unlock
    AUTHENTICATION_TYPE_HOMEKIT,                //!< via homekit unlock
    AUTHENTICATION_TYPE_WRC,                    //!< wireless remote controller unlock
    AUTHENTICATION_TYPE_BTKEY,                  //!< fitting-bluetooth key

    AUTHENTICATION_TYPE_PHONEKEY,              //!< phone key

    AUTHENTICATION_TYPE_FACTORY = 0xFE,         //!< in factory state unlock auth
} ENUM_OPEN_LOCK_METHOD_TYPE;

typedef enum {
    EKEYS_ATTR_VERIFY_PASS          = ( 0 ),    //!< ekeys attr ok
    EKEYS_ATTR_NOT_AVAILABLE        = ( -1 ),   //!< ekeys attr err, current is unavailable
    EKEYS_ATTR_AVAILABLE_CNT_ERR    = ( -2 ),   //!< ekeys attr err, effective times used up
    EKEYS_ATTR_TIME_SYNC_ERR        = ( -3 ),   //!< ekeys attr err, time is not sync
    EKEYS_ATTR_START_TIME_ERR       = ( -4 ),   //!< ekeys attr err, current time(timestamp) < ekeys effective start timestamp
    EKEYS_ATTR_END_TIME_ERR         = ( -5 ),   //!< ekeys attr err, current time(timestamp) > ekeys effective ending timestamp
    EKEYS_ATTR_PERIOD_ERR           = ( -6 ),   //!< ekeys attr err, not within repeated days
    EKEYS_ATTR_PERIOD_START_TIME_ERR= ( -7 ),   //!< ekeys attr err, current time(hh:mm) < ekeys effective start timeslot(hh:mm)
    EKEYS_ATTR_PERIOD_END_TIME_ERR  = ( -8 ),   //!< ekeys attr err, current time(hh:mm) > ekeys effective ending timeslot(hh:mm)
    EKEYS_ATTR_IS_NOT_EXIST         = ( -9 ),   //!< not exist ekeys
} TYSL_EKEYS_ATTR_ERR_CODE;

#define CFG_INFO_PHONEKEY_UNLOCK_STU_ADDR           0

#define ADV_HOLD_PHONEKEY_BEACON                    1
#define ADV_RELEASE_PHONEKEY_BEACON                 2
            
/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef OPERATE_RET (*phonekey_send_msg_to_app)(VOID_T);

typedef struct {
    OPERATE_RET (*ndef_write_partial)(UINT32_T, UINT8_T*, UINT16_T);
    OPERATE_RET (*ndef_read_all)(UINT8_T*, UINT16_T);
    OPERATE_RET (*ndef_write_all)(UINT8_T*, UINT16_T);
    OPERATE_RET (*silent_state_setting)(BOOL_T);
    OPERATE_RET (*init)(phonekey_send_msg_to_app);
} tdl_phonekey_ops_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern tdl_phonekey_ops_t      tdl_phonekey_ops;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tuya_smartlock_event_send
 *
 * @param[in] *comm_event: *comm_event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tuya_smartlock_event_send(smartlock_evt_param_t *comm_event);


// 要重新定义
OPERATE_RET tbl_lock_ekeys_update_match_err_state(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, INT32_T match_result, UINT16_T ret);
VOID_T interactive_user_auth_failed(VOID_T);
VOID_T interactive_alarm_continue_retry_errs_locking(ENUM_OPEN_LOCK_EKEYS_TYPE open_lock_type);
OPERATE_RET tbl_lock_already_unlock_pending_handler(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type);
TYSL_EKEYS_ATTR_ERR_CODE tbl_lock_ekeys_ekeys_match_directly(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT64_T ekey_content, UINT8_T ekey_content_len, UINT16_T *ekey_index);
OPERATE_RET tbl_lock_auth_success_open_doorlock_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T ekeys_sn);
OPERATE_RET tbl_lock_trigger_enter_binding_network_status(VOID_T);
OPERATE_RET tbl_lock_storage_write_cfg_info(UINT32_T addr, UINT8_T *data, UINT16_T len);
OPERATE_RET fstorage_pk_ndef_info_read_data(UINT8_T *data, UINT16_T len);
OPERATE_RET fstorage_pk_ndef_info_write_data(UINT8_T *data, UINT16_T len);
OPERATE_RET tbl_lock_vbat_lowpower_led_indicate(VOID_T);
OPERATE_RET tbl_lock_ble_advertising_pending_start(UINT8_T adv_evt, UINT32_T period);
OPERATE_RET tbl_lock_ble_advertising_stop(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* IS_INTEGRATED_WITH_LOCK_SDK*/

#endif /* __TDL_LOCK_PHONEKEY_PORT_H__ */

