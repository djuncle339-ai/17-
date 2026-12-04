/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 */

#include "ti_msp_dl_config.h"
#include "car_control.h"
#include "encoder.h"
#include "line_sensor.h"
#include "motor.h"

/* 1 号探头在最左侧：黑色为 1，白色为 0。供调试窗口观察。 */
volatile uint8_t g_line1 = 0;
/* 控制循环（10ms）执行计数，用于确认主循环与定时器中断正在运行。 */
volatile uint32_t g_sample_count = 0;

static volatile uint8_t s_ctrl_tick_10ms = 0;

void TIMER_CTRL_INST_IRQHandler(void)
{
    switch (DL_TimerG_getPendingInterrupt(TIMER_CTRL_INST)) {
        case DL_TIMER_IIDX_ZERO:
            encoder_sample_10ms();
            s_ctrl_tick_10ms = 1U;
            break;
        default:
            break;
    }
}

int main(void)
{
    SYSCFG_DL_init();
    motor_init();
    encoder_init();
    car_control_init();

    NVIC_EnableIRQ(TIMER_CTRL_INST_INT_IRQN);
    DL_TimerG_startCounter(TIMER_CTRL_INST);

    while (1) {
        if (s_ctrl_tick_10ms != 0U) {
            s_ctrl_tick_10ms = 0U;
            (void)line_sensor_update();
            g_line1 = g_line[0];
            g_sample_count++;
            car_control_step_10ms();
        }
    }
}
