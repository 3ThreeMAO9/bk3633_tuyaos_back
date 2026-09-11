/**
 * @file tdd_nfc_tag_fm11nt082c.c
 * @brief This is tdd_nfc_tag_fm11nt082c file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_nfc_tag_fm11nt082c.h"
#include "tal_system.h"
#include "tal_log.h"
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


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
extern OPERATE_RET nfc_tag_csn_enable(VOID_T);
extern OPERATE_RET nfc_tag_csn_disable(VOID_T);
extern OPERATE_RET nfc_tag_read_eeprom(UINT16_T eeaddr, UINT8_T *pbuffer, UINT16_T len);
extern OPERATE_RET nfc_tag_write_eeprom(UINT16_T eeaddr, UINT8_T *pbuffer, UINT16_T len);
extern OPERATE_RET nfc_tag_write_byte(UINT16_T addr, UINT8_T data);
extern OPERATE_RET nfc_tag_read_bytes(UINT16_T addr, UINT8_T *data, UINT16_T len);

OPERATE_RET fm11_soft_init(VOID_T)
{
	/*Tag  mode*/
    UINT8_T serial_number[9]={0x00};   
    UINT8_T dynamic_lock_value[2] = {0xFF,0x3F};

    nfc_tag_csn_enable();
    tal_system_delay(1);

    nfc_tag_read_eeprom(FM11_EE_SERIAL_NUMBER_ADDR, serial_number, SIZEOF(serial_number));
    NFC_TAG_HEXDUMP_LOGI("tag sn", serial_number, SIZEOF(serial_number));

    if (serial_number[7] == 0x10) { // FM11NT082C
//        UINT8_T chk_stu = 0xFF;
        UINT8_T reg_cfg[4] = {0x90,0x86,0xA1,0x00};
//        UINT8_T read_cfg[4] = {0};
        
        reg_cfg[3]=~(reg_cfg[0] ^ reg_cfg[1] ^ reg_cfg[2]);//写入默认的寄存器配置

        NFC_TAG_LOGI("082c init user config");
        nfc_tag_write_eeprom(FM11_EE_USER_CFG0_REG_ADDR, reg_cfg, 4);
        nfc_tag_write_byte(FM11_REG_RESET_SILENCE, NFC_SOFT_RESET);
        
        tal_system_delay(1);//很重要，复位时间,必须保留

//        user config result check
//        nfc_tag_read_bytes(FM11_REG_USER_CFG_CHECK, &chk_stu, 1);
//		  NFC_TAG_LOGI("user config check: %d[0:success]", chk_stu&0x01);

//        nfc_tag_read_bytes(FM11_REG_USER_CFG0, read_cfg, 3);
//        if (memcmp(reg_cfg, read_cfg, 3) != 0) {
//            NFC_TAG_HEXDUMP_LOGI("user cfg write:", reg_cfg, 3);
//            NFC_TAG_HEXDUMP_LOGI("user cfg read:", read_cfg, 3);
//        }

    } else if (serial_number[7] == 0x12) { // FM11NT083C
        UINT8_T read_cfg[6] = {0};
        UINT8_T reg_cfg[6] = {0x90,0x06,0xA1,0xFC, 0x18,0x00};//reg3: 0x14
        NFC_TAG_LOGE("083c init user config");
        nfc_tag_write_eeprom(FM11_EE_USER_CFG0_REG_ADDR, reg_cfg, 3);
        nfc_tag_write_eeprom(FM11_EE_USER_CFG3_REG_ADDR, reg_cfg+3, 1);
        nfc_tag_write_eeprom(FM11_EE_USER_CFG4_REG_ADDR, reg_cfg+4, 2);
        
        nfc_tag_write_byte(FM11_REG_RESET_SILENCE, NFC_SOFT_RESET);
        tal_system_delay(1);//很重要，复位时间,必须保留
        
//        user config result check
        nfc_tag_read_bytes(FM11_REG_USER_CFG0, read_cfg, 3);
        nfc_tag_read_bytes(FM11_REG_USER_CFG3, read_cfg+3, 1);
        nfc_tag_read_bytes(FM11_REG_USER_CFG4, read_cfg+4, 2);

        if (memcmp(reg_cfg, read_cfg, 6) != 0) {
            NFC_TAG_HEXDUMP_LOGI("user cfg write:", reg_cfg, 6);
            NFC_TAG_HEXDUMP_LOGI("user cfg read:", read_cfg, 6);
        }
    } else {
        NFC_TAG_LOGE("not supported chip type");
    }

#if (Enable_LOCK)
    //对用户区进行锁定，防止用户NFC端篡改数据
    nfc_tag_write_eeprom(FM11_EE_RF_DYNAMIC_LOCK_ADDR, dynamic_lock_value, 2);
#endif

    nfc_tag_csn_disable();
    return OPRT_OK;
}

OPERATE_RET tdd_phonekey_ndef_write_all(UINT8_T *pbuffer, UINT16_T len)
{
    if (len > FM11_EE_NDEF_MAX_LENTH) {
        return OPRT_INVALID_PARM;
    }
    nfc_tag_csn_enable();
    tal_system_delay(1);
    nfc_tag_write_byte(FM11_REG_RESET_SILENCE, NFC_SILENCE_ENABLE);
    nfc_tag_write_eeprom(FM11_EE_NDEF_HEADER_ADDR, pbuffer, len);
    nfc_tag_write_byte(FM11_REG_RESET_SILENCE, NFC_SILENCE_DISABLE);
    nfc_tag_csn_disable();
//    NFC_TAG_LOGI("tag silent disenable");
    return OPRT_OK;
}

OPERATE_RET tdd_phonekey_ndef_read_all(UINT8_T *pbuffer, UINT16_T len)
{
    if (len > FM11_EE_NDEF_MAX_LENTH) {
        return OPRT_INVALID_PARM;
    }

    nfc_tag_csn_enable();
    tal_system_delay(1);
    nfc_tag_read_eeprom(FM11_EE_NDEF_HEADER_ADDR, pbuffer, len);
    nfc_tag_csn_disable();
//    NFC_TAG_LOGI("tag silent disenable");
    return OPRT_OK;
}

OPERATE_RET tdd_phonekey_ndef_write_partial(UINT32_T addr, UINT8_T *p_buffer, UINT16_T len)
{
    if (len > FM11_EE_NDEF_MAX_LENTH - addr) {
        return OPRT_INVALID_PARM;
    }

    nfc_tag_csn_enable();
    tal_system_delay(1);
    nfc_tag_write_byte(FM11_REG_RESET_SILENCE, NFC_SILENCE_ENABLE);
    nfc_tag_write_eeprom(FM11_EE_NDEF_HEADER_ADDR+addr, p_buffer, len);
    nfc_tag_write_byte(FM11_REG_RESET_SILENCE, NFC_SILENCE_DISABLE);
    nfc_tag_csn_disable();
//    NFC_TAG_LOGI("tag silent disenable");
    return OPRT_OK;
}

OPERATE_RET tdd_phonekey_silent_state_setting(BOOL_T state)
{
    nfc_tag_csn_enable();
    tal_system_delay(1);
    if (state) {
        nfc_tag_write_byte(FM11_REG_RESET_SILENCE, NFC_SILENCE_ENABLE);
//        NFC_TAG_LOGI("tag silent enable");
//        nfc_tag_csn_disable();
    } else {
        nfc_tag_write_byte(FM11_REG_RESET_SILENCE, NFC_SILENCE_DISABLE);
        nfc_tag_csn_disable();
//        NFC_TAG_LOGI("tag silent disenable");
    }
    return OPRT_OK;
}

OPERATE_RET tdd_phonekey_drv_init(phonekey_send_msg_to_app cb)
{
    UINT8_T head_data[2];
    tdd_nfc_tag_drv_init(cb);
    fm11_soft_init();

    tdd_phonekey_ndef_read_all(head_data, 2);
    if (head_data[0] == 0x03 && head_data[1] != 0 && head_data[1] != 0xff) {    //0x03: NDEF Message TLV
        UINT8_T ndef_msg_len = head_data[1] + 2 + 1;    //TLV + end(0xFE)
        UINT8_T *ndef_msg = tal_malloc(ndef_msg_len);
        if (ndef_msg) {
            tdd_phonekey_ndef_read_all(ndef_msg, ndef_msg_len);
            NFC_TAG_HEXDUMP_LOGI("all_ndef_msg", ndef_msg, ndef_msg_len);
            tal_free(ndef_msg);
        }
    }

    return OPRT_OK;
}

