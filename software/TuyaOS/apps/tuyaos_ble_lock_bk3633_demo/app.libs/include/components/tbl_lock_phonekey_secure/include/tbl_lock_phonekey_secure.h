/**
 * @file #include "tbl_lock_phonekey_secure.h".h
 * @brief This is #include "tbl_lock_phonekey_secure.h" file
 * @version 1.0
 * @date 2024-08-21
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PHONEKEY_SECURE_H__
#define __TBL_LOCK_PHONEKEY_SECURE_H__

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
 * @brief tbl_lock_phonekey_generate_secret_key
 *
 * @param[in] rand: rand
 * @param[in] rand_str: rand_str
 * @param[in] secret_key: secret_key
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_generate_secret_key(UINT8_T *rand, UINT8_T *rand_str, UINT8_T *secret_key);

/**
 * @brief tbl_lock_phonekey_generate_secret_uuid
 *
 * @param[in] rand_str: rand_str
 * @param[in] secret_key: secret_key
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_phonekey_generate_secret_uuid(UINT8_T *sec_uuid);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_PHONEKEY_SECURE_H__ */

