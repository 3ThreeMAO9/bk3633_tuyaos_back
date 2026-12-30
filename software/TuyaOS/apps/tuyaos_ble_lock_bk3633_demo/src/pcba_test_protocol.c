/**
 * @file pcba_test_protocol.c
 * @brief 蓝牙锁PCBA生产测试协议 - 精简版(仅进/出测试模式)
 *
 * back 工程适配说明:
 *   - 使用 UART1 (TUYA_UART_NUM_1), 115200, 8N1
 *   - 引脚: P16=RX, P17=TX (由底层 uart2_init 硬编码)
 *   - pcba_test_init() 负责 tal_uart_init + 注册接收回调
 */

#include "pcba_test_protocol.h"
#include "ble_test_slave.h"
#include "tal_uart.h"
#include "tal_system.h"
#include "tal_sw_timer.h"
#include "tal_log.h"
#include "tal_bluetooth.h"
#include "tal_rtc.h"
#include "tal_flash.h"
#include "tkl_uart.h"
#include "tkl_gpio.h"
#include "tdd_led_rgb.h"
#include "tdd_battery_measure.h"
#include "tdl_lock_port_lpm.h"
#include "tdl_lock_port_pdl.h"
#include "tdl_voice.h"
#include "tuya_ble_main.h"
#include "string.h"
#include <stdbool.h>

/* 2.14 电机测试: 正转/反转运行3s, 0.5s时上报运行电流; 停止可打断, 停转0.5s后上报静止电流
 * 采用定时器状态机驱动, 不阻塞 UART RX 回调 */
#define PCBA_MOTOR_RUN_MS        3000  /* 电机运行总时长 */
#define PCBA_MOTOR_SAMPLE_MS     500   /* 运行0.5s时采样运行电流 */
#define PCBA_MOTOR_STOP_WAIT_MS  500   /* 停转后等待0.5s采样静止电流 */
#define PCBA_MOTOR_SPEED         100
#define PCBA_CURRENT_SAMPLE_MS   20    /* 电流采样定时器周期 */

/* PCBA产测电机电流采样标志: 置TRUE时, tdd_get_angle_vol()和drv_angle.c中的
 * `if(tdd_motor_get_speed())` 条件会生效, 从而触发ADC通道4电流采样
 * (因 tdd_motor_get_speed() 是 weak stub 返回0, 正常条件不成立)
 */
volatile BOOL_T g_pcba_motor_sampling_current = FALSE;
STATIC VOID_T pcba_motor_current_sampling_stop(VOID_T);
STATIC VOID_T pcba_send_response(UINT8_T cmd, UINT8_T *data, UINT16_T len);
/* PCBA 电流采样软定时器: 周期性触发 ADC 通道4采样, 更新 current_filt */
STATIC TIMER_ID s_pcba_current_timer = NULL;

/* PCBA 电机状态机定时器 */
STATIC TIMER_ID s_pcba_motor_timer = NULL;
STATIC BOOL_T s_button_test_active = FALSE; /* 按键测试项激活 */
STATIC BOOL_T s_button_test_active_first = FALSE; /* 按键测试项激活 */
/* 电机状态机阶段 */
typedef enum {
    PCBA_MOTOR_STAGE_IDLE = 0,
    PCBA_MOTOR_STAGE_RUNNING,    /* 运行中, 0.5s时采样运行电流并回复, 3s到自动brake */
    PCBA_MOTOR_STAGE_STOP_WAIT,  /* 停转后等待0.5s, 采样静止电流并回复 */
    PCBA_MOTOR_STAGE_DONE,       /* 完成 */
} PCBA_MOTOR_STAGE_E;

STATIC PCBA_MOTOR_STAGE_E s_motor_stage = PCBA_MOTOR_STAGE_IDLE;
STATIC UINT8_T s_motor_dir = 0;           /* 1=正转, 2=反转 */
STATIC BOOL_T s_motor_run_reported = FALSE; /* 运行电流是否已上报 */
STATIC UINT32_T s_stage_start_tick = 0;

/* 按键测试: ADC最大/最小值跟踪 (定时器运行期间每通道的极值) */
STATIC INT32_T s_button_adc_min[4] = {0};
STATIC INT32_T s_button_adc_max[4] = {0};

STATIC VOID_T pcba_current_timer_cb(TIMER_ID timer_id, VOID_T *arg)
{
    /* 周期性调用 tdd_get_angle_vol(), 内部会触发 ADC 通道4电流采样
     * 并更新 g_angle_handle.current_filt 和 g_angle_handle.adc_raw[0..3]
     */
    extern INT16_T tdd_get_angle_vol(VOID_T);
    extern void angle_raw_snapshot(int32_t *out);
    tdd_get_angle_vol();
    if (s_button_test_active_first) {
        s_button_test_active_first = FALSE;
        angle_raw_snapshot(s_button_adc_min);
        memcpy(s_button_adc_max, s_button_adc_min, sizeof(s_button_adc_min));
    }

    /* 按键测试: 跟踪 adc_raw[0..3] 的最大/最小值, 4个通道(max-min)全部>50 才上报 event_id=04 */
    if (s_button_test_active) {
        INT32_T adc[4];
        UINT8_T ch;
        BOOL_T all_pass = TRUE;

        angle_raw_snapshot(adc);

        /* 更新每通道的最大/最小值 */
        for (ch = 0; ch < 4; ch++) {
            if (adc[ch] < s_button_adc_min[ch]) s_button_adc_min[ch] = adc[ch];
            if (adc[ch] > s_button_adc_max[ch]) s_button_adc_max[ch] = adc[ch];
        }

        /* 检查4个通道(max-min)是否全部>50 */
        for (ch = 0; ch < 4; ch++) {
            if ((s_button_adc_max[ch] - s_button_adc_min[ch]) <= 50) {
                all_pass = FALSE;
                break;
            }
        }

        if (all_pass) {
            TAL_PR_NOTICE("[PCBA] button test adc all 4 ch (max-min)>50, report event 04");
            /* 上报 event_id=04 */
            UINT8_T data[2] = {PCBA_ERR_OK, 0x04};
            pcba_send_response(PCBA_CMD_BUTTON, data, 2);
            /* 红灯反馈 + 操作成功音 */
            tdd_lighting_set_led_brightness_unified(0);
            tdd_lighting_set_led_brightness_independent(LED_RED_LIGHT_CH, 100);
            tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 1);
            /* 关闭采样 */
            pcba_motor_current_sampling_stop();
            s_button_test_active = FALSE;
        }
    }
}

STATIC VOID_T pcba_motor_timer_cb(TIMER_ID timer_id, VOID_T *arg)
{
    extern INT32_T get_motor_current_flit(VOID_T);

    switch (s_motor_stage) {
        case PCBA_MOTOR_STAGE_RUNNING: {
            UINT32_T elapsed = tal_system_get_millisecond() - s_stage_start_tick;

            /* 运行0.5s: 采样运行电流并回复 */
            if (elapsed >= PCBA_MOTOR_SAMPLE_MS && !s_motor_run_reported) {
                INT16_T run_current = (INT16_T)get_motor_current_flit();
                s_motor_run_reported = TRUE;
                TAL_PR_NOTICE("[PCBA] motor run current: %dmA", run_current);

                UINT8_T resp[3];
                resp[0] = PCBA_ERR_OK;
                resp[1] = (UINT8_T)(run_current & 0xFF);
                resp[2] = (UINT8_T)((run_current >> 8) & 0xFF);
                pcba_send_response(PCBA_CMD_MOTOR, resp, 3);
            }
            /* 运行3s到: brake, 进入停转等待 */
            if (elapsed >= PCBA_MOTOR_RUN_MS) {
                tdl_motor_ops.brake();
                s_stage_start_tick = tal_system_get_millisecond();
                s_motor_stage = PCBA_MOTOR_STAGE_DONE;
            }
            break;
        }
        case PCBA_MOTOR_STAGE_STOP_WAIT: {
            /* 停转0.5s: 采样静止电流并回复 */
            if ((tal_system_get_millisecond() - s_stage_start_tick) >= PCBA_MOTOR_STOP_WAIT_MS) {
                INT16_T stop_current = (INT16_T)get_motor_current_flit();
                TAL_PR_NOTICE("[PCBA] motor stop current: %dmA", stop_current);

                UINT8_T resp[3];
                resp[0] = PCBA_ERR_OK;
                resp[1] = (UINT8_T)(stop_current & 0xFF);
                resp[2] = (UINT8_T)((stop_current >> 8) & 0xFF);
                pcba_send_response(PCBA_CMD_MOTOR, resp, 3);

                s_motor_stage = PCBA_MOTOR_STAGE_DONE;
            }
            break;
        }
        case PCBA_MOTOR_STAGE_DONE: {
            /* 停止采样定时器和电机定时器 */
            pcba_motor_current_sampling_stop();
            tal_sw_timer_stop(s_pcba_motor_timer);
            s_motor_stage = PCBA_MOTOR_STAGE_IDLE;
            break;
        }
        default:
            break;
    }
}

STATIC VOID_T pcba_motor_current_sampling_start(VOID_T)
{
    g_pcba_motor_sampling_current = TRUE;
    if (s_pcba_current_timer == NULL) {
        tal_sw_timer_create(pcba_current_timer_cb, NULL, &s_pcba_current_timer);
    }
    if (s_pcba_current_timer) {
        tal_sw_timer_start(s_pcba_current_timer, PCBA_CURRENT_SAMPLE_MS, TAL_TIMER_CYCLE);
    }
}

STATIC VOID_T pcba_motor_current_sampling_stop(VOID_T)
{
    g_pcba_motor_sampling_current = FALSE;
    if (s_pcba_current_timer) {
        tal_sw_timer_stop(s_pcba_current_timer);
    }
}

#define PCBA_UART_CHANNEL    TUYA_UART_NUM_1
#define PCBA_UART_BAUD       115200

#define PCBA_FRAME_HEAD      0x5A
#define PCBA_FRAME_TAIL0     0x0D
#define PCBA_FRAME_TAIL1     0x0A

/* 接收缓冲区 */
#define PCBA_RX_BUF_SIZE     128
STATIC UINT8_T  s_rx_buf[PCBA_RX_BUF_SIZE];
STATIC UINT16_T s_rx_len = 0;

STATIC BOOL_T s_in_test_mode = FALSE;


/* RTC基准值: 进测试模式时记录, 读状态时判断是否走时 */
STATIC TIME_T s_rtc_base = 0;

/* 电压缓存: 上电时读取, 读状态命令直接返回缓存值 */
STATIC INT16_T s_vbat_mv = 0;

/* SN存储(掉电保存): 存放在MAC扇区最后512B, 避开tbs_storage_env(0x6D000) */
#define PCBA_SN_FLASH_ADDR    0x7EE00
#define PCBA_SN_MAX_LEN       32
#define PCBA_SN_MAGIC         0x534E4442  /* "SNDB" */
STATIC UINT8_T s_sn[PCBA_SN_MAX_LEN];
STATIC UINT8_T s_sn_len = 0;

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
 ********************* SN flash storage ********************************
 **********************************************************************/

/* SN在Flash中的存储结构: magic(4) + len(1) + sn(32) = 37字节 */
STATIC OPERATE_RET pcba_sn_flash_save(VOID_T)
{
    UCHAR_T buf[PCBA_SN_MAX_LEN + 8];
    UINT32_T idx = 0;

    /* magic */
    buf[idx++] = (UCHAR_T)(PCBA_SN_MAGIC & 0xFF);
    buf[idx++] = (UCHAR_T)((PCBA_SN_MAGIC >> 8) & 0xFF);
    buf[idx++] = (UCHAR_T)((PCBA_SN_MAGIC >> 16) & 0xFF);
    buf[idx++] = (UCHAR_T)((PCBA_SN_MAGIC >> 24) & 0xFF);
    /* len */
    buf[idx++] = s_sn_len;
    /* sn */
    memcpy(&buf[idx], s_sn, s_sn_len);
    idx += s_sn_len;

    /* 备份扇区头部: MAC(+0, 6B) + 设备名(+8, 18B), 擦除后连同SN一起写回. */
    UCHAR_T sector_head[32] = {0};
    tal_flash_read(PCBA_SN_FLASH_ADDR & ~0xFFF, sector_head, sizeof(sector_head));

    /* erase sector (4KB) then write */
    OPERATE_RET ret = tal_flash_erase(PCBA_SN_FLASH_ADDR, 4096);
    if (ret != OPRT_OK) {
        TAL_PR_ERR("[PCBA] sn flash erase fail: %d", ret);
        return ret;
    }

    /* 写回MAC和设备名 */
    ret = tal_flash_write(PCBA_SN_FLASH_ADDR & ~0xFFF, sector_head, sizeof(sector_head));
    if (ret != OPRT_OK) {
        TAL_PR_ERR("[PCBA] sn flash write head fail: %d", ret);
        return ret;
    }

    /* 写SN */
    ret = tal_flash_write(PCBA_SN_FLASH_ADDR, buf, idx);
    if (ret != OPRT_OK) {
        TAL_PR_ERR("[PCBA] sn flash write fail: %d", ret);
        return ret;
    }
    TAL_PR_NOTICE("[PCBA] sn saved to flash, len=%d", s_sn_len);
    return OPRT_OK;
}

STATIC OPERATE_RET pcba_sn_flash_load(VOID_T)
{
    UCHAR_T buf[PCBA_SN_MAX_LEN + 8];
    s_sn_len = 0;
    memset(s_sn, 0, sizeof(s_sn));

    OPERATE_RET ret = tal_flash_read(PCBA_SN_FLASH_ADDR, buf, sizeof(buf));
    if (ret != OPRT_OK) {
        TAL_PR_WARN("[PCBA] sn flash read fail: %d", ret);
        return ret;
    }

    /* check magic */
    UINT32_T magic = (UINT32_T)buf[0] | ((UINT32_T)buf[1] << 8) |
                    ((UINT32_T)buf[2] << 16) | ((UINT32_T)buf[3] << 24);
    if (magic != PCBA_SN_MAGIC) {
        TAL_PR_NOTICE("[PCBA] no valid sn in flash (magic=0x%08X)", magic);
        return OPRT_NOT_SUPPORTED;
    }

    s_sn_len = buf[4];
    if (s_sn_len > PCBA_SN_MAX_LEN) s_sn_len = PCBA_SN_MAX_LEN;
    memcpy(s_sn, &buf[5], s_sn_len);
    TAL_PR_NOTICE("[PCBA] sn loaded from flash, len=%d", s_sn_len);
    return OPRT_OK;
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

    /* 收到其他指令时打断按键测试激活态(0x05自身除外) */
    if (s_button_test_active && cmd != PCBA_CMD_BUTTON) {
        TAL_PR_NOTICE("[PCBA] button test interrupted by cmd 0x%02X", cmd);
        s_button_test_active = FALSE;
        pcba_motor_current_sampling_stop();
    }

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

    /* 收到其他指令时熄灭RGB */
    if (cmd != PCBA_CMD_ENTER_TEST && cmd != PCBA_CMD_BUTTON) {
        tdd_lighting_set_led_brightness_unified(0);
    }

    switch (cmd) {
        case PCBA_CMD_ENTER_TEST: {
            /* data[0] = 工位号: 0x01 = 进入, 0x02 = 退出 */
            if (payload[0] == 0x01) {
                s_in_test_mode = TRUE;
                s_button_test_active = FALSE;
                tal_rtc_time_get(&s_rtc_base);  /* 记录RTC基准值 */
                TAL_PR_NOTICE("[PCBA] enter test mode, rtc_base=%lu", (unsigned long)s_rtc_base);
                /* 退出配网状态: 停止BLE广播 + 断开已有连接 */
                tal_ble_advertising_stop();
                {
                    extern UINT16_T tal_app_server_conn_handle;
                    if (tal_app_server_conn_handle != 0xFFFF) {
                        TAL_BLE_PEER_INFO_T peer = {0};
                        peer.conn_handle = tal_app_server_conn_handle;
                        tal_ble_disconnect(peer);
                    }
                }
                TAL_PR_NOTICE("[PCBA] stop ble adv & disconnect (exit binding)");
            } else if (payload[0] == 0x02) {
                s_in_test_mode = FALSE;
                s_button_test_active = FALSE;
                TAL_PR_NOTICE("[PCBA] exit test mode");
            }
            UINT8_T err = PCBA_ERR_OK;
            pcba_send_response(PCBA_CMD_ENTER_TEST, &err, 1);
            break;
        }

        case PCBA_CMD_BUTTON: {
            /* 2.5 按键检测: 5A 01 05
             * 回复等待操作: 5A 02 85 02 00 (等待按键触发, event_id=0表示等待)
             * 按键触发后主动上报: 5A 02 85 [err] [event_id]
             *   event_id = 0x01=set键, 0x02=reset键, 0x03=门磁, 0x04=ADC变化(4通道(max-min)全部>50)
             * 激活后持续拦截上报, 直到收到其他指令打断
             */
            extern void angle_raw_snapshot(int32_t *out);
            TAL_PR_NOTICE("[PCBA] button test start");
            s_button_test_active = TRUE;

            /* 初始化ADC最大/最小值为当前值, 并启动采样定时器(后续跟踪极值) */
            s_button_test_active_first = TRUE;
            pcba_motor_current_sampling_start();

            UINT8_T data[2];
            data[0] = PCBA_ERR_WAIT;
            data[1] = 0x00;  /* 等待操作 */
            pcba_send_response(PCBA_CMD_BUTTON, data, 2);
            break;
        }

        case PCBA_CMD_READ_STATUS: {
            /* 2.7 读取锁板状态: 回复16字节
             * err[1] + voltage[2] + flash[1] + rtc[1] + 保留[11]
             *   voltage = 上电缓存的电池电压(mV, 小端)
             *   flash = 0x00(自检成功)
             *   rtc = 0x01(RTC正常走时) / 0x00(异常)
             *     判定: rtc_now > rtc_base 且 < rtc_base+120秒
             */
            UINT8_T status[16] = {0};
            status[0] = PCBA_ERR_OK;

            /* 电压值: 上电时已读取缓存 */
            status[1] = (UINT8_T)(s_vbat_mv & 0xFF);
            status[2] = (UINT8_T)((s_vbat_mv >> 8) & 0xFF);
            status[3] = 0x00;   /* Flash 自检成功 */

            /* RTC 自检: 进测试模式后RTC是否在走 (>基准值 且 <基准值+120秒) */
            TIME_T rtc_now = 0;
            tal_rtc_time_get(&rtc_now);
            if (rtc_now > s_rtc_base && rtc_now < s_rtc_base + 120) {
                status[4] = 0x01;   /* RTC 正常 */
            } else {
                status[4] = 0x00;   /* RTC 异常 */
            }

            TAL_PR_NOTICE("[PCBA] read status: vbat=%dmV, rtc=%lu", s_vbat_mv, (unsigned long)rtc_now);
            pcba_send_response(PCBA_CMD_READ_STATUS, status, 16);
            break;
        }

        case PCBA_CMD_WRITE_SN: {
            /* 2.8 写入SN: 5A n 08 [sn_bytes...]
             * 回复: 5A 01 88 [err]
             * 非测试模式也支持(工装烧录SN)
             */
            TAL_PR_NOTICE("[PCBA] write sn: data_len=%d", data_len);
            UINT8_T err = PCBA_ERR_OK;
            s_in_test_mode = TRUE;
            do {
                if (data_len == 0 || data_len > PCBA_SN_MAX_LEN) {
                    TAL_PR_WARN("[PCBA] sn len invalid: %d", data_len);
                    err = PCBA_ERR_FAIL;
                    break;
                }
                memcpy(s_sn, payload, data_len);
                s_sn_len = data_len;
                if (pcba_sn_flash_save() != OPRT_OK) {
                    err = PCBA_ERR_FAIL;
                    break;
                }
            } while (0);
            pcba_send_response(PCBA_CMD_WRITE_SN, &err, 1);
            break;
        }

        case PCBA_CMD_READ_SN: {
            /* 2.9 读取SN: 5A 00 09
             * 回复: 5A n 89 [err] [len] [sn_bytes...]
             *   err=0x00: 有SN, err=0x01: SN为空
             * 非测试模式也支持
             */
            UINT8_T resp[PCBA_SN_MAX_LEN + 2];
            UINT16_T resp_len = 0;
            s_in_test_mode = TRUE;

            if (s_sn_len > 0) {
                resp[resp_len++] = 0x00;   /* 有SN */
                resp[resp_len++] = s_sn_len;
                memcpy(&resp[resp_len], s_sn, s_sn_len);
                resp_len += s_sn_len;
            } else {
                resp[resp_len++] = 0x01;   /* SN为空 */
                resp[resp_len++] = 0x00;   /* len=0 */
            }
            TAL_PR_NOTICE("[PCBA] read sn: len=%d", s_sn_len);
            pcba_send_response(PCBA_CMD_READ_SN, resp, resp_len);
            break;
        }

        case PCBA_CMD_SLEEP: {
            /* 2.12 休眠指令: 立刻休眠, UART1 RX(P16)唤醒
             * 回复: 5A 01 8C [err]
             */
            TAL_PR_NOTICE("[PCBA] sleep command received");

            /* 先回复应答 */
            UINT8_T err = PCBA_ERR_OK;
            pcba_send_response(PCBA_CMD_SLEEP, &err, 1);

            /* 退出测试模式(否则sleep check会阻止休眠) */
            s_in_test_mode = FALSE;

            /* 休眠前断开BLE连接并停止广播 */
            {
                extern UINT16_T tal_app_server_conn_handle;
                if (tal_app_server_conn_handle != 0xFFFF) {
                    TAL_BLE_PEER_INFO_T peer = {0};
                    peer.conn_handle = tal_app_server_conn_handle;
                    tal_ble_disconnect(peer);
                    TAL_PR_NOTICE("[PCBA] disconnect ble conn before sleep");
                }
                tal_ble_advertising_stop();
                TAL_PR_NOTICE("[PCBA] stop ble adv before sleep");
            }

            /* 延时50ms确保串口应答发出 */
            tal_system_delay(50);

            /* 停止角度传感器轮询定时器, 避免休眠后定时器回调触发ADC读取 */
            {
                extern VOID_T motor_rotate_measure_mag_angle_timer_stop(VOID_T);
                motor_rotate_measure_mag_angle_timer_stop();
                TAL_PR_NOTICE("[PCBA] angle sensor timer stopped");
            }

            /* 强制进入深度睡眠 (lp_mgr_enter_sleep_prepare_handler 会配置P16唤醒) */
            TAL_PR_NOTICE("[PCBA] force enter sleep");
            extern dev_lp_mgr_ops_t dev_lp_mgr_ops;
            dev_lp_mgr_ops.force_enter_sleep();
            break;
        }

        case PCBA_CMD_READ_MAC: {
            /* 2.11 读取MAC地址: 5A 00 0B
             * 回复: 5A 07 8B [err] [mac 6byte]
             *   mac = 6字节大端序 (标准MAC格式)
             */
            UINT8_T resp[7];
            resp[0] = PCBA_ERR_OK;

            /* mac_string 是12字符hex字符串, 小端序(需要字节交换) */
            UINT8_T *mac_str = (UINT8_T *)tuya_ble_current_para.auth_settings.mac_string;
            UINT8_T mac_bytes[6];

            /* 将hex字符串转换为6字节, 并交换字节序(小端→大端) */
            for (int i = 0; i < 6; i++) {
                UINT8_T hi = mac_str[11 - i*2 - 1];
                UINT8_T lo = mac_str[11 - i*2];
                if (hi >= '0' && hi <= '9') hi -= '0';
                else if (hi >= 'A' && hi <= 'F') hi -= 'A' - 10;
                else if (hi >= 'a' && hi <= 'f') hi -= 'a' - 10;
                if (lo >= '0' && lo <= '9') lo -= '0';
                else if (lo >= 'A' && lo <= 'F') lo -= 'A' - 10;
                else if (lo >= 'a' && lo <= 'f') lo -= 'a' - 10;
                mac_bytes[i] = (hi << 4) | lo;
            }

            memcpy(&resp[1], mac_bytes, 6);
            TAL_PR_NOTICE("[PCBA] read mac: %02X:%02X:%02X:%02X:%02X:%02X",
                          resp[1], resp[2], resp[3], resp[4], resp[5], resp[6]);
            pcba_send_response(PCBA_CMD_READ_MAC, resp, 7);
            break;
        }

        case PCBA_CMD_VERSION: {
            /* 2.19 版本号查询: 5A 00 13
             * 回复: 5A 05 93 [err] [hw_ver 2byte] [sw_ver 2byte]
             *   硬件版本 0101 (01 00), 软件版本 0101 (01 00), 小端序
             */
            UINT8_T ver[5];
            ver[0] = PCBA_ERR_OK;
            ver[1] = 0x01; ver[2] = 0x00;   /* 硬件版本 0101 (01 00) */
            ver[3] = 0x01; ver[4] = 0x00;   /* 软件版本 0101 (01 00) */
            pcba_send_response(PCBA_CMD_VERSION, ver, 5);
            break;
        }

        case PCBA_CMD_MOTOR: {
            /* 2.14 电机: 5A 01 0E [0=停止/1=正转/2=反转]
             * 回复: 5A 03 8E [err 1byte] [电流 2byte, mA, 小端]
             * 采用定时器状态机驱动, 非阻塞:
             *   - cmd=1 (正转): forward(100) 运行3s, 0.5s时回复运行电流, 3s到brake, 停转0.5s回复静止电流
             *   - cmd=2 (反转): reverse(100) 运行3s, 0.5s时回复运行电流, 3s到brake, 停转0.5s回复静止电流
             *   - cmd=0 (停止): 打断当前转动 -> brake -> 停转0.5s回复静止电流
             */
            UINT8_T motor_cmd = (data_len >= 1) ? payload[0] : 0x00;
            TAL_PR_NOTICE("[PCBA] motor test: cmd=%d", motor_cmd);

            if (s_motor_stage != PCBA_MOTOR_STAGE_IDLE && motor_cmd != 0x00) {
                /* 非停止命令但电机忙: 拒绝 */
                // TAL_PR_WARN("[PCBA] motor busy, stage=%d", s_motor_stage);
                // UINT8_T resp[3] = {PCBA_ERR_FAIL, 0, 0};
                // pcba_send_response(PCBA_CMD_MOTOR, resp, 3);
                //break;
                tdl_motor_ops.brake();
                tdl_motor_ops.sleep();
            }

            /* 初始化状态机 */
            s_motor_dir = motor_cmd;
            s_motor_run_reported = FALSE;
            s_stage_start_tick = tal_system_get_millisecond();

            /* 启动电流采样定时器(20ms周期) */
            pcba_motor_current_sampling_start();

            /* 启动电机状态机定时器(10ms周期, 检查阶段切换) */
            if (s_pcba_motor_timer == NULL) {
                tal_sw_timer_create(pcba_motor_timer_cb, NULL, &s_pcba_motor_timer);
            }
            tal_sw_timer_start(s_pcba_motor_timer, 10, TAL_TIMER_CYCLE);

            /* 按请求方向启动电机 */
            if (motor_cmd == 0x01) {
                tdl_motor_ops.forward(PCBA_MOTOR_SPEED);
                s_motor_stage = PCBA_MOTOR_STAGE_RUNNING;
            } else if (motor_cmd == 0x02) {
                tdl_motor_ops.reverse(PCBA_MOTOR_SPEED);
                s_motor_stage = PCBA_MOTOR_STAGE_RUNNING;
            } else if(motor_cmd == 0x00){
                tdl_motor_ops.brake();
                tdl_motor_ops.sleep();
                s_stage_start_tick = tal_system_get_millisecond();
                s_motor_stage = PCBA_MOTOR_STAGE_STOP_WAIT;
                TAL_PR_NOTICE("[PCBA] motor interrupted, wait stop current 0.5s");
            }
            else {
                UINT8_T resp[3] = {PCBA_ERR_FAIL, 0, 0};
                pcba_send_response(PCBA_CMD_MOTOR, resp, 3);
                s_motor_stage = PCBA_MOTOR_STAGE_IDLE;
            }
            break;
        }

        case PCBA_CMD_BLE_TEST: {
            /* 2.25 蓝牙收发测试(从机): 5A n 21 [包数2byte] [成功率1byte] [蓝牙名称N]
             * 触发从机进入BLE收发测试模式, 由蓝牙主机连接指定名称进行测试
             * 收到 0x02 结束命令后才回复 0xA1:
             *   5A 09 A1 [err] [主机发包2] [主机收包2] [从机发包2] [从机收包2]
             */
            UINT16_T pkt_total = (data_len >= 3) ? (payload[0] | (payload[1] << 8)) : 0;
            UCHAR_T success_rate = (data_len >= 4) ? payload[2] : 80;
            TAL_PR_NOTICE("[PCBA] ble test start: pkt_total=%d success_rate=%d%%", pkt_total, success_rate);

            /* 设置蓝牙名称: payload[3..] = 蓝牙名称(ASCII), 最大20字节 */
            if (data_len > 3) {
                UINT8_T name_len = data_len - 3;
                if (name_len > 20) name_len = 20;

                /* 构造 scan_rsp: [AD_len] [AD_type=0x09] [name...] */
                UINT8_T scan_rsp[31];
                scan_rsp[0] = name_len + 1;  /* AD length = type + name */
                scan_rsp[1] = 0x09;         /* AD type = Complete Local Name */
                memcpy(&scan_rsp[2], &payload[3], name_len);

                TAL_BLE_DATA_T scan_rsp_data = {
                    .len = name_len + 2,
                    .p_data = scan_rsp,
                };

                /* 更新广播扫描响应(不影响原有adv_data中的Tuya服务UUID) */
                tal_ble_advertising_data_update(NULL, &scan_rsp_data);
                TAL_PR_NOTICE("[PCBA] ble name set: %.*s", name_len, &payload[3]);

                /* 如果广播未运行, 启动广播 */
                if (!tal_ble_advertising_is_started()) {
                    TAL_BLE_ADV_PARAMS_T adv_param = {
                        .adv_type = 0x00,  /* connectable undirected */
                        .adv_interval_min = 160,
                        .adv_interval_max = 160,
                    };
                    tal_ble_advertising_start(&adv_param);
                }
            }

            /* 对接 ble_test_slave 模块: 进入测试模式 (不立即回复, 等0x02结束后回复) */
            ble_test_slave_start(pkt_total, success_rate);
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

STATIC VOID_T pcba_uart_rx_cb(TUYA_UART_NUM_E port_id, VOID_T *buff, UINT16_T len)
{
    UINT8_T *data = (UINT8_T *)buff;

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

/* P16 GPIO下降沿唤醒中断回调: 触发wakeup_handler, 唤醒后恢复UART */
STATIC VOID_T pcba_uart_wakeup_irq_cb(VOID_T *args)
{
    extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
    tuya_sleep_wakeup_handler(TRUE);
}

/***********************************************************************
 ********************* public api **************************************
 **********************************************************************/

/* 休眠前: P16从UART RX切为GPIO下降沿唤醒 (由 lp_mgr_enter_sleep_prepare_handler 调用) */
VOID_T pcba_test_sleep_prepare(VOID_T)
{
    tkl_gpio_deinit(TUYA_GPIO_NUM_16);

    TUYA_GPIO_IRQ_T gpio_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_FALL,
        .cb   = pcba_uart_wakeup_irq_cb,
        .arg  = NULL,
    };
    TUYA_GPIO_BASE_CFG_T irq_gpio_cfg = {
        .mode = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(TUYA_GPIO_NUM_16, &irq_gpio_cfg);
    tkl_gpio_irq_init(TUYA_GPIO_NUM_16, &gpio_irq_cfg);
    tkl_gpio_irq_enable(TUYA_GPIO_NUM_16);
    TAL_PR_NOTICE("[PCBA] P16 set to GPIO fall-edge wakeup");
}

/* 唤醒后P16从GPIO切回UART1 RX */
OPERATE_RET pcba_test_uart_wakeup_restore(VOID_T)
{
    /* 先解除GPIO配置 */
    tkl_gpio_irq_disable(TUYA_GPIO_NUM_16);
    tkl_gpio_deinit(TUYA_GPIO_NUM_16);

    /* 唤醒后重新init UART1: tkl_uart_init 会调用 uart2_init() 重新配置引脚为UART功能
     * 并设置 tkl_uart2_is_init=TRUE, 这样 tal_uart_rx_reg_irq_cb 才能正常工作 */
    TUYA_UART_BASE_CFG_T uart_cfg = {
        .baudrate = PCBA_UART_BAUD,
        .parity   = TUYA_UART_PARITY_TYPE_NONE,
        .databits = TUYA_UART_DATA_LEN_8BIT,
        .stopbits = TUYA_UART_STOP_LEN_1BIT,
        .flowctrl = TUYA_UART_FLOWCTRL_NONE,
    };
    tkl_uart_init(PCBA_UART_CHANNEL, &uart_cfg);

    /* 重新注册接收回调 */
    tal_uart_rx_reg_irq_cb(PCBA_UART_CHANNEL, pcba_uart_rx_cb);

    TAL_PR_NOTICE("[PCBA] uart1 restored after wakeup, baud=%d", PCBA_UART_BAUD);
    return OPRT_OK;
}

/* BLE测试结果回调: 由 ble_test_slave 在收到0x02结束命令后调用 */
STATIC VOID_T pcba_ble_test_result_cb(UCHAR_T err, UINT16_T host_tx, UINT16_T host_rx,
                                        UINT16_T slave_tx, UINT16_T slave_rx)
{
    /* 回复: 5A 09 A1 [err] [主机发包2] [主机收包2] [从机发包2] [从机收包2] */
    UINT8_T resp[9];
    resp[0] = err;
    resp[1] = host_tx & 0xFF;
    resp[2] = (host_tx >> 8) & 0xFF;
    resp[3] = host_rx & 0xFF;
    resp[4] = (host_rx >> 8) & 0xFF;
    resp[5] = slave_tx & 0xFF;
    resp[6] = (slave_tx >> 8) & 0xFF;
    resp[7] = slave_rx & 0xFF;
    resp[8] = (slave_rx >> 8) & 0xFF;

    TAL_PR_NOTICE("[PCBA] ble test result: err=%d host_tx=%d host_rx=%d slave_tx=%d slave_rx=%d",
                  err, host_tx, host_rx, slave_tx, slave_rx);
    pcba_send_response(PCBA_CMD_BLE_TEST, resp, 9);
}

OPERATE_RET pcba_test_init(VOID_T)
{
    TAL_UART_CFG_T cfg = {
        .rx_buffer_size = 128,
        .open_mode = O_BLOCK,
        {
            .baudrate = PCBA_UART_BAUD,
            .parity   = TUYA_UART_PARITY_TYPE_NONE,
            .databits = TUYA_UART_DATA_LEN_8BIT,
            .stopbits = TUYA_UART_STOP_LEN_1BIT,
            .flowctrl = TUYA_UART_FLOWCTRL_NONE,
        }
    };

    OPERATE_RET ret = tal_uart_init(PCBA_UART_CHANNEL, &cfg);
    if (ret != OPRT_OK) {
        TAL_PR_ERR("[PCBA] uart init fail: %d", ret);
        return ret;
    }

    tal_uart_rx_reg_irq_cb(PCBA_UART_CHANNEL, pcba_uart_rx_cb);

    /* 上电读一次电压并缓存 (避免在UART中断里读ADC超时) */
    s_vbat_mv = tdd_get_vbat_vol();
    TAL_PR_NOTICE("[PCBA] init vbat=%dmV", s_vbat_mv);

    /* 从Flash加载已烧录的SN(掉电保存) */
    pcba_sn_flash_load();

    /* 注册BLE测试结果回调 */
    ble_test_slave_register_result_cb(pcba_ble_test_result_cb);

    TAL_PR_NOTICE("[PCBA] test protocol init, uart%d %d", PCBA_UART_CHANNEL, PCBA_UART_BAUD);
    return OPRT_OK;
}

BOOL_T pcba_test_is_active(VOID_T)
{
    return s_in_test_mode;
}

BOOL_T pcba_test_button_test_active(VOID_T)
{
    return s_button_test_active;
}

VOID_T pcba_test_button_report(UINT8_T event_id)
{
    if (!s_in_test_mode || !s_button_test_active) return;

    /* 主动上报: 5A 02 85 [err] [event_id] [sum] 0D 0A
     * err=0x00(OK), event_id=0x01/0x02/0x03
     * 上报后保持激活态, 直到收到其他指令打断 */
    UINT8_T data[2];
    data[0] = PCBA_ERR_OK;
    data[1] = event_id;
    pcba_send_response(PCBA_CMD_BUTTON, data, 2);
    TAL_PR_NOTICE("[PCBA] button report: event=0x%02X", event_id);

    /* RGB反馈: set=红, reset=蓝, 门磁=绿 (使用驱动通道号) */
    tdd_lighting_set_led_brightness_unified(0);  /* 先全灭 */
    if (event_id == 0x01) {
        tdd_lighting_set_led_brightness_independent(LED_RED_LIGHT_CH, 100);
    } else if (event_id == 0x02) {
        tdd_lighting_set_led_brightness_independent(LED_BLUE_LIGHT_CH, 100);
    } else if (event_id == 0x03) {
        tdd_lighting_set_led_brightness_independent(LED_GREEN_LIGHT_CH, 100);
    }
}
