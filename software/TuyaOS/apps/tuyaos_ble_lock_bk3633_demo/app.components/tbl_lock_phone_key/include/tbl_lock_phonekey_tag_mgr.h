/**
 * @file tbl_lock_phonekey_tag_mgr.h
 * @brief This is tbl_lock_phonekey_tag_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PHONEKEY_TAG_MGR_H__
#define __TBL_LOCK_PHONEKEY_TAG_MGR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define PKN_RAND_NUM_LEN            ( 8 )

typedef enum {
    DEV_READY = 0,
    FUNC_OFF,
    EKEYS_LOCKED,
    EKEYS_LOCKED_RELEASE,
    DEV_STATE_MAX,
} ENUM_PKN_DEV_STATE;

typedef enum {
    READ_CARD_MODE = 0,
    SILENT_CARD_MODE,
} ENUM_OPRT_CARD_T;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT16_T                stu_offset;
    ENUM_PKN_DEV_STATE      stu;
    UINT16_T                rand_offset;

    UINT8_T                 rand_new[PKN_RAND_NUM_LEN];
    UINT8_T                 randstr_new[PKN_RAND_NUM_LEN*2 + 1];
    UINT8_T                 seckey_new[16];

    UINT8_T                 rand[PKN_RAND_NUM_LEN];
    UINT8_T                 randstr[PKN_RAND_NUM_LEN*2 + 1];
    UINT8_T                 seckey[16];

    UINT8_T                 randstr_rsp[PKN_RAND_NUM_LEN*2 + 1];
    UINT8_T                 seckey_rsp[16];

    UINT8_T                 beacon_scan_stu;        // scan phone key unlock beacon
    SYS_TIME_T              scan_timestamp;
    UINT8_T                 need_silent_state;
    UINT8_T                 last_beacon_data[31];
} nfc_tag_mgr_info_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern nfc_tag_mgr_info_t nfc_tag_mgr_info;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_lock_phonekey_nfc_being_detected_handler
 *
 * @param[in] void: void
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_nfc_being_detected_handler(VOID_T);

/**
 * @brief tbl_lock_phonekey_app_passthrough_data_handler
 *
 * @param[in] void: void
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_app_passthrough_data_handler(UINT8_T *pdata, UINT16_T data_len);

/**
 * @brief tbl_lock_phonekey_clear_nfc_msg
 *
 * @param[in] void: void
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_clear_nfc_msg(VOID_T);

/**
 * @brief tbl_lock_phonekey_tag_stu_setting
 *
 * @param[in] state: state
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_tag_stu_setting(ENUM_PKN_DEV_STATE state);

/**
 * @brief tbl_lock_storage_phonekey_restore_factory_settings
 *
 * @param[in] void: void
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_phonekey_restore_factory_settings(VOID_T);

/**
 * @brief tbl_lock_storage_phonekey_restore_factory_settings
 *
 * @param[in] mode: mode
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_phonekey_oprt_card_timer_reset(ENUM_OPRT_CARD_T mode);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_PHONEKEY_TAG_MGR_H__ */

