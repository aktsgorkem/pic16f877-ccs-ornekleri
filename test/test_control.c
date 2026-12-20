// Host test of the control logic:
//   gcc -funsigned-char -I../src -o test_control test_control.c && ./test_control
#include "host_stub.h"
#include "config.h"
#include "control.c"

int failures = 0;
#define CHECK(expr, msg) do { if(!(expr)) { printf("FAIL: %s\n", msg); failures++; } \
                              else printf("  ok: %s\n", msg); } while(0)

int main(void)
{
   Settings s; Readings r = {0}; Outputs o = {0};
   int i;
   settings_default(&s);

   printf("Conversions\n");
   CHECK(adc_to_temp_x10(51) == 249, "LM35: ADC 51 -> 24.9 C");
   CHECK(adc_to_moisture(1023) == 0 && adc_to_moisture(0) == 100, "Moisture: dry 0, wet 100");
   CHECK(adc_to_light(512) == 50, "Light: half scale -> 50 %");

   printf("Heater hysteresis (target 25.0, hysteresis 1.0)\n");
   r.moisture = 50; r.light = 80;
   r.temp_x10 = 235; control_update(&r, &s, &o);
   CHECK(o.heater == 1 && o.fan_duty == 0, "23.5 C: heater on, fan off");
   r.temp_x10 = 245; control_update(&r, &s, &o);
   CHECK(o.heater == 1, "24.5 C: stays on inside the band");
   r.temp_x10 = 250; control_update(&r, &s, &o);
   CHECK(o.heater == 0, "25.0 C: heater off");
   r.temp_x10 = 245; control_update(&r, &s, &o);
   CHECK(o.heater == 0, "Back to 24.5 C: stays off");

   printf("Fan\n");
   r.temp_x10 = 270; control_update(&r, &s, &o);
   CHECK(o.fan_duty == 600, "27.0 C: fan duty 600");
   r.temp_x10 = 320; control_update(&r, &s, &o);
   CHECK(o.fan_duty == 1023 && o.alarm == 0, "32.0 C: full fan, no alarm");
   r.temp_x10 = 340; control_update(&r, &s, &o);
   CHECK(o.alarm == 1, "34.0 C: alarm");

   printf("Pump and dry-run protection\n");
   r.temp_x10 = 250; r.moisture = 20;
   control_update(&r, &s, &o);
   CHECK(o.pump == 1, "Soil 20 %: pump on");
   for(i = 0; i < 60; i++) control_update(&r, &s, &o);
   CHECK(o.pump == 0 && o.pump_locked == 1 && o.alarm == 1, "30 s without rising: pump locked + alarm");
   for(i = 0; i < 120; i++) control_update(&r, &s, &o);
   CHECK(o.pump == 1 && o.pump_locked == 0, "After 60 s the lockout ends and it retries");
   r.moisture = 45; control_update(&r, &s, &o);
   CHECK(o.pump == 1, "Soil 45 %: between min and max, keeps running");
   r.moisture = 60; control_update(&r, &s, &o);
   CHECK(o.pump == 0, "Soil 60 %: pump stops");

   printf("Lamp\n");
   r.light = 20; control_update(&r, &s, &o);
   CHECK(o.lamp == 1, "Light 20 %: lamp on");
   r.light = 31; control_update(&r, &s, &o);
   CHECK(o.lamp == 1, "Light 31 %: hysteresis, stays on");
   r.light = 40; control_update(&r, &s, &o);
   CHECK(o.lamp == 0, "Light 40 %: lamp off");

   printf("Sensor fault and setting limits\n");
   r.sensor_fault = 1; control_update(&r, &s, &o);
   CHECK(o.heater == 0 && o.pump == 0 && o.fan_duty == 1023 && o.alarm, "Sensor fault: safe state");
   s.moist_min = 70; s.moist_max = 50; s.target_x10 = 900; settings_clamp(&s);
   CHECK(s.moist_max == 75 && s.target_x10 == 450, "Invalid settings corrected");

   printf(failures ? "\n%d TESTS FAILED\n" : "\nALL TESTS PASSED\n", failures);
   return failures != 0;
}
