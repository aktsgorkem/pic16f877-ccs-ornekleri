// ============================================================================
//  uart_commands.c : commands from a PC / Bluetooth and status reports
//  Link: 9600 baud, 8N1. Proteus "Virtual Terminal", or a USB-TTL adapter /
//  HC-05 Bluetooth module on real hardware.
//
//  Commands (end with Enter):
//    ?        -> current status
//    P        -> print settings
//    T=255    -> target temperature 25.5 °C (value x10)
//    H=10     -> heater hysteresis 1.0 °C
//    L=35     -> soil moisture low limit 35 %
//    U=60     -> soil moisture upper limit 60 %
//    G=30     -> grow-lamp light threshold 30 %
//    A=8      -> alarm offset 8 °C above target
//    S        -> save settings to EEPROM
//    D        -> restore defaults
// ============================================================================
#define RX_BUFFER 16

char  rx_buf[RX_BUFFER];
int8  rx_len = 0;
int1  rx_ready = FALSE;

#int_rda
void uart_isr()
{
   char c = getc();
   if(rx_ready) return;                     // Previous line not handled yet
   if(c == '\r' || c == '\n')
   {
      if(rx_len > 0)
      {
         rx_buf[rx_len] = 0;
         rx_ready = TRUE;
      }
   }
   else if(rx_len < RX_BUFFER - 1)
   {
      if(c >= 'a' && c <= 'z') c -= 32;     // To upper case
      rx_buf[rx_len++] = c;
   }
}

// Parse the number in "T=255" (negative allowed)
signed int16 parse_number(char *p)
{
   signed int16 v = 0;
   int1 negative = FALSE;
   if(*p == '-') { negative = TRUE; p++; }
   while(*p >= '0' && *p <= '9')
   {
      v = v * 10 + (*p - '0');
      p++;
   }
   return negative ? -v : v;
}

void report_status(Readings *r, Outputs *o)
{
   printf("T=%ld.%ld C, Soil=%u%%, Light=%u%%, ", r->temp_x10 / 10,
          abs(r->temp_x10 % 10), r->moisture, r->light);
   printf("Heater=%u Fan=%lu Pump=%u Lamp=%u Alarm=%u\r\n",
          o->heater, o->fan_duty, o->pump, o->lamp, o->alarm);
}

void report_settings(Settings *s)
{
   printf("Target=%ld Hyst=%u SoilMin=%u SoilMax=%u Light=%u AlarmOffset=%u\r\n",
          s->target_x10, s->hyst_x10, s->moist_min, s->moist_max, s->light_threshold, s->alarm_offset);
}

// Handle a received line. Returns TRUE if a setting changed.
int1 uart_process(Readings *r, Settings *s, Outputs *o)
{
   int1 changed = FALSE;
   signed int16 v;
   if(!rx_ready) return FALSE;

   v = parse_number(&rx_buf[2]);

   if(rx_buf[0] == '?') report_status(r, o);
   else if(rx_buf[0] == 'P' && rx_buf[1] == 0) report_settings(s);
   else if(rx_buf[0] == 'S' && rx_buf[1] == 0) { settings_save(s); printf("Saved\r\n"); }
   else if(rx_buf[0] == 'D' && rx_buf[1] == 0) { settings_default(s); changed = TRUE; printf("Defaults\r\n"); }
   else if(rx_buf[1] == '=')
   {
      changed = TRUE;
      switch(rx_buf[0])
      {
         case 'T': s->target_x10      = v;       break;
         case 'H': s->hyst_x10        = (int8)v; break;
         case 'L': s->moist_min       = (int8)v; break;
         case 'U': s->moist_max       = (int8)v; break;
         case 'G': s->light_threshold = (int8)v; break;
         case 'A': s->alarm_offset    = (int8)v; break;
         default:  changed = FALSE; printf("Unknown: %s\r\n", rx_buf);
      }
      if(changed) { settings_clamp(s); report_settings(s); }
   }
   else printf("Unknown: %s\r\n", rx_buf);

   rx_len = 0;
   rx_ready = FALSE;
   return changed;
}
