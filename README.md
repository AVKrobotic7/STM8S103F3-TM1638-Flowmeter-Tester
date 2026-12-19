# STM8S103F3-TM1638-Flowmeter-Tester


**STM8S103F3-TM1638-Flowmeter-Tester** is a compact, standalone diagnostic tester and pulse counter for water and air Hall-effect flow sensors built on the **STM8S103F3P6** microcontroller and a **TM1638** 8-digit 7-segment display and keypad module.

Upon power-up, the device performs a visual segment self-test by scrolling the **`AVHROB0tiCS GENA 2026`** banner across all 8 digits, then enters a continuous real-time measurement loop:
* **Left 4 Digits (`0000`–`9999`):** Real-time flow frequency in **pulses per minute (`pulses/min`)**, updated every 1.0 second.
* **Right 4 Digits (`0000`–`9999`):** Cumulative **total pulse counter (`Total Pulses`)** incremented on every falling edge.
* **Key `S1` on TM1638:** Instantaneously resets both the cumulative counter and current flow rate to `0000 0000` without rebooting the MCU.

---
## 📸 Hardware Prototype Photos

| Hardware Setup & Display | Wiring & Flowmeter Connection |
| :---: | :---: |
| ![Board Photo 1](docs/board1.jpg) | ![Board Photo 2](docs/board2.jpg) |

---

## 🏗 System Architecture Diagram

```mermaid
flowchart TD
    subgraph SENSOR ["Flowmeter Sensor (Water / Air)"]
        S_OUT["Hall-Effect Pulse Output<br/>+5V | GND | OUT (1 → 0)"]
    end

    subgraph MCU ["STM8S103F3P6 MCU (16 MHz HSI)"]
        direction LR
        P1["1. Boot Self-Test Scroll<br/>'AVHROB0tiCS GENA 2026'"]
        P2["2. 1.0s Window (timer_loop=195)<br/>PC6 Edge Detect → rate = pps * 60"]
        P3["3. Bit-Bang TM1638 Driver<br/>Cmd 0x40 + 0xC0 | Brightness 0x8F"]
        P4["4. Bus Turnaround Key Scan<br/>Cmd 0x42 → PC3 Input → S1 Reset"]
        P1 --> P2 --> P3 --> P4
    end

    subgraph TM1638 ["TM1638 Display & Keypad Module"]
        direction LR
        DISP["8-Digit 7-Segment LED<br/>Left: 0360 (pulses/min)<br/>Right: 1248 (Total Pulses)"]
        KEYS["8x Tactile Keypad<br/>[S1] Instant Counter Reset"]
    end

    S_OUT -->|"PC6 (Input Pull-Up)"| P2
    P3 -->|"PD3 (STB)"| DISP
    P3 -->|"PD2 (CLK)"| DISP
    P4 <-->|"PC3 (DIO In/Out)"| KEYS
```


---

## 🔌 Hardware Architecture & Pinout

The system uses a clean, three-module architecture powered from a common **+5V DC** rail (the onboard `AMS1117-3.3` regulator on the STM8S103F3 Nano board powers the MCU core, while the `+5V` rail drives the **TM1638** display module and the Hall-effect flowmeter sensor):

| Module | Module Pin | STM8S103F3 Pin | GPIO Register Mode | Function |
| :--- | :--- | :--- | :--- | :--- |
| **TM1638 Module** | `STB` (Strobe) | **`PD3`** | Output Push-Pull (`DDR=1, CR1=1`) | Chip select / Strobe line |
| **TM1638 Module** | `CLK` (Clock) | **`PD2`** | Output Push-Pull (`DDR=1, CR1=1`) | Serial shift clock line |
| **TM1638 Module** | `DIO` (Data I/O) | **`PC3`** | Dynamic (`DDR=1` Out / `DDR=0` In) | Bidirectional data & keypad scan line |
| **Flow Sensor** | `OUT` (Signal) | **`PC6`** | Input Pull-Up (`DDR=0, CR1=1`) | Hall sensor pulse input (falling edge `1 -> 0`) |
| **Power Supply** | `VCC` / `GND` | `+5V` / `GND` | Power Rails | Shared +5V supply and common ground |

---

## ⚙️ STM8CubeMX Project Configuration

Although the production firmware (`main.c`) uses direct register manipulation (`CLK->CKDIVR`, `GPIOD->ODR`, `GPIOC->IDR`) to maximize performance within the `8 KB Flash / 1 KB RAM` budget, the baseline hardware setup in **STM8CubeMX** is configured as follows:

1. **MCU Selection:**
   * Series: `STM8S`, Line: `STM8S103`, Package: `TSSOP20` (**`STM8S103F3P6`**).
2. **Clock Configuration:**
   * Clock Source: Internal RC oscillator **`HSI` (`16 MHz`)**.
   * `HSI Prescaler`: **`/1`** (`CLK->CKDIVR = 0x00`), CPU clock `f_CPU = 16 MHz`, Master clock `f_MASTER = 16 MHz`.
3. **GPIO Configuration (Pinout & Configuration):**
   * **`PD2`** (`TM1638_CLK`): `GPIO_Output`, `Push-Pull`, initial output level `High`.
   * **`PD3`** (`TM1638_STB`): `GPIO_Output`, `Push-Pull`, initial output level `High`.
   * **`PC3`** (`TM1638_DIO`): `GPIO_Output`, `Push-Pull` (dynamically switched to `Input Floating` in firmware when reading keypad bytes via command `0x42`).
   * **`PC6`** (`FLOW_PULSE_IN`): `GPIO_Input` with internal **`Pull-Up`** (`CR1 = 1`) for reliable edge detection with open-collector Hall flow sensors.
4. **Debug Interface (System Core → SYS):**
   * Programming & Debug: **`SWIM`** (`PD1`) for **ST-LINK/V2**.

---

## 💻 Software Architecture (`main.c`)

The firmware is written in bare-metal C (compiled with **Cosmic CXSTM8** inside **ST Visual Develop / STVD**) using pure integer math (zero `float` overhead) for minimal Flash footprint and deterministic loop timing:

1. **Hardware Initialization & Display Self-Test (`tm1638_update_scroll`):**
   * Configures the `16 MHz` HSI clock, initializes ports `PD2`, `PD3`, `PC3`, and `PC6`, and sends TM1638 setup commands for auto-increment addressing (`0x40`) and maximum display brightness (`0x8F`).
   * Scrolls the 32-byte character array `text_map[]` (`"AVHROB0tiCS GENA 2026"`) across all 8 seven-segment digits to verify every LED segment on startup.
2. **Calibrated 1.0-Second Measurement Window (`timer_loop < 195`):**
   * An inner loop of `195` iterations paired with a calibrated `500`-cycle `nop` delay establishes an accurate **1.0-second** sampling window at `16 MHz`.
   * On every iteration, the firmware polls **`PC6`** for a falling-edge transition (`last_pulse_state == 1 && current_state == 0`), incrementing both `total_pulses` and `pulses_per_second`.
3. **Flow Rate Calculation & Dual-Zone Rendering (`tm1638_show_data`):**
   * At the end of each 1.0-second window, instantaneous flow frequency is computed as `current_rate = pulses_per_second * 60` (`pulses/min`).
   * `tm1638_show_data(rate, total)` writes the 4 digits of flow rate into the left TM1638 display registers (`0xC0..0xC6`) and the 4 digits of the cumulative counter into the right registers (`0xC8..0xCE`).
4. **Dynamic `DIO` Bus Turnaround for Keypad Reading (`tm1638_read_keys`):**
   * Once per second, the MCU issues read command `0x42`, switches `PC3` to high-impedance input (`DIO_INPUT()`), clocks in 4 bytes of keypad matrix state, and restores `PC3` to push-pull output (`DIO_OUTPUT()`). Pressing **`S1`** (`keys & 0x01`) resets both counters immediately.

---

## 👨‍💻 Author & Platform

* **Author:** AVKrobotics 
* **Location:** Kyiv, Ukraine
* **Microcontroller:** STMicroelectronics **STM8S103F3P6** (`8 KB Flash`, `1 KB RAM`, `16 MHz HSI`)
* **Display & Keypad:** **TM1638** Module (8× 7-Segment LED + 8× Tactile Keys + 8× LEDs)
* **Release Date:** December 19, 2026
