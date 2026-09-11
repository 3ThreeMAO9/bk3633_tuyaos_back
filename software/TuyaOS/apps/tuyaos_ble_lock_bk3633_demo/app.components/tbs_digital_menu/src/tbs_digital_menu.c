/**
 * @file tbs_digital_menu.c
 * @brief This is tbs_digital_menu file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbs_digital_menu.h"
#include "tal_log.h"
#include "tal_sw_timer.h"
#include "tdl_lock_port_core.h"

#if (configSUPPORT_DIGITAL_MENU)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define ty_menu_log_err(...)                TAL_PR_ERR(__VA_ARGS__)

#if (TBS_LOCK_LOG_ENABLE)
#define ty_menu_log_info(...)               TAL_PR_INFO(__VA_ARGS__)
#define ty_menu_log_hexdump_info(...)       TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
#define ty_menu_log_info(...)
#define ty_menu_log_hexdump_info(...)
#endif

#define MENU_TIMER_NUMS                     ( 2 )

#define MENU_TIMER_ID_EXIT_MENU             ( 0 )   //!< exit set menu timer
#define MENU_TIMER_ID_EXIT_SET_PAGE         ( 1 )   //!< exit set page timer, reback previous menu list

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
tbs_menu_app_hander_ops_t tbs_menu_app_hander_ops = {NULL};

STATIC menu_run_info_t menu_run_infos;

STATIC UINT16_T s_menu_nodes_count      = 0;
STATIC UINT8_T s_menu_active_stu      = 0;

STATIC CONST menu_node_t *p_menu_nodes  = NULL;

STATIC ENUM_MENU_RETURN_TYPE setting_menu_return_type;

STATIC VOID_T menu_timer_callback_exit_menu(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T menu_timer_callback_exit_set_page(TIMER_ID timer_id, VOID_T *arg);

VOID_T *xMenuTimerHandle[MENU_TIMER_NUMS] = {NULL};
STATIC xTimeParas xMenuTimer[MENU_TIMER_NUMS] = {
    {(20000),   TAL_TIMER_ONCE,      0,        menu_timer_callback_exit_menu},
    {(500),     TAL_TIMER_ONCE,      1,        menu_timer_callback_exit_set_page},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC OPERATE_RET tbs_menu_reenter_current_menu(menu_run_info_t* menu_run_infos);

VOID_T ty_menu_create_menu_related_timer(VOID_T)
{
    for (INT32_T id=0; id<MENU_TIMER_NUMS; id++) {
        tal_sw_timer_create(xMenuTimer[id].cb, NULL, &xMenuTimerHandle[id]);

        if (xMenuTimerHandle[id] == NULL) {
            ty_menu_log_err("create menu timer failed, timer id->[%d]\n", id);
        }
    }
}

OPERATE_RET tbs_menu_exit_menu_timer_reset(UINT32_T ticks)
{
    INT32_T id = MENU_TIMER_ID_EXIT_MENU;
    return tal_sw_timer_start(xMenuTimerHandle[id], ticks, xMenuTimer[id].type);
}

VOID_T ty_menu_exit_set_menu_timer_stop(VOID_T)
{
    INT32_T id = MENU_TIMER_ID_EXIT_MENU;
    tal_sw_timer_stop(xMenuTimerHandle[id]);
}

STATIC VOID_T menu_timer_callback_exit_menu(TIMER_ID timer_id, VOID_T *arg)
{
    tbs_menu_exit_menu(TRUE);
}

STATIC OPERATE_RET ty_menu_exit_set_page_timer_reset(UINT32_T ticks, ENUM_MENU_RETURN_TYPE return_type)
{
    setting_menu_return_type = return_type;

    INT32_T id = MENU_TIMER_ID_EXIT_SET_PAGE;
    return tal_sw_timer_start(xMenuTimerHandle[id], ticks, xMenuTimer[id].type);
}

STATIC VOID_T ty_menu_exit_set_page_timer_stop(VOID_T)
{
    INT32_T id = MENU_TIMER_ID_EXIT_SET_PAGE;
    tal_sw_timer_stop(xMenuTimerHandle[id]);
}

STATIC VOID_T menu_timer_callback_exit_set_page(TIMER_ID timer_id, VOID_T *arg)
{
    ty_menu_log_info("callback: exit set page: %d [0:pre 1:root 2:current page]", setting_menu_return_type);
    if (setting_menu_return_type == MENU_RETURN_PRE) {
        tbs_menu_return_previous_menu(&menu_run_infos);
    } else if (setting_menu_return_type == MENU_REENTER_PAGE) {
        tbs_menu_reenter_current_menu(&menu_run_infos);
    } else if (setting_menu_return_type == MENU_RETURN_ROOT) {
        tbs_menu_enter_menu(ROOT_MENU);
    }
}

STATIC menu_node_t* menu_search_node_by_id(uint32_t nodeid)
{
    menu_node_t* search_menu_node = NULL;

    for (INT32_T i=0; i<s_menu_nodes_count; i++) {
        search_menu_node = (menu_node_t*)&p_menu_nodes[i];

        if ((search_menu_node->real_id == nodeid) && (nodeid != 0)) {
            return search_menu_node;
        }
    }

    return NULL;
}

STATIC VOID_T menu_port_list_show(menu_run_info_t* menu_run_infos)
{
    menu_node_t* sub_menu_node = NULL;
    UINT32_T sub_item_id = 0;
    UINT8_T search_result = 0;

    tbs_menu_exit_menu_timer_reset(MENU_EXIT_DEFAULT_DURATION);

    //Displays submenu items corresponding to the current ID
    for (INT32_T i = 1; i <= MAX_SUBMENU_ITEMS; i++) {
        sub_item_id = ((menu_run_infos->node_id<<4) + i);
        sub_menu_node = menu_search_node_by_id(sub_item_id);

        if (sub_menu_node != NULL) {
            search_result++;
            if (menu_run_infos->list_input_wrong) {
                menu_run_infos->list_input_wrong = FALSE;
            }
            tbs_menu_app_hander_ops.menu_item_display(i, (UINT32_T)sub_menu_node->voice_id);
        }
    }

    if (search_result != 0) {
        return;
    }

    //If no submenu item is found, the Settings page for that ID is displayed
    sub_menu_node = menu_search_node_by_id(menu_run_infos->node_id);

    if (sub_menu_node == NULL) { //
        ty_menu_log_err("sub_menu_node null, list input wrong, node_id:%d", menu_run_infos->node_id);

        menu_run_infos->node_id = (menu_run_infos->node_id>>4);
        tbs_menu_app_hander_ops.menu_err_comm();

        menu_run_infos->list_input_wrong = TRUE;
        menu_port_list_show(menu_run_infos);
        return;
    }

    if (sub_menu_node->set_page_run == NULL) {
        ty_menu_log_err("set_page_run null, please add it, id:%x", menu_run_infos->node_id);
        return;
    }

    menu_run_infos->current_page = MENU_PAGE_SET_PAGE;
}

STATIC VOID_T menu_port_menu_disptcher(menu_run_info_t* menu_run_infos)
{
    UINT8_T key_code = menu_run_infos->key_code;

    if (menu_run_infos->cursor_menu == NULL) {
        ty_menu_log_err("menu info not found, id: 0x%x", menu_run_infos->node_id);
        return;
    }

    if (key_code <= KEYCODE_MENU_NUM_9) {
        menu_run_infos->node_id = (menu_run_infos->node_id<<4)|key_code;
        ty_menu_log_info("refresh menu node id: 0x%x", menu_run_infos->node_id);
        menu_port_list_show (menu_run_infos);
    } else if (key_code == KEYCODE_MENU_CANCEL) {
        if (menu_run_infos->node_id != 0) {
            //reback previous menu
            menu_run_infos->node_id = (menu_run_infos->node_id>>4);
            menu_port_list_show (menu_run_infos);
        } else {
            ty_menu_log_info("cancel key press");
            tbs_menu_exit_menu(TRUE);
        }
    } else {
        ty_menu_log_err("invalid key: %d", key_code);
    }

     if (menu_run_infos->current_page == MENU_PAGE_SET_PAGE) {
        ty_menu_log_info("into set page");
        menu_run_infos->cursor_menu = menu_search_node_by_id(menu_run_infos->node_id);
        menu_run_infos->cursor_menu->set_page_run (menu_run_infos);
     }
}

OPERATE_RET tbs_menu_esc_current_menu(ENUM_MENU_RETURN_TYPE type)
{
    if (menu_run_infos.quick_set_stu) {
        menu_run_infos.quick_set_stu = FALSE;
    }

    ty_menu_log_info("esc current menu, type: %d[0:return pre 1:return boot 2:reenter page]", type);
    ty_menu_exit_set_page_timer_reset(500, type);
    return OPRT_OK;
}

OPERATE_RET tbs_menu_return_previous_menu(menu_run_info_t* menu_run_infos)
{
    if ((menu_run_infos->quick_set_stu != 0)) {
        tbs_menu_exit_menu(TRUE);
    } else {
        ty_menu_log_info("reback previous menu list");
        ty_menu_exit_set_page_timer_stop();
        tbs_menu_app_hander_ops.menu_fresh();

        menu_run_infos->set_start_stu = 0;
        menu_run_infos->current_page = MENU_PAGE_SET_LIST;
        menu_run_infos->node_id = menu_run_infos->node_id>>4;
        menu_port_list_show (menu_run_infos);
    }
    return OPRT_OK;
}

STATIC OPERATE_RET tbs_menu_reenter_current_menu(menu_run_info_t* menu_run_infos)
{
    ty_menu_log_info("re_enter current menu page");
    ty_menu_exit_set_page_timer_stop();

    menu_run_infos->set_start_stu = 0;
    tbs_menu_exit_menu_timer_reset(MENU_EXIT_DEFAULT_DURATION);
    tbs_menu_app_hander_ops.menu_fresh();

    if (menu_run_infos->current_page == MENU_PAGE_SET_PAGE) {
        ty_menu_log_info("into set page");
        menu_run_infos->cursor_menu->set_page_run (menu_run_infos);
    }

    return OPRT_OK;
}

OPERATE_RET tbs_menu_input_refresh(UINT8_T key)
{
    if ((menu_run_infos.current_page != MENU_PAGE_SET_LIST && menu_run_infos.current_page != MENU_PAGE_SET_PAGE) || \
        (menu_run_infos.cursor_menu == NULL)) {
        memset(&menu_run_infos, 0x00, SIZEOF(menu_run_info_t));
        menu_run_infos.cursor_menu = (menu_node_t*)&p_menu_nodes[0];
    }

    TAL_PR_INFO("menu input key: %d", key);
    menu_run_infos.key_code = key;

    tbs_menu_exit_menu_timer_reset(MENU_EXIT_DEFAULT_DURATION);

    if (menu_run_infos.current_page == MENU_PAGE_SET_LIST) {
        ty_menu_log_info("current item: list");
        menu_port_menu_disptcher(&menu_run_infos);
    } else {    //if (menu_run_infos.current_page == MENU_PAGE_SET_PAGE)
        ty_menu_log_info("current item: page");
        if (menu_run_infos.cursor_menu->set_page_run == NULL) {
            ty_menu_log_err("menu page not ready, page id: 0x%x", menu_run_infos.cursor_menu->real_id);
            return OPRT_RESOURCE_NOT_READY;
        }
        menu_run_infos.cursor_menu->set_page_run (&menu_run_infos);
    }

    return OPRT_OK;
}

OPERATE_RET tbs_menu_enter_menu(UINT32_T page_id)
{
    INT32_T idx = 0;

    if (page_id == 0) {
        // entern root menu
        ty_menu_log_info("into menu list normally");

        memset(&menu_run_infos, 0x00, SIZEOF(menu_run_info_t));
        menu_port_list_show(&menu_run_infos);
        tbs_menu_app_hander_ops.menu_enter(page_id);
    } else {
        // enter specific menu
        for (idx=0; idx<s_menu_nodes_count; idx++) {
            if (p_menu_nodes[idx].target_id == page_id) {
                if (p_menu_nodes[idx].set_page_run == NULL) {
                    ty_menu_log_info("quick into list page, id: %d", page_id);
                    menu_run_infos.node_id = page_id;
                    menu_port_list_show(&menu_run_infos);
                } else {
                    ty_menu_log_info("quick into set page, id: %d", page_id);

                    menu_run_infos.current_page = MENU_PAGE_SET_PAGE;
                    menu_run_infos.cursor_menu = (menu_node_t*)&p_menu_nodes[idx];
                    menu_run_infos.quick_set_stu = TRUE;
                    menu_run_infos.node_id = page_id;
                    menu_run_infos.set_start_stu = 0;
                    menu_run_infos.cursor_menu->set_page_run(&menu_run_infos);
                }
                break;
            }
        }

        if (idx == s_menu_nodes_count) {
            return OPRT_NOT_FOUND;
        }
    }
    s_menu_active_stu = 1;

    return OPRT_OK;
}

OPERATE_RET tbs_menu_exit_menu(BOOL_T broadcast)
{
    ty_menu_exit_set_menu_timer_stop();
    ty_menu_log_info("exit menu");

    memset(&menu_run_infos, 0x00, SIZEOF(menu_run_info_t));
    menu_run_infos.cursor_menu = (menu_node_t*)&p_menu_nodes[0];

    s_menu_active_stu = 0;
    tbs_menu_app_hander_ops.menu_exit(broadcast);
    return OPRT_OK;
}

BOOL_T tbs_menu_get_menu_stu(VOID_T)
{
    return s_menu_active_stu;
}

OPERATE_RET tbs_digital_menu_init(tbs_menu_app_param_ops_t *param, tbs_menu_app_hander_ops_t *handler)
{
    memset(&menu_run_infos, 0x00, SIZEOF(menu_run_info_t));

    s_menu_nodes_count = param->menu_nodes_count;
    p_menu_nodes    = (menu_node_t*)&param->p_menu_nodes[0];

    tbs_menu_app_hander_ops.get_voice_stu       = handler->get_voice_stu;
    tbs_menu_app_hander_ops.menu_enter          = handler->menu_enter;
    tbs_menu_app_hander_ops.menu_exit           = handler->menu_exit;
    tbs_menu_app_hander_ops.menu_fresh          = handler->menu_fresh;
    tbs_menu_app_hander_ops.menu_item_display   = handler->menu_item_display;
    tbs_menu_app_hander_ops.menu_err_comm       = handler->menu_err_comm;

    if (s_menu_nodes_count == 0 ||\
        p_menu_nodes == NULL ||\
        tbs_menu_app_hander_ops.get_voice_stu == NULL ||\
        tbs_menu_app_hander_ops.menu_enter == NULL ||\
        tbs_menu_app_hander_ops.menu_exit == NULL ||\
        tbs_menu_app_hander_ops.menu_item_display == NULL ||\
        tbs_menu_app_hander_ops.menu_err_comm == NULL ||\
        tbs_menu_app_hander_ops.menu_fresh == NULL) {
        ty_menu_log_err("menu app hander not ready");
        return OPRT_RESOURCE_NOT_READY;
    }

    menu_run_infos.cursor_menu = (menu_node_t*)&p_menu_nodes[0];
    ty_menu_create_menu_related_timer();
    ty_menu_log_info("menu init, nodes: %d", s_menu_nodes_count);
    return OPRT_OK;
}

#endif // (configSUPPORT_DIGITAL_MENU != 0)

