// ============================================================================
//  control.c : decision logic (hardware independent)
//  Nothing in this file touches a pin; it only decides based on readings.
//  That is why the same code also compiles and is tested on a PC (test/).
// ============================================================================

// Pump safety counters (in half seconds; control_update() runs every 500 ms)
int16 pump_run_half_s     = 0;
int16 pump_lockout_half_s = 0;

void settings_default(Settings *s)
{
   s->target_x10      = 250;   // 25.0 °C
   s->hyst_x10        = 10;    // 1.0 °C
   s->moist_min       = 35;
   s->moist_max       = 60;
   s->light_threshold = 30;
   s->alarm_offset    = 8;     // alarm above 33 °C
}

// Clamp settings to a sensible range
void settings_clamp(Settings *s)
{
   if(s->target_x10 < 50)  s->target_x10 = 50;      // 5 °C
   if(s->target_x10 > 450) s->target_x10 = 450;     // 45 °C
   if(s->hyst_x10 < 2)     s->hyst_x10 = 2;
   if(s->hyst_x10 > 50)    s->hyst_x10 = 50;
   if(s->moist_min > 90)   s->moist_min = 90;
   if(s->moist_max > 100)  s->moist_max = 100;
   if(s->moist_max <= s->moist_min) s->moist_max = s->moist_min + 5;
   if(s->light_threshold > 100) s->light_threshold = 100;
   if(s->alarm_offset < 2)  s->alarm_offset = 2;
   if(s->alarm_offset > 20) s->alarm_offset = 20;
}

// Raw ADC (0-1023) to engineering units
// LM35: 10 mV/°C, ADC step 5000 mV / 1023  ->  T(x10) = adc * 5000 / 1023
signed int16 adc_to_temp_x10(int16 adc)
{
   int32 t = (int32)adc * 5000;
   t = t / 1023;
   return (signed int16)t;
}

// Moisture sensor: dry soil gives high voltage -> 0 %, wet -> 100 %
int8 adc_to_moisture(int16 adc)
{
   int32 n = (int32)adc * 100;
   n = n / 1023;
   return (int8)(100 - n);
}

int8 adc_to_light(int16 adc)
{
   int32 n = (int32)adc * 100;
   n = n / 1023;
   return (int8)n;
}

// Fan speed: off below target, proportional to the error above it (P control).
// At least 20 % (duty 200) is applied so the fan actually starts spinning.
int16 fan_duty_for(signed int16 temp_x10, signed int16 target_x10)
{
   signed int16 error = temp_x10 - target_x10;     // °C x10
   int32 duty;
   if(error <= 0) return 0;
   duty = 200 + (int32)error * 20;                  // +200 per 1 °C
   if(duty > 1023) duty = 1023;
   return (int16)duty;
}

// Main decision function, called every 500 ms.
// o : previous outputs (needed for hysteresis) -> updated in place
void control_update(Readings *r, Settings *s, Outputs *o)
{
   signed int16 low_limit;
   signed int16 alarm_limit;

   // ---------- Sensor fault: go to a safe state ----------
   if(r->sensor_fault)
   {
      o->heater   = 0;
      o->fan_duty = 1023;          // Unknown temperature: ventilate
      o->pump     = 0;
      o->alarm    = 1;
      pump_run_half_s = 0;
      return;
   }

   // ---------- Heater: on/off with hysteresis ----------
   low_limit = s->target_x10 - s->hyst_x10;
   if(r->temp_x10 < low_limit)            o->heater = 1;
   else if(r->temp_x10 >= s->target_x10)  o->heater = 0;
   // in between: keep previous state (hysteresis)

   // ---------- Fan: proportional ----------
   o->fan_duty = fan_duty_for(r->temp_x10, s->target_x10);
   if(o->heater) o->fan_duty = 0;          // Never fight the heater

   // ---------- Pump: hysteresis + dry-run protection ----------
   if(pump_lockout_half_s > 0)
   {
      pump_lockout_half_s--;
      o->pump = 0;
      o->pump_locked = 1;
   }
   else
   {
      o->pump_locked = 0;
      if(r->moisture < s->moist_min)       o->pump = 1;
      else if(r->moisture >= s->moist_max) o->pump = 0;

      if(o->pump)
      {
         pump_run_half_s++;
         if(pump_run_half_s >= (int16)PUMP_MAX_RUN_S * 2)
         {
            // 30 s without reaching the target: tank empty or hose broken?
            o->pump = 0;
            o->pump_locked = 1;
            pump_lockout_half_s = (int16)PUMP_LOCKOUT_S * 2;
            pump_run_half_s = 0;
         }
      }
      else
      {
         pump_run_half_s = 0;
      }
   }

   // ---------- Lamp: light threshold with 2-point hysteresis ----------
   if(r->light < s->light_threshold)           o->lamp = 1;
   else if(r->light > s->light_threshold + 2)  o->lamp = 0;

   // ---------- Alarm ----------
   alarm_limit = s->target_x10 + (signed int16)s->alarm_offset * 10;
   o->alarm = (r->temp_x10 > alarm_limit) || o->pump_locked;
}
