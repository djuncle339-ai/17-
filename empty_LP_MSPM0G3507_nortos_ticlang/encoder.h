#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>

/* 供 EmberProbe 实时观测与在线极性调整的编码器变量 */
extern volatile int32_t g_enc_left_total;   /* 左轮累计脉冲 (MOTOR1: PA25/PA14) */
extern volatile int32_t g_enc_right_total;  /* 右轮累计脉冲 (MOTOR2: PA26/PA27) */
extern volatile int16_t g_enc_left_speed;   /* 左轮最近 10ms 脉冲增量 (counts/10ms) */
extern volatile int16_t g_enc_right_speed;  /* 右轮最近 10ms 脉冲增量 (counts/10ms) */
extern volatile int8_t g_enc_left_dir;      /* 左轮计数极性 (+1 或 -1) */
extern volatile int8_t g_enc_right_dir;     /* 右轮计数极性 (+1 或 -1) */

/**
 * @brief 初始化编码器 GPIO 初始相位、清零计数并使能 PORTA 中断
 */
void encoder_init(void);

/**
 * @brief 在 10ms 控制周期中断中调用，计算本周期脉冲增量并更新累计值与速度
 */
void encoder_sample_10ms(void);

/**
 * @brief 清零左右轮累计脉冲与当前速度
 */
void encoder_reset(void);

#endif /* ENCODER_H */
