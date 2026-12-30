/**
 * @file pcba_test_protocol.h
 * @brief 蓝牙锁PCBA生产测试协议 - 精简版(仅进/出测试模式)
 *
 * 串口: UART1 (TUYA_UART_NUM_1), 115200, 8N1
 * 引脚: P16=RX, P17=TX (由底层 uart2_init 硬编码)
 * 帧格式: 5A [len] [cmd] [data...] [sum] 0D 0A
 *   len = 纯数据长度(不含cmd)
 *   sum = 全部字节(含帧头)之和 mod 256
 */

#ifndef __PCBA_TEST_PROTOCOL_H__
#define __PCBA_TEST_PROTOCOL_H__

#include "tuya_cloud_types.h"

/* 命令码 */
#define PCBA_CMD_ENTER_TEST    0x01   /* 进入/退出测试模式 */
#define PCBA_CMD_BUTTON        0x05   /* 2.5 按键检测 */
#define PCBA_CMD_READ_STATUS   0x07   /* 2.7 读取锁板状态 */
#define PCBA_CMD_WRITE_SN      0x08   /* 2.8 写入SN */
#define PCBA_CMD_READ_SN       0x09   /* 2.9 读取SN */
#define PCBA_CMD_SLEEP         0x0C   /* 2.12 休眠指令 */
#define PCBA_CMD_READ_MAC      0x0B   /* 2.11 读取MAC地址 */
#define PCBA_CMD_MOTOR         0x0E   /* 2.14 电机测试 */
#define PCBA_CMD_VERSION       0x13   /* 2.19 版本号查询 */
#define PCBA_CMD_BLE_TEST      0x21   /* 2.25 蓝牙收发测试 */

/* 错误码 */
#define PCBA_ERR_OK            0x00
#define PCBA_ERR_FAIL          0x01
#define PCBA_ERR_WAIT          0x02

/**
 * @brief 初始化PCBA测试协议模块(tal_uart_init UART1 + 注册接收回调)
 */
OPERATE_RET pcba_test_init(VOID_T);

/**
 * @brief 检查是否在PCBA产测模式
 */
BOOL_T pcba_test_is_active(VOID_T);

/**
 * @brief 检查按键测试项是否激活
 */
BOOL_T pcba_test_button_test_active(VOID_T);

/**
 * @brief 按键触发时上报(由 button_sensor 事件拦截调用)
 * @param[in] event_id  0x01=set键, 0x02=reset键, 0x03=门磁
 */
VOID_T pcba_test_button_report(UINT8_T event_id);

/**
 * @brief 唤醒后P16从GPIO切回UART1 RX
 */
OPERATE_RET pcba_test_uart_wakeup_restore(VOID_T);

/**
 * @brief 休眠前P16从UART RX切为GPIO下降沿唤醒
 */
VOID_T pcba_test_sleep_prepare(VOID_T);

#endif
