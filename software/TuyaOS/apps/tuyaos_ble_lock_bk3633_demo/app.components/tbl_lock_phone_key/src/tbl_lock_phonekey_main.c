/**
 * @file tbl_lock_phonekey_main.c
 * @brief This is tbl_lock_phonekey_main file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "app_config.h"

#if (configUSE_PHONEKEY_MODULE)
#include "tbl_lock_phonekey_main.h"
#include "tbl_lock_phonekey_include.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (!IS_INTEGRATED_WITH_LOCK_SDK)
lock_app_mgt_type tysl_app_mgt_data = {0};
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

OPERATE_RET tbl_lock_ekeys_pk_match_err_handler(BOOL_T beep_stu)
{
    tbl_lock_log_info("phone key ekeys match err handler");
    tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_PHONEKEY, 0, 0);

    if (!tysl_app_mgt_data.lock_stu.bits1.phonekey_locked) {
        if (beep_stu) {
            interactive_user_auth_failed();
        }
    } else {
        interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_PHONEKEY);
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_init(VOID_T)
{
    extern OPERATE_RET tbl_lock_phonekey_tag_info_init(VOID_T);
    tbl_lock_phonekey_tag_info_init();
    return OPRT_OK;
}

OPERATE_RET tbl_phonekey_send_msg_to_application(VOID_T)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_PHONEKEY;
    event.sub_evt = PHONEKEY_SUB_EVT_MSG;
    return tuya_smartlock_event_send(&event);
}

VOID_T tbl_lock_phonekey_event_handler(VOID_T *event)
{
    smartlock_evt_param_t *phonekey_evt = (smartlock_evt_param_t *)(event);

    switch (phonekey_evt->sub_evt) {
        case PHONEKEY_SUB_EVT_UNLOCK_MSG: {
            phonekey_msg_t *phonekey_report = (phonekey_msg_t *)(&phonekey_evt->phonekey_msg);
            INT32_T phonekey_match_result = -1;
            UINT16_T ekeys_sn;

            tbl_lock_log_info("phonekey value: 0x%x, user_id: %d, admin: %d", phonekey_report->phonekey_value, phonekey_report->user_id, phonekey_report->admin_stu);

            if (tysl_app_mgt_data.lock_stu.bits1.phonekey_unusable || tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable) {
                tbl_lock_log_info("phonekey unusable");
                return;
            } else if (tysl_app_mgt_data.lock_stu.bits1.phonekey_locked || tysl_app_mgt_data.lock_stu.bits1.ekeys_locked) {
                tbl_lock_log_info("phonekey locked");
                interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_PHONEKEY);
                tbl_lock_phonekey_beacon_response(PK_UNLOCK_EKEYS_LOCKING, phonekey_report->user_id, phonekey_report->admin_stu);
                return;
            } else if (OPRT_OK != tbl_lock_already_unlock_pending_handler(OPEN_LOCK_TYPE_PHONEKEY)) {
                tbl_lock_phonekey_beacon_response(PK_UNLOCK_ALREADY_UNLOCK, phonekey_report->user_id, phonekey_report->admin_stu);
                return;
            }

            /* doorlock wakup. low power reminder interactive */
            tbl_lock_vbat_lowpower_led_indicate();

            phonekey_match_result = tbl_lock_ekeys_ekeys_match_directly(OPEN_LOCK_TYPE_PHONEKEY, phonekey_report->phonekey_value, 4, &ekeys_sn);
            if ((phonekey_report->operate_result == PHONEKEY_OPERATE_SUCCESS) && (phonekey_match_result >= 0)) {
                tbl_lock_phonekey_beacon_response(PK_UNLOCK_SUCCESS, phonekey_report->user_id, phonekey_report->admin_stu);
                tbl_lock_auth_success_open_doorlock_pending(AUTHENTICATION_TYPE_PHONEKEY, ekeys_sn);
            } else {
                UINT8_T err_code = PK_UNLOCK_FAIL;
                tbl_lock_log_info("phonekey match failed, result=%d", phonekey_match_result);

                tbl_lock_ekeys_pk_match_err_handler(TRUE);

                if (phonekey_match_result <= EKEYS_ATTR_TIME_SYNC_ERR \
                    && phonekey_match_result >= EKEYS_ATTR_PERIOD_END_TIME_ERR) {
                    err_code = PK_UNLOCK_EKEYS_TIMEOUT;
                }

                tbl_lock_phonekey_beacon_response(err_code, phonekey_report->user_id, phonekey_report->admin_stu);

    #if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
                tbl_lock_pwd_touch_panel_sleep_immediately();
    #endif
            }
        } break;

        case PHONEKEY_SUB_EVT_MSG: {
            tbl_lock_phonekey_nfc_being_detected_handler();
        } break;

        case PHONEKEY_SUB_EVT_BEACON_SCAN_TIMEOUT: {
            tbl_lock_ekeys_pk_match_err_handler(FALSE);
            tbl_lock_phonekey_beacon_scan_stop();
            if (nfc_tag_mgr_info.need_silent_state == 0) {
                tdl_phonekey_ops.silent_state_setting(FALSE);
            }
            nfc_tag_mgr_info.need_silent_state = 0;
        } break;

        case PHONEKEY_SUB_EVT_BEACON_SCAN_FINISH: {
            tbl_lock_phonekey_beacon_scan_stop();
            tbl_lock_phonekey_oprt_card_timer_reset(SILENT_CARD_MODE);
        } break;

        case PHONEKEY_SUB_EVT_FINISH_SILENT_CARD: {
            if (nfc_tag_mgr_info.need_silent_state == 0) {
                tdl_phonekey_ops.silent_state_setting(FALSE);
            }
            nfc_tag_mgr_info.need_silent_state = 0;
        } break;

        case PHONEKEY_SUB_EVT_CARD_READ_TIMEOUT: {
            if (nfc_tag_mgr_info.need_silent_state) {
                tdl_phonekey_ops.silent_state_setting(TRUE);
            }
            tbl_lock_phonekey_generate_secret_key(nfc_tag_mgr_info.rand_new, nfc_tag_mgr_info.randstr_new, nfc_tag_mgr_info.seckey_new);
            tdl_phonekey_ops.ndef_write_partial(nfc_tag_mgr_info.rand_offset, (UINT8_T *)nfc_tag_mgr_info.randstr_new, PKN_RAND_NUM_LEN*2);
            if (nfc_tag_mgr_info.need_silent_state) {
                tdl_phonekey_ops.silent_state_setting(TRUE);
                nfc_tag_mgr_info.need_silent_state = 0;
            }
        } break;

        default:
            tbl_lock_log_info("unknow phonekey sub evt");
        break;
    }
}

#endif // (configUSE_PHONEKEY_MODULE)

