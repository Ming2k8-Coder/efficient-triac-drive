/**
 * @file    triac_modulator.h
 * @brief   Hardware-agnostic, deterministic, DC-neutral integral cycle control engine.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 *
 * Implements First-Order Sigma-Delta / 1D Bresenham dispersion of full AC periods.
 * Strict mathematical enforcement guarantees:
 *   Net DC flux Integral = 0 over all integer full-cycle periods.
 */

#ifndef TRIAC_MODULATOR_H
#define TRIAC_MODULATOR_H

#include "triac_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Initializes the dual-zone modulator context to zero power and neutral phase.
 * @param  dz Pointer to master dual-zone context.
 */
void TriacModulator_Init(TriacDualZone_t *dz);

/**
 * @brief  Updates the commanded setpoint for a given channel.
 *         The setpoint is written to `target_power`. It is safely latched into
 *         `shadow_power` strictly at the next positive half-cycle boundary (h = 0),
 *         preventing asymmetrical mid-period switching and race conditions.
 * @param  dz Pointer to master dual-zone context.
 * @param  channel_idx Index of the channel (TRIAC_ZONE_INSIDE or TRIAC_ZONE_OUTSIDE).
 * @param  power_permille Requested power [0 .. 1000] (0.1% resolution).
 * @return TRIAC_STATUS_OK on success, or TRIAC_STATUS_ERR_PARAM if arguments invalid.
 */
TriacStatus_t TriacModulator_SetPower(TriacDualZone_t *dz, uint8_t channel_idx, uint32_t power_permille);

/**
 * @brief  Reads the current commanded setpoint for a given channel.
 * @param  dz Pointer to master dual-zone context.
 * @param  channel_idx Index of the channel.
 * @return Current target power [0 .. 1000].
 */
uint32_t TriacModulator_GetPower(const TriacDualZone_t *dz, uint8_t channel_idx);

/**
 * @brief  Reads the currently active latched shadow power for a given channel.
 * @param  dz Pointer to master dual-zone context.
 * @param  channel_idx Index of the channel.
 * @return Active shadow power [0 .. 1000].
 */
uint32_t TriacModulator_GetActivePower(const TriacDualZone_t *dz, uint8_t channel_idx);

/**
 * @brief  Enables or disables master gate firing. When disabled, outputs are immediately forced LOW.
 * @param  dz Pointer to master dual-zone context.
 * @param  enable true = running, false = interlocked / safe state.
 */
void TriacModulator_Enable(TriacDualZone_t *dz, bool enable);

/**
 * @brief  Executes one step of the DC-neutral modulation engine on a verified Zero-Crossing event.
 *         MUST be called from the Zero-Crossing Detector (ZCD) interrupt service routine (100Hz/120Hz).
 *
 * Execution flow:
 * 1. If h == 0 (Positive half-cycle):
 *    - Latch shadow_power from target_power.
 *    - Update Bresenham error accumulator: E_k = E_{k-1} + shadow_power.
 *    - If E_k >= TRIAC_POWER_SCALE:
 *        E_k -= TRIAC_POWER_SCALE;
 *        cycle_active = true;
 *      Else:
 *        cycle_active = false;
 *    - Output decision for Positive half-cycle.
 * 2. If h == 1 (Negative half-cycle):
 *    - Mirror the decision: GateFire = cycle_active.
 *    - Leave accumulator untouched.
 *    - Guarantees strict pairwise positive + negative half-cycle execution.
 *
 * @param  dz Pointer to master dual-zone context.
 * @param  gate_out Array of booleans of size TRIAC_NUM_ZONES receiving gate decisions:
 *                  gate_out[i] = true -> Fire 30us pulse at 0V.
 *                  gate_out[i] = false -> Leave gate off.
 */
void TriacModulator_StepZCD(TriacDualZone_t *dz, bool gate_out[TRIAC_NUM_ZONES]);

/**
 * @brief  Resets accumulators and cycle counters to a clean initial state.
 * @param  dz Pointer to master dual-zone context.
 */
void TriacModulator_Reset(TriacDualZone_t *dz);

#ifdef __cplusplus
}
#endif

#endif /* TRIAC_MODULATOR_H */
