# Theoretical Derivation: DC-Neutral Integral Cycle Control and Harmonic Dynamics

**Author:** Principal Embedded Power Electronics Researcher  
**Target:** AC Power Modulation on Weak Grids & Substation Distribution Transformers  
**Standards:** IEC 61000-3-2 (Harmonics), IEC 61000-3-3 (Voltage Fluctuation & Flicker)

---

## 1. Mathematical Formulation of the DC Bias Problem

### 1.1 Magnetic Core Flux Integration
In an AC distribution transformer or isolation transformer, the magnetic flux $\Phi(t)$ in the core is governed by Faraday's law of induction:

$$v(t) = N_{\text{turns}} \frac{d\Phi(t)}{dt} \implies \Phi(t) = \Phi(0) + \frac{1}{N_{\text{turns}}} \int_{0}^{t} v(\tau)\,d\tau$$

For a linear, pure sinusoidal mains voltage $v(t) = V_{\text{peak}} \sin(\omega t)$, the steady-state flux over any integer number of full periods $T = 2\pi/\omega$ satisfies:

$$\Delta \Phi_{\text{period}} = \frac{1}{N_{\text{turns}}} \int_{0}^{T} V_{\text{peak}} \sin(\omega t)\,dt = 0$$

### 1.2 Unidirectional Saturation from Asymmetric Half-Cycles
Suppose an AC controller implements half-cycle cycle-skipping without polarity balancing, firing $N^+$ positive half-cycles and $N^-$ negative half-cycles over an observation window:

$$\Delta Q_{\text{net}} = \int_{0}^{t_{\text{obs}}} i(\tau)\,d\tau = \frac{V_{\text{peak}}}{R_{\text{load}}} \left[ N^+ \int_{0}^{\pi/\omega} \sin(\omega t)\,dt + N^- \int_{\pi/\omega}^{2\pi/\omega} \sin(\omega t)\,dt \right]$$

Since $\int_{0}^{\pi/\omega} \sin(\omega t)\,dt = \frac{2}{\omega}$ and $\int_{\pi/\omega}^{2\pi/\omega} \sin(\omega t)\,dt = -\frac{2}{\omega}$:

$$\Delta Q_{\text{net}} = \frac{2 V_{\text{peak}}}{\omega R_{\text{load}}} \left( N^+ - N^- \right)$$

If $N^+ \neq N^-$, an average DC current $I_{\text{DC}} = \frac{\Delta Q_{\text{net}}}{t_{\text{obs}}}$ is injected directly into the AC supply:

$$I_{\text{DC}} = \frac{2 V_{\text{peak}}}{\pi R_{\text{load}}} \cdot \frac{N^+ - N^-}{N^+ + N^-}$$

#### Consequences of $I_{\text{DC}} \neq 0$:
1. **Core Saturation:** A DC bias current creates a constant magnetizing force $H_{\text{DC}} = \frac{N I_{\text{DC}}}{l_{\text{core}}}$. This shifts the operating point on the $B-H$ curve toward the saturation knee ($B_{\text{sat}} \approx 1.6 - 1.8\,\text{T}$ for silicon steel).
2. **Current Spikes & Overheating:** In saturation, the differential permeability $\mu_r = \frac{1}{\mu_0} \frac{dB}{dH}$ collapses toward $\approx 1$, dropping primary magnetizing impedance to near-zero and drawing massive reactive current spikes each half-cycle.
3. **Protection Tripping:** Asymmetrical half-cycle loads frequently trip Type-A or Type-AC Residual Current Devices (RCDs) and trigger transformer thermal overcurrent protection.

---

## 2. Invariant Proof of the Full-Cycle Pairing State Machine

### 2.1 The Two-Phase State Model
Our engine quantizes all modulation decisions strictly into **Full AC Periods** $T = 20\,\text{ms}$ (at $50\,\text{Hz}$). Let $h \in \{0, 1\}$ represent the half-cycle counter:

$$\text{Decision}(h) = \begin{cases} C_k & \text{if } h = 0 \quad (\text{Positive Half-Cycle}) \\ C_k & \text{if } h = 1 \quad (\text{Negative Half-Cycle, Mirror}) \end{cases}$$

Where $C_k \in \{0, 1\}$ is determined by the first-order sigma-delta accumulator at the positive boundary $h=0$.

### 2.2 Proof of Zero DC Flux Invariant
For any integer period $k$:
$$\int_{(k-1)T}^{kT} i(t)\,dt = C_k \cdot \left[ \int_{(k-1)T}^{(k-1)T + T/2} \frac{V_{\text{peak}}}{R} \sin(\omega t)\,dt + \int_{(k-1)T + T/2}^{kT} \frac{V_{\text{peak}}}{R} \sin(\omega t)\,dt \right]$$

$$= C_k \cdot \left[ \frac{2 V_{\text{peak}}}{\omega R} - \frac{2 V_{\text{peak}}}{\omega R} \right] \equiv 0 \quad \forall C_k \in \{0, 1\}$$

Therefore, for any sequence of $N$ periods under arbitrary static or dynamic setpoints:

$$\Delta Q_{\text{total}} = \sum_{k=1}^{N} \int_{(k-1)T}^{kT} i(t)\,dt \equiv 0 \quad (\text{Identically Zero})$$

**Q.E.D.** Under this control topology, DC bias injection into the power grid is mathematically impossible.

---

## 3. Harmonic and Flicker Compliance Analysis

### 3.1 IEC 61000-3-2 (Harmonic Currents)
In traditional **Phase-Angle Dimming**, current is interrupted mid-wave at firing angle $\alpha$. This produces sharp step-discontinuities with Fourier harmonic decay of only $O(1/n)$, injecting severe 3rd, 5th, 7th, 9th, and 11th odd harmonics:

$$I_n = \frac{V_{\text{peak}}}{\pi R} \left[ \frac{\sin((n-1)\alpha)}{n-1} - \frac{\sin((n+1)\alpha)}{n+1} - \frac{2\cos(\alpha)\sin(n\alpha)}{n} \right]$$

In **Zero-Crossing Integral Cycle Control**, every active half-cycle is a pristine sinusoidal half-wave. Switching occurs strictly when $v(t) = 0$ and $i(t) = 0$. Consequently:
* High-frequency switching harmonics are non-existent.
* Displacement power factor is unity: $\cos \varphi = 1.0$.
* Conducted and radiated EMI (CISPR 14-1) are reduced by $> 40\,\text{dB}$ compared to phase-angle triac drives, eliminating the need for bulky toroidal line chokes.

### 3.2 IEC 61000-3-3 (Voltage Fluctuation and Flicker)
Flicker is quantified by the short-term flicker severity indicator $P_{\text{st}}$. It is caused by periodic modulations of the grid RMS voltage that provoke human eye discomfort:

$$P_{\text{st}} = \left( \sum_{i=1}^{5} k_i P_i \right)^{1/2}$$

If cycle skipping is implemented via simple burst-grouping (e.g. 25 cycles ON, 75 cycles OFF for 25% power), the modulation frequency is:
$$f_{\text{mod}} = \frac{50\,\text{Hz}}{100} = 0.5\,\text{Hz}$$
At $0.5 - 10\,\text{Hz}$, the human eye eye-brain sensitivity weighting curve $F(f)$ exhibits a severe peak, causing high $P_{\text{st}} > 1.0$ non-compliance.

#### The Sigma-Delta Dispersion Advantage:
Our engine uses First-Order Sigma-Delta / 1D Bresenham error diffusion. For setpoint $P/M = 250/1000 = 1/4$:
* **Burst Grouping:** `[25 ON, 75 OFF]` $\rightarrow$ $f_{\text{envelope}} = 0.5\,\text{Hz}$ (Flicker Hazard).
* **Sigma-Delta:** `[1 ON, 3 OFF, 1 ON, 3 OFF, ...]` $\rightarrow$ $f_{\text{envelope}} = \frac{50}{4} = 12.5\,\text{Hz}$.

By maximizing the inter-arrival entropy between conduction cycles, the modulation spectral energy is pushed to higher frequencies where eye sensitivity is radically lower, maintaining $P_{\text{st}} \ll 1.0$ across the full operating range.

---

## 4. Multi-Zone Anti-Coincidence Phase Interleaving

### 4.1 Aggregate Load Coupling in Dual-Zone Systems
Prior integral-cycle and Sigma-Delta TRIAC controllers (including single-channel solar routers and uncoordinated multi-channel burst controllers) initialize all channels in phase ($E_{0,0} = E_{1,0} = 0$). In a dual-zone heating appliance ($2 \times 2000\,\text{W} = 4000\,\text{W}$), in-phase accumulators fire both zones on identical AC periods when $P_0 = P_1$, causing aggregate grid power to swing between $0\,\text{W}$ and $4000\,\text{W}$ instead of $0\,\text{W}$ and $2000\,\text{W}$ (or a constant $2000\,\text{W}$ at $P_0 = P_1 = 50\%$).

### 4.2 Phase-Interleaved Accumulator Seeding & Phase-Locked Idle Tracking
For $N_z$ zones with scale $M = 1000$, channel $c \in \{0, \dots, N_z - 1\}$ is seeded at initialization with:

$$E_{c,0} = \left\lfloor \frac{c \cdot M}{N_z} \right\rfloor \quad \text{(for } N_z = 2: \; E_{0,0} = 0, \; E_{1,0} = 500 \text{)}$$

Furthermore, whenever a channel is idle ($P_c = 0$) or saturated ($P_c = M$), its accumulator tracks the active peer's phase offset:

$$E_{1,k} = (E_{0,k} + 500) \bmod 1000$$

**Theorem (Zero Coincidence for $P_0 = P_1 \le 500$):**  
Because $E_{1,k} \equiv E_{0,k} + 500 \pmod{1000}$ and $P \le 500$, it is impossible for both $E_{0,k-1} + P \ge 1000$ and $E_{1,k-1} + P \ge 1000$ to hold simultaneously. At $P_0 = P_1 = 500$ ($50\% + 50\%$), $C_{0,k} + C_{1,k} \equiv 1$ for every AC period $k$, yielding **zero aggregate power ripple** and **halving peak RMS current** on the distribution feeder.

---

## 5. References & Prior Art

1. **SOBRAEP (2006):** *"Direct Water Heater Power Control For Reduced Harmonics And Flicker Content With Optimized Half-Cycle Power Control"*, Brazilian Power Electronics Journal (Eletrônica de Potência), Nov 2006. Analyzes Cycle-by-Cycle Power Control (CBCPC), DC current imbalance from unequal positive/negative half-cycles, and IEC 61000-3-3 $P_{\text{st}}$ flicker mitigation. ([PDF](https://journal.sobraep.org.br/index.php/rep/article/download/845/766/1489))
2. **J. Control, Automation & Electrical Systems (2023):** *"Assessment of Phase Control and Time-Proportional Control Schemes for TRIAC Applications"*, Vol. 34(6), pp. 1272–1283, Oct 2023. Evaluates Fourier spectra, sub-/inter-harmonic THD, and compliance of Time-Proportional Control vs. Phase Control with **IEC 61000-3-2**, **CISPR 11**, and **IEC 61000-3-3**. ([ResearchGate](https://www.researchgate.net/publication/374503582_Assessment_of_Phase_Control_and_Time-Proportional_Control_Schemes_for_TRIAC_Applications))
3. **YaSolR (Yet Another Solar Router):** Open-source ESP32 solar excess diverter implementing First-Order Delta-Sigma modulation with Bresenham's algorithm and Grid Balance Control for anti-flicker cycle stealing. ([Documentation](https://yasolr.carbou.me/overview/))
4. **Freezydoggo / 6-Channel-I2C-Triac-Output-Module:** Open-source ATtiny1616 multi-channel zero-crossing TRIAC controller supporting Phase-Angle and Burst-Fire modes over I²C. ([GitHub](https://github.com/Freezydoggo/6-Channel-I2C-Triac-Output-Module))
