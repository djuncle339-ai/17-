#include "encoder.h"
#include "ti_msp_dl_config.h"

#define ENCODER_LEFT_PINS   (GPIO_ENCODER_MOTOR1_A_PIN | GPIO_ENCODER_MOTOR1_B_PIN)
#define ENCODER_RIGHT_PINS  (GPIO_ENCODER_MOTOR2_A_PIN | GPIO_ENCODER_MOTOR2_B_PIN)
#define ENCODER_ALL_PINS    (ENCODER_LEFT_PINS | ENCODER_RIGHT_PINS)

volatile int32_t g_enc_left_total = 0;
volatile int32_t g_enc_right_total = 0;
volatile int16_t g_enc_left_speed = 0;
volatile int16_t g_enc_right_speed = 0;
volatile int8_t g_enc_left_dir = -1;
volatile int8_t g_enc_right_dir = 1;

static volatile int32_t s_raw_left = 0;
static volatile int32_t s_raw_right = 0;
static int32_t s_last_left = 0;
static int32_t s_last_right = 0;
static volatile uint8_t s_state_left = 0U;
static volatile uint8_t s_state_right = 0U;

/* 4 倍频正交编码状态转移查表，索引为 (prev_state << 2) | cur_state */
static const int8_t k_qdec_lut[16] = {
    0, -1, 1, 0,
    1,  0, 0, -1,
    -1, 0, 0, 1,
    0,  1, -1, 0
};

static uint8_t read_pair_state(uint32_t pins, uint32_t pin_a, uint32_t pin_b)
{
    uint8_t a = ((pins & pin_a) != 0U) ? 2U : 0U;
    uint8_t b = ((pins & pin_b) != 0U) ? 1U : 0U;
    return (uint8_t)(a | b);
}

void encoder_init(void)
{
    uint32_t pins = DL_GPIO_readPins(GPIO_ENCODER_PORT, ENCODER_ALL_PINS);
    s_state_left = read_pair_state(pins,
                                   GPIO_ENCODER_MOTOR1_A_PIN,
                                   GPIO_ENCODER_MOTOR1_B_PIN);
    s_state_right = read_pair_state(pins,
                                    GPIO_ENCODER_MOTOR2_A_PIN,
                                    GPIO_ENCODER_MOTOR2_B_PIN);

    encoder_reset();

    DL_GPIO_clearInterruptStatus(GPIO_ENCODER_PORT, ENCODER_ALL_PINS);
    NVIC_EnableIRQ(GPIO_ENCODER_INT_IRQN);
}

void encoder_reset(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    s_raw_left = 0;
    s_raw_right = 0;
    s_last_left = 0;
    s_last_right = 0;
    g_enc_left_total = 0;
    g_enc_right_total = 0;
    g_enc_left_speed = 0;
    g_enc_right_speed = 0;
    __set_PRIMASK(primask);
}

void encoder_sample_10ms(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    int32_t raw_l = s_raw_left;
    int32_t raw_r = s_raw_right;
    __set_PRIMASK(primask);

    int32_t diff_l = raw_l - s_last_left;
    int32_t diff_r = raw_r - s_last_right;
    s_last_left = raw_l;
    s_last_right = raw_r;

    int32_t dir_l = (g_enc_left_dir >= 0) ? 1 : -1;
    int32_t dir_r = (g_enc_right_dir >= 0) ? 1 : -1;

    g_enc_left_speed = (int16_t)(diff_l * dir_l);
    g_enc_right_speed = (int16_t)(diff_r * dir_r);
    g_enc_left_total += (diff_l * dir_l);
    g_enc_right_total += (diff_r * dir_r);
}

void GROUP1_IRQHandler(void)
{
    uint32_t pending = DL_GPIO_getEnabledInterruptStatus(GPIO_ENCODER_PORT,
                                                         ENCODER_ALL_PINS);
    if (pending == 0U) {
        return;
    }

    DL_GPIO_clearInterruptStatus(GPIO_ENCODER_PORT, pending);
    uint32_t pins = DL_GPIO_readPins(GPIO_ENCODER_PORT, ENCODER_ALL_PINS);

    if ((pending & ENCODER_LEFT_PINS) != 0U) {
        uint8_t cur_l = read_pair_state(pins,
                                        GPIO_ENCODER_MOTOR1_A_PIN,
                                        GPIO_ENCODER_MOTOR1_B_PIN);
        s_raw_left += (int32_t)k_qdec_lut[((uint8_t)(s_state_left << 2U)) | cur_l];
        s_state_left = cur_l;
    }

    if ((pending & ENCODER_RIGHT_PINS) != 0U) {
        uint8_t cur_r = read_pair_state(pins,
                                        GPIO_ENCODER_MOTOR2_A_PIN,
                                        GPIO_ENCODER_MOTOR2_B_PIN);
        s_raw_right += (int32_t)k_qdec_lut[((uint8_t)(s_state_right << 2U)) | cur_r];
        s_state_right = cur_r;
    }
}
