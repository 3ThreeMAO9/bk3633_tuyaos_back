/**
 * @file tbl_lock_ble_parts.h
 * @brief This is tbl_lock_ble_parts file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_BLE_PARTS_H__
#define __TBL_LOCK_BLE_PARTS_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define MASTER_SRAND_LEN            ( 8 )

typedef enum {
    BLE_PARTS_OP_SUCCESS = 0,       //!< success
    BLE_PARTS_OP_FAILED,            //!< failed
    BLE_PARTS_ERR_MASTER_ID,        //!< error master id
    BLE_PARTS_ERR_SLAVER_ID,        //!< error slaver id
    BLE_PARTS_ERR_MASTER_SRAND_NUM, //!< error master srand number
    BLE_PARTS_ERR_PARAM,            //!< error param
    BLE_PARTS_ERR_CAPACITY_FULL,    //!< capacity full error
    BLE_PARTS_ERR_OPERATE,          //!< operate error
} ENUM_BLE_PARTS_OP_RET;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT16_T  masterid;
    UINT16_T  slaveid;
    UINT8_T  srand[8];
    UINT8_T  operation;
    UINT16_T  masterid_new;
    UINT8_T  srand_new[8];
} tuya_set_master_srand_num_type;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT16_T  masterid;
    UINT16_T  slaveid;
    UINT8_T  srand[8];
    UINT8_T  operation;
    UINT32_T timestamp;
    UINT8_T  open_meth;
    UINT8_T  open_meth_info[32];
} tuya_master_open_lock_type;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT16_T  masterid;
    UINT16_T  slaveid;
    UINT8_T  srand[8];
    remote_unlock_secret_key_t remote_secret_key;
} tuya_master_remote_unlock_secret_key_type;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_lock_parts_get_fitting_count
 *
 * @param[in] void
 *
 * @return paired fitting count
 */
UINT8_T tbl_lock_parts_get_fitting_count(VOID_T);

/**
 * @brief tbl_lock_parts_dp_pair_or_unbind
 *
 * @param[in] info: please refer to tuya_set_master_srand_num_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_BLE_PARTS_OP_RET tbl_lock_parts_dp_pair_or_unbind(tuya_set_master_srand_num_type *info);

/**
 * @brief tbl_lock_parts_dp_master_open_lock
 *
 * @param[in] master_id: master_id
 * @param[in] *master_info: *master_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_BLE_PARTS_OP_RET tbl_lock_parts_dp_master_open_lock(tuya_master_open_lock_type *info, UINT16_T dp_data_len);

/**
 * @brief tbl_lock_parts_dp_set_remote_unlock_secret_key
 *
 * @param[in] master_id: master_id
 * @param[in] *master_info: *master_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_BLE_PARTS_OP_RET tbl_lock_parts_dp_set_remote_unlock_secret_key(tuya_master_remote_unlock_secret_key_type *info);

/**
 * @brief tbl_lock_parts_upload_records_response_handler
 *
 * @param[in] master_id: master_id
 * @param[in] *master_info: *master_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_BLE_PARTS_OP_RET tbl_lock_parts_upload_records_response_handler(UINT8_T *p_data, UINT32_T p_data_len);

/**
 * @brief tbl_lock_parts_request_upload_records
 *
 * @param[in] master_id: master_id
 * @param[in] *master_info: *master_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_parts_request_upload_records(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_BLE_PARTS_H__ */

