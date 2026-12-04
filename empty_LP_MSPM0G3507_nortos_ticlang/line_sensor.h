#ifndef LINE_SENSOR_H
#define LINE_SENSOR_H

#include <stdint.h>

/* 供 EmberProbe 实时观测的 8 路循迹状态（黑线=1，白底=0） */
extern volatile uint8_t g_line[8];        /* g_line[0]=CH1(最左) .. g_line[7]=CH8(最右) */
extern volatile uint8_t g_line_mask;      /* bit0=CH1(最左) .. bit7=CH8(最右) */
extern volatile int16_t g_line_err;       /* 加权位置误差：负偏左、正偏右，丢线时保留上次有效值 */
extern volatile int16_t g_line_last_err;  /* 最近一次有效压线偏差 (-35 ~ +35) */
extern volatile uint8_t g_line_count;     /* 当前压到黑线的探头数量 (0~8) */
extern volatile uint16_t g_line_lost_ticks; /* 连续全白丢线计数 (10ms 周期计) */

/**
 * @brief 读取 8 路循迹传感器并更新全局观测变量
 * @return 8 位位图（bit0=CH1 最左 .. bit7=CH8 最右，1=黑线，0=白底）
 */
uint8_t line_sensor_update(void);

#endif /* LINE_SENSOR_H */
