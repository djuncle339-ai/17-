#include "car_control.h"
#include "encoder.h"
#include "line_sensor.h"
#include "motor.h"
#include "ti_msp_dl_config.h"

#define LOST_LINE_TIMEOUT_TICKS  (80U)   /* 80 * 10ms = 800ms */
#define VEL_INTEGRAL_LIMIT       (300.0f)

volatile uint8_t g_car_mode = CAR_MODE_STOP;
volatile uint8_t g_key_run_mode = CAR_MODE_TRACK_CLOSED;
volatile uint8_t g_lost_stop_enable = 1U;

volatile int16_t g_open_base_pwm = 180;
volatile float g_open_kp = 6.0f;
volatile float g_open_kd = 15.0f;

volatile float g_closed_base_speed = 22.0f;
volatile float g_closed_line_kp = 0.50f;
volatile float g_closed_line_kd = 1.8f;
volatile float g_vel_kp = 6.0f;
volatile float g_vel_ki = 1.0f;

volatile float g_line_center_scale = 0.5f;
volatile float g_line_d_alpha = 0.3f;

volatile float g_target_speed_left = 0.0f;
volatile float g_target_speed_right = 0.0f;
volatile int16_t g_ctrl_left_pwm = 0;
volatile int16_t g_ctrl_right_pwm = 0;

static float s_int_left = 0.0f;
static float s_int_right = 0.0f;
static float s_prev_err = 0.0f;
static float s_d_filt = 0.0f;
static uint8_t s_prev_mode = CAR_MODE_STOP;
static uint8_t s_key_low_cnt = 0U;
static uint8_t s_key_latched = 0U;

static float clamp_f(float val, float min_v, float max_v)
{
    if (val > max_v) {
        return max_v;
    }
    if (val < min_v) {
        return min_v;
    }
    return val;
}

static float shape_line_error(float raw_err)
{
    float scale = clamp_f(g_line_center_scale, 0.1f, 1.0f);
    if (raw_err > 5.0f) {
        return 5.0f * scale + (raw_err - 5.0f);
    }
    if (raw_err < -5.0f) {
        return -5.0f * scale + (raw_err + 5.0f);
    }
    return raw_err * scale;
}

static void reset_controllers(void)
{
    s_int_left = 0.0f;
    s_int_right = 0.0f;
    s_d_filt = 0.0f;
    s_prev_err = shape_line_error((float)g_line_err);
    g_target_speed_left = 0.0f;
    g_target_speed_right = 0.0f;
}

static void update_key_and_led(void)
{
    /* PB21 按下为低电平；连续 30ms 低电平触发一次启停切换 */
    if (DL_GPIO_readPins(GPIO_BOARD_PORT, GPIO_BOARD_KEY_PIN) == 0U) {
        if (s_key_low_cnt < 3U) {
            s_key_low_cnt++;
        }
        if ((s_key_low_cnt >= 3U) && (s_key_latched == 0U)) {
            s_key_latched = 1U;
            g_car_mode = (g_car_mode == CAR_MODE_STOP) ? g_key_run_mode : CAR_MODE_STOP;
        }
    } else {
        s_key_low_cnt = 0U;
        s_key_latched = 0U;
    }

    if (g_car_mode != CAR_MODE_STOP) {
        DL_GPIO_setPins(GPIO_BOARD_PORT, GPIO_BOARD_LED_PIN);
    } else {
        DL_GPIO_clearPins(GPIO_BOARD_PORT, GPIO_BOARD_LED_PIN);
    }
}

static void set_stop_output(void)
{
    reset_controllers();
    motor_set_lr(0, 0);
    g_ctrl_left_pwm = 0;
    g_ctrl_right_pwm = 0;
}

static float run_velocity_pi(float target, int16_t actual, float *integral)
{
    float err = target - (float)actual;
    *integral = clamp_f(*integral + err * g_vel_ki,
                        -VEL_INTEGRAL_LIMIT, VEL_INTEGRAL_LIMIT);
    return clamp_f(g_vel_kp * err + *integral,
                   -(float)MOTOR_PWM_SAFE_MAX, (float)MOTOR_PWM_SAFE_MAX);
}

void car_control_init(void)
{
    g_car_mode = CAR_MODE_STOP;
    s_prev_mode = CAR_MODE_STOP;
    s_key_low_cnt = 0U;
    s_key_latched = 0U;
    DL_GPIO_clearPins(GPIO_BOARD_PORT, GPIO_BOARD_LED_PIN);
    set_stop_output();
}

void car_control_step_10ms(void)
{
    update_key_and_led();

    uint8_t mode = g_car_mode;
    if (mode != s_prev_mode) {
        reset_controllers();
        s_prev_mode = mode;
    }

    if (mode == CAR_MODE_STOP) {
        set_stop_output();
        return;
    }

    if (mode == CAR_MODE_MANUAL) {
        /* A 通道=右轮，B 通道=左轮 */
        motor_set(g_motor_a_cmd, g_motor_b_cmd);
        g_ctrl_right_pwm = g_motor_a_cmd;
        g_ctrl_left_pwm = g_motor_b_cmd;
        return;
    }

    if ((g_lost_stop_enable != 0U) && (g_line_lost_ticks >= LOST_LINE_TIMEOUT_TICKS)) {
        set_stop_output();
        return;
    }

    float err = shape_line_error((float)g_line_err);
    float raw_d = err - s_prev_err;
    s_prev_err = err;
    float alpha = clamp_f(g_line_d_alpha, 0.05f, 1.0f);
    s_d_filt += alpha * (raw_d - s_d_filt);

    if (mode == CAR_MODE_TRACK_OPEN) {
        float turn = g_open_kp * err + g_open_kd * s_d_filt;
        int16_t left_pwm = (int16_t)clamp_f((float)g_open_base_pwm + turn,
                                            -(float)MOTOR_PWM_SAFE_MAX,
                                            (float)MOTOR_PWM_SAFE_MAX);
        int16_t right_pwm = (int16_t)clamp_f((float)g_open_base_pwm - turn,
                                             -(float)MOTOR_PWM_SAFE_MAX,
                                             (float)MOTOR_PWM_SAFE_MAX);
        motor_set_lr(left_pwm, right_pwm);
        g_ctrl_left_pwm = left_pwm;
        g_ctrl_right_pwm = right_pwm;
        return;
    }

    if (mode == CAR_MODE_TRACK_CLOSED) {
        float turn_spd = g_closed_line_kp * err + g_closed_line_kd * s_d_filt;
        g_target_speed_left = g_closed_base_speed + turn_spd;
        g_target_speed_right = g_closed_base_speed - turn_spd;

        int16_t left_pwm = (int16_t)run_velocity_pi(g_target_speed_left,
                                                    g_enc_left_speed,
                                                    &s_int_left);
        int16_t right_pwm = (int16_t)run_velocity_pi(g_target_speed_right,
                                                     g_enc_right_speed,
                                                     &s_int_right);
        motor_set_lr(left_pwm, right_pwm);
        g_ctrl_left_pwm = left_pwm;
        g_ctrl_right_pwm = right_pwm;
        return;
    }

    set_stop_output();
}
