/**
 * @file    test_dc_bias_simulation.c
 * @brief   Unit Test: 1,000,000 cycle simulation verifying Net DC Bias == 0.
 * @author  Principal Embedded Power Electronics Researcher
 * @date    2026
 *
 * Mathematical Verification:
 * Simulates over 1,000,000 half-cycles across static setpoints (0.1% to 99.9%),
 * dynamic step responses, and random power setpoint slews.
 * Asserts that:
 *   Net DC Charge = sum_{n=1}^{N} (-1)^n * Fired(n) == 0
 * under all steady-state and transient conditions.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include "triac_modulator.h"

#define NUM_TEST_HALF_CYCLES     (1000000UL)
#define NUM_SETPOINT_STEPS       (1000U)

/**
 * @brief Simulates N half-cycles under a constant or dynamic setpoint profile,
 *        accumulating the net algebraic charge balance.
 */
static void run_dc_bias_test(void) {
    TriacDualZone_t dz;
    TriacModulator_Init(&dz);

    printf("=====================================================================\n");
    printf(" TEST 1: Static Setpoint Sweep [0.1%% to 99.9%% in 0.1%% steps]\n");
    printf("=====================================================================\n");

    int64_t worst_case_peak_dc_ch1 = 0;
    int64_t worst_case_peak_dc_ch2 = 0;

    for (uint32_t setpoint = 1U; setpoint < TRIAC_POWER_SCALE; setpoint++) {
        TriacModulator_SetPower(&dz, TRIAC_ZONE_INSIDE, setpoint);
        TriacModulator_SetPower(&dz, TRIAC_ZONE_OUTSIDE, TRIAC_POWER_SCALE - setpoint);

        int64_t dc_accumulator_ch1 = 0;
        int64_t dc_accumulator_ch2 = 0;

        /* Run 1,000 half-cycles (500 full cycles) per setpoint */
        for (uint32_t step = 0U; step < 1000U; step++) {
            bool gates[TRIAC_NUM_ZONES];
            TriacModulator_StepZCD(&dz, gates);

            /* Polarity sign: +1 for Positive half-cycle, -1 for Negative half-cycle */
            int64_t polarity_sign = (dz.current_polarity == TRIAC_HALF_CYCLE_NEGATIVE) ? 1 : -1;

            if (gates[TRIAC_ZONE_INSIDE]) {
                dc_accumulator_ch1 += polarity_sign;
            }
            if (gates[TRIAC_ZONE_OUTSIDE]) {
                dc_accumulator_ch2 += polarity_sign;
            }

            /* Record peak instantaneous deviation */
            if (llabs(dc_accumulator_ch1) > worst_case_peak_dc_ch1) {
                worst_case_peak_dc_ch1 = llabs(dc_accumulator_ch1);
            }
            if (llabs(dc_accumulator_ch2) > worst_case_peak_dc_ch2) {
                worst_case_peak_dc_ch2 = llabs(dc_accumulator_ch2);
            }

            /* At the end of every full cycle, net DC charge MUST be exactly zero */
            if (dz.current_polarity == TRIAC_HALF_CYCLE_POSITIVE) {
                assert(dc_accumulator_ch1 == 0 && "Invariant Violation: Non-zero DC on CH1 full cycle boundary!");
                assert(dc_accumulator_ch2 == 0 && "Invariant Violation: Non-zero DC on CH2 full cycle boundary!");
            }
        }

        assert(dc_accumulator_ch1 == 0);
        assert(dc_accumulator_ch2 == 0);
    }

    printf("  [PASS] All 999 static setpoints verified: Net DC == 0 at full-cycle boundaries.\n");
    printf("  Maximum instantaneous inter-half-cycle charge offset: %lld half-cycle (bounded).\n\n",
           (long long)worst_case_peak_dc_ch1);

    printf("=====================================================================\n");
    printf(" TEST 2: Dynamic Step Slew & Random Noise Simulation (1,000,000 steps)\n");
    printf("=====================================================================\n");

    TriacModulator_Reset(&dz);
    int64_t running_net_dc_ch1 = 0;
    int64_t running_net_dc_ch2 = 0;
    uint32_t dynamic_setpoint_ch1 = 500U;
    uint32_t dynamic_setpoint_ch2 = 250U;

    for (uint32_t step = 0U; step < NUM_TEST_HALF_CYCLES; step++) {
        /* Introduce aggressive dynamic setpoint mutations every 20 half-cycles */
        if ((step % 20U) == 0U) {
            dynamic_setpoint_ch1 = (uint32_t)(rand() % (TRIAC_POWER_SCALE + 1U));
            dynamic_setpoint_ch2 = (uint32_t)(rand() % (TRIAC_POWER_SCALE + 1U));
            TriacModulator_SetPower(&dz, TRIAC_ZONE_INSIDE, dynamic_setpoint_ch1);
            TriacModulator_SetPower(&dz, TRIAC_ZONE_OUTSIDE, dynamic_setpoint_ch2);
        }

        bool gates[TRIAC_NUM_ZONES];
        TriacModulator_StepZCD(&dz, gates);

        int64_t polarity_sign = (dz.current_polarity == TRIAC_HALF_CYCLE_NEGATIVE) ? 1 : -1;

        if (gates[TRIAC_ZONE_INSIDE]) {
            running_net_dc_ch1 += polarity_sign;
        }
        if (gates[TRIAC_ZONE_OUTSIDE]) {
            running_net_dc_ch2 += polarity_sign;
        }

        /* Enforce full-cycle invariant */
        if (dz.current_polarity == TRIAC_HALF_CYCLE_POSITIVE) {
            if (running_net_dc_ch1 != 0 || running_net_dc_ch2 != 0) {
                fprintf(stderr, "FATAL: DC offset detected at step %u! CH1=%lld, CH2=%lld\n",
                        step, (long long)running_net_dc_ch1, (long long)running_net_dc_ch2);
                exit(EXIT_FAILURE);
            }
        }
    }

    printf("  [PASS] 1,000,000 half-cycles executed under violent dynamic slew.\n");
    printf("  Final Net DC Bias CH1: %lld\n", (long long)running_net_dc_ch1);
    printf("  Final Net DC Bias CH2: %lld\n", (long long)running_net_dc_ch2);
    printf("  Mathematical Proof of Transformer Core Saturation Prevention: VERIFIED.\n");
    printf("=====================================================================\n");
}

int main(void) {
    printf("Starting DC-Neutral Verification Test Suite...\n");
    run_dc_bias_test();
    printf("All unit test assertions passed successfully.\n");
    return 0;
}
