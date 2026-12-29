/**
 * @file pcba_test_protocol.h
 * @brief 蓝牙锁PCBA生产测试协议 - 精简版(仅进/出测试模式)
 *
 * 串口: 复用本工程 log 脚 (TUYA_UART_NUM_0), 与 tuya_init_last 中已初始化的 UART 一致
 * 帧格式: 5A [len] [cmd] [data...] [sum] 0D 0A
 *   len = 纯数据长度(不含cmd)
 *   sum = 全部字节(含帧头)之和 mod 256
 */

#ifndef __PCBA_TEST_PROTOCOL_H__
#define __PCBA_TEST_PROTOCOL_H__

#include "tuya_cloud_types.h"

/* 命令码 */
#define PCBA_CMD_ENTER_TEST    0x01   /* 进入/退出测试模式 */

/* 错误码 */
#define PCBA_ERR_OK            0x00
#define PCBA_ERR_FAIL          0x01
#define PCBA_ERR_WAIT          0x02

/**
 * @brief 初始化PCBA测试协议模块
 *        注意: UART0 已在 tuya_init_last 中初始化, 此处只挂回调, 不重复 tal_uart_init
 */
OPERATE_RET pcba_test_init(VOID_T);

/**
 * @brief 检查是否在PCBA产测模式
 */
BOOL_T pcba_test_is_active(VOID_T);

/**
 * @brief UART接收数据处理(由 tuya_uart_irq_rx_cb 转发)
 */
VOID_T pcba_test_uart_rx(UINT8_T *data, UINT16_T len);

#endif
