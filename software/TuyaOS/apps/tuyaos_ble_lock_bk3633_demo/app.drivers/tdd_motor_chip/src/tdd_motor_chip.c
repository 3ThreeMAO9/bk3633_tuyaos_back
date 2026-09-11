/**
 * @file tdd_motor_chip.c
 * @brief This is tdd_motor_chip file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_motor_chip.h"
#include "tkl_gpio.h"
#include "tkl_adc.h"
#include "tkl_system.h"
#include "tal_sw_timer.h"
#include "tal_log.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_MOTOR_LOG_DEBUG_ENABLE      ( 0 )

#define TDD_MOTOR_LOGI(...)     TAL_PR_INFO(__VA_ARGS__)
#define TDD_MOTOR_LOGE(...)     TAL_PR_ERR(__VA_ARGS__)
#if (TDD_MOTOR_LOG_DEBUG_ENABLE != 0)
#define TDD_MOTOR_LOGD(...)     TAL_PR_DEBUG(__VA_ARGS__)
#else
#define TDD_MOTOR_LOGD(...)
#endif

#if (MODULE_TYPE_MOTOR_CHIP == MOTOR_CHIP_NORMAL)
#define MOTOR_PIN_BRAKE_VALUE   ( TUYA_GPIO_LEVEL_HIGH )
#elif (MODULE_TYPE_MOTOR_CHIP == MOTOR_CHIP_WITH_ENABLE)
#define MOTOR_PIN_BRAKE_VALUE   ( TUYA_GPIO_LEVEL_LOW ) //The chip do not support braking motor in fact
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT8_T motor_speed_status = 0;

#if (MOTOR_DRV_CURRENT_MEASURE)
CURRENT_MEASURE_CALC_CALLBACK motor_current_calculate_callback = NULL;
#endif

#if (LATCH_TYPE_DEADBOLT)
TUYA_GPIO_NUM_E dbs_pin_id_table[DBS_COUNTS] = {
    // Default 3 sensors, please modify according to actual conditions
    DBS_MOTOR_IDLE_PIN_ID,
    DBS_MOTOR_OPEN_PIN_ID,
    DBS_MOTOR_CLOSE_PIN_ID,
};

STATIC dbs_send_msg_to_app dbs_send_msg_to_app_cb = NULL;
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (LATCH_TYPE_DEADBOLT)
STATIC VOID_T tdd_dbs_irq_interrupt_handler(VOID_T *args);
#endif

STATIC VOID_T motor_soft_start_delay(UINT32_T tick/*unit:100us*/)
{       
    // t=200us *2 =400us = 0.4ms
    // pwm freq = 1/t = 2.5khz
    
    // TODO .. 
    //co_delay_100us(tick);
}

OPERATE_RET tdd_motor_forward(UINT8_T speed)
{
    if (speed > 100 || speed == 0)
        speed = 100;
    tkl_gpio_write(MOTOR_CURRENT_CTR_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    TDD_MOTOR_LOGD("motor forward, speed: %d", speed);

#if (MODULE_TYPE_MOTOR_CHIP == MOTOR_CHIP_NORMAL)
    tkl_gpio_write(MOTOR_EN_NM_PIN_ID, !TUYA_GPIO_LEVEL_HIGH);
#elif (MODULE_TYPE_MOTOR_CHIP == MOTOR_CHIP_WITH_ENABLE)
    tkl_gpio_write(MOTOR_EN_NM_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
#endif

#if (MOTOR_SOFT_START)
    for (INT32_T i=0; i<500; i++) {
        if (i%2 == 0)
            tkl_gpio_write(MOTOR_PH_NM_PIN_ID, TUYA_GPIO_LEVEL_LOW);
        else
            tkl_gpio_write(MOTOR_PH_NM_PIN_ID, TUYA_GPIO_LEVEL_HIGH);

        motor_soft_start_delay(2);
    }
#endif

    tkl_gpio_write(MOTOR_PH_NM_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    
    motor_speed_status = speed;
    return OPRT_OK;
}

OPERATE_RET tdd_motor_reverse(UINT8_T speed)
{
    if (speed > 100 || speed == 0)
        speed = 100;
    tkl_gpio_write(MOTOR_CURRENT_CTR_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    TDD_MOTOR_LOGD("motor reverse, speed: %d", speed);

    tkl_gpio_write(MOTOR_PH_NM_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    
#if (MOTOR_SOFT_START)
    for (INT32_T i=0; i<500; i++) {
        if (i%2 == 0)
            tkl_gpio_write(MOTOR_EN_NM_PIN_ID, TUYA_GPIO_LEVEL_LOW);
        else
            tkl_gpio_write(MOTOR_EN_NM_PIN_ID, TUYA_GPIO_LEVEL_HIGH);

        motor_soft_start_delay(2);
    }
#endif

#if (MODULE_TYPE_MOTOR_CHIP == MOTOR_CHIP_NORMAL)
    tkl_gpio_write(MOTOR_EN_NM_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
#elif (MODULE_TYPE_MOTOR_CHIP == MOTOR_CHIP_WITH_ENABLE)
    tkl_gpio_write(MOTOR_EN_NM_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
#endif 

    motor_speed_status = speed;
    return OPRT_OK;
}

OPERATE_RET tdd_motor_brake(VOID_T)
{
    TDD_MOTOR_LOGD("motor break");

    tkl_gpio_write(MOTOR_EN_NM_PIN_ID, MOTOR_PIN_BRAKE_VALUE);
    tkl_gpio_write(MOTOR_PH_NM_PIN_ID, MOTOR_PIN_BRAKE_VALUE);
    tkl_gpio_write(MOTOR_CURRENT_CTR_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    motor_speed_status = 0;
    return OPRT_OK;
}

OPERATE_RET tdd_motor_sleep(VOID_T)
{
    TDD_MOTOR_LOGD("motor sleep");
    tkl_gpio_write(MOTOR_EN_NM_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    tkl_gpio_write(MOTOR_PH_NM_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    tkl_gpio_write(MOTOR_CURRENT_CTR_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    motor_speed_status = 0;
    return OPRT_OK;
}

OPERATE_RET tdd_motor_drv_init(dbs_send_msg_to_app cb)
{
    /* motor pin config */
    TUYA_GPIO_BASE_CFG_T motor_gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_LOW,
    };

    tkl_gpio_init(MOTOR_EN_NM_PIN_ID, &motor_gpio_cfg);
    tkl_gpio_init(MOTOR_PH_NM_PIN_ID, &motor_gpio_cfg);
    tkl_gpio_init(MOTOR_CURRENT_CTR_PIN_ID, &motor_gpio_cfg);

    tkl_gpio_write(MOTOR_EN_NM_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    tkl_gpio_write(MOTOR_PH_NM_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    tkl_gpio_write(MOTOR_CURRENT_CTR_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    motor_speed_status = 0;

// #if (MOTOR_DRV_CURRENT_MEASURE)
//     TUYA_GPIO_BASE_CFG_T gpio_cfg = {
//         .mode = TUYA_GPIO_HIGH_IMPEDANCE,
//         .direct = TUYA_GPIO_INPUT,
//         .level = TUYA_GPIO_LEVEL_LOW,
//     };
//     tkl_gpio_init(MOTOR_ADC_PIN_ID, &gpio_cfg);
// #endif

#if (LATCH_TYPE_DEADBOLT)//霍尔
    TUYA_GPIO_IRQ_T dbs_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_RISE_FALL,
        .cb = tdd_dbs_irq_interrupt_handler,
        .arg = NULL,
    };

    TUYA_GPIO_BASE_CFG_T dbs_gpio_cfg = {
        .mode   = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };

    for (INT32_T i = 0; i < DBS_COUNTS; i++) {
        dbs_irq_cfg.arg = &dbs_pin_id_table[i]; //!< arg points to the address of the button sensor information

        tkl_gpio_init(dbs_pin_id_table[i], &dbs_gpio_cfg);
        tkl_gpio_irq_init(dbs_pin_id_table[i], &dbs_irq_cfg);
        tkl_gpio_irq_enable(dbs_pin_id_table[i]);
    }

    dbs_send_msg_to_app_cb = cb;
#endif
    TDD_MOTOR_LOGI("motor init ok");

#if 0
    for (UINT8_T i=0; i<10; i++) {
        tdd_motor_forward(100);
        tkl_system_delay(500);
        
        tdd_motor_brake();
        tkl_system_delay(500);
        
        tdd_motor_reverse(100);
        tkl_system_delay(500);
        
        tdd_motor_sleep();
        tkl_system_delay(500);
    }
#endif

    return OPRT_OK;
}

UINT8_T tdd_motor_get_speed(VOID_T)
{
    //range:0~100
    return motor_speed_status;
}

#if (MOTOR_DRV_CURRENT_MEASURE)
INT16_T tdd_motor_measure_current(CURRENT_MEASURE_CALC_CALLBACK cb)
{   
    INT32_T result;
    INT16_T current;
    
    // // init
    // TUYA_ADC_BASE_CFG_T adc_cfg = {
    //     .ch_nums = 1,
    //     .ch_list.data = (1<<MOTOR_ADC_CHANNEL),
    //     .width = 10,
    //     .type = TUYA_ADC_INNER_SAMPLE_VOL,
    // };
    // tkl_adc_init(TUYA_ADC_NUM_0, &adc_cfg);

    // // read adc
    // tkl_adc_read_single_channel(TUYA_ADC_NUM_0, MOTOR_ADC_CHANNEL, &result);

    // // calculate voltage and current.
    // if (cb != NULL) {
    //     current = cb(result);
    // } else {
    //     TDD_MOTOR_LOGE("is not registered convert current func");
    // }

    // // deinit
    // tkl_adc_deinit(TUYA_ADC_NUM_0);

    // TUYA_GPIO_BASE_CFG_T gpio_cfg = {
    //     .mode = TUYA_GPIO_HIGH_IMPEDANCE,
    //     .direct = TUYA_GPIO_INPUT,
    //     .level = TUYA_GPIO_LEVEL_LOW,
    // };
    // tkl_gpio_init(MOTOR_ADC_PIN_ID, &gpio_cfg);

    return current;
}
#endif

#if (LATCH_TYPE_DEADBOLT)
STATIC VOID_T tdd_dbs_irq_interrupt_handler(VOID_T *args)
{
    TUYA_GPIO_NUM_E *dbs = (TUYA_GPIO_NUM_E *)args;
    TUYA_GPIO_NUM_E pin_id = *dbs;
    UINT8_T pin_idx = 0xFF;

    TDD_MOTOR_LOGD("DBS irq, pin: %d", pin_id);

    for (INT32_T i = 0; i < DBS_COUNTS; i++) {
        if (pin_id == dbs_pin_id_table[i]) {
            pin_idx = i;
            break;
        }
    }

    if (pin_idx != 0xFF && dbs_send_msg_to_app_cb != NULL) {
        dbs_msg_t dbs_msg = {
            .pin_no = pin_idx,
        };
        dbs_send_msg_to_app_cb(&dbs_msg);
    }
}

INT16_T tdd_motor_get_sensor_state(UINT8_T sensor_id)
{
    TUYA_GPIO_LEVEL_E pin_state = TUYA_GPIO_LEVEL_NONE;

    if (sensor_id > DBS_COUNTS) {
        TDD_MOTOR_LOGE("get dbs state param err, dbs_id=[%d]", sensor_id);
        return OPRT_INVALID_PARM;
    }

    if (tkl_gpio_read(dbs_pin_id_table[sensor_id], &pin_state) != OPRT_OK) {
        TDD_MOTOR_LOGE("gpio read fail, dbs id: %d", sensor_id);
    }
    return pin_state;
}
#endif

