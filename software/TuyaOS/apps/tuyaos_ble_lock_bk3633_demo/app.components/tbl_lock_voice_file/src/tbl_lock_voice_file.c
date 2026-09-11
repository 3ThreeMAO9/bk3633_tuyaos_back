/**
 * @file tbl_lock_voice_file.c
 * @brief This is tbl_lock_voice_file file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_voice_file.h"
#include "tbl_lock_include.h"
#include "tal_ble_file.h"
#if (TUYA_BLE_FILE_ENABLE)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef TUYA_BLE_FILE_LOG_ENABLE
#define TUYA_BLE_FILE_LOG_ENABLE                        ( 0 )
#endif

#define tbl_lock_file_log_info(...)                 TAL_PR_INFO(__VA_ARGS__)

#if (TUYA_BLE_FILE_LOG_ENABLE)
#define tbl_lock_file_log_debug(...)                TAL_PR_DEBUG(__VA_ARGS__)
#define tbl_lock_file_log_hexdump_debug(...)        TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define tbl_lock_file_log_debug(...)
#define tbl_lock_file_log_hexdump_debug(...)
#endif

#define tuya_ble_flash_erase(...)                   tdl_sflash_ops.sector_erase(__VA_ARGS__)
#define tuya_ble_flash_write(...)                   tdl_sflash_ops.buffer_write(__VA_ARGS__)
#define tuya_ble_flash_read(...)                    tdl_sflash_ops.buffer_read(__VA_ARGS__)

#define ALL_DIRECTORY_INFO_SIZE                     SIZEOF(tuya_ble_file_store_total_info_t)
#define SINGLE_DIRECTORY_INFO_SIZE                  SIZEOF(tuya_ble_file_store_info_t)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT8_T file_recept_step = FILE_STEP_NONE;

// when LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT > 1
STATIC UINT8_T file_active_area_idx = 0;    // the currently effective region
STATIC UINT8_T file_download_area_idx = 0;      // downloading package region

STATIC tuya_ble_file_base_info_t file_base_info;

STATIC tuya_ble_file_mgr_info_t *p_file_mgr_info = NULL;
STATIC tuya_ble_file_store_info_t *p_file_stored_info = NULL;

#if (TUYA_BLE_FILE_LOG_ENABLE)
STATIC CONST PCHAR_T file_step_strs[] = {
    "0:info", "1:offset", "2:data", "3:end", "4:unkown"
};
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
extern UINT16_T tuya_app_get_conn_handle(VOID_T);

STATIC OPERATE_RET tbl_lock_storage_write_file_info(tuya_ble_file_store_info_t *info)
{
    if (info == NULL) {
        return OPRT_INVALID_PARM;
    }

#if (LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT > 1)
    if (file_download_area_idx >= LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT) {
        return OPRT_COM_ERROR;
    }

    tuya_ble_file_store_total_info_t *all_directory_info = tal_malloc(ALL_DIRECTORY_INFO_SIZE);
    TUYA_LOCK_CHECK_NULL_RETURN(all_directory_info, OPRT_MALLOC_FAILED);

    tuya_ble_flash_read(TUYA_BLE_FILE_INFO_ADDR, (UINT8_T*)all_directory_info, ALL_DIRECTORY_INFO_SIZE);
    tuya_ble_flash_erase(TUYA_BLE_FILE_INFO_ADDR, TUYA_NV_ERASE_MIN_SIZE);

    memcpy((UINT8_T*)all_directory_info + file_download_area_idx * SINGLE_DIRECTORY_INFO_SIZE, (UINT8_T*)info, SINGLE_DIRECTORY_INFO_SIZE);
    all_directory_info->current_storage_idx = file_active_area_idx;
    all_directory_info->next_storage_idx = file_download_area_idx;

    tuya_ble_flash_write(TUYA_BLE_FILE_INFO_ADDR, (UINT8_T*)all_directory_info, ALL_DIRECTORY_INFO_SIZE);
    tbl_lock_file_log_hexdump_debug("storage_write_file_info", (UINT8_T*)all_directory_info, ALL_DIRECTORY_INFO_SIZE);

    file_base_info.file_id = all_directory_info->single_file[file_active_area_idx].file_id;
    file_base_info.file_ver = all_directory_info->single_file[file_active_area_idx].file_ver;
    file_base_info.status = all_directory_info->single_file[file_active_area_idx].status;
    tal_free(all_directory_info);
#else
    tuya_ble_flash_erase(TUYA_BLE_FILE_INFO_ADDR, TUYA_NV_ERASE_MIN_SIZE);
    tuya_ble_flash_write(TUYA_BLE_FILE_INFO_ADDR, (uint8_t*)info, SINGLE_DIRECTORY_INFO_SIZE);
    tbl_lock_file_log_hexdump_debug("storage_write_file_info", (UINT8_T*)info, SINGLE_DIRECTORY_INFO_SIZE);
    
    file_base_info.file_id = info->file_id;
    file_base_info.file_ver = info->file_ver;
    file_base_info.status = info->status;
#endif

    return OPRT_OK;
}

STATIC OPERATE_RET tuya_ble_report_voice_file_info(uint16_t file_id, uint32_t file_ver, uint8_t status)
{
    UINT8_T *dp_data = (UINT8_T*)tal_malloc(7);
    TUYA_LOCK_CHECK_NULL_RETURN(dp_data, OPRT_MALLOC_FAILED);

    dp_data[0] = (uint8_t)((file_id>>8) & 0xff);
    dp_data[1] = (uint8_t)(file_id & 0xff);
    dp_data[2] = (uint8_t)((file_ver>>24) & 0xff);
    dp_data[3] = (uint8_t)((file_ver>>16) & 0xff);
    dp_data[4] = (uint8_t)((file_ver>>8) & 0xff);
    dp_data[5] = (uint8_t)(file_ver & 0xff);
    dp_data[6] = (uint8_t)(status);

    tbl_lock_dp_object_report(TUYA_DP_STATUS_VOICE_FILE, DT_RAW, dp_data, 7);
    tbl_lock_file_log_debug("report_voice_file_info change, fileid: 0x%x, file_ver: 0x%x, file_stu: %d", file_id, file_ver, status);

    tal_free(dp_data);
    return OPRT_OK;
}

STATIC OPERATE_RET tuya_ble_file_enter(VOID_T)
{
    // Directly allocate the total size of memory and then assign to two pointers
    if (p_file_mgr_info == NULL) {
        p_file_mgr_info = (tuya_ble_file_mgr_info_t*)tal_malloc(SIZEOF(tuya_ble_file_mgr_info_t) + SINGLE_DIRECTORY_INFO_SIZE);
        TUYA_LOCK_CHECK_NULL_RETURN(p_file_mgr_info, OPRT_MALLOC_FAILED);

        p_file_stored_info = (tuya_ble_file_store_info_t*)((uint8_t*)p_file_mgr_info + SIZEOF(tuya_ble_file_mgr_info_t));
    }

    file_recept_step = FILE_STEP_INFO;

    memset(p_file_mgr_info, 0x00, SIZEOF(tuya_ble_file_mgr_info_t));
    memset(p_file_stored_info, 0x00, SINGLE_DIRECTORY_INFO_SIZE);

    TAL_BLE_PEER_INFO_T peer_info = {0};
    peer_info.conn_handle = tuya_app_get_conn_handle();
    TAL_BLE_CONN_PARAMS_T conn_param = {0};
    conn_param.min_conn_interval = 15*4/5;
    conn_param.max_conn_interval = 30*4/5;
    conn_param.latency = 0;
    conn_param.conn_sup_timeout = 6000/10;
    conn_param.connection_timeout = 0;
    tal_ble_conn_param_update(peer_info, &conn_param);

    return OPRT_OK;
}

STATIC VOID_T tuya_ble_file_exit(VOID_T)
{
    file_recept_step = FILE_STEP_NONE;

    if (p_file_mgr_info != NULL) {
        tal_free(p_file_mgr_info);
        p_file_mgr_info = NULL;
    }

    TAL_BLE_PEER_INFO_T peer_info = {0};
    peer_info.conn_handle = tuya_app_get_conn_handle();
    TAL_BLE_CONN_PARAMS_T conn_param = {0};
    conn_param.min_conn_interval = 80*4/5;
    conn_param.max_conn_interval = 100*4/5;
    conn_param.latency = 0;
    conn_param.conn_sup_timeout = 6000/10;
    conn_param.connection_timeout = 0;
    tal_ble_conn_param_update(peer_info, &conn_param);
}

STATIC VOID_T tuya_ble_file_rsp(tuya_ble_file_data_type_t type, UINT8_T* p_response_data, UINT8_T response_len)
{
    tuya_ble_file_response_t rsp_data;

    rsp_data.type = type;
    rsp_data.data_len = response_len;
    rsp_data.p_data = p_response_data;
    
    tbl_lock_file_log_debug("tuya ble file response, type: %s", file_step_strs[type]);
    tbl_lock_file_log_hexdump_debug("response data:", p_response_data, response_len);
    tuya_ble_file_response(&rsp_data);
}

STATIC INT32_T tuya_ble_file_info_handler(UINT8_T *buf, UINT16_T len)
{
    TAL_BLE_FILE_INFO_RSP_T file_info_rsp = {0};
    memcpy(&file_info_rsp, buf, 3); // file type + file id

    if (file_recept_step != FILE_STEP_NONE && file_recept_step != FILE_STEP_DATA) {
        file_info_rsp.status = FILE_RSP_ERR_UNKNOWN;
        global_err_log_info("file step error: %d", file_recept_step);

        tuya_ble_file_rsp(TUYA_BLE_FILE_INFO, (UINT8_T*)&file_info_rsp, SIZEOF(TAL_BLE_FILE_INFO_RSP_T));
        tuya_ble_file_exit();
        return -1;
    }

    tuya_ble_file_enter();

    UINT8_T ver_offset = 4 + buf[3];
    UINT8_T len_offset = ver_offset + 4;
    UINT8_T md5_offset = len_offset + 4;

    p_file_mgr_info->type = buf[0];
    p_file_mgr_info->file_id = (UINT16_T)((buf[1]<<8)|buf[2]);
    p_file_mgr_info->file_ver = (UINT32_T)((buf[ver_offset]<<24)|(buf[ver_offset+1]<<16)|(buf[ver_offset+2]<<8)|buf[ver_offset+3]);
    p_file_mgr_info->file_len = (UINT32_T)((buf[len_offset]<<24)|(buf[len_offset+1]<<16)|(buf[len_offset+2]<<8)|buf[len_offset+3]);

    memcpy(p_file_mgr_info->file_md5, buf+md5_offset, 16);
    tbl_lock_file_log_info("file id:0x%x, ver: 0x%04x, len: 0x%04x", p_file_mgr_info->file_id, p_file_mgr_info->file_ver, p_file_mgr_info->file_len);
    tbl_lock_file_log_hexdump_debug("file md5:", p_file_mgr_info->file_md5, 16);

    // file size exceeds limit - the debugging file size is temporarily set to 60k.
    if (p_file_mgr_info->file_len >= TUYA_BLE_FILE_MAX_LEN) {
        file_info_rsp.status = FILE_RSP_ERR_SIZE;
        global_err_log_info("file lenth error: 0x%x", p_file_mgr_info->file_len);
        tuya_ble_file_rsp(TUYA_BLE_FILE_INFO, (UINT8_T*)&file_info_rsp, SIZEOF(TAL_BLE_FILE_INFO_RSP_T));
        tuya_ble_file_exit();
        return -1;
    }

    file_info_rsp.pkt_maxlen = TUYA_BLE_FILE_PKT_MAX_LEN;
    tal_util_reverse_byte((void*)&file_info_rsp.pkt_maxlen, SIZEOF(file_info_rsp.pkt_maxlen));

#if (LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT == 1)
    tuya_ble_flash_read(TUYA_BLE_FILE_INFO_ADDR + file_active_area_idx * SINGLE_DIRECTORY_INFO_SIZE, (UINT8_T*)p_file_stored_info, SINGLE_DIRECTORY_INFO_SIZE);
    p_file_stored_info->file_addr = TUYA_BLE_FILE_START_ADDR;

    if (p_file_stored_info->file_id == p_file_mgr_info->file_id && p_file_stored_info->file_ver == p_file_mgr_info->file_ver) {
        tbl_lock_file_log_info("will continue download file");
        file_info_rsp.stored_len = p_file_stored_info->offset;
        p_file_mgr_info->pkt_id = file_info_rsp.stored_len/TUYA_BLE_FILE_PKT_MAX_LEN;
        memcpy(&p_file_mgr_info->ctx_remoffset, &p_file_stored_info->ctx_storage,  SIZEOF(mbedtls_md5_context)); //power off read  the latest stored value.
    } else {
        // Erase the file flash area, and wait for new file to be received
        tbl_lock_file_log_info("will download new file");
//        tuya_ble_flash_erase(TUYA_BLE_FILE_START_ADDR, TUYA_BLE_FILE_END_ADDR - TUYA_BLE_FILE_START_ADDR);    //operation time is too long
  
        file_info_rsp.stored_len = 0;
        p_file_stored_info->file_ver= p_file_mgr_info->file_ver;
        p_file_stored_info->file_id = p_file_mgr_info->file_id;
        p_file_stored_info->offset = 0;
    }

    tbl_lock_file_log_info("voice file status changed, voice can't use now");
    p_file_stored_info->status = 0;
    tbl_lock_storage_write_file_info(p_file_stored_info);

    tal_util_reverse_byte((void*)&file_info_rsp.stored_len, SIZEOF(file_info_rsp.stored_len));
    memcpy(file_info_rsp.stored_md5, p_file_stored_info->file_md5, SIZEOF(TUYA_BLE_FILE_MD5_LEN));
    tuya_ble_file_rsp(TUYA_BLE_FILE_INFO, (UINT8_T*)&file_info_rsp, SIZEOF(TAL_BLE_FILE_INFO_RSP_T));
    file_recept_step = FILE_STEP_OFFSET;
    tuya_ble_report_voice_file_info(p_file_stored_info->file_id, p_file_stored_info->file_ver, p_file_stored_info->status);
#else
    tuya_ble_file_store_info_t stored_info;
    BOOL_T file_replace_stu = 0;
    BOOL_T active_file_chg_stu = 0;
    for (UINT8_T i = 0; i < LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT; i++) {
        tuya_ble_flash_read(TUYA_BLE_FILE_INFO_ADDR + i * SINGLE_DIRECTORY_INFO_SIZE, (UINT8_T*)&stored_info, SINGLE_DIRECTORY_INFO_SIZE);
        if (p_file_mgr_info->file_id == stored_info.file_id && p_file_mgr_info->file_ver == stored_info.file_ver) {
            file_replace_stu = 1;
            if (stored_info.status == 0) {
                tbl_lock_file_log_info("will continue download file, area: %d", i);
                file_download_area_idx = i;
                memcpy((UINT8_T*)p_file_stored_info, (UINT8_T*)&stored_info, SINGLE_DIRECTORY_INFO_SIZE);
                file_info_rsp.stored_len = stored_info.offset;
                p_file_mgr_info->pkt_id = file_info_rsp.stored_len/TUYA_BLE_FILE_PKT_MAX_LEN;
                memcpy(file_info_rsp.stored_md5, stored_info.file_md5, SIZEOF(TUYA_BLE_FILE_MD5_LEN));
                memcpy(&p_file_mgr_info->ctx_remoffset, &stored_info.ctx_storage,  SIZEOF(mbedtls_md5_context)); //power off read  the latest stored value.
            } else if (memcmp(stored_info.file_md5, p_file_mgr_info->file_md5, TUYA_BLE_FILE_MD5_LEN) == 0) {
                tbl_lock_file_log_info("target file already exist, directly switch files");
                file_info_rsp.status = FILE_RSP_ALREADY_EXISTS; // 0x05: The file already exists locally, no need to resend
                memcpy((UINT8_T*)p_file_stored_info, (UINT8_T*)&stored_info, SINGLE_DIRECTORY_INFO_SIZE);
                file_active_area_idx = i;
                file_download_area_idx = i;
                active_file_chg_stu = 1;
            } else {
                tbl_lock_file_log_info("will download new file");
                file_download_area_idx = i;
                file_active_area_idx = i;
                active_file_chg_stu = 1;
                file_info_rsp.stored_len = 0;
                p_file_stored_info->file_ver= p_file_mgr_info->file_ver;
                p_file_stored_info->file_id = p_file_mgr_info->file_id;
                p_file_stored_info->offset = 0;
                p_file_stored_info->status = 0;

            }
            break;
        }
    }

    if (file_replace_stu == 0) {
        // target file will be saved in next area
        file_download_area_idx = file_active_area_idx +1;

        if (file_download_area_idx >= LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT)
            file_download_area_idx = 0;

        tbl_lock_file_log_info("will download new file at idx: %d", file_download_area_idx);

        file_info_rsp.stored_len = 0;
        p_file_stored_info->file_ver= p_file_mgr_info->file_ver;
        p_file_stored_info->file_id = p_file_mgr_info->file_id;
        p_file_stored_info->offset = 0;
        p_file_stored_info->status = 0;
    }

    p_file_stored_info->file_addr = TUYA_BLE_FILE_START_ADDR + file_download_area_idx * TUYA_BLE_FILE_MAX_LEN;
    tbl_lock_file_log_info("target file storage base addr: 0x%x", p_file_stored_info->file_addr);
    tbl_lock_storage_write_file_info(p_file_stored_info);

    tal_util_reverse_byte((void*)&file_info_rsp.stored_len, SIZEOF(file_info_rsp.stored_len));
    tuya_ble_file_rsp(TUYA_BLE_FILE_INFO, (UINT8_T*)&file_info_rsp, SIZEOF(TAL_BLE_FILE_INFO_RSP_T));

    file_recept_step = FILE_STEP_OFFSET;

    if (active_file_chg_stu == 1) {
        tuya_ble_report_voice_file_info(p_file_stored_info->file_id, p_file_stored_info->file_ver, p_file_stored_info->status);
    }

    if (file_info_rsp.status == FILE_RSP_ALREADY_EXISTS) {  // 0x05: The file already exists locally, no need to resend
        tbl_lock_file_log_info("file switch success, [%d, 0x%x]", p_file_stored_info->file_id, p_file_stored_info->file_ver);
        interactive_setting_success();
        tuya_ble_file_exit();
    }
#endif

    return 0;
}

STATIC INT32_T tuya_ble_file_offset_handler(UINT8_T *buf, UINT16_T len)
{
    TAL_BLE_FILE_OFFSET_REQ_T file_offset_req;
    
    if (file_recept_step != FILE_STEP_OFFSET) {
        global_err_log_info("file step error: %d", file_recept_step);
        tuya_ble_file_exit();
        return -1;
    }

    memcpy((UINT8_T*)&file_offset_req, buf, SIZEOF(TAL_BLE_FILE_OFFSET_REQ_T));

    tal_util_reverse_byte((void*)&file_offset_req.file_id, SIZEOF(file_offset_req.file_id));
    tal_util_reverse_byte((void*)&file_offset_req.offset, SIZEOF(file_offset_req.offset));

    if (file_offset_req.type != p_file_mgr_info->type) {
        global_err_log_info("file type error, req: %d, last: %d", file_offset_req.type, p_file_mgr_info->type);
        tuya_ble_file_exit();
        return -1;
    } else if (file_offset_req.file_id != p_file_mgr_info->file_id) {
        global_err_log_info("file id error, req: %d, last: %d", file_offset_req.file_id, p_file_mgr_info->file_id);
        tuya_ble_file_exit();
        return -1;
    }

    /* response */
    TAL_BLE_FILE_OFFSET_REP_T file_offset_rsp = {0};
    memcpy((UINT8_T*)&file_offset_rsp, buf, 3);

    // add cmp md5.
    if (0 != p_file_stored_info->offset) {
        file_offset_rsp.offset = p_file_stored_info->offset;
        p_file_mgr_info->data_len = p_file_stored_info->offset;
        tbl_lock_file_log_info("will continue download file, offset: 0x%x", p_file_stored_info->offset);
    } else {
        tbl_lock_file_log_info("will restart download file, req: 0x%x, local: 0x%x", file_offset_req.offset, p_file_stored_info->offset);
        file_offset_rsp.offset = 0;
        p_file_mgr_info->data_len = 0;
        p_file_mgr_info->pkt_id = 0;
    }

    tal_util_reverse_byte((void*)&file_offset_rsp.offset, SIZEOF(file_offset_rsp.offset));
    tuya_ble_file_rsp(TUYA_BLE_FILE_OFFSET_REQ, (UINT8_T*)&file_offset_rsp, SIZEOF(TAL_BLE_FILE_OFFSET_REP_T));
    file_recept_step = FILE_STEP_DATA;
    return 0;
}

STATIC INT32_T tuya_ble_file_data_handler(UINT8_T *buf, UINT16_T len)
{
    TAL_BLE_FILE_DATA_RSP_T file_data_rsp = {0};
    UINT8_T md5[TUYA_BLE_FILE_MD5_LEN];
    tuya_ble_file_data_req_t *file_data_req = (void*)buf;

    memcpy((UINT8_T*)&file_data_rsp, buf, 3);

    if (file_recept_step != FILE_STEP_DATA) {
        file_data_rsp.status = FILE_RSP_DATA_ERR_UNKNOWN;
        global_err_log_info("file step error: %d", file_recept_step);
        goto file_data_err;
    }

    tal_util_reverse_byte((void*)&file_data_req->file_id, SIZEOF(file_data_req->file_id));
    tal_util_reverse_byte((void*)&file_data_req->pkt_id, SIZEOF(file_data_req->pkt_id));
    tal_util_reverse_byte((void*)&file_data_req->pkt_len, SIZEOF(file_data_req->pkt_len));
    tal_util_reverse_byte((void*)&file_data_req->pkt_crc16, SIZEOF(file_data_req->pkt_crc16));

    if (file_data_req->type != p_file_mgr_info->type || file_data_req->file_id != p_file_mgr_info->file_id) {
        file_data_rsp.status = FILE_RSP_DATA_ERR_UNKNOWN;
        global_err_log_info("file type or id error, type: %d, id: %d", file_data_req->type, file_data_req->file_id);

        goto file_data_err;
    } else if (file_data_req->pkt_id != p_file_mgr_info->pkt_id) {
        file_data_rsp.status = FILE_RSP_DATA_ERR_PKT; //packet id error
        global_err_log_info("file pkt id error, req: %d, last: %d", file_data_req->pkt_id, p_file_mgr_info->pkt_id);

        goto file_data_err;
    } else if (file_data_req->pkt_len != (len - 9)) {
        file_data_rsp.status = FILE_RSP_DATA_ERR_LENRTH; //packet len error
        global_err_log_info("file pkt len error, req: %d", file_data_req->pkt_len);

        goto file_data_err;
    } else if (tal_util_crc16(file_data_req->data, file_data_req->pkt_len, NULL) != file_data_req->pkt_crc16) {
        file_data_rsp.status = FILE_RSP_DATA_ERR_CRC; //packet crc16 error
        global_err_log_hexdump_info("file data:", file_data_req->data, file_data_req->pkt_len);
        global_err_log_info("file crc16 error, rcv: 0x%x", file_data_req->pkt_crc16);

        goto file_data_err;
    }

    if (p_file_mgr_info->data_len == 0) {
        tuya_ble_md5_crypt_loop(&p_file_mgr_info->ctx_remoffset, MD5_CRYPT_LOOP_STEP_INIT, file_data_req->data, p_file_mgr_info->data_len, md5);
    }

//    tbl_lock_file_log_info("file current recieved len: 0x%x, file total len: 0x%x", p_file_mgr_info->data_len, p_file_mgr_info->file_len);
    if (p_file_mgr_info->data_len == p_file_mgr_info->file_len) {
        file_recept_step = FILE_STEP_END;
        tuya_ble_file_rsp(TUYA_BLE_FILE_DATA, (UINT8_T*)&file_data_rsp, SIZEOF(TAL_BLE_FILE_DATA_RSP_T));
        return 0;
    }

    if ((p_file_mgr_info->data_len == 0) || ((p_file_mgr_info->data_len + file_data_req->pkt_len) >= (((p_file_mgr_info->data_len/TUYA_NV_ERASE_MIN_SIZE) + 1)*TUYA_NV_ERASE_MIN_SIZE))) {
        UINT32_T erase_addr;
        if (p_file_mgr_info->data_len == 0) {
            erase_addr = p_file_stored_info->file_addr;
        } else {
            erase_addr = p_file_stored_info->file_addr + (((p_file_mgr_info->data_len/TUYA_NV_ERASE_MIN_SIZE) + 1)*TUYA_NV_ERASE_MIN_SIZE);
        }

        tuya_ble_flash_erase(erase_addr, TUYA_NV_ERASE_MIN_SIZE);
    }

    if (tuya_ble_flash_write(p_file_stored_info->file_addr + p_file_mgr_info->data_len, file_data_req->data, file_data_req->pkt_len) == TUYA_BLE_SUCCESS) {
        p_file_mgr_info->data_len += file_data_req->pkt_len;
        tbl_lock_file_log_info("file current recieved len: 0x%x, already recieved len: 0x%x, file total len: 0x%x", file_data_req->pkt_len, p_file_mgr_info->data_len, p_file_mgr_info->file_len);

        if (p_file_mgr_info->data_len > p_file_mgr_info->file_len) {
            file_data_rsp.status = FILE_RSP_DATA_ERR_UNKNOWN;
            global_err_log_info("file data len error, crt: 0x%x, req: 0x%x", p_file_mgr_info->data_len, p_file_mgr_info->file_len);

            goto file_data_err;
        }

        file_recept_step = (p_file_mgr_info->data_len < p_file_mgr_info->file_len)? FILE_STEP_DATA: FILE_STEP_END;
        p_file_mgr_info->pkt_id++;
        tbl_lock_file_log_info("file pkt id: %d", p_file_mgr_info->pkt_id);

        // calculates MD5
        mbedtls_md5_context dctx_remoffset;

        tuya_ble_md5_crypt_loop(&p_file_mgr_info->ctx_remoffset, MD5_CRYPT_LOOP_STEP_UPDATE, file_data_req->data, file_data_req->pkt_len, md5);
//        tbl_lock_file_log_hexdump_debug("ctx_remoffset", (UINT8_T*)&p_file_mgr_info->ctx_remoffset, SIZEOF(mbedtls_md5_context));
        memcpy(&dctx_remoffset, &p_file_mgr_info->ctx_remoffset, SIZEOF(mbedtls_md5_context));
        memcpy(&p_file_stored_info->ctx_storage, &p_file_mgr_info->ctx_remoffset, SIZEOF(mbedtls_md5_context)); //can be read without power
        tuya_ble_md5_crypt_loop(&dctx_remoffset, MD5_CRYPT_LOOP_STEP_FINISH, file_data_req->data, file_data_req->pkt_len, md5);
        //memcpy(p_file_mgr_info->file_md5, md5, SIZEOF(p_file_mgr_info->file_md5));

//        tbl_lock_file_log_hexdump_debug("md5 data", (UINT8_T*)md5, 16);
        memcpy(p_file_stored_info->file_md5, md5, TUYA_BLE_FILE_MD5_LEN);

        // storage file info every 4K
        if (p_file_mgr_info->data_len % 0x1000 == 0) {
            p_file_stored_info->offset = p_file_mgr_info->data_len;

            tbl_lock_file_log_info("store file info, offset: 0x%x", p_file_stored_info->offset);
            tbl_lock_storage_write_file_info(p_file_stored_info);
        }
        tuya_ble_file_rsp(TUYA_BLE_FILE_DATA, (UINT8_T*)&file_data_rsp, SIZEOF(TAL_BLE_FILE_DATA_RSP_T));
        return 0;
    } else {
        // file write error
        file_data_rsp.status = FILE_RSP_DATA_ERR_WFLASH;
        global_err_log_info("file data write error, pkt_len: 0x%x, stored_addr: 0x%x, recieved_len:0x%x", \
                        file_data_req->pkt_len, p_file_stored_info->file_addr, p_file_mgr_info->data_len);

        goto file_data_err;
    }
    
file_data_err:
    tuya_ble_file_rsp(TUYA_BLE_FILE_DATA, (UINT8_T*)&file_data_rsp, SIZEOF(TAL_BLE_FILE_DATA_RSP_T));
    tuya_ble_file_exit();
    return -1;
}

STATIC INT32_T tuya_ble_file_end_handler(UINT8_T *buf, UINT16_T len)
{
    TAL_BLE_FILE_END_RSP_T file_end_rsp = {0};

    TAL_BLE_FILE_END_REQ_T *file_end_req = (void*)buf;

    file_end_rsp.type = file_end_req->type;
    file_end_rsp.file_id = file_end_req->file_id;

    tal_util_reverse_byte((void*)&file_end_req->file_id, SIZEOF(file_end_req->file_id));

    if (file_recept_step != FILE_STEP_END || file_end_req->type != p_file_mgr_info->type || file_end_req->file_id != p_file_mgr_info->file_id) {
        file_end_rsp.status = FILE_RSP_END_ERR_UNKNOWN;
        global_err_log_info("file step/type/id error, step: %d, type: %d, id: %d", file_recept_step, file_end_req->type, file_end_req->file_id);

        goto file_end_err;
    } else if (p_file_mgr_info->data_len != p_file_mgr_info->file_len) {
        file_end_rsp.status = FILE_RSP_END_ERR_TOTAL_LENGTH; // file total length error
        global_err_log_info("file data len error, crt: %d req: %d", p_file_mgr_info->data_len, p_file_mgr_info->file_len);

        goto file_end_err;
    } else if (0 != memcmp(p_file_stored_info->file_md5, p_file_mgr_info->file_md5, TUYA_BLE_FILE_MD5_LEN)) {
        file_end_rsp.status = FILE_RSP_END_ERR_MD5; //file md5 error
        global_err_log_info("file md5 error");
        global_err_log_hexdump_info("file stored md5:", (UINT8_T*)p_file_stored_info->file_md5, TUYA_BLE_FILE_MD5_LEN);
        global_err_log_hexdump_info("file info md5:", (UINT8_T*)p_file_mgr_info->file_md5, TUYA_BLE_FILE_MD5_LEN);

        goto file_end_err;
    }

    tbl_lock_file_log_info("file update success");
    p_file_stored_info->status = 1;
    p_file_stored_info->offset = p_file_mgr_info->file_len;
    file_active_area_idx = file_download_area_idx;
    tbl_lock_storage_write_file_info(p_file_stored_info);

    tuya_ble_file_rsp(TUYA_BLE_FILE_END, (UINT8_T*)&file_end_rsp, SIZEOF(TAL_BLE_FILE_END_RSP_T));

    tuya_ble_report_voice_file_info(p_file_stored_info->file_id, p_file_stored_info->file_ver, p_file_stored_info->status);
    interactive_setting_success();
    tuya_ble_file_exit();
    return 0;
    
file_end_err:
    tuya_ble_file_rsp(TUYA_BLE_FILE_END, (UINT8_T*)&file_end_rsp, SIZEOF(TAL_BLE_FILE_END_RSP_T));
    tuya_ble_file_exit();
    return -1;
}

OPERATE_RET tbl_lock_voice_file_data_handler(tuya_ble_file_data_type_t type, UINT8_T* p_data , UINT16_T data_len)
{
    tbl_lock_file_log_debug("received file event, type: %s", file_step_strs[type]);
    if (type != TUYA_BLE_FILE_DATA) {
        tbl_lock_file_log_hexdump_debug("data:", p_data, data_len);
    }

    switch (type) {
        case TUYA_BLE_FILE_INFO: {
            tuya_ble_file_info_handler(p_data, data_len);
        } break;

        case TUYA_BLE_FILE_OFFSET_REQ: {
            tuya_ble_file_offset_handler(p_data, data_len);
        } break;

        case TUYA_BLE_FILE_DATA: {
            tuya_ble_file_data_handler(p_data, data_len);
        } break;

        case TUYA_BLE_FILE_END: {
            tuya_ble_file_end_handler(p_data, data_len);
        } break;

        default: {
            global_err_log_info("unknown file data type");
        } break;
    }
    return OPRT_OK;
}

OPERATE_RET tbl_lock_voice_file_disconnect_handler(VOID_T)
{
    if (file_recept_step != FILE_STEP_NONE) {
        tuya_ble_file_exit();
    }
    return OPRT_OK;
}

OPERATE_RET tbl_lock_voice_file_set_language(UINT8_T language) // set language via dp28
{
#if (LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT == 1)
    return OPRT_NOT_SUPPORTED;
#else
    tuya_ble_file_store_total_info_t *info = tal_malloc(ALL_DIRECTORY_INFO_SIZE);
    TUYA_LOCK_CHECK_NULL_RETURN(info, OPRT_MALLOC_FAILED);

    tuya_ble_flash_read(TUYA_BLE_FILE_INFO_ADDR, (UINT8_T*)info, ALL_DIRECTORY_INFO_SIZE);
    for (UINT8_T i = 0; i < LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT; i++) {
        if (info->single_file[i].file_id == language && info->single_file[i].status) {
            info->current_storage_idx = i;
            tuya_ble_flash_write(TUYA_BLE_FILE_INFO_ADDR, (UINT8_T*)info, ALL_DIRECTORY_INFO_SIZE);
            return OPRT_OK;
        }
    }
    return OPRT_NOT_SUPPORTED;
#endif
}

OPERATE_RET tbl_lock_voice_file_init(VOID_T)
{
    tuya_ble_file_store_total_info_t *info = tal_malloc(ALL_DIRECTORY_INFO_SIZE);
    TUYA_LOCK_CHECK_NULL_RETURN(info, OPRT_MALLOC_FAILED);
    
    tuya_ble_flash_read(TUYA_BLE_FILE_INFO_ADDR, (UINT8_T*)info, ALL_DIRECTORY_INFO_SIZE);
    file_active_area_idx = info->current_storage_idx;
    file_download_area_idx = info->next_storage_idx;

#if (LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT == 1)
    file_active_area_idx = 0;
#else
    if (file_active_area_idx > LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT) {
        file_active_area_idx = 0;
        file_download_area_idx = 1;
    }

    tbl_lock_file_log_debug("file storage area idx: %d", file_active_area_idx);
#endif
//    tbl_lock_file_log_hexdump_debug("read file info", (UINT8_T*)info, ALL_DIRECTORY_INFO_SIZE);

    for (UINT8_T i = 0; i < LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT; i++) {
        tbl_lock_file_log_debug("read file info[%d->%d]", LOCAL_STORAGE_LANGUAGE_PACKAGE_COUNT, i);
        tbl_lock_file_log_debug("-- file_id: 0x%x, file_ver: 0x%x, file_stu: %d, addr: 0x%x", \
                            info->single_file[i].file_id, info->single_file[i].file_ver, info->single_file[i].status, info->single_file[i].file_addr);
        UINT8_T file_data[32];
        tuya_ble_flash_read(info->single_file[i].file_addr, file_data, 32);
        tbl_lock_file_log_hexdump_debug("read file data", file_data, 32);
    }

    file_base_info.file_id = info->single_file[file_active_area_idx].file_id;
    file_base_info.file_ver = info->single_file[file_active_area_idx].file_ver;
    file_base_info.status = info->single_file[file_active_area_idx].status;

    TAL_PR_INFO("voice file init, id: 0x%x, ver: 0x%04x, stu: %d", file_base_info.file_id, file_base_info.file_ver, file_base_info.status);
    tal_free(info);

    return OPRT_OK;
}

UINT8_T tbl_lock_get_voice_file_status(UINT16_T* p_id, UINT32_T* p_ver)
{
    if (p_id != NULL) {
        *p_id = file_base_info.file_id;
    }
    if (p_ver != NULL) {
        *p_ver = file_base_info.file_ver;
    }

    tbl_lock_file_log_info("get voice file info, id: 0x%x, ver: 0x%08x, stu: %d", file_base_info.file_id,  file_base_info.file_ver, file_base_info.status);
    return file_base_info.status;
}

#endif

