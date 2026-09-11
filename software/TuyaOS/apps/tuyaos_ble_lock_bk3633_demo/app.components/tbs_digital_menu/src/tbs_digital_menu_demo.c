/**
 * @file tbs_digital_menu_demo.c
 * @brief This is tbs_digital_menu_demo file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbs_digital_menu_demo.h"
#include "tbl_lock_include.h"

#if 0

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/********************************************************
1.MENU_LIST_ID_ADD_USER
2.RESET_FACTORY
3.NETWORK_PAIR

****************************************************/
#define MENU_NODES_COUNT    3

#define MENU_LIST_ID_ADD_USER                    0X1    //!<
#define MENU_LIST_ID_RESET_FACTORY               0X2    //!<
#define MENU_LIST_ID_NETWORK_PAIR                0X3    //!<

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T demo_page_device_reset_factory(VOID_T* menu_run_info);
STATIC VOID_T demo_page_device_pair_network(VOID_T* menu_run_info);

TUYA_WEAK_ATTRIBUTE const menu_node_t MenuNodes_demo[MENU_NODES_COUNT] = {

    {MENU_ID_ADD_USER,                  MENU_LIST_ID_ADD_USER,                  SOUND_ADD_USER,                NULL},
    {MENU_ID_RESET_FACTORY,             MENU_LIST_ID_RESET_FACTORY,             SOUND_RESET_FACTORY_SETTING,   &demo_page_device_reset_factory},
    {MENU_ID_NETWORK_PAIR,              MENU_LIST_ID_NETWORK_PAIR,              SOUND_NETWORK_PAIR,            &demo_page_device_pair_network},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
VOID_T demo_page_device_reset_factory(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        tysl_app_log_info("page_device_reset_factory");
        menu_run_infos->set_start_stu = 1;

        if (menu_run_infos->quick_set_stu) {
            interactive_backlight_turn_on();
        }

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_RESET_FACTORY_SETTING, 0);
        interactive_broadcase_current_menu_msg(SOUND_PRESS_KEY_COMFIRM, 0);
        interactive_broadcase_current_menu_msg(SOUND_PRESS_KEY_CANCEL, 0);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        tbs_menu_return_previous_menu(menu_run_infos);
    } else if (menu_run_infos->key_code == KEYCODE_MENU_OK) {
        tbl_lock_pwd_touch_panel_sleep_immediately();
        tbl_lock_send_local_reset_factory_event();
    }
}

VOID_T demo_page_device_pair_network(VOID_T* menu_run_info)
{
    UINT32_T binding_time_period;

    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        tysl_app_log_info("page_device_pair_network");

        menu_run_infos->set_start_stu = 1;
        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_NETWORK_PAIR, 0);
        interactive_broadcase_current_menu_msg(SOUND_PRESS_KEY_CANCEL, 0);
        if (0 != tbl_lock_trigger_enter_binding_network_status()) {
            tbs_menu_esc_current_menu(MENU_RETURN_PRE);
            return;
        }

        binding_time_period = TUYA_APP_BINDING_TIMEOUT_PERIOD + 2000;

        tbl_lock_pwd_delay_sleep_timer_reset(binding_time_period);
        tbs_menu_exit_menu_timer_reset(binding_time_period);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        smartlock_evt_param_t post_evt;
        post_evt.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
        post_evt.sub_evt = COMMON_SUB_EVT_BINDING_STOP;
        tuya_smartlock_event_send(&post_evt);

        tbs_menu_return_previous_menu(menu_run_infos);
    }
}

#endif

