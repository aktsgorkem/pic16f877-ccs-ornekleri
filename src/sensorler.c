// ============================================================================
//  sensorler.c : ADC okuma ve filtreleme
// ============================================================================

// Bir kanalı 8 kez okuyup ortalamasını alır (gürültüyü azaltır).
int16 adc_ortalama(int8 kanal)
{
   int8  i;
   int32 toplam = 0;
   set_adc_channel(kanal);
   delay_us(20);                       // Örnekleme kapasitörünün dolması için
   for(i = 0; i < 8; i++)
   {
      toplam += read_adc();
      delay_us(10);
   }
   return (int16)(toplam >> 3);        // 8'e böl (3 bit sağa kaydır)
}

void sensorleri_oku(Olcumler *o)
{
   int16 ham;

   ham = adc_ortalama(KANAL_SICAKLIK);
   o->sicaklik_x10 = adc_to_sicaklik_x10(ham);
   o->sensor_hatasi = (ham < 2) || (o->sicaklik_x10 > SENSOR_HATA_UST_X10);

   ham = adc_ortalama(KANAL_NEM);
   o->nem = adc_to_nem(ham);

   ham = adc_ortalama(KANAL_ISIK);
   o->isik = adc_to_isik(ham);
}

// Kararları fiziksel pinlere uygular
void cikislari_uygula(Cikislar *c)
{
   output_bit(ROLE_ISITICI, c->isitici);
   output_bit(ROLE_POMPA,   c->pompa);
   output_bit(ROLE_LAMBA,   c->lamba);
   set_pwm1_duty(c->fan_duty);
}
