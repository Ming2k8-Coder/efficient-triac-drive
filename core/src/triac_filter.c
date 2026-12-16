/**
 * @file    triac_filter.c
 * @brief   Implementation of ZCD noise blanking and adaptive frequency tracking.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 */

#include "triac_filter.h"

void TriacFilter_Init(TriacZcdFilter_t *filter, uint32_t nominal_freq_hz) {
    if (filter == NULL) {
        return;
    }

    uint32_t default_half_us = TRIAC_HALF_PERIOD_50HZ_US;
    if (nominal_freq_hz == TRIAC_MAINS_FREQ_60HZ) {
        default_half_us = TRIAC_HALF_PERIOD_60HZ_US;
    }

    filter->last_valid_timestamp_us  = 0U;
    filter->estimated_half_period_us = default_half_us;
    filter->blanking_window_us       = (default_half_us * TRIAC_BLANKING_RATIO_PERCENT) / 100U;
    filter->consecutive_noise_spikes = 0U;
    filter->valid_zcd_count          = 0U;
    filter->sync_locked              = false;
}

bool TriacFilter_ProcessPulse(TriacZcdFilter_t *filter, uint32_t current_timestamp_us) {
    if (filter == NULL) {
        return false;
    }

    /* Handle initialization condition */
    if (filter->last_valid_timestamp_us == 0U) {
        filter->last_valid_timestamp_us = current_timestamp_us;
        filter->valid_zcd_count++;
        return true;
    }

    /* Unsigned 32-bit modulo arithmetic handles microsecond timer overflow seamlessly */
    uint32_t delta_us = current_timestamp_us - filter->last_valid_timestamp_us;

    /* --------------------------------------------------------------------- */
    /* Check 1: Software Blanking Window (Noise Rejection)                   */
    /* --------------------------------------------------------------------- */
    if (delta_us < filter->blanking_window_us) {
        filter->consecutive_noise_spikes++;
        /* Discard high-frequency spike (dI/dt or dV/dt transient) */
        return false;
    }

    /* --------------------------------------------------------------------- */
    /* Check 2: Valid Mains Half-Cycle Window                                */
    /* --------------------------------------------------------------------- */
    if ((delta_us >= TRIAC_MIN_HALF_PERIOD_US) && (delta_us <= TRIAC_MAX_HALF_PERIOD_US)) {
        /*
         * Fast integer Exponential Moving Average (EMA):
         * tau_est = (7 * tau_est + delta) / 8  (equivalent to alpha = 0.125)
         */
        filter->estimated_half_period_us = ((filter->estimated_half_period_us * 7U) + delta_us) >> 3U;

        /* Dynamically adapt blanking window to tracked frequency */
        filter->blanking_window_us = (filter->estimated_half_period_us * TRIAC_BLANKING_RATIO_PERCENT) / 100U;

        filter->last_valid_timestamp_us = current_timestamp_us;
        filter->valid_zcd_count++;
        filter->consecutive_noise_spikes = 0U;
        filter->sync_locked = true;

        return true;
    }

    /* --------------------------------------------------------------------- */
    /* Condition 3: Large Gap / Lost Sync (e.g. mains dropout or startup)     */
    /* --------------------------------------------------------------------- */
    filter->last_valid_timestamp_us = current_timestamp_us;
    filter->sync_locked = false;
    filter->valid_zcd_count++;

    return true;
}

bool TriacFilter_IsSyncLocked(const TriacZcdFilter_t *filter, uint32_t current_timestamp_us) {
    if (filter == NULL) {
        return false;
    }

    if (!filter->sync_locked) {
        return false;
    }

    uint32_t delta_us = current_timestamp_us - filter->last_valid_timestamp_us;

    /* If no pulse arrived within 2.0x nominal half-period, sync is lost */
    if (delta_us > (filter->estimated_half_period_us * 2U)) {
        return false;
    }

    return true;
}

uint32_t TriacFilter_GetFrequencyDeciHz(const TriacZcdFilter_t *filter) {
    if ((filter == NULL) || (filter->estimated_half_period_us == 0U)) {
        return 0U;
    }

    /* F_deciHz = (10,000,000 / (2 * tau_half_us)) */
    return (5000000U / filter->estimated_half_period_us);
}
