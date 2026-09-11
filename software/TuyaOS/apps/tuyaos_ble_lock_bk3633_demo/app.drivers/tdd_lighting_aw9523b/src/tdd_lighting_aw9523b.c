/**
 * @file tdd_lighting_aw9523b.c
 * @brief This is tdd_lighting_aw9523b file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_lighting_aw9523b.h"
#include "tkl_i2c.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tal_log.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_LIGHTING_LOGD_ENABLE    ( 0 )

#define TDD_LIGHTING_LOGI(...)           TAL_PR_INFO(__VA_ARGS__)
#define TDD_LIGHTING_LOGE(...)           TAL_PR_ERR(__VA_ARGS__)

#if ( TDD_LIGHTING_LOGD_ENABLE != 0 )
#define TDD_LIGHTING_LOGD(...)           TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_LIGHTING_LOGD_HEXDUMP(...)   TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_LIGHTING_LOGD(...)
#define TDD_LIGHTING_LOGD_HEXDUMP(...)
#endif

#define LIGHTING_I2C_ADDR       ( AW9523B_I2C_ADDR )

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
STATIC UINT8_T light_mapping[] = LIGHT_SEQUENCE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC OPERATE_RET __lighting_read_byte(UINT8_T reg_addr, UINT8_T *p_reg_val)
{
    OPERATE_RET ret;
    UINT8_T ex_data[2];

    ex_data[0] = reg_addr;
    ret = tkl_i2c_master_receive(LED_I2C_CHANNEL, LIGHTING_I2C_ADDR, ex_data, 2, FALSE);
    if (OPRT_OK == ret && p_reg_val != NULL) {
        *p_reg_val = ex_data[1];
    }

    return ret;
}

STATIC OPERATE_RET __lighting_write_byte(UINT8_T reg_addr, UINT8_T reg_val)
{
    UINT8_T sd_data[2];

    sd_data[0] = reg_addr;
    sd_data[1] = reg_val;

    return tkl_i2c_master_send(LED_I2C_CHANNEL, LIGHTING_I2C_ADDR, sd_data, 2, FALSE);
}

STATIC OPERATE_RET __lighting_write_bytes(UINT8_T reg_addr, UINT8_T *buf, UINT16_T len)
{
    UINT8_T *sd_data = NULL;
    OPERATE_RET ret = OPRT_OK;

    sd_data = (UINT8_T *)tkl_system_malloc(len+1);
    if (sd_data == NULL) {
        return OPRT_MALLOC_FAILED;
    }
    sd_data[0] = reg_addr;
    memcpy(sd_data+1, buf, len);

    ret = tkl_i2c_master_send(LED_I2C_CHANNEL, LIGHTING_I2C_ADDR, sd_data, len+1, FALSE);
    tkl_system_free(sd_data);

    if (ret != OPRT_OK) {
        TDD_LIGHTING_LOGE("%s operate failed, ret=%x", __func__, ret);
    }
    return ret;
}

STATIC UINT8_T __cal_light_real_index(UINT8_T temp_index)
{
    for (UINT8_T i = 0; i < 16; i++) {
        if (temp_index == light_mapping[i]) {
            return i;
        }
    }
    return 0xFF;
}

//STATIC OPERATE_RET aw9523b_software_reset(VOID_T) {
//    return __lighting_write_byte(AW9523B_REG_SOFT_RESET, 0x00);
//}

STATIC UINT8_T aw9523b_read_chipid(VOID_T)
{
    UINT8_T chipid = 0;

    __lighting_read_byte(AW9523B_REG_CHIPID, &chipid);
    return chipid;
}

STATIC OPERATE_RET aw9523b_hardware_reset(VOID_T)
{
    /* Pull reset pin low, Less than 20us */
    tkl_gpio_write(LED_RST_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    tkl_system_delay(1);
    tkl_gpio_write(LED_RST_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    return OPRT_OK;
}

STATIC OPERATE_RET aw9523b_set_led_brightness_unified(UINT8_T brightness)
{
    OPERATE_RET ret;
    UINT8_T buf[AW9523B_SUPPORT_MAXCHANNELS] = {0};

    memset(buf, brightness, SIZEOF(buf));

    ret = __lighting_write_bytes(AW9523B_REG_LED_CURRENT_CTRL_BASE, buf, SIZEOF(buf));
    TDD_LIGHTING_LOGD("set led brightness unified[%d]", brightness);

    return ret;
}

STATIC OPERATE_RET aw9523b_set_led_brightness_unified_with_channels(UINT8_T chl_num, UINT8_T brightness)
{
    OPERATE_RET ret;
    UINT8_T buf[AW9523B_SUPPORT_MAXCHANNELS] = {0};

    memset(buf, brightness, chl_num);

    ret = __lighting_write_bytes(AW9523B_REG_LED_CURRENT_CTRL_BASE, buf, chl_num);
    TDD_LIGHTING_LOGD("set_led_brightness_unified_with_channels[%d][%d]\r\n", chl_num, brightness);
    return ret;
}

STATIC OPERATE_RET aw9523w_config_led_mode(VOID_T)
{
    tkl_gpio_write(LED_RST_PIN_ID, TUYA_GPIO_LEVEL_HIGH);

    /* Delay 10ms after power up */
    tkl_system_delay(10);

    /* Do hardware or software reset */
    //aw9523b_hardware_reset();
    //aw9523b_software_reset();

    /* Registers setting, setting as led mode */
    __lighting_write_byte(AW9523B_REG_P0_PORT_MODE_STATE, 0x00);
    __lighting_write_byte(AW9523B_REG_P1_PORT_MODE_STATE, 0x00);
    __lighting_write_byte(AW9523B_REG_GLOBAL_CONTROL, 0x03);

    // drive current range is 0~ImAX, which 256 steps is divoded.
    // Default IMAX is 37mA, and it can be changed in GCR register.
//    for (UINT8_T i=0; i<12;i++) {
//        tdd_lighting_set_led_brightness_independent(i, 100);
//        tkl_system_delay(500);
//    }
    aw9523b_set_led_brightness_unified(0);

    return OPRT_OK;
}

STATIC OPERATE_RET lighting_iic_config(VOID_T)
{
    /* i2c pins config */
    TUYA_IIC_BASE_CFG_T iic_cfg = {
        .role = TUYA_IIC_MODE_MASTER,
        .speed = TUYA_IIC_BUS_SPEED_100K,
        .addr_width = TUYA_IIC_ADDRESS_7BIT,
    };
    TKL_IIC_IO_T iic_pin = {
        .scl = LED_I2C_SCL_PIN_ID,
        .sda = LED_I2C_SDA_PIN_ID,
    };

    //!< deinit first
    tkl_i2c_deinit(LED_I2C_CHANNEL);

    tkl_i2c_ioctl(LED_I2C_CHANNEL, 0, &iic_pin);
    tkl_i2c_init(LED_I2C_CHANNEL, &iic_cfg);
    return OPRT_OK;
}

OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness)
{
    return aw9523b_set_led_brightness_unified(brightness);
}

OPERATE_RET tdd_lighting_set_led_brightness_unified_with_channels(UINT8_T chl_num, UINT8_T brightness)
{
    return aw9523b_set_led_brightness_unified_with_channels(chl_num, brightness);
}

OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness)
{
    // ch rang from 0~15
    INT32_T ret = OPRT_OK;
    UINT8_T real_ch;

    if (ch >= AW9523B_SUPPORT_MAXCHANNELS)
        return OPRT_INVALID_PARM;
    else if (brightness > AW9523B_MAX_BRIGHTNESS)
        return OPRT_INVALID_PARM;

    real_ch = __cal_light_real_index(ch);
    TDD_LIGHTING_LOGD("set led brightness independent, ch[%d] real ch[%d] brightness[%d]", ch, real_ch, brightness);

    if (OPRT_OK != __lighting_write_byte((AW9523B_REG_LED_CURRENT_CTRL_BASE + real_ch), brightness)) {
        TDD_LIGHTING_LOGE("lighting control fail!");
        ret = OPRT_COM_ERROR;
    }

    return ret;
}

OPERATE_RET tdd_lighting_set_led_brightness_multiple(UINT16_T chs_bits, UINT8_T brightness)
{
    OPERATE_RET ret = OPRT_OK;
    UINT8_T ch;
    TDD_LIGHTING_LOGD("set led brightness multiple, chs_bits[0x%x], brightness[%d]", chs_bits, brightness);

    for (INT32_T i=0; i < AW9523B_SUPPORT_MAXCHANNELS; i++) {
        if (((chs_bits>>i) & 0x0001) != 0) {
            ch = __cal_light_real_index(i);
            if (OPRT_OK != __lighting_write_byte((AW9523B_REG_LED_CURRENT_CTRL_BASE + ch), brightness)) {
                TDD_LIGHTING_LOGE("lighting control fail!");
                ret = OPRT_COM_ERROR;
            }
        }
    }
    return ret;
}

OPERATE_RET tdd_lighting_into_sleep(VOID_T)
{
    TDD_LIGHTING_LOGD("lighting into sleep");

    // pull rst pin low.
    tkl_gpio_write(LED_RST_PIN_ID, TUYA_GPIO_LEVEL_LOW);

    // iic deinit
    // tkl_i2c_deinit(LED_I2C_CHANNEL);

    return OPRT_OK;
}

OPERATE_RET tdd_lighting_exit_sleep(VOID_T)
{
    TDD_LIGHTING_LOGI("lighting exit sleep");

    lighting_iic_config();
    aw9523w_config_led_mode();
    return OPRT_OK;
}

OPERATE_RET tdd_lighting_drv_init(VOID_T)
{
    INT32_T ret = OPRT_OK;

    /* Delay 100us before led controller reset pin */
    tkl_system_delay(1);

    /* Config reset pin */
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(LED_RST_PIN_ID, &gpio_cfg);

    /* Pull reset pin low, Less than 20us */
    aw9523b_hardware_reset();

    /* Delay 5ms do i2c communicate */
    tkl_system_delay(5);

    lighting_iic_config();

    /* Read chipid */
    if (aw9523b_read_chipid() != AW9523B_CHIPID) {
        ret = OPRT_COM_ERROR;
        TDD_LIGHTING_LOGE("lighting chip err!!!");
    }

    /* Config as led mode */
    aw9523w_config_led_mode();
    TDD_LIGHTING_LOGI("lighting chip init ok");

#if 0
    for (uint8_t i=0; i<12; i++) {
        tdd_lighting_set_led_brightness_independent(i, 100);
        tkl_system_delay(500);
    }
    tkl_system_delay(500);
    tdd_lighting_set_led_brightness_unified(0);
#endif

    return ret;
}

