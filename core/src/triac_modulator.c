/**
 * @file    triac_modulator.c
 * @brief   Implementation of DC-neutral integral cycle control engine.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 */

#include "triac_modulator.h"

void TriacModulator_Init(TriacDualZone_t *dz) {
    if (dz == NULL) {
        return;
    }

    dz->current_polarity    = TRIAC_HALF_CYCLE_POSITIVE;
    dz->full_period_counter = 0U;
    dz->is_enabled          = true;

    for (uint8_t ch = 0U; ch < TRIAC_NUM_ZONES; ch++) {
        dz->channels[ch].target_power = 0U;
        dz->channels[ch].shadow_power = 0U;
        dz->channels[ch].accumulator  = 0;
        dz->channels[ch].cycle_active = false;
        dz->channels[ch].cycles_fired = 0U;
        dz->channels[ch].cycles_total = 0U;
    }
}

TriacStatus_t TriacModulator_SetPower(TriacDualZone_t *dz, uint8_t channel_idx, uint32_t power_permille) {
    if ((dz == NULL) || (channel_idx >= TRIAC_NUM_ZONES)) {
        return TRIAC_STATUS_ERR_PARAM;
    }

    if (power_permille > TRIAC_POWER_SCALE) {
        power_permille = TRIAC_POWER_SCALE;
    }

    /*
     * Concurrency Safety:
     * On ARM Cortex-M0, writing a 32-bit aligned uint32_t is an atomic STR operation.
     * The background task safely updates target_power without disabling interrupts.
     * Latching into shadow_power occurs strictly inside StepZCD at the full-cycle boundary.
     */
    dz->channels[channel_idx].target_power = power_permille;

    return TRIAC_STATUS_OK;
}

uint32_t TriacModulator_GetPower(const TriacDualZone_t *dz, uint8_t channel_idx) {
    if ((dz == NULL) || (channel_idx >= TRIAC_NUM_ZONES)) {
        return 0U;
    }
    return dz->channels[channel_idx].target_power;
}

uint32_t TriacModulator_GetActivePower(const TriacDualZone_t *dz, uint8_t channel_idx) {
    if ((dz == NULL) || (channel_idx >= TRIAC_NUM_ZONES)) {
        return 0U;
    }
    return dz->channels[channel_idx].shadow_power;
}

void TriacModulator_Enable(TriacDualZone_t *dz, bool enable) {
    if (dz != NULL) {
        dz->is_enabled = enable;
    }
}

void TriacModulator_StepZCD(TriacDualZone_t *dz, bool gate_out[TRIAC_NUM_ZONES]) {
    if ((dz == NULL) || (gate_out == NULL)) {
        return;
    }

    /* If system interlock is disabled, immediately suppress all gate outputs */
    if (!dz->is_enabled) {
        for (uint8_t ch = 0U; ch < TRIAC_NUM_ZONES; ch++) {
            gate_out[ch] = false;
            dz->channels[ch].cycle_active = false;
        }
        return;
    }

    /* --------------------------------------------------------------------- */
    /* State 1: Positive Half-Cycle (Boundary Decision Point: h = 0)         */
    /* --------------------------------------------------------------------- */
    if (dz->current_polarity == TRIAC_HALF_CYCLE_POSITIVE) {
        dz->full_period_counter++;

        for (uint8_t ch = 0U; ch < TRIAC_NUM_ZONES; ch++) {
            TriacChannel_t *p_ch = &dz->channels[ch];
            
            /* Atomic transfer of target setpoint into active shadow register */
            p_ch->shadow_power = p_ch->target_power;
            p_ch->cycles_total++;

            /* Corner Case: 0% power -> Always OFF, clear accumulator */
            if (p_ch->shadow_power == 0U) {
                p_ch->cycle_active = false;
                p_ch->accumulator  = 0;
            }
            /* Corner Case: 100% power -> Always ON, hold accumulator at 0 */
            else if (p_ch->shadow_power >= TRIAC_POWER_SCALE) {
                p_ch->cycle_active = true;
                p_ch->accumulator  = 0;
                p_ch->cycles_fired++;
            }
            /* Normal Modulation: First-Order Sigma-Delta / Bresenham Step */
            else {
                p_ch->accumulator += (int32_t)p_ch->shadow_power;

                if (p_ch->accumulator >= (int32_t)TRIAC_POWER_SCALE) {
                    p_ch->accumulator -= (int32_t)TRIAC_POWER_SCALE;
                    p_ch->cycle_active = true;
                    p_ch->cycles_fired++;
                } else {
                    p_ch->cycle_active = false;
                }
            }

            gate_out[ch] = p_ch->cycle_active;
        }

        /* Transition state machine to Negative Half-Cycle */
        dz->current_polarity = TRIAC_HALF_CYCLE_NEGATIVE;
    }
    /* --------------------------------------------------------------------- */
    /* State 2: Negative Half-Cycle (Polarity Mirroring Point: h = 1)        */
    /* --------------------------------------------------------------------- */
    else {
        for (uint8_t ch = 0U; ch < TRIAC_NUM_ZONES; ch++) {
            /*
             * Rigorous DC Bias Prevention Rule:
             * The negative half-cycle MUST precisely mirror the preceding positive
             * half-cycle conduction decision. No accumulator calculations or setpoint
             * updates are permitted here.
             * 
             * Fired(H+) == Fired(H-) => Net Charge = \int i(t) dt == 0
             */
            gate_out[ch] = dz->channels[ch].cycle_active;
        }

        /* Return state machine to Positive Half-Cycle */
        dz->current_polarity = TRIAC_HALF_CYCLE_POSITIVE;
    }
}

void TriacModulator_Reset(TriacDualZone_t *dz) {
    TriacModulator_Init(dz);
}
