/**
 * @file tbl_lock_combine_auth.h
 * @brief This is tbl_lock_combine_auth file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_COMBINE_AUTH_H__
#define __TBL_LOCK_COMBINE_AUTH_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_comm_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef COMBINE_AUTH_MUST_SAME_USER
#define COMBINE_AUTH_MUST_SAME_USER      ( 1 ) //!< The restriction must be same user
#endif

typedef enum {
    COMBINE_SUCCESS = 0,
    COMBINE_NEED_PWD,
    COMBINE_NEED_FP,
    COMBINE_NEED_NFC,
    COMBINE_NEED_ALL
} ENUM_COMBINE_AUTH_STATE;

/**@brief     Open doorlock combined auth type */
typedef enum {
    COMBINE_AUTH_NULL = 0,
    COMBINE_AUTH_FP_PWD,
    COMBINE_AUTH_FP_NFC,
    COMBINE_AUTH_FP_FACE,
    COMBINE_AUTH_PWD_NFC,
    COMBINE_AUTH_PWD_FACE,
    COMBINE_AUTH_NFC_FACE,
    COMBINE_AUTH_ANY,
} ENUM_COMBINE_AUTH_TYPE;

/**@brief     Combined auth stage */
typedef enum {
    ONCE_AUTH_FINISH = 1,
    COMBINE_AUTH_WITHOUT_CAPABLE,
    COMBINE_AUTH_PROGRESS,
    COMBINE_AUTH_SUCCESS,
    COMBINE_AUTH_FAILED,
} ENUM_COMBINE_AUTH_STAGE;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    ENUM_OPEN_LOCK_METHOD_TYPE auth_type;
    UINT8_T combine_auth_type;
} combine_auth_type_mapping_table_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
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
ENUM_COMBINE_AUTH_STAGE tbl_lock_combine_auth_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T user_id);

/**
 * @brief tbl_lock_combine_auth_record_report
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_combine_auth_record_report(VOID_T);

/**
 * @brief tbl_lock_combine_auth_get_another_type
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_OPEN_LOCK_METHOD_TYPE tbl_lock_combine_auth_get_another_type(ENUM_OPEN_LOCK_METHOD_TYPE current_auth);

/**
 * @brief tbl_lock_combine_auth_check_ekeys_whether_available
 *
 * @param[in] combine_stu: combine_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_COMBINE_AUTH_STATE tbl_lock_combine_auth_check_ekeys_whether_available(ENUM_COMBINE_AUTH_TYPE combine_stu);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_COMBINE_AUTH_H__ */

