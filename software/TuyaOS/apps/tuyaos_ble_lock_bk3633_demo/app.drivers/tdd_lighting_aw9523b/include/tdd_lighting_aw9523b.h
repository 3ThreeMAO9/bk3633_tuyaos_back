/**
 * @file tdd_lighting_aw9523b.h
 * @brief This is tdd_lighting_aw9523b file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_LIGHTING_AW9523B_H__
#define __TDD_LIGHTING_AW9523B_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
// your job
#ifndef LIGHT_SEQUENCE
#define LIGHT_SEQUENCE                      {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}
#endif

#define AW9523B_I2C_ADDR                    ( 0x5B )

#ifndef LED_I2C_CHANNEL
#define LED_I2C_CHANNEL                     ( TUYA_I2C_NUM_0 )
#endif

#ifndef LED_RST_PIN_ID
#define LED_RST_PIN_ID                      ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LED_I2C_SDA_PIN_ID
#define LED_I2C_SDA_PIN_ID                  ( TUYA_GPIO_NUM_25 )
#endif

#ifndef LED_I2C_SCL_PIN_ID
#define LED_I2C_SCL_PIN_ID                  ( TUYA_GPIO_NUM_24 )
#endif

#define AW9523B_CHIPID                      ( 0x23 )
#define AW9523B_SUPPORT_MAXCHANNELS         ( 16 )
#define AW9523B_MIN_BRIGHTNESS              ( 0 )
#define AW9523B_MAX_BRIGHTNESS              ( 255 )
#define AW9523B_DEFAULT_BRIGHTNESS          ( 100 )

// AW9523B Register defined
#define AW9523B_REG_P0_PORT_INPUT_STATE     ( 0x00 )
#define AW9523B_REG_P1_PORT_INPUT_STATE     ( 0x01 )
#define AW9523B_REG_P0_PORT_OUTPUT_STATE    ( 0x02 )
#define AW9523B_REG_P1_PORT_OUTPUT_STATE    ( 0x03 )
#define AW9523B_REG_P0_PORT_DIR_STATE       ( 0x04 )
#define AW9523B_REG_P1_PORT_DIR_STATE       ( 0x05 )
#define AW9523B_REG_P0_PORT_INT_STATE       ( 0x06 )
#define AW9523B_REG_P1_PORT_INT_STATE       ( 0x07 )

#define AW9523B_REG_CHIPID                  ( 0x10 )
#define AW9523B_REG_GLOBAL_CONTROL          ( 0x11 )
#define AW9523B_REG_P0_PORT_MODE_STATE      ( 0x12 )
#define AW9523B_REG_P1_PORT_MODE_STATE      ( 0x13 )

#define AW9523B_REG_LED_CURRENT_CTRL_BASE   ( 0x20 )
#define AW9523B_REG_P1_0_LED_CURRENT_CTRL   ( 0x20 )
#define AW9523B_REG_P1_1_LED_CURRENT_CTRL   ( 0x21 )
#define AW9523B_REG_P1_2_LED_CURRENT_CTRL   ( 0x22 )
#define AW9523B_REG_P1_3_LED_CURRENT_CTRL   ( 0x23 )
#define AW9523B_REG_P0_0_LED_CURRENT_CTRL   ( 0x24 )
#define AW9523B_REG_P0_1_LED_CURRENT_CTRL   ( 0x25 )
#define AW9523B_REG_P0_2_LED_CURRENT_CTRL   ( 0x26 )
#define AW9523B_REG_P0_3_LED_CURRENT_CTRL   ( 0x27 )
#define AW9523B_REG_P0_4_LED_CURRENT_CTRL   ( 0x28 )
#define AW9523B_REG_P0_5_LED_CURRENT_CTRL   ( 0x29 )
#define AW9523B_REG_P0_6_LED_CURRENT_CTRL   ( 0x2A )
#define AW9523B_REG_P0_7_LED_CURRENT_CTRL   ( 0x2B )
#define AW9523B_REG_P1_4_LED_CURRENT_CTRL   ( 0x2C )
#define AW9523B_REG_P1_5_LED_CURRENT_CTRL   ( 0x2D )
#define AW9523B_REG_P1_6_LED_CURRENT_CTRL   ( 0x2E )
#define AW9523B_REG_P1_7_LED_CURRENT_CTRL   ( 0x2F )

#define AW9523B_REG_SOFT_RESET              ( 0x7F )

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
 * @brief tdd_lighting_set_led_brightness_unified
 *
 * @param[in] brightness: brightness
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness);

/**
 * @brief tdd_lighting_set_led_brightness_independent
 *
 * @param[in] ch: ch
 * @param[in] brightness: brightness
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness);

/**
 * @brief tdd_lighting_set_led_brightness_multiple
 *
 * @param[in] chs_bits: chs_bits
 * @param[in] brightness: brightness
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_set_led_brightness_multiple(UINT16_T chs_bits, UINT8_T brightness);

/**
 * @brief tdd_lighting_into_sleep
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_into_sleep(VOID_T);

/**
 * @brief tdd_lighting_exit_sleep
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_exit_sleep(VOID_T);

/**
 * @brief tdd_lighting_drv_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_drv_init(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_LIGHTING_AW9523B_H__ */
