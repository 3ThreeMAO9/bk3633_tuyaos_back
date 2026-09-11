/**
 * @file tdd_sflash_x25x.c
 * @brief This is tdd_sflash_x25x file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_sflash_x25x.h"
#include "tkl_spi.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tuya_ble_log.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_SFLASH_LOGD_ENABLE        ( 0 )

#define TDD_SFLASH_LOGI(...)                 TAL_PR_INFO(__VA_ARGS__)
#define TDD_SFLASH_LOGE(...)                 TAL_PR_ERR(__VA_ARGS__)

#if (TDD_SFLASH_LOGD_ENABLE)
#define TDD_SFLASH_LOGD(...)                 TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_SFLASH_HEXDUMP_LOGD(...)         TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_SFLASH_LOGD(...)
#define TDD_SFLASH_HEXDUMP_LOGD(...)
#endif

#define FLASH_PAGE_SIZE                 ( 256  )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T cs;
    UINT32_T clk;
    UINT32_T sdi;
    UINT32_T sdo;
} TKL_SPI_IO_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC BOOL_T s_flash_active_stu = FALSE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T spi_enable(VOID_T)
{
    /* spi pins config */
    TUYA_SPI_BASE_CFG_T spi_cfg = {
        .mode = TUYA_SPI_MODE0,
        .type = TUYA_SPI_SOFT_TYPE,
        .databits = TUYA_SPI_DATA_BIT8,
        .freq_hz = 6000000
    };

    //config spi pins
    TKL_SPI_IO_T spi_pin = {
        .cs = SFLASH_SPI_CS_PIN_ID,
        .clk = SFLASH_SPI_CLK_PIN_ID,
        .sdi = SFLASH_SPI_MOSI_PIN_ID,
        .sdo = SFLASH_SPI_MISO_PIN_ID,
    };

    tkl_spi_ioctl(SFLASH_SPI_CHANNEL, 0,  &spi_pin);
    tkl_spi_init(SFLASH_SPI_CHANNEL, &spi_cfg);
    tkl_gpio_write(SFLASH_SPI_CS_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    TDD_SFLASH_LOGD("flash spi enable");
}

STATIC VOID_T spi_disable(VOID_T)
{
    tkl_gpio_write(SFLASH_SPI_CS_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    tkl_spi_deinit(SFLASH_SPI_CHANNEL);
    TDD_SFLASH_LOGD("flash spi disable");
}

STATIC VOID_T cs_enable(VOID_T)
{
    tkl_gpio_write(SFLASH_SPI_CS_PIN_ID, TUYA_GPIO_LEVEL_LOW);
}

STATIC VOID_T cs_disable(VOID_T)
{
    tkl_gpio_write(SFLASH_SPI_CS_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
}

STATIC VOID_T flash_write_enable(VOID_T)
{
    UINT8_T spi_tx_data = WRITE_ENABLE_REG;
    cs_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, &spi_tx_data, 1);
    cs_disable();
}

STATIC VOID_T flash_write_disable(VOID_T)
{
    UINT8_T spi_tx_data = WRITE_DISABLE_REG;
    cs_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, &spi_tx_data, 1);
    cs_disable();
}

STATIC VOID_T wait_flash_write_complete(VOID_T)
{
    UINT8_T spi_tx_data = READ_STATUS_REG;
    UINT8_T flash_status = 0;

    /* Loop as long as the memory is busy with a write cycle */
    do {
        cs_enable();
        tkl_spi_send(SFLASH_SPI_CHANNEL, &spi_tx_data, 1);
        tkl_spi_recv(SFLASH_SPI_CHANNEL, &flash_status, 1);
        cs_disable();
    } while ((flash_status & WIP_FLAG) == 1); /* Write in progress */
}

#if 0
VOID_T tdd_sflash_get_device_id(UINT32_T *device_id)
{
    UINT8_T spi_tx_data = DEVICE_ID_REG;

    spi_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, &spi_tx_data, 1);
    tkl_spi_recv(SFLASH_SPI_CHANNEL, device_id, 4);
    TDD_SFLASH_LOGD("chip id:%x", *chip_id);
    spi_disable();
}

STATIC VOID_T tdd_sflash_get_chip_id(UINT32_T *chip_id)
{
    UINT8_T spi_tx_data = CHIP_ID_REG;

    spi_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, &spi_tx_data, 1);
    tkl_spi_recv(SFLASH_SPI_CHANNEL, chip_id, 3);
    TDD_SFLASH_LOGD("chip id:%x", *chip_id);
    spi_disable();
}
#endif

OPERATE_RET tdd_sflash_sector_erase(UINT32_T sector_addr, UINT32_T size)
{
    UINT32_T erase_addr;
    UINT16_T sector_count;
    UINT8_T spi_tx_buf[4];

    sector_count = size>>12;    // size/0x1000
    if (size&0xFFF) {
        sector_count++;
    }
    TDD_SFLASH_LOGI("flash sector erase, size: 0x%x, sector_count: 0x%x", size, sector_count);

    spi_enable();
    for (UINT8_T i=0; i<sector_count; i++) {
        erase_addr = sector_addr + (i<<12);    // i*0x1000
        TDD_SFLASH_LOGI("flash sector erase, addr: 0x%x", erase_addr);

        /* Send write enable instruction */
        flash_write_enable();
        wait_flash_write_complete();

        cs_enable();
        spi_tx_buf[0] = SECTOR_ERASE_REG;
        spi_tx_buf[1] = ((erase_addr & 0xFF0000) >> 16);
        spi_tx_buf[2] = ((erase_addr & 0xFF00) >> 8);
        spi_tx_buf[3] = (erase_addr & 0xFF);
        tkl_spi_send(SFLASH_SPI_CHANNEL, spi_tx_buf, 4);
        cs_disable();

        wait_flash_write_complete();

    }
    spi_disable();

    return OPRT_OK;
}

OPERATE_RET tdd_sflash_chip_erase(VOID_T)
{
    UINT8_T spi_tx_data = CHIP_ERASE_REG;

    spi_enable();
    flash_write_enable();
    cs_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, &spi_tx_data, 1);
    cs_disable();
    wait_flash_write_complete();
    spi_disable();
    return OPRT_OK;
}

/*******************************************************************************
* Description    : Writes more than one byte to the FLASH with a single WRITE
*                  cycle(Page WRITE sequence). The number of byte can't exceed
*                  the FLASH page size.
*******************************************************************************/
STATIC VOID_T flash_page_write(UINT8_T* pBuffer, UINT32_T WriteAddr, UINT16_T NumByteToWrite)
{
    UINT8_T spi_tx_buf[4];

    spi_enable();
    flash_write_enable();

    spi_tx_buf[0] = PAGE_PROGRAM_REG;
    spi_tx_buf[1] = ((WriteAddr & 0xFF0000) >> 16);
    spi_tx_buf[2] = ((WriteAddr & 0xFF00) >> 8);
    spi_tx_buf[3] = (WriteAddr & 0xFF);

    cs_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, spi_tx_buf, 4);
    tkl_spi_send(SFLASH_SPI_CHANNEL, pBuffer, NumByteToWrite);
    cs_disable();

    /* Wait the end of Flash writing */
    wait_flash_write_complete();
    flash_write_disable();
    spi_disable();
}

OPERATE_RET tdd_sflash_buffer_write(UINT32_T addr, UINT8_T *p_buffer, UINT16_T len)
{
    UINT8_T NumOfPage = 0, NumOfSingle = 0, Addr = 0, count = 0, temp = 0;

    Addr = addr % FLASH_PAGE_SIZE;
    count = FLASH_PAGE_SIZE - Addr;
    NumOfPage =  len / FLASH_PAGE_SIZE;
    NumOfSingle = len % FLASH_PAGE_SIZE;

    if (!s_flash_active_stu) {
        tdd_sflash_exit_sleep();
    }

    if (Addr == 0) {/* WriteAddr is FLASH_PAGE_SIZE aligned  */
        if (NumOfPage == 0) {/* NumByteToWrite < FLASH_PAGE_SIZE */
            flash_page_write(p_buffer, addr, len);
        } else {/* NumByteToWrite > FLASH_PAGE_SIZE */
            while (NumOfPage--) {
                flash_page_write(p_buffer, addr, FLASH_PAGE_SIZE);
                addr +=  FLASH_PAGE_SIZE;
                p_buffer += FLASH_PAGE_SIZE;
            }

            flash_page_write(p_buffer, addr, NumOfSingle);
        }
    } else {/* WriteAddr is not FLASH_PAGE_SIZE aligned  */
        if (NumOfPage == 0) {/* NumByteToWrite < FLASH_PAGE_SIZE */
            if (NumOfSingle > count) {/* (NumByteToWrite + WriteAddr) > FLASH_PAGE_SIZE */
                temp = NumOfSingle - count;

                flash_page_write(p_buffer, addr, count);
                addr +=  count;
                p_buffer += count;

                flash_page_write(p_buffer, addr, temp);
            } else {
                flash_page_write(p_buffer, addr, len);
            }
        } else {/* NumByteToWrite > FLASH_PAGE_SIZE */
            len -= count;
            NumOfPage =  len / FLASH_PAGE_SIZE;
            NumOfSingle = len % FLASH_PAGE_SIZE;

            flash_page_write(p_buffer, addr, count);
            addr +=  count;
            p_buffer += count;

            while (NumOfPage--) {
                flash_page_write(p_buffer, addr, FLASH_PAGE_SIZE);
                addr +=  FLASH_PAGE_SIZE;
                p_buffer += FLASH_PAGE_SIZE;
            }

            if (NumOfSingle != 0) {
                flash_page_write(p_buffer, addr, NumOfSingle);
            }
        }
    }
    return OPRT_OK;
}

OPERATE_RET tdd_sflash_buffer_read(UINT32_T addr, UINT8_T *p_buffer, UINT16_T len)
{
    UINT8_T spi_tx_buf[5];

    if (!s_flash_active_stu) {
        tdd_sflash_exit_sleep();
    }

    spi_tx_buf[0] = FAST_READ_DATA_REG;
    spi_tx_buf[1] = ((addr & 0xFF0000) >> 16);
    spi_tx_buf[2] = ((addr & 0xFF00) >> 8);
    spi_tx_buf[3] = (addr & 0xFF);
    spi_tx_buf[4] = SPI_DUMMY_DATA;
    spi_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, spi_tx_buf, 5);
    tkl_spi_recv(SFLASH_SPI_CHANNEL, p_buffer, len);
    spi_disable();

     TDD_SFLASH_HEXDUMP_LOGD("flash read_data", p_buffer, len);
    /* Deselect the FLASH: Chip Select high */

    return OPRT_OK;
}

OPERATE_RET tdd_sflash_into_sleep(VOID_T)
{
    UINT8_T spi_tx_data = POWER_DOWN_REG;

    spi_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, &spi_tx_data, 1);
    spi_disable();

    s_flash_active_stu = FALSE;
    return OPRT_OK;
}

OPERATE_RET tdd_sflash_exit_sleep(VOID_T)
{
    UINT8_T spi_tx_data = POWER_UP_REG;

    spi_enable();
    tkl_spi_send(SFLASH_SPI_CHANNEL, &spi_tx_data, 1);
    spi_disable();

    s_flash_active_stu = TRUE;
    return OPRT_OK;
}

OPERATE_RET tdd_sflash_drv_init(VOID_T)
{
    /* spi config */
    TKL_SPI_IO_T spi_pin = {
        .cs = SFLASH_SPI_CS_PIN_ID,
        .clk = SFLASH_SPI_CLK_PIN_ID,
        .sdi = SFLASH_SPI_MOSI_PIN_ID,
        .sdo = SFLASH_SPI_MISO_PIN_ID,
    };

    tkl_spi_ioctl(SFLASH_SPI_CHANNEL, 0,  &spi_pin);
    tkl_spi_deinit(SFLASH_SPI_CHANNEL);
    if (s_flash_active_stu == FALSE)
        tdd_sflash_exit_sleep();

#if (EXTERN_FLASH_TEST)
//    UINT8_T flash_info[16];
//    tdd_sflash_buffer_read(0, (UINT8_T*)flash_info, 16);
//    if (strncmp((CHAR_T*)flash_info, "TUYASMARTLOCK", strlen("TUYASMARTLOCK")) != 0) {
//        TDD_SFLASH_LOGE("flash chip err or no valid file");
//        return OPRT_NOT_FOUND;
//    }
#if 0
    UINT8_T read_datas[512] = {0};
    for (UINT16_T i=0; i< 20; i++) {
        tdd_sflash_buffer_read(0x1000+i*512, (UINT8_T*)read_datas, 512);
        TAL_PR_DEBUG("read original idx: %d", i);
        TAL_PR_HEXDUMP_DEBUG("flash:", read_datas, 512);
    }
#endif
#if 1
    UINT8_T read_datas[512] = {0};
    UINT8_T write_datas[512] = {0};
#define FLASH_TEST_SECTOR_COUNT 1
#define FLASH_TEST_PAGE_COUNT 1
    
    for (UINT16_T i=0; i< FLASH_TEST_SECTOR_COUNT*FLASH_TEST_PAGE_COUNT; i++) {
        tdd_sflash_buffer_read(i*512, (UINT8_T*)read_datas, 512);
        TAL_PR_DEBUG("read original idx: %d", i);
        TAL_PR_HEXDUMP_DEBUG("flash:", read_datas, 512);
    }

    tdd_sflash_sector_erase(0, FLASH_TEST_SECTOR_COUNT*0x1000);
    for (UINT16_T i=0; i< FLASH_TEST_SECTOR_COUNT*FLASH_TEST_PAGE_COUNT; i++) {
        tdd_sflash_buffer_read(i*512, (UINT8_T*)read_datas, 512);
        TAL_PR_DEBUG("read after erase idx: %d", i);
        TAL_PR_HEXDUMP_DEBUG("flash:", read_datas, 512);
    }
    for (UINT16_T i=0; i< 512; i++) {
        write_datas[i] = i;
    }
    for (UINT16_T i=0; i< FLASH_TEST_SECTOR_COUNT*FLASH_TEST_PAGE_COUNT; i++) {
        write_datas[0] = i;
        tdd_sflash_buffer_write(i*512, (UINT8_T*)write_datas, 512);
    }
    for (UINT16_T i=0; i< FLASH_TEST_SECTOR_COUNT*FLASH_TEST_PAGE_COUNT; i++) {
        tdd_sflash_buffer_read(i*512, (UINT8_T*)read_datas, 512);
        TAL_PR_DEBUG("read after write idx: %d", i);
        TAL_PR_HEXDUMP_DEBUG("flash:", read_datas, 512);
    }
#endif
#endif
    TDD_SFLASH_LOGI("tdd sflash init");
    return OPRT_OK;
}

