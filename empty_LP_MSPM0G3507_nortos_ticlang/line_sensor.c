#include "line_sensor.h"
#include "ti_msp_dl_config.h"

volatile uint8_t g_line[8] = {0};
volatile uint8_t g_line_mask = 0;
volatile int16_t g_line_err = 0;
volatile int16_t g_line_last_err = 0;
volatile uint8_t g_line_count = 0;
volatile uint16_t g_line_lost_ticks = 0;

/* 权重表：CH1(最左)=-35, CH4=-5, CH5=+5, CH8(最右)=+35（单位：0.1 格） */
static const int16_t k_weights[8] = {-35, -25, -15, -5, 5, 15, 25, 35};

uint8_t line_sensor_update(void)
{
    uint32_t pb = DL_GPIO_readPins(GPIO_LINE_PB_PORT,
                                   GPIO_LINE_PB_CH1_PIN |
                                   GPIO_LINE_PB_CH2_PIN |
                                   GPIO_LINE_PB_CH3_PIN |
                                   GPIO_LINE_PB_CH4_PIN |
                                   GPIO_LINE_PB_CH5_PIN |
                                   GPIO_LINE_PB_CH7_PIN |
                                   GPIO_LINE_PB_CH8_PIN);
    uint32_t pa = DL_GPIO_readPins(GPIO_LINE_PA_PORT, GPIO_LINE_PA_CH6_PIN);

    uint8_t ch[8];
    ch[0] = (uint8_t)((pb & GPIO_LINE_PB_CH1_PIN) != 0U);
    ch[1] = (uint8_t)((pb & GPIO_LINE_PB_CH2_PIN) != 0U);
    ch[2] = (uint8_t)((pb & GPIO_LINE_PB_CH3_PIN) != 0U);
    ch[3] = (uint8_t)((pb & GPIO_LINE_PB_CH4_PIN) != 0U);
    ch[4] = (uint8_t)((pb & GPIO_LINE_PB_CH5_PIN) != 0U);
    ch[5] = (uint8_t)((pa & GPIO_LINE_PA_CH6_PIN) != 0U);
    ch[6] = (uint8_t)((pb & GPIO_LINE_PB_CH7_PIN) != 0U);
    ch[7] = (uint8_t)((pb & GPIO_LINE_PB_CH8_PIN) != 0U);

    uint8_t mask = 0U;
    uint8_t cnt = 0U;
    int32_t sum = 0;

    for (uint8_t i = 0U; i < 8U; i++) {
        g_line[i] = ch[i];
        if (ch[i] != 0U) {
            mask |= (uint8_t)(1U << i);
            sum += k_weights[i];
            cnt++;
        }
    }

    g_line_mask = mask;
    g_line_count = cnt;
    if (cnt > 0U) {
        g_line_err = (int16_t)(sum / (int32_t)cnt);
        g_line_last_err = g_line_err;
        g_line_lost_ticks = 0U;
    } else {
        /* 急弯瞬间丢线时保留上次方向，同时累加丢线计数供安全停车判断 */
        g_line_err = g_line_last_err;
        if (g_line_lost_ticks < 60000U) {
            g_line_lost_ticks++;
        }
    }

    return mask;
}
