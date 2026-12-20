// ============================================================================
//  SMART GREENHOUSE CONTROLLER – PIC16F877
//  config.h : pin map, constants and shared data structures
// ============================================================================
#ifndef CONFIG_H
#define CONFIG_H

// ---------------- Analog inputs (PORTA) ----------------
#define CH_TEMPERATURE   0      // AN0 / RA0 : LM35 temperature sensor (10 mV/°C)
#define CH_MOISTURE      1      // AN1 / RA1 : soil moisture sensor (low voltage when wet)
#define CH_LIGHT         2      // AN2 / RA2 : LDR divider (high voltage in bright light)

// ---------------- Buttons (PORTB, internal pull-ups, 0 when pressed) ----------------
#define BTN_MENU   PIN_B1
#define BTN_UP     PIN_B2
#define BTN_DOWN   PIN_B3
#define BTN_OK     PIN_B4

// ---------------- Outputs ----------------
#define RELAY_HEATER PIN_C0     // Heater relay (via transistor)
#define RELAY_PUMP   PIN_C1     // Irrigation pump relay
//                   PIN_C2     // CCP1 -> fan PWM (MOSFET gate)
#define RELAY_LAMP   PIN_C3     // Grow lamp relay
#define BUZZER       PIN_E0     // Alarm buzzer
#define LED_RUN      PIN_E1     // "System running" LED (toggles every second)
//                   PIN_C6 / PIN_C7 -> UART TX / RX (PC or Bluetooth)
//                   PORTD          -> 16x2 LCD (CCS lcd.c default)

// ---------------- Timing ----------------
// Timer1 interrupts every 10 ms. The numbers below are in ticks.
#define TICK_BUTTONS     1      // 10 ms  : button scan
#define TICK_MEASURE    50      // 500 ms : read sensors + run control
#define TICK_DISPLAY   100      // 1 s    : refresh LCD
#define TICK_REPORT    500      // 5 s    : status report over UART

// ---------------- Safety limits ----------------
#define PUMP_MAX_RUN_S        30    // Pump runs at most 30 s continuously (dry-run protection)
#define PUMP_LOCKOUT_S        60    // If exceeded, pump is locked out for 60 s
#define SENSOR_FAULT_HIGH_X10 1000  // Above 100.0 °C -> sensor short circuit / fault

// ---------------- Settings (stored in EEPROM) ----------------
typedef struct {
   signed int16 target_x10;     // Target temperature (°C x10). 250 = 25.0 °C
   int8  hyst_x10;              // Heater hysteresis (°C x10). 10 = 1.0 °C
   int8  moist_min;             // Irrigation starts below this percentage
   int8  moist_max;             // Irrigation stops at this percentage
   int8  light_threshold;       // Lamp turns on below this light percentage
   int8  alarm_offset;          // Alarm if temperature exceeds target + this (°C)
} Settings;

// ---------------- Measurements ----------------
typedef struct {
   signed int16 temp_x10;       // °C x10
   int8  moisture;              // %
   int8  light;                 // %
   int1  sensor_fault;
} Readings;

// ---------------- Output decisions ----------------
typedef struct {
   int1  heater;
   int1  pump;
   int1  lamp;
   int16 fan_duty;              // 0 ... 1023
   int1  alarm;
   int1  pump_locked;
} Outputs;

#endif
