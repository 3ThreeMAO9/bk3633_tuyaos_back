/**
 * @file tbl_lock_ble_parts.c
 * @brief This is tbl_lock_ble_parts file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_BLE_MODULE || TUYA_BLE_FEATURE_EXT_MODULE_ENABLE || M2M_BLE_MODULE)
#include "tbl_lock_ble_parts.h"
#include "tbl_lock_ble_parts_storage.h"
#include "tbl_lock_dp_report.h"
#include "tbl_lock_dp_parse_ble_pro.h"
#include "tbl_lock_record_mgr.h"
#include "tbl_lock_comm.h"
#include "tbl_lock_main.h"
#include "tbl_lock_operate_lock.h"
#include "tdl_lock_port_core.h"
#if (configSUPPORT_BLE_IBEACON)
#include "tbl_lock_ble_ibeacon.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT16_T export_slave_id = 0;
STATIC UINT8_T already_export_slave_id = FALSE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC UINT16_T tbl_lock_parts_export_slave_id(VOID_T)
{
    if (!already_export_slave_id) {
        fstorage_ble_parts_slave_info_read_data(0, (UINT8_T *)&export_slave_id, 2);
        tbl_lock_log_info("export slave id=[%d]", export_slave_id);

        already_export_slave_id = TRUE;
    }

    return export_slave_id;
}

STATIC OPERATE_RET tbl_lock_parts_storage_slave_id(UINT16_T slave_id)
{
    fstorage_ble_parts_slave_info_write_data(0, (UINT8_T *)&slave_id, 2);
    tbl_lock_log_info("import slave id->[%d]", slave_id);

    export_slave_id = slave_id;
    already_export_slave_id = FALSE;

    return OPRT_OK;
}

UINT8_T tbl_lock_parts_get_fitting_count(VOID_T)
{
    INT8_T find_counts = 0;
    master_info_store_t *p_master_data = NULL;

    p_master_data = (master_info_store_t *)tal_malloc(SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    TUYA_LOCK_CHECK_NULL_RETURN(p_master_data, -1);

    fstorage_ble_parts_master_info_read_data(0, (UINT8_T *)p_master_data, SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);

    for (INT32_T i=0; i<STORAGE_MASTER_INFO_MAX_ITEMS; i++) {
        if (p_master_data[i].info.id != 0xFFFF && p_master_data[i].info.id != 0x00) {
            find_counts++;
        }
    }
    
    tal_free(p_master_data);
    return find_counts;
}

STATIC OPERATE_RET tbl_lock_parts_storage_master_info(master_info_store_t *master_info)
{
    OPERATE_RET ret = OPRT_OK;
    INT32_T find_index = -1;
    master_info_store_t *p_master_data = NULL;

    p_master_data = (master_info_store_t *)tal_malloc(SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    TUYA_LOCK_CHECK_NULL_RETURN(p_master_data, -1);

    fstorage_ble_parts_master_info_read_data(0, (UINT8_T *)p_master_data, SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);

    for (INT32_T i=0; i<STORAGE_MASTER_INFO_MAX_ITEMS; i++) {
        if (p_master_data[i].info.id == master_info->info.id) {
            find_index = i;
            break;
        } else if (p_master_data[i].info.id == 0x00) {
            if (find_index == -1) {
                find_index = i;
            }
        }
    }

    if (find_index == -1) {
        ret = OPRT_COM_ERROR;
    } else {
        ret = OPRT_OK;

        tbl_lock_log_info("add master/ble parts: index=[%d] id=[%x] srand=[%s]", find_index, master_info->info.id, master_info->info.srand);
        fstorage_ble_parts_master_info_write_data(SIZEOF(master_info_store_t)*find_index, (UINT8_T *)master_info, SIZEOF(master_info_store_t));
    }

    tal_free(p_master_data);
    return ret;
}

STATIC OPERATE_RET tbl_lock_parts_delete_master_info(BOOL_T is_all, UINT16_T master_id)
{
    OPERATE_RET ret = OPRT_COM_ERROR;
    master_info_store_t *p_master_data = NULL;

    p_master_data = (master_info_store_t *)tal_malloc(SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    TUYA_LOCK_CHECK_NULL_RETURN(p_master_data, OPRT_MALLOC_FAILED);

    fstorage_ble_parts_master_info_read_data(0, (UINT8_T *)p_master_data, SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);

    if (is_all) {
        // del all masters
        memset(p_master_data, 0x00, SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
        ret = OPRT_OK;
    } else {
        for (INT32_T i=0; i<STORAGE_MASTER_INFO_MAX_ITEMS; i++) {
            if (p_master_data[i].info.id == master_id) {
                ret = OPRT_OK;
                tbl_lock_log_info("del master/ble parts: index=[%d] id=[%x] srand=[%s]", i, p_master_data[i].info.id, p_master_data[i].info.srand);
                memset(&p_master_data[i].info, 0x00, SIZEOF(master_info_store_t));
                break;
            }
        }
    }

    if (ret == OPRT_OK) {
        fstorage_ble_parts_master_info_write_data(0, (UINT8_T *)p_master_data, SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    }

    tal_free(p_master_data);
    return OPRT_OK;
}

STATIC BOOL_T tbl_lock_parts_is_master_info_empty(VOID_T)
{
    BOOL_T ret = TRUE;
    master_info_store_t *p_master_data = NULL;
    master_info_store_t cmp_master_info;

    p_master_data = (master_info_store_t *)tal_malloc(SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    TUYA_LOCK_CHECK_NULL_RETURN(p_master_data, FALSE);

    fstorage_ble_parts_master_info_read_data(0, (UINT8_T *)p_master_data, SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    memset(&cmp_master_info.info, 0x00, SIZEOF(master_info_store_t));

    for (INT32_T i=0; i<STORAGE_MASTER_INFO_MAX_ITEMS; i++) {
        if (memcmp(&p_master_data[i].info, &cmp_master_info.info, SIZEOF(master_info_store_t)) != 0) {
            ret = FALSE;
            break;
        }
    }

    tal_free(p_master_data);
    return ret;
}

STATIC BOOL_T tbl_lock_parts_is_specified_master_exist(UINT16_T master_id, BOOL_T cmp_srand, UINT8_T *srand)
{
    BOOL_T ret = FALSE;
    master_info_store_t *p_master_data = NULL;

    p_master_data = (master_info_store_t *)tal_malloc(SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    TUYA_LOCK_CHECK_NULL_RETURN(p_master_data, FALSE);

    fstorage_ble_parts_master_info_read_data(0, (UINT8_T *)p_master_data, SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    for (INT32_T i=0; i<STORAGE_MASTER_INFO_MAX_ITEMS; i++) {
        if (p_master_data[i].info.id == master_id) {
            if (!cmp_srand) {
                ret = TRUE;
                break;
            }

            //tbl_lock_log_info("cmp master info: index=[%d] id=[%x] srand=[%s]", i, pMaster_Data[i].info.id, pMaster_Data[i].info.srand);
            if (memcmp(&p_master_data[i].info.srand, srand, MASTER_SRAND_LEN) == 0) {
                ret = TRUE;
                break;
            }
        }
    }

    tal_free(p_master_data);
    return ret;
}

ENUM_BLE_PARTS_OP_RET tbl_lock_parts_dp_pair_or_unbind(tuya_set_master_srand_num_type *info)
{
    ENUM_BLE_PARTS_OP_RET err_code = BLE_PARTS_OP_SUCCESS;
    UINT8_T tmp_srand[MASTER_SRAND_LEN] = {0};
    UINT16_T storage_slave_id;

    info->masterid = WORD_SWAP(info->masterid);
    info->slaveid = WORD_SWAP(info->slaveid);
    info->masterid_new = WORD_SWAP(info->masterid_new);

    if (info->masterid != 0xFFFF) {
        return BLE_PARTS_ERR_MASTER_ID;
    }

    BOOL_T is_first_add = tbl_lock_parts_is_master_info_empty();
    if (is_first_add) {
        /* first add, the srand number is all zero */
        if (memcmp(info->srand, tmp_srand, MASTER_SRAND_LEN) != 0) {
            err_code = BLE_PARTS_ERR_MASTER_SRAND_NUM;
        }
    } else {
        /* not first add, check the slaveid and random number */
        storage_slave_id = tbl_lock_parts_export_slave_id();

        if (info->slaveid != storage_slave_id) {
            err_code = BLE_PARTS_ERR_SLAVER_ID;
        } else if (!tbl_lock_parts_is_specified_master_exist(info->masterid, TRUE, info->srand)) {
            err_code = BLE_PARTS_ERR_MASTER_SRAND_NUM;
        }
    }

    if (err_code != BLE_PARTS_OP_SUCCESS) {
        return err_code;
    } else if (info->operation > 0x01) {
        err_code = BLE_PARTS_ERR_PARAM;
    } else if (info->operation == 0x00) {
        /* add master/ble parts */
        if (is_first_add) {
            tbl_lock_parts_storage_slave_id(info->slaveid);
        }

        master_info_store_t master_info;
        master_info.info.id = info->masterid_new;
        memcpy(master_info.info.srand, info->srand_new, MASTER_SRAND_LEN);
        if (tbl_lock_parts_storage_master_info(&master_info)) {
            err_code = BLE_PARTS_ERR_CAPACITY_FULL;
        }
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
        tbl_lock_ble_advertising_pending_start(ADV_BLE_EVT_CONNECT, TUYA_BLE_APP_CONTINUES_ADV_PERIOD);
#endif
    } else if (info->operation == 0x01) {
        /* del master/ble parts */
        if (tbl_lock_parts_delete_master_info(FALSE, info->masterid_new)) {
            err_code = BLE_PARTS_ERR_OPERATE;
        }
    }

    return err_code;
}

ENUM_BLE_PARTS_OP_RET tbl_lock_parts_dp_master_open_lock(tuya_master_open_lock_type *info, UINT16_T dp_data_len)
{
    INT32_T err_code = BLE_PARTS_OP_SUCCESS;
    UINT8_T user_id;

    /* copy raw data as record */
    UINT8_T ble_parts_dp_data[128] = {0};
    UINT8_T ble_parts_dp_data_len = dp_data_len;

    /* storage ble parts info */
    ble_parts_dp_data[0] = (UINT8_T)(info->slaveid);
    ble_parts_dp_data[1] = (UINT8_T)(info->slaveid >> 8);
    ble_parts_dp_data[2] = (UINT8_T)(info->masterid);
    ble_parts_dp_data[3] = (UINT8_T)(info->masterid >> 8);
    memcpy(&ble_parts_dp_data[4], &(info->srand), (dp_data_len-4));

    info->masterid = WORD_SWAP(info->masterid);
    info->slaveid = WORD_SWAP(info->slaveid);
    tbl_lock_log_info("masterid=[%x] slaveid=[%d]", info->masterid, info->slaveid);

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE == 0)
    if (!tbl_lock_parts_is_specified_master_exist(info->masterid, FALSE, NULL)) {
        return BLE_PARTS_ERR_MASTER_ID;
    } else if (info->slaveid != tbl_lock_parts_export_slave_id()) {
        return BLE_PARTS_ERR_SLAVER_ID;
    } else if (!tbl_lock_parts_is_specified_master_exist(info->masterid, TRUE, info->srand)) {
        return BLE_PARTS_ERR_MASTER_SRAND_NUM;
    }
#endif

    if (info->operation == 0x00) {
        /* close doorlock */
        /* master/ble parts unlock */
        if (tuya_smartlock_operate_doorlock(TRUE, CLOSE_LOCK_KEEP, AUTHENTICATION_TYPE_BLE, 0xffff)) {
            /* storage master/ble parts open lock record */
            if (ble_parts_dp_data_len > RECORD_PAYLOAD_MAXSIZE) {
                tbl_lock_log_info("warning!!! ble parts record info len over RECORD_PAYLOAD_MAXSIZE");
            } else {
                tbl_lock_log_hexdump_info("parts record: ", ble_parts_dp_data, ble_parts_dp_data_len);
                tbl_lock_record_push_record_force_storage(0xFF, TUYA_SBP_DP_LOCK_OPENED_RECORD, DT_RAW, ble_parts_dp_data, ble_parts_dp_data_len);
            }
        }
    } else if (info->operation == 0x01) {
#if (configSUPPORT_MECHANICAL_ANTILOCK || ELECT_ANTILOCK_RESTRICTS_ALL_REGULAR_USER || ELECT_ANTILOCK_RESTRICTS_ALL_USER)
        UINT8_T admin_stu = 1;  //previously panel can not differentiate regular user, directly allow unlock
        if ((info->open_meth == 0x00 || info->open_meth == 0xF0) && (dp_data_len > 19)) {
            // ble_lock_2.0 add admin stu
            admin_stu = info->open_meth_info[1];
        }

        if (FALSE != tbl_lock_anti_lock_mode_restricts_unlocking_pending(admin_stu)) {
            return BLE_PARTS_OP_FAILED;
        }
#endif

        /* open doorlock */
        if (FALSE == tbl_lock_repeat_unlock_permission_pending()) {
            return BLE_PARTS_OP_SUCCESS;
        }

        if (info->open_meth == 0x00) {
            /* tuya app unlock */
            user_id = info->open_meth_info[0];
            if (tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_BLE, user_id)) {
                tbl_lock_push_auth_record_policy(user_id, AUTHENTICATION_TYPE_BLE, user_id);
            }
        }
#if (configSUPPORT_BLE_IBEACON)
        else if (info->open_meth == 0xF0) {
            user_id = info->open_meth_info[0];
            tbl_lock_ble_ibeacon_near_field_unlock_handler(user_id);
        }
#endif
        else {
            /* master/ble parts unlock *///
            if (tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_BLE, 0xffff)) {
                /* storage master/ble parts open lock record */
                if (ble_parts_dp_data_len > RECORD_PAYLOAD_MAXSIZE) {
                    tbl_lock_log_info("warning!!! ble parts record info len over RECORD_PAYLOAD_MAXSIZE");
                } else {
                    tbl_lock_log_hexdump_info("parts record: ", ble_parts_dp_data, ble_parts_dp_data_len);
                    tbl_lock_record_push_record_force_storage(0xFF, TUYA_SBP_DP_LOCK_OPENED_RECORD, DT_RAW, ble_parts_dp_data, ble_parts_dp_data_len);
                }
            }
        }

        err_code = BLE_PARTS_OP_SUCCESS;
    } else {
        err_code = BLE_PARTS_ERR_PARAM;
    }

    return err_code;
}

ENUM_BLE_PARTS_OP_RET tbl_lock_parts_dp_set_remote_unlock_secret_key(tuya_master_remote_unlock_secret_key_type *info)
{
    INT32_T err_code = BLE_PARTS_OP_SUCCESS;

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE == 0)
    info->masterid = WORD_SWAP(info->masterid);
    info->slaveid  = WORD_SWAP(info->slaveid);
    tbl_lock_log_info("masterid=[%x] slaveid=[%d]", info->masterid, info->slaveid);

    if (info->masterid != 0xFFFF) {
        return BLE_PARTS_ERR_MASTER_ID;
    } else if (info->slaveid != tbl_lock_parts_export_slave_id()) {
        return BLE_PARTS_ERR_SLAVER_ID;
    } else if (!tbl_lock_parts_is_specified_master_exist(info->masterid, TRUE, info->srand)) {
        return BLE_PARTS_ERR_MASTER_SRAND_NUM;
    }
#endif

    remote_unlock_secret_key_t *secret_key_info = (remote_unlock_secret_key_t *)(&info->remote_secret_key);
    secret_key_info->user_id    = WORD_SWAP(secret_key_info->user_id);
    secret_key_info->start_time = DWORD_SWAP(secret_key_info->start_time);
    secret_key_info->end_time   = DWORD_SWAP(secret_key_info->end_time);
    secret_key_info->used_nums  = WORD_SWAP(secret_key_info->used_nums);
    tbl_lock_storage_write_cfg_info(CFG_INFO_REMOTE_UNLOCK_SECRET_KEY_ADDR, (UINT8_T *)secret_key_info, SIZEOF(remote_unlock_secret_key_t));
    tbl_lock_log_info("set remote unlock secret key success");

    return err_code;
}

ENUM_BLE_PARTS_OP_RET tbl_lock_parts_upload_records_response_handler(UINT8_T *p_data, UINT32_T p_data_len)
{
    (VOID_T)(p_data_len);
    INT32_T err_code = BLE_PARTS_OP_SUCCESS;
    req_upload_reocrds_response_type *info = (req_upload_reocrds_response_type *)(&p_data[0]);

    info->masterid = WORD_SWAP(info->masterid);
    info->slaveid  = WORD_SWAP(info->slaveid);

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE == 0)
    if (info->masterid != 0xFFFF) {
        err_code = BLE_PARTS_ERR_MASTER_ID;
    } else if (info->slaveid != tbl_lock_parts_export_slave_id()) {
        err_code = BLE_PARTS_ERR_SLAVER_ID;
    } else if (!tbl_lock_parts_is_specified_master_exist(info->masterid, TRUE, info->srand)) {
        err_code = BLE_PARTS_ERR_MASTER_SRAND_NUM;
    } else if (info->fixed_value != 0x00) {
        err_code = BLE_PARTS_ERR_PARAM;
    }
#endif

    if (err_code != BLE_PARTS_OP_SUCCESS) {
        global_err_log_info("upload records response handler, err_code=[%d]", err_code);
        return err_code;
    }

    /* app notfiy, dev can report history records */
    tbl_lock_log_info("app notify, dev can upload history records");

    smartlock_evt_param_t post_evt;
    post_evt.evt_class = SMARTLOCK_EVT_CLASS_RECORD;
    post_evt.sub_evt = RECORD_SUB_EVT_NOTFIY_TRANSMIT_HISTORY_RECORD;
    post_evt.connect_msg.target = BLE_CHANNEL;
    post_evt.connect_msg.stu = LINK_CONNECT;
    tuya_smartlock_event_send(&post_evt);

    return err_code;
}

OPERATE_RET tbl_lock_parts_request_upload_records(VOID_T)
{
    UINT16_T slave_id = tbl_lock_parts_export_slave_id();
    UINT8_T dp_data[3] = {0};

    dp_data[0] = (UINT8_T)(slave_id >> 8);
    dp_data[1] = (UINT8_T)(slave_id);
    dp_data[2] = 0x01;
    tbl_lock_dp_object_report(TUYA_SBP_DP_REQ_RECORD_REPORT, DT_RAW, dp_data, 3);

    return OPRT_OK;
}

#endif // (configUSE_BLE_MODULE || TUYA_BLE_FEATURE_EXT_MODULE_ENABLE || M2M_BLE_MODULE)

