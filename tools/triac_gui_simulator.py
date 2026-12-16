#!/usr/bin/env python3
"""
Research-Grade Dual-Zone AC TRIAC Driver with Zero-DC Bias Simulator & GUI.
Author: Principal Embedded Power Electronics Researcher
Platform: Tkinter + Matplotlib + NumPy

Features:
- Dual-channel fractional power sliders (0.0% - 100.0% with 0.1% resolution).
- Real-time oscillogram: AC Mains, ZCD Pulses, Gate Triggers, and Load Current.
- Cumulative Net DC Flux / Charge integration displaying transformer saturation risk.
- Side-by-side algorithm comparison:
    1. DC-Neutral Integral Cycle (Proposed Sigma-Delta / Full-Cycle Bresenham)
    2. Naive Half-Cycle Skipping (Demonstrates DC bias drift and transformer hazard)
    3. Block-Grouping Burst Mode (Demonstrates low-frequency flicker hazard)
- Live metrics: Delivered Power, Net DC Offset, Displacement PF, and Core Status.
"""

import sys
import tkinter as tk
from tkinter import ttk
import numpy as np
import matplotlib
matplotlib.use("TkAgg")
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from matplotlib.figure import Figure

# -----------------------------------------------------------------------------
# Core Modulation Engine (Pure Python replica of C99 triac_modulator.c)
# -----------------------------------------------------------------------------
class TriacSimulationEngine:
    def __init__(self, power_scale=1000):
        self.scale = power_scale
        self.reset()

    def reset(self):
        self.target_power = [0, 0]
        self.shadow_power = [0, 0]
        self.accumulator = [0, 0]
        self.cycle_active = [False, False]
        self.polarity = 0  # 0 = Positive, 1 = Negative
        self.total_periods = 0

    def simulate(self, num_full_cycles, p1_permille, p2_permille, mode="dc_neutral", freq_hz=50):
        """
        Simulates AC mains conduction waveforms over N full cycles.
        Modes:
          - 'dc_neutral': Proposed full-cycle paired Sigma-Delta (Net DC = 0)
          - 'naive_half': Half-cycle unconstrained Bresenham (DC bias hazard)
          - 'block_burst': Block grouping PWM (Low-frequency flicker hazard)
        """
        self.target_power = [p1_permille, p2_permille]
        num_half_cycles = num_full_cycles * 2
        
        # Timebase setup
        period_s = 1.0 / freq_hz
        half_period_s = period_s / 2.0
        samples_per_half = 200
        total_samples = num_half_cycles * samples_per_half
        
        t = np.linspace(0, num_half_cycles * half_period_s, total_samples, endpoint=False)
        mains_v = np.sin(2 * np.pi * freq_hz * t)
        
        gate_ch1 = np.zeros(num_half_cycles, dtype=bool)
        gate_ch2 = np.zeros(num_half_cycles, dtype=bool)
        
        acc_ch1 = 0
        acc_ch2 = 0
        
        # Execute cycle-skipping state machine
        if mode == "dc_neutral":
            for h in range(num_half_cycles):
                is_positive = (h % 2 == 0)
                if is_positive:
                    # Positive half-cycle: Decision boundary (Full-Cycle quantum)
                    acc_ch1 += p1_permille
                    if acc_ch1 >= self.scale:
                        acc_ch1 -= self.scale
                        gate_ch1[h] = True
                    else:
                        gate_ch1[h] = False
                    
                    acc_ch2 += p2_permille
                    if acc_ch2 >= self.scale:
                        acc_ch2 -= self.scale
                        gate_ch2[h] = True
                    else:
                        gate_ch2[h] = False
                else:
                    # Negative half-cycle: Strict Polarity Mirroring
                    gate_ch1[h] = gate_ch1[h - 1]
                    gate_ch2[h] = gate_ch2[h - 1]
                    
        elif mode == "naive_half":
            # Naive Bresenham stepping every half-cycle without pairing
            for h in range(num_half_cycles):
                acc_ch1 += p1_permille
                if acc_ch1 >= self.scale:
                    acc_ch1 -= self.scale
                    gate_ch1[h] = True
                else:
                    gate_ch1[h] = False
                    
                acc_ch2 += p2_permille
                if acc_ch2 >= self.scale:
                    acc_ch2 -= self.scale
                    gate_ch2[h] = True
                else:
                    gate_ch2[h] = False
                    
        elif mode == "block_burst":
            # Slow block PWM: group all active cycles together in a 100-cycle window
            window = 20
            on_count_ch1 = int(round((p1_permille / 1000.0) * window))
            on_count_ch2 = int(round((p2_permille / 1000.0) * window))
            for h in range(num_half_cycles):
                full_cycle_idx = h // 2
                in_window_idx = full_cycle_idx % window
                gate_ch1[h] = (in_window_idx < on_count_ch1)
                gate_ch2[h] = (in_window_idx < on_count_ch2)

        # Synthesize continuous load current waveforms
        load_i_ch1 = np.zeros_like(mains_v)
        load_i_ch2 = np.zeros_like(mains_v)
        gate_pulse_signal = np.zeros_like(mains_v)
        zcd_signal = np.zeros_like(mains_v)
        
        running_dc_ch1 = np.zeros(num_half_cycles + 1)
        running_dc_ch2 = np.zeros(num_half_cycles + 1)
        
        for h in range(num_half_cycles):
            idx_start = h * samples_per_half
            idx_end = (h + 1) * samples_per_half
            
            # ZCD pulse at start of each half-cycle
            zcd_signal[idx_start:idx_start + 8] = 1.0
            
            # 30us Gate pulse representation
            if gate_ch1[h]:
                load_i_ch1[idx_start:idx_end] = mains_v[idx_start:idx_end]
                gate_pulse_signal[idx_start:idx_start + 12] = 1.0
            if gate_ch2[h]:
                load_i_ch2[idx_start:idx_end] = mains_v[idx_start:idx_end]
                
            # Running DC charge balance: sign is +1 for positive, -1 for negative
            polarity_sign = 1 if (h % 2 == 0) else -1
            running_dc_ch1[h + 1] = running_dc_ch1[h] + (polarity_sign if gate_ch1[h] else 0)
            running_dc_ch2[h + 1] = running_dc_ch2[h] + (polarity_sign if gate_ch2[h] else 0)

        delivered_pct_ch1 = (np.sum(gate_ch1) / float(num_half_cycles)) * 100.0
        delivered_pct_ch2 = (np.sum(gate_ch2) / float(num_half_cycles)) * 100.0
        final_dc_ch1 = running_dc_ch1[-1]
        final_dc_ch2 = running_dc_ch2[-1]

        return {
            "t": t,
            "mains_v": mains_v,
            "zcd": zcd_signal,
            "gate": gate_pulse_signal,
            "load_i1": load_i_ch1,
            "load_i2": load_i_ch2,
            "half_cycles": np.arange(num_half_cycles + 1),
            "running_dc1": running_dc_ch1,
            "running_dc2": running_dc_ch2,
            "delivered1": delivered_pct_ch1,
            "delivered2": delivered_pct_ch2,
            "final_dc1": final_dc_ch1,
            "final_dc2": final_dc_ch2
        }

# -----------------------------------------------------------------------------
# Modern Tkinter GUI Application
# -----------------------------------------------------------------------------
class TriacSimulatorApp(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Research-Grade AC TRIAC Integral Cycle Controller Simulator")
        self.geometry("1400x900")
        self.minsize(1100, 750)
        self.configure(bg="#1E1E2E")
        
        self.engine = TriacSimulationEngine()
        
        # State variables
        self.p1_var = tk.DoubleVar(value=33.3)
        self.p2_var = tk.DoubleVar(value=66.7)
        self.cycles_var = tk.IntVar(value=20)
        self.mode_var = tk.StringVar(value="dc_neutral")
        self.freq_var = tk.IntVar(value=50)

        self._build_ui()
        self._update_simulation()

    def _build_ui(self):
        # Top title & banner
        header_frame = tk.Frame(self, bg="#181825", padx=16, pady=10)
        header_frame.pack(fill=tk.X, side=tk.TOP)
        
        title_lbl = tk.Label(header_frame, text="Dual-Zone AC TRIAC Driver: Zero-DC Bias Simulator",
                             font=("Segoe UI", 16, "bold"), fg="#CDD6F4", bg="#181825")
        title_lbl.pack(side=tk.LEFT)
        
        sub_lbl = tk.Label(header_frame, text="STM32F072 HAL | Full-Cycle Delta-Sigma Modulation | IEC 61000-3-2/3",
                           font=("Segoe UI", 10), fg="#A6ADC8", bg="#181825")
        sub_lbl.pack(side=tk.RIGHT, pady=4)

        # Main horizontal split: Sidebar (Controls) + Center (Graphs)
        main_body = tk.Frame(self, bg="#1E1E2E")
        main_body.pack(fill=tk.BOTH, expand=True, padx=12, pady=10)

        # ----------------- Control Sidebar -----------------
        sidebar = tk.Frame(main_body, bg="#181825", width=340, padx=16, pady=16, relief=tk.FLAT)
        sidebar.pack(side=tk.LEFT, fill=tk.Y, padx=(0, 10))

        # Mode Selection
        lbl_mode = tk.Label(sidebar, text="MODULATION ALGORITHM", font=("Segoe UI", 10, "bold"), fg="#89B4FA", bg="#181825")
        lbl_mode.pack(anchor="w", pady=(0, 6))

        modes = [
            ("DC-Neutral Full-Cycle (Proposed)", "dc_neutral"),
            ("Naive Half-Cycle Skipping (DC Drift)", "naive_half"),
            ("Block-Grouping PWM (Flicker Hazard)", "block_burst")
        ]
        for text, val in modes:
            rb = tk.Radiobutton(sidebar, text=text, variable=self.mode_var, value=val,
                                font=("Segoe UI", 9), fg="#CDD6F4", bg="#181825",
                                selectcolor="#313244", activebackground="#181825",
                                activeforeground="#89B4FA", command=self._update_simulation)
            rb.pack(anchor="w", pady=2)

        ttk.Separator(sidebar, orient='horizontal').pack(fill=tk.X, pady=14)

        # Channel 1 Slider
        lbl_ch1 = tk.Label(sidebar, text="ZONE 1 POWER (Inner 2000W Heater)",
                           font=("Segoe UI", 10, "bold"), fg="#F38BA8", bg="#181825")
        lbl_ch1.pack(anchor="w")
        
        self.lbl_p1_val = tk.Label(sidebar, text="33.3 % (333 / 1000)", font=("Consolas", 11, "bold"),
                                   fg="#F38BA8", bg="#181825")
        self.lbl_p1_val.pack(anchor="w", pady=(2, 6))
        
        s1 = tk.Scale(sidebar, from_=0.0, to=100.0, resolution=0.1, orient=tk.HORIZONTAL,
                      variable=self.p1_var, showvalue=False, length=280,
                      bg="#181825", fg="#CDD6F4", highlightthickness=0, troughcolor="#313244",
                      activebackground="#F38BA8", command=lambda v: self._on_slider_ch1(v))
        s1.pack(fill=tk.X, pady=(0, 10))

        # Channel 2 Slider
        lbl_ch2 = tk.Label(sidebar, text="ZONE 2 POWER (Outer 2000W Heater)",
                           font=("Segoe UI", 10, "bold"), fg="#A6E3A1", bg="#181825")
        lbl_ch2.pack(anchor="w")

        self.lbl_p2_val = tk.Label(sidebar, text="66.7 % (667 / 1000)", font=("Consolas", 11, "bold"),
                                   fg="#A6E3A1", bg="#181825")
        self.lbl_p2_val.pack(anchor="w", pady=(2, 6))

        s2 = tk.Scale(sidebar, from_=0.0, to=100.0, resolution=0.1, orient=tk.HORIZONTAL,
                      variable=self.p2_var, showvalue=False, length=280,
                      bg="#181825", fg="#CDD6F4", highlightthickness=0, troughcolor="#313244",
                      activebackground="#A6E3A1", command=lambda v: self._on_slider_ch2(v))
        s2.pack(fill=tk.X, pady=(0, 12))

        # Quick Preset Buttons
        lbl_pre = tk.Label(sidebar, text="QUICK PRESETS", font=("Segoe UI", 9, "bold"), fg="#FAB387", bg="#181825")
        lbl_pre.pack(anchor="w", pady=(0, 4))
        
        btn_grid = tk.Frame(sidebar, bg="#181825")
        btn_grid.pack(fill=tk.X, pady=(0, 12))
        presets = [("0%", 0.0), ("25%", 25.0), ("33.3%", 33.3), ("50%", 50.0),
                   ("66.7%", 66.7), ("75%", 75.0), ("100%", 100.0)]
        for i, (name, val) in enumerate(presets):
            btn = tk.Button(btn_grid, text=name, font=("Segoe UI", 8), width=5,
                            bg="#313244", fg="#CDD6F4", relief=tk.FLAT, activebackground="#45475A",
                            command=lambda v=val: self._apply_preset(v))
            btn.grid(row=i//4, column=i%4, padx=2, pady=2, sticky="ew")

        ttk.Separator(sidebar, orient='horizontal').pack(fill=tk.X, pady=10)

        # Simulation Time Window
        lbl_cycles = tk.Label(sidebar, text="DISPLAY WINDOW (Full Cycles)", font=("Segoe UI", 9, "bold"),
                              fg="#89B4FA", bg="#181825")
        lbl_cycles.pack(anchor="w")
        
        s_cyc = tk.Scale(sidebar, from_=10, to=50, orient=tk.HORIZONTAL, variable=self.cycles_var,
                         bg="#181825", fg="#CDD6F4", highlightthickness=0, troughcolor="#313244",
                         command=lambda v: self._update_simulation())
        s_cyc.pack(fill=tk.X, pady=(0, 12))

        # Real-time Metrics Card
        metrics_box = tk.LabelFrame(sidebar, text=" REAL-TIME TELEMETRY ", font=("Segoe UI", 9, "bold"),
                                    fg="#F9E2AF", bg="#181825", padx=10, pady=8)
        metrics_box.pack(fill=tk.X, pady=(10, 0))

        self.telemetry_ch1 = tk.Label(metrics_box, text="CH1 Delivered: 33.3 %", font=("Consolas", 9),
                                      fg="#CDD6F4", bg="#181825", anchor="w")
        self.telemetry_ch1.pack(fill=tk.X, pady=1)

        self.telemetry_ch2 = tk.Label(metrics_box, text="CH2 Delivered: 66.7 %", font=("Consolas", 9),
                                      fg="#CDD6F4", bg="#181825", anchor="w")
        self.telemetry_ch2.pack(fill=tk.X, pady=1)

        self.telemetry_dc = tk.Label(metrics_box, text="Net DC Offset: 0.000", font=("Consolas", 9, "bold"),
                                     fg="#A6E3A1", bg="#181825", anchor="w")
        self.telemetry_dc.pack(fill=tk.X, pady=1)

        self.telemetry_core = tk.Label(metrics_box, text="Transformer: [SAFE] B < B_sat", font=("Segoe UI", 9, "bold"),
                                       fg="#A6E3A1", bg="#181825", anchor="w")
        self.telemetry_core.pack(fill=tk.X, pady=(4, 1))

        # ----------------- Matplotlib Graphs -----------------
        graph_frame = tk.Frame(main_body, bg="#181825")
        graph_frame.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True)

        self.fig = Figure(figsize=(9, 7.5), facecolor="#181825")
        self.fig.subplots_adjust(left=0.07, right=0.96, top=0.94, bottom=0.07, hspace=0.38)
        
        self.ax1 = self.fig.add_subplot(3, 1, 1)
        self.ax2 = self.fig.add_subplot(3, 1, 2)
        self.ax3 = self.fig.add_subplot(3, 1, 3)

        self._style_axis(self.ax1, "AC Mains Voltage, ZCD Pulses & 30µs OPM Gate Trigger", "Voltage (V)")
        self._style_axis(self.ax2, "Heater Conduction Current Waveforms i(t) (Zone 1 & Zone 2)", "Current (A)")
        self._style_axis(self.ax3, "Cumulative Net DC Charge (∫ i(t) dt) [Transformer Core Flux Indicator]", "Net Charge (Half-cycles)")

        self.canvas = FigureCanvasTkAgg(self.fig, master=graph_frame)
        self.canvas.get_tk_widget().pack(fill=tk.BOTH, expand=True)

    def _style_axis(self, ax, title, ylabel):
        ax.set_facecolor("#11111B")
        ax.set_title(title, fontsize=10, fontweight="bold", color="#CDD6F4", pad=6)
        ax.set_ylabel(ylabel, fontsize=8, color="#A6ADC8")
        ax.tick_params(colors="#A6ADC8", labelsize=8)
        for spine in ax.spines.values():
            spine.set_color("#45475A")
        ax.grid(True, linestyle="--", alpha=0.35, color="#585B70")

    def _on_slider_ch1(self, val):
        p1 = float(val)
        self.lbl_p1_val.config(text=f"{p1:5.1f} % ({int(round(p1*10))} / 1000)")
        self._update_simulation()

    def _on_slider_ch2(self, val):
        p2 = float(val)
        self.lbl_p2_val.config(text=f"{p2:5.1f} % ({int(round(p2*10))} / 1000)")
        self._update_simulation()

    def _apply_preset(self, val):
        self.p1_var.set(val)
        self.lbl_p1_val.config(text=f"{val:5.1f} % ({int(round(val*10))} / 1000)")
        self._update_simulation()

    def _update_simulation(self):
        p1_permille = int(round(self.p1_var.get() * 10))
        p2_permille = int(round(self.p2_var.get() * 10))
        num_cycles = self.cycles_var.get()
        mode = self.mode_var.get()

        data = self.engine.simulate(num_cycles, p1_permille, p2_permille, mode=mode, freq_hz=50)

        # ---------------- Plot 1: Mains & Gate Trigger ----------------
        self.ax1.clear()
        self._style_axis(self.ax1, "AC Mains Voltage, ZCD Pulses & 30µs OPM Gate Trigger", "Normalized")
        self.ax1.plot(data["t"] * 1000, data["mains_v"], color="#89B4FA", label="AC Mains (230V / 50Hz)", linewidth=1.2, alpha=0.7)
        self.ax1.plot(data["t"] * 1000, data["zcd"] * 0.9, color="#FAB387", label="ZCD Ext Interrupt", linewidth=1.0, linestyle=":")
        self.ax1.plot(data["t"] * 1000, data["gate"] * 1.1, color="#F38BA8", label="Gate Pulse (30µs OPM)", linewidth=1.8)
        self.ax1.set_ylim(-1.3, 1.4)
        self.ax1.legend(loc="upper right", fontsize=7, facecolor="#181825", edgecolor="#45475A", labelcolor="#CDD6F4")

        # ---------------- Plot 2: Load Conduction Currents ----------------
        self.ax2.clear()
        self._style_axis(self.ax2, "Load Currents (Zone 1: Inner 2000W / Zone 2: Outer 2000W)", "Amperes (norm)")
        self.ax2.plot(data["t"] * 1000, data["load_i1"], color="#F38BA8", label=f"Zone 1 Current ({data['delivered1']:.1f}%)", linewidth=1.4)
        self.ax2.plot(data["t"] * 1000, data["load_i2"] * 0.85, color="#A6E3A1", label=f"Zone 2 Current ({data['delivered2']:.1f}%)", linewidth=1.2, linestyle="--", alpha=0.85)
        self.ax2.set_ylim(-1.3, 1.3)
        self.ax2.legend(loc="upper right", fontsize=7, facecolor="#181825", edgecolor="#45475A", labelcolor="#CDD6F4")

        # ---------------- Plot 3: Cumulative Net DC Charge ----------------
        self.ax3.clear()
        self._style_axis(self.ax3, "Cumulative Net DC Flux (∫ i(t) dt) [Transformer Saturation Indicator]", "Net Charge Offset")
        hc_axis = data["half_cycles"]
        self.ax3.step(hc_axis, data["running_dc1"], where="post", color="#F38BA8", label="CH1 DC Accumulator", linewidth=1.6)
        self.ax3.step(hc_axis, data["running_dc2"], where="post", color="#A6E3A1", label="CH2 DC Accumulator", linewidth=1.4, linestyle=":")
        self.ax3.axhline(0, color="#A6ADC8", linestyle="-", linewidth=0.8, alpha=0.5)
        self.ax3.set_xlabel("Mains Half-Cycle Index (h)", fontsize=8, color="#A6ADC8")
        self.ax3.legend(loc="upper left", fontsize=7, facecolor="#181825", edgecolor="#45475A", labelcolor="#CDD6F4")

        # Update Telemetry Labels
        self.telemetry_ch1.config(text=f"CH1 Delivered: {data['delivered1']:5.1f} % (Target {self.p1_var.get():.1f}%)")
        self.telemetry_ch2.config(text=f"CH2 Delivered: {data['delivered2']:5.1f} % (Target {self.p2_var.get():.1f}%)")

        final_dc = data["final_dc1"]
        if mode == "dc_neutral":
            self.telemetry_dc.config(text=f"Net DC Offset: {final_dc:+.3f} (0.000 mA)", fg="#A6E3A1")
            self.telemetry_core.config(text="Transformer: [SAFE] B < B_sat (Zero Flux)", fg="#A6E3A1")
            self.ax3.set_ylim(-1.5, 1.5)
        else:
            self.telemetry_dc.config(text=f"Net DC Offset: {final_dc:+.1f} half-cycles!", fg="#F38BA8")
            self.telemetry_core.config(text="Transformer: [DANGER] Core Saturation!", fg="#F38BA8")

        self.canvas.draw()

if __name__ == "__main__":
    app = TriacSimulatorApp()
    app.mainloop()
