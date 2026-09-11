/**
 * @file tbl_lock_phonekey_beacon_parse.h
 * @brief This is tbl_lock_phonekey_beacon_parse file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PK_BEACON_PARSE_H__
#define __TBL_LOCK_PK_BEACON_PARSE_H__

#if defined ( __CC_ARM   )
    #pragma anon_unions
#endif

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tal_bluetooth_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TUYA_DP_PHONEKEY_UNLOCK         ( 95 )

#ifndef BEACON_SCAN_TIMEOUT_PERIOD
#define BEACON_SCAN_TIMEOUT_PERIOD      ( 5000 )
#endif

#ifndef BEACON_ADV_TIMEOUT_PERIOD
#define BEACON_ADV_TIMEOUT_PERIOD       ( 5000 )
#endif

typedef enum {
    PK_UNLOCK_SUCCESS = 0,
    PK_UNLOCK_FAIL,
    PK_UNLOCK_ANTILOCK_LIMIT,
    PK_UNLOCK_EKEYS_LOCKING,
    PK_UNLOCK_ALREADY_UNLOCK,
    PK_UNLOCK_EKEYS_TIMEOUT
} enum_phonekey_unlock_ret;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    union {
        UINT8_T head;
        struct {
            UINT8_T is_pairing:1;
            UINT8_T cmd:4;
            UINT8_T rev:1;
            UINT8_T ttl:2;
        } head_bit;
    };

    union {
        UINT8_T payload_x[8];

        struct {
            UINT16_T src_addr;
            UINT16_T dst_addr;
            UINT16_T sn;
            UINT8_T sub_cmd;
            UINT8_T check;
        } payload_xbyte;
    };

    UINT8_T payload_y[16];
    UINT8_T crc;
} beacon_frame_s;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T cmd;
    UINT8_T len;
    UINT16_T user_id;
    UINT32_T phonekey_value;
    UINT8_T nfc_rand[8];
} beacon_cmd_object_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_lock_beacon2_adv_pack
 *
 * @param[in] ret: ret
 * @param[in] user_id: user_id
 * @param[in] admin_stu: admin_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_beacon_response(enum_phonekey_unlock_ret ret, UINT16_T user_id, UINT8_T admin_stu);

/**
 * @brief tbl_lock_phonekey_beacon_scan_start
 *
 * @param[in] NULL
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_beacon_scan_start(VOID_T);

/**
 * @brief tbl_lock_phonekey_beacon_scan_stop
 *
 * @param[in] NULL
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_beacon_scan_stop(VOID_T);

/**
 * @brief tbl_lock_phonekey_beacon_report_handler
 *
 * @param[in] p_adv_info: p_adv_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_beacon_report_handler(TAL_BLE_ADV_REPORT_T *p_adv_info);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_PK_BEACON_PARSE_H__ */

