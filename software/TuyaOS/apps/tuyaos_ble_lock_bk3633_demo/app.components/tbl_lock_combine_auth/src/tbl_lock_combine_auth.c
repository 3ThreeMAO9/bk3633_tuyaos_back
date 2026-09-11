/**
 * @file tbl_lock_combine_auth.c
 * @brief This is tbl_lock_combine_auth file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configCOMBINE_AUTH_ENABLE)
#include "tbl_lock_combine_auth.h"
#include "tbl_lock_ekeys_mgr.h"
#include "tbl_lock_ekeys_locking_mgr.h"
#include "tbl_lock_dp_parse.h"
#include "tbl_lock_interactive.h"
#include "tbl_lock_storage.h"
#include "tbl_lock_dp_report.h"
#include "tbl_lock_record_mgr.h"
#include "tbl_lock_main.h"
#include "tbl_lock_comm.h"
#include "tdl_lock_port_core.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
//<! Appoint combine auth mapping table
STATIC CONST UINT32_T combine_auth_mapping[] = { \
    0, //!< single
    ((1<<AUTHENTICATION_TYPE_FP)  | (1<<AUTHENTICATION_TYPE_PWD)),      //!< fp + pwd
    ((1<<AUTHENTICATION_TYPE_FP)  | (1<<AUTHENTICATION_TYPE_NFC)),      //!< fp + nfc
    ((1<<AUTHENTICATION_TYPE_FP)  | (1<<AUTHENTICATION_TYPE_FACEID)),   //!< fp + face
    ((1<<AUTHENTICATION_TYPE_PWD) | (1<<AUTHENTICATION_TYPE_NFC)),      //!< pwd + nfc
    ((1<<AUTHENTICATION_TYPE_PWD) | (1<<AUTHENTICATION_TYPE_FACEID)),   //!< pwd + face
    ((1<<AUTHENTICATION_TYPE_NFC) | (1<<AUTHENTICATION_TYPE_FACEID)),   //!< nfc + face
};

//<! Any combine auth capacity table
STATIC CONST UINT8_T combine_auth_type[] = { \
    AUTHENTICATION_TYPE_PWD,
    AUTHENTICATION_TYPE_NFC,
    AUTHENTICATION_TYPE_FP,
    AUTHENTICATION_TYPE_FACEID,
    AUTHENTICATION_TYPE_IRIS,
    AUTHENTICATION_TYPE_PALM_VEIN,
    AUTHENTICATION_TYPE_FINGER_VEIN,
};

STATIC CONST combine_auth_type_mapping_table_t combine_auth_type_mapping_table[] = {
    {AUTHENTICATION_TYPE_PWD,           1},
    {AUTHENTICATION_TYPE_NFC,           2},
    {AUTHENTICATION_TYPE_FP,            3},
    {AUTHENTICATION_TYPE_FACEID,        4},
    {AUTHENTICATION_TYPE_PALM_VEIN,     5},
    {AUTHENTICATION_TYPE_FINGER_VEIN,   6},
    {AUTHENTICATION_TYPE_IRIS,          9},
};

/* Timer handler */
STATIC VOID_T combine_auth_timer_callback(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T *xCombineAuthTimerHandle = NULL;
STATIC xTimeParas xCombineAuthTimer[1] = {
    {(30000),      TAL_TIMER_ONCE,         0,        combine_auth_timer_callback},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T combine_auth_timeout_timer_create(VOID_T)
{
    tal_sw_timer_create(xCombineAuthTimer[0].cb, NULL, &xCombineAuthTimerHandle);

    if (xCombineAuthTimerHandle == NULL) {
        tbl_lock_log_info("create combine auth timeout failed");
    }
}

STATIC VOID_T combine_auth_timeout_timer_reset(VOID_T)
{
    if (xCombineAuthTimerHandle == NULL) {
        combine_auth_timeout_timer_create();
    }

    tal_sw_timer_start(xCombineAuthTimerHandle, xCombineAuthTimer[0].period, xCombineAuthTimer[0].type);
}

STATIC VOID_T combine_auth_timeout_timer_stop(VOID_T)
{
    if (xCombineAuthTimerHandle != NULL) {
        tal_sw_timer_stop(xCombineAuthTimerHandle);
    }
}

STATIC VOID_T combine_auth_timer_callback(TIMER_ID timer_id, VOID_T *arg)
{
    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    event.sub_evt = COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT;
    tuya_smartlock_event_send(&event);
}

STATIC VOID_T clear_combine_auth_mark_info(VOID_T)
{
    tysl_app_mgt_data.combine_auth.already_mark_type = 0;
    tysl_app_mgt_data.combine_auth.mark_userid = 0;
}

OPERATE_RET tbl_lock_combine_auth_clear_mark_stu(VOID_T)
{
    combine_auth_timeout_timer_stop();
    clear_combine_auth_mark_info();

    return OPRT_OK;
}

STATIC INT32_T combine_auth_capable_pending_extend(UINT16_T user_id, BOOL_T appoint_or_bypass, UINT8_T open_lock_type)
{
    INT32_T ret = -1;
    ekeys_store_t ram_ekeys_data;

    if (open_lock_type == OPEN_LOCK_TYPE_NONE) {
        return -1;
    }

    for (INT32_T i=1; i<MAX_EKEYS_COUNT; i++) {
        memset(&ram_ekeys_data, 0x00, SIZEOF(ekeys_store_t));
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*i, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

        if (appoint_or_bypass != FALSE) {
            /* looking for appoint unlock ability */
            if ((ram_ekeys_data.info.bits1.account_id == user_id) && \
                (ram_ekeys_data.info.bits1.pwd_type == open_lock_type) && \
                (ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_AVAILABLE)) {
                ret = 0;
                break;
            }
        } else {
            /* looking for unlock ability without open_lock_type */
            if ((ram_ekeys_data.info.bits1.account_id == user_id) && \
                (ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_AVAILABLE) && \
                (ram_ekeys_data.info.bits1.pwd_type != OPEN_LOCK_TYPE_TEMPORARY_PWD) && \
                (ram_ekeys_data.info.bits1.pwd_type != open_lock_type)) {
                ret = 0;
                break;
            }
        }
    }

    return ret;
}

STATIC BOOL_T is_current_combine_auth_within_capable(UINT32_T cur_combine_auth_mark_val)
{
    BOOL_T ret = FALSE;
    INT32_T bit, count = 0;

    for (INT32_T i=0; i<SIZEOF(combine_auth_type); i++) {
        bit = (1 << combine_auth_type[i]);
        if ((cur_combine_auth_mark_val & bit) != 0) {
            if (++count >= 2) {
                ret = TRUE;
                break;
            }
        }
    }

    return ret;
}

ENUM_COMBINE_AUTH_STAGE tbl_lock_combine_auth_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T user_id)
{
    UINT32_T other_auth_type;
    ENUM_OPEN_LOCK_EKEYS_TYPE other_open_lock_type;

    if (tysl_app_mgt_data.combine_auth.mode_type == COMBINE_AUTH_NULL) {
        clear_combine_auth_mark_info();

        return ONCE_AUTH_FINISH;
    }

    /* auth user id pending, must be same user, otherwise will cover */
#if (COMBINE_AUTH_MUST_SAME_USER)
    if (tysl_app_mgt_data.combine_auth.mark_userid != user_id) {
        clear_combine_auth_mark_info();
        tysl_app_mgt_data.combine_auth.mark_userid = user_id;
    }
#endif

    tysl_app_mgt_data.combine_auth.already_mark_type |= (1 << auth_type);
    if (tysl_app_mgt_data.combine_auth.mode_type == COMBINE_AUTH_ANY) {
        if (combine_auth_capable_pending_extend(user_id, FALSE, auth_type)) {
            clear_combine_auth_mark_info();
            tbl_lock_log_info("without combine auth capable");

            return COMBINE_AUTH_WITHOUT_CAPABLE;
        }

        if (is_current_combine_auth_within_capable(tysl_app_mgt_data.combine_auth.already_mark_type)) {
            clear_combine_auth_mark_info();
            combine_auth_timeout_timer_stop();
            tbl_lock_log_info("combine auth finish");

            return COMBINE_AUTH_SUCCESS;
        } else {
            tbl_lock_log_info("combine auth progress");

            /* update combine auth timeout timer */
            combine_auth_timeout_timer_reset();

            return COMBINE_AUTH_PROGRESS;
        }
    } else {
        /* current auth type not in scope [tysl_app_mgt_data.combine_auth.mode_type] */
        if ((tysl_app_mgt_data.combine_auth.mode_type != COMBINE_AUTH_ANY) && \
            (combine_auth_mapping[tysl_app_mgt_data.combine_auth.mode_type] & (1<<auth_type)) == 0) {
            clear_combine_auth_mark_info();
            tbl_lock_log_info("current auth type without combine auth capable, [0x%x][%d]", \
                    combine_auth_mapping[tysl_app_mgt_data.combine_auth.mode_type], auth_type);

            return COMBINE_AUTH_WITHOUT_CAPABLE;
        }

        tbl_lock_log_info("combine auth mark->[0x%x][0x%x]", tysl_app_mgt_data.combine_auth.already_mark_type, combine_auth_mapping[tysl_app_mgt_data.combine_auth.mode_type]);

        /* owner other auth type pending */
        other_auth_type = combine_auth_mapping[tysl_app_mgt_data.combine_auth.mode_type];
        other_auth_type &= ~(1 << auth_type);
        if ((other_auth_type & (1<<AUTHENTICATION_TYPE_FP)) == (1<<AUTHENTICATION_TYPE_FP)) {
            other_open_lock_type = OPEN_LOCK_TYPE_FP;
        } else if ((other_auth_type & (1<<AUTHENTICATION_TYPE_NFC)) == (1<<AUTHENTICATION_TYPE_NFC)) {
            other_open_lock_type = OPEN_LOCK_TYPE_NFC;
        } else if ((other_auth_type & (1<<AUTHENTICATION_TYPE_PWD)) == (1<<AUTHENTICATION_TYPE_PWD)) {
            other_open_lock_type = OPEN_LOCK_TYPE_PWD;
        } else if ((other_auth_type & (1<<AUTHENTICATION_TYPE_FACEID)) == (1<<AUTHENTICATION_TYPE_FACEID)) {
            other_open_lock_type = OPEN_LOCK_TYPE_FACE;
        } else {
            // TODO ..
        }

        if (combine_auth_capable_pending_extend(user_id, TRUE, other_open_lock_type)) {
            clear_combine_auth_mark_info();
            tbl_lock_log_info("without combine auth capable");

            return COMBINE_AUTH_WITHOUT_CAPABLE;
        }

        if (tysl_app_mgt_data.combine_auth.already_mark_type == combine_auth_mapping[tysl_app_mgt_data.combine_auth.mode_type]) {
            clear_combine_auth_mark_info();
            combine_auth_timeout_timer_stop();
            tbl_lock_log_info("combine auth finish");

            return COMBINE_AUTH_SUCCESS;
        } else {
            /* update combine auth timeout timer */
            combine_auth_timeout_timer_reset();

            return COMBINE_AUTH_PROGRESS;
        }
    }
}

STATIC UINT8_T combine_auth_type_with_auth_type_mapping(ENUM_OPEN_LOCK_METHOD_TYPE auth_type)
{
    combine_auth_type_mapping_table_t *item = NULL;

    for (INT32_T i = 0; i < SIZEOF(combine_auth_type_mapping_table)/SIZEOF(combine_auth_type_mapping_table_t); i++) {
        item = (combine_auth_type_mapping_table_t *)&combine_auth_type_mapping_table[i];
        if (item->auth_type == auth_type) {
            return item->combine_auth_type;
        }
    }

    return 0;
}

OPERATE_RET tbl_lock_combine_auth_record_report(VOID_T)
{
    UINT8_T dp_data[16] = {0};
    UINT8_T dp_data_len = 0;
    UINT8_T report_ekeys_type1, report_ekeys_type2;
    UINT16_T report_ekeys_sn1, report_ekeys_sn2;
    ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type1, ekeys_type2;

    report_ekeys_type1 = combine_auth_type_with_auth_type_mapping(tysl_app_mgt_data.combine_auth.mark_info_type1);
    report_ekeys_type2 = combine_auth_type_with_auth_type_mapping(tysl_app_mgt_data.combine_auth.mark_info_type2);

    //!< auth type mapping to ekeys type
    ekeys_type1 = tbl_lock_auth_type_mapping_to_ekeys_type(tysl_app_mgt_data.combine_auth.mark_info_type1);
    ekeys_type2 = tbl_lock_auth_type_mapping_to_ekeys_type(tysl_app_mgt_data.combine_auth.mark_info_type2);
    report_ekeys_sn1 = tbl_lock_ekeys_cal_index_by_store_sn(ekeys_type1, tysl_app_mgt_data.combine_auth.mark_info_pwdsn1);
    report_ekeys_sn2 = tbl_lock_ekeys_cal_index_by_store_sn(ekeys_type2, tysl_app_mgt_data.combine_auth.mark_info_pwdsn2);

#if (DEV_ROLE_AS_FITTING)   // fitting
    UINT16_T slave_id = 0xFFFF;
    tbl_lock_ekeys_get_slave_id(tysl_app_mgt_data.combine_auth.mark_info_pwdsn1, &slave_id);

    dp_data[dp_data_len++] = (UINT8_T)(slave_id >> 8);  //!< slaveid
    dp_data[dp_data_len++] = (UINT8_T)(slave_id >> 0);
    dp_data[dp_data_len++] = 0x01;                  //!< combine type. fixed
    dp_data[dp_data_len++] = report_ekeys_type1;    //!< ekeys_type
    dp_data[dp_data_len++] = report_ekeys_sn1;      //!< ekeys_id
    dp_data[dp_data_len++] = report_ekeys_type2;    //!< ekeys_type
    dp_data[dp_data_len++] = report_ekeys_sn2;      //!< ekeys_id
#elif (configUSE_BLE_MODULE || M2M_BLE_MODULE) //ble pro
    dp_data[dp_data_len++] = 0x01;                  //!< combine type. fixed
    dp_data[dp_data_len++] = report_ekeys_type1;    //!< ekeys_type
    dp_data[dp_data_len++] = report_ekeys_sn1;      //!< ekeys_id
    dp_data[dp_data_len++] = report_ekeys_type2;    //!< ekeys_type
    dp_data[dp_data_len++] = report_ekeys_sn2;      //!< ekeys_id
#elif (M2M_WIFI_MODULE_TYPE_WBRU)  //wbru
    dp_data[dp_data_len++] = 0x01;                  //!< combine type. fixed
    dp_data[dp_data_len++] = report_ekeys_type1;    //!< ekeys_type
    dp_data[dp_data_len++] = report_ekeys_sn1>>8;   //!< ekeys_id
    dp_data[dp_data_len++] = report_ekeys_sn1;      //!< ekeys_id
    dp_data[dp_data_len++] = report_ekeys_type2;    //!< ekeys_type
    dp_data[dp_data_len++] = report_ekeys_sn2>>8;   //!< ekeys_id
    dp_data[dp_data_len++] = report_ekeys_sn2;      //!< ekeys_id
#elif (M2M_WIFI_MODULE_TYPE_T31) //T31
    dp_data[dp_data_len++] = tysl_app_mgt_data.combine_auth.mode_type; //!< combine type
    dp_data[dp_data_len++] = report_ekeys_type1;    //!< ekeys_type
    dp_data[dp_data_len++] = report_ekeys_sn1;      //!< ekeys_id
    dp_data[dp_data_len++] = report_ekeys_type2;    //!< ekeys_type
    dp_data[dp_data_len++] = report_ekeys_sn2;      //!< ekeys_id
#elif (M2M_WIFI_MODULE_TYPE_WBRL || M2M_WIFI_MODULE_TYPE_RS9116) //9116 || wbrl
    dp_data[dp_data_len++] = tysl_app_mgt_data.combine_auth.mode_type;                      //!< combine type
    dp_data[dp_data_len++] = (uint8_t) (tysl_app_mgt_data.combine_auth.mark_userid>>24);    //!< ekeys_type
    dp_data[dp_data_len++] = (uint8_t) (tysl_app_mgt_data.combine_auth.mark_userid>>16);    //!< ekeys_id
    dp_data[dp_data_len++] = (uint8_t) (tysl_app_mgt_data.combine_auth.mark_userid>>8);     //!< ekeys_type
    dp_data[dp_data_len++] = (uint8_t) tysl_app_mgt_data.combine_auth.mark_userid;          //!< ekeys_id
#endif

    return tbl_lock_record_push_record_simply(tysl_app_mgt_data.combine_auth.mark_userid, TUYA_DP_RECORD_COMBINE_AUTH_LOCK_OPENED, DT_RAW, dp_data, dp_data_len);
}

ENUM_OPEN_LOCK_METHOD_TYPE tbl_lock_combine_auth_get_another_type(ENUM_OPEN_LOCK_METHOD_TYPE current_auth)
{
    ENUM_OPEN_LOCK_METHOD_TYPE need_auth;
    ENUM_COMBINE_AUTH_TYPE combine_auth_type = tysl_app_mgt_data.combine_auth.mode_type;

    if (combine_auth_type != COMBINE_AUTH_FP_PWD && \
        combine_auth_type != COMBINE_AUTH_FP_NFC && \
        combine_auth_type != COMBINE_AUTH_PWD_NFC) {
        return AUTHENTICATION_TYPE_NONE;
    }

    switch (combine_auth_type) {
        case COMBINE_AUTH_FP_PWD:
            if (current_auth == AUTHENTICATION_TYPE_PWD) {
                need_auth = AUTHENTICATION_TYPE_FP;
                tbl_lock_log_info("combine fp and pwd, need fp\n");
            } else if (current_auth == AUTHENTICATION_TYPE_FP) {
                need_auth = AUTHENTICATION_TYPE_PWD;
                tbl_lock_log_info("combine fp and pwd, need pwd\n");
            }
            break;

        case COMBINE_AUTH_FP_NFC:
            if (current_auth == AUTHENTICATION_TYPE_FP) {
                need_auth = AUTHENTICATION_TYPE_NFC;
                tbl_lock_log_info("combine fp and nfc, need nfc\n");
            } else if (current_auth == AUTHENTICATION_TYPE_NFC) {
                need_auth = AUTHENTICATION_TYPE_FP;
                tbl_lock_log_info("combine fp and nfc, need fp\n");
            }
            break;

        case COMBINE_AUTH_PWD_NFC:
            if (current_auth == AUTHENTICATION_TYPE_PWD) {
                need_auth = AUTHENTICATION_TYPE_NFC;
                tbl_lock_log_info("combine nfc and pwd, need nfc\n");
            } else if (current_auth == AUTHENTICATION_TYPE_NFC) {
                need_auth = AUTHENTICATION_TYPE_PWD;
                tbl_lock_log_info("combine nfc and pwd, need pwd\n");
            }
            break;

        default:
            break;
    }

    return need_auth;
}

ENUM_COMBINE_AUTH_STATE tbl_lock_combine_auth_check_ekeys_whether_available(ENUM_COMBINE_AUTH_TYPE combine_stu)
{
    ekeys_store_t ram_ekeys_data;
    UINT16_T volid_pwd_count = 0;
    UINT16_T volid_fp_count = 0;
    UINT16_T volid_nfc_count = 0;

    tbl_lock_log_info("combine_stu->[%d]", combine_stu);
    if ((combine_stu != COMBINE_AUTH_FP_PWD) && \
        (combine_stu != COMBINE_AUTH_FP_NFC) && \
        (combine_stu != COMBINE_AUTH_PWD_NFC) && \
        (combine_stu != COMBINE_AUTH_ANY)) {
        return COMBINE_NEED_ALL;
    }

    for (INT32_T i=1; i<MAX_EKEYS_COUNT; i++) {
        memset(&ram_ekeys_data, 0x00, SIZEOF(ekeys_store_t));
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(i), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

        if (ram_ekeys_data.info.bits1.pwd_stu != EKEYS_STATE_AVAILABLE)
            continue;

        if (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_PWD) {
            volid_pwd_count++;
            tbl_lock_log_info("find volid_pwd_count->[%d]", volid_pwd_count);
        } else if (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_NFC) {
            volid_nfc_count++;
            tbl_lock_log_info("find volid_nfc_count->[%d]", volid_nfc_count);
        } else if (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_FP) {
            volid_fp_count++;
            tbl_lock_log_info("find volid_fp_count->[%d]", volid_fp_count);
        }
    }

    if ((volid_fp_count == 0) && ((combine_stu == COMBINE_AUTH_FP_PWD) || (combine_stu == COMBINE_AUTH_FP_NFC)))
        return COMBINE_NEED_FP;
    else if ((volid_pwd_count == 0) && ((combine_stu == COMBINE_AUTH_FP_PWD) || (combine_stu == COMBINE_AUTH_PWD_NFC)))
        return COMBINE_NEED_PWD;
    else if ((volid_nfc_count == 0) && ((combine_stu == COMBINE_AUTH_PWD_NFC) || (combine_stu == COMBINE_AUTH_FP_NFC)))
        return COMBINE_NEED_NFC;

    volid_pwd_count = (volid_pwd_count == 0) ? 0: 1;
    volid_fp_count = (volid_fp_count == 0) ? 0: 1;
    volid_nfc_count = (volid_nfc_count == 0) ? 0: 1;

    // ekeys type less than 2, can not set combine auth mode
    if ((combine_stu == COMBINE_AUTH_ANY) && (volid_nfc_count+volid_pwd_count+volid_fp_count < 2)) {
        return COMBINE_NEED_ALL;
    }

    return COMBINE_SUCCESS;
}

#endif // (configCOMBINE_AUTH_ENABLE)

