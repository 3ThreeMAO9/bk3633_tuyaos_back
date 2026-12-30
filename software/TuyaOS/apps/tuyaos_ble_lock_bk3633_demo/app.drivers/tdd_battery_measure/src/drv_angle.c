#include "stdio.h"
#include "tdd_battery_measure.h"
#include "tkl_adc.h"
#include "tkl_gpio.h"
#include "tal_log.h"
#include "tdd_motor_chip.h"
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_VBAT_LOGI(...)       TAL_PR_INFO(__VA_ARGS__)
#define TDD_VBAT_LOGD(...)       TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_VBAT_LOGE(...)       TAL_PR_ERR(__VA_ARGS__)
#include "stdint.h"
#define Theta_180D 8192
#define Theta_init 4096
#define Theta_0 2048
#define Theta_1 1209
#define Theta_2 638
#define Theta_3 324
#define Theta_4 162
#define Theta_5 81
#define Theta_6 40
#define Theta_7 20
#define Theta_8 10
#define Theta_9 5
#define Theta_10 2
#define Theta_11 1

//============================================================================//
//==                          GetAtan2                                      ==//
//============================================================================//
//==函数说明: 反正切计算输入的SIN和COS信号ADC值对应的角度                   ==//
//==入口参数: y_in               输入的COS信号                              ==//
//==          x_in               输入的SIN信号                              ==//
//==          输入ADC的采样值需要是差分后信号，中值为0，有正有负            ==//
//==返回值:   输出的角度码字-8192~8192                                      ==//
//============================================================================//
int32_t GetAtan2(int16_t y_in, int16_t x_in)
{
	int32_t x[2], y[2], z;
	int32_t param_z;
	int32_t sita_di;
	if (y_in > 0 && x_in > 0)
	{
		if (y_in < x_in)
		{
			sita_di = 0;
			y[0] = y_in;
			x[0] = x_in;
			z = 0;
		}
		else
		{
			sita_di = 1;
			y[0] = x_in;
			x[0] = y_in;
			z = 0;
		}
	}
	else if (y_in > 0 && x_in < 0)
	{
		if (y_in > -x_in)
		{
			sita_di = 2;
			y[0] = -x_in;
			x[0] = y_in;
			z = 0;
		}
		else
		{
			sita_di = 3;
			y[0] = y_in;
			x[0] = -x_in;
			z = 0;
		}
	}
	else if (y_in < 0 && x_in < 0)
	{
		if (y_in > x_in)
		{
			sita_di = 4;
			y[0] = -y_in;
			x[0] = -x_in;
			z = 0;
		}
		else
		{
			sita_di = 5;
			y[0] = -x_in;
			x[0] = -y_in;
			z = 0;
		}
	}
	else if (y_in < 0 && x_in > 0)
	{
		if (-y_in > x_in)
		{
			sita_di = 6;
			y[0] = x_in;
			x[0] = -y_in;
			z = 0;
		}
		else
		{
			sita_di = 7;
			y[0] = -y_in;
			x[0] = x_in;
			z = 0;
		}
	}
	else
	{
		if (x_in == 0 && y_in > 0)
		{
			return Theta_init;
		}
		else if (x_in < 0 && y_in == 0)
		{
			return Theta_180D;
		}
		else if (x_in == 0 && y_in < 0)
		{
			return -Theta_init;
		}
		else
		{
			return 0;
		}
	}
	param_z = z;
	if (y[0] >= 0)
	{
		x[1] = x[0] + (y[0] >> 0);
		y[1] = y[0] - (x[0] >> 0);
		z = z + Theta_0;
	}
	else
	{
		x[1] = x[0] - (y[0] >> 0);
		y[1] = y[0] + (x[0] >> 0);
		z = z - Theta_0;
	}
	if (y[1] >= 0)
	{
		x[0] = x[1] + (y[1] >> 1);
		y[0] = y[1] - (x[1] >> 1);
		z = z + Theta_1;
	}
	else
	{
		x[0] = x[1] - (y[1] >> 1);
		y[0] = y[1] + (x[1] >> 1);
		z = z - Theta_1;
	}
	if (y[0] >= 0)
	{
		x[1] = x[0] + (y[0] >> 2);
		y[1] = y[0] - (x[0] >> 2);
		z = z + Theta_2;
	}
	else
	{
		x[1] = x[0] - (y[0] >> 2);
		y[1] = y[0] + (x[0] >> 2);
		z = z - Theta_2;
	}
	if (y[1] >= 0)
	{
		x[0] = x[1] + (y[1] >> 3);
		y[0] = y[1] - (x[1] >> 3);
		z = z + Theta_3;
	}
	else
	{
		x[0] = x[1] - (y[1] >> 3);
		y[0] = y[1] + (x[1] >> 3);
		z = z - Theta_3;
	}
	if (y[0] >= 0)
	{
		x[1] = x[0] + (y[0] >> 4);
		y[1] = y[0] - (x[0] >> 4);
		z = z + Theta_4;
	}
	else
	{
		x[1] = x[0] - (y[0] >> 4);
		y[1] = y[0] + (x[0] >> 4);
		z = z - Theta_4;
	}
	if (y[1] >= 0)
	{
		x[0] = x[1] + (y[1] >> 5);
		y[0] = y[1] - (x[1] >> 5);
		z = z + Theta_5;
	}
	else
	{
		x[0] = x[1] - (y[1] >> 5);
		y[0] = y[1] + (x[1] >> 5);
		z = z - Theta_5;
	}
	if (y[0] >= 0)
	{
		x[1] = x[0] + (y[0] >> 6);
		y[1] = y[0] - (x[0] >> 6);
		z = z + Theta_6;
	}
	else
	{
		x[1] = x[0] - (y[0] >> 6);
		y[1] = y[0] + (x[0] >> 6);
		z = z - Theta_6;
	}
	if (y[1] >= 0)
	{
		x[0] = x[1] + (y[1] >> 7);
		y[0] = y[1] - (x[1] >> 7);
		z = z + Theta_7;
	}
	else
	{
		x[0] = x[1] - (y[1] >> 7);
		y[0] = y[1] + (x[1] >> 7);
		z = z - Theta_7;
	}
	if (y[0] >= 0)
	{
		x[1] = x[0] + (y[0] >> 8);
		y[1] = y[0] - (x[0] >> 8);
		z = z + Theta_8;
	}
	else
	{
		x[1] = x[0] - (y[0] >> 8);
		y[1] = y[0] + (x[0] >> 8);
		z = z - Theta_8;
	}
	if (y[1] >= 0)
	{
		x[0] = x[1] + (y[1] >> 9);
		y[0] = y[1] - (x[1] >> 9);
		z = z + Theta_9;
	}
	else
	{
		x[0] = x[1] - (y[1] >> 9);
		y[0] = y[1] + (x[1] >> 9);
		z = z - Theta_9;
	}
	if (y[0] >= 0)
	{
		x[1] = x[0] + (y[0] >> 10);
		y[1] = y[0] - (x[0] >> 10);
		z = z + Theta_10;
	}
	else
	{
		x[1] = x[0] - (y[0] >> 10);
		y[1] = y[0] + (x[0] >> 10);
		z = z - Theta_10;
	}
	if (y[1] >= 0)
	{
		x[0] = x[1] + (y[1] >> 11);
		y[0] = y[1] - (x[1] >> 11);
		z = z + Theta_11;
	}
	else
	{
		x[0] = x[1] - (y[1] >> 11);
		y[0] = y[1] + (x[1] >> 11);
		z = z - Theta_11;
	}
	param_z = z;
	if (sita_di == 0)
	{
	}
	else if (sita_di == 1)
	{
		param_z = Theta_init - param_z;
	}
	else if (sita_di == 2)
	{
		param_z = Theta_init + param_z;
	}
	else if (sita_di == 3)
	{
		param_z = Theta_180D - param_z;
	}
	else if (sita_di == 4)
	{
		param_z = -Theta_180D + param_z;
	}
	else if (sita_di == 5)
	{
		param_z = -Theta_init - param_z;
	}
	else if (sita_di == 6)
	{
		param_z = -Theta_init + param_z;
	}
	else if (sita_di == 7)
	{
		param_z = -param_z;
	}
	return param_z;
}
//============================================================================//
//==                          TMR3081_CalcAngle                             ==//
//============================================================================//
//==函数说明: 反正切计算TMR3081输入的SIN和COS信号对应的角度                 ==//
//==入口参数: y_in               输入的COS信号                              ==//
//==          x_in               输入的SIN信号                              ==//
//==          输入ADC的采样值需要是差分后信号，中值为0，有正有负            ==//
//==返回值:   输出的14位角度码字0~16384                                     ==//
//============================================================================//
int32_t TMR3081_CalcAngle(int16_t y, int16_t x)
{
	int32_t angel_out = 0;
	
	angel_out = GetAtan2(y, x)+8192;
	
	return angel_out;
}

//====================配置参数====================
#define TICK_MS             30U                 //定时器周期ms
#define ADC_RAW_MAX         16384U
#define ANGLE_DEG_FULL      360L
#define ADC_CHANNEL_NUM     4U

#define Q14_SCALE           1L//16384L
#define Q14_HALF_ANGLE      (180L * Q14_SCALE)  //180° Q14
#define Q14_FULL_ANGLE      (ANGLE_DEG_FULL * Q14_SCALE) //360° Q14

//滑动滤波窗口大小，越大越平滑，滞后越大
#define ADC_WIN_SIZE        4U
#define ANG_WIN_SIZE        3U

//异常跳变阈值 Q14，超过该增量判定毛刺丢弃
#define ABNORMAL_DELTA_Q14  (200L * Q14_SCALE)

//角速度：delta(角度Q14) * 1000 / TICK_MS  → °/s Q14
#define ANG_VEL_MUL         1000L
//================================================

/**
 * @brief 定点滑动平均结构体
 */
typedef struct
{
    int32_t buf[ADC_WIN_SIZE];
    uint8_t idx;
    int32_t sum;
    uint8_t cnt;
}SlideAvg_t;

/**
 * @brief 角度模块句柄，全部定点Q14
 */
typedef struct
{
    //ADC
    INT32_T adc_raw[ADC_CHANNEL_NUM];
    SlideAvg_t adc_slide[ADC_CHANNEL_NUM];

    int32_t angle_mod_q14;         //单圈角度 Q14 [0 ~ 360*Q14_SCALE)
    int32_t angle_cont_q14;        //解卷绕连续角度 Q14，支持多圈正负
    int32_t angle_cont_prev_q14;   //上一拍连续角度 Q14
    int32_t angle_offset_q14;      //复位点模角偏移 Q14：对外读数 = filt - offset，即"相对复位点的位移"

    SlideAvg_t ang_slide;          //角度滑动滤波
    int32_t angle_filt_q14;        //滤波后连续角度 Q14
    int32_t angle_filt_last_q14;   //上一拍滤波后连续角度，用于计算角速度(必须随reset一起清零)

    int32_t ang_vel_raw_q14;       //原始角速度 Q14 °/s
    int32_t ang_vel_filt_q14;      //滤波后角速度 Q14 °/s
    SlideAvg_t vel_slide;          //角速度滑动滤波

    int32_t current;
    int32_t current_filt;
    SlideAvg_t current_slide;

    uint8_t init_flag;
}AngleHandle_t;

static AngleHandle_t g_angle_handle;

/**
 * @brief 滑动平均初始化
 */
static void slide_avg_init(SlideAvg_t *s)
{
    memset(s, 0, sizeof(SlideAvg_t));
}

/**
 * @brief 滑动平均输入新样本，返回滤波输出
 * @param s 句柄
 * @param in 新输入定点值
 * @param win_size 窗口长度
 * @return 滑动平均结果
 */
static int32_t slide_avg_update(SlideAvg_t *s, int32_t in, uint8_t win_size)
{
    if(win_size == 0U)
    {
        return in;
    }
    //减去旧样本
    s->sum -= s->buf[s->idx];
    //写入新样本
    s->buf[s->idx] = in;
    s->sum += in;

    s->idx++;
    if(s->idx >= win_size)
    {
        s->idx = 0U;
    }
    if(s->cnt < win_size)
    {
        s->cnt++;
    }
    return s->sum / (int32_t)s->cnt;
}

/**
 * @brief 定点取模：输入Q14连续角度，输出单圈 0 ~ Q14_FULL_ANGLE
 * 替代fmod，纯整数，无math库
 */
static int32_t angle_mod_360_q14(int32_t x_q14)
{
    int32_t val = x_q14;
    while(val >= Q14_FULL_ANGLE)
    {
        val -= Q14_FULL_ANGLE;
    }
    while(val < 0)
    {
        val += Q14_FULL_ANGLE;
    }
    return val;
}

/**
 * @brief ADC原始值(0?16384)转单圈角度Q14(0~360°)
 * formula：angle_q14 = adc_raw * 360 * Q14_SCALE / 16384
 */
static int32_t adc_to_mod_q14(INT32_T adc_raw)
{
    int64_t temp = (int64_t)adc_raw * ANGLE_DEG_FULL * Q14_SCALE;
    temp = temp / ADC_RAW_MAX;
    int32_t ret = (int32_t)temp;
    if(ret >= Q14_FULL_ANGLE)
    {
        ret = 0;
    }
    return ret;
}

/**
 * @brief 角度解卷绕，全部定点Q14
 */
static void angle_unwrap_process_q14(AngleHandle_t *h, int32_t mod_angle_q14)
{
    int32_t prev_mod_q14 = angle_mod_360_q14(h->angle_cont_prev_q14);
    int32_t delta_q14 = mod_angle_q14 - prev_mod_q14;

    //跨圈判断，阈值 ±180° Q14
    if(delta_q14 >= Q14_HALF_ANGLE)
    {
        delta_q14 -= Q14_FULL_ANGLE;
    }
    else if(delta_q14 <= -Q14_HALF_ANGLE)
    {
        delta_q14 += Q14_FULL_ANGLE;
    }

    //异常跳变保护
    if((delta_q14 > ABNORMAL_DELTA_Q14) || (delta_q14 < -ABNORMAL_DELTA_Q14))
    {
        delta_q14 = 0;
    }

    h->angle_cont_q14 = h->angle_cont_prev_q14 + delta_q14;
}

/**
 * @brief 模块初始化
 */
void angle_module_init(AngleHandle_t *h)
{
    if(NULL == h)
    {
        return;
    }
    memset(h, 0, sizeof(AngleHandle_t));
    h->init_flag = 1U;

    for(uint8_t i = 0U; i < ADC_CHANNEL_NUM; i++)
    {
        slide_avg_init(&h->adc_slide[i]);
    }
    slide_avg_init(&h->ang_slide);
    slide_avg_init(&h->vel_slide);
    slide_avg_init(&h->current_slide);
}

/**
 * @brief 50ms软件定时器任务
 */
int32_t timer_50ms_angle_task(INT32_T *result)
{
    AngleHandle_t *h = &g_angle_handle;
	INT16_T result_X,result_Y;
    INT32_T angle;
    if(h->init_flag == 0U)
    {
        angle_module_init(h);
		//1.读取4路ADC原始值，替换硬件接口
		for(uint8_t ch = 0U; ch < ADC_CHANNEL_NUM; ch++)
		{
			h->adc_raw[ch] = result[ch];
		}
		result_X = h->adc_raw[0] - h->adc_raw[1];
		result_Y = h->adc_raw[2] - h->adc_raw[3];
		TDD_VBAT_LOGE("ch[%d][%d][%d][%d]",h->adc_raw[0],h->adc_raw[1],h->adc_raw[2],h->adc_raw[3]);
		//TDD_VBAT_LOGE("ch[%d][%d][%d][%d] resultX:[%d] resultY:[%d]",adc_filt_q14[0],adc_filt_q14[1],adc_filt_q14[2],adc_filt_q14[3],result_X,result_Y);
			extern int32_t TMR3081_CalcAngle(int16_t y, int16_t x);
		angle = TMR3081_CalcAngle(result_X*8,result_Y*8);
		//TDD_VBAT_LOGE("angle[%d][%d]",angle,(int32_t)(angle*0.022f));



		//4.ADC转单圈角度Q14
		h->angle_mod_q14 = adc_to_mod_q14(angle);
		//TDD_VBAT_LOGE("angle_mod_q14[%d]",h->angle_mod_q14);
		//复位(angle_reset_continuous)后第一拍：
		//内部连续角度锚到当前模角 mod_0(保持 unwrap 基准正确)，
		//对外读数 = filt - offset，offset = mod_0，于是对外从 0 起算。
		//这样 angle_open/angle_close 是"相对各自复位点的位移"，不再叠加
		//~280° 的模角偏移，本来对称的 ±D 不会被拆成不对称的两个值。
		h->angle_offset_q14 = h->angle_mod_q14;
		h->angle_cont_q14 = h->angle_mod_q14;
		h->angle_cont_prev_q14 = h->angle_mod_q14;
		//第一拍不参与角速度计算，否则下一拍会相对0算出巨大的假速度尖峰
		h->angle_filt_q14 = h->angle_mod_q14;
		h->angle_filt_last_q14 = h->angle_mod_q14;
        return 0;
    }

    //1.读取4路ADC原始值，替换硬件接口
    for(uint8_t ch = 0U; ch < ADC_CHANNEL_NUM; ch++)
    {
        h->adc_raw[ch] = result[ch];
    }

    //2.ADC每路滑动平均滤波
//    int32_t adc_filt_q14[ADC_CHANNEL_NUM];
//    for(uint8_t ch = 0U; ch < ADC_CHANNEL_NUM; ch++)
//    {
//        //adc_raw是uint16，直接作为定点输入
//        adc_filt_q14[ch] = slide_avg_update(&h->adc_slide[ch], (int32_t)h->adc_raw[ch], ADC_WIN_SIZE);
//    }
	extern volatile BOOL_T g_pcba_motor_sampling_current;
	if(tdd_motor_get_speed() || g_pcba_motor_sampling_current){
		h->current = result[4];
    	h->current_filt = result[4];//slide_avg_update(&h->current_slide, h->current, ANG_WIN_SIZE);
	}


    result_X = h->adc_raw[0] - h->adc_raw[1];
    result_Y = h->adc_raw[2] - h->adc_raw[3];
		//TDD_VBAT_LOGE("ch[%d][%d][%d][%d]",h->adc_raw[0],h->adc_raw[1],h->adc_raw[2],h->adc_raw[3]);

    // 空闲态快速路径(省CPU时间，降低100ms轮询的平均功耗)：
    // 只在ADC差分(SIN/COS)变化超过阈值时才做atan2+unwrap+滤波。
    // 空闲时角度稳定，差分几乎不变，直接沿用上一拍的filt值返回，
    // 跳过TMR3081_CalcAngle(atan2查表)和3个slide_avg_update。
    // 阈值10：ADC原始值0~16384，SIN/COS差分≈±4000，10对应~0.5°，
    // 大于手动检测的角度门槛才判活动，避免噪声触发计算。
    static const int32_t IDLE_DELTA_THRESH_Q15 = 10;
    static int16_t s_last_result_X = 0, s_last_result_Y = 0;
    int32_t delta_X = (int32_t)result_X - (int32_t)s_last_result_X;
    int32_t delta_Y = (int32_t)result_Y - (int32_t)s_last_result_Y;
    if (delta_X < 0) delta_X = -delta_X;
    if (delta_Y < 0) delta_Y = -delta_Y;
    if ((delta_X < IDLE_DELTA_THRESH_Q15) && (delta_Y < IDLE_DELTA_THRESH_Q15)) {
        // 空闲：角度未变，直接返回上次的filt-offset，不更新任何状态
        return h->angle_filt_q14 - h->angle_offset_q14;
    }
    s_last_result_X = result_X;
    s_last_result_Y = result_Y;

		extern int32_t TMR3081_CalcAngle(int16_t y, int16_t x);
    angle = TMR3081_CalcAngle(result_X*8,result_Y*8);
    //TDD_VBAT_LOGE("angle[%d][%d]",angle,(int32_t)(angle*0.022f));



    //4.ADC转单圈角度Q14
    h->angle_mod_q14 = adc_to_mod_q14(angle);
    //TDD_VBAT_LOGE("angle_mod_q14[%d]",h->angle_mod_q14);
    //保存上一拍连续角度
    h->angle_cont_prev_q14 = h->angle_cont_q14;

    //6.解卷绕得到连续多圈角度(Q14)
    angle_unwrap_process_q14(h, h->angle_mod_q14);
     //TDD_VBAT_LOGE("angle_cont_q14[%d]",h->angle_cont_q14);


    //3.连续角度滑动滤波（禁止对环形0?360滤波）
    h->angle_filt_q14 = slide_avg_update(&h->ang_slide, h->angle_cont_q14, ANG_WIN_SIZE);
    //TDD_VBAT_LOGE("angle_filt_q14[%d]",h->angle_filt_q14);

    //5.计算角速度：单位是"度/采样周期"(不是°/s)，上层阈值按拍计算
    //int32_t delta_ang_q14 = h->angle_filt_q14 - h->angle_filt_last_q14;
    //int64_t vel_temp = (int64_t)delta_ang_q14;
	//h->angle_filt_last_q14 = h->angle_filt_q14;
    //h->ang_vel_raw_q14 = (int32_t)vel_temp;
    // TDD_VBAT_LOGE("current[%d]",h->current);
    //TDD_VBAT_LOGE("current_filt[%d]",h->current_filt);


    //角速度滑动滤波
    //h->ang_vel_filt_q14 = slide_avg_update(&h->vel_slide, h->ang_vel_raw_q14, ANG_WIN_SIZE);
    //对外输出"相对复位点的位移"：filt(模角连续值) - offset(复位点模角)。
    //内部 filt/cont 始终保持模角连续，unwrap 基准不受复位点影响。
    return h->angle_filt_q14 - h->angle_offset_q14;
}
int32_t get_ang_vel_flit(void)
{
    return g_angle_handle.ang_vel_filt_q14;
}
int32_t get_motor_current_flit(void)
{
    return g_angle_handle.current_filt;
}
/**
 * @brief 记录当前4路ADC原始值快照(休眠前调用)
 * @param out 输出快照，长度 ADC_CHANNEL_NUM
 */
void angle_raw_snapshot(int32_t *out)
{
    AngleHandle_t *h = &g_angle_handle;

    if(out == NULL)
    {
        return;
    }

    for(uint8_t i = 0U; i < ADC_CHANNEL_NUM; i++)
    {
        out[i] = h->adc_raw[i];
    }
}

/**
 * @brief 当前4路ADC与参考快照的绝对变化总量(各路差值的绝对值之和)
 * @param ref 参考快照
 * @retval 变化总量，单位 LSB。仅 1~2 个 LSB 属于重新采样的量化噪声
 */
int32_t angle_raw_abs_diff_sum(const int32_t *ref)
{
    AngleHandle_t *h = &g_angle_handle;
    int32_t sum = 0;
    int32_t diff;

    if(ref == NULL)
    {
        return 0;
    }

    for(uint8_t i = 0U; i < ADC_CHANNEL_NUM; i++)
    {
        diff = h->adc_raw[i] - ref[i];
        sum += (diff < 0) ? -diff : diff;
    }

    return sum;
}

/**
 * @brief 打印最近一次角度采样的原始ADC与解算结果，用于对比休眠前后的差异
 * @param tag 标识(如 sleep-before / sleep-after)
 */
void angle_dump_raw(const char *tag)
{
    AngleHandle_t *h = &g_angle_handle;

    TDD_VBAT_LOGE("%s raw[%d][%d][%d][%d] cont_q14[%d] mod_q14[%d] init[%d]",
                  (tag != NULL) ? tag : "angle",
                  h->adc_raw[0], h->adc_raw[1], h->adc_raw[2], h->adc_raw[3],
                  h->angle_cont_q14, h->angle_mod_q14, h->init_flag);
}
/**
 * @brief 获取业务数据(全部Q14定点)
 * @param out_mod_q14 输出单圈角度Q14 [0 ~ 360*Q14_SCALE]
 * @param out_cont_q14 输出滤波后连续角度Q14
 * @param out_vel_q14 输出滤波后角速度Q14，单位°/s
 */
void angle_get_business_data(int32_t *out_mod_q14, int32_t *out_cont_q14, int32_t *out_vel_q14)
{
    AngleHandle_t *h = &g_angle_handle;
    if(out_mod_q14 != NULL)
    {
        *out_mod_q14 = angle_mod_360_q14(h->angle_filt_q14);
    }
    if(out_cont_q14 != NULL)
    {
        *out_cont_q14 = h->angle_filt_q14;
    }
    if(out_vel_q14 != NULL)
    {
        *out_vel_q14 = h->ang_vel_filt_q14;
    }
}

/**
 * @brief 重置连续角度累计
 */
void angle_reset_continuous(void)
{
    AngleHandle_t *h = &g_angle_handle;
    h->angle_cont_q14 = 0;
    h->angle_cont_prev_q14 = 0;
    h->angle_offset_q14 = 0;        //!< 复位偏移：下一拍 init 分支会按当前模角重设
    slide_avg_init(&h->ang_slide);
    slide_avg_init(&h->vel_slide);
    slide_avg_init(&h->current_slide);
    h->angle_filt_q14 = 0;
    h->angle_filt_last_q14 = 0;   //!< 不清零会在下一拍算出一个巨大的假角速度尖峰
    h->ang_vel_raw_q14 = 0;
    h->ang_vel_filt_q14 = 0;
	h->init_flag = 0;
}

/*
==== 使用说明 ====
初始化：angle_module_init(&g_angle_handle);
50ms定时器调用：timer_50ms_angle_task();

读取：
int32_t mod_q14, cont_q14, w_q14;
angle_get_business_data(&mod_q14, &cont_q14, &w_q14);

定点转实际物理值：
float deg_mod = (float)mod_q14 / Q14_SCALE;
float deg_cont = (float)cont_q14 / Q14_SCALE;
float deg_per_s = (float)w_q14 / Q14_SCALE;

总圈数： float turns = (float)cont_q14 / (Q14_FULL_ANGLE);

调参：
ADC_WIN_SIZE    ADC滑动窗口，8?16；越大越平滑，滞后增加
ANG_WIN_SIZE    角度滑动窗口，4?10；
异常保护：ABNORMAL_DELTA_Q14

注意：
1、全部int32，乘法中间必须用int64防止溢出；
2、无任何float/math.h库调用，M0/M0+无FPU直接跑；
3、滑动滤波窗口填满前输出会逐步收敛；
4、HAL_ADC_GetValue(ch)替换成你平台读ADC的函数。
*/

