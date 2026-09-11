/**
 * @file tbs_digital_menu.h
 * @brief This is tbs_digital_menu file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBS_DIGITAL_MENU_H__
#define __TBS_DIGITAL_MENU_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define MENU_EXIT_DEFAULT_DURATION      ( 20000 )   //!< Default time to exit the menu by misoperation, unit:ms

typedef enum {
    MENU_PAGE_SET_LIST = 0,
    MENU_PAGE_SET_PAGE,
} ENUM_MENU_PAGE_TYPE;

typedef enum {
    MENU_RETURN_PRE = 0,
    MENU_RETURN_ROOT,
    MENU_REENTER_PAGE,
} ENUM_MENU_RETURN_TYPE;

typedef enum {
    MENU_ID_ADD_USER = 1,
    MENU_ID_ADD_ADMIN_USER,
    MENU_ID_ADD_NORMAL_USER,
    MENU_ID_DEL_USER,

    MENU_ID_DEL_PWD,
    MENU_ID_DEL_FP,
    MENU_ID_DEL_CARD,

    MENU_ID_DEL_ADMIN_USER,
    MENU_ID_DEL_NORMAL_USER,

    MENU_ID_DEL_ADMIN_PWD,
    MENU_ID_DEL_ADMIN_FP,
    MENU_ID_DEL_ADMIN_CARD,

    MENU_ID_DEL_NORMAL_PWD,
    MENU_ID_DEL_NORMAL_FP,
    MENU_ID_DEL_NORMAL_CARD,

    MENU_ID_DELETE_BY_NUMBER,
    MENU_ID_DELETE_PWD_BY_NUMBER,
    MENU_ID_DELETE_FP_BY_NUMBER,
    MENU_ID_DELETE_CARD_BY_NUMBER,
    MENU_ID_DELETE_BY_IDENTIFY,

    MENU_ID_SYSTEM_SETTING,
    MENU_ID_DOOR_SETTING,
    MENU_ID_KEEP_OPEN,
    MENU_ID_KEEP_OPEN_ON,
    MENU_ID_KEEP_OPEN_OFF,
    MENU_ID_COMBINE_AUTH_MODE,
    MENU_ID_COMBINE_AUTH_MODE_OFF,
    MENU_ID_COMBINE_AUTH_MODE_FP_PWD,
    MENU_ID_COMBINE_AUTH_MODE_FP_NFC,
    MENU_ID_COMBINE_AUTH_MODE_PWD_NFC,
    MENU_ID_TAMPER_ALARM,
    MENU_ID_TAMPER_ALARM_ON,
    MENU_ID_TAMPER_ALARM_OFF,
    MENU_ID_SET_VOLUME,
    MENU_ID_SET_VOLUME_HIGH,
    MENU_ID_SET_VOLUME_MEDIUM,
    MENU_ID_SET_VOLUME_LOW,
    MENU_ID_SET_VOLUME_MUTE,
    MENU_ID_SET_LANGUAGE,
    MENU_ID_SET_LANGUAGE_CHN,
    MENU_ID_SET_LANGUAGE_ENG,
    MENU_ID_RESET_FACTORY,
    MENU_ID_NETWORK_PAIR,
} ENUM_MENU_ID_ORDER;

#define ROOT_MENU               0   // Menu root

//Configure this parameter based on the actual situation
#define MAX_SUBMENU_ITEMS       8   //The number of sub-menu items is limited by the height of the OLED screen such as 128*64 oled,eath message height is 16,so the items is 64/16 = 4;

#define KEYCODE_MENU_NUM_0      0
#define KEYCODE_MENU_NUM_1      1
#define KEYCODE_MENU_NUM_2      2
#define KEYCODE_MENU_NUM_3      3
#define KEYCODE_MENU_NUM_4      4
#define KEYCODE_MENU_NUM_5      5
#define KEYCODE_MENU_NUM_6      6
#define KEYCODE_MENU_NUM_7      7
#define KEYCODE_MENU_NUM_8      8
#define KEYCODE_MENU_NUM_9      9
#define KEYCODE_MENU_CANCEL     10
#define KEYCODE_MENU_OK         11

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct _menu_node {
//    const char* title_chn;            //!< if use oled to display strings
//    const char* title_eng;

    UINT32_T target_id;                 //!< munu target id
    UINT32_T real_id;                   //!< munu real id, each level of menus take up 4 bit, so a maximum of six sub-menus are supported
    UINT8_T voice_id;                   //!< voice id of this page
    VOID_T (*set_page_run) (VOID_T*);   //!< address of set page function
} menu_node_t;
#pragma pack()

#pragma pack(1)
typedef struct _menu_run_info {
    menu_node_t* cursor_menu;
    uint8_t key_code;
    uint32_t node_id;
    uint8_t set_start_stu;              //!< Determine if this is the first time you  entere this settings page
    ENUM_MENU_PAGE_TYPE current_page;   //!< MENU_CURRENT_PAGE_
    uint8_t quick_set_stu;
    BOOL_T list_input_wrong;              //!< menu list input key invalid flag
} menu_run_info_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT16_T menu_nodes_count;
    menu_node_t *p_menu_nodes;
} tbs_menu_app_param_ops_t;
#pragma pack()

typedef struct {
    OPERATE_RET (*menu_exit)(BOOL_T);
    OPERATE_RET (*menu_enter)(UINT32_T);
    OPERATE_RET (*menu_fresh)(VOID_T);
    BOOL_T      (*get_voice_stu)(VOID_T);
    OPERATE_RET (*menu_item_display)(UINT8_T, UINT32_T);
    OPERATE_RET (*menu_err_comm)(VOID_T);
} tbs_menu_app_hander_ops_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbs_menu_exit_menu_timer_reset
 *
 * @param[in] ticks: ticks
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_exit_menu_timer_reset(UINT32_T ticks);

/**
 * @brief tbs_menu_esc_current_menu
 *
 * @param[in] type: type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_esc_current_menu(ENUM_MENU_RETURN_TYPE type);

/**
 * @brief tbs_menu_return_previous_menu
 *
 * @param[in] menu_run_infos: menu_run_infos
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_return_previous_menu(menu_run_info_t* menu_run_infos);

/**
 * @brief tbs_menu_input_refresh
 *
 * @param[in] key: key
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_input_refresh(UINT8_T key);

/**
 * @brief tbs_menu_exit_menu
 *
 * @param[in] broadcast: broadcast
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_exit_menu(BOOL_T broadcast);

/**
 * @brief ty_menu_enter_menu_list
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_enter_menu(UINT32_T page_id);

/**
 * @brief tbs_menu_get_menu_stu
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbs_menu_get_menu_stu(VOID_T);

/**
 * @brief tbs_digital_menu_init
 *
 * @param[in] handler: *handler
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_digital_menu_init(tbs_menu_app_param_ops_t *param, tbs_menu_app_hander_ops_t *handler);


#ifdef __cplusplus
}
#endif

#endif /* __TBS_DIGITAL_MENU_H__ */

