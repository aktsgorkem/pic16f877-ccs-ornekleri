# How It Works

## 1. Task scheduler (no delays)

Timer1 interrupts every 10 ms and only sets a flag (`tick_10ms`).
The main loop sees the flag and runs tasks with counters:

| Period | Task |
|---|---|
| 10 ms | Scan buttons, handle menu events, handle UART commands |
| 500 ms | Read sensors → decide → apply outputs, alarm buzzer |
| 1 s | Refresh LCD, count uptime, toggle LED |
| 5 s | Send a status report over UART |

**Why?** With `delay_ms(1000)` the processor would not notice a button press for a whole second.

### Timer1 calculation
- Fosc = 4 MHz → instruction cycle Tcy = 4 / 4 MHz = 1 µs
- Prescaler 1:1 → each count is 1 µs
- 10 ms = 10 000 counts → preload 65 536 − 10 000 = **55 536**

## 2. Sensor conversions

| Sensor | Formula |
|---|---|
| LM35 | T(°C ×10) = ADC × 5000 / 1023 (10 mV/°C, ADC step 4.89 mV) |
| Moisture | Moisture(%) = 100 − ADC × 100 / 1023 (dry soil gives a high voltage) |
| Light | Light(%) = ADC × 100 / 1023 |

Each channel is sampled 8 times and averaged (`>> 3` = divide by 8).
Values are kept as **×10 integers** instead of floats: much faster on an 8-bit CPU.

## 3. Decision logic (`control.c`)

### Heater – hysteresis
```
T < target − hysteresis  → ON
T ≥ target               → OFF
in between               → keep previous state
```
Without hysteresis the relay would chatter several times per second around 25.0 °C.

### Fan – proportional control
```
error = T − target
error ≤ 0 → duty = 0
error > 0 → duty = 200 + error(×10) × 20   (max 1023)
```
Example: target 25.0, T = 27.0 → error = 20 → duty = 600 (≈ 59 %).
The 200 base is the minimum power the fan needs to start spinning.

### Pump – dry-run protection
If the pump runs for 60 readings (30 s) without the moisture reaching the upper limit, the tank is
assumed empty or the hose broken: the pump stops, is locked out for 60 s and the alarm sounds.

### Sensor fault
If the LM35 reads almost 0 V (broken wire) or above 100 °C, everything goes to a safe state:
heater and pump off, fan at full speed, alarm on.

## 4. EEPROM layout

| Address | Content |
|---|---|
| 0 | Signature `0xA5` (has anything been saved?) |
| 1–7 | The 7 bytes of the `Settings` struct |
| 8 | XOR checksum |

If the signature or checksum does not match at startup, defaults are loaded.
EEPROM endures about a million writes, so it is written only on OK or the `S` command.

## 5. PWM calculation
PWM period = (PR2 + 1) × 4 × Tosc × prescaler = 256 × 4 × 0.25 µs × 16 = 4.096 ms → **≈ 244 Hz**
