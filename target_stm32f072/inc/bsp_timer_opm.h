/**
 * @file    bsp_timer_opm.h
 * @brief   STM32F072 Timer One-Pulse Mode (OPM) autonomous gate pulse driver.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 *
 * Implements hardware-autonomous 30µs gate trigger pulses using TIM16 and TIM17.
 * Once triggered, the hardware timer asserts the gate and automatically clears it
 * after 30µs with zero CPU ISR intervention, eliminating parasitic phototriac heating.
 */

#ifndef BSP_TIMER_OPM_H
#define BSP_TIMER_OPM_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Initializes TIM16 (Channel 1 - Inside Zone) and TIM17 (Channel 2 - Outside Zone)
 *         in One-Pulse Mode (OPM) with PWM mode 2.
 *         Prescaler configured for 1 MHz clock (1 tick = 1 µs at 48MHz APB).
 *         ARR = 30 => Autonomous 30 µs pulse duration.
 */
void BSP_TimerOPM_Init(void);

/**
 * @brief  Triggers the autonomous 30µs gate pulse on Channel 1 (TIM16 / PB8).
 *         Execution time: ~4 clock cycles (direct register write).
 */
static inline void BSP_TimerOPM_Trigger_CH1(void);

/**
 * @brief  Triggers the autonomous 30µs gate pulse on Channel 2 (TIM17 / PB9).
 *         Execution time: ~4 clock cycles (direct register write).
 */
static inline void BSP_TimerOPM_Trigger_CH2(void);

/**
 * @brief  Initializes TIM2 as a 32-bit free-running 1MHz microsecond timebase.
 */
void BSP_Timebase_Init(void);

/**
 * @brief  Returns the current free-running microsecond count.
 * @return 32-bit microsecond timestamp.
 */
uint32_t BSP_Timebase_GetMicros(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_TIMER_OPM_H */
