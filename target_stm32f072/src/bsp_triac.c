/**
 * @file    bsp_triac.c
 * @brief   STM32F072 Board Support Package for Dual-Zone TRIAC Driver.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 */

#include "bsp_triac.h"

#if defined(STM32F072xB) || defined(USE_HAL_DRIVER)
  #include "stm32f0xx_hal.h"
#endif

/* ========================================================================= */
/* Private Variables                                                         */
/* ========================================================================= */

static TriacDualZone_t  s_dual_zone;
static TriacZcdFilter_t s_zcd_filter;

/* ========================================================================= */
/* Public API Implementation                                                 */
/* ========================================================================= */

void BSP_Triac_Init(void) {
    /* Initialize mathematical and filter states */
    TriacModulator_Init(&s_dual_zone);
    TriacFilter_Init(&s_zcd_filter, TRIAC_DEFAULT_MAINS_FREQ);

    /* Initialize hardware microsecond timebase and Timer OPM gate drivers */
    BSP_Timebase_Init();
    BSP_TimerOPM_Init();

#if defined(STM32F072xB)
    /* Enable GPIOA and SYSCFG clocks */
    RCC->AHBENR  |= RCC_AHBENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    /* Configure PA0 as Input with internal Pull-up (for open-collector optocoupler) */
    GPIOA->MODER &= ~(3U << (0U * 2U));  /* Input Mode (00b) */
    GPIOA->PUPDR &= ~(3U << (0U * 2U));
    GPIOA->PUPDR |=  (1U << (0U * 2U));  /* Pull-Up (01b) */

    /* Route PA0 to EXTI0 in SYSCFG */
    SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI0;
    SYSCFG->EXTICR1 |= SYSCFG_EXTICR1_EXTI0_PA;

    /* Configure EXTI0 for Falling Edge trigger (H11AA1 conducts at zero cross, pulling LOW) */
    EXTI->IMR  |= EXTI_IMR_MR0;   /* Unmask Line 0 */
    EXTI->FTSR |= EXTI_FTSR_TR0;  /* Falling edge trigger */
    EXTI->RTSR &= ~EXTI_RTSR_TR0; /* Disable rising edge */

    /* Enable EXTI0_1 IRQ in NVIC with highest real-time priority */
    NVIC_SetPriority(EXTI0_1_IRQn, 0);
    NVIC_EnableIRQ(EXTI0_1_IRQn);
#endif
}

void BSP_Triac_SetPower(uint8_t channel_idx, uint32_t power_permille) {
    TriacModulator_SetPower(&s_dual_zone, channel_idx, power_permille);
}

uint32_t BSP_Triac_GetPower(uint8_t channel_idx) {
    return TriacModulator_GetPower(&s_dual_zone, channel_idx);
}

void BSP_Triac_Enable(bool enable) {
    TriacModulator_Enable(&s_dual_zone, enable);
}

void BSP_Triac_ZCD_IRQHandler(void) {
#if defined(STM32F072xB)
    /* Verify and clear EXTI Line 0 pending register */
    if (EXTI->PR & EXTI_PR_PR0) {
        EXTI->PR = EXTI_PR_PR0; /* Clear by writing 1 */
    }
#endif

    uint32_t now_us = BSP_Timebase_GetMicros();

    /* Step 1: Digital noise blanking & dynamic frequency tracking */
    if (!TriacFilter_ProcessPulse(&s_zcd_filter, now_us)) {
        /* Discard high-frequency transient spike; do not fire */
        return;
    }

    /* Step 2: Evaluate DC-neutral cycle-skipping state machine */
    bool gate_decisions[TRIAC_NUM_ZONES];
    TriacModulator_StepZCD(&s_dual_zone, gate_decisions);

    /* Step 3: Trigger hardware One-Pulse Mode gate pulses */
    if (gate_decisions[TRIAC_ZONE_INSIDE]) {
        BSP_TimerOPM_Trigger_CH1();
    }

    if (gate_decisions[TRIAC_ZONE_OUTSIDE]) {
        BSP_TimerOPM_Trigger_CH2();
    }
}

uint32_t BSP_Triac_GetGridFrequency(void) {
    return TriacFilter_GetFrequencyDeciHz(&s_zcd_filter);
}

uint32_t BSP_Triac_GetRejectedNoiseCount(void) {
    return s_zcd_filter.consecutive_noise_spikes;
}

const TriacDualZone_t* BSP_Triac_GetContext(void) {
    return &s_dual_zone;
}

#if defined(STM32F072xB)
/**
 * @brief Default STM32 Vector Table entry for EXTI Lines 0 and 1.
 */
void EXTI0_1_IRQHandler(void) {
    BSP_Triac_ZCD_IRQHandler();
}
#endif
