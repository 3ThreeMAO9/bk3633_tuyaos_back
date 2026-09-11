/**
 * @file tbl_lock_phonekey_beacon_parse.c
 * @brief This is tbl_lock_phonekey_beacon_parse file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */
#include "app_config.h"

#if (configUSE_PHONEKEY_MODULE)
#include "tbl_lock_phonekey_beacon_parse.h"
#include "tbl_lock_phonekey_include.h"

#include "tal_util.h"
#include "tal_log.h"
#include "tuya_ble_port.h"
#include "tal_ble_sha256.h"
#include "tal_ble_hmac.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT16_T pk_beacon_sn = 0;

STATIC VOID_T beacon_timer_cb_scan_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID beacon_scan_timer_handle = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T beacon_scan_timer_reset(VOID_T)
{
    if (beacon_scan_timer_handle == NULL) {
        tal_sw_timer_create(beacon_timer_cb_scan_timeout, NULL, &beacon_scan_timer_handle);
    }

    if (beacon_scan_timer_handle == NULL) {
        global_err_log_info("create beacon scan timer failed");
        return;
    }

    tal_sw_timer_start(beacon_scan_timer_handle, BEACON_SCAN_TIMEOUT_PERIOD, TAL_TIMER_ONCE);
}

STATIC VOID_T beacon_scan_timer_stop(VOID_T)
{
    if (beacon_scan_timer_handle != NULL) {
        tal_sw_timer_stop(beacon_scan_timer_handle);
        tal_sw_timer_delete(beacon_scan_timer_handle);
        beacon_scan_timer_handle = NULL;
    }
}

STATIC VOID_T beacon_timer_cb_scan_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    smartlock_evt_param_t event = {
        .evt_class = SMARTLOCK_EVT_CLASS_PHONEKEY,
        .sub_evt = PHONEKEY_SUB_EVT_BEACON_SCAN_TIMEOUT,
    };

    tuya_smartlock_event_send(&event);
}

STATIC OPERATE_RET tbl_lock_phonekey_beacon_pack(uint32_t sn, uint8_t *payload, uint32_t dp_data_len)
{
    UINT8_T package[31] = {0x02, 0x01, 0x06, 0x1B, 0x03};
    UINT8_T iv[16] = {0};

    package[5] = 0x18;
    package[6] = 0x00;
    package[7] = 0x01;
    package[8] = 0x80;
    package[9] = 0x01;
    package[10] = (sn >> 8) & 0xFF;
    package[11] = (sn) & 0xFF;
    package[12] = 0x22;
    package[13] = tal_util_crc8(payload,16);    //This byte is the CRC8 of the encrypted payload raw data (used for the integrity check of the entire packet data).

    memcpy(iv, nfc_tag_mgr_info.randstr_rsp, 16);
    tbl_lock_log_hexdump_info("rps payload data", payload, 16);
//    tbl_lock_log_hexdump_info("seckey", nfc_tag_mgr_info.seckey, 16);
//    tbl_lock_log_hexdump_info("iv", iv, 16);

    tuya_ble_aes128_cbc_encrypt(nfc_tag_mgr_info.seckey_rsp, iv, payload, 16, &package[14]);
    package[30] = tal_util_crc8(&package[5],25);

//    tbl_lock_log_hexdump_info("encryp payload data", &package[14], 16);
    tal_util_xor(&package[14], nfc_tag_mgr_info.seckey_rsp, 16, &package[14]);
//    tbl_lock_log_hexdump_info("encryp xor data", &package[14], 16);

    tuya_ble_gap_advertising_adv_data_update(package, 31);
    tbl_lock_log_hexdump_info("update encrypt xor beacon data", package, 31);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_beacon_report_handler(TAL_BLE_ADV_REPORT_T *p_adv_info)
{
    beacon_frame_s *p_beacon_frame;
    beacon_frame_s beacon_frame;
    UINT8_T beacon_frame_len = 0;
    UINT8_T payload[16];
    UINT8_T iv[16];

    if (OPRT_OK != tal_util_adv_report_parse(0x03, p_adv_info->p_data, p_adv_info->data_len, (UINT8_T **)&p_beacon_frame, &beacon_frame_len)) {
        return OPRT_NOT_FOUND;
    } else if (beacon_frame_len != 26) {
        return OPRT_NOT_FOUND;
    } else if (p_beacon_frame->head != 0x18) {  // head 0x18
        return OPRT_NOT_FOUND;
    }
        //!< p_beacon_frame may be changed while scanning
    memcpy((UINT8_T*)&beacon_frame, (UINT8_T*)p_beacon_frame, beacon_frame_len);

    if (memcmp(nfc_tag_mgr_info.last_beacon_data, p_adv_info->p_data, 31) == 0) {
        tbl_lock_log_hexdump_info("repeat beacon", p_adv_info->p_data, p_adv_info->data_len);
        return OPRT_INVALID_PARM;
    } else if (nfc_tag_mgr_info.beacon_scan_stu == FALSE) {
        tbl_lock_log_hexdump_info("ADV REPORT BUT SCAN STOP", p_adv_info->p_data, p_adv_info->data_len);
        return OPRT_INVALID_PARM;
    }

    tbl_lock_log_hexdump_info("ADV REPORT ALL", p_adv_info->p_data, p_adv_info->data_len);
//    tbl_lock_log_hexdump_info("ADV REPORT", (UINT8_T*)&beacon_frame, beacon_frame_len);
    tal_util_xor(beacon_frame.payload_y, nfc_tag_mgr_info.seckey, 16, beacon_frame.payload_y);

    if (beacon_frame.payload_xbyte.src_addr != 0x0180 || beacon_frame.payload_xbyte.dst_addr != 0x0100) {//0x8001 0x0001
        tbl_lock_log_info("beacon err addr");
        return OPRT_INVALID_PARM;
    } else if (beacon_frame.payload_xbyte.sub_cmd != 0x21 || beacon_frame.head != 0x18) {
        tbl_lock_log_info("beacon err sub cmd");
        return OPRT_INVALID_PARM;
    } else if (tal_util_crc8((UINT8_T*)&beacon_frame, 25) != beacon_frame.crc) {
        tbl_lock_log_info("beacon err, crc, %x %x", tal_util_crc8((UINT8_T*)&beacon_frame, 25), beacon_frame.crc);
        tbl_lock_log_info("rand: %s", nfc_tag_mgr_info.randstr);
        return OPRT_INVALID_PARM;
    }

    pk_beacon_sn = beacon_frame.payload_xbyte.sn;
    tal_util_reverse_byte((VOID_T*)&pk_beacon_sn, SIZEOF(UINT16_T));
    pk_beacon_sn++;

//    tbl_lock_log_hexdump_info("xor_data", beacon_frame.payload_y, 16);
    memcpy(iv, nfc_tag_mgr_info.randstr, 16);
    tuya_ble_aes128_cbc_decrypt(nfc_tag_mgr_info.seckey, iv, beacon_frame.payload_y, 16, payload);
    tbl_lock_log_hexdump_info("payload data", payload, 16);

    if (tal_util_crc8(payload, 16) != beacon_frame.payload_xbyte.check) {
        tbl_lock_log_info("beacon err, payload crc: %x %x", tal_util_crc8(payload, 16), beacon_frame.payload_xbyte.check);
        return OPRT_INVALID_PARM;
    }

    beacon_cmd_object_t *p_payload = (beacon_cmd_object_t *)payload;

    if (p_payload->cmd != TUYA_DP_PHONEKEY_UNLOCK || p_payload->len != 14) {
        tbl_lock_log_info("param error, cmd id: %d, cmd len: %d", p_payload->cmd, p_payload->len);
        return OPRT_INVALID_PARM;
    }

    memcpy(nfc_tag_mgr_info.last_beacon_data, p_adv_info->p_data, 31);

    memcpy(nfc_tag_mgr_info.randstr_rsp, nfc_tag_mgr_info.randstr, PKN_RAND_NUM_LEN*2 + 1);
    memcpy(nfc_tag_mgr_info.seckey_rsp, nfc_tag_mgr_info.seckey, 16);

    tbl_lock_phonekey_beacon_scan_stop();
    tbl_lock_ble_advertising_stop();

    smartlock_evt_param_t event;

    if (memcmp(p_payload->nfc_rand, nfc_tag_mgr_info.rand, PKN_RAND_NUM_LEN) != 0) {
        tbl_lock_log_info("rand num error");
        tbl_lock_log_hexdump_info("rand src:", nfc_tag_mgr_info.rand, PKN_RAND_NUM_LEN);
        tbl_lock_log_hexdump_info("rand dest:", p_payload->nfc_rand, PKN_RAND_NUM_LEN);
        event.phonekey_msg.operate_result = PHONEKEY_OPERATE_ERROR;
    } else {
        event.phonekey_msg.operate_result = PHONEKEY_OPERATE_SUCCESS;
    }

    event.evt_class = SMARTLOCK_EVT_CLASS_PHONEKEY;
    event.sub_evt = PHONEKEY_SUB_EVT_UNLOCK_MSG;
    tal_util_reverse_byte((VOID_T*)&p_payload->user_id, SIZEOF(UINT16_T));

    event.phonekey_msg.admin_stu = (p_payload->user_id>>15)&0x01;
    event.phonekey_msg.user_id = p_payload->user_id&0x7f;
    event.phonekey_msg.phonekey_value = p_payload->phonekey_value;
    tuya_smartlock_event_send(&event);

    event.sub_evt = PHONEKEY_SUB_EVT_BEACON_SCAN_FINISH;
    tuya_smartlock_event_send(&event);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_beacon_response(enum_phonekey_unlock_ret ret, UINT16_T user_id, UINT8_T admin_stu)
{
    UINT8_T response_beacon[16] = {0};
    SYS_TIME_T current_timestamp, time_period;

    if (user_id >= 0x7FFF || (admin_stu != 0 && admin_stu != 1) || ret > PK_UNLOCK_ALREADY_UNLOCK) {
        return OPRT_INVALID_PARM;
    }

    current_timestamp = tal_system_get_millisecond();
    time_period = (current_timestamp > nfc_tag_mgr_info.scan_timestamp)? \
                    (current_timestamp - nfc_tag_mgr_info.scan_timestamp): \
                    (0x4FFFFFFF - nfc_tag_mgr_info.scan_timestamp + current_timestamp); //0x4FFFFFFF related to bk3633 chip

    response_beacon[0] = TUYA_DP_PHONEKEY_UNLOCK;
    response_beacon[1] = 0x07;
    response_beacon[2] = ret;
    response_beacon[3] = (user_id>>8) &0xFF;
    response_beacon[4] = user_id&0xFF;
    if (admin_stu) {
        response_beacon[3] = response_beacon[3]|0x80;
    }

    response_beacon[5] = (time_period>>24) &0xFF;
    response_beacon[6] = (time_period>>16) &0xFF;
    response_beacon[7] = (time_period>>8) &0xFF;
    response_beacon[8] = time_period&0xFF;
    tbl_lock_log_info("unlock time period: %d", time_period);

    tbl_lock_phonekey_beacon_pack(pk_beacon_sn, response_beacon, 16);
    tbl_lock_ble_advertising_pending_start(ADV_HOLD_PHONEKEY_BEACON, BEACON_ADV_TIMEOUT_PERIOD);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_phonekey_beacon_scan_start(VOID_T)
{
    OPERATE_RET ret = OPRT_COM_ERROR;
    TAL_BLE_SCAN_PARAMS_T tal_scan_param = {
        .type = TAL_BLE_SCAN_TYPE_ACTIVE,
        .scan_interval = 50*8/5,    //!< unit: 0.625 ms
        .scan_window = 50*8/5,      //!< unit: 0.625 ms
        .timeout = 0,               //!< unit: 10 ms
        .filter_dup = 0,
    };

    if (!nfc_tag_mgr_info.beacon_scan_stu) {
        ret = tal_ble_scan_start(&tal_scan_param);
        if (ret == OPRT_OK) {
            beacon_scan_timer_reset();
            nfc_tag_mgr_info.beacon_scan_stu = TRUE;
        }
        tbl_lock_log_info("====> start scan beacon, ret: %d", ret);
    } else {
        tbl_lock_log_info("scan beacon already start, wait...");
    }
    return ret;
}

OPERATE_RET tbl_lock_phonekey_beacon_scan_stop(VOID_T)
{
    if (nfc_tag_mgr_info.beacon_scan_stu) {
        beacon_scan_timer_stop();
        
        nfc_tag_mgr_info.beacon_scan_stu = FALSE;
        tal_ble_scan_stop();
    }
    return OPRT_OK;
}

#endif

