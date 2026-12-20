# Ideas to Extend

1. **Real-time clock (DS1307, I2C):** run the lamp on a schedule (e.g. 06:00–20:00), water in the morning.
2. **DHT11 / DHT22:** measure air humidity too (single-wire protocol with tight timing).
3. **Data logging:** write a reading every 10 minutes to an external 24C256 EEPROM and download it over UART.
4. **PID control:** add I and D terms to the fan's P control to reduce overshoot.
5. **Bluetooth (HC-05):** connect it to the UART and send commands from a phone terminal app.
6. **Watchdog:** `#fuses WDT` and `restart_wdt()` in the main loop to recover from lock-ups.
7. **Power-loss detection:** with brown-out reset enabled, show "Power was lost" at startup.
