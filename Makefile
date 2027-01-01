CC ?= gcc
AVR_CC ?= avr-gcc
AVR_OBJCOPY ?= avr-objcopy
MCU ?= atmega32
F_CPU ?= 16000000UL

CFLAGS := -Wall -Wextra -Werror -std=c99 -O2 -Iinclude -DF_CPU=$(F_CPU)
AVR_FLAGS := -Wall -Wextra -Werror -std=c99 -Os -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Iinclude

DRIVER_SRCS := src/pwm.c src/adc.c src/uart.c src/encoder.c
HOST_SRCS := src/avr_host_regs.c $(DRIVER_SRCS)

.PHONY: all test demo avr clean

all: test demo

test: build/test_hal
	./build/test_hal
	python3 -m unittest discover -s tests -v

build/test_hal: $(HOST_SRCS) tests/test_hal.c
	@mkdir -p build
	$(CC) $(CFLAGS) $^ -o $@

demo: build/closed_loop_motor_demo
	./build/closed_loop_motor_demo

build/closed_loop_motor_demo: $(HOST_SRCS) examples/closed_loop_motor_demo.c
	@mkdir -p build
	$(CC) $(CFLAGS) $^ -o $@

avr:
	@mkdir -p build
	$(AVR_CC) $(AVR_FLAGS) $(DRIVER_SRCS) examples/closed_loop_motor_demo.c -o build/firmware.elf
	$(AVR_OBJCOPY) -O ihex -R .eeprom build/firmware.elf build/firmware.hex

clean:
	rm -rf build
