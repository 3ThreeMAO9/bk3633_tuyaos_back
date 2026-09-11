/**
 * @file tbl_lock_dp_parse_ble_pro.c
 * @brief This is tbl_lock_dp_parse_ble_pro file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_BLE_MODULE || TUYA_BLE_FEATURE_EXT_MODULE_ENABLE || M2M_BLE_MODULE)
#include "tbl_lock_dp_parse_ble_pro.h"
#include "tbl_lock_include.h"
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_basic_api.h"
#include "tuya_m2m_config.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    ENUM_SETTING_ITEM_T setting_type;
    UINT8_T             dp_id;
} lock_setting_with_dp_mapping_table_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (configUSE_BLE_MODULE || M2M_BLE_MODULE)
extern tuya_add_dp_report add_dp_report;
#endif

STATIC CONST lock_setting_with_dp_mapping_table_t lock_setting_with_dp_mapping_table[] = {
    {LOCK_DOORBELL_SOUND,                   TUYA_DP_SETTING_DOORBELL_SOUND},
    {LOCK_VOICE_VOLUME,                     TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME},
    {LOCK_LANGUAGE,                         TUYA_DP_SETTING_LANGUAGE},
    {LOCK_DOOR_DIRECT,                      TUYA_DP_SETTING_DOORLOCK_DIRECTION},
    {LOCK_AUTOLOCK_MODE,                    TUYA_DP_SETTING_AUTOLOCK_STU},
    {LOCK_AUTOLOCK_MODE_DURATION,           TUYA_DP_SETTING_AUTOLOCK_DURATION },
    {LOCK_COMBINE_AUTH_TYPE,                TUYA_DP_SETTING_COMBINE_AUTH_TYPE},
    {LOCK_GUARD_MODE,                       TUYA_DP_SETTING_GUARD_MODE},
    {LOCK_ELECTRONIC_ANTILOCK,              TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK},
    {LOCK_COLSE_LOCK_VERIFY,                TUYA_DP_SETTING_LOCK_VERIFY_STU},
    {LOCK_DISTURB_MODE,                     TUYA_DP_SETTING_DISTURB_MODE_STU},
    {LOCK_DISTURB_TIMESLOT,                 TUYA_DP_SETTING_DISTURB_MODE_TIMESLOT},
    {LOCK_PHOTO_MODE,                       TUYA_DP_SETTING_PHOTO_MODE},
#if (configSUPPORT_BLE_IBEACON)
    {LOCK_NEAR_UNLOCK_MODE,                 TUYA_DP_SETTING_NEAR_UNLOCK_MODE},
    {LOCK_NEAR_UNLOCK_AUTOLOCK_DURATION,    TUYA_DP_SETTING_NEAR_UNLOCK_AUTOLOCK_DURATION},
#endif
};

#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
STATIC TIMER_ID sg_request_remote_unlock_id = NULL;
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)

OPERATE_RET tbl_lock_stop_request_remote_unlock(VOID_T)
{
    tbl_lock_log_info("stop request remote unlock");
    tysl_app_mgt_data.request_remote_unlock_stu = 0;
    tysl_app_mgt_data.already_remote_unlock = 0;

    tal_sw_timer_stop(sg_request_remote_unlock_id);
#if (configUSE_M2M_MODULE)
    if (TRUE == tuya_m2m_connect_with_cloud_status_get()) {
        tuya_m2m_hold_conn_request(TUYA_M2M_DEFAULT_RELEASE_CONNECT_PERIOD);
    }
#endif
    return OPRT_OK;
}

OPERATE_RET tbl_lock_request_remote_unlock_pop_window(VOID_T)
{
    UINT8_T req_data[4] = {0};

    tbl_lock_log_info("request remote unlock, start popup");

    req_data[0] = 0x00;  // popup
    req_data[1] = 0x00;  // request remote unlock type
    req_data[2] = 0x01;  // with audio
    req_data[3] = 0x01;  // Two way radio

    tbl_lock_dp_object_report(TUYA_DP_REQ_REALTIME_REMOTE_UNLOCK, DT_RAW, req_data, 4);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_report_remote_viewing_status(ENUM_VIEW_STAGE stage, ENUM_VIEW_STA status)
{
    UINT8_T report[2];
    if (tysl_app_mgt_data.m2m_mgt_info.request_remote_view_stu) {
        report[0] = stage; //start view
        report[1] = status; // push photo success

        tbl_lock_dp_object_report(TUYA_DP_REMOTE_VIEWING, DT_RAW, report, 2);
    }
    return OPRT_OK;
}

STATIC VOID_T request_remote_unlock_timeout_handler(TIMER_ID timer_id, VOID_T *arg)
{
    (void)(timer_id);

    if (tysl_app_mgt_data.request_remote_unlock_countdown > 0) {
        tysl_app_mgt_data.request_remote_unlock_countdown--;
    } else {
        tbl_lock_stop_request_remote_unlock();
    }
}

STATIC OPERATE_RET request_remote_unlock_countdown(UINT8_T time)
{
    if (sg_request_remote_unlock_id == NULL) {
        tal_sw_timer_create(request_remote_unlock_timeout_handler, NULL, &sg_request_remote_unlock_id);
    }

    tysl_app_mgt_data.request_remote_unlock_countdown = time;
    tal_sw_timer_start(sg_request_remote_unlock_id, 1000, TAL_TIMER_CYCLE);
    return OPRT_OK;
}

#endif

STATIC OPERATE_RET __dp_mapping_setting_item(UINT8_T dp_id, ENUM_SETTING_ITEM_T* setting_item)
{
    for (UINT8_T i=0; i< SIZEOF(lock_setting_with_dp_mapping_table)/SIZEOF(lock_setting_with_dp_mapping_table_t); i++) {
        if (dp_id == lock_setting_with_dp_mapping_table[i].dp_id) {
            *setting_item = lock_setting_with_dp_mapping_table[i].setting_type;
            return OPRT_OK;
        }
    }
    return OPRT_NOT_FOUND;
}

STATIC BOOL_T add_ekey_step_conflict_pending(tuya_add_dp_type *add_dp_info)
{
    UINT8_T err_code = ADD_ERR_NULL;

#if (configUSE_NFC_MODULE)
    if (tysl_app_mgt_data.nfc_cur_stu == NFC_WORK_MODE_BONDING) {
        err_code = ADD_ERR_NFC_BEING_BONDING;
    }
#endif

#if (configUSE_FP_MODULE)
    if (tysl_app_mgt_data.fp.cur_stu == BM_WORK_MODE_ENROLL) {
        err_code = ADD_ERR_FP_BEING_ENROLL;
    }
#endif

#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE)
    if (tysl_app_mgt_data.bm.cur_stu == BM_WORK_MODE_ENROLL) {
        err_code = ADD_ERR_FACE_BEING_BONDING;
    }
#endif

#if (configUSE_FINGER_VEIN_MODULE)
    if (tysl_app_mgt_data.finger_vein.cur_stu == BM_WORK_MODE_ENROLL) {
        err_code = ADD_ERR_FINGER_VEIN_BEING_BONDING;
    }
#endif

#if (configUSE_IRIS_MODULE)
    if (tysl_app_mgt_data.iris.cur_stu == BM_WORK_MODE_ENROLL) {
        err_code = ADD_ERR_IRIS_BEING_BONDING;
    }
#endif

    if (err_code == ADD_ERR_NULL) {
        return FALSE;
    }

    global_err_log_info("xxx is enroll ing, err_code=%d", err_code);

    tuya_add_dp_report conflict_report;
    memcpy(&conflict_report.open_lock_type, &add_dp_info->open_lock_type, 5);

    conflict_report.step        = ADD_STEP_START;
    conflict_report.capture_cnt = 1;
    conflict_report.reslut      = ADD_RET_RSV;
    tbl_lock_dp_object_report(TUYA_DP_ADD_OLT, DT_RAW, (UINT8_T *)&conflict_report, SIZEOF(tuya_add_dp_report));

    conflict_report.step        = ADD_STEP_FAILED;
    conflict_report.capture_cnt = ADD_STEP_FINISH;
    conflict_report.reslut      = err_code;

    tbl_lock_dp_object_report(TUYA_DP_ADD_OLT, DT_RAW, (UINT8_T *)&conflict_report, SIZEOF(tuya_add_dp_report));
    return TRUE;
}

#if (TUYA_BLE_MAX_CONNECTIONS > 1)
OPERATE_RET tbl_lock_public_dp_parse_with_connidx(UINT8_T channel, UINT8_T conn_idx, VOID_T *dp_object)
#else
OPERATE_RET tbl_lock_public_dp_parse(UINT8_T channel, VOID_T *dp_object)
#endif
{
//    (VOID_T)(channel);
    UINT8_T report[64] = {0};
    INT32_T err_code;
    OPERATE_RET ret = OPRT_OK;

    tuya_dp_m2m_object_t *pdata = (tuya_dp_m2m_object_t *)(dp_object);
    tbl_lock_log_info("dp data parse, dp_id->[%d] dp_tp->[%d] dp_len->[%d]", pdata->dp_id, pdata->dp_tp, pdata->dp_len);
    tbl_lock_log_hexdump_info("dp_data", pdata->dp_data, pdata->dp_len);

#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif

    switch (pdata->dp_id) {
        case TUYA_DP_ADD_OLT: {
            tuya_add_dp_type *add_dp_info = (tuya_add_dp_type *)(&pdata->dp_data[0]);

            if (add_dp_info->step == ADD_STEP_START) {
                /* pending current is adding */
                if (TRUE == add_ekey_step_conflict_pending(add_dp_info)) {
                    break;
                }

                /* cache add dp info used for reply */
                memcpy(&add_dp_report.open_lock_type, &add_dp_info->open_lock_type, 5);
                add_dp_report.capture_cnt = 1;
                add_dp_report.reslut = 0;

                err_code = tbl_lock_common_online_dp_add_ekeys_handler(add_dp_info);
                tbl_lock_log_info("add ekyes dp, err code->[%d]", err_code);

                if (err_code != ADD_ERR_NULL) {
                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_START, add_dp_report.capture_cnt, ADD_RET_RSV, ADD_RET_RSV);

                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, err_code, ADD_RET_RSV);

                    /* add ekeys failed ommon interactive */
                    interactive_add_ekeys_failed_common(add_dp_info->open_lock_type);
                } else if (add_dp_info->open_lock_type != OPEN_LOCK_TYPE_PWD && add_dp_info->open_lock_type != OPEN_LOCK_TYPE_PHONEKEY) {
                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_START, add_dp_report.capture_cnt, ADD_RET_RSV, ADD_RET_RSV);
                } else {
                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FINISH, 0x00, ADD_RET_RSV, ADD_RET_RSV);
                }
            } else if (add_dp_info->step == ADD_STEP_APP_CANCEL) {
                /* cache add dp info used for reply */
                memcpy(&add_dp_report.open_lock_type, &add_dp_info->open_lock_type, 5);
                add_dp_report.capture_cnt = 1;
                add_dp_report.reslut = 0;

                tbl_lock_common_online_dp_cancel_add_ekeys((ENUM_OPEN_LOCK_EKEYS_TYPE)add_dp_info->open_lock_type);
                tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_APP_CANCEL, 0x00, ADD_RET_FAILED, ADD_RET_RSV);
            }
        } break;

        case TUYA_DP_CFG_OLT: {
            tuya_cfg_dp_type *cfg_dp_info = (tuya_cfg_dp_type *)(&pdata->dp_data[0]);

            err_code = tbl_lock_common_online_dp_config_ekeys(cfg_dp_info);
            tbl_lock_log_info("cfg ekyes dp, err code->[%d]", err_code);

            memcpy(report, &cfg_dp_info->cfg_type, 5);
            report[5] = cfg_dp_info->open_lock_cnt;
            report[6] = (err_code == OP_CODE_SUCCESS) ? (TY_CFG_SUCCESS) : (TY_CFG_FAILED);
            tbl_lock_dp_object_report(TUYA_DP_CFG_OLT, DT_RAW, report, 7);
        } break;

        case TUYA_DP_DEL_OLT: {
            tuya_del_dp_type *del_dp_info = (tuya_del_dp_type *)(&pdata->dp_data[0]);

            if (del_dp_info->del_type >= TY_DEL_EKEY_MAX_TYPE) {
                return OPRT_INVALID_PARM;
            }

            err_code = tbl_lock_common_online_dp_delete_ekeys(del_dp_info);
            tbl_lock_log_info("del ekyes dp, err code->[%d]", err_code);

            memcpy(report, &del_dp_info->del_type, 6);
            report[6] = (err_code == OP_CODE_SUCCESS) ? (TY_DEL_SUCCESS) : (TY_DEL_FAILED);
            tbl_lock_dp_object_report(TUYA_DP_DEL_OLT, DT_RAW, report, 7);
        } break;

#if 0
        case TUYA_DP_FREEZE_ACCOUNT: {
            memcpy(report, &pdata->dp_data[0], 4);
            tbl_lock_dp_object_report(pdata->dp_id, DT_VALUE, report, 4);

            tuya_cfg_account_stu *stu_info = (tuya_cfg_account_stu *)(&pdata->dp_data[0]);
            stu_info->user_id = DWORD_SWAP(stu_info->user_id);
            stu_info->user_id &= 0x000000FF;
            stu_info->para = USER_FREEZE_STATE;
            err_code = tbl_lock_common_online_dp_config_user_stu(stu_info);
            tbl_lock_log_info("freeze account, user_id->[%x] err_code->[%d]", stu_info->user_id, err_code);
        } break;

        case TUYA_DP_UNFREEZE_ACCOUNT: {
            memcpy(report, &pdata->dp_data[0], 4);
            tbl_lock_dp_object_report(pdata->dp_id, DT_VALUE, report, 4);

            tuya_cfg_account_stu *stu_info = (tuya_cfg_account_stu *)(&pdata->dp_data[0]);
            stu_info->user_id = DWORD_SWAP(stu_info->user_id);
            stu_info->user_id &= 0x000000FF;
            stu_info->para = USER_UNFREEZE_STATE;
            err_code = tbl_lock_common_online_dp_config_user_stu(stu_info);
            tbl_lock_log_info("unfreeze account, user_id->[%x] err_code->[%d]", stu_info->user_id, err_code);
        } break;
#endif

        case TUYA_DP_SYNC_ALL_OPEN_LOCK_TYPE_LIST: {
            tbl_lock_log_hexdump_info("sync all open lock type", pdata->dp_data, pdata->dp_len);
            (VOID_T)tbl_lock_common_online_dp_sync_all_ekeys_list(pdata->dp_data, pdata->dp_len);
        } break;

#if (configUSE_PWD_MODULE)
        case TUYA_DP_ADD_TEMPORARY_PWD: {
            UINT16_T malloc_pwd_sn;
            tuya_add_tmp_pwd_type_with_type *add_tmp_pwd_info = (tuya_add_tmp_pwd_type_with_type *)(&pdata->dp_data[0]);

            err_code = tbl_lock_common_online_dp_add_temporary_pwd_with_type(add_tmp_pwd_info, &malloc_pwd_sn);
            tbl_lock_log_info("add temporary pwd, err code->[%d]", err_code);
            if (err_code == OP_CODE_SUCCESS) {
                report[0] = (UINT8_T)malloc_pwd_sn;
                report[1] = TY_OP_TMP_PWD_SUCCESS;
            } else if (err_code == OP_CODE_ERR_PWDSN_CAPACITY_FULL) {
                report[0] = 0xFF;
                report[1] = TY_OP_TMP_PWDSN_CAPACITY_FULL;
            } else {
                report[0] = 0xFF;
                report[1] = TY_OP_TMP_PWD_FAILED;
            }
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            tbl_lock_dp_object_report_appoint_channel(BLE_CHANNEL, pdata->dp_id, DT_RAW, report, 2);
#else
            tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 2);
#endif
        } break;

        case TUYA_DP_DEL_TEMPORARY_PWD: {
            err_code = tbl_lock_common_online_dp_del_temporary_pwd(pdata->dp_data[0]);
            tbl_lock_log_info("del temporary pwd, err code->[%d]", err_code);

            report[0] = pdata->dp_data[0];
            report[1] = (err_code == OP_CODE_SUCCESS) ? (TY_OP_TMP_PWD_SUCCESS) : (TY_OP_TMP_PWD_FAILED);
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            tbl_lock_dp_object_report_appoint_channel(BLE_CHANNEL, pdata->dp_id, DT_RAW, report, 2);
#else
            tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 2);
#endif
        } break;

        case TUYA_DP_CFG_TEMPORARY_PWD: {
            tuya_cfg_tmp_pwd_type *cfg_tmp_pwd_info = (tuya_cfg_tmp_pwd_type *)(&pdata->dp_data[0]);

            err_code = tbl_lock_common_online_dp_cfg_temporary_pwd_with_type(cfg_tmp_pwd_info);
            tbl_lock_log_info("cfg temporary pwd, err code->[%d]", err_code);

            report[0] = cfg_tmp_pwd_info->pwd_sn;
            report[1] = (err_code == OP_CODE_SUCCESS) ? (TY_OP_TMP_PWD_SUCCESS) : (TY_OP_TMP_PWD_FAILED);
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            tbl_lock_dp_object_report_appoint_channel(BLE_CHANNEL, pdata->dp_id, DT_RAW, report, 2);
#else
            tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 2);
#endif
        } break;
#endif

        case TUYA_DP_SETTING_SYNC_OFFLINE_PWD_T0: {
#if (configUSE_OFFLINE_PWD)
            if (pdata->dp_len != 10) {
                tbl_lock_log_info("sync t0, dp len err");
                return  OPRT_INVALID_PARM;
            }

            UINT32_T t0 = 0;
            for (INT32_T i=0; i<10; i++) {
                t0 = (t0*10) + (pdata->dp_data[i] - '0');
            }

            tbl_lock_log_info("calc t0->[%d]", t0);

            tbl_lock_import_offline_pwd_reference_time_t0(t0);
#endif
            tbl_lock_dp_object_report(pdata->dp_id, DT_STRING, pdata->dp_data, 10);
        } break;

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
        case TUYA_DP_REMOTE_VIEWING: {
            UINT8_T step = pdata->dp_data[0];
//            UINT8_T outtime = pdata->dp_data[1];

            tbl_lock_log_info("request remote view");

            if (FALSE == tuya_m2m_binding_status_get()) {
                tysl_app_mgt_data.m2m_mgt_info.request_remote_view_stu = TRUE;
                tbl_lock_report_remote_viewing_status(step, TY_VIEW_STU_FAIL);
                break;
            }

            if (step == TY_START_VIEW) {    // start view
                timestamp_info_t ts;
                tuya_m2m_status_t ret;

                if (FALSE != tysl_app_mgt_data.m2m_mgt_info.request_remote_view_stu) {
                    tbl_lock_log_info("already request remote view");

                    if (TRUE == tuya_m2m_connect_with_cloud_status_get()) {
                        tbl_lock_report_remote_viewing_status(TY_START_VIEW, TY_VIEW_STU_ACK);
                        tbl_lock_report_remote_viewing_status(TY_START_VIEW, TY_VIEW_STU_CONN_CLOUD);
                    }
                    break;
                }
                tysl_app_mgt_data.m2m_mgt_info.request_remote_view_stu = TRUE;
                ts.type = UNIX_TIMESTAMP;
                tal_rtc_time_get(&ts.timestamp);

#if (configSUPORT_SLEEP_MODE)
                dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif

                ret = tuya_m2m_startup_capture_stream(CAPTURE_EVENT_TYPE_REMOTE_VIEWING, CAPTURE_VIDEO, &ts);

                if (ret != TUYA_M2M_PROCESSING && ret != TUYA_M2M_SUCCESS) {
                    tbl_lock_log_info("startup capture stream fail->[%d]", ret);
                    tbl_lock_report_remote_viewing_status(TY_START_VIEW, TY_VIEW_STU_FAIL);
                    break;
                }

                tbl_lock_report_remote_viewing_status(TY_START_VIEW, TY_VIEW_STU_ACK);
                if (TRUE == tuya_m2m_connect_with_cloud_status_get()) {
                    tbl_lock_report_remote_viewing_status(TY_START_VIEW, TY_VIEW_STU_CONN_CLOUD);
                }

            } else if (step == TY_STOP_VIEW) { //stop view
                if (TRUE == tuya_m2m_connect_with_cloud_status_get()) {
                    tuya_m2m_hold_conn_request(TUYA_M2M_DEFAULT_RELEASE_CONNECT_PERIOD);
                }
                tbl_lock_report_remote_viewing_status(TY_STOP_VIEW, TY_VIEW_STU_ACK);
#if (configUSE_M2M_MODULE && TUYA_M2M_MODULE == M2M_WIFI_MODULE_AC7916)
                if (tuya_m2m_get_local_stream() != FALSE) {
                    tuya_m2m_control_local_stream(FALSE);
                }
#endif
                tysl_app_mgt_data.m2m_mgt_info.request_remote_view_stu = FALSE;
            }
        } break;
#endif

        case TUYA_DP_REMOTE_UNLOCK: {
#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
            if (tysl_app_mgt_data.request_remote_unlock_stu) {
                tbl_lock_stop_request_remote_unlock();
            }
#endif

            if (pdata->dp_len == 0) {
                /* refuse unlock */
                tbl_lock_log_info("refuse remote unlock");
                tbl_lock_dp_object_report_appoint_channel(channel, pdata->dp_id, pdata->dp_tp, pdata->dp_data, pdata->dp_len);
                return OPRT_COM_ERROR;
            }

            tuya_remote_unlock_type *remote_unlock_info = (tuya_remote_unlock_type *)(&pdata->dp_data[0]);
            remote_unlock_info->user_id = WORD_SWAP(remote_unlock_info->user_id);
            remote_unlock_info->type    = (ENUM_REMOTE_UNLOCK_TYPE)WORD_SWAP(remote_unlock_info->type);

            err_code = tbl_lock_common_online_dp_remote_unlock(remote_unlock_info, pdata->dp_len);
            tbl_lock_log_info("remote unlock, err code->[%d], type->[%d], userid->[%d]", err_code, remote_unlock_info->type, remote_unlock_info->user_id);

            report[0] = err_code;
            report[1] = (UINT8_T)(remote_unlock_info->user_id >> 8);
            report[2] = (UINT8_T)(remote_unlock_info->user_id);
            tbl_lock_dp_object_report_appoint_channel(channel, pdata->dp_id, DT_RAW, report, 3);

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            if (channel == M2M_CHANNEL && \
                tuya_ble_connect_status_get() == BONDING_CONN && \
                GATEWAY != tuya_ble_connect_source_type_get()) {
                tbl_lock_dp_object_report_appoint_channel(BLE_CHANNEL, pdata->dp_id, DT_RAW, report, 3);
            }
#endif

#if (configCOMBINE_AUTH_ENABLE)
            if (err_code == REMOTE_UNLOCK_SUCCESS && tysl_app_mgt_data.combine_auth.mode_type != COMBINE_AUTH_NULL) {
                tbl_lock_log_info("remote open lock, turn off combine auth mode");
                tbl_lock_settings_combine_auth_type(COMBINE_AUTH_NULL);
                tbl_lock_dp_object_report_appoint_channel(channel, TUYA_DP_SETTING_COMBINE_AUTH_TYPE, DT_ENUM, &tysl_app_mgt_data.combine_auth.mode_type, 1);
            }
#endif
        } break;

        case TUYA_DP_MANUAL_CLOSE_DOORLOCK: {
            if (pdata->dp_data[0] != FALSE) {
                //if (!tysl_app_mgt_data.lock_stu.bits1.already_locked) 
                {
                    tuya_ble_connect_source_type_t peer_type;
                    ENUM_CLOSE_LOCK_RECORD_TYPE reord_type;
                    /* push locked record */
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
                    peer_type = tuya_ble_multi_link_connect_source_type_get(conn_idx);
#else
                    peer_type = tuya_ble_connect_source_type_get();
#endif
                    reord_type = (peer_type == GATEWAY) ? CLOSE_LOCK_TYPE_APP_REMOTE : CLOSE_LOCK_TYPE_APP_LOCAL;
                    tbl_lock_record_push_closelock_record(reord_type, 0xFF);

                    tysl_app_mgt_data.lock_stu.bits1.recv_manual_close_lock_dp = TRUE;
                }

                tbl_lock_close_lock_immediately();
            }

            report[0] = pdata->dp_data[0];
            tbl_lock_dp_object_report_appoint_channel(channel, pdata->dp_id, DT_BOOL, report, 1);
        } break;

        case TUYA_DP_SET_REMOTE_UNLOCK_SECRET_KEY: {
            tuya_master_remote_unlock_secret_key_type *dp_info = (tuya_master_remote_unlock_secret_key_type *)(&pdata->dp_data[0]);
            report[0] = pdata->dp_data[2];
            report[1] = pdata->dp_data[3];  //slave id
            report[2] = pdata->dp_data[0];
            report[3] = pdata->dp_data[1];  //master id
            memcpy(&report[4], &(pdata->dp_data[4]), 11);

            err_code = tbl_lock_parts_dp_set_remote_unlock_secret_key(dp_info);
            tbl_lock_log_info("master set secret key, err_code = [%d]", err_code);

            report[15] = err_code;
            tbl_lock_dp_object_report_appoint_channel(channel, pdata->dp_id, DT_RAW, report, 16);
        } break;

        case TUYA_SBP_DP_SET_MASTER_SRAND_NUM: {
            report[0] = pdata->dp_data[2];
            report[1] = pdata->dp_data[3];
            report[2] = pdata->dp_data[0];
            report[3] = pdata->dp_data[1];
            memcpy(&report[4], &(pdata->dp_data[4]), 11);

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE == 0)
            tuya_set_master_srand_num_type *dp_info = (tuya_set_master_srand_num_type *)(&pdata->dp_data[0]);

            err_code = tbl_lock_parts_dp_pair_or_unbind(dp_info);

            tbl_lock_log_info("set master srand, err_code = [%d]", err_code);
#else
            err_code = 0;
#endif
            report[15] = err_code;
            tbl_lock_dp_object_report_appoint_channel(channel, pdata->dp_id, DT_RAW, report, 16);
        } break;

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
        case TUYA_DP_REQ_REALTIME_REMOTE_UNLOCK: {
            tbl_lock_log_info("req realtime video result, type = [%d],data = [%d]",  pdata->dp_data[0],  pdata->dp_data[1]);
            if (!tysl_app_mgt_data.request_remote_unlock_stu) {
                if (pdata->dp_data[0] == 0x03 && pdata->dp_data[1] == 0x00) {
                    tuya_m2m_hold_conn_request(TUYA_M2M_REQUEST_REMOTE_UNLOCK_COUNTDOWN*1000);
                } else if (TRUE == tuya_m2m_connect_with_cloud_status_get()) {
                    tuya_m2m_hold_conn_request(TUYA_M2M_CONNECT_TIMEOUT_PERIOD);
                }
                break;
            }

            if (pdata->dp_data[0] == 0x03 && pdata->dp_data[1] == 0x00) {    // start viewing videos
                tbl_lock_log_info("start viewing videos, start request remote unlock countdown");

                request_remote_unlock_countdown(TUYA_M2M_REQUEST_REMOTE_UNLOCK_COUNTDOWN);
                tuya_m2m_hold_conn_request(TUYA_M2M_REQUEST_REMOTE_UNLOCK_COUNTDOWN*1000 + TUYA_M2M_DEFAULT_RELEASE_CONNECT_PERIOD);
            } else if (pdata->dp_data[0] == 0x01) {         // popup closed
                tbl_lock_stop_request_remote_unlock();
            } else if (pdata->dp_data[0] == 0x02) {         // video stoped, but popup still not close
                UINT8_T report_data[4] = {0};
                report_data[0] = 0x01;                      // close popup
                tbl_lock_dp_object_report_appoint_channel(channel, TUYA_DP_REQ_REALTIME_REMOTE_UNLOCK, DT_RAW, report_data, 4);

                tbl_lock_log_info("active close popup");
            }
        } break;
#endif

        case TUYA_SBP_DP_REQ_RECORD_REPORT: {
            tbl_lock_parts_upload_records_response_handler(pdata->dp_data, pdata->dp_len);
        } break;

        case TUYA_SBP_DP_MASTER_OPEN_LOCK: {
            tuya_master_open_lock_type *dp_info = (tuya_master_open_lock_type *)(&pdata->dp_data[0]);
            report[0] = pdata->dp_data[2];
            report[1] = pdata->dp_data[3];
            report[2] = pdata->dp_data[0];
            report[3] = pdata->dp_data[1];
            memcpy(&report[4], &(pdata->dp_data[4]), 14);

            err_code = tbl_lock_parts_dp_master_open_lock(dp_info, pdata->dp_len);
            tbl_lock_log_info("master %s lock, err_code = [%d]", ((dp_info->operation == 0)? "close" : "open"), err_code);

            report[18] = err_code;
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
            tbl_lock_dp_object_report_appoint_connidx(conn_idx, pdata->dp_id, DT_RAW, report, 19);
#else
            tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 19);
#endif

#if (configCOMBINE_AUTH_ENABLE)
            if (err_code == BLE_PARTS_OP_SUCCESS && tysl_app_mgt_data.combine_auth.mode_type != COMBINE_AUTH_NULL) {
                tbl_lock_log_info("master open lock, turn off combine auth mode");
                tbl_lock_settings_combine_auth_type(COMBINE_AUTH_NULL);
                tbl_lock_dp_object_report(TUYA_DP_SETTING_COMBINE_AUTH_TYPE, DT_ENUM, &tysl_app_mgt_data.combine_auth.mode_type, 1);
            }
#endif
        } break;

        //lock setting class
        case TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME:
        case TUYA_DP_SETTING_DOORBELL_SOUND:
        case TUYA_DP_SETTING_LANGUAGE:
        case TUYA_DP_SETTING_DISPLAY_WELCOME_SPEECH:
        case TUYA_DP_SETTING_LOCK_VERIFY_STU:
        case TUYA_DP_SETTING_DISTURB_MODE_STU:
        case TUYA_DP_SETTING_DISTURB_MODE_TIMESLOT:
        case TUYA_DP_SETTING_PHOTO_MODE:
#if (configCOMBINE_AUTH_ENABLE)
        case TUYA_DP_SETTING_COMBINE_AUTH_TYPE:
#endif //(configCOMBINE_AUTH_ENABLE)
#if (configSUPPORT_BLE_IBEACON)
        case TUYA_DP_SETTING_NEAR_UNLOCK_AUTOLOCK_DURATION:
        case TUYA_DP_SETTING_NEAR_UNLOCK_MODE:
#endif //(configSUPPORT_BLE_IBEACON)
#if (configSUPPORT_GUARD_MODE)
        case TUYA_DP_SETTING_GUARD_MODE:
#endif // (configSUPPORT_GUARD_MODE)
#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
        case TUYA_DP_SETTING_AUTOLOCK_STU:
#endif // (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
        case TUYA_DP_SETTING_AUTOLOCK_DURATION:
        case TUYA_DP_SETTING_DOORLOCK_DIRECTION:
        case TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK: {
            ENUM_SETTING_ITEM_T setting_item;
            if (OPRT_OK != __dp_mapping_setting_item(pdata->dp_id, &setting_item))
                break;

            tbl_lock_settings_common_setting(setting_item, pdata->dp_data);
            tbl_lock_dp_object_report_appoint_channel(channel, pdata->dp_id,  pdata->dp_tp, pdata->dp_data, pdata->dp_len);
        } break;

#if (configUSE_PHONEKEY_MODULE)
        case TUYA_DP_SETTING_PHONEKEY_UNLOCK_MODE: {
            UINT8_T phonekey_func_stu = tysl_app_mgt_data.phonekey_func_stu;

            if (tysl_app_mgt_data.phonekey_func_stu == 2) {    //2: NFC ndef not config
                if (pdata->dp_len != 1 && pdata->dp_data[0] == 1) {
                    tbl_lock_phonekey_app_passthrough_data_handler(pdata->dp_data+1, pdata->dp_len-1 );
                    phonekey_func_stu = 1;
                    tysl_app_mgt_data.phonekey_func_stu = phonekey_func_stu;
                    tbl_lock_storage_write_cfg_info(CFG_INFO_PHONEKEY_UNLOCK_STU_ADDR, (UINT8_T *)&phonekey_func_stu, 1);
                }
            } else {
                phonekey_func_stu = pdata->dp_data[0];
                tysl_app_mgt_data.phonekey_func_stu = phonekey_func_stu;
                tbl_lock_storage_write_cfg_info(CFG_INFO_PHONEKEY_UNLOCK_STU_ADDR, (UINT8_T *)&phonekey_func_stu, 1);
            }
 
            ENUM_PKN_DEV_STATE tag_stu = (phonekey_func_stu == 1)? DEV_READY: FUNC_OFF;
            tbl_lock_phonekey_tag_stu_setting(tag_stu);

            interactive_setting_success();
            tbl_lock_dp_object_report_appoint_channel(channel, pdata->dp_id,  pdata->dp_tp, &phonekey_func_stu, 1);
        } break;
#endif
        // custom dps
        case TUYA_DP_SETTING_GUIDE_FUNCTION:
        case TUYA_DP_SETTING_CUSTOM_CONTROL:
        case TUYA_DP_SETTING_CUSTOM_FUNCTION: {
            tbl_lock_dp_custom_dps_parse(pdata->dp_id, pdata->dp_tp, pdata->dp_data, pdata->dp_len);
        } break;

        default: {
            tbl_lock_log_info("unknow dp = [%d]", pdata->dp_id);
        } break;
    }

    return ret;
}

#endif // (configUSE_BLE_MODULE || TUYA_BLE_FEATURE_EXT_MODULE_ENABLE || M2M_BLE_MODULE)

