/**
 * @file tdd_motor_chip.h
 * @brief This is tdd_motor_chip file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_MOTOR_CHIP_H__
#define __TDD_MOTOR_CHIP_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
typedef enum {
    MOTOR_CHIP_NORMAL       = ( 0 ),
    MOTOR_CHIP_WITH_ENABLE  = ( 1 ),
} ENUM_MOTOR_CHIP_TYPE;

#ifndef MODULE_TYPE_MOTOR_CHIP
#define MODULE_TYPE_MOTOR_CHIP      ( MOTOR_CHIP_NORMAL )//
#endif

#ifndef MOTOR_EN_NM_PIN_ID
#define MOTOR_EN_NM_PIN_ID          ( TUYA_GPIO_NUM_10 )
#endif

#ifndef MOTOR_PH_NM_PIN_ID
#define MOTOR_PH_NM_PIN_ID          ( TUYA_GPIO_NUM_11 )
#endif

#ifndef MOTOR_CURRENT_CTR_PIN_ID
#define MOTOR_CURRENT_CTR_PIN_ID          ( TUYA_GPIO_NUM_6 )
#endif

#ifndef MOTOR_SOFT_START
#define MOTOR_SOFT_START            ( 0 )
#endif

//!< The motor control circuit supports measure current, essence is adc voltage collection, calculating the current I.
#ifndef MOTOR_DRV_CURRENT_MEASURE
#define MOTOR_DRV_CURRENT_MEASURE   ( 1 )
#endif

#if (MOTOR_DRV_CURRENT_MEASURE)
typedef INT16_T (*CURRENT_MEASURE_CALC_CALLBACK)(INT32_T adv_val);

#ifndef MOTOR_ADC_PIN_ID
#define MOTOR_ADC_PIN_ID            ( TUYA_GPIO_NUM_34 )
#endif

#ifndef MOTOR_ADC_CHANNEL
#define MOTOR_ADC_CHANNEL           ( 4 )
#endif

#endif

#if (LATCH_TYPE_DEADBOLT)
/* GR5515
    AON_GPIO0-AON_GPIO7      -->  [TUYA_GPIO_NUM_32 - TUYA_GPIO_NUM_39]
*/

/* FR8018
    PA0-PA7                 -->  [TUYA_GPIO_NUM_0  - TUYA_GPIO_NUM_7]
    PB0-PB7                 -->  [TUYA_GPIO_NUM_8  - TUYA_GPIO_NUM_15]
    PC0-PC7                 -->  [TUYA_GPIO_NUM_16 - TUYA_GPIO_NUM_23]
    PD0-PD7                 -->  [TUYA_GPIO_NUM_24 - TUYA_GPIO_NUM_31]
*/

/* BK3633
    P00-07                  -->  [TUYA_GPIO_NUM_0  - TUYA_GPIO_NUM_7]
    P10-17                  -->  [TUYA_GPIO_NUM_10 - TUYA_GPIO_NUM_17]
    P20-27                  -->  [TUYA_GPIO_NUM_20 - TUYA_GPIO_NUM_27]
    P30-37                  -->  [TUYA_GPIO_NUM_30 - TUYA_GPIO_NUM_37]
*/

// [DBS]->[DEADBOLT_SENSOR]
#ifndef DBS_MOTOR_IDLE_PIN_ID
#define DBS_MOTOR_IDLE_PIN_ID          ( TUYA_GPIO_NUM_18 )
#endif

#ifndef DBS_MOTOR_OPEN_PIN_ID
#define DBS_MOTOR_OPEN_PIN_ID          ( TUYA_GPIO_NUM_18 )
#endif

#ifndef DBS_MOTOR_CLOSE_PIN_ID
#define DBS_MOTOR_CLOSE_PIN_ID         ( TUYA_GPIO_NUM_18 )
#endif

#ifndef DBS_COUNTS
#define DBS_COUNTS                     ( 3 )
#endif

#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T pin_no;
} dbs_msg_t;

typedef INT32_T (*dbs_send_msg_to_app)(dbs_msg_t *);

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tdd_motor_forward
 *
 * @param[in] speed: speed
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_motor_forward(UINT8_T speed);

/**
 * @brief tdd_motor_reverse
 *
 * @param[in] speed: speed
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_motor_reverse(UINT8_T speed);

/**
 * @brief tdd_motor_brake
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_motor_brake(VOID_T);

/**
 * @brief tdd_motor_sleep
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_motor_sleep(VOID_T);

/**
 * @brief tdd_motor_get_speed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT8_T tdd_motor_get_speed(VOID_T);

/**
 * @brief tdd_motor_drv_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_motor_drv_init(dbs_send_msg_to_app cb);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_MOTOR_CHIP_H__ */

