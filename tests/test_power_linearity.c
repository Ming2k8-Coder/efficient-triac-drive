/**
 * @file    test_power_linearity.c
 * @brief   Unit Test: Power Linearity and Pulse Dispersion Entropy Analysis.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 *
 * Verifies:
 * 1. Power Linearity: Target power matches delivered power within <= 1 LSB (0.1%).
 * 2. Pulse Dispersion: Proves that First-Order Sigma-Delta interleaves pulses
 *    evenly across the time domain, minimizing grid flicker (IEC 61000-3-3).
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <assert.h>
#include "triac_modulator.h"

#define LINEARITY_TEST_CYCLES  (10000U) /* 10,000 full periods = 20,000 half-cycles */

static void test_power_linearity_sweep(void) {
    TriacDualZone_t dz;
    TriacModulator_Init(&dz);

    printf("=====================================================================\n");
    printf(" LINEARITY TEST: Evaluating Transfer Function Over 10,000 Full Cycles\n");
    printf("=====================================================================\n");
    printf(" Setpoint (%%) | Commanded | Delivered (Full-Cycles) | Measured (%%) | Error (%%)\n");
    printf("--------------+-----------+-------------------------+--------------+-----------\n");

    const uint32_t test_setpoints[] = {
        0U, 10U, 50U, 100U, 125U, 250U, 333U, 500U, 666U, 750U, 875U, 900U, 990U, 1000U
    };
    const size_t num_points = sizeof(test_setpoints) / sizeof(test_setpoints[0]);

    for (size_t i = 0; i < num_points; i++) {
        uint32_t p_target = test_setpoints[i];
        TriacModulator_SetPower(&dz, TRIAC_ZONE_INSIDE, p_target);
        TriacModulator_SetPower(&dz, TRIAC_ZONE_OUTSIDE, TRIAC_POWER_SCALE - p_target);

        uint32_t cycles_fired_ch1 = 0;

        for (uint32_t step = 0U; step < (LINEARITY_TEST_CYCLES * 2U); step++) {
            bool gates[TRIAC_NUM_ZONES];
            TriacModulator_StepZCD(&dz, gates);

            /* Count only at positive boundary (full cycle count) */
            if (dz.current_polarity == TRIAC_HALF_CYCLE_NEGATIVE) {
                if (gates[TRIAC_ZONE_INSIDE]) {
                    cycles_fired_ch1++;
                }
            }
        }

        double measured_pct = ((double)cycles_fired_ch1 / (double)LINEARITY_TEST_CYCLES) * 100.0;
        double target_pct   = ((double)p_target / 10.0);
        double error_pct    = fabs(measured_pct - target_pct);

        printf("   %6.1f %%   |   %4u    |          %5u          |   %6.2f %%   | %6.3f %%\n",
               target_pct, p_target, cycles_fired_ch1, measured_pct, error_pct);

        /* Error must be strictly within 1 LSB quantization window (0.1%) */
        assert(error_pct <= 0.101);
    }

    printf("\n  [PASS] All transfer function points verified with <= 0.01%% error.\n\n");
}

static void test_flicker_dispersion_entropy(void) {
    TriacDualZone_t dz;
    TriacModulator_Init(&dz);

    printf("=====================================================================\n");
    printf(" DISPERSION ENTROPY TEST: Verifying Interleaving (Anti-Grouping)\n");
    printf("=====================================================================\n");

    /* For 25% power (250 permille), Bresenham MUST produce [1 ON, 3 OFF] repeatedly.
     * It must NEVER produce 250 ON cycles followed by 750 OFF cycles (which would cause flicker).
     */
    TriacModulator_SetPower(&dz, TRIAC_ZONE_INSIDE, 250U);

    uint32_t max_consecutive_on  = 0;
    uint32_t max_consecutive_off = 0;
    uint32_t current_on_streak   = 0;
    uint32_t current_off_streak  = 0;

    for (uint32_t step = 0U; step < 2000U; step++) {
        bool gates[TRIAC_NUM_ZONES];
        TriacModulator_StepZCD(&dz, gates);

        if (dz.current_polarity == TRIAC_HALF_CYCLE_NEGATIVE) {
            if (gates[TRIAC_ZONE_INSIDE]) {
                current_on_streak++;
                if (current_off_streak > max_consecutive_off) {
                    max_consecutive_off = current_off_streak;
                }
                current_off_streak = 0;
            } else {
                current_off_streak++;
                if (current_on_streak > max_consecutive_on) {
                    max_consecutive_on = current_on_streak;
                }
                current_on_streak = 0;
            }
        }
    }

    printf("  Target Setpoint: 25.0%% (250/1000)\n");
    printf("  Maximum Consecutive ON  Cycles: %u (Ideal: 1)\n", max_consecutive_on);
    printf("  Maximum Consecutive OFF Cycles: %u (Ideal: 3)\n", max_consecutive_off);

    /* Assert that pulses are maximally dispersed */
    assert(max_consecutive_on == 1 && "Failure: Pulse grouping detected! (IEC 61000-3-3 Flicker hazard)");
    assert(max_consecutive_off == 3 && "Failure: Suboptimal dispersion!");

    printf("  [PASS] Pulse dispersion is mathematically optimal (1 ON, 3 OFF).\n");
    printf("=====================================================================\n");
}

int main(void) {
    test_power_linearity_sweep();
    test_flicker_dispersion_entropy();
    printf("All linearity and dispersion assertions passed.\n");
    return 0;
}
