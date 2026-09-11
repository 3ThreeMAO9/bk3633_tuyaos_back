/**
 * @file tbl_lock_ble_gw.c
 * @brief This is tbl_lock_ble_gw file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
#include "tbl_lock_ble_gw.h"
#include "tbl_lock_timer.h"
#include "tbl_lock_main.h"
#include "tbl_lock_dp_parse.h"
#include "tdl_lock_port_core.h"
#include "tal_ble_beacon.h"
#include "tal_ble_ccm.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TAL_BLE_BEACON_DATA_LEN_MAX  31

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
STATIC volatile UINT32_T dp_beacon_sn = 0;
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tbl_lock_hold_ble_gw_conn_request(UINT32_T keep_period, UINT32_T ble_adv_interval)
{
    (VOID_T) ble_adv_interval;

    if (tysl_app_mgt_data.request_ble_gw_conn_stu) {
        tbl_lock_log_info("already request ble gw conn");
        return OPRT_COM_ERROR;
    }

    // 1. set scan response data byte9 bit0=1
    // 2. set adv interval
    tbl_lock_ble_advertising_pending_start(ADV_HOLD_GW_CONN_REQ, keep_period);

    tysl_app_mgt_data.request_ble_gw_conn_stu = TRUE;
    tbl_lock_log_info("request ble gw conn");

    return OPRT_OK;
}

OPERATE_RET tbl_lock_release_ble_gw_conn_request(VOID_T)
{
    if (!tysl_app_mgt_data.request_ble_gw_conn_stu)
        return OPRT_COM_ERROR;

    tbl_lock_specific_adv_timeout_timer_stop();
    tysl_app_mgt_data.request_ble_gw_conn_stu = FALSE;

    // 1. clear scan response data byte9 bit0=0
    // 2. set adv interval
    tbl_lock_ble_advertising_pending_start(ADV_RELEASE_GW_CONN_REQ, TUYA_BLE_APP_CONTINUES_ADV_PERIOD);
    tbl_lock_log_info("release ble gw conn");

    return OPRT_OK;
}

#if (SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
OPERATE_RET ble_update_beacon_data_with_gw_req(uint32_t sn, uint8_t encrypt_mode, uint8_t gw_req, uint8_t *p_dp_data, uint32_t dp_data_len)
{
    uint8_t adv_len = 0;
    uint8_t iv[12] = {0};
    uint8_t mic[4] = {0};
    uint8_t key_md5[16] = {0};
    uint8_t scan_rsp[TAL_BLE_BEACON_DATA_LEN_MAX] = {0x17, 0xFF, 0xD0, 0x07};
    uint8_t scan_rsp_length = 0;

#if (TUYA_BLE_PROTOCOL_VERSION_HIGN >= 5)
    uint8_t adv_data[TAL_BLE_BEACON_DATA_LEN_MAX] = {0x02, 0x01, 0x06, 0x00, 0x16, 0x50, 0xFD};

    // Frame Control
    adv_data[7] = (TUYA_BLE_PROTOCOL_VERSION_HIGN      << PROTOCOL_VERSION_HIGN_OFFSET) | \
                  (TAL_BLE_BEACON_INCLUDE_ID           << INCLUDE_ID_OFFSET) | \
                  (TAL_BLE_BEACON_REQUEST_CONNECTION   << REQUEST_CONNECTION_OFFSET) | \
                  (TAL_BLE_BEACON_SHARE_FLAG           << SHARE_FLAG_OFFSET) | \
                  (TAL_BLE_BEACON_BOND_FLAG            << BOND_FLAG_OFFSET);
    adv_data[8] = (TAL_BLE_BEACON_SECURITY_V2_SUPPORT  << SECURITY_V2_SUPPORT_OFFSET) | \
                  (TAL_BLE_BEACON_SECURITY_V2_ENABLE   << SECURITY_V2_ENABLE_OFFSET) | \
                  (TAL_BLE_BEACON_GATEWAY_CONNECT_MODE << GATEWAY_CONNECT_MODE_OFFSET) | \
                  (TAL_BLE_BEACON_CONNECTIVITY         << CONNECTIVITY_OFFSET) | \
                  (TAL_BLE_BEACON_INCLUDE_DP_DATA      << INCLUDE_DP_DATA_OFFSET);
    adv_data[9] = (TAL_BLE_BEACON_INCLUDE_DP_DATA_V2   << INCLUDE_DP_DATA_V2_OFFSET) | \
                  (TAL_BLE_BEACON_ROAMING_FLAG         << ROAMING_FLAG_OFFSET) | \
                  (TAL_BLE_BEACON_ONLINE_STRATEGY      << ONLINE_STRATEGY_OFFSET);

    if (gw_req) {
        adv_data[7] |= 0x02;  //set connect request bit
    } else {
        adv_data[7] &= (~0x02);  //clear connect request bit
    }

    // Frame Counter
    adv_data[11] = (sn >> 24) & 0xFF;
    adv_data[12] = (sn >> 16) & 0xFF;
    adv_data[13] = (sn >>  8) & 0xFF;
    adv_data[14] = (sn >>  0) & 0xFF;

    // Dp Data
    if (encrypt_mode != 0) {
        if (dp_data_len > 12) {
            TUYA_BLE_LOG_ERROR("dp_data_len length error!!!");
            return -2; // OPRT_INVALID_PARM
        }

        iv[0] = adv_data[7];
        iv[1] = adv_data[8];
        iv[2] = adv_data[11];
        iv[3] = adv_data[12];
        iv[4] = adv_data[13];
        iv[5] = adv_data[14];
        memcpy(iv+6, iv, 6);

        if (encrypt_mode == 1) {
            adv_data[10] = 0x20; //DP Control

            tuya_ble_md5_crypt(tuya_ble_current_para.sys_settings.login_key_v2, LOGIN_KEY_V2_LEN, key_md5);
        } else if (encrypt_mode == 2) {
            adv_data[10] = 0x40; //DP Control

            tuya_ble_md5_crypt(tuya_ble_current_para.sys_settings.beacon_key, BEACON_KEY_LEN, key_md5);
        }

        TUYA_BLE_LOG_HEXDUMP_INFO("login_key_v2", tuya_ble_current_para.sys_settings.login_key_v2, LOGIN_KEY_V2_LEN);
        TUYA_BLE_LOG_HEXDUMP_INFO("beacon_key", tuya_ble_current_para.sys_settings.beacon_key, LOGIN_KEY_V2_LEN);
        TUYA_BLE_LOG_HEXDUMP_INFO("key_md5", key_md5, 16);
        aes_ccm_encrypt_and_tag(key_md5,
                                iv, 12,
                                NULL, 0,
                                p_dp_data, dp_data_len,
                                adv_data + 15,
                                mic, 4);

        TUYA_BLE_LOG_HEXDUMP_INFO("mic", mic, 4);
        adv_data[15 + dp_data_len + 0] = mic[0];
        adv_data[15 + dp_data_len + 1] = mic[1];
        adv_data[15 + dp_data_len + 2] = mic[2];
        adv_data[15 + dp_data_len + 3] = mic[3];

        adv_len = 15 + dp_data_len + 4;
    } else {
        if (dp_data_len > 16) {
            TUYA_BLE_LOG_ERROR("dp_data_len length error!!!");
            return -2; // OPRT_INVALID_PARM
        }

        adv_data[10] = 0x00; //DP Control

        memcpy(&adv_data[15], p_dp_data, dp_data_len);

        adv_len = 15 + dp_data_len;
    }

    adv_data[3] = adv_len - 4;
#else
    uint8_t adv_data[31] = {0x02, 0x01, 0x06, 0x03, 0x02, 0x50, 0xFD, 0x00, 0x16, 0x50, 0xFD};

    // Frame Control
    adv_data[11] = (TUYA_BLE_PROTOCOL_VERSION_HIGN      << PROTOCOL_VERSION_HIGN_OFFSET) | \
                  (TAL_BLE_BEACON_INCLUDE_ID           << INCLUDE_ID_OFFSET) | \
                  (TAL_BLE_BEACON_REQUEST_CONNECTION   << REQUEST_CONNECTION_OFFSET) | \
                  (TAL_BLE_BEACON_SHARE_FLAG           << SHARE_FLAG_OFFSET) | \
                  (TAL_BLE_BEACON_BOND_FLAG            << BOND_FLAG_OFFSET);
    adv_data[12] = (TAL_BLE_BEACON_SECURITY_V2_SUPPORT  << SECURITY_V2_SUPPORT_OFFSET) | \
                  (TAL_BLE_BEACON_SECURITY_V2_ENABLE   << SECURITY_V2_ENABLE_OFFSET) | \
                  (TAL_BLE_BEACON_GATEWAY_CONNECT_MODE << GATEWAY_CONNECT_MODE_OFFSET) | \
                  (TAL_BLE_BEACON_CONNECTIVITY         << CONNECTIVITY_OFFSET) | \
                  (TAL_BLE_BEACON_INCLUDE_DP_DATA      << INCLUDE_DP_DATA_OFFSET);

    if (gw_req) {
        adv_data[11] |= 0x02;  //set connect request bit
    } else {
        adv_data[11] &= (~0x02);  //clear connect request bit
    }

    // Frame Counter
    adv_data[14] = (sn >> 24) & 0xFF;
    adv_data[15] = (sn >> 16) & 0xFF;
    adv_data[16] = (sn >>  8) & 0xFF;
    adv_data[17] = (sn >>  0) & 0xFF;

    // Dp Data
    if (encrypt_mode) {
        if (dp_data_len > 12) {
            TUYA_BLE_LOG_ERROR("dp_data_len length error!!!");
            return -2; // OPRT_INVALID_PARM
        }

        iv[0] = adv_data[11];
        iv[1] = adv_data[12];
        iv[2] = adv_data[14];
        iv[3] = adv_data[15];
        iv[4] = adv_data[16];
        iv[5] = adv_data[17];
        memcpy(iv+6, iv, 6);

        if (encrypt_mode == 1) {
            adv_data[13] = 0x20; //DP Control

//            tuya_ble_md5_crypt(tuya_ble_current_para.sys_settings.login_key, 6, key_md5);
            tuya_ble_md5_crypt(tuya_ble_current_para.sys_settings.login_key_v2, LOGIN_KEY_V2_LEN, key_md5);
        } else if (encrypt_mode == 2) {
            adv_data[13] = 0x40; //DP Control

            tuya_ble_md5_crypt(tuya_ble_current_para.sys_settings.beacon_key, BEACON_KEY_LEN, key_md5);
        }

        TUYA_BLE_LOG_HEXDUMP_INFO("login_key_v2", tuya_ble_current_para.sys_settings.login_key_v2, LOGIN_KEY_V2_LEN);
        TUYA_BLE_LOG_HEXDUMP_INFO("beacon_key", tuya_ble_current_para.sys_settings.beacon_key, LOGIN_KEY_V2_LEN);
        TUYA_BLE_LOG_HEXDUMP_INFO("key_md5", key_md5, 16);

        aes_ccm_encrypt_and_tag(key_md5,
                                iv, 12,
                                NULL, 0,
                                p_dp_data, dp_data_len,
                                adv_data + 18,
                                mic, 4);

        adv_data[18 + dp_data_len + 0] = mic[0];
        adv_data[18 + dp_data_len + 1] = mic[1];
        adv_data[18 + dp_data_len + 2] = mic[2];
        adv_data[18 + dp_data_len + 3] = mic[3];

        adv_len = 18 + dp_data_len + 4;
    } else {
        if (dp_data_len > 16) {
            TUYA_BLE_LOG_ERROR("dp_data_len length error!!!");
            return -2; // OPRT_INVALID_PARM
        }

        adv_data[13] = 0x00; //DP Control

        memcpy(&adv_data[18], p_dp_data, dp_data_len);

        adv_len = 18 + dp_data_len;
    }

    adv_data[7] = adv_len - 8;
#endif

    scan_rsp[4] = tuya_ble_secure_connection_type();
    scan_rsp[5] = TUYA_BLE_DEVICE_COMMUNICATION_ABILITY>>8;
    scan_rsp[6] = TUYA_BLE_DEVICE_COMMUNICATION_ABILITY & 0xFF;

    if (tuya_ble_current_para.pid_len == 20) {
        scan_rsp[7] |= 0x01 ;
    } else {
        scan_rsp[7] &= (~0x01);
    }

    tuya_ble_device_id_encrypt_v4(&tuya_ble_current_para, adv_data, scan_rsp, TUYA_BLE_PROTOCOL_VERSION_HIGN);

    if (tuya_ble_current_para.adv_local_name_len > 0) {
        scan_rsp[24] = tuya_ble_current_para.adv_local_name_len + 1;
        scan_rsp[25] = 0x09;
        memcpy(&scan_rsp[26], tuya_ble_current_para.adv_local_name, tuya_ble_current_para.adv_local_name_len);
    }

    scan_rsp_length = ((tuya_ble_current_para.adv_local_name_len == 0) ? (-2) : (tuya_ble_current_para.adv_local_name_len) + 26);

    TUYA_BLE_LOG_HEXDUMP_INFO("adv_data", adv_data, adv_len);

    tuya_ble_gap_advertising_adv_data_update(adv_data, adv_len);
    tuya_ble_gap_advertising_scan_rsp_data_update(scan_rsp, scan_rsp_length);
    return 0;
}

OPERATE_RET tbl_lock_hold_ble_gw_doorbell_beacon(UINT32_T keep_period)
{
    UINT8_T dp_data[3];
    UINT8_T gw_req = 0;

    if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
        tbl_lock_log_info("device not bonded, disable doorbell beacon");
        return OPRT_COM_ERROR;
    }

    if (BONDING_CONN != tuya_ble_connect_status_get()) {
        gw_req = 1;
    }

    tbl_lock_log_info("start ble gw doorbell beacon, req conn: %d", gw_req);
    dp_data[0] = TUYA_DP_RECORD_DOORBELL_CALL;
    dp_data[1] = 0x11;  //bool<<4|0x01
    dp_data[2] = 0;

    if (gw_req == 0) {
        keep_period = 3000;
    }
    ble_update_beacon_data_with_gw_req(dp_beacon_sn++, 1, gw_req, dp_data, 3);

    tbl_lock_ble_advertising_pending_start(ADV_HOLD_DOORBELL_BEACON, keep_period);
    
    tysl_app_mgt_data.request_doorbell_beacon_stu = TRUE;

    return OPRT_OK;
}

OPERATE_RET tbl_lock_release_ble_gw_doorbell_beacon(VOID_T)
{
    if (!tysl_app_mgt_data.request_doorbell_beacon_stu) {
        global_err_log_info("request_doorbell_beacon_stu == false");
        return OPRT_COM_ERROR;
    }

    tbl_lock_specific_adv_timeout_timer_stop();
    tysl_app_mgt_data.request_doorbell_beacon_stu = FALSE;

    tuya_ble_adv_change();
    tbl_lock_ble_advertising_pending_start(ADV_RELEASE_DOORBELL_BEACON, TUYA_BLE_APP_CONTINUES_ADV_PERIOD);
    tbl_lock_log_info("release doorbell beacon");
    return OPRT_OK;
}
#endif // SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL

#endif

