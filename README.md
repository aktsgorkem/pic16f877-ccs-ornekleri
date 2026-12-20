# Smart Greenhouse Controller (PIC16F877)

*[Türkçe](README.tr.md)*

A small greenhouse controller written in CCS C for the PIC16F877, the chip we use in my microprocessors course.
Instead of separate "blink an LED" and "read the ADC" exercises, I wanted one project where every topic
from the course has a real job: ADC, LCD, timer and UART interrupts, PWM, EEPROM and button handling.

## What it does

It reads temperature (LM35), soil moisture and light, and decides what to switch on:

- **Heater** turns on below the target temperature and off when it's reached, with a small hysteresis band
  so the relay doesn't chatter.
- **Fan** speed rises with how far the temperature is above target (simple proportional control on PWM).
- **Pump** waters when the soil is too dry and stops at the upper limit. If it runs for 30 seconds and the soil
  still isn't wet, it assumes the tank is empty, locks itself out for a minute and sounds the alarm.
- **Grow lamp** comes on when it gets dark.

Settings are changed with four buttons on an LCD menu (or over the serial port) and are saved to EEPROM
so they survive a power cut. If the temperature sensor wire breaks, everything goes to a safe state.

## Running it

1. Open only `src/main.c` in CCS C; the other files are pulled in with `#include`. Compile.
2. Build the circuit in Proteus using the pin table in [docs/wiring.md](docs/wiring.md) and load `main.hex`
   into the PIC with a 4 MHz clock.
3. Play with the LM35 and the two potentiometers and watch the outputs react.
4. Connect a Virtual Terminal to RC6/RC7 at 9600 baud and type `?` for a status line.

Serial commands: `?` status, `P` print settings, `T=265` target 26.5 °C, `H=10` hysteresis 1.0 °C,
`L=35` / `U=60` soil limits, `G=30` light threshold, `A=8` alarm offset, `S` save, `D` defaults.

## The tricky parts

- **Doing several things "at once" on a slow chip.** There's no `delay()` in the main loop. Timer1 ticks every
  10 ms and the loop runs each job at its own rate: buttons every tick, sensors every 500 ms, the LCD every second.
  The Timer1 preload math is in [docs/how-it-works.md](docs/how-it-works.md).
- **Avoiding floats.** On an 8-bit PIC floating point is slow, so temperatures are kept as integers ×10
  (25.3 °C is stored as 253).
- **Keeping logic away from hardware.** `control.c` only makes decisions and never touches a pin. That one rule
  is what made it possible to test the logic on a PC.

## Testing

This has only been tested in simulation and with unit tests, not on a real board. The control logic has
21 tests that run with gcc, and a script checks that every source file is valid C:

```bash
cd test
gcc -funsigned-char -I../src -o test_control test_control.c && ./test_control
./syntax_check.sh
```

The code hasn't been compiled with CCS yet, so the first real build may need small fixes.

## What's next

A DS1307 clock to run the lamp on a schedule, a DHT22 for air humidity, and logging readings to an
external EEPROM.

---
*This is a study project. I wrote it together with Claude, an AI assistant, and I'm using it to learn how
each part works.*
