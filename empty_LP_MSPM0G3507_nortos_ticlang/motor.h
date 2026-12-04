#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

/* 定时器周期计数值（与 empty.syscfg 中 TIMG0 period=1999 一致，20kHz） */
#define MOTOR_PWM_PERIOD    (1999U)

/* 安全限幅：当前实测 VM=12.17V、电机额定 7.4V，限制最大占空比 50% (500/1000) */
#define MOTOR_PWM_SAFE_MAX  (500)

/* 供 EmberProbe 实时调试的指令变量（范围 -MOTOR_PWM_SAFE_MAX ~ +MOTOR_PWM_SAFE_MAX，0=停止） */
extern volatile int16_t g_motor_a_cmd; /* 对应 TB6612 A 通道 (MOTOR2) */
extern volatile int16_t g_motor_b_cmd; /* 对应 TB6612 B 通道 (MOTOR1) */

/**
 * @brief 初始化电机驱动：清零方向与占空比，并启动 TIMG0 PWM 计数器
 */
void motor_init(void);

/**
 * @brief 设置 A 通道 (MOTOR2) 方向与占空比
 * @param cmd 千分比指令 (-1000 ~ +1000，内部限幅至 ±MOTOR_PWM_SAFE_MAX；0 为滑行停止)
 */
void motor_set_a(int16_t cmd);

/**
 * @brief 设置 B 通道 (MOTOR1) 方向与占空比
 * @param cmd 千分比指令 (-1000 ~ +1000，内部限幅至 ±MOTOR_PWM_SAFE_MAX；0 为滑行停止)
 */
void motor_set_b(int16_t cmd);

/**
 * @brief 同时设置 A、B 两路电机指令
 */
void motor_set(int16_t cmd_a, int16_t cmd_b);

/**
 * @brief 按左右轮设置电机指令（实测：B通道=左轮，A通道=右轮，正值向前）
 * @param left_cmd  左轮指令 (-1000 ~ +1000)
 * @param right_cmd 右轮指令 (-1000 ~ +1000)
 */
void motor_set_lr(int16_t left_cmd, int16_t right_cmd);

/**
 * @brief 立即停止两路电机（方向脚清零、占空比归零）
 */
void motor_stop_all(void);

#endif /* MOTOR_H */
