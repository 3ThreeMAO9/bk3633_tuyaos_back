/**
 * @file tdd_fp_port.h
 * @brief This is tdd_fp_port file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_FP_PORT_H__
#define __TDD_FP_PORT_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
// fingerprint
#ifndef FP_PWR_PIN_ID
#define FP_PWR_PIN_ID           ( TUYA_GPIO_NUM_7 )
#endif

#ifndef FP_INT_PIN_ID
#define FP_INT_PIN_ID           ( TUYA_GPIO_NUM_6 )
#endif

#ifndef FP_UART_RX_PIN_ID
#define FP_UART_RX_PIN_ID       ( TUYA_GPIO_NUM_0 )
#endif

#ifndef FP_UART_TX_PIN_ID
#define FP_UART_TX_PIN_ID       ( TUYA_GPIO_NUM_1 )
#endif

#ifndef FP_UART_CHANNEL
#define FP_UART_CHANNEL         ( TUYA_UART_NUM_0 )
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TDD_FP_PORT_H__ */

