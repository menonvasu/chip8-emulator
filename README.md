# CHIP-8 Emulator

A 1977 COSMAC VIP CHIP-8 emulator and interactive debugger written in modern C++20, featuring OpenGL rendering, real-time square-wave audio synthesis, and an integrated Dear ImGui CPU Inspector.

![Gameplay and Live CPU Inspector](assets/demo.png)

---

## Features

- **Full 35-Opcode Interpreter:** Implemented via a function-pointer dispatch table (`0x0`–`0xF` primary and sub-tables) for O(1) instruction decoding.
- **1977 COSMAC VIP Hardware:** Faithfully implements original RCA COSMAC VIP quirks rather than 1990s SUPER-CHIP modifications, achieving a 100% pass rate across all applicable tests in the [Timendus CHIP-8 Test Suite](https://github.com/Timendus/chip8-test-suite).
- **Live Dear ImGui CPU Inspector:**
  - Real-time hex & decimal readout of registers `V0`–`VF`, Index (`I`), Program Counter (`PC`), Stack Pointer (`SP`), current `Opcode`, `Delay Timer`, and `Sound Timer`.
  - Execution controls for Pause / Resume, single-instruction Step, Reset, and live Cycle Delay (ms) adjustment.
- **Hardware-Accelerated Display:** Renders the 64 x 32 monochrome framebuffer via custom OpenGL vertex/fragment shaders and nearest-neighbor texture upscaling (`GLAD` + `GLFW`).
- **Real-Time Audio Synthesis:** Synthesizes a 440 Hz square wave via `miniaudio` driven by a decoupled 60 Hz timer loop.

---

## Architecture & Design Decisions

### 1. Decoupled CPU & 60 Hz Timer Clocking
Rather than locking CPU execution to the host monitor's refresh rate, the main loop decouples instruction execution from the 60 Hz `Delay Timer` and `Sound Timer` decrement tick. This prevents game physics and audio durations from drifting when the user adjusts the CPU cycle delay at runtime.

### 2. COSMAC VIP vs. Cowgod Reference Quirks
Cowgod's cited 1997 technical reference documents HP-48 SUPER-CHIP behavior rather than the original 1977 RCA COSMAC VIP hardware. To ensure strict compatibility with classic CHIP-8 software, this emulator implements authentic COSMAC VIP behavior:
- **Bit Shifts (`8xy6` / `8xyE`):** Copies `Vy` into `Vx` prior to shifting (`Vx = Vy >> 1` and `Vx = Vy << 1`) rather than shifting `Vx` in place, writing the shifted-out bit to `VF` last so `Vx == VF` edge cases resolve cleanly.
- **Memory Load/Store (`Fx55` / `Fx65`):** Advances the index register (`I += x + 1`) as registers are written to or read from memory.
- **Bitwise Logic (`8xy1` / `8xy2` / `8xy3`):** Resets `VF = 0` following OR, AND, and XOR operations.
- **Blocking Key Input (`Fx0A`):** Halts execution until a key is both pressed and released, preventing a single keypress from triggering consecutive input prompts.

### 3. OpenGL vs SDL
Used OpenGL for the display render rather than SDL due to better familiarity and more control over operations, for example more boilerplate and shader setup for a 64×32 texture, in exchange for learning the graphics pipeline.

---

## Accuracy & Verification

Verified against the [Timendus CHIP-8 Test Suite (v4.3)](https://github.com/Timendus/chip8-test-suite):

| Test ROM | Focus Area | Status |
| :--- | :--- | :---: |
| `1-chip8-logo.ch8` | Basic sprite rendering & `Dxyn` XOR drawing | Pass |
| `2-ibm-logo.ch8` | Display coordinates, `6xnn`, `Annn`, and `1nnn` loops | Pass |
| `3-corax+.ch8` | Full opcode suite verification | Pass |
| `4-flags.ch8` | Carry, borrow, shift flags & `Vx == VF` edge cases | Pass |
| `5-quirks.ch8` (CHIP-8) | `VF` reset, memory increment, display wait, clipping & shifting | Pass |
| `6-keypad.ch8` | `Ex9E`/`ExA1` polling & `Fx0A` press-and-release halt | Pass |
| `7-beep.ch8` | 60 Hz `Sound Timer` countdown & 440 Hz tone generation | Pass |

| Opcode Suite (`3-corax+`) | Arithmetic Flags (`4-flags`) | Hardware Quirks (`5-quirks`) |
| :---: | :---: | :---: |
| ![Corax+](assets/test_corax.png) | ![Flags](assets/test_flags.png) | ![Quirks](assets/test_quirks.png) |

---

## Building & Running

### Prerequisites
- C++20 compatible compiler (`Clang`, `GCC`, or `MSVC`)
- `CMake` (3.16+) & `Ninja` (or Visual Studio / Make)
- OpenGL 3.3+ compatible GPU drivers
- All dependencies included

### Build Instructions
```bash
git clone https://github.com/menonvasu/Chip8Emulator.git
cd Chip8Emulator
cmake -B build -G Ninja
cmake --build build
```

---

## Usage

Launch the emulator from the project root by passing the display scale factor, CPU cycle delay (in ms), and path to a `.ch8` ROM:

```bash
./build/chip8 <scale> <cycleDelayMs> <path/to/rom.ch8>
```

Example:

```bash
./build/chip8 14 2 roms/pong.ch8
```

---

## Controls

The original 16-key hexadecimal COSMAC VIP keypad (`0x0`–`0xF`) maps to the left side of a standard QWERTY keyboard:

| CHIP-8 Keypad | Keyboard Mapping |
| :--- | :--- |
| `1` `2` `3` `C` | `1` `2` `3` `4` |
| `4` `5` `6` `D` | `Q` `W` `E` `R` |
| `7` `8` `9` `E` | `A` `S` `D` `F` |
| `A` `0` `B` `F` | `Z` `X` `C` `V` |

---

## Third-Party Libraries and Resources

### Libraries
- [GLFW](https://www.glfw.org/) — Window creation and keyboard input handling
- [GLAD](https://glad.dav1d.de/) — OpenGL function loading
- [Dear ImGui](https://github.com/ocornut/imgui) — Live CPU Inspector overlay
- [miniaudio](https://miniaud.io/) — Single-header cross-platform audio playback

### Technical References, ROMs & Tools
- [Building a CHIP-8 Emulator in C++](https://austinmorlan.com/posts/chip8_emulator/) by Austin Morlan — Foundational C++ architecture and opcode dispatch reference
- [Cowgod's Chip-8 Technical Reference v1.0](http://devernay.free.fr/hacks/chip8/C8TECH10.HTM) by Thomas P. Greene — Opcode encoding and instruction set specification
- [CHIP-8 Test Suite](https://github.com/Timendus/chip8-test-suite) by Timendus — Hardware accuracy, arithmetic flag, quirk, keypad, and audio verification ROMs
- [Classic CHIP-8 Game ROMs](https://github.com/dmatlack/chip8/tree/master/roms/games) by David Matlack — Public-domain CHIP-8 game collection (Pong, Tetris, Space Invaders, etc.)

### Note on AI Usage
Google Gemini was used as a learning and development aid throughout this project—specifically to clarify hardware specifications across technical references, look up Dear ImGui integration syntax, and troubleshoot edge-case behavior during testing. All core emulator architecture, opcode implementations, and debugging workflows were written, tested, and verified directly by the author.




