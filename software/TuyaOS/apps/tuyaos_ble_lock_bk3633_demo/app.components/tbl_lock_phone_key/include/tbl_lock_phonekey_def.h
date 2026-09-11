/**
 * @file tbl_lock_phonekey_def.h
 * @brief This is tbl_lock_phonekey_def file
 * @version 1.0
 * @date 2024-08-21
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PHONEKEY_DEF_H__
#define __TBL_LOCK_PHONEKEY_DEF_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "app_config.h"

#if (!IS_INTEGRATED_WITH_LOCK_SDK)

#include "tal_sw_timer.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define PHONEKEY_INFO_TOTAL_SIZE        ( 256 )

typedef enum {
    // phone key operate result enum
    PHONEKEY_OPERATE_SUCCESS           = 0,  //!< operate success

    PHONEKEY_OPERATE_ERROR             = -1, //!< operate error
} ENUM_PHONEKEY_OPERATE_RESULT;

/**@brief     ekyes type */
typedef enum {
    OPEN_LOCK_TYPE_NONE = 0,
    OPEN_LOCK_TYPE_PWD,
    OPEN_LOCK_TYPE_NFC,
    OPEN_LOCK_TYPE_FP,
    OPEN_LOCK_TYPE_FACE,
    OPEN_LOCK_TYPE_PALM_VEIN,                   //!< palm vein or palm print
    OPEN_LOCK_TYPE_FINGER_VEIN,                 //!< finger print
    OPEN_LOCK_TYPE_WRC,                         //!< wireless remote controller
    OPEN_LOCK_TYPE_IRIS = 0x09,                 //!< iris
    OPEN_LOCK_TYPE_PHONEKEY = 0x0A,            //!< phone key

    OPEN_LOCK_TYPE_TIMELINESS_PWD = 0x0D,       //!< timeliness password
    OPEN_LOCK_TYPE_TEMPORARY_PWD  = 0x0F,       //!< temporary password(virtual type, used storage)
    OPEN_LOCK_TYPE_REAL_TEMPORARY_PWD = 0xF0,   //!< temporary password(real type)
    OPEN_LOCK_TYPE_ALL = 0xFF,
} ENUM_OPEN_LOCK_EKEYS_TYPE;

typedef enum {
    SMARTLOCK_EVT_CLASS_COMMON = 1,
    SMARTLOCK_EVT_CLASS_FP,
    SMARTLOCK_EVT_CLASS_BM, //current integrated FACE and palm vein
//    SMARTLOCK_EVT_CLASS_FACE,
//    SMARTLOCK_EVT_CLASS_PALM_VEIN,
    SMARTLOCK_EVT_CLASS_FINGER_VEIN,
    SMARTLOCK_EVT_CLASS_IRIS,
    SMARTLOCK_EVT_CLASS_FRONT,
    SMARTLOCK_EVT_CLASS_PWD,
    SMARTLOCK_EVT_CLASS_NFC,
    SMARTLOCK_EVT_CLASS_RECORD,
    SMARTLOCK_EVT_CLASS_BUTTON_SENSOR,
    SMARTLOCK_EVT_CLASS_DBS,    // deadbolt sensor
    SMARTLOCK_EVT_CLASS_IBEACON,
    SMARTLOCK_EVT_CLASS_VBAT,
    SMARTLOCK_EVT_CLASS_MOTOR,
    SMARTLOCK_EVT_CLASS_PHONEKEY,

    SMARTLOCK_EVT_CLASS_SYSTERM_DEBUG,
    SMARTLOCK_EVT_CLASS_FACTORY_TEST,
} smartlock_evt_class_t;

typedef enum {
    PHONEKEY_SUB_EVT_MSG = 1,
    PHONEKEY_SUB_EVT_UNLOCK_MSG,
    
    PHONEKEY_SUB_EVT_BEACON_SCAN_TIMEOUT,
    PHONEKEY_SUB_EVT_BEACON_SCAN_FINISH,
    PHONEKEY_SUB_EVT_BEACON_ADV_TIMEOUT,
    
    PHONEKEY_SUB_EVT_CARD_READ_TIMEOUT,
} phonekey_sub_evt_t;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    ENUM_PHONEKEY_OPERATE_RESULT operate_result;

    UINT8_T admin_stu;
    UINT16_T user_id;
    UINT32_T phonekey_value;
} phonekey_msg_t;

typedef struct {
    smartlock_evt_class_t evt_class;
    UINT8_T sub_evt;

    union {
        phonekey_msg_t     phonekey_msg;      //!< phone key message
    };
} smartlock_evt_param_t;

/**@brief   doorlock all state  */
#pragma pack(1)
typedef union _LockStuBitType {
    UINT64_T data;
    struct {
        UINT32_T lock_factory_stu           :1; //!< dev leave the factory state, 1 means factory
//        UINT32_T already_unlock             :1; //!< doorlock already unlock
//        UINT32_T already_locked             :1; //!< doorlock already locked
//        UINT32_T tamper_alarm_stu           :1; //!< tamper switch pops up alarm state
//        UINT32_T guard_alarm_stu            :1; //!< guard alarm state
//        UINT32_T door_unclosed_stu          :1; //!< door unclosed state
//        UINT32_T door_unlatch_stu           :1; //!< door unlatch satte

        UINT32_T ekeys_unusable             :1; //!< ekeys unusable state
        UINT32_T ekeys_locked               :1; //!< ekeys locked state

//        UINT32_T pwd_unusable               :1; //!< password unusable state
//        UINT32_T pwd_locked                 :1; //!< password locked
//        UINT32_T fp_unusable                :1; //!< fingerprint unusable state
//        UINT32_T fp_locked                  :1; //!< fingerprint locked
//        UINT32_T nfc_unusable               :1; //!< nfc unusable
//        UINT32_T nfc_locked                 :1; //!< nfc locked
//        UINT32_T face_unusable              :1; //!< face unusable state
//        UINT32_T face_locked                :1; //!< face locked
//        UINT32_T palm_vein_unusable         :1; //!< palm vein unusable
//        UINT32_T palm_vein_locked           :1; //!< palm vein locked
//        UINT32_T finger_vein_unusable       :1; //!< finger vein unusable
//        UINT32_T finger_vein_locked         :1; //!< finger vein locked
//        UINT32_T iris_unusable              :1; //!< iris unusable
//        UINT32_T iris_locked                :1; //!< iris locked
//        UINT32_T bm_unusable                :1; //!< bm unusable, common used
//        UINT32_T bm_locked                  :1; //!< bm locked, common used
        UINT32_T phonekey_unusable         :1; //!< phone key unusable, common used
        UINT32_T phonekey_locked           :1; //!< phone key locked, common used

//        UINT32_T motor_keep_opened          :1; //!< motor keep opened state
//        UINT32_T motor_stu_opened           :1; //!<
//        UINT32_T motor_locked               :1; //!< motor can't operate state
//        UINT32_T key_stu_locked             :1; //!< locking tongue state
//        UINT32_T lock_tongue_stu_pressed    :1; //!< locking tongue state
//        UINT32_T safety_tongue_stu          :1; //!< doorlock safety tongue / anti-lock state, 0 means retract, 1 means reach
//        UINT32_T door_closed_check_stu      :1; //!< Check whether the door is closed flag
//        UINT32_T binding_start              :1; //!< start binding state

//        UINT32_T open_lock_process          :1; //!< (deadbolt) opened state
//        UINT32_T close_lock_process         :1; //!< (deadbolt) closeed state
        UINT32_T lock_binding_stu           :1; //!< the doorlock binding state, In the factory state, the door lock is definitely unbound,
                                                //   but in the non factory state, the door lock is also allowed in unbound state
//        UINT32_T tamper_alarm_func          :1; //!< tamper alarm enable state
//        UINT32_T return_original_stu        :1; //!< (deadbolt) waiting return original_state
//        UINT32_T motor_jammed_process       :1; //!< (deadbolt) motor rotate jammed
//        UINT32_T recv_manual_close_lock_dp  :1; //!< received manual close doorlock dp. used to differentiate whether to report automatic locked record.
//        UINT32_T reset_factory_wait_reboot  :1; //!< dev reset factory, and wair reboot ing
    } bits1;
} LockStuBitType;
#pragma pack()

/********************** lock application manage data related definitions **********************/
#pragma pack(1)
typedef struct {
    LockStuBitType lock_stu;
////    vbat_paras_type vbat_paras;
//#if (!DEV_ROLE_AS_FITTING)

//    UINT8_T  lock_opened_warning_stu;       //!< lock opened(unclose) warning state
//    UINT8_T  lock_opened_warning_period;    //!< lock opened(unclose) warning duration
//    UINT8_T  guard_mode_stu;                //!< guard mode open or close state

//    UINT8_T  autolock_stu;                  //!< autolock state, 1-auto lock, 0-manual lock
//    UINT32_T autolock_duration;             //!< autolock duration, unit:s
//    UINT16_T latch_opened_stu;              //!< keep opened mode state, 1-keep opened
//    UINT16_T latch_opened_countdown;        //!< keep opened mode autolock countdown, unit:minute

//    UINT8_T  motor_direct;                  //!< motor direct, used for left and right door opening
//    UINT8_T  mechanical_anti_lock_stu;      //!< indoor mechanical anti lock status
//    UINT8_T  electric_anti_lock_stu;        //!< indoor electronic anti lock status
//    UINT8_T  lock_verify_stu;               //!< lock verification status
//#endif


//    UINT32_T timestamp;                     //!< unix timestamp
//    INT32_T  timezone;                      //!< actual time zone Multiply by 100
//    BOOL_T is_dst_vaild;                    //!< is dst vaild, 1-vaild
//    UINT32_T dst_start_timestamp;           //!< dst begin unix timestamp
//    UINT32_T dst_end_timestamp;             //!< dst end unix timestamp
//    UINT8_T  audio_volume;                  //!< audio volume

//#if (configCOMBINE_AUTH_ENABLE)
//    combine_auth_info_t combine_auth;       //!< combine auth info
//#endif

//    UINT8_T  disturb_mode_stu;              //!< disturb mode state 0-turn off 1-turn on
//    UINT16_T disturb_mode_start_timeslot;   //!< disturb mode start time of day, the format is hh:mm, unified convert to minutes
//    UINT16_T disturb_mode_end_timeslot;     //!< disturb mode end time of day, the format is hh:mm, unified convert to minutes

//    UINT8_T  lock_language;                 //!< lock display language
//    UINT8_T  doorbell_sound;                //!< doorbell sound
//    UINT8_T  req_doorbell_call_stu;         //!< request doorbell call state

//    UINT8_T poweron_selftest_stu;           //!< power on self test mode
//    UINT8_T cyclic_switch_lock_stu;         //!< cyclic switch lock mode

//    UINT8_T local_reset_factory_retry_errs; //!< local reset factory retry error times

//    UINT8_T ekeys_enroll_update;            //!< used for ekeys enroll update, such as face and iris.

//#if (configUSE_PWD_MODULE)
//    UINT8_T touch_panel_state;              //!<
//    UINT32_T touch_panel_auto_sleep_period; //!<
//    UINT8_T cur_key_len;                    //!<
//    UINT8_T cur_key_buf[MAX_INPUT_KEY_COUNT]; //!<

//    UINT8_T cancel_key_pressed_nums;        //!<
//    UINT8_T last_key_pressed_value;

//    /* password multi base */
//    UINT8_T keypad_support_min_num;         //!< 0/1
//    UINT8_T keypad_support_max_num;         //!<

//    UINT16_T pwd_add_pwdsn;                 //!< add password ekeys id
//    UINT8_T pwd_add_cur_stu;                //!< password current work mode state, match or add
//    UINT8_T pwd_add_admin_pending;          //!< add password is admin flag

//    #if (LOCAL_ADD_PWD_NEED_INPUT_TWICE)
//    uint64_t pwd_add_calc_pwd;              //!< local add password
//    UINT8_T pwd_add_key_len;                //!< local add password length
//    #endif
//#endif // ( configUSE_PWD_MODULE)

//#if (configUSE_FP_MODULE)
//    biometric_module_info_t fp;
//#endif

//#if (configUSE_BM_MODULE)
//    biometric_module_info_t bm; //!< face, Palm print and palm vein are commonly used together.
//#endif

//#if (configUSE_FINGER_VEIN_MODULE)
//    biometric_module_info_t finger_vein;
//#endif

//#if (configUSE_IRIS_MODULE)
//    biometric_module_info_t iris;
//#endif

//#if (configUSE_NFC_MODULE)
//    UINT16_T nfc_bonding_pwdsn;             //!< add nfc ekeys id
//    UINT8_T nfc_cur_stu;                    //!< nfc current work mode state, match or add
//    UINT8_T nfc_add_admin_pending;          //!< add nfc is admin flag
//#endif // ( configUSE_NFC_MODULE)

//#if (EKEYS_ALLOCATION_POLICY_UNIFIED)
//    UINT16_T unified_enroll_ekeysn;
//#endif

//#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
//    UINT8_T request_ble_gw_conn_stu;        //!< request ble gataway connect state
//#endif

//#if (SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
//    UINT8_T request_ble_beacon_report_stu;    //!< request ble adv beacon state
//#endif

//#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
//    UINT8_T m2m_already_connect_cloud;
//    UINT8_T request_remote_unlock_stu;
//    UINT8_T already_remote_unlock;
//    UINT16_T request_remote_unlock_countdown;
//#endif

//#if (configSUPPORT_BLE_IBEACON)
//    UINT8_T ble_near_field_unlock_mode;      //!< ble near field unlock mode
//    UINT32_T ble_near_field_unlock_autolock_duration; //!< ble near field unlock autolock duration, unit:s
//#endif

//#if (configUSE_M2M_MODULE)
//    tuya_m2m_app_mgt_info_t m2m_mgt_info;    //!< m2m application manage info struct
//#endif

//    //stay alarm class
//#if (configSUPPORT_STAY_ALARM)
//    stay_alarm_mgt_info_t stay_alarm_info;
//#endif

//    UINT8_T photo_mode;


//    BOOL_T request_matter_pair_nwk_stu;
//    BOOL_T is_manual_ctrl_matter_pair_nwk;
//    UINT8_T specific_adv_period_stu;    //!< Specific adv phase: do not change adv state when enter/exit sleep

#if (configUSE_PHONEKEY_MODULE)
    UINT8_T phonekey_func_stu;         //!< 0:turn off 1:turn on 2:nfc msg not config
#endif

} lock_app_mgt_type;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (!IS_INTEGRATED_WITH_LOCK_SDK)
extern lock_app_mgt_type tysl_app_mgt_data;
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/



#ifdef __cplusplus
}
#endif

#endif /* IS_INTEGRATED_WITH_LOCK_SDK*/

#endif /* __TBL_LOCK_PHONEKEY_DEF_H__ */

