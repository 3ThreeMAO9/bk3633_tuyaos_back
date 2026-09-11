/**
 * @file tbl_lock_phonekey_main.h
 * @brief This is tbl_lock_phonekey_main file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PHONEKEY_MAIN_H__
#define __TBL_LOCK_PHONEKEY_MAIN_H__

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
 * @brief tbl_phonekey_send_msg_to_application
 *
 * @param[in] event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_phonekey_send_msg_to_application(VOID_T);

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


#ifdef __cplusplus
}
#endif

#endif /* tbl_lock_phonekey_main */

