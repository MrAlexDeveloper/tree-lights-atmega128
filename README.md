# ATmega128 51-LED Xmas Tree Lights & 3D Simulator

A bare-metal AVR C firmware for **ATmega128** driving a 51-LED mini Christmas tree with **51-channel software PWM**, gamma correction, and a non-blocking effect engine — accompanied by a cross-platform **3D OpenGL simulator** built with **Raylib** (Linux & Windows 11).

---

![Xmas Tree Lights Screenshot](tree-lights-01.png)

---

## Hardware Architecture

- **MCU:** Microchip ATmega128 (Internal RC Oscillator @ 8 MHz)
- **LED Layout (51 LEDs total):**
  - **Tree Body:** 5 horizontal levels × 10 LEDs per level (50 LEDs)
  - **Top Star:** 1 dedicated red LED on the apex
- **Wiring Topology:** Direct I/O drive (`MCU Pin -> Current-Limiting Resistor -> LED Anode -> Cathode to GND`) using 51 of the 53 available I/O lines (`PORTA`–`PORTG`).
- **Reserved Pins:** `PG3` and `PG4` are configured as inputs with internal pull-ups for future mode/brightness buttons.

### Recommended Fuse Bits (8 MHz Internal RC, JTAG Disabled)
To ensure glitch-free 244 Hz software PWM across all 51 channels and to free up `PF4`–`PF7` (JTAG pins), program the following fuses:
- **Low Fuse:** `0xE4` (Internal 8 MHz RC oscillator)
- **High Fuse:** `0x58` (JTAG disabled)
- **Extended Fuse:** `0xFF` (ATmega103 compatibility disabled)

---

## Key Firmware Features

- **51-Channel Software PWM:** 64 duty-cycle steps @ ~244 Hz refresh rate driven by `Timer0` ISR (~15 CPU cycles per interrupt).
- **Double Buffering & Sweep Rendering:** Zero-copy atomic buffer swap prevents flickering during frame updates.
- **Dual Gamma Correction LUTs:** Separate perceptual brightness curves for the main tree LEDs (`gamma_tree`) and the red top star (`gamma_red`, accounting for lower forward voltage).
- **Non-Blocking State Machine:** Driven by a 1 ms `Timer1` system tick (`millis()`), completely free of `_delay_ms()` blocking calls.

---

## Lighting Effects (8 Modes)

1. **Smooth Twinkle (Fireflies):** Random LEDs ignite sharply and fade out smoothly while the red star breathes softly.
2. **Velvet Chessboard:** Smooth cross-fading between alternating odd/even 3D checkerboard groups.
3. **Level Comets:** Synchronized rotating comets with decaying trails across all 5 levels.
4. **Counter-Rotating Waves:** Even and odd levels spin in opposite directions.
5. **Spiral Climb & Star Climax:** A single comet spirals from the bottom level up to the apex, igniting the red star and triggering a full-tree flash.
6. **Waterfall / Snowfall:** Glowing droplets spawn at the top level and cascade downward with fading trails.
7. **Vertical 3D Radar:** A full-height vertical beam rotates around the tree like a lighthouse.
8. **Bottom-Up Fill:** Droplets fall from the top and accumulate level by level until the entire tree is lit, culminating in the star lighting up.

---

## Repository Structure

```text
atmega128-tree-lights/
├── src/
│   └── main.c              # Non-blocking ATmega128 C firmware (AVR-GCC)
├─ src-helloworld/
│   └── main.c
├─ src-star-fade-in-out/
│   └── main.c
├── simulator/	            # Cross-platform 3D simulator (C99 + Raylib)
│   ├── src-py
│   ├── src-lnx
│   ├── src-lnx-to_win11
│   └── src-win11
├── LICENSE                 # Dual License (CC BY-NC-SA 4.0 & Commercial)
└── README.md
```

---

## Building the Firmware (AVR-GCC)

```bash
cd firmware
avr-gcc -mmcu=atmega128 -Os -Wall main.c -o firmware.elf
avr-objcopy -O ihex -R .eeprom firmware.elf firmware.hex
avrdude -c usbasp -p m128 -U flash:w:firmware.hex:i
```

---

## Building the 3D Simulator (Raylib)

The 3D simulator shares the exact same `tree[5][10]` framebuffer, gamma tables, and `update_effects()` state machine as the microcontroller firmware.

### Simulator Controls
- **Keys `1` – `8`:** Select effect manually
- **`Space`:** Toggle Auto-Demo / Manual mode
- **`R`:** Toggle camera auto-rotation
- **`C`:** Toggle inner solid cone visibility
- **Mouse Left Button + Drag / Wheel:** Orbit and zoom 3D camera

### Linux (Debian / Ubuntu)
```bash
cd simulator
gcc tree_sim.c -o tree_sim -O2 -Wall -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./tree_sim
```

### Windows 11 (MinGW-w64)
```bat
cd simulator
gcc tree_sim.c -o tree_sim.exe -O2 -Wall -IC:\raylib\include -LC:\raylib\lib -lraylib -lopengl32 -lgdi32 -lwinmm -mwindows -static
tree_sim.exe
```

---

## License & Commercial Use

Copyright (c) 2026 **Lekhtin / UncleAlexDev**. All rights reserved.

This project is distributed under a **Dual License**:

1. **Non-Commercial Use (Free):** Licensed under the **Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0)**. You are free to share, modify, and build this project for personal, hobby, or educational purposes, provided you give appropriate credit to the original author and distribute any derivatives under the same license.

2. **Commercial Use (Paid License Required):** Any commercial use, manufacturing, distribution, or sale of hardware/software incorporating this Work (in whole or in part) is **strictly prohibited** without prior written notification and the acquisition of a separate **Commercial License / IP rights agreement** from the author.

For commercial licensing inquiries, please contact: `avl.mail.post@gmail.com`
