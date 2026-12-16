/**
 * @file    bsp_timer_opm.c
 * @brief   Implementation of STM32F072 One-Pulse Mode gate pulse driver.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 */

#include "bsp_timer_opm.h"

#if defined(STM32F072xB) || defined(USE_HAL_DRIVER)
  #include "stm32f0xx_hal.h"
  #include "stm32f0xx_ll_tim.h"
  #include "stm32f0xx_ll_gpio.h"
  #include "stm32f0xx_ll_bus.h"
#else
  /* Simulation / host fallback stubs for native testing */
  static volatile uint32_t s_sim_micros = 0;
#endif

void BSP_Timebase_Init(void) {
#if defined(STM32F072xB)
    /* Enable TIM2 clock (APB1) */
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    /*
     * Prescaler for 48MHz system clock:
     * PSC = 47 => Timer clock = 48MHz / (47 + 1) = 1.000 MHz (1us per tick)
     */
    TIM2->PSC = 47U;
    TIM2->ARR = 0xFFFFFFFFU; /* 32-bit free running counter */
    TIM2->CNT = 0U;
    TIM2->CR1 = TIM_CR1_CEN; /* Start counter */
#endif
}

uint32_t BSP_Timebase_GetMicros(void) {
#if defined(STM32F072xB)
    return TIM2->CNT;
#else
    return s_sim_micros++;
#endif
}

void BSP_TimerOPM_Init(void) {
#if defined(STM32F072xB)
    /* Enable GPIO Port B clock */
    RCC->AHBENR |= RCC_AHBENR_GPIOBEN;

    /* Enable TIM16 and TIM17 peripheral clocks (APB2) */
    RCC->APB2ENR |= (RCC_APB2ENR_TIM16EN | RCC_APB2ENR_TIM17EN);

    /* --------------------------------------------------------------------- */
    /* Configure PB8 (TIM16_CH1) and PB9 (TIM17_CH1) in Alternate Function   */
    /* AF2 maps PB8 -> TIM16_CH1, PB9 -> TIM17_CH1 on STM32F072            */
    /* --------------------------------------------------------------------- */
    GPIOB->MODER &= ~((3U << (8U * 2U)) | (3U << (9U * 2U)));
    GPIOB->MODER |=  ((2U << (8U * 2U)) | (2U << (9U * 2U))); /* AF Mode */

    /* Alternate function AF2 (0010b) for PB8 and PB9 */
    GPIOB->AFR[1] &= ~((0xFU << ((8U - 8U) * 4U)) | (0xFU << ((9U - 8U) * 4U)));
    GPIOB->AFR[1] |=  ((0x2U << ((8U - 8U) * 4U)) | (0x2U << ((9U - 8U) * 4U)));

    GPIOB->OSPEEDR |= ((3U << (8U * 2U)) | (3U << (9U * 2U))); /* Very High Speed */
    GPIOB->PUPDR   &= ~((3U << (8U * 2U)) | (3U << (9U * 2U))); /* No pull */

    /* --------------------------------------------------------------------- */
    /* Configure TIM16 (Channel 1 Gate) in One-Pulse Mode                    */
    /* --------------------------------------------------------------------- */
    TIM16->CR1   = TIM_CR1_OPM; /* One-Pulse Mode: counter stops automatically at update */
    TIM16->PSC   = 47U;         /* 48MHz / 48 = 1 MHz (1 tick = 1us) */
    TIM16->ARR   = 30U;         /* 30us pulse duration */
    TIM16->CCR1  = 30U;         /* Match value */
    
    /* PWM Mode 2: Output active while CNT < CCR1, inactive when CNT >= CCR1 */
    TIM16->CCMR1 = (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
    TIM16->CCER  = TIM_CCER_CC1E; /* Enable Channel 1 Output */
    TIM16->BDTR  = TIM_BDTR_MOE;  /* Main Output Enable for advanced/break timers */

    /* --------------------------------------------------------------------- */
    /* Configure TIM17 (Channel 2 Gate) in One-Pulse Mode                    */
    /* --------------------------------------------------------------------- */
    TIM17->CR1   = TIM_CR1_OPM;
    TIM17->PSC   = 47U;
    TIM17->ARR   = 30U;
    TIM17->CCR1  = 30U;
    TIM17->CCMR1 = (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
    TIM17->CCER  = TIM_CCER_CC1E;
    TIM17->BDTR  = TIM_BDTR_MOE;
#endif
}

void BSP_TimerOPM_Trigger_CH1(void) {
#if defined(STM32F072xB)
    /* Re-arm and launch TIM16 one-pulse: 30µs autonomous pulse */
    TIM16->CNT = 0U;
    TIM16->CR1 |= TIM_CR1_CEN;
#endif
}

void BSP_TimerOPM_Trigger_CH2(void) {
#if defined(STM32F072xB)
    /* Re-arm and launch TIM17 one-pulse: 30µs autonomous pulse */
    TIM17->CNT = 0U;
    TIM17->CR1 |= TIM_CR1_CEN;
#endif
}
