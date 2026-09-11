/**
 * @file tdd_touch_tsm12m.c
 * @brief This is tdd_touch_tsm12m file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_touch_tsm12m.h"
#include "tal_sw_timer.h"
#include "tal_memory.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tkl_gpio.h"
#include "tkl_i2c.h"
#include "tal_log.h"
#include "tuya_ble_api.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_TOUCH_LOG_DEBUG_ENABLE      ( 0 )

#define TDD_TOUCH_LOGI(...)             TAL_PR_INFO(__VA_ARGS__)
#define TDD_TOUCH_LOGE(...)             TAL_PR_ERR(__VA_ARGS__)

#if (TDD_TOUCH_LOG_DEBUG_ENABLE)
#define TDD_TOUCH_LOGD(...)             TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_TOUCH_LOGD_HEXDUMP(...)     TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_TOUCH_LOGD(...)
#define TDD_TOUCH_LOGD_HEXDUMP(...)
#endif

#define TOUCH_COMMUNICATE_ENABLE        tkl_gpio_write(TOUCH_EN_PIN_ID, TUYA_GPIO_LEVEL_LOW)
#define TOUCH_COMMUNICATE_DISABLE       tkl_gpio_write(TOUCH_EN_PIN_ID, TUYA_GPIO_LEVEL_HIGH)

#define KEY_SCAN_PERIOD                 ( 30 )
#define LONG_PRESS_TIME                 ( 2000 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT8_T key;
    UINT8_T rssi;
} touch_mapping_t;

typedef struct {
    UINT32_T scl;
    UINT32_T sda;
} TKL_IIC_IO_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC TIMER_ID sg_touch_period_scan_timer_id = NULL;
STATIC UINT8_T touch_mapping[TOUCH_CHANNEL_NUM] = TOUCH_SEQUENCE;

STATIC BOOL_T touch_sleep_state = TRUE;
STATIC touch_send_msg_to_app touch_send_msg_to_app_cb = NULL;
STATIC touch_common_paras_t touch_cfg_paras = {0};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T touch_sched_event_handler(INT32_T evt_id, VOID_T *data);
STATIC OPERATE_RET tdd_touch_iic_deinit(VOID_T);
STATIC OPERATE_RET tdd_touch_iic_init(VOID_T);

STATIC UINT8_T __cal_light_real_index(UINT8_T temp_index)
{
    for (UINT8_T i = 0; i < TOUCH_CHANNEL_NUM; i++) {
        if (temp_index == touch_mapping[i]) {
            return i;
        }
    }
    return 0xFF;
}

STATIC OPERATE_RET touch_write_byte(UINT8_T reg_addr, UINT8_T reg_val)
{
    OPERATE_RET ret;
    UINT8_T wr_data[2];

    wr_data[0] = reg_addr;
    wr_data[1] = reg_val;

    ret = tkl_i2c_master_send(TOUCH_I2C_CHANNEL, TOUCH_I2C_ADDR, wr_data, 2, FALSE);
    if (ret != OPRT_OK) {
        TDD_TOUCH_LOGE("touch i2c write byte err=%x", ret);
    }
    return ret;
}

STATIC OPERATE_RET touch_read_bytes(UINT8_T reg_addr, UINT8_T *buf, UINT16_T len)
{
    UINT8_T *rd_data = NULL;
    OPERATE_RET ret;

    rd_data = (UINT8_T *)tkl_system_malloc(len+1);
    if (rd_data == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    rd_data[0] = reg_addr;
    ret = tkl_i2c_master_receive(TOUCH_I2C_CHANNEL, TOUCH_I2C_ADDR, rd_data, len+1, FALSE);
    if (ret != OPRT_OK) {
        TDD_TOUCH_LOGE("touch i2c read bytes err=%x", ret);
    }

    memcpy(buf, rd_data+1, len);

    tkl_system_free(rd_data);
    return ret;
}

STATIC INT32_T tdd_touch_sched_event_send_only_evt(INT32_T sched_event)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = touch_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

STATIC INT32_T tdd_touch_sched_event_post_with_data(INT32_T sched_event, UINT8_T *data, UINT16_T len)
{
    tuya_ble_custom_evt_t custom_evt;

    UINT8_T *custom_data = tal_malloc(len);
    if (custom_data == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    memcpy(custom_data, data, len);

    custom_evt.evt_id = sched_event;
    custom_evt.data = custom_data;
    custom_evt.custom_event_handler = touch_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

STATIC VOID_T __touch_period_scan_timeout_handler(TIMER_ID timer_id, VOID_T *arg)
{
    TDD_TOUCH_LOGD("scan key period");
    tdd_touch_sched_event_send_only_evt(TOUCH_SCANED_KEY_EVENT);
}

STATIC VOID_T touch_scan_key_timer_reset(UINT32_T ticks)
{
    if (sg_touch_period_scan_timer_id == NULL) {
        tal_sw_timer_create(__touch_period_scan_timeout_handler, NULL, &sg_touch_period_scan_timer_id);
    }

    if (sg_touch_period_scan_timer_id != NULL) {
        tal_sw_timer_start(sg_touch_period_scan_timer_id, ticks, TAL_TIMER_CYCLE);
    }
}

STATIC VOID_T touch_scan_key_timer_stop(VOID_T)
{
    if (sg_touch_period_scan_timer_id != NULL) {
        tal_sw_timer_stop(sg_touch_period_scan_timer_id);
    }
}

STATIC UINT8_T touch_read_press_key(VOID_T)
{
    UINT32_T temp_out = 0;
    UINT16_T press_key = 0xff;
    UINT8_T count = 0;
    UINT8_T max_rssi = 0;
    touch_mapping_t touch_mapping[TOUCH_CHANNEL_NUM] = {0};
    INT32_T i;

    TOUCH_COMMUNICATE_ENABLE;
    ;;;;;;  //    tkl_system_delay(1);

#if (TOUCH_CHANNEL_NUM <= 12)
    touch_read_bytes(TSM12M_REGISTER_OUTPUT1, (UINT8_T *)&temp_out, 3);
#else
    touch_read_bytes(TSM12M_REGISTER_OUTPUT1, (UINT8_T *)&temp_out, 4);
#endif

    if (temp_out != 0) {
        TDD_TOUCH_LOGD("out1-out3:0x%08x", temp_out);
    }

    for (i=0; i<TOUCH_CHANNEL_NUM; i++) {
        UINT8_T rssi = ((temp_out>>(2*i))&0x03);
        if (rssi != 0) {
            TDD_TOUCH_LOGD("key:%d, str:%d", i, rssi);
            touch_mapping[count].key = i;
            touch_mapping[count].rssi = rssi;
            count++;
        }
    }
    if (count == 0)
        return press_key;

    for (i=0; i<count; i++) {
        if (touch_mapping[i].rssi > max_rssi) {
            press_key = touch_mapping[i].key;
            max_rssi = touch_mapping[i].rssi;
        }
    }

    UINT8_T final_key = __cal_light_real_index(press_key);
    TDD_TOUCH_LOGD("press_key orig[%d] --> final[%d]", final_key);

    TOUCH_COMMUNICATE_DISABLE;
    return final_key;
}

STATIC OPERATE_RET touch_set_sensitivity(BOOL_T is_independent, UINT8_T *sensitivity)
{
    if (sensitivity == NULL) {
        TDD_TOUCH_LOGE("set_sensitivity param err.");
        return OPRT_INVALID_PARM;
    }

    TOUCH_COMMUNICATE_ENABLE;
    tkl_system_delay(1);

    if (!is_independent) {
        TDD_TOUCH_LOGD("set_sensitivity unified, sensitivity=%d", sensitivity[0]);
        TAL_PR_INFO("set_sensitivity unified, sensitivity=%d", sensitivity[0]);

        UINT8_T set_param;
        set_param = sensitivity[0];
        set_param &= 0x0F;
        set_param |= (set_param << 4);

        touch_write_byte(TSM12M_REGISTER_SENS1, set_param);
        touch_write_byte(TSM12M_REGISTER_SENS2, set_param);
        touch_write_byte(TSM12M_REGISTER_SENS3, set_param);
        touch_write_byte(TSM12M_REGISTER_SENS4, set_param);
        touch_write_byte(TSM12M_REGISTER_SENS5, set_param);
        touch_write_byte(TSM12M_REGISTER_SENS6, set_param);
#if (TOUCH_CHANNEL_NUM > 12)
        touch_write_byte(TSM12M_REGISTER_SENS7, set_param);
        touch_write_byte(TSM12M_REGISTER_SENS8, set_param);
#endif
    } else {
        TDD_TOUCH_LOGD_HEXDUMP("set_sensitivity independent", sensitivity, 16);
        TAL_PR_HEXDUMP_INFO("set_sensitivity independent", sensitivity, 16);

        touch_write_byte(TSM12M_REGISTER_SENS1, (sensitivity[1]<<4)|sensitivity[0]);
        touch_write_byte(TSM12M_REGISTER_SENS2, (sensitivity[3]<<4)|sensitivity[2]);
        touch_write_byte(TSM12M_REGISTER_SENS3, (sensitivity[5]<<4)|sensitivity[4]);
        touch_write_byte(TSM12M_REGISTER_SENS4, (sensitivity[7]<<4)|sensitivity[6]);
        touch_write_byte(TSM12M_REGISTER_SENS5, (sensitivity[9]<<4)|sensitivity[8]);
        touch_write_byte(TSM12M_REGISTER_SENS6, (sensitivity[11]<<4)|sensitivity[10]);
#if (TOUCH_CHANNEL_NUM > 12)
        touch_write_byte(TSM12M_REGISTER_SENS7, (sensitivity[13]<<4)|sensitivity[12]);
        touch_write_byte(TSM12M_REGISTER_SENS8, (sensitivity[15]<<4)|sensitivity[14]);
#endif
    }

    TOUCH_COMMUNICATE_DISABLE;
    return OPRT_OK;
}

VOID_T touch_into_sleep_mode(VOID_T)
{
    TOUCH_COMMUNICATE_ENABLE;
    tkl_system_delay(1);
    touch_write_byte(TSM12M_REGISTER_CTRL2, 0x07);
    touch_write_byte(TSM12M_REGISTER_CTRL1, 0x18);/* MS=0; FTC=00; ILC=11; RTC=000 */
    //touch_write_byte(TSM12M_REGISTER_CTRL1, 0x2B); /* MS=0; FTC=01; ILC=01; RTC=011*/
    TOUCH_COMMUNICATE_DISABLE;

     //!< deinit i2c
    tdd_touch_iic_deinit();
    TDD_TOUCH_LOGD("touch sleep down");
}

VOID_T touch_exit_sleep_mode(VOID_T)
{
    //!< init i2c
    tdd_touch_iic_init();

    TOUCH_COMMUNICATE_ENABLE;
    tkl_system_delay(1);
    touch_write_byte(TSM12M_REGISTER_CTRL2, 0x03);
    touch_write_byte(TSM12M_REGISTER_CTRL1, 0x98);/* MS=1; FTC=00; ILC=11; RTC=000 */
    TOUCH_COMMUNICATE_DISABLE;
    TDD_TOUCH_LOGD("touch wake up");
}

VOID_T tdd_touch_irq_interrupt_handler(VOID_T *args)
{
    TDD_TOUCH_LOGD("touch irq, sleep state: %d", touch_sleep_state);
    if (touch_sleep_state != FALSE) {
        /* Touch interrupt occurs, wake up the system */
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
        tuya_sleep_wakeup_handler(TRUE);
#endif

        tdd_touch_sched_event_send_only_evt(TOUCH_IRQ_EVENT);
    }
}

STATIC VOID_T __touch_irq_config(VOID_T)
{
    TUYA_GPIO_IRQ_T gpio_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_RISE_FALL,
        .cb   = tdd_touch_irq_interrupt_handler,
        .arg  = NULL,
    };
    TUYA_GPIO_BASE_CFG_T irq_gpio_cfg = {
        .mode = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(TOUCH_INT_PIN_ID, &irq_gpio_cfg);
    tkl_gpio_irq_init(TOUCH_INT_PIN_ID, &gpio_irq_cfg);
    tkl_gpio_irq_enable(TOUCH_INT_PIN_ID);
}

STATIC UINT8_T touch_read_key_comfirm(UINT8_T temp_key_val)
{
    STATIC UINT16_T  normal_key_count = 0;
    STATIC UINT16_T  no_key_count = 0;

    STATIC UINT8_T  pre_valid_key = 0xff, pre_temp_key = 0xff;
    STATIC UINT8_T key_long_stu = 0;
    UINT8_T result = 0xff;

    if (temp_key_val == 0xff) { //no any key pressed
        no_key_count++;

        if (no_key_count > 3) {
            pre_valid_key = 0xff;
            no_key_count = 0;
        }
        pre_temp_key = 0xff;
        normal_key_count = 0;
        key_long_stu = 0;
        return 0xff;
    }

    no_key_count = 0;
    if (temp_key_val != pre_temp_key) {
        pre_temp_key = temp_key_val;
        return 0xff;
    }

    if (normal_key_count < 0xffff)
        normal_key_count ++;

    if ((normal_key_count >= 1) && (pre_valid_key == 0xff)) {
        pre_valid_key = temp_key_val;   //key short press
        TDD_TOUCH_LOGD("key short press: %d", pre_valid_key);
        return pre_valid_key;
    }

    if ((normal_key_count >= (LONG_PRESS_TIME/KEY_SCAN_PERIOD)) &&(key_long_stu == 0)) {
        //key long press
        key_long_stu = 1;
        TDD_TOUCH_LOGD("key long press: %d", pre_valid_key);
        return (pre_valid_key|0x80);  //first bit means long press
    }

    return result;
}

STATIC VOID_T touch_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    UINT8_T key;
    TDD_TOUCH_LOGD("touch sched event handler: %d", evt_id);

    switch (evt_id) {
        case TOUCH_IRQ_EVENT:
        case TOUCH_EXIT_SLEEP_EVENT: {
            //!< The TOUCH_IRQ_EVENT occurs before the TOUCH_EXIT_SLEEP_EVENT, and at this time the i2c has not been reinitialized yet.
            if (touch_sleep_state) {
                touch_exit_sleep_mode();

                touch_scan_key_timer_reset(KEY_SCAN_PERIOD);
                touch_sleep_state = FALSE;
                TDD_TOUCH_LOGI("touch exit sleep");
            }

            if (evt_id == TOUCH_IRQ_EVENT) {
                key = touch_read_press_key();
                if (key != 0xFF) {
                    pwd_msg_t pwd_msg = {0};
                    pwd_msg.key_press_value = key;
                    if (touch_send_msg_to_app_cb != NULL)
                        touch_send_msg_to_app_cb(&pwd_msg);
                }
            }
        } break;

        case TOUCH_INTO_SLEEP_EVENT: {
            if (!touch_sleep_state) {
                touch_scan_key_timer_stop();

                touch_sleep_state = TRUE;
                touch_into_sleep_mode();
                TDD_TOUCH_LOGI("touch into sleep");
            }
        } break;

        case TOUCH_SCANED_KEY_EVENT:
            /* read press key */
            if (touch_sleep_state) {
                TDD_TOUCH_LOGE("touch scan event, but touch sleep!");
                break;
            }
            key = touch_read_key_comfirm(touch_read_press_key());

            if (key != 0xFF) {
                pwd_msg_t pwd_msg;
                pwd_msg.key_press_value = (key&0x7f);
                pwd_msg.key_long_press_stu = (key>>7);
#if (configSUPORT_SLEEP_MODE)
                extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
                tuya_sleep_wakeup_handler(FALSE);
#endif
                if (touch_send_msg_to_app_cb != NULL)
                    touch_send_msg_to_app_cb(&pwd_msg);
            }
            break;

        case TOUCH_UNIFIED_MODIFY_SENSITIVITY_EVENT: {
            UINT8_T *input_sens = (UINT8_T *)data;
            TDD_TOUCH_LOGI("touch modify sensitivity, cur state=%d, unified_sens=%d", touch_sleep_state, input_sens[0]);

            UINT8_T unified_sens = input_sens[0];
            if (!touch_sleep_state) {
                touch_set_sensitivity(FALSE, &unified_sens);
            } else {
                // tdd_touch_iic_init();
                touch_exit_sleep_mode();

                touch_set_sensitivity(FALSE, &unified_sens);

                touch_scan_key_timer_reset(KEY_SCAN_PERIOD);
                touch_sleep_state = FALSE;
            }
        } break;

        default: {
        } break;
    }

    if (data != NULL) {
        tal_free((VOID_T*)data);
    }
}

STATIC OPERATE_RET tsm12m_register_init(touch_common_paras_t *param)
{
    UINT8_T test[2] = {0};

    /* H/W Reset, enable software reset */
    if (OPRT_OK != touch_write_byte(TSM12M_REGISTER_CTRL2, 0x0F)) {
        TDD_TOUCH_LOGE("touch chip connect fault!!!");
        return OPRT_COM_ERROR;
    }
    touch_write_byte(TSM12M_REGISTER_CTRL2, 0x07);
    touch_read_bytes(TSM12M_REGISTER_CTRL2, test, 2);
    TDD_TOUCH_LOGD_HEXDUMP("TSM12M REGISTER CTRL2:", test, 2);

    //!< set touch channels sensitivity, and enable touch i2c again
    touch_set_sensitivity(param->independent_sensitivity, param->arg_sensitivity);
    TOUCH_COMMUNICATE_ENABLE;
    tkl_system_delay(1);

    touch_write_byte(TSM12M_REGISTER_CTRL1, 0x8b); //0x18 0x3A

    /* Disable reference reset for Ch1~12 */
    touch_write_byte(TSM12M_REGISTER_REF_RST1, 0x00);
    touch_write_byte(TSM12M_REGISTER_REF_RST2, 0x00);
    /* Enable operation for Ch1~12 */
    touch_write_byte(TSM12M_REGISTER_CH_HOLD1, 0x00);
#if (TOUCH_CHANNEL_NUM == 12)
    touch_write_byte(TSM12M_REGISTER_CH_HOLD2, 0x00);  // 12 channels
#elif (TOUCH_CHANNEL_NUM == 13)
    touch_write_byte(TSM12M_REGISTER_CH_HOLD2, 0xE0);  // 13 channels
#elif (TOUCH_CHANNEL_NUM == 14)
    touch_write_byte(TSM12M_REGISTER_CH_HOLD2, 0xC0);  // 14 channels
#elif (TOUCH_CHANNEL_NUM == 15)
    touch_write_byte(TSM12M_REGISTER_CH_HOLD2, 0x80);  // 15 channels
#elif (TOUCH_CHANNEL_NUM == 16)
    touch_write_byte(TSM12M_REGISTER_CH_HOLD2, 0x00);  // 16 channels
#endif
    // /* Enable reference calibration for Ch1~12 */
    // touch_write_byte(TSM12M_REGISTER_CAL_HOLD1, 0x00);
    // touch_write_byte(TSM12M_REGISTER_CAL_HOLD2, 0x00);

    return OPRT_OK;
}

STATIC OPERATE_RET tdd_touch_iic_init(VOID_T)
{
    /* i2c pins config */
    TUYA_IIC_BASE_CFG_T iic_cfg = {
        .role = TUYA_IIC_MODE_MASTER,
        .speed = TUYA_IIC_BUS_SPEED_100K,
        .addr_width = TUYA_IIC_ADDRESS_7BIT,
    };
    //config iic pins
    TKL_IIC_IO_T iic_pin = {
        .scl = TOUCH_I2C_SCL_PIN_ID,
        .sda = TOUCH_I2C_SDA_PIN_ID,
    };

    tkl_i2c_ioctl(TOUCH_I2C_CHANNEL, 0,  &iic_pin);
    tkl_i2c_init(TOUCH_I2C_CHANNEL, &iic_cfg);
    return OPRT_OK;
}

STATIC OPERATE_RET tdd_touch_iic_deinit(VOID_T)
{
    return tkl_i2c_deinit(TOUCH_I2C_CHANNEL);
}

OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb)
{
    /* Config reset pin */
    TUYA_GPIO_BASE_CFG_T touch_en_gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(TOUCH_EN_PIN_ID, &touch_en_gpio_cfg);
    tkl_gpio_write(TOUCH_EN_PIN_ID, TUYA_GPIO_LEVEL_LOW);

#ifdef TOUCH_RST_PIN_ID
    TUYA_GPIO_BASE_CFG_T touch_rst_gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_LOW,
    };
    tkl_gpio_init(TOUCH_RST_PIN_ID, &touch_rst_gpio_cfg);

    tkl_gpio_write(TOUCH_RST_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    tkl_system_delay(10);
    tkl_gpio_write(TOUCH_RST_PIN_ID, TUYA_GPIO_LEVEL_LOW);
#endif

    //!< set touch params.
    touch_cfg_paras.touch_type = 1;
    touch_cfg_paras.channle_nums = TOUCH_CHANNEL_NUM;

#if (INDEPENDENCE_SENSITIVITY)
    UINT8_T set_sensitivity[16] = { \
        CH0_SENSITIVITY, CH1_SENSITIVITY, CH2_SENSITIVITY, CH3_SENSITIVITY,
        CH4_SENSITIVITY, CH5_SENSITIVITY, CH6_SENSITIVITY, CH7_SENSITIVITY,
        CH8_SENSITIVITY, CH9_SENSITIVITY, CH10_SENSITIVITY, CH11_SENSITIVITY,
#if (TOUCH_CHANNEL_NUM > 12)
        CH12_SENSITIVITY, CH13_SENSITIVITY, CH14_SENSITIVITY, CH115_SENSITIVITY,
#else
        0, 0, 0, 0,
#endif
    };

    touch_cfg_paras.independent_sensitivity = TRUE;
    memcpy(touch_cfg_paras.arg_sensitivity, set_sensitivity, touch_cfg_paras.channle_nums);
#else
    touch_cfg_paras.independent_sensitivity = FALSE;
    memset(touch_cfg_paras.arg_sensitivity, TOUCH_UNIFIED_SENSITIVITY, touch_cfg_paras.channle_nums);
#endif

    touch_send_msg_to_app_cb = cb;

    TOUCH_COMMUNICATE_ENABLE;
    tkl_system_delay(10);
    tdd_touch_iic_init();

    /* delay >= 80ms */
    tkl_system_delay(100);
//    tdd_touch_log_info("touch chip initing");

    if (OPRT_OK != tsm12m_register_init(&touch_cfg_paras)) {
        TDD_TOUCH_LOGE("tsm12m init fail!!!");
        return OPRT_COM_ERROR;
    }
    tkl_system_delay(1);

    touch_into_sleep_mode();
    touch_sleep_state = TRUE;

    __touch_irq_config();

    TDD_TOUCH_LOGI("touch chip init ok");
    return OPRT_OK;
}

OPERATE_RET tdd_touch_drv_init_enhanced(touch_common_paras_t *param, touch_send_msg_to_app cb)
{
    /* Config reset pin */
    TUYA_GPIO_BASE_CFG_T touch_en_gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(TOUCH_EN_PIN_ID, &touch_en_gpio_cfg);
    tkl_gpio_write(TOUCH_EN_PIN_ID, TUYA_GPIO_LEVEL_LOW);

#ifdef TOUCH_RST_PIN_ID
    TUYA_GPIO_BASE_CFG_T touch_rst_gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_LOW,
    };
    tkl_gpio_init(TOUCH_RST_PIN_ID, &touch_rst_gpio_cfg);

    tkl_gpio_write(TOUCH_RST_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    tkl_system_delay(10);
    tkl_gpio_write(TOUCH_RST_PIN_ID, TUYA_GPIO_LEVEL_LOW);
#endif

    //!< copy setting params.
    if (param != NULL) {
        memcpy(&touch_cfg_paras, param, SIZEOF(touch_common_paras_t));
    } else {
        UINT8_T default_sensitivity_arg = 8;
        touch_cfg_paras.channle_nums = 12;
        touch_cfg_paras.independent_sensitivity = FALSE;
        memset(touch_cfg_paras.arg_sensitivity, default_sensitivity_arg, touch_cfg_paras.channle_nums);
        TDD_TOUCH_LOGE("null touch params, use default, channel=%d, default_sensitivity=%d", touch_cfg_paras.channle_nums, default_sensitivity_arg);
    }

    touch_send_msg_to_app_cb = cb;

    TOUCH_COMMUNICATE_ENABLE;
    tkl_system_delay(10);
    tdd_touch_iic_init();

    /* delay >= 80ms */
    tkl_system_delay(100);

    if (OPRT_OK != tsm12m_register_init(&touch_cfg_paras)) {
        TDD_TOUCH_LOGE("tsm12m init fail!!!");
        return OPRT_COM_ERROR;
    }
    tkl_system_delay(1);

    touch_into_sleep_mode();
    touch_sleep_state = TRUE;

    __touch_irq_config();

    TDD_TOUCH_LOGI("touch chip init enhanced ok");
    return OPRT_OK;
}

OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T)
{
    touch_sched_event_handler(TOUCH_INTO_SLEEP_EVENT, NULL);
    return OPRT_OK;
}

OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T)
{
    return tdd_touch_sched_event_send_only_evt(TOUCH_EXIT_SLEEP_EVENT);
}

OPERATE_RET tdd_touch_set_unified_sensitivity(UINT8_T sensitivity)
{
    UINT8_T set_param = sensitivity;
    tdd_touch_sched_event_post_with_data(TOUCH_UNIFIED_MODIFY_SENSITIVITY_EVENT, &set_param, 1);
}

