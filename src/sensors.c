// ============================================================================
//  sensors.c : ADC reading, filtering, and applying outputs to pins
// ============================================================================

// Read a channel 8 times and average (reduces noise)
int16 adc_average(int8 channel)
{
   int8  i;
   int32 sum = 0;
   set_adc_channel(channel);
   delay_us(20);                       // Let the sampling capacitor charge
   for(i = 0; i < 8; i++)
   {
      sum += read_adc();
      delay_us(10);
   }
   return (int16)(sum >> 3);           // Divide by 8 (shift right 3 bits)
}

void sensors_read(Readings *r)
{
   int16 raw;

   raw = adc_average(CH_TEMPERATURE);
   r->temp_x10 = adc_to_temp_x10(raw);
   r->sensor_fault = (raw < 2) || (r->temp_x10 > SENSOR_FAULT_HIGH_X10);

   raw = adc_average(CH_MOISTURE);
   r->moisture = adc_to_moisture(raw);

   raw = adc_average(CH_LIGHT);
   r->light = adc_to_light(raw);
}

// Apply decisions to the physical pins
void outputs_apply(Outputs *o)
{
   output_bit(RELAY_HEATER, o->heater);
   output_bit(RELAY_PUMP,   o->pump);
   output_bit(RELAY_LAMP,   o->lamp);
   set_pwm1_duty(o->fan_duty);
}
