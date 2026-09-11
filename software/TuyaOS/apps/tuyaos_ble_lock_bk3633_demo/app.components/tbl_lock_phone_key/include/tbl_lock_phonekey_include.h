/**
 * @file tbl_lock_phonekey_include.h
 * @brief This is tbl_lock_phonekey_include file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2031 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PHONEKEY_INCLUDE_H__
#define __TBL_LOCK_PHONEKEY_INCLUDE_H__

/***********************************************************************
 ** INCLUDE                                                           **
 **********************************************************************/
#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "app_config.h"
#include "tbl_lock_phonekey_main.h"
#include "tbl_lock_phonekey_tag_mgr.h"
#include "tbl_lock_phonekey_beacon_parse.h"
#include "tbl_lock_phonekey_secure.h"

#if (IS_INTEGRATED_WITH_LOCK_SDK)
#include "tbl_lock_include.h"
#include "tdl_lock_port.h"
#include "tbl_lock_comm_def.h"
#else
#include "tbl_lock_phonekey_def.h"
#include "tdl_lock_phonekey_port.h"
#include "tal_memory.h"
#include "tal_system.h"
#include "tuya_ble_main.h"
#include "tal_bluetooth.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ** CONSTANT ( MACRO AND ENUM )                                       **
 **********************************************************************/


/***********************************************************************
 ** STRUCT                                                            **
 **********************************************************************/


/***********************************************************************
 ** VARIABLE                                                          **
 **********************************************************************/


/***********************************************************************
 ** FUNCTION                                                          **
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_PHONEKEY_INCLUDE_H__ */

