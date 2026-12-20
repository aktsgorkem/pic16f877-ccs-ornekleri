// ============================================================================
//  display.c : LCD pages and the settings menu
// ============================================================================
#define SETTING_COUNT 6

int8 page        = 0;      // Page shown on the main screen (0..2)
int8 menu_index  = 0;      // 0 = menu closed, 1..SETTING_COUNT = setting being edited
int16 menu_idle  = 0;      // Ticks without a key press inside the menu
Settings draft;            // Copy edited in the menu (becomes permanent on OK)

// Print a x10 value as "24.5" (may be negative)
void lcd_print_x10(signed int16 v)
{
   if(v < 0) { lcd_putc('-'); v = -v; }
   printf(lcd_putc, "%ld.%ld", v / 10, v % 10);
}

void display_main(Readings *r, Settings *s, Outputs *o, int32 uptime_s)
{
   lcd_putc('\f');
   switch(page)
   {
      case 0:                                  // Readings
         if(r->sensor_fault) printf(lcd_putc, "SENSOR FAULT!");
         else { printf(lcd_putc, "T:"); lcd_print_x10(r->temp_x10);
                printf(lcd_putc, "C S:"); lcd_print_x10(s->target_x10); }
         lcd_gotoxy(1, 2);
         printf(lcd_putc, "Soil:%u%% Lt:%u%%", r->moisture, r->light);
         break;

      case 1:                                  // Outputs
         printf(lcd_putc, "Heat:%c Fan:%lu%%", o->heater ? '1' : '0',
                (int16)((int32)o->fan_duty * 100 / 1023));
         lcd_gotoxy(1, 2);
         printf(lcd_putc, "Pump:%c Lamp:%c", o->pump ? '1' : (o->pump_locked ? 'X' : '0'),
                o->lamp ? '1' : '0');
         break;

      default:                                 // System
         if(o->alarm) printf(lcd_putc, "!! ALARM !!");
         else         printf(lcd_putc, "Status: OK");
         lcd_gotoxy(1, 2);
         printf(lcd_putc, "Up:%02lu:%02lu:%02lu",
                (int16)(uptime_s / 3600), (int16)((uptime_s / 60) % 60), (int16)(uptime_s % 60));
         break;
   }
}

void display_menu()
{
   lcd_putc('\f');
   printf(lcd_putc, "SETTING %u/%u", menu_index, SETTING_COUNT);
   lcd_gotoxy(1, 2);
   switch(menu_index)
   {
      case 1: printf(lcd_putc, "Target: "); lcd_print_x10(draft.target_x10); lcd_putc('C'); break;
      case 2: printf(lcd_putc, "Hyst: "); lcd_print_x10(draft.hyst_x10); lcd_putc('C'); break;
      case 3: printf(lcd_putc, "Soil min: %u%%", draft.moist_min); break;
      case 4: printf(lcd_putc, "Soil max: %u%%", draft.moist_max); break;
      case 5: printf(lcd_putc, "Light thr: %u%%", draft.light_threshold); break;
      case 6: printf(lcd_putc, "Alarm +%uC", draft.alarm_offset); break;
   }
}

// Step a value without wrapping (no 0 -> 255 jump)
int8 step_value(int8 v, signed int8 dir, int8 lo, int8 hi)
{
   if(dir < 0 && v <= lo) return lo;
   if(dir > 0 && v >= hi) return hi;
   return v + dir;
}

// Change the selected setting by one step (+1 / -1)
void setting_step(signed int8 dir)
{
   switch(menu_index)
   {
      case 1: draft.target_x10 += dir * 5;                                    break; // 0.5 °C steps
      case 2: draft.hyst_x10        = step_value(draft.hyst_x10, dir, 2, 50);        break; // 0.1 °C steps
      case 3: draft.moist_min       = step_value(draft.moist_min, dir, 0, 90);       break;
      case 4: draft.moist_max       = step_value(draft.moist_max, dir, 5, 100);      break;
      case 5: draft.light_threshold = step_value(draft.light_threshold, dir, 0, 100); break;
      case 6: draft.alarm_offset    = step_value(draft.alarm_offset, dir, 2, 20);    break;
   }
   settings_clamp(&draft);
}

// Handle a button event. Returns TRUE when settings were saved.
int1 menu_event(int8 event, Settings *s)
{
   if(event == EVT_NONE) return FALSE;
   menu_idle = 0;

   if(menu_index == 0)                         // Main screen
   {
      if(event == EVT_MENU) { draft = *s; menu_index = 1; }
      if(event == EVT_UP)   { if(++page > 2) page = 0; }
      if(event == EVT_DOWN) { if(page == 0) page = 2; else page--; }
      return FALSE;
   }

   // Menu open
   switch(event)
   {
      case EVT_MENU: if(++menu_index > SETTING_COUNT) menu_index = 1; break;
      case EVT_UP:   setting_step(1);  break;
      case EVT_DOWN: setting_step(-1); break;
      case EVT_OK:
         *s = draft;
         menu_index = 0;
         return TRUE;
   }
   return FALSE;
}

// Called every 10 ms: leave the menu without saving after 15 s of inactivity
void menu_timeout()
{
   if(menu_index == 0) return;
   if(++menu_idle >= 1500)
   {
      menu_index = 0;
      menu_idle = 0;
   }
}
