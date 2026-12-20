# Smart Greenhouse Controller – PIC16F877 (CCS C)

*[Türkçe](README.tr.md)*

An embedded system that measures **temperature, soil moisture and light** in a greenhouse and
**automatically drives** a heater, a fan, an irrigation pump and a grow lamp, with an LCD menu and a
serial (PC / Bluetooth) interface.

It puts the core microcontroller topics to real use: ADC, LCD, Timer1 interrupt, UART interrupt,
CCP1 PWM, internal EEPROM, button debouncing and a cooperative task scheduler.

## Features

| Feature | How |
|---|---|
| Temperature measurement | LM35 on AN0, 8-sample average, 0.1 °C resolution |
| Heater control | On/off with hysteresis (e.g. on at 24.0 °C, off at 25.0 °C) |
| Fan control | PWM duty rises 20 % for every 1 °C above target (proportional / P control) |
| Irrigation | Starts below the low moisture limit, stops at the upper limit |
| Dry-run protection | If the pump runs 30 s without reaching the limit it stops, locks out for 60 s and raises an alarm |
| Grow lamp | Turns on when ambient light drops below a threshold |
| Alarm | Over-temperature, sensor fault or pump lockout → buzzer + LCD warning |
| Menu | 6 settings edited with 4 buttons; leaves after 15 s of inactivity |
| Persistent settings | Stored in EEPROM with a signature and checksum, survive power loss |
| PC link | 9600 baud UART: change settings by command, automatic report every 5 s |
| Scheduler | No `delay` in the loop: Timer1 ticks every 10 ms and tasks run at different rates |

## Layout

```
src/
├── main.c             → hardware setup, Timer1 ISR, main loop (the only file you compile)
├── config.h           → pin map, constants, data structures
├── control.c          → decision logic (heater, fan, pump, lamp, alarm)
├── sensors.c          → ADC reading, filtering, applying outputs to pins
├── eeprom_settings.c  → save / load settings in EEPROM
├── buttons.c          → debounce and auto-repeat
├── display.c          → LCD pages and settings menu
└── uart_commands.c    → serial commands and reports
test/
├── test_control.c     → host (gcc) tests of the control logic
└── syntax_check.sh    → syntax check of all source files
docs/
├── wiring.md          → Proteus circuit and pin table
├── how-it-works.md    → scheduling, formulas and calculations
└── ideas.md           → ways to extend the project
```

## Build and simulate

1. Open only `src/main.c` in **CCS C (PCW)** (the other files are pulled in with `#include`).
2. *Compile* → `main.hex`.
3. Build the circuit in **Proteus** following [`docs/wiring.md`](docs/wiring.md).
4. Double-click the PIC16F877 → *Program File:* `main.hex`, *Processor Clock:* **4 MHz**.
5. Run. Change the temperature with the LM35 arrows and moisture / light with the potentiometers,
   and watch the outputs react.
6. Connect a **Virtual Terminal** to RC6/RC7 (9600 baud), type `?` and press Enter.

## Buttons

| Button | Main screen | In the menu |
|---|---|---|
| MENU (RB1) | Open settings | Next setting |
| UP (RB2) | Next page | Increase (hold to repeat) |
| DOWN (RB3) | Previous page | Decrease |
| OK (RB4) | – | Save and exit |

## Serial commands

| Command | Meaning |
|---|---|
| `?` | Current readings and outputs |
| `P` | Print settings |
| `T=265` | Target temperature 26.5 °C (value ×10) |
| `H=10` | Heater hysteresis 1.0 °C |
| `L=35` / `U=60` | Soil moisture low / upper limit (%) |
| `G=30` | Grow-lamp light threshold (%) |
| `A=8` | Alarm offset (target + 8 °C) |
| `S` | Save settings to EEPROM |
| `D` | Restore defaults |

## Tests

The control logic can be checked on a PC without the CCS compiler (Linux / WSL / MinGW):

```bash
cd test
gcc -funsigned-char -I../src -o test_control test_control.c
./test_control          # 21 tests: hysteresis, fan, pump protection, lamp, sensor fault
./syntax_check.sh       # syntax check of the whole code base
```

This works because `control.c` never touches a pin: decide first, then apply (`outputs_apply`).
Keeping those two apart is a good habit in real projects too.

> The code uses CCS-specific syntax (`#int_timer1`, `int1`, `printf(lcd_putc, ...)`). The tests verify
> the logic; the real build must be done in CCS. If the compiler reports an error, note the line number.
