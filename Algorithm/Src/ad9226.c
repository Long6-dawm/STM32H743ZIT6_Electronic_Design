/**
 * @file ad9226.c
 * @brief AD9226 GPIO + TIM3 PWM driver: hardware clock on PC6, ISR reads GPIOB.
 */
#include "ad9226.h"
#include "stm32h7xx_hal.h"
#include "tim.h"

extern volatile uint8_t  adc_done;
extern volatile uint16_t adc_idx;
extern volatile uint8_t  active_buf;
extern uint16_t adc_buf0[];
extern uint16_t adc_buf1[];

void AD9226_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* PB0-PB11: 12-bit parallel data input */
    gpio.Pin  = GPIO_PIN_0 |GPIO_PIN_1 |GPIO_PIN_2 |GPIO_PIN_3 |
                GPIO_PIN_4 |GPIO_PIN_5 |GPIO_PIN_6 |GPIO_PIN_7 |
                GPIO_PIN_8 |GPIO_PIN_9 |GPIO_PIN_10|GPIO_PIN_11;
    gpio.Mode  = GPIO_MODE_INPUT;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio);
}

void AD9226_Start(void)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    __HAL_TIM_ENABLE_IT(&htim3, TIM_IT_UPDATE);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    uint16_t raw;
    if (htim->Instance != TIM3) return;
    uint16_t *pbuf = active_buf ? adc_buf1 : adc_buf0;
    raw = (uint16_t)(GPIOB->IDR & 0x0FFF);
    pbuf[adc_idx++] = (uint16_t)(__RBIT(raw) >> 20) << 4;
    if (adc_idx >= AD9226_BUF_SIZE) {
        adc_idx    = 0;
        active_buf = (uint8_t)!active_buf;
        adc_done   = 1;
    }
}
