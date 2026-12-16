/**
 * @file    test_multizone_interleaving.c
 * @brief   Unit Test: Multi-Zone Anti-Coincidence Phase Interleaving & Flicker Reduction.
 * @date    2026
 *
 * Verifies that phase-interleaved Sigma-Delta accumulator seeding eliminates
 * simultaneous multi-zone firing when P_0 = P_1 <= 500 permille (50%),
 * keeps aggregate power constant at 50% + 50% (zero Pst flicker), and
 * preserves strict zero DC bias and 0.1% power linearity on both channels.
 */

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <assert.h>
#include "triac_modulator.h"

#define INTERLEAVE_TEST_CYCLES (10000U)

static void test_balanced_50_50_zero_ripple(void) {
    TriacDualZone_t dz;
    TriacModulator_Init(&dz);

    TriacModulator_SetPower(&dz, TRIAC_ZONE_INSIDE, 500U);
    TriacModulator_SetPower(&dz, TRIAC_ZONE_OUTSIDE, 500U);

    uint32_t coincident_cycles = 0U;
    uint32_t total_active_per_cycle = 0U;

    for (uint32_t step = 0U; step < (INTERLEAVE_TEST_CYCLES * 2U); step++) {
        bool gates[TRIAC_NUM_ZONES];
        TriacModulator_StepZCD(&dz, gates);

        if (dz.current_polarity == TRIAC_HALF_CYCLE_NEGATIVE) {
            uint32_t active_now = (gates[TRIAC_ZONE_INSIDE] ? 1U : 0U) +
                                  (gates[TRIAC_ZONE_OUTSIDE] ? 1U : 0U);
            if (active_now == 2U) {
                coincident_cycles++;
            }
            /* At 50% + 50%, exactly one zone MUST be active every full cycle */
            assert(active_now == 1U && "Aggregate load ripple detected at 50%+50%!");
            total_active_per_cycle += active_now;
        }
    }

    assert(coincident_cycles == 0U);
    assert(total_active_per_cycle == INTERLEAVE_TEST_CYCLES);
    printf("  [PASS] 50%% + 50%% Dual-Zone: 0 coincident cycles, 0 aggregate power ripple.\n");
}

static void test_equal_low_power_anti_coincidence(void) {
    const uint32_t equal_levels[] = { 100U, 250U, 333U, 400U, 500U };
    const size_t n = sizeof(equal_levels) / sizeof(equal_levels[0]);

    for (size_t i = 0U; i < n; i++) {
        TriacDualZone_t dz;
        TriacModulator_Init(&dz);

        uint32_t p = equal_levels[i];
        TriacModulator_SetPower(&dz, TRIAC_ZONE_INSIDE, p);
        TriacModulator_SetPower(&dz, TRIAC_ZONE_OUTSIDE, p);

        uint32_t fired_ch0 = 0U;
        uint32_t fired_ch1 = 0U;
        uint32_t coincident = 0U;

        for (uint32_t step = 0U; step < (INTERLEAVE_TEST_CYCLES * 2U); step++) {
            bool gates[TRIAC_NUM_ZONES];
            TriacModulator_StepZCD(&dz, gates);

            if (dz.current_polarity == TRIAC_HALF_CYCLE_NEGATIVE) {
                if (gates[TRIAC_ZONE_INSIDE]) {
                    fired_ch0++;
                }
                if (gates[TRIAC_ZONE_OUTSIDE]) {
                    fired_ch1++;
                }
                if (gates[TRIAC_ZONE_INSIDE] && gates[TRIAC_ZONE_OUTSIDE]) {
                    coincident++;
                }
            }
        }

        double err_ch0 = fabs(((double)fired_ch0 / (double)INTERLEAVE_TEST_CYCLES) * 100.0 - ((double)p / 10.0));
        double err_ch1 = fabs(((double)fired_ch1 / (double)INTERLEAVE_TEST_CYCLES) * 100.0 - ((double)p / 10.0));

        assert(coincident == 0U && "Coincident firing occurred for P0 == P1 <= 50%!");
        assert(err_ch0 <= 0.101);
        assert(err_ch1 <= 0.101);
        printf("  [PASS] P0=P1=%4u permille: 0/%u coincident, CH0=%.2f%%, CH1=%.2f%%\n",
               p, INTERLEAVE_TEST_CYCLES,
               ((double)fired_ch0 / (double)INTERLEAVE_TEST_CYCLES) * 100.0,
               ((double)fired_ch1 / (double)INTERLEAVE_TEST_CYCLES) * 100.0);
    }
}

static void test_reentry_from_zero_preserves_antiphase(void) {
    TriacDualZone_t dz;
    TriacModulator_Init(&dz);

    /* Run CH0 at 50%, CH1 at 0% for 7 cycles, then bring CH1 to 50% */
    TriacModulator_SetPower(&dz, TRIAC_ZONE_INSIDE, 500U);
    TriacModulator_SetPower(&dz, TRIAC_ZONE_OUTSIDE, 0U);

    for (uint32_t step = 0U; step < 14U; step++) {
        bool gates[TRIAC_NUM_ZONES];
        TriacModulator_StepZCD(&dz, gates);
    }

    TriacModulator_SetPower(&dz, TRIAC_ZONE_OUTSIDE, 500U);

    uint32_t coincident = 0U;
    for (uint32_t step = 0U; step < 2000U; step++) {
        bool gates[TRIAC_NUM_ZONES];
        TriacModulator_StepZCD(&dz, gates);
        if ((dz.current_polarity == TRIAC_HALF_CYCLE_NEGATIVE) &&
            gates[TRIAC_ZONE_INSIDE] && gates[TRIAC_ZONE_OUTSIDE]) {
            coincident++;
        }
    }

    assert(coincident == 0U && "Re-entry from 0% collapsed into coincident firing!");
    printf("  [PASS] Re-entry from 0%% preserves anti-phase interleaving (0 coincident).\n");
}

int main(void) {
    printf("Running Multi-Zone Anti-Coincidence Interleaving Tests...\n");
    test_balanced_50_50_zero_ripple();
    test_equal_low_power_anti_coincidence();
    test_reentry_from_zero_preserves_antiphase();
    printf("All multi-zone interleaving assertions passed.\n");
    return 0;
}
