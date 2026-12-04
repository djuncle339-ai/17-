#ifndef CAR_CONTROL_H
#define CAR_CONTROL_H

#include <stdint.h>

typedef enum {
    CAR_MODE_STOP = 0,         /* 停车（上电默认） */
    CAR_MODE_MANUAL = 1,       /* 手动开环：响应 g_motor_a_cmd(右) / g_motor_b_cmd(左) */
    CAR_MODE_TRACK_OPEN = 2,   /* 低速开环 PD 循迹 */
    CAR_MODE_TRACK_CLOSED = 3  /* 外环循迹 PD + 内环双轮速度 PI 闭环 */
} car_mode_t;

/* 模式与安全控制变量 */
extern volatile uint8_t g_car_mode;           /* 当前控制模式，默认 CAR_MODE_STOP */
extern volatile uint8_t g_key_run_mode;       /* PB21 按键启动时进入的模式，默认 CAR_MODE_TRACK_CLOSED */
extern volatile uint8_t g_lost_stop_enable;   /* 1 = 连续丢线 >= 800ms 自动停转保护 */

/* 开环 PD 循迹参数 */
extern volatile int16_t g_open_base_pwm;      /* 基础前向占空比千分比，默认 180 */
extern volatile float g_open_kp;              /* 开环转向比例，默认 6.0 */
extern volatile float g_open_kd;              /* 开环转向微分，默认 15.0 */

/* 闭环速度 + 循迹参数（速度单位：counts/10ms） */
extern volatile float g_closed_base_speed;    /* 闭环基础目标速度，默认 22.0 */
extern volatile float g_closed_line_kp;       /* 外环循迹比例，默认 0.50 */
extern volatile float g_closed_line_kd;       /* 外环循迹微分，默认 1.8 */
extern volatile float g_vel_kp;               /* 内环速度比例，默认 6.0 */
extern volatile float g_vel_ki;               /* 内环速度积分，默认 1.0 */

/* 直道防抖平滑参数 */
extern volatile float g_line_center_scale;    /* 小偏差 |err|<=5 柔和比例系数，默认 0.5 */
extern volatile float g_line_d_alpha;         /* 微分项一阶低通滤波系数 (0.05~1.0)，默认 0.3 */

/* 实时控制观测变量 */
extern volatile float g_target_speed_left;    /* 闭环左轮目标速度 */
extern volatile float g_target_speed_right;   /* 闭环右轮目标速度 */
extern volatile int16_t g_ctrl_left_pwm;      /* 实际下发左轮 PWM 指令 */
extern volatile int16_t g_ctrl_right_pwm;     /* 实际下发右轮 PWM 指令 */

/**
 * @brief 初始化整车控制状态与 LED 指示（默认停车）
 */
void car_control_init(void);

/**
 * @brief 10ms 控制步进（按键消抖、LED 指示、模式切换及电机闭环/循迹输出）
 */
void car_control_step_10ms(void);

#endif /* CAR_CONTROL_H */
