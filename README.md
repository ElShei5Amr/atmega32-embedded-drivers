# ATmega32 Embedded C Drivers & Host Verification Harness

Modular bare-metal **AVR ATmega32 (`16 MHz`)** Embedded C99 hardware abstraction layer (HAL) for **Timer0/Timer1 Fast PWM**, **10-bit SAR ADC**, **USART serial ring buffers**, and **4x Quadrature Encoder** decoding — paired with a dual-target virtual MMIO register bank so every driver compiles cleanly under both `avr-gcc` and host `gcc` + Python `ctypes` verification.

## Architecture

```mermaid
flowchart LR
    Regs["include/atmega32_regs.h (AVR <avr/io.h> or Host MMIO Struct)"] --> PWM["pwm.c (Timer0 OC0 + Timer1 Mode-14 ICR1)"]
    Regs --> ADC["adc.c (10-bit SAR + Averaging + mV)"]
    Regs --> UART["uart.c (UBRR + URSEL/UCSRC + 64B Ring)"]
    Regs --> ENC["encoder.c (INT0/INT1 4x Gray LUT + RPM)"]
    PWM & ADC & UART & ENC --> Demo["examples/closed_loop_motor_demo.c"]
    PWM & ADC & UART & ENC --> CTests["tests/test_hal.c"]
    PWM & ADC & UART & ENC --> PyTests["tests/test_drivers_ctypes.py"]
```

## Implemented Drivers & Files

- **`include/atmega32_regs.h` & `src/avr_host_regs.c`**: Bit-manipulation macros (`BIT_SET`, `BIT_CLEAR`, `BIT_TOGGLE`, `BIT_READ`), AVR-libc compatible register definitions, and `ATmega32_VirtualRegs` host MMIO bank.
- **`include/pwm.h` & `src/pwm.c`**: Timer0 8-bit Fast PWM (`OC0` / `PB3`) and Timer1 16-bit Mode-14 Fast PWM (`ICR1` TOP on `OC1A`/`PD5`, `OC1B`/`PD4`) with automatic prescaler selection for `50 Hz` servo/ESC and `20 kHz` motor drive frequencies.
- **`include/adc.h` & `src/adc.c`**: 10-bit single-ended ADC (`AREF`, `AVCC`, internal `2.56V`), oversampled averaging (`1..64` samples), datasheet millivolt conversion (`raw * Vref / 1024`), and host per-channel injection hooks.
- **`include/uart.h` & `src/uart.c`**: Rounded `UBRR` baud-rate setup (`103` at `9600 bps`, `8` at `115200 bps` @ `16 MHz`), ATmega32 `URSEL` `UBRRH`/`UCSRC` selection, parity control, and 64-byte circular RX/TX ring buffers.
- **`include/encoder.h` & `src/encoder.c`**: `INT0`/`INT1` (`PD2`/`PD3`) any-edge 4x quadrature Gray-code state table (`QUAD_LUT`), illegal jump diagnostics, and integer-rounded signed RPM calculation.
- **`examples/closed_loop_motor_demo.c`**: Closed-loop PI motor speed controller reading throttle setpoint via `adc`, driving `20 kHz` Timer1 PWM, measuring 400 CPR quadrature RPM, and streaming CSV telemetry over USART.

## Repository Layout

```text
atmega32-embedded-drivers/
├── include/
│   ├── atmega32_regs.h
│   ├── pwm.h
│   ├── adc.h
│   ├── uart.h
│   └── encoder.h
├── src/
│   ├── avr_host_regs.c
│   ├── pwm.c
│   ├── adc.c
│   ├── uart.c
│   └── encoder.c
├── tests/
│   ├── test_hal.c
│   └── test_drivers_ctypes.py
├── examples/
│   └── closed_loop_motor_demo.c
├── Makefile
└── README.md
```

## Build & Verification

```bash
make all          # Builds and runs C unit tests, Python ctypes harness, and motor demo
make test         # Runs ./build/test_hal and python3 -m unittest discover -s tests -v
make avr          # Cross-compiles firmware.elf and firmware.hex with avr-gcc
```

### Verified Outputs (`make all`)

- **`./build/test_hal`:** Compiled under `gcc -Wall -Wextra -Werror -std=c99 -O2` -> `test_hal: ALL 4 DRIVER SUITES PASSED`.
- **`tests/test_drivers_ctypes.py`:** `2/2` tests passing (`0.093s`), validating `50 Hz`/`20 kHz` PWM and an end-to-end ADC (`2500 mV`) → PWM (`500‰`) → quadrature (`600 RPM`) → UART telemetry pipeline.
- **`./build/closed_loop_motor_demo`:** PI motor controller converges from `0 RPM` to `696 RPM` toward the `720 RPM` ADC setpoint over `550 ms` while streaming 12 USART frames.
- **Scope Note:** Host MMIO verification runs natively on `gcc` + `ctypes`; physical flash deployment requires `avr-gcc` / `avrdude` (`make avr`).

---
Author: **Amr Yasser**  
Email: amrosalem.2005@gmail.com | GitHub: https://github.com/ElShei5Amr | Portfolio: https://elshei5amr.github.io/amr-yasser-portfolio/ | LinkedIn: https://www.linkedin.com/in/amr-yasser-mechatronics/
