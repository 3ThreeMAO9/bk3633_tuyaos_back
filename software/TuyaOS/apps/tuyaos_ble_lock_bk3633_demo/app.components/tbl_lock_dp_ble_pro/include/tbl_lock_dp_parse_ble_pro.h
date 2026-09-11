/**
 * @file tbl_lock_dp_parse_ble_pro.h
 * @brief This is tbl_lock_dp_parse_ble_pro file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_DP_PARSE_BLE_PRO_H__
#define __TBL_LOCK_DP_PARSE_BLE_PRO_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_lock_comm_def.h"
#include "tbl_lock_ble_parts.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/*
 *  tuya smartlock ble pro public dpid
 *////todo
// crud ekeys dps
#define TUYA_DP_ADD_OLT                                 ( 1  )  //!< add electronic key type.
#define TUYA_DP_DEL_OLT                                 ( 2  )  //!< delete electronic key type.
#define TUYA_DP_CFG_OLT                                 ( 3  )  //!< config electronic key type.
#define TUYA_DP_REMOTE_VIEWING                          ( 4  )  //!< remote viewing video
#define TUYA_DP_MANUAL_CLOSE_DOORLOCK                   ( 46 )  //!< manual close doorlock
#if 0
#define TUYA_DP_FREEZE_ACCOUNT                          ( 49 )  //!< freeze user
#define TUYA_DP_UNFREEZE_ACCOUNT                        ( 50 )  //!< unfreeze user
#endif
#define TUYA_DP_SYNC_ALL_OPEN_LOCK_TYPE_LIST            ( 54 )  //!< synchronous all ekeys list,wifi channel temporary pwd Dispersion

// temporary passowrd
#define TUYA_DP_ADD_TEMPORARY_PWD                       ( 51 )  //!< add temporary passowrd
#define TUYA_DP_DEL_TEMPORARY_PWD                       ( 52 )  //!< delete temporary passowrd
#define TUYA_DP_CFG_TEMPORARY_PWD                       ( 53 )  //!< config/modify temporary passowrd

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
#define TUYA_DP_REMOTE_UNLOCK_REQ_COUNTDOWN             ( 35 )  //!< Wi-Fi remote unlock request countdown.
#define TUYA_DP_REQ_REALTIME_REMOTE_UNLOCK              ( 91 )  //!< Request realtime remote unlock.
#endif

#define TUYA_DP_REMOTE_UNLOCK                           ( 61 )  //!< remote unlock dp

#define TUYA_SBP_DP_REQ_RECORD_REPORT                   ( 69 )  //!< notify upload history records[dev with ble parts function]
#define TUYA_SBP_DP_LOCK_OPENED_RECORD                  ( 72 )  //!< unlock record [dev with ble parts function]
#define TUYA_SBP_DP_MASTER_OPEN_LOCK                    ( 71 )  //!< new ble open lock [dev with ble parts function]

#define TUYA_SBP_DP_SET_MASTER_SRAND_NUM                ( 70 )  //!< set master srand num [dev with ble parts function]
#define TUYA_DP_SET_REMOTE_UNLOCK_SECRET_KEY            ( 73 )  //!< set remote unlock secretkey

// record
#define TUYA_DP_RECORD_FP_LOCK_OPENED                   ( 12 )  //!< Local fingerprint unlock record.
#define TUYA_DP_RECORD_COMMON_PWD_LOCK_OPENED           ( 13 )  //!< Local normal password unlock record.
#define TUYA_DP_RECORD_DYNAMIC_PWD_LOCK_OPENED          ( 14 )  //!< Dynamic password unlock record.
#define TUYA_DP_RECORD_NFC_LOCK_OPENED                  ( 15 )  //!< Local door card unlock record.
#define TUYA_DP_RECORD_MECHANICAL_KEY_LOCK_OPENED       ( 16 )  //!< Mechanical key unlock record.
#define TUYA_DP_RECORD_LOCK_OPENED_INSIDE               ( 18 )  //!< The door opens from the insid record
#define TUYA_DP_RECORD_APP_REMOTE_LOCK_OPENED           ( 62 )  //!< remote open lock by app record
#define TUYA_DP_RECORD_AUDIO_REMOTE_LOCK_OPENED         ( 63 )  //!< remote open lock audio app record

#define TUYA_DP_RECORD_FACEID_LOCK_OPENED               ( 39 )  //!< Local face unlock record.
#define TUYA_DP_RECORD_IRIS_LOCK_OPENED                 ( 41 )  //!< Local iris unlock record.
#define TUYA_DP_RECORD_PALM_VEIN_LOCK_OPENED            ( 42 )  //!< Local palm print / palm vein unlock record.
#define TUYA_DP_RECORD_FINGER_VEIN_LOCK_OPENED          ( 43 )  //!< Local finger vein unlock record.
#define TUYA_DP_RECORD_TEMPORARY_PWD_LOCK_OPENED        ( 55 )  //!< temporary passowrd open lock record
#define TUYA_DP_RECORD_DOORBELL_CALL                    ( 24 )  //!< Doorbell call record.
#define TUYA_DP_RECORD_BLE_OPEN_LOCK                    ( 19 )  //!< ble unlock record.

// offline password dp
#define TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ONE            ( 65 )  //!< clear once offline password record
#define TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ALL            ( 66 )  //!< clear all offline password record
#define TUYA_DP_RECORD_OFFLINE_PWD_LOCK_OPENED          ( 67 )  //!< offline password open lock record

#define TUYA_DP_BLE_NEAR_FIELD_UNLOCK_RECORD            ( 86 )  //!< ble near filed unlock record
#define TUYA_DP_PHONEKEY_UNLOCK_RECORD                  ( 93 )  //!< phone key unlock record

#define TUYA_DP_RECORD_COMBINE_AUTH_LOCK_OPENED         ( 74 )  //!< combine auth unlock record, new dp

#define TUYA_DP_RECORD_CLOSE_LOCK_COMMON                ( 20 )  //!< close door lock record
#define TUYA_DP_RECORD_ALARM_COMMON                     ( 21 )  //!< alarm record

#define TUYA_DP_RECORD_POWER_ON                         ( 92 )  //!< power on record

// status dp
#define TUYA_DP_STATUS_BATTERY_PERCENT                  ( 8  )  //!< Remaining battery percent.
#define TUYA_DP_STATUS_BATTERY_STATE                    ( 9  )  //!< Remaining battery status, [high middle low poweroff].
#define TUYA_DP_STATUS_DOOR_STU                         ( 40 )  //!< Door state.
#define TUYA_DP_STATUS_LOCK_STU                         ( 47 )  //!< lock state, such as clutch
#define TUYA_DP_STATUS_CHILD_LOCK_STU                   ( 10 )  //!< Child lock state.
#define TUYA_DP_STATUS_LIFT_LATCH_STU                   ( 11 )  //!< lift the latch state, usually operated outside the door
#define TUYA_DP_STATUS_INDOOR_ANTI_LOCK_STU             ( 32 )  //!< indoor anti lock state, include elect/mechanical anti-lock

// settings dp
#define TUYA_DP_SETTING_DOORBELL_SOUND                  ( 26 )  //!< set doorbell playback sound
#define TUYA_DP_SETTING_LANGUAGE                        ( 28 )  //!< set lock language
#define TUYA_DP_SETTING_DISPLAY_WELCOME_SPEECH          ( 29 )  //!< set oled display welcome speech
#define TUYA_DP_STATUS_VOICE_FILE                       ( 30 )  //!< voice file download
#define TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME         ( 31 )  //!< lock local navigation volume
#define TUYA_DP_SETTING_AUTOLOCK_STU                    ( 33 )  //!< autolock state
#define TUYA_DP_SETTING_AUTOLOCK_DURATION               ( 36 )  //!< autolock duration
#define TUYA_DP_SETTING_COMBINE_AUTH_TYPE               ( 34 )  //!< set combine auth type
#define TUYA_DP_SETTING_GUARD_MODE                      ( 58 )  //!< set guard mode
#define TUYA_DP_SETTING_PHOTO_MODE                      ( 56 )  //!< set electronic anti lock state
#define TUYA_DP_SETTING_DOORLOCK_DIRECTION              ( 50 )  //!< set door lock direction
#define TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK            ( 79 )  //!< set electronic anti lock state

#define TUYA_DP_SETTING_LOCK_VERIFY_STU                 ( 75 )  //!< set lock verify state
#define TUYA_DP_SETTING_DISTURB_MODE_STU                ( 76 )  //!< set disturb mode state
#define TUYA_DP_SETTING_DISTURB_MODE_TIMESLOT           ( 77 )  //!< set disturb mode timeslot/period

#define TUYA_DP_SETTING_GUIDE_FUNCTION                  ( 59 )  //!< set guide function [custom]
#define TUYA_DP_SETTING_CUSTOM_FUNCTION                 ( 68 )  //!< set custom function [custom]
#define TUYA_DP_SETTING_CUSTOM_CONTROL                  ( 78 )  //!< set custom control function [custom]

#define TUYA_DP_SETTING_SYNC_OFFLINE_PWD_T0             ( 64 )  //!< offline password t0

#define TUYA_DP_SETTING_NEAR_UNLOCK_AUTOLOCK_DURATION   ( 89 )  //!< ble near filed unlock autolock duration
#define TUYA_DP_SETTING_NEAR_UNLOCK_MODE                ( 90 )  //!< ble near filed unlock switch state

#define TUYA_DP_SETTING_PHONEKEY_UNLOCK_MODE            ( 94 )  //!< support phone key unlock mode

/*
 *  tuya smartlock ble public alarm type
 */
#define ALARM_FP_RETRY_ERR_LOCKED                       ( 0x00 )   //!< Fingerprint trial and error alarm.
#define ALARM_PWD_RETRY_ERR_LOCKED                      ( 0x01 )   //!< Password trial and error alarm.
#define ALARM_NFC_RETRY_ERR_LOCKED                      ( 0x02 )   //!< Cards trial and error alarm.
#define ALARM_FACE_RETRY_ERR_LOCKED                     ( 0x03 )   //!< Face trial and error alarm.
#define ALARM_DOOR_OBLIQUE_TONGUE_LOCKED                ( 0x04 )   //!< Oblique tongue stuck alarm.
#define ALARM_HIGH_TEMPPERATURE                         ( 0x05 )   //!< High temperature alarm.
#define ALARM_DOOR_UNCLOSED                             ( 0x06 )   //!< Overtime unclosed door alarm.
#define ALARM_DOOR_OBLIQUE_TONGUE_PRESSED               ( 0x07 )   //!< The bolt does not pop out alarm.
#define ALARM_TAMPER_ALARM                              ( 0x08 )   //!< Tamper alarm.
#define ALARM_KEY_INSERT                                ( 0x09 )   //!< Key insertion alarm.
#define ALARM_BAT_VOL_LOW                               ( 0x0A )   //!< Low battery alarm.
#define ALARM_BAT_VOL_EMPTY                             ( 0x0B )   //!< Battery exhausted alarm.
#define ALARM_VIBRATION_ALARM                           ( 0x0C )   //!< Vibration alarm.
#define ALARM_GUARD_MODE_TRIGGER                        ( 0x0D )   //!< defence alarm
#define ALARM_STAY_ALARM_TRIGGER                        ( 0x0E )   //!< Stay capture
#define ALARM_BM_RETRY_ERR_LOCKED                       ( 0x0F )   //!< BM trial and error alarm.
#define ALARM_PHONEKEY_RETRY_ERR_LOCKED                 ( 0x10 )   //!< phone key trial and error alarm.
#define ALARM_DOORBELL_CALL                             ( 0xFE )   //!< Doorbell call as special alarm

/*
 *  tuya smartlock ble public temporary password type
 */
#define ADD_TMP_PWD_TYPE_WITH_TYPE                      ( 1 )

typedef enum {
    SYNC_ING = 0,
    SYNC_END,

    SYNC_DATA_MAX_COMBINE_NUMS = 50,
} SYNC_ALL_OPEN_LOCK_TYPE_PARAS;

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
#define TIMELINESS_SIZE             ( 17 )
#endif

/**@brief   add ekeys type */
typedef enum {
    TY_OPEN_LOCK_TYPE_PWD = 1,
    TY_OPEN_LOCK_TYPE_NFC,
    TY_OPEN_LOCK_TYPE_FP,
} ENUM_TY_OPEN_LOCK_TYPE;

/**@brief   cfg ekeys type  */
typedef enum {
    TY_CFG_TIMELINESS       = 0,
    TY_CFG_PWD,
    TY_CFG_NFC,
    TY_CFG_FP,
    TY_CFG_FACE,
    TY_CFG_PALM,

    TY_CFG_TIMELINESS_PWD   = 0x0D,
    TY_CFG_USER_ROLE        = 0xF1,
} ENUM_TY_CFG_TYPE;

typedef enum {
    TY_CFG_FAILED           = 0,    //!< config/modify failed
    TY_CFG_SUCCESS          = 0xFF, //!< config/modify success
} ENUM_TY_CFG_RESULT;

/**@brief   delete ekeys type  */
typedef enum {
    TY_DEL_USER = 0,
    TY_DEL_PWD,
    TY_DEL_NFC,
    TY_DEL_FP,
    TY_DEL_FACE,
    TY_DEL_PALM_VEIN, //!< palm vein = palm finger
    TY_DEL_FINGER_VEIN,
    TY_DEL_WRC,
    TY_DEL_IRIS = 0x09,
    TY_DEL_PHONEKEY = 0x0A,
    
    TY_DEL_EKEY_MAX_TYPE,

    TY_DEL_TIMELINESS_PWD   = 0x0D,
} ENUM_TY_DEL_TYPE;

typedef enum {
    TY_DEL_FAILED           = 0,    //!< delete failed
    TY_DEL_SUCCESS          = 0xFF, //!< delete success
} ENUM_TY_DEL_RESULT;

typedef enum {
    TY_BLE_CLOSE_LOCK       = 0,
    TY_BLE_OPEN_LOCK        = 1,
} ENUM_TY_BLE_OPEN_LOCK_STU;

typedef enum {
    TY_BLE_OPEN_LOCK_FAILED  = 0,
    TY_BLE_OPEN_LOCK_SUCCESS = 1,
} ENUM_TY_BLE_OPEN_LOCK_RESLUT;

/**@brief   temporary password type  */
typedef enum {
    TMP_PWD_STU_FREEZE = 0x00,
    TMP_PWD_STU_EFFECT = 0x01,
    TMP_PWD_STU_DELETE = 0x02,
} ENUM_TY_TMP_PWD_STU;

typedef enum {
    TY_OP_TMP_PWD_SUCCESS   = 0x00,
    TY_OP_TMP_PWD_FAILED    = 0x01,
    TY_OP_TMP_PWDSN_CAPACITY_FULL = 0x02, //!< ekeys capacity full
} ENUM_TY_TMP_PWD_ERR_CODE;

typedef enum {
    TY_START_VIEW   = 0x01,
    TY_STOP_VIEW    = 0x02,
} ENUM_VIEW_STAGE;

typedef enum {
    TY_VIEW_STU_ACK = 0x01,
    TY_VIEW_STU_CONN_CLOUD = 0x02,
    TY_VIEW_STU_FAIL = 0xFF,
} ENUM_VIEW_STA;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct _tuya_query_dp_status {
    UINT8_T repeat;

    UINT8_T dp_counter;
    UINT8_T data[256];
} tuya_report_dp_status_t;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_add_dp_report {
    UINT8_T open_lock_type;
    UINT8_T step;
    UINT8_T admin_pending;
    UINT8_T account_id;
    UINT8_T pwd_sn;
    //UINT8_T open_lock_cnt;
    UINT8_T capture_cnt;
    UINT8_T reslut;
} tuya_add_dp_report;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_ble_open_lock_dp_type {
    UINT8_T stu;
    UINT8_T account_id;
} tuya_ble_open_lock_dp_type;
#pragma pack()

#pragma pack(1)
typedef struct _tuay_sync_pwd {
    UINT8_T pwd_sn;
    UINT8_T pwd_type;
    UINT8_T pwd_attr_crc;
} tuay_sync_pwd;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_del_tmp_pwd_type {
    UINT8_T pwd_sn;
} tuya_del_tmp_pwd_type;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_remote_unlock_secret_key_type {
    remote_unlock_secret_key_t secret_key;
} tuya_remote_unlock_secret_key_type;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT16_T  masterid;
    UINT16_T  slaveid;
    UINT8_T  srand[8];
    UINT8_T  fixed_value;
} req_upload_reocrds_response_type;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

#if (TUYA_BLE_MAX_CONNECTIONS > 1)
/**
 * @brief tbl_lock_public_dp_parse
 *
 * @param[in] channel: channel
 * @param[in] conn_idx: conn_idx
 * @param[in] *dp_object: *dp_object
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_public_dp_parse_with_connidx(UINT8_T channel, UINT8_T conn_idx, VOID_T *dp_object);
#else

/**
 * @brief tbl_lock_public_dp_parse
 *
 * @param[in] channel: channel
 * @param[in] *dp_object: *dp_object
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_public_dp_parse(UINT8_T channel, VOID_T *dp_object);
#endif

#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
/**
 * @brief tbl_lock_stop_request_remote_unlock
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_stop_request_remote_unlock(VOID_T);

/**
 * @brief tbl_lock_request_remote_unlock_pop_window
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_request_remote_unlock_pop_window(VOID_T);

/**
 * @brief tbl_lock_report_remote_viewing_status
 *
 * @param[in] stage:
 * @param[in] status:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_report_remote_viewing_status(ENUM_VIEW_STAGE stage, ENUM_VIEW_STA status);
#endif


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_DP_PARSE_BLE_PRO_H__ */

