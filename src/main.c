// ============================================================================
//  SMART GREENHOUSE CONTROLLER – PIC16F877 / CCS C
//  main.c : hardware setup, timer interrupt and the main loop (task scheduler)
//
//  CCS C compiles a single file. The other .c files are pulled in with
//  #include below, so add only main.c to the project and compile.
// ============================================================================
#include <16F877.h>
#device ADC=10
#fuses XT, NOWDT, NOPROTECT, NOBROWNOUT, NOLVP, PUT, NOWRT, NODEBUG, NOCPD
#use delay(clock=4000000)
#use rs232(baud=9600, xmit=PIN_C6, rcv=PIN_C7, parity=N, bits=8)
#include <lcd.c>
#include <stdlib.h>

#include "config.h"
#include "control.c"
#include "sensors.c"
#include "eeprom_settings.c"
#include "buttons.c"
#include "display.c"
#include "uart_commands.c"

// ---------------- Global state ----------------
Settings  settings;
Readings  readings;
Outputs   outputs = {0, 0, 0, 0, 0, 0};

// ---------------- Timer ----------------
// Timer1 counts in 1 us steps at 4 MHz. 10 ms = 10000 counts.
// Preloading 65536 - 10000 = 55536 makes it overflow every 10 ms.
#define TIMER1_PRELOAD 55536

int1 tick_10ms = FALSE;

#int_timer1
void timer1_isr()
{
   set_timer1(TIMER1_PRELOAD + get_timer1());   // Compensate for interrupt latency
   tick_10ms = TRUE;
}

void hardware_init()
{
   set_tris_a(0xFF);                       // PORTA inputs (analog)
   set_tris_b(0xFF);                       // PORTB inputs (buttons)
   set_tris_c(0b10000000);                 // RC7 (RX) input, others outputs
   set_tris_e(0b100);                      // RE0, RE1 outputs
   port_b_pullups(TRUE);
   output_c(0);
   output_low(BUZZER);

   setup_adc_ports(AN0_AN1_AN2_AN3_AN4);   // RA0, RA1, RA2 (and RA3, RA5) analog
   setup_adc(ADC_CLOCK_DIV_8);             // Suitable ADC clock for 4 MHz (Tad = 2 us)

   setup_timer_2(T2_DIV_BY_16, 255, 1);    // PWM ≈ 244 Hz
   setup_ccp1(CCP_PWM);
   set_pwm1_duty((int16)0);

   setup_timer_1(T1_INTERNAL | T1_DIV_BY_1);
   set_timer1(TIMER1_PRELOAD);
   enable_interrupts(INT_TIMER1);
   enable_interrupts(INT_RDA);
   enable_interrupts(GLOBAL);

   lcd_init();
}

void main()
{
   int16 cnt_measure = 0, cnt_display = 0, cnt_report = 0;
   int32 uptime_s = 0;
   int8  event;

   hardware_init();

   printf(lcd_putc, "\fSmart Greenhouse");
   lcd_gotoxy(1, 2);
   if(settings_load(&settings)) printf(lcd_putc, "Settings loaded");
   else                         printf(lcd_putc, "Default settings");
   printf("\r\nSmart Greenhouse started. Commands: ? P S D T= H= L= U= G= A=\r\n");
   delay_ms(1500);

   sensors_read(&readings);

   while(TRUE)
   {
      if(!tick_10ms) continue;             // Wait for the next 10 ms tick
      tick_10ms = FALSE;

      // ---- Every 10 ms: buttons and menu ----
      event = buttons_scan();
      if(menu_event(event, &settings))
      {
         settings_save(&settings);
         printf(lcd_putc, "\fSaved");
      }
      menu_timeout();

      // ---- UART commands (live change; 'S' makes it permanent) ----
      uart_process(&readings, &settings, &outputs);

      // ---- Every 500 ms: measure, decide, apply ----
      if(++cnt_measure >= TICK_MEASURE)
      {
         cnt_measure = 0;
         sensors_read(&readings);
         control_update(&readings, &settings, &outputs);
         outputs_apply(&outputs);
         // Alarm: buzzer beeps on and off
         if(outputs.alarm) output_toggle(BUZZER); else output_low(BUZZER);
      }

      // ---- Every 1 s: display and uptime ----
      if(++cnt_display >= TICK_DISPLAY)
      {
         cnt_display = 0;
         uptime_s++;
         output_toggle(LED_RUN);
         if(menu_index == 0) display_main(&readings, &settings, &outputs, uptime_s);
         else                display_menu();
      }
      else if(event != EVT_NONE && menu_index != 0)
      {
         display_menu();                   // Update right away on a key press in the menu
      }

      // ---- Every 5 s: automatic report ----
      if(++cnt_report >= TICK_REPORT)
      {
         cnt_report = 0;
         report_status(&readings, &outputs);
      }
   }
}
