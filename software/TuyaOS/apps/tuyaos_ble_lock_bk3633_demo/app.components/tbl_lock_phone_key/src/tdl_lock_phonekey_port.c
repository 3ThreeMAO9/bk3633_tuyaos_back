/**
 * @file tdl_lock_pk_port.c
 * @brief This is tdl_lock_pk_port file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */
#include "app_config.h"

#if (!IS_INTEGRATED_WITH_LOCK_SDK)
#include "tbl_lock_phonekey_include.h"
#include "tuya_ble_type.h"
#include "tuya_ble_api.h"
#include "tal_memory.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T beacon_timer_cb_adv_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID beacon_adv_timer_handle = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T tuya_smartlock_bll_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    smartlock_evt_param_t *event = (smartlock_evt_param_t *)data;

    switch (event->evt_class) {
#if (configUSE_PHONEKEY_MODULE)
        case SMARTLOCK_EVT_CLASS_PHONEKEY:
            tbl_lock_phonekey_event_handler(event);
            break;
#endif
        case SMARTLOCK_EVT_CLASS_COMMON:
            if (event->sub_evt == PHONEKEY_SUB_EVT_BEACON_ADV_TIMEOUT) {
                tbl_lock_ble_advertising_pending_start(ADV_RELEASE_PHONEKEY_BEACON, 0);
            }
        break;

        default:
            break;
    }

    if (data != NULL) {
        tal_free(data);
    }
}

INT32_T tuya_smartlock_event_send(smartlock_evt_param_t *comm_event)
{
    tuya_ble_custom_evt_t event;

    smartlock_evt_param_t *param = tal_malloc(SIZEOF(smartlock_evt_param_t));

    if (NULL == param) {
        global_err_log_info("%s malloc failed.", __func__);
        return -1;
    }
    
    memcpy(param, comm_event, SIZEOF(smartlock_evt_param_t));
    event.evt_id = 0;
    event.data = param;
    event.custom_event_handler = tuya_smartlock_bll_sched_event_handler;

    UINT8_T ret = tuya_ble_custom_event_send(event);
    if (ret != 0) {
        tal_free(param);
    }

    return ret;
}

STATIC VOID_T beacon_adv_timer_reset(VOID_T)
{
    if (beacon_adv_timer_handle == NULL) {
        tal_sw_timer_create(beacon_timer_cb_adv_timeout, NULL, &beacon_adv_timer_handle);
    }

    if (beacon_adv_timer_handle == NULL) {
        global_err_log_info("create beacon scan timer failed");
        return;
    }

    tal_sw_timer_start(beacon_adv_timer_handle, BEACON_ADV_TIMEOUT_PERIOD, TAL_TIMER_ONCE);
}

STATIC VOID_T beacon_adv_timer_stop(VOID_T)
{
    if (beacon_adv_timer_handle != NULL) {
        tal_sw_timer_stop(beacon_adv_timer_handle);
        tal_sw_timer_delete(beacon_adv_timer_handle);
        beacon_adv_timer_handle = NULL;
    }
}

STATIC VOID_T beacon_timer_cb_adv_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    smartlock_evt_param_t event = {
        .evt_class = SMARTLOCK_EVT_CLASS_COMMON,
        .sub_evt = PHONEKEY_SUB_EVT_BEACON_ADV_TIMEOUT,
    };

    tuya_smartlock_event_send(&event);
}

#if (configUSE_PHONEKEY_MODULE)
TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_ndef_write_partial(UINT32_T addr, UINT8_T *p_buffer, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_ndef_read_all(UINT8_T *p_buffer, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_ndef_write_all(UINT8_T *p_buffer, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_silent_state_setting(BOOL_T state)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_drv_init(phonekey_send_msg_to_app cb)
{
    return OPRT_OK;
}

tdl_phonekey_ops_t tdl_phonekey_ops = {
    .ndef_write_partial     = &tdd_phonekey_ndef_write_partial,
    .ndef_read_all          = &tdd_phonekey_ndef_read_all,
    .ndef_write_all         = &tdd_phonekey_ndef_write_all,
    .silent_state_setting   = &tdd_phonekey_silent_state_setting,
    .init                   = &tdd_phonekey_drv_init,
};

// 以下接口需要在其他地方实现
// tbl_lock_ekeys_update_match_err_state 每次phone key解锁失败或超时调用，记录解锁失败次数，超过一定次数后门锁锁定一定时间
TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_ekeys_update_match_err_state(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, INT32_T match_result, UINT16_T ret)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_user_auth_failed(VOID_T)
{
// 【用户验证失败】
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_continue_retry_errs_locking(ENUM_OPEN_LOCK_EKEYS_TYPE open_lock_type)
{
// 【交互 - 试错锁定】
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_already_unlock_pending_handler(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type)
{
    //如果本次解锁前，锁已经处于打开状态了，返回OPRT_COM_ERROR
    return OPRT_OK;
}

TYSL_EKEYS_ATTR_ERR_CODE tbl_lock_ekeys_ekeys_match_directly(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT64_T ekey_content, UINT8_T ekey_content_len, UINT16_T *ekey_index)
{
    //验证phone key是否有解锁权限，如果允许解锁，返回>=0的值，如果不允许解锁，返回负值
    return 1;
}

OPERATE_RET tbl_lock_auth_success_open_doorlock_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T ekeys_sn)
{
    //验证密钥成功后解锁相关的逻辑，控制电机开关锁，电量判断，日志保存上报，清除密钥锁定状态，声光交互等
    
    return OPRT_OK;
}

OPERATE_RET tbl_lock_vbat_lowpower_led_indicate(VOID_T)
{
    //判断如果电量低，操作低电指示灯提示
    return OPRT_OK;
}

OPERATE_RET tbl_lock_trigger_enter_binding_network_status(VOID_T)
{
    //设备进入配网状态
    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_write_cfg_info(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    //保存phone key功能的状态 0:关闭 1:打开 2:未配置 通过DP94修改
    return OPRT_OK;
}


#define NFC_TAG_INFO_ADDR   0x70000
OPERATE_RET fstorage_pk_ndef_info_read_data(UINT8_T *data, UINT16_T len)
{
    // 替换为自己的卡片信息擦读写接口，卡片信息需要分配256字节
    return tuya_ble_nv_read(NFC_TAG_INFO_ADDR, data, len);
}

OPERATE_RET fstorage_pk_ndef_info_write_data(UINT8_T *data, UINT16_T len)
{
    // 替换为自己的卡片信息擦读写接口，卡片信息需要分配256字节
    tuya_ble_nv_erase(NFC_TAG_INFO_ADDR, 0x1000);
    tuya_ble_nv_write(NFC_TAG_INFO_ADDR, data, len);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_ble_advertising_pending_start(UINT8_T adv_start_evt, UINT32_T period)
{
    TAL_BLE_ADV_PARAMS_T adv_param = {
        .adv_interval_min = 100*8/5,    //adv intv 100ms
        .adv_interval_max = 100*8/5,
        .adv_type = TAL_BLE_ADV_TYPE_CS_UNDIR,
    };

    switch (adv_start_evt) {
        case ADV_HOLD_PHONEKEY_BEACON:
            adv_param.adv_interval_min = 20*8/5;
            adv_param.adv_interval_max = 20*8/5;
            tal_ble_advertising_start(&adv_param);
            beacon_adv_timer_reset();
            tbl_lock_log_info("hold phonekey adv start, period: %d", period);
        break;

        case ADV_RELEASE_PHONEKEY_BEACON:
            tuya_ble_adv_change(); //改回正常的广播内容

            if (tuya_ble_connect_status_get() == BONDING_CONN \
                || tuya_ble_connect_status_get() == BONDING_UNAUTH_CONN) {
                tal_ble_advertising_stop();
                tbl_lock_log_info("ble already connect, release phonekey adv - stop it");
                return OPRT_OK;
            }

            tal_ble_advertising_start(&adv_param);
            tbl_lock_log_info("release phonekey adv");
        break;

        default:
        break;
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_ble_advertising_stop(VOID_T)
{
    tal_ble_advertising_stop();
    tbl_lock_log_info("lock ble adv stop");
    return OPRT_OK;
}
#endif

#endif


