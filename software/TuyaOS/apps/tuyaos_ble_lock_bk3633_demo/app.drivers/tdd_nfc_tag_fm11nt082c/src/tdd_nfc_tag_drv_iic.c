/**
 * @file tuya_template.c
 * @brief This is tuya_template file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_nfc_tag_fm11nt082c.h"
#if (!configUSE_SOFT_IIC)
#include "tkl_i2c.h"
#endif
#include "tkl_gpio.h"
#include "tal_log.h"
#include "tal_memory.h"
#include "tal_system.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define NFC_TAG_I2C_ADDR            (0xAE>>1)

#define NFC_CHECK_NULL_RETURN(x, y)\
do{\
    if (NULL == (x)) {\
        TAL_PR_ERR("%s malloc failed.", __func__);\
        return (y);\
    }\
}while (0)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T scl;
    UINT32_T sda;
} TKL_IIC_IO_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC phonekey_send_msg_to_app phonekey_send_msg_to_app_cb = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET nfc_tag_read_eeprom(UINT16_T eeaddr, UINT8_T *pbuffer, UINT16_T len)
{
    OPERATE_RET ret = OPRT_OK;

#if (configUSE_SOFT_IIC)
    i2cs_drv_rx_data(NFC_TAG_I2C_ADDR, eeaddr, pbuffer, len);
#else
    UINT8_T *p_buf = NULL;
    
    p_buf = tal_malloc(len + 2);
    NFC_CHECK_NULL_RETURN(p_buf, OPRT_MALLOC_FAILED);

    p_buf[0] = (eeaddr>>8) & 0xff;
    p_buf[1] = eeaddr & 0xff;;
    ret = tkl_i2c_master_receive(NFC_I2C_CHANNEL, NFC_TAG_I2C_ADDR, p_buf, len+2, FALSE);
    memcpy(pbuffer, p_buf+2, len);
    tal_free(p_buf);
#endif

    return ret;
}

STATIC OPERATE_RET eeprom_write_page(uint16_t addr, uint8_t *pbuffer, uint8_t len)
{
    // The number of byte can't exceed the EEPROM page size.
    OPERATE_RET ret = OPRT_OK;

#if (configUSE_SOFT_IIC)
    i2cs_drv_tx_data(NFC_TAG_I2C_ADDR, addr, pbuffer, len);
#else
    UINT8_T *p_buf = NULL;

    p_buf = tal_malloc(len + 2);
    NFC_CHECK_NULL_RETURN(p_buf, OPRT_MALLOC_FAILED);

    p_buf[0] = (addr>>8) & 0xff;
    p_buf[1] = addr & 0xff;;
    memcpy(p_buf+2, pbuffer, len);
    ret = tkl_i2c_master_send(NFC_I2C_CHANNEL, NFC_TAG_I2C_ADDR, p_buf, len+2, FALSE);
    tal_free(p_buf);
#endif

    tal_system_delay(10);
//    NFC_TAG_LOGI("eeprom_write_page, addr: %d", addr);
//    NFC_TAG_HEXDUMP_LOGI("pbuffer", pbuffer, len);
    return ret;
}

OPERATE_RET nfc_tag_write_eeprom(UINT16_T eeaddr, UINT8_T *pbuffer, UINT16_T len)
{
    uint8_t offset;
// 	FM11_WriteE2Enable();

    if (eeaddr < FM11_EE_NDEF_HEADER_ADDR || eeaddr >= FM11_EE_MANUF_ADDR)
        return FALSE;

    if (eeaddr % FM11_EE_PAGE_SIZE) {
        offset = FM11_EE_PAGE_SIZE - (eeaddr % FM11_EE_PAGE_SIZE);
        if (len > offset) {
            if (OPRT_OK != eeprom_write_page(eeaddr, pbuffer, offset))
                return FALSE;
            eeaddr += offset;
            pbuffer += offset;
            len -= offset;
        } else {
            if(OPRT_OK != eeprom_write_page(eeaddr, pbuffer, len))
                return FALSE;
            len = 0;
        }
    }
    while (len) {
        if (len >= FM11_EE_PAGE_SIZE) {
            if (OPRT_OK != eeprom_write_page(eeaddr, pbuffer, FM11_EE_PAGE_SIZE))
                return FALSE;
            eeaddr += FM11_EE_PAGE_SIZE;
            pbuffer += FM11_EE_PAGE_SIZE;
            len -= FM11_EE_PAGE_SIZE;
        } else {
            if(OPRT_OK != eeprom_write_page(eeaddr, pbuffer, len))
                return FALSE;
            len = 0;
        }
    }
    return OPRT_OK;
}

OPERATE_RET nfc_tag_write_byte(UINT16_T addr, UINT8_T data)
{
#if (configUSE_SOFT_IIC)
    i2cs_drv_tx_data(NFC_TAG_I2C_ADDR, addr, &data, 1);
#else
    UINT8_T buff[3];

    buff[0] = (addr>>8) & 0xff;
    buff[1] = addr & 0xff;
    buff[2] = data;
    tkl_i2c_master_send(NFC_I2C_CHANNEL, NFC_TAG_I2C_ADDR, buff, 3, FALSE);
#endif
    return OPRT_OK;
}

OPERATE_RET nfc_tag_read_bytes(UINT16_T addr, UINT8_T *data, UINT16_T len)
{
#if (configUSE_SOFT_IIC)
    i2cs_drv_rx_data(NFC_TAG_I2C_ADDR, addr, data, len);
#else
    UINT8_T buff[3]= {0};

    buff[0] = (addr>>8) & 0xff;
    buff[1] = addr & 0xff;
    tkl_i2c_master_receive(NFC_I2C_CHANNEL, NFC_TAG_I2C_ADDR, buff, 3, FALSE);
    *data = buff[2];
#endif
    return OPRT_OK;
}

OPERATE_RET nfc_tag_iic_init(VOID_T)
{
	/* i2c pins config */
    TUYA_IIC_BASE_CFG_T iic_cfg = {
        .role = TUYA_IIC_MODE_MASTER,
        .speed = TUYA_IIC_BUS_SPEED_100K,
        .addr_width = TUYA_IIC_ADDRESS_7BIT,
    };

    TKL_IIC_IO_T iic_pin = {
        .scl = NFC_I2C_SCL_PIN_ID,
        .sda = NFC_I2C_SDA_PIN_ID,
    };

#if (configUSE_SOFT_IIC)
    i2cs_drv_init();
#else
    tkl_i2c_ioctl(NFC_I2C_CHANNEL, 0,  &iic_pin);
    tkl_i2c_init(NFC_I2C_CHANNEL, &iic_cfg);
#endif

//    UINT8_T buff[3] = {0};
//    tal_system_delay(10);
//    tkl_gpio_write(NFC_CSN_PIN_ID, TUYA_GPIO_LEVEL_LOW);
//    tal_system_delay(10);
//    for (UINT8_T i = 0; i < 0xff; i++) {
//        tkl_i2c_master_send(NFC_I2C_CHANNEL, i, buff, 3, FALSE);
//        tal_system_delay(10);
//    }
//    tkl_gpio_write(NFC_CSN_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    return OPRT_OK;
}

OPERATE_RET nfc_tag_iic_deinit(VOID_T)
{
    TUYA_GPIO_BASE_CFG_T iic_gpio_cfg = {
        .mode = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };

#if (!configUSE_SOFT_IIC)
    tkl_i2c_deinit(NFC_I2C_CHANNEL);
#endif

    tkl_gpio_init(NFC_I2C_SCL_PIN_ID, &iic_gpio_cfg);
    tkl_gpio_init(NFC_I2C_SDA_PIN_ID, &iic_gpio_cfg);
    return OPRT_OK;
}

OPERATE_RET nfc_tag_csn_config(VOID_T)
{
    /* Config reset pin */
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };

    tkl_gpio_init(NFC_CSN_PIN_ID, &gpio_cfg);
    return OPRT_OK;
}

OPERATE_RET nfc_tag_csn_enable(VOID_T)
{
    tkl_gpio_write(NFC_CSN_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    return OPRT_OK;
}

OPERATE_RET nfc_tag_csn_disable(VOID_T)
{
    tkl_gpio_write(NFC_CSN_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    return OPRT_OK;
}

STATIC VOID_T tdd_nfc_irq_interrupt_handler(VOID_T *args)
{
//    NFC_TAG_LOGI("nfc tag irq handler");
    if (phonekey_send_msg_to_app_cb) {
        phonekey_send_msg_to_app_cb();
    }
}

OPERATE_RET nfc_tag_irq_config(VOID_T)
{
    TUYA_GPIO_IRQ_T gpio_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_FALL,
        .cb   = tdd_nfc_irq_interrupt_handler,
        .arg  = NULL,
    };
    TUYA_GPIO_BASE_CFG_T irq_gpio_cfg = {
        .mode = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(NFC_INT_PIN_ID, &irq_gpio_cfg);
    tkl_gpio_irq_init(NFC_INT_PIN_ID, &gpio_irq_cfg);
    tkl_gpio_irq_enable(NFC_INT_PIN_ID);
    return OPRT_OK;
}

OPERATE_RET tdd_nfc_tag_drv_init(phonekey_send_msg_to_app cb)
{
    nfc_tag_csn_config();
    nfc_tag_iic_init();
    nfc_tag_irq_config();
    
    phonekey_send_msg_to_app_cb = cb;

    NFC_TAG_LOGI("nfc tag drv init");
    return OPRT_OK;
}

