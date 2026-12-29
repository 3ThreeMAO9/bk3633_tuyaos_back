/**
 * @file custom_app_button_sensor.c
 * @brief This is custom_app_button_sensor file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_BUTTON_SENSOR_MODULE)
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"
#include "pcba_test_protocol.h"
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_include.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define LOCAL_RESET_FACTORY_TIMER_PERIOD        ( 3000 )
#define ELECTRONIC_ANTI_LOCK_TIMER_PERIOD       ( 2000 )

// 开锁后门磁低电平(未推门)持续 5s 自动上锁：每 1s 轮询一次门磁电平
#define DOOR_OPEN_CHECK_PERIOD_MS               ( 1000 )
#define DOOR_OPEN_LOW_LEVEL_HOLD_CNT            ( 5 )   //!< 连续低电平拍数(5*1s=5s)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T bs_timer_cb_local_reset_factory(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID local_reset_factory_timer_handle = NULL;

#if (configSUPPORT_ELECT_ANTILOCK)
STATIC VOID_T bs_timer_cb_electronic_anti_lock(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID electronic_anti_lock_timer_handle = NULL;
#endif

// 开锁后门磁低电平(未推门)持续 5s 自动上锁
STATIC VOID_T bs_timer_cb_door_open_check(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID door_open_check_timer_handle = NULL;
STATIC UINT8_T s_door_open_low_cnt = 0;   //!< 门磁连续低电平计数

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T local_reset_factory_timer_reset(UINT32_T tick)
{
    if (local_reset_factory_timer_handle == NULL) {
        tal_sw_timer_create(bs_timer_cb_local_reset_factory, NULL, &local_reset_factory_timer_handle);
    }

    if (local_reset_factory_timer_handle == NULL) {
        global_err_log_info("create local reset factory timer failed");
        return;
    }

    tal_sw_timer_start(local_reset_factory_timer_handle, tick, TAL_TIMER_ONCE);
}

STATIC VOID_T local_reset_factory_timer_stop(VOID_T)
{
    if (local_reset_factory_timer_handle != NULL) {
        tal_sw_timer_stop(local_reset_factory_timer_handle);
        tal_sw_timer_delete(local_reset_factory_timer_handle);
        local_reset_factory_timer_handle = NULL;
    }
}

STATIC VOID_T bs_timer_cb_local_reset_factory(TIMER_ID timer_id, VOID_T *arg)
{
    if (tdl_bs_ops.get_state(BUTTON_SNESOR_FUNCTION) == 0) {//todo
        app_lock_log_info("send local reset factory event");
#if (configSUPORT_SLEEP_MODE)
        dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif
        tbl_lock_trigger_enter_local_reset_factory_status();
    }
//     else if(tdl_bs_ops.get_state(BUTTON_SENSOR_FRONT_HANDLE) == 0)
//     {
// #if (configSUPORT_SLEEP_MODE)
//         dev_lp_mgr_ops.wakeup_handler(TRUE);
// #endif
//         tbl_lock_local_cal_motor_direction();
//     }
    else if(tdl_bs_ops.get_state(BUTTON_SENSOR_BACK_HANDLE) == 0)
    {
        tbl_lock_lock_motor_control(CLOSE_LOCK_HALL);
    }
}

#if (configSUPPORT_ELECT_ANTILOCK)
STATIC VOID_T electronic_anti_lock_timer_reset(VOID_T)
{
    if (electronic_anti_lock_timer_handle == NULL) {
        tal_sw_timer_create(bs_timer_cb_electronic_anti_lock, NULL, &electronic_anti_lock_timer_handle);
    }

    if (electronic_anti_lock_timer_handle == NULL) {
        global_err_log_info("create electronic anti lock timer failed");
        return;
    }

    tal_sw_timer_start(electronic_anti_lock_timer_handle, ELECTRONIC_ANTI_LOCK_TIMER_PERIOD, TAL_TIMER_ONCE);
}

STATIC VOID_T electronic_anti_lock_timer_stop(VOID_T)
{
    if (electronic_anti_lock_timer_handle != NULL) {
        tal_sw_timer_stop(electronic_anti_lock_timer_handle);
        tal_sw_timer_delete(electronic_anti_lock_timer_handle);
        electronic_anti_lock_timer_handle = NULL;
    }
}

STATIC VOID_T bs_timer_cb_electronic_anti_lock(TIMER_ID timer_id, VOID_T *arg)
{
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_ELECTRIC_ANTI_LOCK) == 0) {
        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_BUTTON_SENSOR,
            .sub_evt = BS_SUB_EVT_ELECTRIC_ANTI_PRESSED,
        };

        tuya_smartlock_event_send(&event);
    }
}
#endif

// ---- 开锁后门磁低电平(未推门)持续 5s 自动上锁 ----
// 场景：开锁成功后机械锁芯已开，但门没推开(门磁仍低电平)。
//       5s 后自动关锁，避免锁开着但人没进去。
// 停止条件：门磁变高电平(已推门) / 已上锁 / 电机在转动。
STATIC VOID_T door_open_check_timer_reset(VOID_T)
{
    if (door_open_check_timer_handle == NULL) {
        tal_sw_timer_create(bs_timer_cb_door_open_check, NULL, &door_open_check_timer_handle);
    }

    if (door_open_check_timer_handle == NULL) {
        global_err_log_info("create door open check timer failed");
        return;
    }

    s_door_open_low_cnt = 0;
    tal_sw_timer_start(door_open_check_timer_handle, DOOR_OPEN_CHECK_PERIOD_MS, TAL_TIMER_CYCLE);
}

STATIC VOID_T door_open_check_timer_stop(VOID_T)
{
    if (door_open_check_timer_handle != NULL) {
        tal_sw_timer_stop(door_open_check_timer_handle);
        tal_sw_timer_delete(door_open_check_timer_handle);
        door_open_check_timer_handle = NULL;
    }
    s_door_open_low_cnt = 0;
}

STATIC VOID_T bs_timer_cb_door_open_check(TIMER_ID timer_id, VOID_T *arg)
{
    // 电机正在转动时不检查，避免干扰
    if (tdl_motor_ops.get_speed() != 0) {
        return;
    }

    // 锁已经上锁了(不再是开锁状态)，停止检查
    if (tysl_app_mgt_data.lock_stu.bits1.already_unlock == 0) {
        door_open_check_timer_stop();
        return;
    }

    INT32_T level = tdl_bs_ops.get_state(BUTTON_SENSOR_BACK_HANDLE);
    if (level == 0) {
        // 门磁低电平：门没推开，累计
        if (s_door_open_low_cnt < 0xFF) {
            s_door_open_low_cnt++;
        }
        app_lock_log_info("door open check, low level cnt[%d]", s_door_open_low_cnt);
        if (s_door_open_low_cnt >= DOOR_OPEN_LOW_LEVEL_HOLD_CNT) {
            app_lock_log_info("door not opened for 5s, auto close lock");
            door_open_check_timer_stop();
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif
            tbl_lock_lock_motor_control(CLOSE_LOCK_KEEP);
        }
    } else {
        // 门磁高电平：门已推开，停止检查，等下次开锁再启动
        app_lock_log_info("door opened, stop auto close check");
        door_open_check_timer_stop();
    }
}

// 开锁成功后由 interactive_user_auth_success 调用，启动门磁低电平检查
VOID_T custom_app_door_open_check_start(VOID_T)
{
    // 仅在开锁状态下启动，避免关锁后误触发
    if (tysl_app_mgt_data.lock_stu.bits1.already_unlock == 0) {
        return;
    }
    app_lock_log_info("door open check start");
    door_open_check_timer_reset();
}

// 关锁成功后由 interactive_close_lock_success 调用，停止门磁低电平检查
VOID_T custom_app_door_open_check_stop(VOID_T)
{
    door_open_check_timer_stop();
}

VOID_T tbl_lock_button_sensor_event_handler(smartlock_evt_param_t *event)
{
#if (BUTTON_SENSOR_CHILD_LOCK || BUTTON_SENSOR_MACHINE_ANTI_LOCK || LATCH_TYPE_WITH_BUTTON_SENSOR)
    UINT8_T dp_data[4] = {0};
#endif

#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    if (event->sub_evt == BS_SUB_EVT_MSG) {
        bs_msg_t *button_sensor_msg = (bs_msg_t *)&(event->button_sensor_msg);
        app_lock_log_info("rcv button sensor, bs_id->[%d] stu->[%d]", button_sensor_msg->pin_no, button_sensor_msg->button_action);

        /* PCBA产测: set/reset/门磁 任何动作都拦截, 不执行原有功能
         * - 产测+按键测试激活: PUSH(set/reset)或电平变化(门磁)时上报event_id + 播放SOUND_OPERATE_SUCCESS
         * - 其他任何状态: 静默丢弃, 无上报、无声光、无配网/电机/门磁功能 */
        {
            UINT8_T event_id = 0;
            BOOL_T  is_pcba_pin = FALSE;
            switch (button_sensor_msg->pin_no) {
                case BUTTON_SNESOR_FUNCTION:        /* button 1 = set键 */
                    is_pcba_pin = TRUE;
                    if (button_sensor_msg->button_action == BUTTON_PUSH) event_id = 0x01;
                    break;
                case BUTTON_SENSOR_FRONT_HANDLE:    /* button 2 = reset键 */
                    is_pcba_pin = TRUE;
                    if (button_sensor_msg->button_action == BUTTON_PUSH) event_id = 0x02;
                    break;
                case BUTTON_SENSOR_BACK_HANDLE:     /* button 3 = 门磁 */
                    is_pcba_pin = TRUE;
                    event_id = 0x03;               /* 门磁电平变化即上报 */
                    break;
                default:
                    break;
            }
            if (is_pcba_pin) {
                if (event_id != 0 && pcba_test_is_active() && pcba_test_button_test_active()) {
                    pcba_test_button_report(event_id);
                    tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 1);
                }
                return;  /* 拦截实际功能(配网/电机/门磁自动上锁/声光等) */
            }
        }

//         switch (button_sensor_msg->pin_no) {
// #if (BUTTON_SENSOR_TAMPER)
//             case BUTTON_SENSOR_TAMPER: {
//                 /*if button tamper is pulled(actually released) event */
//                 if (button_sensor_msg->button_action == BUTTON_RELEASE) {

//                 } else if (button_sensor_msg->button_action == BUTTON_PUSH) {
//                     if ((!tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_stu) && (tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_func)) {
//                         app_lock_log_info("button sensor tamper alarm occured");
//                         loop_alarm_stu_clear_cb();
//                         tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_stu = TRUE;

//                         uint8_t alarm_stu = TRUE;
//                         tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_TAMPER_ALARM_STU_ADDR, &alarm_stu, 1);

//                         tbl_lock_record_push_alarm_record(ALARM_TAMPER_ALARM);
//                         interactive_alarm_tamper_switch_broken();
//                     }
//                 }
//             } break;
// #endif

// #if (BUTTON_SNESOR_FUNCTION)
//             case BUTTON_SNESOR_FUNCTION: {
//                 /* trigger start adv by key */
//                 if (button_sensor_msg->button_action == BUTTON_PUSH) {
//                     tdl_voice_ops.playback_sound(SOUND_KEY_PRESS, 1);
//                     local_reset_factory_timer_reset(5000);
//                 } else if (button_sensor_msg->button_action == BUTTON_RELEASE) {
//                     local_reset_factory_timer_stop();

//                     /* current status is local reset factory, so binding ignore */
//                     if (tysl_app_mgt_data.local_reset_factory_stage == KEY_LONG_PRESSED || \
//                         tysl_app_mgt_data.local_reset_factory_stage == ADMIN_PERMIT_AUTH) {
//                         app_lock_log_info("local reset factory stage: %d", tysl_app_mgt_data.local_reset_factory_stage);
//                         return;
//                     }

//                     tbl_lock_trigger_enter_binding_network_status();
//                 }
//             } break;
// #endif

// #if (BUTTON_SENSOR_FRONT_HANDLE)
//             case BUTTON_SENSOR_FRONT_HANDLE: {
//                 if (button_sensor_msg->button_action == BUTTON_PUSH) {
//                     //local_reset_factory_timer_reset(3000);
//                     tdl_voice_ops.playback_sound(SOUND_KEY_PRESS, 1);
//                 } else if (button_sensor_msg->button_action == BUTTON_RELEASE) {
//                     local_reset_factory_timer_stop();
//                     extern uint8_t cal_motor_step;
//                     if(cal_motor_step)return;
//                     //tbl_lock_lock_motor_control(OPEN_LOCK_KEEP);
//                     tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_KEEP, AUTHENTICATION_TYPE_INSIDE_HANDLE, 0xffff);
//                 }
//             } break;
// #endif

// #if (BUTTON_SENSOR_BACK_HANDLE)
//             case BUTTON_SENSOR_BACK_HANDLE: {
//                 if (button_sensor_msg->button_action == BUTTON_PUSH) {
//                     if(tdl_motor_ops.get_speed()==0)
//                     {
//                         local_reset_factory_timer_reset(2000);
//                         tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 1);    
//                     }
//                 } else if (button_sensor_msg->button_action == BUTTON_RELEASE) {
//                     local_reset_factory_timer_stop();
//                 }
// //                if(tdl_motor_ops.get_speed()==0)
// //                {
// //                    dp_data[0] = (button_sensor_msg->button_action == BUTTON_PUSH) ? (DOOR_STU_CLOSED): (DOOR_STU_OPENED);
// //                    tbl_lock_dp_object_report(TUYA_DP_STATUS_DOOR_STU, DT_ENUM, dp_data, 1);//
// //                }
//             } break;
// #endif

// #if (BUTTON_SENSOR_CHILD_LOCK)
//             case BUTTON_SENSOR_CHILD_LOCK: {
//                 /* For example, sync latch state to app */
//                 dp_data[0] = (button_sensor_msg->button_action == BUTTON_RELEASE) ? (TRUE) : (FALSE);
//                 tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_CHILD_LOCK_STU, DT_BOOL, dp_data, 1);
//             } break;
// #endif

// #if (BUTTON_SENSOR_DOORBELL)
//             case BUTTON_SENSOR_DOORBELL: {
//                 tbl_lock_doorbell_call_handler();
//             } break;
// #endif

// #if (BUTTON_SENSOR_MACHINE_ANTI_LOCK && configSUPPORT_MECHANICAL_ANTILOCK)
//             case BUTTON_SENSOR_MACHINE_ANTI_LOCK: {
//                 /* For example, sync indoor machine anti lock state to app */
//                 dp_data[0] = (button_sensor_msg->button_action == BUTTON_PUSH) ? (TRUE) : (FALSE);
//                 tysl_app_mgt_data.mechanical_anti_lock_stu = dp_data[0];
//                 tysl_app_mgt_data.lock_stu.bits1.safety_tongue_stu = TRUE;

//                 tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_INDOOR_ANTI_LOCK_STU, DT_BOOL, dp_data, 1);
//             } break;
// #endif

// #if (BUTTON_SENSOR_ELECTRIC_ANTI_LOCK && configSUPPORT_ELECT_ANTILOCK)
//             case BUTTON_SENSOR_ELECTRIC_ANTI_LOCK: {
//                 if (button_sensor_msg->button_action == BUTTON_PUSH) {
//                     electronic_anti_lock_timer_reset();
//                 } else if (button_sensor_msg->button_action == BUTTON_RELEASE) {
//                     electronic_anti_lock_timer_stop();
//                 }
//             } break;
// #endif

// #if (LATCH_TYPE_WITH_BUTTON_SENSOR)
// #if (BUTTON_SENSOR_MAIN_LATCH_TONGUE)
//             case BUTTON_SENSOR_MAIN_LATCH_TONGUE: {
//                 /* For example, sync main latch state to app */
//                 dp_data[0] = (button_sensor_msg->button_action == BUTTON_RELEASE) ? (TRUE) : (FALSE);
//                 tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_LIFT_LATCH_STU, DT_BOOL, dp_data, 1);
//             } break;
// #endif

// #if (BUTTON_SENSOR_OBLIQUE_TONGUE)
//             case BUTTON_SENSOR_OBLIQUE_TONGUE: {
//             } break;
// #endif

// #if (BUTTON_SENSOR_TRIANGLE_TONGUE)
//             case BUTTON_SENSOR_TRIANGLE_TONGUE: {
//                 /* For example, sync latch state to app */
//                 dp_data[0] = (button_sensor_msg->button_action == BUTTON_PUSH) ? (DOOR_STU_CLOSED): (DOOR_STU_OPENED);
//                 tbl_lock_dp_object_report(TUYA_DP_STATUS_DOOR_STU, DT_ENUM, dp_data, 1);//
//             } break;
// #endif

// #if (BUTTON_SENSOR_SAFETY_TONGUE)
//             case BUTTON_SENSOR_SAFETY_TONGUE: {
//                 /* For example, sync latch state to app */
//                 dp_data[0] = (button_sensor_msg->button_action == BUTTON_RELEASE) ? (TRUE) : (FALSE);
//                 tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_SAFETY_TONGUE_STU, DT_BOOL, dp_data, 1);
//             } break;
// #endif

// #if (BUTTON_SENSOR_MECHANICAL_KEY)
//             case BUTTON_SENSOR_MECHANICAL_KEY: {
//                 /* For example, push mechanical key unlock record */
//                 if (button_sensor_msg->button_action == BUTTON_PUSH)
//                     tbl_lock_record_push_auth_record(0xFF, AUTHENTICATION_TYPE_MECHANICAL_KEY, 0);
//             } break;
// #endif
// #endif // (LATCH_TYPE_WITH_BUTTON_SENSOR)

//             default:
//                 break;
//         }
//     } else if (event->sub_evt == BS_SUB_EVT_ELECTRIC_ANTI_PRESSED) {
// #if (configSUPPORT_ELECT_ANTILOCK)
//         UINT8_T anti_lock_stu = !tysl_app_mgt_data.electric_anti_lock_stu;

//         tbl_lock_settings_elec_anti_lock_mode(anti_lock_stu);

//         if (anti_lock_stu) {
//             interactive_electronic_anti_lock_opened();
//         } else {
//             interactive_electronic_anti_lock_closed();
//         }
// #endif
//     }
}

#if (!configPDL_SIMULATOR_ENABLE)
OPERATE_RET tbl_lock_button_sensor_pwrup_check_state(VOID_T)
{
    /* Tamper switch pending */
#if (BUTTON_SENSOR_TAMPER)
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_TAMPER) == BUTTON_RELEASE) {
        // TODO .. YOUR JOBS
    }
#endif

#if (BUTTON_SENSOR_MACHINE_ANTI_LOCK && configSUPPORT_MECHANICAL_ANTILOCK)
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_MACHINE_ANTI_LOCK) == BUTTON_RELEASE) {
        tysl_app_mgt_data.mechanical_anti_lock_stu = TRUE;
    }
#endif

    /* latch type is signal detection, power-up check all latch signal state */
#if (LATCH_TYPE_WITH_BUTTON_SENSOR)
#if (BUTTON_SENSOR_SAFETY_TONGUE)
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_SAFETY_TONGUE) == BUTTON_RELEASE) {
        tysl_app_mgt_data.lock_stu.bits1.safety_tongue_stu = TRUE;
        // TODO .. YOUR JOBS
    }
#endif

#if (BUTTON_SENSOR_MAIN_LATCH_TONGUE)
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_MAIN_LATCH_TONGUE) == BUTTON_RELEASE) {
        // TODO .. YOUR JOBS
    }
#endif
#endif

#if (LATCH_TYPE_WITH_BUTTON_SENSOR)
    // TODO .. YOUR JOBS
#endif

    return OPRT_OK;
}
#endif

INT32_T tbl_lock_button_sensor_init(VOID_T)
{
    return OPRT_OK;
}

#endif // (configUSE_BUTTON_SENSOR_MODULE)

