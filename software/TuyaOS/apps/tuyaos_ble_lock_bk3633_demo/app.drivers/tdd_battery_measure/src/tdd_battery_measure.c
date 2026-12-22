/**
 * @file tdd_battery_measure.c
 * @brief This is tdd_battery_measure file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_battery_measure.h"
#include "tdd_motor_chip.h"
#include "tkl_adc.h"
#include "tkl_gpio.h"
#include "tal_log.h"
#include "adc.h"
#include <stdint.h>

extern void Delay_us(int num);
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_VBAT_LOGI(...)       TAL_PR_INFO(__VA_ARGS__)
#define TDD_VBAT_LOGD(...)       TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_VBAT_LOGE(...)       TAL_PR_ERR(__VA_ARGS__)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
VBAT_CALC_CALLBACK vbat_calculate_callback = NULL;
#include "BK3633_RegList.h"
/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
extern volatile uint32_t XVR_ANALOG_REG_BAK[16];
extern void Delay_us(int num);
INT32_T k = 1;
INT32_T vol_result=0,vol_result1=0,vol_result2=0;
INT16_T tdd_get_vbat_vol(VOID_T)
{
    static INT16_T vol = 0;
    

    // TUYA_ADC_BASE_CFG_T adc_cfg = {
    //     .ch_nums = 1,
    //     .ch_list.data = (1<<VBAT_ADC_CHANNEL),
    //     .width = 10,
    //     .type = TUYA_ADC_INNER_SAMPLE_VOL,
    // };
    // tkl_adc_init(TUYA_ADC_NUM_0, &adc_cfg);

    //tkl_adc_read_single_channel(TUYA_ADC_NUM_0, VBAT_ADC_CHANNEL, &result);
    uint8_t i;
    uint16_t calib_temp=0;

    XVR_ANALOG_REG_BAK[7] |= (1<<19);
    addXVR_Reg0x7 = XVR_ANALOG_REG_BAK[7];
    adc_init(7,1);

    for(i=0;i<6;i++)
    {
        calib_temp += adc_get_value(7,1);
        Delay_us(1000);
    }
    
    //referance_voltage=(0xff*STABL_VALT)/(calib_temp/CALIB_COUNT);///计算后值为103，那么参考电压就为1.03V
    //uart_printf("referance_voltage=%d\r\n",referance_voltage);
    vol_result1 = calib_temp/6;
    XVR_ANALOG_REG_BAK[7] &= ~(1<<19);
    addXVR_Reg0x7 = XVR_ANALOG_REG_BAK[7];
    
		
//		tkl_gpio_write(TUYA_GPIO_NUM_6, TUYA_GPIO_LEVEL_HIGH);
//		Delay_us(1000);
//		adc_init(4, 1);
//		calib_temp = 0;
//		for(i=0;i<6;i++)
//    {
//        calib_temp += adc_get_value(4,1);
//        Delay_us(1000);
//    }
//    
//    vol_result2 = calib_temp/6;
//		adc_deinit(4);

		tkl_gpio_write(TUYA_GPIO_NUM_6, TUYA_GPIO_LEVEL_LOW);
		Delay_us(1000);
		adc_init(4, 1);
		calib_temp = 0;
		for(i=0;i<6;i++)
    {
        calib_temp += adc_get_value(4,1);
        Delay_us(1000);
    }
    
    vol_result = calib_temp/6;
		
		
		tkl_gpio_write(TUYA_GPIO_NUM_6, TUYA_GPIO_LEVEL_HIGH);
		Delay_us(1000);
		calib_temp = 0;
		for(i=0;i<6;i++)
    {
        calib_temp += adc_get_value(4,1);
        Delay_us(1000);
    }
    tkl_gpio_write(TUYA_GPIO_NUM_6, TUYA_GPIO_LEVEL_LOW);
    vol_result2 = calib_temp/6;
		
		if(vol_result1-vol_result2){
			k = 825000/(vol_result1-vol_result2);
			vol = (vol_result-vol_result2) * k * 0.011f;
			vol += 200;//补偿二级管0.2V
		}
			
    TDD_VBAT_LOGE("result[%d]result1[%d]result2[%d]vol[%d]000000000000000000",vol_result,vol_result1,vol_result2,vol);
    // if (vbat_calculate_callback != NULL) {
    //     vol = vbat_calculate_callback(result);
    // } else {
    //     /*   Demo:
    //      *   float vbat (unit:mV) = result * 3.3 * VBAT_AMPLIFICATION * 1000 / 1023; 
    //      */
    //     TDD_VBAT_LOGE("is not registered convert adc to voltage func");
    // }

    //tdd_vbat_adc_drv_deinit();
    return vol;
}

OPERATE_RET tdd_vbat_adc_drv_init(VBAT_CALC_CALLBACK cb)
{
    OPERATE_RET ret;

    if (cb) {
        vbat_calculate_callback = cb;
    }

    // TUYA_ADC_BASE_CFG_T adc_cfg = {
    //     .ch_list.data = (1<<VBAT_ADC_CHANNEL),
    //     .width = 10,
    //     .type = TUYA_ADC_INNER_SAMPLE_VOL,
    // };
    // ret = tkl_adc_init(TUYA_ADC_NUM_7, &adc_cfg);
    // if (ret != OPRT_OK) {
    //     TDD_VBAT_LOGE("adc init failed");
    //     return ret;
    // }

    // TDD_VBAT_LOGI("adc init ok");
    return OPRT_OK;
}

OPERATE_RET tdd_vbat_adc_drv_deinit(VOID_T)//会干扰其他通道
{
    //!< deinit adc
    //tkl_adc_deinit(TUYA_ADC_NUM_7);

    //!< config to TUYA_GPIO_HIGH_IMPEDANCE
    // TUYA_GPIO_BASE_CFG_T gpio_cfg = {
    //     .mode = TUYA_GPIO_HIGH_IMPEDANCE,
    //     .direct = TUYA_GPIO_INPUT,
    //     .level = TUYA_GPIO_LEVEL_LOW,
    // };
    // tkl_gpio_init(VBAT_ADC_PIN_ID, &gpio_cfg);

    TDD_VBAT_LOGD("adc deinit ok");
    return OPRT_OK;
}


//adc angle 
/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
ANGLE_CALC_CALLBACK angle_calculate_callback = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

// 快速ADC采样：直接轮询FIFO_EMPTY标志，Delay_us(1)而非Delay_us(10)。
// 100ms轮询下，4路×3ms忙等是平均功耗最大的来源。
// 实际ADC转换只需~10us，忙等Delay_us(10)是9倍浪费。
// 用法：init已配置好通道，这里只切换通道+启动+等FIFO+读值。
STATIC uint16_t tdd_adc_get_value_fast(uint8_t channel, uint8_t mode)
{
    uint16_t adc_cnt = 0;
    uint16_t val = 0;
    // 禁用ADC中断，避免中断与轮询竞争
    uint32_t int_tmp = SYS_REG0X10_INT_EN;
    SYS_REG0X10_INT_EN = int_tmp & (~(0x01 << POS_SYS_REG0X10_INT_EN_ADC));
    // 启动ADC转换
    SADC_REG0X0_CFG0 |= SET_ADC_EN + (mode << POS_SADC_REG0X0_CFG0_MODE) + (channel << POS_SADC_REG0X0_CFG0_CHNL);
    // 轮询FIFO_EMPTY：空=还没转换完，非空=有数据可读
    while (SADC_REG0X0_CFG0 & (0x01 << POS_SADC_REG0X0_CFG0_FIFO_EMPTY))
    {
        if (++adc_cnt > 200) break;  // 200×1us=200us超时
        Delay_us(1);
    }
    if (!(SADC_REG0X0_CFG0 & (0x01 << POS_SADC_REG0X0_CFG0_FIFO_EMPTY)))
    {
        Delay_us(1);  // 稳定延时
        val = SADC_REG0X4_DAT >> 2;
    }
    // 清除使能位+通道选择
    SADC_REG0X0_CFG0 &= ~(SET_ADC_EN + (0x03 << POS_SADC_REG0X0_CFG0_MODE) + (0x0f << POS_SADC_REG0X0_CFG0_CHNL));
    // 恢复中断
    SYS_REG0X10_INT_EN = int_tmp;
    return val;
}

INT16_T tdd_get_angle_vol(VOID_T)
{
    INT16_T vol = 0;
    INT32_T result[5]={0};
    // 每次都init：init里SET_SADC_POWER_UP开偏置，是正确采样的前提。
    // 不能只init一次后跳过，否则末尾关偏置后下次采样偏置没开→ADC异常。
    tdd_angle_adc_drv_init(NULL);
    result[1] = tdd_adc_get_value_fast(ANGLE_X_N_ADC_CHANNEL, 1);
    result[0] = tdd_adc_get_value_fast(ANGLE_X_P_ADC_CHANNEL, 1);
    result[2] = tdd_adc_get_value_fast(ANGLE_Y_P_ADC_CHANNEL, 1);
    result[3] = tdd_adc_get_value_fast(ANGLE_Y_N_ADC_CHANNEL, 1);

    if(tdd_motor_get_speed())
    {
        result[4] = tdd_adc_get_value_fast(4, 1) - vol_result2;
        result[4] = result[4]*k*0.001f;//20mv 是1A
    }

    extern int32_t timer_50ms_angle_task(INT32_T *result);
    vol = timer_50ms_angle_task(result);

    // 采样完立刻关断ADC模拟偏置：否则100ms轮询下偏置持续开着漏电。
    // 只关偏置不改GPIO(保持FLOAT浮空)，下次采样init会重新开偏置。
    SYS_REG0X3_POWER |= (1<<POS_SYS_REG0X3_SADC_PWD);
    return vol;
}

OPERATE_RET tdd_angle_adc_drv_init(VBAT_CALC_CALLBACK cb)
{
    OPERATE_RET ret;

    if (cb) {
        angle_calculate_callback = cb;
    }

    // TUYA_ADC_BASE_CFG_T adc_cfg = {
    //     .ch_list.data = (1<<ANGLE_X_P_ADC_CHANNEL),
    //     .width = 10,
    //     .type = TUYA_ADC_EXTERNAL_SAMPLE_VOL,
    // };
    // ret = tkl_adc_init(ANGLE_X_P_ADC_CHANNEL, &adc_cfg);
    // if (ret != OPRT_OK) {
    //     TDD_VBAT_LOGE("adc init failed");
    //     return ret;
    // }


    // adc_cfg.ch_list.data = (1<<ANGLE_X_N_ADC_CHANNEL);
    //  ret = tkl_adc_init(ANGLE_X_N_ADC_CHANNEL, &adc_cfg);
    // if (ret != OPRT_OK) {
    //     TDD_VBAT_LOGE("adc init failed");
    //     return ret;
    // }
    // adc_cfg.ch_list.data = (1<<ANGLE_Y_P_ADC_CHANNEL);
    //  ret = tkl_adc_init(ANGLE_Y_P_ADC_CHANNEL, &adc_cfg);
    // if (ret != OPRT_OK) {
    //     TDD_VBAT_LOGE("adc init failed");
    //     return ret;
    // }
    // adc_cfg.ch_list.data = (1<<ANGLE_Y_N_ADC_CHANNEL);
    //  ret = tkl_adc_init(ANGLE_Y_N_ADC_CHANNEL, &adc_cfg);
    // if (ret != OPRT_OK) {
    //     TDD_VBAT_LOGE("adc init failed");
    //     return ret;
    // }

    adc_init(ANGLE_X_P_ADC_CHANNEL, 1);
    adc_init(ANGLE_X_N_ADC_CHANNEL, 1);
    adc_init(ANGLE_Y_P_ADC_CHANNEL, 1);
    adc_init(ANGLE_Y_N_ADC_CHANNEL, 1);
    adc_init(4, 1);

    //TDD_VBAT_LOGI("adc init ok");
    return OPRT_OK;
}

OPERATE_RET tdd_angle_adc_drv_deinit(VOID_T)
{
    //!< deinit adc
    adc_deinit(ANGLE_X_P_ADC_CHANNEL);
    adc_deinit(ANGLE_X_N_ADC_CHANNEL);
    adc_deinit(ANGLE_Y_P_ADC_CHANNEL);
    adc_deinit(ANGLE_Y_N_ADC_CHANNEL);
    adc_deinit(4);
    adc_deinit(7);
    //!< config to TUYA_GPIO_HIGH_IMPEDANCE
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_HIGH_IMPEDANCE,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_NONE,
    };
    tkl_gpio_init(ANGLE_X_P_ADC_PIN_ID, &gpio_cfg);
    tkl_gpio_init(ANGLE_X_N_ADC_PIN_ID, &gpio_cfg);
    tkl_gpio_init(ANGLE_Y_P_ADC_PIN_ID, &gpio_cfg);
    tkl_gpio_init(ANGLE_Y_N_ADC_PIN_ID, &gpio_cfg);
    tkl_gpio_init(34, &gpio_cfg);
    //TDD_VBAT_LOGD("adc deinit ok");
    return OPRT_OK;
}

