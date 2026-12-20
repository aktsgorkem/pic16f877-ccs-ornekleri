# Wiring (Proteus)

## Parts

| Part | Proteus name | Qty |
|---|---|---|
| Microcontroller | PIC16F877 | 1 |
| 4 MHz crystal + 2 × 22 pF | CRYSTAL, CAP | 1 + 2 |
| Reset button + 10 kΩ | BUTTON, RES | 1 + 1 |
| Temperature sensor | LM35 | 1 |
| Moisture and light sensor stand-ins | POT-HG (10 kΩ) | 2 |
| 16×2 LCD | LM016L | 1 |
| Buttons | BUTTON | 4 |
| Relay driver transistor | BC547 (NPN) + 1 kΩ base resistor | 3 |
| Relay | RELAY (5 V) + 1N4007 diode | 3 |
| Fan | MOTOR-DC + IRFZ44N (N-MOSFET) | 1 |
| Buzzer | BUZZER | 1 |
| LED | LED-GREEN + 330 Ω | 1 |
| Serial terminal | VIRTUAL TERMINAL | 1 |

## Pin table

| PIC pin | Connection | Direction |
|---|---|---|
| RA0 / AN0 | LM35 output (Vout) | Input (analog) |
| RA1 / AN1 | Moisture potentiometer wiper | Input (analog) |
| RA2 / AN2 | Light potentiometer wiper (LDR + 10 kΩ divider on real hardware) | Input (analog) |
| RB1 | MENU button → GND | Input (internal pull-up) |
| RB2 | UP button → GND | Input |
| RB3 | DOWN button → GND | Input |
| RB4 | OK button → GND | Input |
| RC0 | Heater relay (1 kΩ → BC547 base) | Output |
| RC1 | Pump relay (1 kΩ → BC547 base) | Output |
| RC2 / CCP1 | Fan MOSFET gate (100 Ω series) | Output (PWM) |
| RC3 | Lamp relay (1 kΩ → BC547 base) | Output |
| RC6 / TX | Virtual Terminal RXD | Output |
| RC7 / RX | Virtual Terminal TXD | Input |
| RD0 | LCD E | Output |
| RD1 | LCD RS | Output |
| RD2 | LCD RW | Output |
| RD4–RD7 | LCD D4–D7 | Output |
| RE0 | Buzzer | Output |
| RE1 | Run LED (330 Ω) | Output |
| OSC1/OSC2 | 4 MHz crystal, 22 pF from each leg to GND | – |
| MCLR | 10 kΩ to +5 V, reset button to GND | – |

## Relay driver (same for every relay)

```
PIC pin ──[1k]──┐
                B   BC547 (NPN)
       +5V      C ─────┬───────────┐
        │              │           │
     [Relay coil]  [1N4007]  (cathode to +5V)
        │              │
        └──────────────┘
                E ── GND
```

The flyback diode absorbs the reverse voltage the coil produces when the relay releases,
protecting the transistor. A common exam and interview question.

## Why a MOSFET for the fan?

PWM switches hundreds of times per second; a relay cannot survive that. A MOSFET gate is voltage
driven, so the PIC pin can drive it directly (prefer a logic-level MOSFET). Put a reverse diode across
the motor as well.
