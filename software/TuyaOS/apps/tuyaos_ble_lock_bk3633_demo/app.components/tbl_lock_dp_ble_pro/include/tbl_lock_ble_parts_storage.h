/**
 * @file tbl_lock_ble_parts_storage.h
 * @brief This is tbl_lock_ble_parts_storage file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_BLE_PARTS_STORAGE_H__
#define __TBL_LOCK_BLE_PARTS_STORAGE_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief fstorage_ble_parts_slave_info_read_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET fstorage_ble_parts_slave_info_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief fstorage_ble_parts_slave_info_write_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET fstorage_ble_parts_slave_info_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief fstorage_ble_parts_master_info_read_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET fstorage_ble_parts_master_info_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief fstorage_ble_parts_master_info_write_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET fstorage_ble_parts_master_info_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_BLE_PARTS_STORAGE_H__ */

