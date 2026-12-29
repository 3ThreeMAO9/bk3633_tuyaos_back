/**
 * @file pcba_test_protocol.c
 * @brief 蓝牙锁PCBA生产测试协议 - 精简版(仅进/出测试模式)
 *
 * back 工程适配说明:
 *   - 复用本工程 log 脚 (TUYA_UART_NUM_0), UART 已在 tuya_init_last 中初始化
 *   - pcba_test_init() 仅注册接收回调入口, 实际 UART 数据由 tuya_uart_irq_rx_cb
 *     转发到 pcba_test_uart_rx() 进行帧解析
 */

#include "pcba_test_protocol.h"
#include "tal_uart.h"
#include "tal_system.h"
#include "tal_log.h"
#include "string.h"

#define PCBA_UART_CHANNEL    TUYA_UART_NUM_0

#define PCBA_FRAME_HEAD      0x5A
#define PCBA_FRAME_TAIL0     0x0D
#define PCBA_FRAME_TAIL1     0x0A

/* 接收缓冲区 */
#define PCBA_RX_BUF_SIZE     128
STATIC UINT8_T  s_rx_buf[PCBA_RX_BUF_SIZE];
STATIC UINT16_T s_rx_len = 0;

STATIC BOOL_T s_in_test_mode = FALSE;

/***********************************************************************
 ********************* uart send **************************************
 **********************************************************************/

STATIC VOID_T pcba_uart_write(UINT8_T *data, UINT16_T len)
{
    tal_uart_write(PCBA_UART_CHANNEL, data, len);
}

STATIC UINT8_T pcba_checksum(UINT8_T *data, UINT16_T len)
{
    UINT16_T sum = 0;
    for (UINT16_T i = 0; i < len; i++) {
        sum += data[i];
    }
    return (UINT8_T)(sum & 0xFF);
}

/***********************************************************************
 ********************* frame response *********************************
 **********************************************************************/

STATIC VOID_T pcba_send_response(UINT8_T cmd, UINT8_T *data, UINT16_T data_len)
{
    UINT8_T frame[64];
    UINT16_T idx = 0;

    frame[idx++] = PCBA_FRAME_HEAD;
    frame[idx++] = (UINT8_T)data_len;          /* len = 纯data长度 */
    frame[idx++] = cmd | 0x80;                /* 应答命令 = 请求 | 0x80 */
    if (data && data_len > 0) {
        memcpy(&frame[idx], data, data_len);
        idx += data_len;
    }
    frame[idx] = pcba_checksum(frame, idx);
    idx++;
    frame[idx++] = PCBA_FRAME_TAIL0;
    frame[idx++] = PCBA_FRAME_TAIL1;

    pcba_uart_write(frame, idx);
    TAL_PR_DEBUG("[PCBA] send resp: cmd=0x%02X", cmd | 0x80);
}

/***********************************************************************
 ********************* frame parser ***********************************
 **********************************************************************/

STATIC VOID_T pcba_frame_dispatch(UINT8_T *frame, UINT16_T len)
{
    /* 帧格式: 5A [len] [cmd] [data...] [sum] 0D 0A */
    if (len < 4) return;

    UINT8_T data_len = frame[1];
    UINT8_T cmd = frame[2];
    UINT16_T total = 2 + 1 + data_len + 1 + 2;  /* head+len + cmd + data + sum + tail */

    if (len < total) return;

    /* 校验和 */
    UINT8_T calc = pcba_checksum(frame, total - 3);
    UINT8_T recv = frame[3 + data_len];
    if (calc != recv) {
        TAL_PR_WARN("[PCBA] checksum fail: calc=0x%02X recv=0x%02X", calc, recv);
        return;
    }

    UINT8_T *payload = &frame[3];

    switch (cmd) {
        case PCBA_CMD_ENTER_TEST: {
            /* data[0] = 工位号: 0x01 = 进入, 0x02 = 退出 */
            if (payload[0] == 0x01) {
                s_in_test_mode = TRUE;
                TAL_PR_NOTICE("[PCBA] enter test mode");
            } else if (payload[0] == 0x02) {
                s_in_test_mode = FALSE;
                TAL_PR_NOTICE("[PCBA] exit test mode");
            }
            UINT8_T err = PCBA_ERR_OK;
            pcba_send_response(PCBA_CMD_ENTER_TEST, &err, 1);
            break;
        }
        default:
            TAL_PR_WARN("[PCBA] unknown cmd: 0x%02X", cmd);
            break;
    }
}

/***********************************************************************
 ********************* uart rx callback *******************************
 **********************************************************************/

VOID_T pcba_test_uart_rx(UINT8_T *data, UINT16_T len)
{
    for (UINT16_T i = 0; i < len; i++) {
        if (s_rx_len == 0 && data[i] != PCBA_FRAME_HEAD) {
            continue;  /* 等待帧头 */
        }
        if (s_rx_len < PCBA_RX_BUF_SIZE) {
            s_rx_buf[s_rx_len++] = data[i];
        }
        /* 检测包尾 0D 0A */
        if (s_rx_len >= 2 &&
            s_rx_buf[s_rx_len - 2] == PCBA_FRAME_TAIL0 &&
            s_rx_buf[s_rx_len - 1] == PCBA_FRAME_TAIL1) {
            pcba_frame_dispatch(s_rx_buf, s_rx_len);
            s_rx_len = 0;
        }
    }
}

/***********************************************************************
 ********************* public api **************************************
 **********************************************************************/

OPERATE_RET pcba_test_init(VOID_T)
{
    /* back 工程适配: UART0 已由 tuya_init_last 初始化, 此处不重复 tal_uart_init
       实际接收数据通过 tuya_uart_irq_rx_cb 转发至 pcba_test_uart_rx */

    TAL_PR_NOTICE("[PCBA] test protocol init, reuse uart%d", PCBA_UART_CHANNEL);
    return OPRT_OK;
}

BOOL_T pcba_test_is_active(VOID_T)
{
    return s_in_test_mode;
}
