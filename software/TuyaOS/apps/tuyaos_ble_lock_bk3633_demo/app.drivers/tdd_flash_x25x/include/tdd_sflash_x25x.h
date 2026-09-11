/**
 * @file tdd_sflash_x25x.h
 * @brief This is tdd_sflash_x25x file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_SFLASH_X25X_H__
#define __TDD_SFLASH_X25X_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define GD25Q16C            1
#define P25Q16C             2

#define FLASH_CHIP_TYPE                 ( GD25Q16C )

#define EXTERN_FLASH_TEST               ( 1 )

#ifndef SFLASH_SPI_CLK_PIN_ID
#define SFLASH_SPI_CLK_PIN_ID           ( TUYA_GPIO_NUM_12 )
#endif

#ifndef SFLASH_SPI_CS_PIN_ID
#define SFLASH_SPI_CS_PIN_ID            ( TUYA_GPIO_NUM_17 )
#endif

#ifndef SFLASH_SPI_MOSI_PIN_ID
#define SFLASH_SPI_MOSI_PIN_ID          ( TUYA_GPIO_NUM_14 )
#endif

#ifndef SFLASH_SPI_MISO_PIN_ID
#define SFLASH_SPI_MISO_PIN_ID          ( TUYA_GPIO_NUM_15 )
#endif

#ifndef SFLASH_SPI_CHANNEL
#define SFLASH_SPI_CHANNEL              ( TUYA_SPI_NUM_0 )
#endif

#define WIP_FLAG                        ( 0x01 ) /* Write In Progress (WIP) flag */

#define DEVICE_ID_REG                   ( 0xAB )
#define CHIP_ID_REG                     ( 0x9F )
#define WRITE_ENABLE_REG                ( 0x06 )
#define WRITE_DISABLE_REG               ( 0x04 )
#define READ_STATUS_REG                 ( 0x05 )
#define WRITE_STATUS_REG                ( 0x01 )
#define READ_DATA_REG                   ( 0x03 )
#define FAST_READ_DATA_REG              ( 0x0B )
#define FAST_READ_DUAL_REG              ( 0x3B )
#define PAGE_PROGRAM_REG                ( 0x02 )
#define BLOCK_ERASE_REG                 ( 0xD8 )
#define SECTOR_ERASE_REG                ( 0x20 )
#define CHIP_ERASE_REG                  ( 0xC7 )
#define POWER_DOWN_REG                  ( 0xB9 )
#define POWER_UP_REG                    ( 0xAB )
#define MANUFACT_DEVICE_ID_REG          ( 0x90 )

#if (FLASH_CHIP_TYPE == GD25Q16C) // spiflash:GD25Q16
#define SPI_DUMMY_DATA                      ( 0xFF )
#elif (FLASH_CHIP_TYPE == P25Q16C) // spiflash:P25Q64SH
#define SPI_DUMMY_DATA                      ( 0x55 )//0xFF
#define FLASH_BLOCK64K_SIZE                 ((UINT32_T)0x00010000)
#define FLASH_BLOCK32K_SIZE                 ((UINT32_T)0x00008000)
#define FLASH_SECTOR_SIZE                   ((UINT32_T)0x00001000)
#define FLASH_BLOCK32K_ERASE                ( 0x52 )
#define FLASH_PAGE_ERASE                    ( 0x81 )
#define W25X_Read_UID                       ( 0x4B )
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

/**
 * @brief tdd_sflash_sector_erase
 *
 * @param[in] sector_addr: sector_addr
 * @param[in] size: size
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_sflash_sector_erase(UINT32_T sector_addr, UINT32_T size);

/**
 * @brief tdd_sflash_buffer_write
 *
 * @param[in] addr: addr
 * @param[in] *p_buffer: *p_buffer
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_sflash_buffer_write(UINT32_T addr, UINT8_T *p_buffer, UINT16_T len);

/**
 * @brief tdd_sflash_buffer_read
 *
 * @param[in] addr: addr
 * @param[in] *p_buffer: *p_buffer
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_sflash_buffer_read(UINT32_T addr, UINT8_T *p_buffer, UINT16_T len);

/**
 * @brief tdd_sflash_into_sleep
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_sflash_into_sleep(VOID_T);

/**
 * @brief tdd_sflash_exit_sleep
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_sflash_exit_sleep(VOID_T);

/**
 * @brief tdd_sflash_drv_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_sflash_drv_init(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_SFLASH_X25X_H__ */

