// ============================================================================
//  kontrol.c : Karar mantığı (donanımdan bağımsız)
//  Bu dosyadaki fonksiyonlar pine dokunmaz, sadece ölçüme göre karar verir.
//  Bu sayede aynı kod bilgisayarda (test/ klasörü) da derlenip test edilebilir.
// ============================================================================

// Pompa güvenlik sayaçları (saniye cinsinden, kontrol_hesapla 500 ms'de bir çağrılır)
int16 pompa_calisma_yarim_sn = 0;
int16 pompa_kilit_yarim_sn   = 0;

void ayar_varsayilan(Ayarlar *a)
{
   a->t_hedef_x10 = 250;   // 25.0 °C
   a->t_hist_x10  = 10;    // 1.0 °C
   a->nem_min     = 35;
   a->nem_max     = 60;
   a->isik_esik   = 30;
   a->alarm_fark  = 8;     // 33 °C üstü alarm
}

// Ayarların mantıklı aralıkta olup olmadığını kontrol eder, değilse düzeltir.
void ayar_sinirla(Ayarlar *a)
{
   if(a->t_hedef_x10 < 50)  a->t_hedef_x10 = 50;     // 5 °C
   if(a->t_hedef_x10 > 450) a->t_hedef_x10 = 450;    // 45 °C
   if(a->t_hist_x10 < 2)    a->t_hist_x10 = 2;
   if(a->t_hist_x10 > 50)   a->t_hist_x10 = 50;
   if(a->nem_min > 90)      a->nem_min = 90;
   if(a->nem_max > 100)     a->nem_max = 100;
   if(a->nem_max <= a->nem_min) a->nem_max = a->nem_min + 5;
   if(a->isik_esik > 100)   a->isik_esik = 100;
   if(a->alarm_fark < 2)    a->alarm_fark = 2;
   if(a->alarm_fark > 20)   a->alarm_fark = 20;
}

// ADC ham değerinden (0-1023) ölçümlere çeviri
// LM35: 10 mV/°C, ADC adımı 5000 mV / 1023  ->  T(x10) = adc * 5000 / 1023
signed int16 adc_to_sicaklik_x10(int16 adc)
{
   int32 t = (int32)adc * 5000;
   t = t / 1023;
   return (signed int16)t;
}

// Nem sensörü: kuru toprakta gerilim yüksek -> %0, ıslakta düşük -> %100
int8 adc_to_nem(int16 adc)
{
   int32 n = (int32)adc * 100;
   n = n / 1023;
   return (int8)(100 - n);
}

int8 adc_to_isik(int16 adc)
{
   int32 n = (int32)adc * 100;
   n = n / 1023;
   return (int8)n;
}

// Fan hızı: hedefin altındaysa kapalı, üstündeyse farkla orantılı (P kontrol).
// Fanın dönmeye başlaması için en az %20 (duty 200) verilir.
int16 fan_hesapla(signed int16 sicaklik_x10, signed int16 hedef_x10)
{
   signed int16 hata = sicaklik_x10 - hedef_x10;   // °C x10
   int32 duty;
   if(hata <= 0) return 0;
   duty = 200 + (int32)hata * 20;                   // her 1 °C için +200
   if(duty > 1023) duty = 1023;
   return (int16)duty;
}

// Ana karar fonksiyonu. Her 500 ms'de bir çağrılır.
// c : bir önceki çıkış durumu (histerezis için gerekli) -> güncellenir
void kontrol_hesapla(Olcumler *o, Ayarlar *a, Cikislar *c)
{
   signed int16 alt_sinir;
   signed int16 alarm_sinir;

   // ---------- Sensör hatası: her şeyi güvenli konuma al ----------
   if(o->sensor_hatasi)
   {
      c->isitici  = 0;
      c->fan_duty = 1023;          // Ne olduğunu bilmiyorsak havalandır
      c->pompa    = 0;
      c->alarm    = 1;
      pompa_calisma_yarim_sn = 0;
      return;
   }

   // ---------- Isıtıcı: histerezisli aç/kapa ----------
   alt_sinir = a->t_hedef_x10 - a->t_hist_x10;
   if(o->sicaklik_x10 < alt_sinir)            c->isitici = 1;
   else if(o->sicaklik_x10 >= a->t_hedef_x10) c->isitici = 0;
   // aradaysa önceki durumunu korur (histerezis)

   // ---------- Fan: orantılı ----------
   c->fan_duty = fan_hesapla(o->sicaklik_x10, a->t_hedef_x10);
   if(c->isitici) c->fan_duty = 0;            // Isıtırken fan çalışmasın

   // ---------- Pompa: histerezis + kuru çalışma koruması ----------
   if(pompa_kilit_yarim_sn > 0)
   {
      pompa_kilit_yarim_sn--;
      c->pompa = 0;
      c->pompa_kilitli = 1;
   }
   else
   {
      c->pompa_kilitli = 0;
      if(o->nem < a->nem_min)       c->pompa = 1;
      else if(o->nem >= a->nem_max) c->pompa = 0;

      if(c->pompa)
      {
         pompa_calisma_yarim_sn++;
         if(pompa_calisma_yarim_sn >= (int16)POMPA_MAKS_SURE_S * 2)
         {
            // Nem artmadan 30 sn geçti -> depo boş ya da hortum kopuk olabilir
            c->pompa = 0;
            c->pompa_kilitli = 1;
            pompa_kilit_yarim_sn = (int16)POMPA_KILIT_SURE_S * 2;
            pompa_calisma_yarim_sn = 0;
         }
      }
      else
      {
         pompa_calisma_yarim_sn = 0;
      }
   }

   // ---------- Lamba: ışık eşiğine göre (2 puanlık histerezis) ----------
   if(o->isik < a->isik_esik)           c->lamba = 1;
   else if(o->isik > a->isik_esik + 2)  c->lamba = 0;

   // ---------- Alarm ----------
   alarm_sinir = a->t_hedef_x10 + (signed int16)a->alarm_fark * 10;
   c->alarm = (o->sicaklik_x10 > alarm_sinir) || c->pompa_kilitli;
}
