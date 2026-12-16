#!/usr/bin/env python3
"""
Python Reference Implementation & Mathematical Verification Script for
DC-Neutral, Phase-Interleaved Dual-Zone AC TRIAC Integral Cycle Controller.

Directly validates:
1. Net DC bias == 0 over 1,000,000 half-cycles.
2. Power linearity across all setpoints.
3. Multi-zone anti-coincidence phase interleaving (0 simultaneous firings for
   equal setpoints <= 50%, 0 aggregate power ripple at 50% + 50%).
"""

import random

TRIAC_POWER_SCALE = 1000
TRIAC_NUM_ZONES = 2


class TriacModulator:
    def __init__(self):
        self.target_power = [0, 0]
        self.shadow_power = [0, 0]
        self.accumulator = [(ch * TRIAC_POWER_SCALE) // TRIAC_NUM_ZONES for ch in range(TRIAC_NUM_ZONES)]
        self.cycle_active = [False, False]
        self.polarity = 0  # 0 = Pos, 1 = Neg
        self.total_cycles = [0, 0]
        self.fired_cycles = [0, 0]

    def _idle_phase(self, ch):
        offset = (ch * TRIAC_POWER_SCALE) // TRIAC_NUM_ZONES
        if ch == 0:
            if 0 < self.shadow_power[1] < TRIAC_POWER_SCALE:
                peer_offset = TRIAC_POWER_SCALE // TRIAC_NUM_ZONES
                return (self.accumulator[1] + (TRIAC_POWER_SCALE - peer_offset)) % TRIAC_POWER_SCALE
            return 0
        return (self.accumulator[0] + offset) % TRIAC_POWER_SCALE

    def set_power(self, ch, permille):
        self.target_power[ch] = max(0, min(TRIAC_POWER_SCALE, permille))

    def step_zcd(self):
        gates = [False, False]
        if self.polarity == 0:
            # Positive half-cycle (boundary decision)
            for ch in range(TRIAC_NUM_ZONES):
                self.shadow_power[ch] = self.target_power[ch]
                self.total_cycles[ch] += 1
                if self.shadow_power[ch] == 0:
                    self.cycle_active[ch] = False
                    self.accumulator[ch] = self._idle_phase(ch)
                elif self.shadow_power[ch] >= TRIAC_POWER_SCALE:
                    self.cycle_active[ch] = True
                    self.accumulator[ch] = self._idle_phase(ch)
                    self.fired_cycles[ch] += 1
                else:
                    self.accumulator[ch] += self.shadow_power[ch]
                    if self.accumulator[ch] >= TRIAC_POWER_SCALE:
                        self.accumulator[ch] -= TRIAC_POWER_SCALE
                        self.cycle_active[ch] = True
                        self.fired_cycles[ch] += 1
                    else:
                        self.cycle_active[ch] = False
                gates[ch] = self.cycle_active[ch]
            self.polarity = 1
        else:
            # Negative half-cycle (mirroring decision)
            for ch in range(TRIAC_NUM_ZONES):
                gates[ch] = self.cycle_active[ch]
            self.polarity = 0
        return gates


def test_dc_bias():
    print("Running Python simulation: 1,000,000 steps DC Bias Test...")
    mod = TriacModulator()
    running_dc_1 = 0
    running_dc_2 = 0

    for step in range(1000000):
        if step % 50 == 0:
            mod.set_power(0, random.randint(0, 1000))
            mod.set_power(1, random.randint(0, 1000))

        gates = mod.step_zcd()
        sign = 1 if mod.polarity == 1 else -1

        if gates[0]:
            running_dc_1 += sign
        if gates[1]:
            running_dc_2 += sign

        if mod.polarity == 0:
            assert running_dc_1 == 0, f"DC Bias error at step {step} CH1"
            assert running_dc_2 == 0, f"DC Bias error at step {step} CH2"

    print(" [PASS] 1,000,000 half-cycles: Net DC Offset strictly 0.000000.")


def test_linearity():
    print("Running Python simulation: Transfer Linearity Sweep...")
    mod = TriacModulator()
    test_points = [0, 50, 100, 250, 333, 500, 666, 750, 900, 1000]
    for p in test_points:
        mod.set_power(0, p)
        fired = 0
        N = 10000
        for _ in range(N * 2):
            g = mod.step_zcd()
            if mod.polarity == 1 and g[0]:
                fired += 1
        measured_pct = (fired / N) * 100.0
        expected_pct = p / 10.0
        assert abs(measured_pct - expected_pct) <= 0.05, f"Linearity error for setpoint {p}"
        print(f"  Target: {expected_pct:5.1f}% | Measured: {measured_pct:5.2f}% | Error: {abs(measured_pct-expected_pct):.3f}%")
    print(" [PASS] Linearity verified within theoretical bounds.")


def test_multizone_interleaving():
    print("Running Python simulation: Multi-Zone Anti-Coincidence Interleaving...")
    for p in (100, 250, 333, 400, 500):
        mod = TriacModulator()
        mod.set_power(0, p)
        mod.set_power(1, p)
        coincident = 0
        N = 10000
        for _ in range(N * 2):
            g = mod.step_zcd()
            if mod.polarity == 1:
                if g[0] and g[1]:
                    coincident += 1
                if p == 500:
                    assert (int(g[0]) + int(g[1])) == 1, "Aggregate ripple at 50%+50%!"
        assert coincident == 0, f"Coincident firing at P={p}"
    print(" [PASS] 0 coincident cycles for P0=P1<=50%, 0 aggregate ripple at 50%+50%.")


if __name__ == "__main__":
    test_dc_bias()
    test_linearity()
    test_multizone_interleaving()
    print("All Python simulation tests passed successfully!")
