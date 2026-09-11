/**
 * @file tbl_lock_ble_parts_storage.c
 * @brief This is tbl_lock_ble_parts_storage file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_ble_parts_storage.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tbl_lock_storage_ble_parts_restore_factory_settings(VOID_T)
{
    /* Clear master &slave info */
    master_info_store_t *p_master_data = NULL;
    UINT8_T slave_info[64] = {0};

    p_master_data = (master_info_store_t *)tal_malloc(SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    if (p_master_data == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    for (INT32_T i=0; i<STORAGE_MASTER_INFO_MAX_ITEMS; i++) {
        memset(&(p_master_data[i].info), 0x00, SIZEOF(master_info_store_t));
    }

    fstorage_ble_parts_master_info_write_data(0, (UINT8_T *)p_master_data, SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS);
    tal_free(p_master_data);

    fstorage_ble_parts_slave_info_write_data(0, slave_info, SIZEOF(slave_info));
    return OPRT_OK;
}

OPERATE_RET fstorage_ble_parts_slave_info_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    addr = 0;
    return tbs_storge_env_read_data(ENV_STORAGE_PARTS_SLAVE_INFO_START_ADDR+addr, data, len);
}

OPERATE_RET fstorage_ble_parts_slave_info_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    addr = 0;
    UINT16_T space = ((SIZEOF(master_info_store_t) * STORAGE_MASTER_INFO_MAX_ITEMS) + 64);
    return tbs_storge_env_write_data(ENV_STORAGE_PARTS_SLAVE_INFO_START_ADDR+addr, data, len, space);
}

OPERATE_RET fstorage_ble_parts_master_info_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    return tbs_storge_env_read_data((ENV_STORAGE_PARTS_MASTER_INFO_START_ADDR+addr), data, len);
}

OPERATE_RET fstorage_ble_parts_master_info_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    UINT16_T space = ((SIZEOF(master_info_store_t) * STORAGE_MASTER_INFO_MAX_ITEMS) + 64);
    return tbs_storge_env_write_data((ENV_STORAGE_PARTS_MASTER_INFO_START_ADDR+addr), data, len, space);
}

