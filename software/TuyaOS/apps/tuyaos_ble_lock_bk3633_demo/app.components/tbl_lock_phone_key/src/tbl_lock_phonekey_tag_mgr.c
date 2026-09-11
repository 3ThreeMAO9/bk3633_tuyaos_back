/**
 * @file tbl_lock_phonekey_tag_mgr.c
 * @brief This is tbl_lock_phonekey_tag_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */

#include "app_config.h"

#if (configUSE_PHONEKEY_MODULE)
#include "tbl_lock_phonekey_tag_mgr.h"
#include "tbl_lock_phonekey_include.h"

// [pkb]->[phone key beacon]
// [pkn]->[phone key nfc]

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define DFT_PAIR_INFO_URL       "at=0&st=1&cc=pid%3A00000000%3Buuid%3A00000000000000000000000000000000%3B"
#define PID_URL                 "pid%3A"
#define RAND_URL                "rand%3A"
#define UUID_URL                "uuid%3A"
#define LOCK_SERVICE_URL        "/l"    //"/c": app download "/b": base service "/l": lock service

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC CONST UINT8_T default_ndef_msg[] = {
    //default_ndef_msg[1]: ndef lenth
    //default_ndef_msg[4]: record lenth
    0x03, 0x98, 0x91, 0x01, 0x71, 0x55, 0x04, 0x72, 0x43, 0x52, 0x5a, 0x43, 0x2e, 0x63, 0x2e, 0x73, 
    0x6d, 0x61, 0x72, 0x74, 0x33, 0x32, 0x31, 0x2e, 0x63, 0x6f, 0x6d, 0x2f, 0x63, 0x2f, 0x62, 0x30, 
    0x3f, 0x74, 0x79, 0x70, 0x65, 0x3d, 0x6e, 0x66, 0x63, 0x26, 0x70, 0x76, 0x3d, 0x31, 0x26, 0x61, 
    0x74, 0x3d, 0x30, 0x26, 0x73, 0x74, 0x3d, 0x31, 0x26, 0x63, 0x63, 0x3d, 0x70, 0x69, 0x64, 0x25, 
    0x33, 0x41, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x25, 0x33, 0x42, 0x75, 0x75, 0x69, 
    0x64, 0x25, 0x33, 0x41, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 
    0x30, 0x30, 0x30, 0x30, 0x25, 0x33, 0x42, 0x54, 0x0f, 0x11, 0x61, 0x6e, 0x64, 0x72, 0x6f, 0x69, 
    0x64, 0x2e, 0x63, 0x6f, 0x6d, 0x3a, 0x70, 0x6b, 0x67, 0x63, 0x6f, 0x6d, 0x2e, 0x74, 0x75, 0x79, 
    0x61, 0x2e, 0x73, 0x6d, 0x61, 0x72, 0x74, 0x69, 0x6f, 0x74, 0xfe
};

STATIC VOID_T beacon_timer_cb_oprt_card_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID beacon_read_card_timer_handle = NULL;

nfc_tag_mgr_info_t nfc_tag_mgr_info = {0};
STATIC UINT8_T sg_oprt_card_mode = READ_CARD_MODE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

VOID_T tbl_lock_phonekey_oprt_card_timer_reset(UINT8_T mode)
{
    UINT16_T period = 200;

    if (beacon_read_card_timer_handle == NULL) {
        tal_sw_timer_create(beacon_timer_cb_oprt_card_timeout, NULL, &beacon_read_card_timer_handle);
    }

    if (beacon_read_card_timer_handle == NULL) {
        global_err_log_info("create beacon scan timer failed");
        return;
    }
    if (mode == READ_CARD_MODE) {
        period = 200;
    } else if (mode == SILENT_CARD_MODE) {
        period = 800;
    } else {
        return;
    }

    sg_oprt_card_mode = mode;
    tal_sw_timer_start(beacon_read_card_timer_handle, period, TAL_TIMER_ONCE);
}

STATIC VOID_T beacon_timer_cb_oprt_card_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_PHONEKEY;

    if (sg_oprt_card_mode == READ_CARD_MODE) {
        event.sub_evt = PHONEKEY_SUB_EVT_CARD_READ_TIMEOUT;
    } else if (sg_oprt_card_mode == SILENT_CARD_MODE) {
        event.sub_evt = PHONEKEY_SUB_EVT_FINISH_SILENT_CARD;
    } else {
        return;
    }
    tuya_smartlock_event_send(&event);
}

STATIC CHAR_T* replace_value(CHAR_T *url, CONST CHAR_T *key, CONST CHAR_T *new_value)
{
    CHAR_T *pos = strstr(url, key);
    if (pos) {
        pos += strlen(key); // skip key
        size_t value_len = strlen(new_value);
        memcpy(pos, new_value, value_len);
        return pos; // return addr of replacement content
    }
    return NULL; // if key not found, return NULL
}

#if (IS_INTEGRATED_WITH_LOCK_SDK)
OPERATE_RET fstorage_pk_ndef_info_read_data(UINT8_T *data, UINT16_T len)
{
    return tbs_storge_env_read_data(ENV_STORAGE_PHONEKEY_INFO_START_ADDR, data, len);
}

OPERATE_RET fstorage_pk_ndef_info_write_data(UINT8_T *data, UINT16_T len)
{
    UINT16_T space = PHONEKEY_INFO_TOTAL_SIZE;
    return tbs_storge_env_write_data(ENV_STORAGE_PHONEKEY_INFO_START_ADDR, data, len, space);
}
#endif

STATIC OPERATE_RET replace_pid_and_uuid_in_strings(CHAR_T *tag_ndef_info)
{
    UINT8_T sec_uuid[32];

    CHAR_T *pid_pos = strstr(tag_ndef_info, "pid%3A");
    CHAR_T *uuid_pos = strstr(tag_ndef_info, "uuid%3A");

    tbl_lock_phonekey_generate_secret_uuid(sec_uuid);
    if (pid_pos == NULL || uuid_pos == NULL) {
        tbl_lock_log_info("not find pid or uuid");
        memset(tag_ndef_info, 0, PHONEKEY_INFO_TOTAL_SIZE);
    } else {
        memcpy(pid_pos+strlen(PID_URL), tuya_ble_current_para.pid, tuya_ble_current_para.pid_len);
        memcpy(uuid_pos+strlen(UUID_URL), sec_uuid, 32);
        tbl_lock_log_hexdump_info("pid", tuya_ble_current_para.pid, tuya_ble_current_para.pid_len);
        tbl_lock_log_hexdump_info("uid", sec_uuid, 32);
    }
    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_phonekey_restore_factory_settings(VOID_T)
{
    UINT8_T *tag_ndef_info = NULL;

    tag_ndef_info = tal_malloc(PHONEKEY_INFO_TOTAL_SIZE);

    if (tag_ndef_info == NULL) {
        TAL_PR_ERR("phone key restore factory error");
        return OPRT_MALLOC_FAILED;
    }

    memset(tag_ndef_info, 0, PHONEKEY_INFO_TOTAL_SIZE);

    fstorage_pk_ndef_info_read_data(tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);
    tbl_lock_log_hexdump_info("flash read tag_ndef_info", tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);

    CHAR_T *start_pos = strstr((CHAR_T *)tag_ndef_info, "at=");
    CHAR_T *stop_pos = strstr((CHAR_T *)tag_ndef_info, "android");

    if (tag_ndef_info[0] == 0x03 && start_pos != NULL && stop_pos != NULL) {
        UINT16_T dev_pos = start_pos - (CHAR_T *)tag_ndef_info;
        UINT16_T android_pos = stop_pos - (CHAR_T *)tag_ndef_info;

        memset(tag_ndef_info+dev_pos, '0', android_pos-dev_pos-3);//T..android
        memcpy(tag_ndef_info+dev_pos, DFT_PAIR_INFO_URL, strlen(DFT_PAIR_INFO_URL));
    } else {
        // write default ndef msg
        memcpy(tag_ndef_info, default_ndef_msg, SIZEOF(default_ndef_msg));
    }

    CHAR_T *lk_src_pos = strstr((CHAR_T *)tag_ndef_info, "/l");
    if (lk_src_pos != NULL) {
        UINT16_T lk_pos = lk_src_pos - (CHAR_T *)tag_ndef_info;
        memcpy(tag_ndef_info+lk_pos, "/b0", 3);
    }

    replace_pid_and_uuid_in_strings((CHAR_T *)tag_ndef_info);

    fstorage_pk_ndef_info_write_data(tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);
    tdl_phonekey_ops.ndef_write_all(tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);
    tbl_lock_log_hexdump_info("ndef restore factory", tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);

    tal_free(tag_ndef_info);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_nfc_being_detected_handler(VOID_T)
{
    if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
        tbl_lock_log_info("dev fac stu, enter binding status");
        tbl_lock_trigger_enter_binding_network_status();
    } else if (tysl_app_mgt_data.phonekey_func_stu != 1) {
        tbl_lock_log_info("phone key func not ready");
    } else if (tysl_app_mgt_data.lock_stu.bits1.phonekey_unusable || tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable) {
        tbl_lock_log_info("phonekey unusable, pk: %d, ekeys: %d", tysl_app_mgt_data.lock_stu.bits1.phonekey_unusable, tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable);
    } else if (tysl_app_mgt_data.lock_stu.bits1.phonekey_locked || tysl_app_mgt_data.lock_stu.bits1.ekeys_locked) {
        tbl_lock_log_info("phonekey locked, pk: %d, ekeys: %d", tysl_app_mgt_data.lock_stu.bits1.phonekey_locked, tysl_app_mgt_data.lock_stu.bits1.ekeys_locked);
        interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_PHONEKEY);
    } else {
        tbl_lock_log_info("nfc detect");
        nfc_tag_mgr_info.scan_timestamp = tal_system_get_millisecond();
        if (tbl_lock_phonekey_beacon_scan_start() == OPRT_OK) {
            tbl_lock_phonekey_oprt_card_timer_reset(READ_CARD_MODE);

            memcpy(nfc_tag_mgr_info.rand, nfc_tag_mgr_info.rand_new, PKN_RAND_NUM_LEN);
            memcpy(nfc_tag_mgr_info.randstr, nfc_tag_mgr_info.randstr_new, PKN_RAND_NUM_LEN*2 + 1);
            memcpy(nfc_tag_mgr_info.seckey, nfc_tag_mgr_info.seckey_new, 16);
            nfc_tag_mgr_info.need_silent_state = 1;
        }
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_tag_info_init(VOID_T)
{
    UINT8_T *tag_ndef_info = tal_malloc(PHONEKEY_INFO_TOTAL_SIZE);
    TUYA_LOCK_CHECK_NULL_RETURN(tag_ndef_info, OPRT_MALLOC_FAILED);

    fstorage_pk_ndef_info_read_data(tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);

    nfc_tag_mgr_info.stu = 1;   // func off
    if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu && tysl_app_mgt_data.phonekey_func_stu != 2) {//0:off 1:on 2: not config
        CHAR_T *stu_str_map[2] = {"0", "1"}; //0:ready 1:func off
        tbl_lock_phonekey_generate_secret_key(nfc_tag_mgr_info.rand_new, nfc_tag_mgr_info.randstr_new, nfc_tag_mgr_info.seckey_new);

        nfc_tag_mgr_info.stu = !tysl_app_mgt_data.phonekey_func_stu;
        tbl_lock_log_info("phonekey func stu: %d", tysl_app_mgt_data.phonekey_func_stu);

        CHAR_T *rand_pos = replace_value((CHAR_T *)tag_ndef_info, "rand%3A", (CHAR_T *)nfc_tag_mgr_info.randstr_new);
        CHAR_T *stu_pos = replace_value((CHAR_T *)tag_ndef_info, "stu%3A", stu_str_map[nfc_tag_mgr_info.stu]);
        CHAR_T *ver_pos = replace_value((CHAR_T *)tag_ndef_info, "ver%3A", "0");  // encrypt ver

        nfc_tag_mgr_info.rand_offset = rand_pos - (CHAR_T *)tag_ndef_info;
        nfc_tag_mgr_info.stu_offset = stu_pos - (CHAR_T *)tag_ndef_info;
    } else if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu == 0) {
        replace_pid_and_uuid_in_strings((CHAR_T *)tag_ndef_info);
    } else {
        memset(tag_ndef_info, 0, PHONEKEY_INFO_TOTAL_SIZE);
    }

    tbl_lock_log_hexdump_info("pk tag init", tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);
    tdl_phonekey_ops.ndef_write_all(tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);
    tal_free(tag_ndef_info);

    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_app_passthrough_data_handler(UINT8_T *pdata, UINT16_T data_len)
{
    if (data_len == 0 || data_len > PHONEKEY_INFO_TOTAL_SIZE) {
        return OPRT_INVALID_PARM;
    }

    UINT8_T *buf = tal_malloc(PHONEKEY_INFO_TOTAL_SIZE);
    if (buf == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    memset(buf, 0, PHONEKEY_INFO_TOTAL_SIZE);
    memcpy(buf, pdata, data_len);

    tbl_lock_log_hexdump_info("rcv pk tag data:", buf, data_len);
    tbl_lock_phonekey_generate_secret_key(nfc_tag_mgr_info.rand_new, nfc_tag_mgr_info.randstr_new, nfc_tag_mgr_info.seckey_new);

    CHAR_T *rand_pos = replace_value((CHAR_T *)buf, "rand%3A", (CHAR_T *)nfc_tag_mgr_info.randstr_new);
    CHAR_T *stu_pos = replace_value((CHAR_T *)buf, "stu%3A", "0");
    replace_value((CHAR_T *)buf, "ver%3A", "0");

    nfc_tag_mgr_info.rand_offset = rand_pos - (CHAR_T *)buf;
    nfc_tag_mgr_info.stu_offset = stu_pos - (CHAR_T *)buf;
    tbl_lock_log_hexdump_info("write pk tag data:", buf, data_len);
    tbl_lock_log_info("rand_offset: %d, state_offset: %d", nfc_tag_mgr_info.rand_offset, nfc_tag_mgr_info.stu_offset);

    tdl_phonekey_ops.ndef_write_all(buf, data_len);
    fstorage_pk_ndef_info_write_data(buf, data_len);

    UINT8_T phonekey_func_stu = 1;
    tysl_app_mgt_data.phonekey_func_stu = phonekey_func_stu;
    nfc_tag_mgr_info.stu = !tysl_app_mgt_data.phonekey_func_stu;
    tbl_lock_storage_write_cfg_info(CFG_INFO_PHONEKEY_UNLOCK_STU_ADDR, (UINT8_T *)&phonekey_func_stu, 1);
    tal_free(buf);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_clear_nfc_msg(VOID_T)
{
    UINT8_T *buf = tal_malloc(PHONEKEY_INFO_TOTAL_SIZE);
    if (buf == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    memset(buf, 0, PHONEKEY_INFO_TOTAL_SIZE);

    tdl_phonekey_ops.ndef_write_all(buf, PHONEKEY_INFO_TOTAL_SIZE);
    fstorage_pk_ndef_info_write_data(buf, PHONEKEY_INFO_TOTAL_SIZE);
    tal_free(buf);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_tag_stu_setting(ENUM_PKN_DEV_STATE state)
{
    CHAR_T *stu_str_map[] = {"0", "1", "2"};

    if (state >= DEV_STATE_MAX || 2 == tysl_app_mgt_data.phonekey_func_stu) {
        return OPRT_INVALID_PARM;
    } else if (nfc_tag_mgr_info.stu == state) {
        return OPRT_OK;
    }

    UINT8_T *tag_ndef_info = tal_malloc(PHONEKEY_INFO_TOTAL_SIZE);
    if (tag_ndef_info == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    fstorage_pk_ndef_info_read_data(tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);

    if (state == EKEYS_LOCKED_RELEASE) {
        state = !tysl_app_mgt_data.phonekey_func_stu;
    }

    nfc_tag_mgr_info.stu = state;
    replace_value((CHAR_T *)tag_ndef_info, "stu%3A", stu_str_map[state]);
    replace_value((CHAR_T *)tag_ndef_info, "rand%3A", (CHAR_T *)nfc_tag_mgr_info.randstr_new);
    tbl_lock_log_hexdump_info("pk tag stu set", tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);

    tdl_phonekey_ops.ndef_write_all(tag_ndef_info, PHONEKEY_INFO_TOTAL_SIZE);
    tal_free(tag_ndef_info);
    return OPRT_OK;
}

#endif // (configUSE_PHONEKEY_MODULE)

