/**
 * @file    triac_filter.h
 * @brief   Zero-Crossing Detector (ZCD) signal filter, software blanking,
 *          and adaptive mains frequency tracking.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 */

#ifndef TRIAC_FILTER_H
#define TRIAC_FILTER_H

#include "triac_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t last_valid_timestamp_us; /**< Microsecond timestamp of last verified ZCD */
    uint32_t estimated_half_period_us;/**< Filtered nominal half-period */
    uint32_t blanking_window_us;      /**< Dynamic noise rejection window (65% of period) */
    uint32_t consecutive_noise_spikes;/**< Telemetry: Count of rejected spurious pulses */
    uint32_t valid_zcd_count;         /**< Telemetry: Count of accepted pulses */
    bool     sync_locked;             /**< Frequency lock indicator */
} TriacZcdFilter_t;

/**
 * @brief  Initializes the ZCD filter with a default mains frequency.
 * @param  filter Pointer to filter context.
 * @param  nominal_freq_hz Nominal frequency: 50 or 60.
 */
void TriacFilter_Init(TriacZcdFilter_t *filter, uint32_t nominal_freq_hz);

/**
 * @brief  Processes an incoming hardware EXTI interrupt event from the ZCD pin.
 *         Applies time-domain noise blanking and exponential smoothing.
 *
 * @param  filter Pointer to filter context.
 * @param  current_timestamp_us Free-running microsecond timer count (e.g. from 1MHz TIM).
 * @return true if event is a legitimate Zero-Crossing transition.
 *         false if event is a rejected spurious noise spike (Delta_T < Blanking_Window).
 */
bool TriacFilter_ProcessPulse(TriacZcdFilter_t *filter, uint32_t current_timestamp_us);

/**
 * @brief  Checks whether mains synchronization has been lost (e.g. blackout, blown fuse).
 *         Should be called periodically from a background supervisory loop.
 * @param  filter Pointer to filter context.
 * @param  current_timestamp_us Current microsecond timestamp.
 * @return true if frequency lock is healthy, false if sync timed out.
 */
bool TriacFilter_IsSyncLocked(const TriacZcdFilter_t *filter, uint32_t current_timestamp_us);

/**
 * @brief  Calculates the instantaneous estimated mains frequency in 0.1 Hz resolution.
 * @param  filter Pointer to filter context.
 * @return Frequency in decidegrees (e.g. 500 = 50.0 Hz, 600 = 60.0 Hz).
 */
uint32_t TriacFilter_GetFrequencyDeciHz(const TriacZcdFilter_t *filter);

#ifdef __cplusplus
}
#endif

#endif /* TRIAC_FILTER_H */
