# GitHub TRIAC Drive & Phase-Angle Control Code: Comprehensive Report

## 1. Executive Summary

This report analyzes open-source TRIAC drive, AC phase-angle control, and AC dimmer software repositories across GitHub. 

TRIAC control firmware is primarily categorized into four paradigms:
1. **Leading-Edge Phase-Cut Control (Phase-Angle Firing):** The standard mechanism for dimming incandescent/dimmable LED lighting, heating regulation, and open-loop universal AC motor speed control.
2. **Burst Firing / Integral Cycle Switching (Bresenham Cycle Skipping):** Full AC half-cycle or whole-cycle distribution using Bresenham or delta-sigma algorithms to evenly space conduction cycles at zero-crossings, eliminating switching EMI/RFI and reducing power grid flicker.
3. **Closed-Loop Motor Speed Control (Universal AC Motors):** Zero-crossing phase control coupled with a closed-loop PID controller reading feedback from a tachogenerator or Hall-effect sensor (e.g., washing machine and power tool motors).
4. **Inductive Load Firing (Pulse-Train Gate Firing):** High-frequency gate pulse trains or extended gate drive bursts to guarantee that the load current exceeds the TRIAC latching current ($I_L$) when voltage and current are out of phase.

---

## 2. Directory of Key GitHub Repositories

### A. ESP32 & ESP-IDF (High Performance & IoT)

On the ESP32, naive implementations using software delays or `delayMicroseconds()` suffer severe flickering caused by FreeRTOS task switching and Wi-Fi/Bluetooth interrupt jitter. High-grade libraries use hardware timer groups (`esp_timer` or `timer_group`), interrupt handlers pinned to IRAM (`IRAM_ATTR`), and direct register manipulation.

| Repository | Author / Organization | Framework | Key Highlights |
| :--- | :--- | :--- | :--- |
| **[rbdimmerESP32](https://github.com/robotdyn-dimmer/rbdimmerESP32)** | `robotdyn-dimmer` | Arduino & ESP-IDF | Multi-channel, hardware timer driven, zero-crossing noise gating/filtering, Home Assistant compatible. |
| **[MycilaDimmer](https://github.com/mathieucarbou/MycilaDimmer)** | `mathieucarbou` | ESP-IDF / Arduino | Modern, polymorphic C++ API, IRAM-safe, zero-jitter multi-channel dimming engine. |
| **[Esp32Dimmer](https://github.com/pmarchini/Esp32Dimmer)** | `pmarchini` | Pure ESP-IDF | Native ESP-IDF FreeRTOS implementation using ESP timer groups and GPIO interrupts without Arduino overhead. |
| **[esphome (`ac_dimmer`)](https://github.com/esphome/esphome/tree/dev/esphome/components/ac_dimmer)** | `esphome` | ESPHome / ESP-IDF | Built-in smart home component supporting leading pulse, trailing pulse, and multi-channel dimmers. |

#### Architectural Profile: `rbdimmerESP32`
* Uses hardware timer interrupt service routines flagged with `IRAM_ATTR` to bypass flash cache misses during Wi-Fi transmissions.
* Implements a state machine for multi-phase and multi-channel synchronization off a shared zero-crossing detector.
* Includes adaptive frequency detection (50 Hz vs 60 Hz).

---

### B. Arduino AVR & General Arduino (ATmega328P / ATmega2560 / SAMD)

| Repository | Author / Organization | Target Microcontroller | Key Highlights |
| :--- | :--- | :--- | :--- |
| **[RBDDimmer](https://github.com/RobotDynOfficial/RBDDimmer)** | `RobotDynOfficial` | AVR, SAMD, ESP8266, STM32 | The most widely cloned/forked AC dimmer library. Supports hardware timer interrupts and both leading/trailing mode modules. |
| **[Dimmable-Light-Arduino](https://github.com/fabiuz7/Dimmable-Light-Arduino)** | `fabiuz7` | Universal Arduino | Highly refined timer interrupt driver designed for multi-channel smooth fading and logarithmic brightness curves. |
| **[TriacDimmer](https://github.com/AJMansfield/TriacDimmer)** | `AJMansfield` | ATmega328P (Uno/Nano) | Leverages AVR 16-bit Timer1 directly in hardware, freeing the CPU from timing loops and eliminating flicker. |
| **[Dimmer](https://github.com/circuitar/Dimmer)** | `circuitar` | Arduino | Clean library architecture for independent multi-TRIAC control off a single shared zero-crossing input. |
| **[AC-Phase-Control](https://github.com/chayanforyou/AC-Phase-Control)** | `chayanforyou` | Arduino | Minimalist reference implementation with complete circuit schematics (4N25 + MOC3021 + BT136). |

#### Architectural Profile: `Dimmable-Light-Arduino`
* Handles up to 8 independent channels on standard AVR chips.
* Re-arms Timer interrupts dynamically according to the channel with the next earliest firing angle.
* Provides non-linear mapping tables to compensate for human eye response and AC sinusoidal power distribution.

---

### C. STM32 & Industrial Microcontrollers

STM32 implementations represent the most CPU-efficient approach by leveraging timer hardware peripherals:

| Repository | Author / Organization | Framework | Key Highlights |
| :--- | :--- | :--- | :--- |
| **[STM32_Proteus_PhaseAngle_Triac_Dimmer](https://github.com/muratdemirtas/STM32_Proteus_PhaseAngle_Triac_Dimmer)** | `muratdemirtas` | Keil / STM32F103 | Complete STM32 firmware with Proteus simulation files demonstrating EXTI zero-crossing synchronization. |
| **[TemperatureControllerMCU](https://github.com/yongxianan/TemperatureControllerMCU)** | `yongxianan` | STM32 / FreeRTOS | Industrial PID temperature controller utilizing STM32 Timer Output Compare mode for exact TRIAC firing angles. |

#### STMicroelectronics Hardware Architecture (AN392 / AN308 compliant):
1. **Zero-Crossing Input:** Connected to an External Interrupt line (EXTI) or a Timer Slave Mode Reset input (`TIM_SMCR_SMS`).
2. **Timer in One-Pulse Mode (OPM):** The timer counts up to the firing delay; when reached, the hardware Output Compare pin fires the gate trigger pulse without software intervention.
3. **Zero CPU Overhead:** The core microcontroller CPU is not interrupted until after the pulse has already been dispatched.

---

### D. Universal Motor Speed Controllers (Closed-Loop PID)

Universal motors (series-wound AC/DC motors used in washing machines, routers, and power tools) experience drastic RPM drops under load if driven open-loop.

| Repository | Author / Organization | Description |
| :--- | :--- | :--- |
| **[Universal-Motor-Controller](https://github.com/teo666/Universal-Motor-Controller)** | `teo666` | Arduino/ATmega328P closed-loop speed controller for washing machine universal motors. Reads AC tachogenerator feedback via input capture and runs a PID loop modulating TRIAC phase angle. Replaces obsolete TDA1085 ICs. |
| **[TriacControl](https://github.com/profdc9/TriacControl)** | `profdc9` | Hardware & firmware circuit for converting a low-voltage analog or PWM input to phase-angle TRIAC firing. |

#### Architectural Profile: `Universal-Motor-Controller (teo666)`
* **Feedback Mechanism:** Tachogenerator sine waves are converted into square pulses using an optocoupler/transistor and measured via Timer Input Capture.
* **Control Loop:** A high-speed digital PID calculation adjusts the firing delay ($\alpha$) every half-cycle or multiple half-cycles.
* **Soft-Start & Safety:** Soft-start ramps avoid tripping circuit breakers due to high inrush currents, and stall detection cuts power if tachometer pulses cease.

---

### E. Dedicated Coprocessors & Communication-Linked Drivers

| Repository | Author / Organization | Description |
| :--- | :--- | :--- |
### F. Bresenham Cycle-Skipping & Burst Firing Repositories

| Repository | Author / Organization | Target Platform | Description & Key Features |
| :--- | :--- | :--- | :--- |
| **[bresenham-triac-driver](https://github.com/biletnikov/bresenham-triac-driver)** | `biletnikov` | Arduino (AVR) | Specifically created to manage high-power AC loads (e.g., 2–4 kW heaters) without electromagnetic interference (EMI). Applies Bresenham's raster line algorithm to distribute ON half-cycles uniformly across time. |
| **[MycilaDimmer](https://github.com/mathieucarbou/MycilaDimmer)** | `mathieucarbou` | ESP32 (ESP-IDF/Arduino) | Implements a polymorphic "First-Order Delta-Sigma Modulator (Bresenham's)" mode alongside traditional phase control for flicker-reduced zero-crossing switching. |
| **[GyverDimmer](https://github.com/GyverLibs/GyverDimmer)** | `AlexGyver` | Arduino / AVR / ESP | Popular multi-mode library featuring both phase-angle control (`DIMMER_PHASE`) and Bresenham cycle-skipping (`DIMMER_BRESENHAM`). |
| **[Mk2_PV_Router](https://github.com/openenergymonitor/Mk2_PV_Router)** | `Robin Emley / OpenEnergyMonitor` | Arduino / ATmega328P | Industry-standard open-source solar energy diverter using integral cycle Bresenham switching to modulate water immersion heaters to within a single AC cycle without tripping utility meters. |

---


## 3. Core Software Architectures & Firing Patterns

### 1. Timing Sequence: Leading-Edge Phase Control

```text
AC Mains Voltage:    ____/‾‾\____/‾‾\____
Zero-Cross Pulse:    ____|_______|_______  (GPIO / EXTI Interrupt)
                         |<- α ->|
Gate Trigger Pulse:  ____________|~~|____  (10-30 µs pulse)
TRIAC Conduction:                |======|  (Latches until AC voltage crosses 0)
```

### 2. High-Efficiency Firing Routine (Pseudo-C)

```c
#include <stdint.h>

#define MAINS_50HZ_HALF_PERIOD_US  10000
#define MIN_FIRE_DELAY_US            500
#define MAX_FIRE_DELAY_US           9500
#define GATE_PULSE_WIDTH_US           20

static volatile uint32_t g_fire_delay_us = 0;
static volatile uint8_t  g_power_percent = 0;

// 1. External Interrupt: Zero-Cross Signal (Rising or Falling edge)
void IRAM_ATTR zero_cross_isr(void) {
    hardware_timer_stop();
    
    if (g_power_percent == 0) {
        set_triac_gate_low();
        return;
    }
    
    if (g_power_percent >= 100) {
        set_triac_gate_high();
        return;
    }
    
    // Arm timer for the phase delay
    hardware_timer_set_timeout(g_fire_delay_us);
    hardware_timer_start();
}

// 2. Hardware Timer Interrupt: Phase Delay Expired
void IRAM_ATTR timer_fire_isr(void) {
    set_triac_gate_high();
    // For short-pulse trigger: 10-30 us is sufficient to latch standard TRIACs
    delay_micros_exact(GATE_PULSE_WIDTH_US);
    set_triac_gate_low();
}
```

### 3. Bresenham Cycle-Skipping Algorithm (Zero-Crossing Firing)

Unlike phase-angle control, Bresenham switching fires **only at the zero-cross point** for full half-cycles (or full cycles), eliminating $dV/dt$ switching noise and RF interference:

```c
#include <stdint.h>

#define MAX_POWER_SCALE  100  // Power setpoint resolution: 0 to 100%

static volatile int32_t g_target_power = 40; // Target power = 40%
static volatile int32_t g_bresenham_accumulator = 0;

// Called on every Zero-Cross interrupt (every 10ms for 50Hz mains)
void IRAM_ATTR bresenham_zero_cross_isr(void) {
    if (g_target_power <= 0) {
        set_triac_gate_low();
        g_bresenham_accumulator = 0;
        return;
    }
    
    if (g_target_power >= MAX_POWER_SCALE) {
        set_triac_gate_high();
        return;
    }
    
    // Bresenham 1D raster line / delta-sigma accumulation
    g_bresenham_accumulator += g_target_power;
    
    if (g_bresenham_accumulator >= MAX_POWER_SCALE) {
        g_bresenham_accumulator -= MAX_POWER_SCALE;
        // Fire TRIAC immediately at zero cross for this entire half-period
        set_triac_gate_high();
    } else {
        // Skip this half-period (TRIAC naturally turns off as AC current drops to zero)
        set_triac_gate_low();
    }
}
```

---


## 4. Key Firmware Engineering Challenges & Solutions

### A. Power Linearization ($V_{RMS}$ Correction)
The relationship between firing angle $\alpha$ and delivered RMS voltage $V_{RMS}$ is non-linear:
$$V_{RMS}(\alpha) = V_{in} \sqrt{\frac{1}{\pi} \left( \pi - \alpha + \frac{\sin(2\alpha)}{2} \right)}$$

* **Naïve approach:** Linear delay scaling produces large dead-zones at low and high ends, and hyper-sensitive control around 50%.
* **Best practice (LUT):** Precompute a 100-entry Look-Up Table (LUT) mapping target power $0{-}100\%$ to firing delay in microseconds.

### B. Inductive Loads (Motors, Transformers)
* Current lags voltage by phase angle $\phi = \arctan(\omega L / R)$.
* At the moment of firing, the voltage may be non-zero, but the current starts rising from zero. If the gate pulse terminates before current reaches the **Latching Current** ($I_L$), the TRIAC turns off immediately.
* **Solution:** 
  1. Use **pulse-train triggering** (e.g., $10\,\text{kHz}$ pulse burst from firing angle until zero cross).
  2. Maintain gate drive high until current confirmation or until next zero-crossing.
  3. Use snubber circuits ($R=39\,\Omega$, $C=0.01\,\mu\text{F}$) or modern **Snubberless / Alternistor TRIACs** (e.g., BTA16-800BW) which have high $(dI/dt)_c$ and $(dV/dt)_c$ commutating limits.

### C. Zero-Cross Debouncing / Blanking Window
AC line noise and optocoupler saturation artifacts can trigger false interrupts near the zero-crossing.
* **Solution:** When a zero-cross interrupt occurs, mask/disable the interrupt for a blanking period (e.g., $6{,}000\,\mu\text{s}$ for a $10{,}000\,\mu\text{s}$ half-cycle) before re-arming.

---

## 5. Hardware Interface Reference

```text
[ AC Line / Live ] ────┬────────[ Load ]────────┐
                       │                        │
                 [47k 2W Res]               [MT2 Pin]
                       │                     ┌─────┐
                 [ Bridge / ZCD ]            │TRIAC│
                       │                     └─────┘
                 [ Optocoupler ]            [MT1 Pin]─── [ Neutral ]
                 (PC814 / 4N25)                 │
                       │                   [Gate Pin]
                 [ ZCD Signal ]                 │
                       │                    [360R Res]
                       ▼                        │
                 ┌───────────┐            [Opto-TRIAC]
                 │    MCU    │            (MOC3021 Non-Zero-Cross)
                 │  Trigger  │                  │
                 └─────┬─────┘             [330R Res]
                       │                        │
                       └────────────────────────┘
```

* **Zero-Cross Optocoupler:** PC814 (AC input) or 4N25 / H11AA1.
* **Opto-TRIAC Driver:** Must be **random-phase / non-zero-crossing** (e.g., **MOC3021**, **MOC3023**, **MOC3052**). *Do not use MOC3041 or MOC3063 for phase dimming*, as their built-in zero-cross detection will inhibit phase-cut firing.
* **Power TRIAC:** BTA16-600B/800B, BTA24, or BT136/BT137 (ensure proper quadrant compatibility; Q4 is typically avoided due to higher trigger current requirement).

---

## 6. Recommendations for `EfficientTriacDrive`

1. **For ESP32:** Base the driver architecture on **`mathieucarbou/MycilaDimmer`** or **`robotdyn-dimmer/rbdimmerESP32`**, ensuring timer ISRs are in IRAM.
2. **For STM32:** Use hardware timer Output Compare / One-Pulse Mode synchronized with EXTI to eliminate CPU load.
3. **For AC Motors:** Refer to **`teo666/Universal-Motor-Controller`** for closed-loop PID control and tachometer signal processing.
