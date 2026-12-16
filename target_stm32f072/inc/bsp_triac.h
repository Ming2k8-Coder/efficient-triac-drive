/**
 * @file    bsp_triac.h
 * @brief   Board Support Package for Dual-Zone TRIAC Driver on STM32F072.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 *
 * Hardware Pin Mapping:
 * - PA0: Zero-Crossing Detector input (EXTI0, H11AA1 optocoupler, active LOW with pull-up)
 * - PB8: Zone 1 Inside Ring Gate Trigger (TIM16_CH1 / OPM)
 * - PB9: Zone 2 Outside Ring Gate Trigger (TIM17_CH1 / OPM)
 */

#ifndef BSP_TRIAC_H
#define BSP_TRIAC_H

#include "triac_types.h"
#include "triac_modulator.h"
#include "triac_filter.h"
#include "bsp_timer_opm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Hardware GPIO Pin Definitions                                             */
/* ========================================================================= */

#define BSP_ZCD_PIN                    (0U)  /**< PA0 */
#define BSP_ZCD_PORT                   GPIOA

#define BSP_GATE_CH1_PIN               (8U)  /**< PB8 - Inside Zone */
#define BSP_GATE_CH2_PIN               (9U)  /**< PB9 - Outside Zone */
#define BSP_GATE_PORT                  GPIOB

/* ========================================================================= */
/* Function Prototypes                                                       */
/* ========================================================================= */

/**
 * @brief  Initializes the complete TRIAC driver subsystem:
 *         - TIM2 microsecond timebase
 *         - TIM16 & TIM17 in One-Pulse Mode (30µs autonomous gate pulses)
 *         - GPIOA PA0 as EXTI0 falling-edge interrupt
 *         - ZCD digital noise blanking filter
 *         - Dual-zone DC-neutral modulation engine
 */
void BSP_Triac_Init(void);

/**
 * @brief  Sets the commanded power for a given zone.
 * @param  channel_idx TRIAC_ZONE_INSIDE (0) or TRIAC_ZONE_OUTSIDE (1)
 * @param  power_permille Target power in tenths of a percent [0 .. 1000]
 */
void BSP_Triac_SetPower(uint8_t channel_idx, uint32_t power_permille);

/**
 * @brief  Reads the current commanded power for a given zone.
 * @param  channel_idx Zone index
 * @return Power in [0 .. 1000]
 */
uint32_t BSP_Triac_GetPower(uint8_t channel_idx);

/**
 * @brief  Master safety interlock enable/disable.
 * @param  enable true = normal operation, false = forced all gates LOW
 */
void BSP_Triac_Enable(bool enable);

/**
 * @brief  Zero-Crossing Detector Interrupt Handler.
 *         MUST be called directly from EXTI0_1_IRQHandler with lowest possible latency.
 */
void BSP_Triac_ZCD_IRQHandler(void);

/**
 * @brief  Telemetry: Returns estimated grid frequency in deciHz (e.g. 500 = 50.0 Hz).
 */
uint32_t BSP_Triac_GetGridFrequency(void);

/**
 * @brief  Telemetry: Returns total number of rejected noise spikes.
 */
uint32_t BSP_Triac_GetRejectedNoiseCount(void);

/**
 * @brief  Diagnostics: Returns pointer to master dual-zone context.
 */
const TriacDualZone_t* BSP_Triac_GetContext(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_TRIAC_H */
