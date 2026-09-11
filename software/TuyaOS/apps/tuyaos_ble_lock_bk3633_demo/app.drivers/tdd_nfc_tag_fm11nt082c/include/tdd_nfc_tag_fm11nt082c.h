/**
 * @file tdd_nfc_tag_fm11nt082c.h
 * @brief This is tdd_nfc_tag_fm11nt082c file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_NFC_TAG_FM11NT082C_H__
#define __TDD_NFC_TAG_FM11NT082C_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef configUSE_SOFT_IIC
#define configUSE_SOFT_IIC              ( 0 )       // if hardware IIC not support two-byte reg addr, should use soft iic
#endif

#define NFC_TAG_LOGI(...)               TAL_PR_INFO(__VA_ARGS__)
#define NFC_TAG_LOGE(...)               TAL_PR_ERR(__VA_ARGS__)
#define NFC_TAG_HEXDUMP_LOGI(...)       TAL_PR_HEXDUMP_INFO(__VA_ARGS__)

#ifndef NFC_CSN_PIN_ID
#define NFC_CSN_PIN_ID                  ( TUYA_GPIO_NUM_11 )    // PB3
#endif

#ifndef NFC_INT_PIN_ID
#define NFC_INT_PIN_ID                  ( TUYA_GPIO_NUM_10 )    // PB2
#endif

#ifndef NFC_I2C_SDA_PIN_ID
#define NFC_I2C_SDA_PIN_ID              ( TUYA_GPIO_NUM_25 )    // PD1
#endif

#ifndef NFC_I2C_SCL_PIN_ID
#define NFC_I2C_SCL_PIN_ID              ( TUYA_GPIO_NUM_24 )    // PD0
#endif

#ifndef NFC_I2C_CHANNEL
#define NFC_I2C_CHANNEL                 ( TUYA_I2C_NUM_0 )
#endif

#ifndef Enable_LOCK
#define Enable_LOCK                     ( 1 )   //!< 需要对用户区进行锁定，防止用户NFC端篡改数据
#endif

// System Register List
#define FM11_REG_USER_CFG0              0xFFE0 //!< USER CONFIG 0~2 0xFFE0~0xFFE2
#define FM11_REG_RESET_SILENCE          0xFFE6 //!< RESET AND SILENCE REG

#define NFC_SOFT_RESET                  0X55
#define NFC_SILENCE_ENABLE              0x33
#define NFC_SILENCE_DISABLE             0xCC

// [FM11NT082C]
#define FM11_REG_USER_CFG_CHECK         0xFFE7 //!< USER CONFIG 0~2 CHECK REG

// [FM11NT083C]
#define FM11_REG_USER_CFG3              0xFFE3 //!< USER CONFIG 0~2 0xFFE0~0xFFE2
#define FM11_REG_USER_CFG4              0xFFE7 //!< USER CONFIG 0~2 0xFFE0~0xFFE2

#define  FM11_EE_PAGE_SIZE              16      //!< EEPROM写入是按照16字节为一个单位，单次不能跨BLOCK写入

#define  FM11_EE_NDEF_HEADER_ADDR       0x0010
#define  FM11_EE_NDEF_END_ADDR          0x0387
#define  FM11_EE_NDEF_MAX_LENTH         888

#define  FM11_EE_MANUF_ADDR             0x03FF

//FM11NT082C
#define  FM11_EE_SERIAL_NUMBER_ADDR                 0x0000
#define  FM11_EE_USER_CFG0_REG_ADDR                 0x0390
#define  FM11_EE_USER_CFG1_REG_ADDR                 0x0391

//[FM11NT083C]
#define  FM11_EE_USER_CFG3_REG_ADDR                 0x03E2
#define  FM11_EE_USER_CFG4_REG_ADDR                 0x03E4
#define  FM11_EE_USER_CFG5_REG_ADDR                 0x03E5

#define  FM11_EE_RF_DYNAMIC_LOCK_ADDR               0x03C8


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef OPERATE_RET (*phonekey_send_msg_to_app)(VOID_T);

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (configUSE_SOFT_IIC)
void i2cs_drv_init(void);
void i2cs_drv_rx_data(uint8_t dev_addr, uint16_t reg_addr, uint8_t *buf, uint16_t size);
void i2cs_drv_tx_data(uint8_t dev_addr, uint16_t reg_addr, uint8_t *buf, uint16_t size);
#endif

/**
 * @brief tdd_nfc_tag_drv_init
 *
 * @param[in] param: NULL
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_nfc_tag_drv_init(phonekey_send_msg_to_app cb);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_NFC_TAG_FM11NT082C_H__ */

