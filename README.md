# STM8S103F3-TM1638-Flowmeter-Tester


**STM8S103F3-TM1638-Flowmeter-Tester** is a compact, standalone diagnostic tester and pulse counter for water and air Hall-effect flow sensors built on the **STM8S103F3P6** microcontroller and a **TM1638** 8-digit 7-segment display and keypad module.

Upon power-up, the device performs a visual segment self-test by scrolling the **`AVHROB0tiCS GENA 2026`** banner across all 8 digits, then enters a continuous real-time measurement loop:
* **Left 4 Digits (`0000`–`9999`):** Real-time flow frequency in **pulses per minute (`pulses/min`)**, updated every 1.0 second.
* **Right 4 Digits (`0000`–`9999`):** Cumulative **total pulse counter (`Total Pulses`)** incremented on every falling edge.
* **Key `S1` on TM1638:** Instantaneously resets both the cumulative counter and current flow rate to `0000 0000` without rebooting the MCU.

---

## 🏗 System Architecture Diagram 

<svg xmlns="http://w3.org" viewBox="0 0 920 460" width="920" height="460">
  <defs>
    <style>
      .bg { fill: #0d1117; }
      .panel { fill: #161b22; stroke: #30363d; stroke-width: 2; rx: 10; }
      .box-sensor { fill: #1f2937; stroke: #38bdf8; stroke-width: 2; rx: 8; }
      .box-mcu { fill: #1e1b4b; stroke: #818cf8; stroke-width: 2.5; rx: 10; }
      .box-tm { fill: #14261c; stroke: #34d399; stroke-width: 2; rx: 8; }
      .box-sw { fill: #27201c; stroke: #fbbf24; stroke-width: 1.5; rx: 6; }
      .title { fill: #f0f6fc; font-family: 'Segoe UI', Arial, sans-serif; font-size: 18px; font-weight: bold; }
      .subtitle { fill: #8b949e; font-family: 'Segoe UI', Arial, sans-serif; font-size: 12px; }
      .hdr { fill: #ffffff; font-family: 'Segoe UI', Arial, sans-serif; font-size: 14px; font-weight: bold; }
      .txt { fill: #c9d1d9; font-family: 'Consolas', monospace; font-size: 12px; }
      .pin { fill: #58a6ff; font-family: 'Consolas', monospace; font-size: 12px; font-weight: bold; }
      .seg-box { fill: #090d16; stroke: #34d399; stroke-width: 1.5; rx: 4; }
      .seg-left { fill: #38bdf8; font-family: 'Consolas', monospace; font-size: 20px; font-weight: bold; }
      .seg-right { fill: #34d399; font-family: 'Consolas', monospace; font-size: 20px; font-weight: bold; }
      .line-pulse { stroke: #38bdf8; stroke-width: 2.5; fill: none; marker-end: url(#arrow-blue); }
      .line-spi { stroke: #34d399; stroke-width: 2.2; fill: none; marker-end: url(#arrow-green); }
      .line-bi { stroke: #fbbf24; stroke-width: 2.2; fill: none; marker-start: url(#arrow-yellow-rev); marker-end: url(#arrow-yellow); }
    </style>
    <marker id="arrow-blue" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse">
      <path d="M 0 1 L 10 5 L 0 9 z" fill="#38bdf8"/>
    </marker>
    <marker id="arrow-green" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse">
      <path d="M 0 1 L 10 5 L 0 9 z" fill="#34d399"/>
    </marker>
    <marker id="arrow-yellow" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse">
      <path d="M 0 1 L 10 5 L 0 9 z" fill="#fbbf24"/>
    </marker>
    <marker id="arrow-yellow-rev" viewBox="0 0 10 10" refX="2" refY="5" markerWidth="6" markerHeight="6" orient="auto">
      <path d="M 10 1 L 0 5 L 10 9 z" fill="#fbbf24"/>
    </marker>
  </defs>

  <!-- Background -->
  <rect class="bg" width="920" height="460"/>

  <!-- Header -->
  <text x="28" y="34" class="title">STM8S103F3 + TM1638 Flowmeter Tester — Hardware &amp; Software Architecture</text>
  <text x="28" y="54" class="subtitle">AVKrobotics (2026) | 16 MHz HSI Bare-Metal C | Real-Time Flow Rate (pulses/min) &amp; Total Pulse Counter</text>

  <!-- Left Block: Flowmeter Sensor -->
  <rect class="box-sensor" x="28" y="90" width="220" height="165"/>
  <text x="44" y="116" class="hdr">FLOWMETER SENSOR</text>
  <text x="44" y="135" class="subtitle">Water / Air Hall-Effect</text>
  <line x1="44" y1="145" x2="232" y2="145" stroke="#374151" stroke-width="1"/>
  <text x="44" y="168" class="txt">• VCC: +5V DC</text>
  <text x="44" y="188" class="txt">• GND: Common Ground</text>
  <text x="44" y="208" class="pin">• OUT: Square Pulses</text>
  <text x="44" y="232" class="subtitle">Falling-edge trigger (1 → 0)</text>

  <!-- Center Block: STM8S103F3 MCU -->
  <rect class="box-mcu" x="320" y="78" width="280" height="350"/>
  <text x="342" y="105" class="hdr">STM8S103F3P6 MCU</text>
  <text x="342" y="124" class="subtitle">8-Bit Core @ 16 MHz HSI | 8KB Flash / 1KB RAM</text>

  <!-- Software Pipeline inside MCU -->
  <rect class="box-sw" x="338" y="138" width="244" height="54"/>
  <text x="350" y="158" class="txt" fill="#fbbf24">1. Boot Self-Test Scroll</text>
  <text x="350" y="177" class="subtitle">"AVHROB0tiCS GENA 2026" (32 steps)</text>

  <rect class="box-sw" x="338" y="202" width="244" height="68"/>
  <text x="350" y="222" class="txt" fill="#38bdf8">2. 1.0s Measurement Window</text>
  <text x="350" y="240" class="subtitle">timer_loop (195) + PC6 Edge Detect</text>
  <text x="350" y="257" class="txt">rate = pulses_per_sec * 60</text>

  <rect class="box-sw" x="338" y="280" width="244" height="64"/>
  <text x="350" y="300" class="txt" fill="#34d399">3. Bit-Bang TM1638 Driver</text>
  <text x="350" y="318" class="subtitle">Cmd 0x40 (Auto-Inc) + 0xC0 (Addr)</text>
  <text x="350" y="334" class="subtitle">Brightness: 0x8F (Max)</text>

  <rect class="box-sw" x="338" y="354" width="244" height="58"/>
  <text x="350" y="374" class="txt" fill="#f87171">4. Bus Turnaround Key Scan</text>
  <text x="350" y="392" class="subtitle">Cmd 0x42 → PC3 Input → S1 Reset</text>

  <!-- Right Block: TM1638 Display & Keypad -->
  <rect class="box-tm" x="672" y="78" width="220" height="350"/>
  <text x="690" y="105" class="hdr">TM1638 MODULE</text>
  <text x="690" y="124" class="subtitle">8-Digit 7-Seg + 8 Keys + 8 LEDs</text>

  <!-- 8-Digit Display Preview -->
  <rect class="seg-box" x="688" y="140" width="188" height="58"/>
  <text x="698" y="172" class="seg-left">0360</text>
  <text x="786" y="172" class="seg-right">1248</text>
  <text x="696" y="190" class="subtitle">pulses/min</text>
  <text x="790" y="190" class="subtitle">total cnt</text>

  <!-- Keypad Preview -->
  <rect class="seg-box" x="688" y="214" width="188" height="74"/>
  <text x="698" y="236" class="txt" fill="#fbbf24">[S1] RESET COUNTER</text>
  <text x="698" y="256" class="subtitle">Clears rate &amp; total to 0000</text>
  <text x="698" y="274" class="subtitle">[S2..S8] Reserved / Expansion</text>

  <!-- Pinout Summary inside TM1638 -->
  <text x="690" y="316" class="hdr">Bus Interface (5V)</text>
  <text x="690" y="338" class="pin">STB  ← PD3 (Strobe)</text>
  <text x="690" y="360" class="pin">CLK  ← PD2 (Clock)</text>
  <text x="690" y="382" class="pin">DIO  ↔ PC3 (Data I/O)</text>
  <text x="690" y="406" class="subtitle">SWIM Debug: PD1 (ST-LINK)</text>

  <!-- Connections / Arrows -->
  <path class="line-pulse" d="M 248 204 L 316 204"/>
  <text x="255" y="196" class="pin">PC6</text>

  <path class="line-spi" d="M 600 165 L 668 165"/>
  <text x="610" y="157" class="pin">PD3 STB</text>

  <path class="line-spi" d="M 600 235 L 668 235"/>
  <text x="610" y="227" class="pin">PD2 CLK</text>

  <path class="line-bi" d="M 604 375 L 668 375"/>
  <text x="608" y="365" class="pin">PC3 DIO</text>
</svg>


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
