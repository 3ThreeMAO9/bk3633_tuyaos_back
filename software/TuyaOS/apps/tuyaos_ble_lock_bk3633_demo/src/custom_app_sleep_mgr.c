/**
 * @file custom_app_sleep_mgr.c
 * @brief This is custom_app_sleep_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "app_config.h"
#include "board_config.h"
#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
//tal system
#include "tal_sleep.h"
#include "tal_ota.h"
#include "tal_system.h"
#include "tal_log.h"
#include "tal_sw_timer.h"
//tal driver
#include "tal_rtc.h"
#include "tal_uart.h"
#include "tal_flash.h"
#include "tal_adc.h"
#include "tal_gpio.h"
#include "tal_pwm.h"
#include "tal_spi.h"
#include "tal_i2c.h"
#include "tal_watchdog.h"
//tal bluetooth
#include "tal_bluetooth.h"

#include "tdl_lock_port.h"
#include "tbl_lock_button_sensor.h"
#include "tbl_lock_comm.h"
#include "tbl_lock_operate_lock.h"
#include "custom_app_product_test.h"
#include "custom_app_lighting_mgr.h"
#include "pcba_test_protocol.h"
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_include.h"
#endif

#if (configSUPORT_SLEEP_MODE)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TUYA_PM_LOG_ENABLE      ( 1 )

#if (TUYA_PM_LOG_ENABLE)
#define tuya_pm_log(...)                TAL_PR_INFO(__VA_ARGS__)
#define tuya_pm_log_hexdump(...)        TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
#define tuya_pm_log(...)
#define tuya_pm_log_hexdump(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern BOOL_T ctrl_allow_enter_lp_mode;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
BOOL_T lp_mgr_sleep_allowed_check(VOID_T)
{
#if (HOMEKEY_ACCESS_ENABLE && HOMEKEY_TRANSACTION_DEBUG_MODE)
    if (!ctrl_allow_enter_lp_mode) {
        tuya_pm_log("human ctrl not allowed");
        return FALSE;
    }
#endif

    if (FALSE == tuya_ble_sleep_allowed_check()) {
        tuya_pm_log("sleep not allowed: scheduler");
        return FALSE;
    }

#if (configUSE_M2M_MODULE && TUYA_M2M_OTA_ENABLE)
    if (M2M_OTA_STATUS_NONE != tuya_m2m_ota_get_status()) {
        tuya_pm_log("sleep not allowed: ota");
        return FALSE;
    }
#endif

#if (configUSE_VOICE_MODULE)
    if (0 != tdl_voice_ops.get_current_status(NULL)) {
        tuya_pm_log("sleep not allowed: voice");
        return FALSE;
    }
#endif

#if (configUSE_LIGHT_MODULE)
    if (FALSE != custom_app_light_get_light_stu()) {
        tuya_pm_log("sleep not allowed: lighting");
        return FALSE;
    }
#endif

#if (configFTM_ENABLED)
    if (FALSE != tuya_product_test_entry_status_get()) {
        tuya_pm_log("sleep not allowed: ftm");
        return FALSE;
    }
#endif

    /* PCBA产测模式: 阻止自动休眠 */
    if (pcba_test_is_active()) {
        tuya_pm_log("sleep not allowed: pcba test");
        return FALSE;
    }

#if (configUSE_FP_MODULE)
    if (FALSE != tdl_lock_fp_ops.get_uart_stu()) {
        tuya_pm_log("sleep not allowed: fp");
        return FALSE;
    }
#endif

#if (configUSE_M2M_MODULE)
#if (!TUYA_M2M_LOW_POWER_DEV && !TUYA_M2M_PWR_SUPPLY_ALWAYS_ON)
    if (FALSE != tdl_m2m_ctrl_ops.uart.get_stu()) {
        tuya_pm_log("sleep not allowed: m2m");
        return FALSE;
    }
#endif

#if (TUYA_M2M_LOW_POWER_DEV && TUYA_M2M_WAKEUP_MODE == TUYA_M2M_WAKEUP_PEER_BY_GPIO)
    if (FALSE != tdl_m2m_ctrl_ops.gpio.get_wakeup_mcu_pin_stu()) {
        tuya_pm_log("sleep not allowed: m2m");
        return FALSE;
    }
#endif

    #if (M2M_MATTER_OVER_THREAD_MODULE)
    if (FALSE != tdd_m2m_get_uart_communicate_stu()) {
        tuya_pm_log("sleep not allowed: m2m");
        return FALSE;
    }
    #endif
#endif

#if (configSUPPORT_LOCAL_TEST)
    if (FALSE != tbl_lock_get_factory_test_stu()) {
        tuya_pm_log("sleep not allowed: local ftm");
        return FALSE;
    }
#endif
    extern uint8_t cal_motor_step;
    if(cal_motor_step){
        tuya_pm_log("sleep not allowed: cal_motor_step");
        return FALSE;
    }

    // 电机正在动作时绝不允许休眠。
    // 休眠会挂起软件定时器与角度采集，电机就失去"按角度到位停止"和"超时停止"
    // 的依据，只能等下一次唤醒才被制动。现场表现为：网关下发开锁后打印立刻出来
    // (motor start)，但锁要几十秒后才真正动作。
    if (tdl_motor_ops.get_speed() != 0) {
        tuya_pm_log("sleep not allowed: motor running");
        return FALSE;
    }

    // 手动开关锁动作进行中(含刚出现位移、正在确认的阶段)：此刻休眠会 deinit 角度 ADC
    // 并挂起采样，行程被切成两段，现场表现为"拧着拧着就不识别了/行程很小"。
    if (tbl_lock_manual_angle_active()) {
        tuya_pm_log("sleep not allowed: manual operation");
        return FALSE;
    }

#if (configUSE_BLE_MODULE && configLOCK_BLE_CONTINUE_ADV_MODE)
    // 休眠前确认广播已经在跑；没跑就在这里(CPU 仍运行)拉起广播并推迟休眠。
    // 不能在即将 tal_cpu_allow_sleep() 的最后一步下发广播命令，否则命令链被截断，
    // 唤醒后 create 返回 0x9C 且无重试，设备永久无广播。
    if (FALSE == tbl_lock_ble_sleep_adv_prepare()) {
        tuya_pm_log("sleep not allowed: ble adv not running");
        return FALSE;
    }
#endif

    return TRUE;
}
extern VOID_T motor_rotate_measure_mag_angle_timer_reset(UINT32_T ticks);
OPERATE_RET lp_mgr_enter_sleep_prepare_handler(VOID_T)//
{
    extern VOID_T angle_dump_raw(const CHAR_T *tag);
    // tdd_nfc_exit_lpcd_mode();

    // !< The system will enter sleep mode after this function called.
    // !< user needs to shut down peripherals to reduce power consumption.
    // 休眠前再采一次角度并打印原始ADC，用于和唤醒后的采样对比(判断是否漂移/台阶)
    (VOID_T)tdl_angle_adc_ops.get_angle_vol();
    angle_dump_raw("sleep-before");
    // 记录休眠前的4路ADC快照，唤醒后用它判断角度跳变是量化噪声还是真的被拧动
    tbl_lock_manual_angle_on_sleep();
#if (!DEV_ROLE_AS_FITTING)
    tdl_motor_ops.sleep();
#endif

#if (configUSE_BUTTON_SENSOR_MODULE)
    tdl_bs_ops.into_sleep();
#endif
// #if (configUSE_PWD_MODULE)
//     tdl_touch_ops.sleep();
// #endif
    tdl_lighting_ops.into_sleep();
    tdl_vbat_adc_ops.deinit();
    tdl_angle_adc_ops.deinit();
#if (configUSE_VOICE_MODULE)
    tdl_voice_ops.deinit();
#endif
// #if (configUSE_NFC_MODULE)
//     tdl_nfc_ops.into_sleep();
// #endif
    tuya_pm_log("sleep prepare: motor[%d] manual[%d] adv[%d] conn[%d]", 
                tdl_motor_ops.get_speed(), tbl_lock_manual_angle_active(),
                tal_ble_advertising_is_started(), tal_ble_conn_num_get());

    /* PCBA产测: P16从UART RX切为GPIO下降沿唤醒 */
    extern VOID_T pcba_test_sleep_prepare(VOID_T);
    pcba_test_sleep_prepare();

    tuya_pm_log("==> lp mgr into sleep");
    return OPRT_OK;
}

OPERATE_RET lp_mgr_exit_sleep_prepare_handler(VOID_T)//
{
    tdl_lighting_ops.exit_sleep();
// #if (configUSE_PWD_MODULE)
//     tdl_touch_ops.wakup();
// #endif
// #if (configUSE_NFC_MODULE)
//     tdl_nfc_ops.exit_sleep();
// #endif
#if (configUSE_VOICE_MODULE)
    tdl_voice_ops.init();
#endif
#if (configUSE_BUTTON_SENSOR_MODULE)
    tdl_bs_ops.exit_sleep();
    tbl_lock_button_sensor_pwrup_check_state();
#endif

    // add other driver wakeup port ...
    // 唤醒后立刻采一次角度并打印原始ADC，与 sleep-before 对比
    extern VOID_T angle_dump_raw(const CHAR_T *tag);
    (VOID_T)tdl_angle_adc_ops.get_angle_vol();
    angle_dump_raw("sleep-after");
    // 唤醒第一拍启用ADC变化量门槛，过滤重新采样产生的 8~18 度假跳变
    tbl_lock_manual_angle_on_wakeup();

    /* PCBA产测: 唤醒后P16从GPIO切回UART1 RX */
    extern OPERATE_RET pcba_test_uart_wakeup_restore(VOID_T);
    pcba_test_uart_wakeup_restore();

    tuya_pm_log("==> lp mgr exit sleep");
    return OPRT_OK;
}

#endif

