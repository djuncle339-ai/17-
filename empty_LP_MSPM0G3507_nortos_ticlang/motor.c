#include "motor.h"
#include "ti_msp_dl_config.h"

volatile int16_t g_motor_a_cmd = 0;
volatile int16_t g_motor_b_cmd = 0;

static int16_t clamp_cmd(int16_t cmd)
{
    if (cmd > MOTOR_PWM_SAFE_MAX) {
        return MOTOR_PWM_SAFE_MAX;
    }
    if (cmd < -MOTOR_PWM_SAFE_MAX) {
        return -MOTOR_PWM_SAFE_MAX;
    }
    return cmd;
}

static uint32_t cmd_to_ccr(uint16_t abs_cmd)
{
    uint32_t duty_counts = ((uint32_t)abs_cmd * (MOTOR_PWM_PERIOD + 1U)) / 1000U;
    if (duty_counts >= MOTOR_PWM_PERIOD) {
        return 0U;
    }
    return (uint32_t)MOTOR_PWM_PERIOD - duty_counts;
}

void motor_init(void)
{
    motor_stop_all();
    DL_TimerG_startCounter(PWM_MOTOR_INST);
}

void motor_set_a(int16_t cmd)
{
    int16_t safe = clamp_cmd(cmd);
    uint16_t abs_cmd = (uint16_t)((safe >= 0) ? safe : -safe);

    if (safe > 0) {
        DL_GPIO_setPins(GPIO_MOTOR_PB_PORT, GPIO_MOTOR_PB_AIN1_PIN);
        DL_GPIO_clearPins(GPIO_MOTOR_PB_PORT, GPIO_MOTOR_PB_AIN2_PIN);
    } else if (safe < 0) {
        DL_GPIO_clearPins(GPIO_MOTOR_PB_PORT, GPIO_MOTOR_PB_AIN1_PIN);
        DL_GPIO_setPins(GPIO_MOTOR_PB_PORT, GPIO_MOTOR_PB_AIN2_PIN);
    } else {
        DL_GPIO_clearPins(GPIO_MOTOR_PB_PORT,
                          GPIO_MOTOR_PB_AIN1_PIN | GPIO_MOTOR_PB_AIN2_PIN);
    }

    DL_TimerG_setCaptureCompareValue(PWM_MOTOR_INST, cmd_to_ccr(abs_cmd),
                                     GPIO_PWM_MOTOR_C0_IDX);
}

void motor_set_b(int16_t cmd)
{
    int16_t safe = clamp_cmd(cmd);
    uint16_t abs_cmd = (uint16_t)((safe >= 0) ? safe : -safe);

    if (safe > 0) {
        DL_GPIO_setPins(GPIO_MOTOR_PA_PORT, GPIO_MOTOR_PA_BIN1_PIN);
        DL_GPIO_clearPins(GPIO_MOTOR_PB_PORT, GPIO_MOTOR_PB_BIN2_PIN);
    } else if (safe < 0) {
        DL_GPIO_clearPins(GPIO_MOTOR_PA_PORT, GPIO_MOTOR_PA_BIN1_PIN);
        DL_GPIO_setPins(GPIO_MOTOR_PB_PORT, GPIO_MOTOR_PB_BIN2_PIN);
    } else {
        DL_GPIO_clearPins(GPIO_MOTOR_PA_PORT, GPIO_MOTOR_PA_BIN1_PIN);
        DL_GPIO_clearPins(GPIO_MOTOR_PB_PORT, GPIO_MOTOR_PB_BIN2_PIN);
    }

    DL_TimerG_setCaptureCompareValue(PWM_MOTOR_INST, cmd_to_ccr(abs_cmd),
                                     GPIO_PWM_MOTOR_C1_IDX);
}

void motor_set(int16_t cmd_a, int16_t cmd_b)
{
    motor_set_a(cmd_a);
    motor_set_b(cmd_b);
}

void motor_set_lr(int16_t left_cmd, int16_t right_cmd)
{
    motor_set_b(left_cmd);
    motor_set_a(right_cmd);
}

void motor_stop_all(void)
{
    g_motor_a_cmd = 0;
    g_motor_b_cmd = 0;
    motor_set_a(0);
    motor_set_b(0);
}
