/**
 * @file tbl_lock_operate_lock.c
 * @brief This is tbl_lock_operate_lock file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_include.h"
#include "stdlib.h"
#if (!configLOCK_SPLIT_FORM_LOCK && !DEV_ROLE_AS_FITTING)
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define MOTOR_PAUSE_PERIOD              ( 400 )

#define MOTOR_TIMER_ID_ROTATE_PERIOD    ( 0 )
#define MOTOR_TIMER_ID_AUTO_REVERSE     ( 1 )
#define MOTOR_TIMER_ID_PAUSE_PERIOD     ( 2 )

#if (MOTOR_SUPPORT_JAMMED_DETECT)
#define MEASURE_CURRENT_TIMER_USED_NUMS ( 1 )
#define MOTOR_TIMER_ID_MEASURE_CURRENT  ( 2 + MEASURE_CURRENT_TIMER_USED_NUMS )
#else
#define MEASURE_CURRENT_TIMER_USED_NUMS ( 0 )
#endif
#define MEASURE_MAG_ANGLE_TIMER_USED_NUMS ( MEASURE_CURRENT_TIMER_USED_NUMS + 1 )
#define MOTOR_TIMER_ID_MEASURE_MAG_ANGLE  ( 3+MEASURE_CURRENT_TIMER_USED_NUMS )

#define MOTOR_TIMER_NUMS                ( 3 + MEASURE_CURRENT_TIMER_USED_NUMS + MEASURE_MAG_ANGLE_TIMER_USED_NUMS)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
motor_driving_paras_type moto_drv_paras;
#if (LATCH_TYPE_DEADBOLT)
STATIC BOOL_T open_pause_stu = FALSE;
#endif
STATIC BOOL_T motor_switch_speed = MOTOR_ROTATE_SPEED;

#if (MOTOR_SUPPORT_JAMMED_DETECT)
measure_current_callback_t measure_current_cb = {
    .period  = 50,
    .handler = NULL,
};
#endif
measure_mag_angle_callback_t measure_mag_angle_cb = {
    .period  = 50,//这里可能用到20ms
    .handler = NULL,
};
STATIC VOID_T motor_timer_callback_rotate_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T motor_timer_callback_auto_reverse_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T motor_timer_callback_pause_period_timeout(TIMER_ID timer_id, VOID_T *arg);
#if (MOTOR_SUPPORT_JAMMED_DETECT)
STATIC VOID_T motor_timer_callback_measure_current_timeout(TIMER_ID timer_id, VOID_T *arg);
#endif
STATIC VOID_T motor_timer_callback_measure_mag_angle_timeout(TIMER_ID timer_id, VOID_T *arg);
VOID_T *xMotorTimerHandle[MOTOR_TIMER_NUMS] = {NULL};
STATIC xTimeParas xMotorTimer[MOTOR_TIMER_NUMS] = {
    {(2000),       TAL_TIMER_ONCE,         0,         motor_timer_callback_rotate_timeout},
    {(60000),      TAL_TIMER_ONCE,         1,         motor_timer_callback_auto_reverse_timeout},
    {(2000),       TAL_TIMER_ONCE,         2,         motor_timer_callback_pause_period_timeout},
#if (MOTOR_SUPPORT_JAMMED_DETECT)
    {(100),        TAL_TIMER_CYCLE,        MOTOR_TIMER_ID_MEASURE_CURRENT,         motor_timer_callback_measure_current_timeout},
#endif
    //在这里增加角度监测定时器
    {(100),        TAL_TIMER_CYCLE,        MOTOR_TIMER_ID_MEASURE_MAG_ANGLE,         motor_timer_callback_measure_mag_angle_timeout},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (LATCH_TYPE_DEADBOLT)
OPERATE_RET tbl_dbs_send_msg_to_application(dbs_msg_t *msg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_DBS;
    memcpy(&event.dbs_msg, msg, SIZEOF(dbs_msg_t));
    return tuya_smartlock_event_send(&event);
}

TUYA_WEAK_ATTRIBUTE VOID_T tbl_lock_deadbolt_sensor_event_handler(smartlock_evt_param_t *event)
{
    UINT8_T sensor_stu;
    UINT32_T sensor_no = event->dbs_msg.pin_no;

    sensor_stu = tdl_motor_ops.get_sensor_state(sensor_no);
    app_lock_log_info("dbs msg: %d, state: %d", sensor_no, sensor_stu);
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_pwrup_check_state(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tbl_lock_deadbolt_is_allowed_open_lock(VOID_T)
{
    return TRUE;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tbl_lock_deadbolt_is_allowed_close_lock(VOID_T)
{
    return TRUE;
}

TUYA_WEAK_ATTRIBUTE EUNM_LOCK_STATE tbl_lock_deadbolt_get_lock_state(VOID_T)
{
    return LOCK_CLOSED;
}

TUYA_WEAK_ATTRIBUTE ENUM_DOOR_STU tbl_lock_deadbolt_get_door_state(VOID_T)
{
    return DOOR_STU_UNKNOW;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_electronic_ctrl_custom_func(BOOL_T on_off)
{
    // For example, enable photoelectric switch power supply for detect.
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_normal_jammed_handler(BOOL_T is_open_jammed)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_self_calibrate_direct(BOOL_T on_off, \
                        UINT8_T rotate_direct, UINT32_T rotate_timeout)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tbl_lock_deadbolt_get_self_calibrate_state(VOID_T)
{
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_self_calibrate_jammed_handler(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_self_calibrate_timeout_handler(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tbl_lock_deadbolt_is_need_manual_latchup(VOID_T)
{
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE VOID_T tbl_lock_deadbolt_manual_latchup(VOID_T)
{

}

TUYA_WEAK_ATTRIBUTE VOID_T tbl_lock_deadbolt_manual_operate_handler(ENUM_MANUAL_OPERATE_LOCK_MODE action)
{

}

#endif
VOID_T motor_rotate_measure_mag_angle_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_MEASURE_MAG_ANGLE;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_CYCLE);
}

OPERATE_RET tbl_lock_operate_lock_create_related_timer(VOID_T)
{
    for (INT32_T id=0; id<MOTOR_TIMER_NUMS; id++) {
        tal_sw_timer_create(xMotorTimer[id].cb, NULL, &xMotorTimerHandle[id]);

        if (xMotorTimerHandle[id] == NULL) {
            tbl_lock_log_info("create common timer failed, timer id->[%d]\n", id);
            return OPRT_COM_ERROR;
        }
    }
    motor_rotate_measure_mag_angle_timer_reset(measure_mag_angle_cb.period);
    return OPRT_OK;
}

STATIC VOID_T motor_rotate_stop_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_ROTATE_PERIOD;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_ONCE);
}

STATIC VOID_T motor_rotate_stop_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_ROTATE_PERIOD;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

STATIC VOID_T motor_auto_reverse_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_AUTO_REVERSE;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_ONCE);
}

STATIC VOID_T motor_auto_reverse_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_AUTO_REVERSE;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

STATIC VOID_T lock_motor_pause_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_PAUSE_PERIOD;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_ONCE);
}

#if 0

STATIC VOID_T lock_motor_pause_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_PAUSE_PERIOD;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

#endif

OPERATE_RET tbl_lock_motor_measure_mag_angle_func_register(measure_mag_angle_callback_t *cb)
{
    if (cb != NULL) {
        measure_mag_angle_cb.period = (cb->period < 20) ? 20 : cb->period;//最低20ms不能再少
        measure_mag_angle_cb.handler = cb->handler;
    }
    return OPRT_OK;
}



STATIC VOID_T motor_rotate_measure_mag_angle_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_MEASURE_MAG_ANGLE;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

OPERATE_RET tbl_lock_local_cal_motor_direction(VOID_T)
{
    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
    event.sub_evt = MOTOR_SUB_EVT_MOTOR_CAL;
    tuya_smartlock_event_send(&event);
    return OPRT_OK;
}
OPERATE_RET tbl_lock_motor_pause_immediately(UINT32_T duration)
{
    tbl_lock_brake_lock_immediately();

    lock_motor_pause_timer_reset(duration);
    tbl_lock_log_info("motor lock_motor_pause=%d", duration);
		return OPRT_OK;
}
#define CERRENT_SET 60//堵转电流
// 电机开关锁到位判定参数
// 策略：开锁必须靠堵转保证到位(顶到机械末端)；关锁按"学习到的关锁行程"提前停。
// 关锁目标 = 标定值与手动关锁实测值融合学习：
//   1) 标定值 angle_close 是"顶到末端后的堵转行程"，约为手动实际行程的 N 倍(本机实测约2)；
//   2) 初值用 标定值/堵转系数 折算，之后每识别到一次手动关锁用 EMA 修正。
// 兼容性：不同锁体手拧行程不同(90°/540°/900°)，传感器行程随之变化(约360°/2160°/3600°)，
// 所以下面所有判据都按标定行程的比例计算，不再用固定角度。
#define MOTOR_ANGLE_REACH_MIN_TRAVEL    (30)    //!< 至少走过的角度，避免起步即判到位
#define MOTOR_ANGLE_REACH_MIN_TARGET    (60)    //!< 标定行程小于该值视为未标定(0/-1等占位值)
#define MOTOR_CLOSE_ANGLE_TOL_DIV       (6)     //!< 关锁到位容差 = 目标行程/6
#define MOTOR_CLOSE_ANGLE_TOL_MIN       (40)    //!< 关锁容差下限
#define MOTOR_CLOSE_STALL_RATIO         (2)     //!< 标定堵转行程/手动实际行程，本机实测约2
#define MOTOR_CLOSE_LEARN_WEIGHT_SHIFT  (2)     //!< EMA系数：新值权重 1/4
#define MOTOR_STROKE_MAX                (4200)  //!< 行程上限(兼容手拧900度锁体，传感器约3600度)
#define MOTOR_CLOSE_ANGLE_MIN           (120)   //!< 学习值下限
// 标定判据：只要"堵转前确实转动了"就算成功，具体行程由锁体决定
#define MOTOR_CAL_MIN_TRAVEL            (120)
#define MOTOR_CAL_NEAR_TRAVEL           (150)   //!< 标定时"已接近开锁位置"的容差下限


// 手动开关锁检测参数（空闲轮询 + 动作期间快采样）
// 采样周期的上限由"解卷绕"决定：drv_angle 只能识别单拍 <180° 的转动，超过就会卷到
// 反方向，表现为"角度不连续/行程来回跳"。手拧 900° 锁体传感器约 3600°，快速拧时
// 传感器转速可达 4000°/s 以上，所以动作期间必须 20ms 采样。
// 关键：空闲轮询周期直接决定静态功耗——每触发一次都会唤醒 CPU 并走一遍
// exit_sleep(灯光/蜂鸣器/看门狗/ADC 重新初始化)，周期越短静态电流越高。
// 这里沿用改造前的 1000ms，一旦发现位移立刻切 50ms 确认、20ms 累积。
#define MANUAL_ANGLE_IDLE_PERIOD_MS     (500)   //!< 空闲轮询周期(与500ms广播对齐，避免额外唤醒)
// 排查开关：置 0 时空闲期完全停掉角度采样，用于确认"不休眠"是否由本定时器引起。
// 置 0 后休眠中手动开关锁将无法被识别(仅用于对比功耗)。
#define MANUAL_ANGLE_DETECT_IDLE        (1)
#define MANUAL_ANGLE_CONFIRM_PERIOD_MS  (50)    //!< 发现候选位移后的确认采样周期
#define MANUAL_ANGLE_RUN_PERIOD_MS      (20)    //!< 确认动作后的采样周期
#define MANUAL_ANGLE_START_DELTA        (5)     //!< 单拍位移超过该值判为起转候选(度)
#define MANUAL_ANGLE_CONFIRM_TRAVEL     (20)    //!< 候选期间累计同向位移达到该值才确认真的在拧(度)
#define MANUAL_ANGLE_STOP_CNT           (40)    //!< 连续静止拍数(40*20ms=800ms)判定动作结束
#define MANUAL_ANGLE_RUN_MAX_CNT        (250)   //!< 单次动作最长采样拍数(250*20ms=5s)，强制结算
#define MANUAL_ANGLE_RESUME_TTL         (3)     //!< 结算后继续累积的宽限拍数(3*500ms=1.5s)
#define MANUAL_ANGLE_RESUME_DELTA       (20)    //!< 续累积所需的最小位移，比首次起转更严，滤掉静止跳变
#define MANUAL_ANGLE_SETTLE_TRAVEL_MIN  (120)   //!< 未标定时认可一次开关锁的最小峰值行程
#define MANUAL_ANGLE_COOLDOWN_CNT       (3)     //!< 结算后的冷却拍数(约300ms，允许快速来回开关)

STATIC BOOL_T  s_manual_active   = FALSE;
STATIC INT32_T s_manual_travel   = 0;
STATIC INT32_T s_manual_peak     = 0;   //!< 本次动作的最大行程(带符号)，旋钮回弹/回位后用峰值判断
STATIC INT32_T s_manual_last_angle = 0;
STATIC UINT8_T s_manual_stop_cnt = 0;
STATIC UINT8_T s_manual_cooldown = 0;
STATIC INT32_T s_manual_stroke_learn = 0;   //!< 手动实测最大行程，用于自适应认可阈值
STATIC INT32_T s_manual_resume_peak = 0;    //!< 停顿后续累积的基准行程(带符号)
STATIC UINT8_T s_manual_resume_ttl  = 0;    //!< 续累积剩余宽限拍数
STATIC UINT16_T s_manual_run_cnt    = 0;    //!< 本次动作已采样拍数(强制结算用)
STATIC int8_t   s_manual_cand_dir   = 0;    //!< 起转候选方向(+1/-1)
STATIC INT32_T  s_manual_cand_travel = 0;   //!< 候选期间的累计同向位移
uint8_t cal_motor_step = 0;
static uint8_t cal_motor_retry = 0;
extern int32_t get_motor_current_flit(void);
extern int32_t get_ang_vel_flit(void);
extern void angle_reset_continuous(void);

// 手动操作认可阈值：以"手动实测最大行程"的 1/3 为准(下限 120)。
// 不能用标定行程来折算——实测同一台锁：标定值 4194，而手动一次只有约 300，
// 两者比例随机械结构差异极大(90°锁体标定769/手动390，900°锁体标定4194/手动300)。
STATIC INT32_T motor_manual_accept_travel(VOID_T)
{
    INT32_T accept = 0;

    if (s_manual_stroke_learn > 0) {
        // 取 1/3 而不是 1/2：休眠中被拧时，起手那部分行程可能因采样稀疏而丢失，
        // 阈值过高会出现"醒着能识别、休眠后转同样角度却不够阈值"
        accept = s_manual_stroke_learn / 3;
    }

    return (accept < MANUAL_ANGLE_SETTLE_TRAVEL_MIN) ? MANUAL_ANGLE_SETTLE_TRAVEL_MIN : accept;
}

// 标定时判断"是否已回到开锁位置"的容差，按开锁行程缩放(兼容不同锁体行程)
STATIC INT32_T motor_cal_near_travel(VOID_T)
{
    INT32_T tol = abs(moto_drv_paras.angle_open) / 6;

    return (tol < MOTOR_CAL_NEAR_TRAVEL) ? MOTOR_CAL_NEAR_TRAVEL : tol;
}

// 关锁最小行程：不同锁体手拧行程不同(90°/540°/900°)，传感器按 4:1 跟随，
// 对应 1 圈/6 圈/10 圈(360°/2160°/3600°)。关锁行程低于该值就会停在半程、锁关不到位。
#define MOTOR_BODY_90_TRAVEL            (360)
#define MOTOR_BODY_540_TRAVEL           (2160)
#define MOTOR_BODY_900_TRAVEL           (3600)
// 按标定行程推断锁体类型：标定值含堵转超程，实测 90°锁体≈800、900°锁体≈4200
#define MOTOR_BODY_CLASS_1_LIMIT        (1500)  //!< 低于该值按 90°锁体
#define MOTOR_BODY_CLASS_2_LIMIT        (3000)  //!< 低于该值按 540°锁体，否则 900°锁体

// 取本机锁体的关锁最小行程(按标定值所在区间推断)
STATIC INT32_T motor_body_min_travel(VOID_T)
{
    INT32_T open_ang  = abs(moto_drv_paras.angle_open);
    INT32_T close_ang = abs(moto_drv_paras.angle_close);
    INT32_T cal = (open_ang > close_ang) ? open_ang : close_ang;

    if (cal <= 0) {
        return 0;   // 未标定，不做下限约束
    }

    if (cal < MOTOR_BODY_CLASS_1_LIMIT) {
        return MOTOR_BODY_90_TRAVEL;
    }

    if (cal < MOTOR_BODY_CLASS_2_LIMIT) {
        return MOTOR_BODY_540_TRAVEL;
    }

    return MOTOR_BODY_900_TRAVEL;
}

// 关锁目标学习值(度，绝对值)：0 表示还没初始化
STATIC INT32_T s_close_angle_learn = 0;

// 取关锁目标行程：未学习时先用标定值按堵转系数折算，之后由手动关锁持续修正。
// 任何情况下都不得低于本机锁体的最小行程(90°/540°/900° 分别为 360/2160/3600)。
STATIC INT32_T motor_close_angle_target(VOID_T)
{
    INT32_T cal = 0;
    INT32_T min_travel = motor_body_min_travel();

    if (s_close_angle_learn <= 0) {
        cal = abs(moto_drv_paras.angle_close);
        if (cal < MOTOR_ANGLE_REACH_MIN_TARGET) {
            return 0;
        }

        s_close_angle_learn = cal / MOTOR_CLOSE_STALL_RATIO;
        tbl_lock_log_info("close angle seed[%d] from cal[%d]", s_close_angle_learn, cal);
    }

    if (s_close_angle_learn < MOTOR_CLOSE_ANGLE_MIN) {
        s_close_angle_learn = MOTOR_CLOSE_ANGLE_MIN;
    }
    if (s_close_angle_learn > MOTOR_STROKE_MAX) {
        s_close_angle_learn = MOTOR_STROKE_MAX;
    }
    // 低于锁体最小行程会停在半程，锁关不到位
    if (s_close_angle_learn < min_travel) {
        s_close_angle_learn = min_travel;
    }

    return s_close_angle_learn;
}

// 用手动关锁的实测行程修正关锁目标：
// - 首次直接采用；
// - 明显小于当前学习值(不足1/3)时，先按"可能只是半程手动"忽略，连续3次才认定并重同步，
//   避免一次半程操作就把电机提前制动、锁关不到位；
// - 其余情况按 1/4 权重平滑。
STATIC UINT8_T s_close_small_cnt = 0;

STATIC VOID_T motor_close_angle_learn_update(INT32_T observed)
{
    if (observed < motor_manual_accept_travel()) {
        return;
    }
    if (observed > MOTOR_STROKE_MAX) {
        observed = MOTOR_STROKE_MAX;
    }

    if (s_close_angle_learn <= 0) {
        s_close_angle_learn = observed;
    } else if (observed * 3 < s_close_angle_learn) {
        s_close_small_cnt++;
        if (s_close_small_cnt < 3) {
            tbl_lock_log_info("close angle ignore small obs[%d] learn[%d]", observed, s_close_angle_learn);
            return;
        }
        s_close_small_cnt = 0;
        s_close_angle_learn = observed;
        tbl_lock_log_info("close angle resync small obs[%d]", observed);
    } else {
        s_close_small_cnt = 0;
        s_close_angle_learn = (s_close_angle_learn * ((1 << MOTOR_CLOSE_LEARN_WEIGHT_SHIFT) - 1) + observed) >> MOTOR_CLOSE_LEARN_WEIGHT_SHIFT;
    }

    if (s_close_angle_learn < MOTOR_CLOSE_ANGLE_MIN) {
        s_close_angle_learn = MOTOR_CLOSE_ANGLE_MIN;
    }
    // 手动样本可能只转了半程(尤其 540°/900° 锁体)，学习值不能低于锁体最小行程
    if (s_close_angle_learn < motor_body_min_travel()) {
        s_close_angle_learn = motor_body_min_travel();
    }
    tbl_lock_log_info("close angle learn[%d] obs[%d]", s_close_angle_learn, observed);
}

// 标定值变化后重新学习
STATIC VOID_T motor_close_angle_learn_reset(VOID_T)
{
    s_close_angle_learn = 0;
}

// 关锁到位判定：只按"行程"判断，方向完全由 APP 下发的方向决定(见 motor_rotate_start)，
// 校准只提供"走了多远"以及锁体类型(90°/540°/900°)。
// 未标定时返回 FALSE，交给时长/堵转兜底。开锁不走这里——开锁必须靠堵转顶到机械末端。
STATIC BOOL_T motor_close_angle_reached(INT32_T angle_cal)
{
    INT32_T target = 0;
    INT32_T tol = 0;

    if (abs(moto_drv_paras.angle_close) < MOTOR_ANGLE_REACH_MIN_TARGET) {
        return FALSE;
    }

    if (abs(angle_cal) < MOTOR_ANGLE_REACH_MIN_TRAVEL) {
        return FALSE;
    }

    target = motor_close_angle_target();
    if (target <= 0) {
        return FALSE;
    }

    // 容差随行程缩放：短行程锁体用小容差，长行程锁体(540°/900°)用大容差
    tol = target / MOTOR_CLOSE_ANGLE_TOL_DIV;
    if (tol < MOTOR_CLOSE_ANGLE_TOL_MIN) {
        tol = MOTOR_CLOSE_ANGLE_TOL_MIN;
    }

    if (moto_drv_paras.angle_close > 0) {
        return (angle_cal >= (target - tol));
    }

    return (angle_cal <= (-target + tol));
}

STATIC VOID_T motor_open_close_reach_handle(INT32_T angle_cal,INT16_T current)
{
    if(cal_motor_step != 0)return;
    static uint8_t lock_state = 0;
    static uint8_t lock_state_last = 0;
    if(tdl_motor_ops.get_speed())
    {
        // 电机动作期间不做手动检测，同时把手动状态复位，
        // 避免电机停下的瞬间被当成一次手动开关锁
        s_manual_active    = FALSE;
        s_manual_travel    = 0;
        s_manual_peak      = 0;
        s_manual_stop_cnt  = 0;
        s_manual_last_angle = angle_cal;
        s_manual_cooldown  = MANUAL_ANGLE_COOLDOWN_CNT;
        
        if(current > CERRENT_SET)
        {
            tbl_lock_jammed_protect_immediately(MOTOR_SUB_EVT_JAMMED_NORMAL);
            tbl_lock_log_info("test1[%d][%d]----------------------------------",tysl_app_mgt_data.lock_stu.bits1.open_lock_process,tysl_app_mgt_data.lock_stu.bits1.close_lock_process);
            angle_reset_continuous();
             if(tysl_app_mgt_data.lock_stu.bits1.open_lock_process == TRUE)
                    lock_state_last = lock_state = 1;
                else if(tysl_app_mgt_data.lock_stu.bits1.close_lock_process == TRUE)
                    lock_state_last = lock_state = 2;
        }
        else 
        {
            BOOL_T reached = FALSE;

            // 开锁不做角度提前制动：必须一直顶到机械末端，由堵转电流(或时长)保证到位。
            // 关锁按手动关锁实测行程提前停，避免标定值里的堵转超程导致关过头。
            if(tysl_app_mgt_data.lock_stu.bits1.close_lock_process == TRUE) {
                reached = motor_close_angle_reached(angle_cal);
            }

            tbl_lock_log_info("angle_cal[%d]angle_open[%d]angle_close[%d]reached[%d]----------------------------------",angle_cal,moto_drv_paras.angle_open,moto_drv_paras.angle_close,reached);
            if(reached == FALSE)return;

            if(tysl_app_mgt_data.lock_stu.bits1.open_lock_process == TRUE)
                    lock_state_last = lock_state = 1;
                else
                    lock_state_last = lock_state = 2;
                tbl_lock_angle_out_protect_immediately();
                angle_reset_continuous();
        }
    }else{
        // ---- 手动开关锁检测 ----
        // 机械结构：门外转 90° = 角度传感器约 1 圈(360°)，所以手拧 540°/900° 的锁体
        // 传感器行程约为 2160°/3600°。手动拧必须靠"位移"判断，不能用原来的"角速度>20
        // 起转 + 静止3.5s结算"，那个阈值实际是400°/s，手动拧根本达不到。
        INT32_T manual_delta = angle_cal - s_manual_last_angle;
        int8_t  manual_dir = 0;
        s_manual_last_angle = angle_cal;

        if ((manual_delta >= MANUAL_ANGLE_START_DELTA) || (manual_delta <= -MANUAL_ANGLE_START_DELTA)) {
            manual_dir = (manual_delta > 0) ? 1 : -1;
        } else if ((s_manual_cand_dir != 0) && (manual_delta != 0)) {
            // 候选确认期间放宽：只要还有同向的微小位移就继续确认，避免慢速手拧因单拍不足 5° 中断
            manual_dir = s_manual_cand_dir;
        }

        if (s_manual_active == FALSE) {
            // 宽限期倒计时：超时则丢弃"续累积"基准
            if ((s_manual_cooldown == 0) && (s_manual_resume_ttl > 0)) {
                s_manual_resume_ttl--;
                if (s_manual_resume_ttl == 0) {
                    s_manual_resume_peak = 0;
                }
            }

            if (s_manual_cooldown > 0) {
                s_manual_cooldown--;
                s_manual_cand_dir = 0;
                s_manual_cand_travel = 0;
            } else if (manual_dir != 0) {
                // 用"累计同向位移 ≥20°"确认，而不是"连续N拍每拍≥5°"：
                // 慢速手拧单拍可能只有 3~4°，按拍数判定会中断，表现为"拧了没反应/行程很小"。
                // 同时累计量也天然过滤 ADC 唤醒台阶(台阶后回稳，累计会回落到 0 附近)。
                if (s_manual_cand_dir == manual_dir) {
                    s_manual_cand_travel += manual_delta;
                } else {
                    s_manual_cand_dir = manual_dir;
                    s_manual_cand_travel = manual_delta;
                }

                if ((s_manual_cand_travel >= MANUAL_ANGLE_CONFIRM_TRAVEL) ||
                    (s_manual_cand_travel <= -MANUAL_ANGLE_CONFIRM_TRAVEL)) {
                    INT32_T confirm_travel = s_manual_cand_travel;
                    s_manual_cand_dir = 0;
                    s_manual_cand_travel = 0;
                    // 认为开始手动操作，切换为快采样去解算方向/行程
                    s_manual_active = TRUE;
                    // 若上一次是"行程偏小"的结算，且这次方向相同且还在宽限期内，
                    // 认为只是中途停顿，接着上次的行程继续累加，而不是从0重算
                    if ((s_manual_resume_peak != 0) && (s_manual_resume_ttl > 0) &&
                        ((s_manual_resume_peak > 0) == (confirm_travel > 0)) &&
                        (((confirm_travel < 0) ? -confirm_travel : confirm_travel) >= MANUAL_ANGLE_RESUME_DELTA)) {
                        s_manual_travel = s_manual_resume_peak;
                        s_manual_peak   = s_manual_resume_peak;
                        tbl_lock_log_info("manual resume, travel[%d]", s_manual_travel);
                    } else {
                        // 把确认阶段已经转过的位移带上，避免丢掉起手行程
                        s_manual_travel = confirm_travel;
                        s_manual_peak   = confirm_travel;
                    }
                    s_manual_resume_peak = 0;
                    s_manual_resume_ttl  = 0;
                    s_manual_stop_cnt = 0;
                    s_manual_run_cnt  = 0;
                    tbl_lock_log_info("manual start, angle[%d] travel[%d]", angle_cal, s_manual_travel);
#if (configSUPORT_SLEEP_MODE)
                    // 休眠中检测到手动转动，立刻彻底唤醒(恢复外设/广播/看门狗)
                    if (dev_lp_mgr_ops.get_sleep_state() == TRUE) {
                        dev_lp_mgr_ops.wakeup_handler(TRUE);
                    }
#endif
                } else {
                    // 还没达到确认行程：保持 50ms 快速采样继续确认
                    motor_rotate_measure_mag_angle_timer_reset(MANUAL_ANGLE_CONFIRM_PERIOD_MS);
                    return;
                }
            } else {
                s_manual_cand_dir = 0;
                s_manual_cand_travel = 0;
            }

            if (s_manual_active == FALSE) {
#if (MANUAL_ANGLE_DETECT_IDLE)
                // 空闲：慢速轮询，既能在休眠唤醒窗口里发现转动，又不会长期占用CPU
                motor_rotate_measure_mag_angle_timer_reset(MANUAL_ANGLE_IDLE_PERIOD_MS);
#else
                // 排查用：完全停掉空闲采样，让设备彻底进深睡
                motor_rotate_measure_mag_angle_timer_stop();
#endif
                return;
            } else {
                // 刚判定开始：丢掉这一拍(休眠唤醒后的首个采样可能是跨越式跳变)，
                // 从下一拍开始按快采样累积行程，避免起手就带进一个错误位移
                motor_rotate_measure_mag_angle_timer_reset(MANUAL_ANGLE_RUN_PERIOD_MS);
                return;
            }
        }

        motor_rotate_measure_mag_angle_timer_reset(MANUAL_ANGLE_RUN_PERIOD_MS);

        s_manual_travel += manual_delta;
        s_manual_run_cnt++;

        // 记录峰值：旋钮常常会回弹/回位，结束时净行程可能接近0，必须按峰值方向判断
        BOOL_T new_peak = FALSE;
        if (((s_manual_travel < 0) ? -s_manual_travel : s_manual_travel) >
            ((s_manual_peak < 0) ? -s_manual_peak : s_manual_peak)) {
            s_manual_peak = s_manual_travel;
            new_peak = TRUE;
        }

        // 只有"刷新峰值"才算有进展。静止时偶发的跳变(实测会突然跳 35°)不能参与静止计时，
        // 否则动作永远不结算，20ms 快采样一直跑，设备就再也不休眠了。
        if (new_peak) {
            s_manual_stop_cnt = 0;
        } else if (s_manual_stop_cnt < 0xFF) {
            s_manual_stop_cnt++;
        }

        if ((s_manual_stop_cnt < MANUAL_ANGLE_STOP_CNT) &&
            (s_manual_run_cnt < MANUAL_ANGLE_RUN_MAX_CNT) &&
            (((s_manual_peak < 0) ? -s_manual_peak : s_manual_peak) < MOTOR_STROKE_MAX)) {
            tbl_lock_log_info("manual turning, travel[%d] peak[%d] delta[%d]", s_manual_travel, s_manual_peak, manual_delta);
            return;
        }

        // 结算：停下来或行程越界
        // 用峰值(带符号)而不是净行程：旋钮转到位后常常会回弹/回位，净行程可能接近0，
        // 现场表现就是"明明转到位了却报 travel too small"。
        INT32_T travel = s_manual_peak;
        s_manual_active = FALSE;
        s_manual_travel = 0;
        s_manual_peak   = 0;
        s_manual_stop_cnt = 0;
        s_manual_cooldown = MANUAL_ANGLE_COOLDOWN_CNT;
        // 复位连续角度累加：手拧 540°/900° 的锁体单次行程可达 2160°/3600°，
        // 连续多次手动操作会让 INT16 角度溢出，每次结算后归零
        angle_reset_continuous();

        tbl_lock_log_info("manual settle, travel[%d] open[%d] close[%d]", travel, moto_drv_paras.angle_open, moto_drv_paras.angle_close);
        // 认可阈值按标定行程缩放(90°/540°/900° 锁体分别约 120/720/1200)，兼容不同锁体行程
        INT32_T accept_travel = motor_manual_accept_travel();
        if ((travel < accept_travel) && (travel > -accept_travel)) {
            // 行程太小(回弹/磕碰/噪声)：不作为一次开关锁，
            // 但保留基准，1.5s 内同方向继续转动就接着累加(手拧中途常有短暂停顿)
            s_manual_resume_peak = travel;
            s_manual_resume_ttl  = MANUAL_ANGLE_RESUME_TTL;
            tbl_lock_log_info("manual ignore, travel too small(%d<%d), keep for resume", travel, accept_travel);
            return;
        }

        // 记录手动最大行程，下次的认可阈值按它的一半自适应
        if (abs(travel) > s_manual_stroke_learn) {
            s_manual_stroke_learn = abs(travel);
            tbl_lock_log_info("manual stroke learn[%d]", s_manual_stroke_learn);
        }

        if ((moto_drv_paras.angle_open != 0) && (moto_drv_paras.angle_close != 0)) {
            // 已标定：与开锁行程同向即为开锁，否则关锁
            if ((travel > 0) == (moto_drv_paras.angle_open > 0)) {
                lock_state = 1;
            } else {
                lock_state = 2;
            }
        } else {
            // 未标定：按正向=开锁、反向=关锁
            lock_state = (travel > 0) ? 1 : 2;
        }

        if (lock_state == 2) {
            // 手动关锁是"真实关锁行程"的最好样本，用它修正电机端的学习值
            motor_close_angle_learn_update(abs(travel));
        }

        if(lock_state != lock_state_last)
        {
            if(lock_state == 1)
            {
                interactive_user_auth_success(NULL,NULL);
                tbl_lock_record_push_auth_record(0xFF, AUTHENTICATION_TYPE_INSIDE_HANDLE, 0);
            }
            else
            {
                interactive_close_lock_success();
                tbl_lock_record_push_closelock_record(CLOSE_LOCK_TYPE_MANUAL_LOCK, 0xFF);
            }

            lock_state_last = lock_state;
        }
    }
}

// 手动开关锁是否正在进行(含"已出现位移、正在确认"的阶段)。
// 休眠管理用它避免"拧到一半正好进休眠"：一旦休眠会 deinit 角度 ADC 并挂起采样，
// 行程会断成两截，表现为识别不到或行程偏小。
BOOL_T tbl_lock_manual_angle_active(VOID_T)
{
    return ((s_manual_active != FALSE) || (s_manual_cand_dir != 0)) ? TRUE : FALSE;
}

STATIC VOID_T motor_direction_cal_handle(INT32_T angle_cal,INT16_T current)
{
    if(cal_motor_step == 0)return;
    tbl_lock_log_info("current[%d]----------------------------------",current);
    switch(cal_motor_step)
    {
        case 1:
        {
            if(current >= CERRENT_SET){
                tbl_lock_jammed_protect_immediately(MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE);
                tbl_lock_log_info("angle_cal[%d]----------------------------------",angle_cal);
                if(abs(angle_cal) <= MOTOR_CAL_MIN_TRAVEL){
                    //增加超三次重试
                    cal_motor_retry++;
                    if(cal_motor_retry>=3){
                        cal_motor_step = 0;
                        cal_motor_retry = 0;
                        interactive_binding_failed();
                    }
                    tbl_lock_log_info("fail1----------------------------------");
                }  
                else {
                    cal_motor_step = 2;
                    tbl_lock_log_info("succ1----------------------------------");
                    tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 1);
                }
            }
        }
            break;
        case 2:
        {
            if(current >= CERRENT_SET)
            {
                tbl_lock_jammed_protect_immediately(MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE);
                if(abs(angle_cal)  <= MOTOR_CAL_MIN_TRAVEL){
                    cal_motor_step = 0;
                    tbl_lock_log_info("fail2----------------------------------");
                    interactive_binding_failed();
                }  
                else {
                    tbl_lock_log_info("succ2 angle_cal[%d]----------------------------------",angle_cal);
                    moto_drv_paras.angle_open = angle_cal;
                    cal_motor_step = 3;
                    tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 1);
                }
            }
        }
            break;
        case 3:
        {
            if(current >= CERRENT_SET)
            {
                tbl_lock_jammed_protect_immediately(MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE);
                if(abs(angle_cal)  <= MOTOR_CAL_MIN_TRAVEL){
                    tbl_lock_log_info("fail3----------------------------------");
                    cal_motor_step = 0;
                    interactive_binding_failed();
                }  
                else {
                    tbl_lock_log_info("succ3 angle_cal[%d]----------------------------------",angle_cal);
                    moto_drv_paras.angle_close = angle_cal;
                    motor_close_angle_learn_reset();   // 标定值变了，关锁目标重新学习
                    cal_motor_step = 4;
                    tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 1);
                }
            }
        }
            break;
        case 4:
        {
            tbl_lock_log_info("angle_cal[%d]angle_open[%d]angle_close[%d]----------------------------------",angle_cal,moto_drv_paras.angle_open,moto_drv_paras.angle_close);
            if(abs(angle_cal - moto_drv_paras.angle_open) < 90)
            {
                //tbl_lock_jammed_protect_immediately(MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE);
                tbl_lock_angle_out_protect_immediately();
                tbl_lock_settings_door_angle_open_close(moto_drv_paras.angle_open,moto_drv_paras.angle_close);
                tbl_lock_log_info("succ4----------------------------------");
                cal_motor_step = 0;
                interactive_binding_success();
            }else if(current >= CERRENT_SET && abs(angle_cal - moto_drv_paras.angle_open) < motor_cal_near_travel())
            {
                moto_drv_paras.angle_open = angle_cal;
                tbl_lock_angle_out_protect_immediately();
                tbl_lock_settings_door_angle_open_close(moto_drv_paras.angle_open,moto_drv_paras.angle_close);
                tbl_lock_log_info("succ5----------------------------------");
                interactive_binding_success();
                cal_motor_step = 0;
            }
            else if(current >= CERRENT_SET)
            {
                tbl_lock_jammed_protect_immediately(MOTOR_SUB_EVT_JAMMED_NORMAL);
                tbl_lock_log_info("fail4----------------------------------");
                interactive_binding_failed();
            }
        }
            break;
        default:
            break;
    }
}

STATIC VOID_T motor_timer_callback_measure_mag_angle_timeout(TIMER_ID timer_id, VOID_T *arg)
{
	INT32_T current= 0;
    int16_t angle_cal = 0;
//    if (measure_mag_angle_cb.handler != NULL) {
//        measure_mag_angle_cb.handler();
//    }
    angle_cal = tdl_angle_adc_ops.get_angle_vol();
    current = get_motor_current_flit();
#if (configSUPORT_SLEEP_MODE)
    if (dev_lp_mgr_ops.get_sleep_state() == TRUE && abs(get_ang_vel_flit()) > 20) {
        dev_lp_mgr_ops.wakeup_handler(TRUE);
    }
#endif
    motor_open_close_reach_handle(angle_cal,current);
    motor_direction_cal_handle(angle_cal,current);
}

#if (MOTOR_SUPPORT_JAMMED_DETECT)

OPERATE_RET tbl_lock_motor_measure_current_func_register(measure_current_callback_t *cb)
{
    if (cb != NULL) {
        measure_current_cb.period = (cb->period < 20) ? 20 : cb->period;
        measure_current_cb.handler = cb->handler;
    }

    return OPRT_OK;
}

STATIC VOID_T motor_rotate_measure_current_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_MEASURE_CURRENT;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_CYCLE);
}

STATIC VOID_T motor_rotate_measure_current_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_MEASURE_CURRENT;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

STATIC VOID_T motor_timer_callback_measure_current_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    if (measure_current_cb.handler != NULL) {
        measure_current_cb.handler();
    }
}

#endif

STATIC VOID_T motor_timer_callback_rotate_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);
    tdl_motor_ops.brake();

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
    event.sub_evt = MOTOR_SUB_EVT_MOTOR_ROTATE_STOP;
    tuya_smartlock_event_send(&event);
}

STATIC VOID_T motor_timer_callback_auto_reverse_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);
    tbl_lock_log_info("motor_timer_callback_motor_reverse");

#if (LATCH_TYPE_DEADBOLT)
    if (DOOR_STU_OPENED == tbl_lock_deadbolt_get_door_state()) {
        tbl_lock_log_info("deadbolt door state opened, do not auto close lock");
        return;
    }
#endif

    if (tysl_app_mgt_data.autolock_stu != 0) {
#if (configSUPORT_SLEEP_MODE)
        dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif
        smartlock_evt_param_t event;
        event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
        event.sub_evt = MOTOR_SUB_EVT_MOTOR_AUTO_REVERSE;
        tuya_smartlock_event_send(&event);
    }
}

STATIC VOID_T motor_timer_callback_pause_period_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
    event.sub_evt = MOTOR_SUB_EVT_MOTOR_ROTATE_PAUSE;
    tuya_smartlock_event_send(&event);
}

OPERATE_RET tbl_lock_motor_drv_param_update(motor_driving_paras_type *paras)
{
    moto_drv_paras.motor_type       = paras->motor_type;
    moto_drv_paras.forward_duration = paras->forward_duration;
    moto_drv_paras.reverse_duration = paras->reverse_duration;
    moto_drv_paras.sleep_duration   = paras->sleep_duration;
    moto_drv_paras.angle_open = paras->angle_open;
    moto_drv_paras.angle_close = paras->angle_close;
    motor_close_angle_learn_reset();   // 参数更新后按新标定值重新学习关锁目标
    tbl_lock_log_info("motor param update->[%d][%d][%d][%d][%d]", \
            moto_drv_paras.forward_duration, \
            moto_drv_paras.reverse_duration, \
            moto_drv_paras.sleep_duration,\
            moto_drv_paras.angle_open,\
             moto_drv_paras.angle_close);

    return OPRT_OK;
}

STATIC VOID_T motor_rotate_start(ENUM_ROTATE_DIR rotate_dir, UINT32_T duration, UINT8_T speed)    //dir1:forward dir0:reverse//电机启动
{
#if (LATCH_TYPE_DEADBOLT)
    tbl_lock_deadbolt_electronic_ctrl_custom_func(TRUE);
#endif

#if (MOTOR_SUPPORT_JAMMED_DETECT)
    motor_rotate_measure_current_timer_reset(measure_current_cb.period);
#endif
    motor_rotate_measure_mag_angle_timer_reset(measure_mag_angle_cb.period);
    angle_reset_continuous();
    if (rotate_dir == tysl_app_mgt_data.motor_direct) {
        tdl_motor_ops.reverse(speed);
    } else {
        tdl_motor_ops.forward(speed);
    }
    tbl_lock_log_info("motor start, dir: %d, duration: %d, speed: %d", rotate_dir, duration, speed);
    motor_rotate_stop_timer_reset(duration);
}

VOID_T tbl_lock_lock_motor_reverse_immediately(VOID_T)
{
    motor_auto_reverse_timer_stop();
    motor_rotate_start(ROTATE_REVERSE, moto_drv_paras.reverse_duration, motor_switch_speed);

    tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
}

OPERATE_RET tbl_lock_set_motor_auto_reverse_duration(UINT32_T ticks)
{
    if (ticks == 0) {
        motor_auto_reverse_timer_stop();
    } else {
        // For example, after manually unlocking, it needs to automatically lock when auto-lock is enabled.
        motor_auto_reverse_timer_reset(ticks);
    }

    return OPRT_OK;
}

#if (SUPPORT_ADJUST_MOTOR_SPEED_BY_VBAT)
TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_adjust_motor_speed(UINT8_T battery_percent)
{
    if (battery_percent < 25) {
        motor_switch_speed = 100;
    } else if (battery_percent <50) {
        motor_switch_speed = 90;
    } else if (battery_percent < 75) {
        motor_switch_speed = 80;
    } else {
        motor_switch_speed = 70;
    }
    tbl_lock_log_info("[weak] adjust the correlation between battery percent and motor speed according to the actual structure");
    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_motor_control_custom(BOOL_T direct, UINT32_T duration)//
{
    ENUM_ROTATE_DIR rotate_dir = (direct == 0) ? ROTATE_FOWARD : ROTATE_REVERSE;
    motor_rotate_start(rotate_dir, duration, motor_switch_speed);

    return OPRT_OK;
}

#if (LATCH_TYPE_DEADBOLT)
OPERATE_RET tbl_lock_motor_return_original_state(BOOL_T direct_open)
{
    tysl_app_mgt_data.lock_stu.bits1.return_original_stu = TRUE;
    open_pause_stu = direct_open;
    lock_motor_pause_timer_reset(MOTOR_PAUSE_PERIOD);
    tbl_lock_log_info("motor return original state[open_pause_stu]=%d", direct_open);

    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_custom_open_lock_with_close(UINT32_T autolock_duration)
{
    motor_rotate_start(ROTATE_FOWARD, moto_drv_paras.forward_duration, motor_switch_speed);
    tysl_app_mgt_data.lock_stu.bits1.open_lock_process = TRUE;

    motor_auto_reverse_timer_reset(autolock_duration);

    return OPRT_OK;
}

#if (!LATCH_TYPE_DEADBOLT)

OPERATE_RET tbl_lock_lock_motor_control(ENUM_OPEN_LOCK_MODE control_mode)
{
    if (control_mode == CLOSE_LOCK_KEEP) {
        motor_rotate_start(ROTATE_REVERSE, moto_drv_paras.reverse_duration, motor_switch_speed);
        tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
    } else if(control_mode == CLOSE_LOCK_HALL)
    {
#if (configSUPORT_SLEEP_MODE)
        dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif
        smartlock_evt_param_t event;
        event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
        event.sub_evt = MOTOR_SUB_EVT_MOTOR_AUTO_REVERSE;
        tuya_smartlock_event_send(&event);
    }
    else {
        motor_rotate_start(ROTATE_FOWARD, moto_drv_paras.forward_duration, motor_switch_speed);
        tysl_app_mgt_data.lock_stu.bits1.open_lock_process = TRUE;

        tbl_lock_log_info("open lock mode: %d[0_open_with_close], autolock stu: %d", control_mode, tysl_app_mgt_data.autolock_stu);
        // if ((tysl_app_mgt_data.autolock_stu != 0) && (control_mode == OPEN_LOCK_WITH_CLOSE)) {
        //     motor_auto_reverse_timer_reset(moto_drv_paras.sleep_duration);
        // }
    }

    return OPRT_OK;
}

#else

OPERATE_RET tbl_lock_lock_motor_control(ENUM_OPEN_LOCK_MODE control_mode)
{
    if (control_mode == CLOSE_LOCK_KEEP) {
        if (FALSE == tbl_lock_deadbolt_is_allowed_close_lock()) {
            tbl_lock_log_info("close lock, cur is closed already");

            //!< sync the latest doorlok status to front
#if ((SPLIT_CONTROL_VIA_PASSTHROUGH) && (SPLIT_CTRL_ROLE == SPLIT_CTRL_ROLE_COPROCESSOR))
            tbl_lock_split_ctrl_sync_doorlock_state(STATE_QUERY_SYNC, LOCK_CLOSED);
#endif
            return OPRT_COM_ERROR;
        }

        if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
            tbl_lock_log_info("close_lock_process ing");
            return OPRT_COM_ERROR;
        }

        //!< first stop auto reverse timer.
        // For example, while waiting for the automatic locking process a lock command is received.
        // At this point, it is possible for the automatic locking time to be reached during the locking process,
        // causing the lock to be activated again and resulting in logical confusion
        motor_auto_reverse_timer_stop();

        motor_rotate_start(ROTATE_REVERSE, moto_drv_paras.reverse_duration, motor_switch_speed);
        tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
    } else {
        if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
            tbl_lock_log_info("want open, but close_lock_process ing");
            return OPRT_COM_ERROR;
        }

        if (FALSE == tbl_lock_deadbolt_is_allowed_open_lock()) {
            tbl_lock_log_info("open lock, but deadbolt is not allowed open lock");

            //!< sync the latest doorlok status to front
#if ((SPLIT_CONTROL_VIA_PASSTHROUGH) && (SPLIT_CTRL_ROLE == SPLIT_CTRL_ROLE_COPROCESSOR))
            tbl_lock_split_ctrl_sync_doorlock_state(STATE_QUERY_SYNC, LOCK_OPENED);
#endif
            return OPRT_COM_ERROR;
        }

        motor_rotate_start(ROTATE_FOWARD, moto_drv_paras.forward_duration, motor_switch_speed);
        tysl_app_mgt_data.lock_stu.bits1.open_lock_process = TRUE;

        tbl_lock_log_info("open lock mode: %d[0_open_with_close], autolock stu: %d", control_mode, tysl_app_mgt_data.autolock_stu);
        if ((tysl_app_mgt_data.autolock_stu != 0) && (control_mode == OPEN_LOCK_WITH_CLOSE)) {
            motor_auto_reverse_timer_reset(moto_drv_paras.sleep_duration);
        }
    }

    return OPRT_OK;
}

#endif

OPERATE_RET tbl_lock_brake_lock_immediately(VOID_T)//
{
    tdl_motor_ops.brake();
    motor_rotate_stop_timer_stop();

#if (MOTOR_SUPPORT_JAMMED_DETECT)
    motor_rotate_measure_current_timer_stop();
#endif
    //todo 角度检查结束
    //motor_rotate_measure_mag_angle_timer_stop();
    tbl_lock_log_info("motor_rotate_brake_immediately");
    return OPRT_OK;
}

OPERATE_RET tbl_lock_sleep_lock_immediately(VOID_T)//
{
    tdl_motor_ops.sleep();
    motor_rotate_stop_timer_stop();
#if (MOTOR_SUPPORT_JAMMED_DETECT)
    motor_rotate_measure_current_timer_stop();
#endif
    //todo角度检查结束
    //motor_rotate_measure_mag_angle_timer_stop();
    tbl_lock_log_info("motor_rotate_sleep_immediately");
    return OPRT_OK;
}

OPERATE_RET tbl_lock_jammed_protect_immediately(BOOL_T is_self_calibrate_mode)//还可一区分自校准模式
{
    tbl_lock_brake_lock_immediately();

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
    event.sub_evt = is_self_calibrate_mode;//(is_self_calibrate_mode) ? MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE : MOTOR_SUB_EVT_JAMMED_NORMAL;
    return tuya_smartlock_event_send(&event);
}

OPERATE_RET tbl_lock_angle_out_protect_immediately(VOID_T)
{
    tbl_lock_brake_lock_immediately();

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
    event.sub_evt = MOTOR_SUB_EVT_MOTOR_ANGLE_OUT;
    tbl_lock_log_info("tbl_lock_angle_out_protect_immediately");
    return tuya_smartlock_event_send(&event);
}
uint8_t open_reverse_50ms = false;
VOID_T tbl_lock_operate_lock_event_handler(smartlock_evt_param_t *event)
{
    smartlock_evt_param_t *common_evt = (smartlock_evt_param_t *)(event);

    switch (common_evt->sub_evt) {
        case MOTOR_SUB_EVT_MOTOR_CAL:
        {
            cal_motor_step = 1;
            cal_motor_retry = 0;
			interactive_binding_start(15000);
            tbl_lock_lock_motor_control(CLOSE_LOCK_KEEP);
        }
        break;
        case MOTOR_SUB_EVT_MOTOR_ROTATE_STOP: 
        {
            tbl_lock_log_info("motor rotate stop");
            tdl_motor_ops.brake();

            //!< if deadbolt, handle it with the same jammed logic.
//#if (LATCH_TYPE_DEADBOLT)
            smartlock_evt_param_t pos_evt;
            pos_evt.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
            pos_evt.sub_evt = MOTOR_SUB_EVT_ROTATE_TIMEOUT;
            tuya_smartlock_event_send(&pos_evt);
//#else
//             tysl_app_mgt_data.lock_stu.bits1.open_lock_process = FALSE;
//             tysl_app_mgt_data.lock_stu.bits1.close_lock_process = FALSE;
// #endif
        } break;

        case MOTOR_SUB_EVT_MOTOR_AUTO_REVERSE: {
            tbl_lock_log_info("motor auto reverse");
            tbl_lock_release_already_unlock_limit();

#if (LATCH_TYPE_NORMAL)
            tbl_lock_report_lock_status(STATE_TYPE_LOCK, FALSE);
#endif
            /* push auto locked record */
            tbl_lock_record_push_closelock_record(CLOSE_LOCK_TYPE_AUTO_LOCK, 0xFF);

#if (HOMEKEY_ACCESS_ENABLE)
            lock_operation_event_t auto_lock_op_event = {
                .op_type = OP_TYPE_LOCK,
                .op_src  = OP_SRC_AUTO,
                .user_index = 1,
                .credential_nums = 0,
            };
            tbl_matter_sync_doorlock_operate_event(&auto_lock_op_event);
#endif

            tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
            motor_rotate_start(ROTATE_REVERSE, moto_drv_paras.reverse_duration, motor_switch_speed);
        } break;
        case MOTOR_SUB_EVT_MOTOR_ANGLE_OUT://增加角度到位事件
        case MOTOR_SUB_EVT_ROTATE_TIMEOUT:
        case MOTOR_SUB_EVT_JAMMED_NORMAL: 
        {
            cal_motor_step = 0;
            //todo 角度检查结束
            //motor_rotate_measure_mag_angle_timer_stop();
            if(tysl_app_mgt_data.lock_stu.bits1.open_lock_process == TRUE)
                tbl_lock_motor_pause_immediately(3000);
            else if(tysl_app_mgt_data.lock_stu.bits1.close_lock_process == TRUE)
                tbl_lock_motor_pause_immediately(400);
            else if(open_reverse_50ms == 1){
                    open_reverse_50ms =false;
                    motor_rotate_start(ROTATE_FOWARD, 50, motor_switch_speed);
            }else if(open_reverse_50ms == 2){
                    open_reverse_50ms =false;
                    interactive_close_lock_success();
                    motor_rotate_start(ROTATE_REVERSE, 50, motor_switch_speed);
            }else  angle_reset_continuous();
        } break;
        
        case MOTOR_SUB_EVT_MOTOR_ROTATE_PAUSE: {
            tbl_lock_log_info("motor rotate pause time arrived====================");
            //motor_rotate_measure_mag_angle_timer_stop();
            if(tysl_app_mgt_data.lock_stu.bits1.open_lock_process == TRUE){
                motor_rotate_start(ROTATE_REVERSE, 300, motor_switch_speed);
                open_reverse_50ms = 1;
            }
            else if(tysl_app_mgt_data.lock_stu.bits1.close_lock_process == TRUE){
                motor_rotate_start(ROTATE_FOWARD, 300, motor_switch_speed);
                open_reverse_50ms = 2;
            }     
            tysl_app_mgt_data.lock_stu.bits1.open_lock_process = FALSE;
            tysl_app_mgt_data.lock_stu.bits1.close_lock_process = FALSE;
        } break;
        case MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE:
        {
            //motor_rotate_measure_mag_angle_timer_stop();
            tysl_app_mgt_data.lock_stu.bits1.open_lock_process = FALSE;
            tysl_app_mgt_data.lock_stu.bits1.close_lock_process = FALSE;
            if(cal_motor_step == 1){
                tbl_lock_settings_door_direct(SWITCH_DIRECT);
                tbl_lock_lock_motor_control(CLOSE_LOCK_KEEP);
            }else if(cal_motor_step == 2)
            {
                tbl_lock_lock_motor_control(OPEN_LOCK_KEEP);
            }else if(cal_motor_step == 3)
            {
                tbl_lock_lock_motor_control(CLOSE_LOCK_KEEP);
            }
            else if(cal_motor_step == 4)
            {
                tbl_lock_lock_motor_control(OPEN_LOCK_KEEP);
            }
        }
          break;
#if (LATCH_TYPE_DEADBOLT)
        case MOTOR_SUB_EVT_ROTATE_TIMEOUT:
        case MOTOR_SUB_EVT_JAMMED_NORMAL: {
            //!< When a lock/unlock operation is performed and the stop condition
            // is still not met within the set motor rotation timeout period,
            // a corresponding protection mechanism is added.
            tbl_lock_log_info("motor rotate jammed/timeout");

            motor_auto_reverse_timer_stop();

            #if (MOTOR_SUPPORT_JAMMED_DETECT)
            motor_rotate_measure_current_timer_stop();
            #endif
            //todo 角度检查结束
            //motor_rotate_measure_mag_angle_timer_stop();
            if (tysl_app_mgt_data.lock_stu.bits1.open_lock_process) {
                tbl_lock_motor_return_original_state(TRUE);
            }

            if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
                tbl_lock_motor_return_original_state(FALSE);
            }

            //!< still timeout during jammed protection.
            if (tysl_app_mgt_data.lock_stu.bits1.motor_jammed_process && \
                !tysl_app_mgt_data.lock_stu.bits1.open_lock_process && \
                !tysl_app_mgt_data.lock_stu.bits1.open_lock_process) {
                tbl_lock_log_info("motor_jammed_process failed");
                tysl_app_mgt_data.lock_stu.bits1.motor_jammed_process = FALSE;

                EUNM_LOCK_STATE doorlock_state = tbl_lock_deadbolt_get_lock_state();
#if ((SPLIT_CONTROL_VIA_PASSTHROUGH) && (SPLIT_CTRL_ROLE == SPLIT_CTRL_ROLE_COPROCESSOR))
                tbl_lock_split_ctrl_sync_doorlock_state(ELECTRONIC_OPERATE, LOCK_JAMMED | doorlock_state);
#endif
            }

            tysl_app_mgt_data.lock_stu.bits1.open_lock_process = FALSE;
            tysl_app_mgt_data.lock_stu.bits1.close_lock_process = FALSE;
        } break;

        case MOTOR_SUB_EVT_MOTOR_ROTATE_PAUSE: {
            tbl_lock_log_info("motor rotate pause time arrived");
            tysl_app_mgt_data.lock_stu.bits1.return_original_stu = FALSE;

//            ENUM_ROTATE_DIR rotate_dir = (open_pause_stu) ? ROTATE_REVERSE : ROTATE_FOWARD;
//            UINT32_T duration = (rotate_dir == ROTATE_REVERSE) ? moto_drv_paras.reverse_duration : moto_drv_paras.forward_duration;
//            motor_rotate_start(rotate_dir, duration, 40);

//            tbl_lock_bs_deadbolt_rotate_timeout_process(open_pause_stu, rotate_dir);

            tysl_app_mgt_data.lock_stu.bits1.motor_jammed_process = TRUE;
            tbl_lock_deadbolt_normal_jammed_handler(open_pause_stu);
        } break;

        case MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE: {
            tbl_lock_deadbolt_self_calibrate_jammed_handler();
        } break;

        case MOTOR_SUB_EVT_SELF_CALIBRATE_TIMEOUT: {
            tbl_lock_deadbolt_self_calibrate_timeout_handler();
        } break;
#endif
        default: {
        } break;
    }
}

#endif

