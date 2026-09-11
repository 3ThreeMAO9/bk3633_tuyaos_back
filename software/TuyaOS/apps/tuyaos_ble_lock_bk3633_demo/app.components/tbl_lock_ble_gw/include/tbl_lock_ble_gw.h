/**
 * @file tbl_lock_ble_gw.h
 * @brief This is tbl_lock_ble_gw file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_BLE_GW_H__
#define __TBL_LOCK_BLE_GW_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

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
 * @brief tbl_lock_hold_ble_gw_doorbell_beacon
 *
 * @param[in] keep_period: keep_period
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_hold_ble_gw_doorbell_beacon(UINT32_T keep_period);

/**
 * @brief tbl_lock_release_ble_gw_doorbell_beacon
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_release_ble_gw_doorbell_beacon(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_BLE_GW_H__ */

