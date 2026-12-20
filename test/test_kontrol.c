// Kontrol mantığının bilgisayarda testi:
//   gcc -funsigned-char -I../src -o test_kontrol test_kontrol.c && ./test_kontrol
#include "host_stub.h"
#include "config.h"
#include "kontrol.c"

int hata = 0;
#define KONTROL(ifade, mesaj) do { if(!(ifade)) { printf("HATA: %s\n", mesaj); hata++; } \
                                   else printf("  ok: %s\n", mesaj); } while(0)

int main(void)
{
   Ayarlar a; Olcumler o = {0}; Cikislar c = {0};
   int i;
   ayar_varsayilan(&a);

   printf("Donusumler\n");
   KONTROL(adc_to_sicaklik_x10(51) == 249, "LM35: ADC 51 -> 24.9 C");
   KONTROL(adc_to_nem(1023) == 0 && adc_to_nem(0) == 100, "Nem: kuru 0, islak 100");
   KONTROL(adc_to_isik(512) == 50, "Isik: yarim -> %50");

   printf("Isitici histerezisi (hedef 25.0, hist 1.0)\n");
   o.nem = 50; o.isik = 80;
   o.sicaklik_x10 = 235; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.isitici == 1 && c.fan_duty == 0, "23.5 C: isitici acik, fan kapali");
   o.sicaklik_x10 = 245; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.isitici == 1, "24.5 C: histerezis bandinda acik kalir");
   o.sicaklik_x10 = 250; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.isitici == 0, "25.0 C: isitici kapanir");
   o.sicaklik_x10 = 245; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.isitici == 0, "24.5 C'ye dusunce kapali kalir");

   printf("Fan\n");
   o.sicaklik_x10 = 270; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.fan_duty == 600, "27.0 C: fan duty 600");
   o.sicaklik_x10 = 320; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.fan_duty == 1023 && c.alarm == 0, "32.0 C: fan tam, alarm yok");
   o.sicaklik_x10 = 340; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.alarm == 1, "34.0 C: alarm");

   printf("Pompa ve kuru calisma korumasi\n");
   o.sicaklik_x10 = 250; o.nem = 20;
   kontrol_hesapla(&o, &a, &c);
   KONTROL(c.pompa == 1, "Nem %20: pompa acik");
   for(i = 0; i < 60; i++) kontrol_hesapla(&o, &a, &c);
   KONTROL(c.pompa == 0 && c.pompa_kilitli == 1 && c.alarm == 1, "30 sn nem artmadi: pompa kilitlendi + alarm");
   for(i = 0; i < 120; i++) kontrol_hesapla(&o, &a, &c);
   KONTROL(c.pompa == 1 && c.pompa_kilitli == 0, "60 sn sonra kilit acildi, tekrar deniyor");
   o.nem = 45; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.pompa == 1, "Nem %45: hala min-max arasinda, pompa devam");
   o.nem = 60; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.pompa == 0, "Nem %60: pompa durur");

   printf("Lamba\n");
   o.isik = 20; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.lamba == 1, "Isik %20: lamba acik");
   o.isik = 31; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.lamba == 1, "Isik %31: histerezis, acik kalir");
   o.isik = 40; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.lamba == 0, "Isik %40: lamba kapali");

   printf("Sensor hatasi ve ayar sinirlari\n");
   o.sensor_hatasi = 1; kontrol_hesapla(&o, &a, &c);
   KONTROL(c.isitici == 0 && c.pompa == 0 && c.fan_duty == 1023 && c.alarm, "Sensor hatasi: guvenli konum");
   a.nem_min = 70; a.nem_max = 50; a.t_hedef_x10 = 900; ayar_sinirla(&a);
   KONTROL(a.nem_max == 75 && a.t_hedef_x10 == 450, "Mantiksiz ayarlar duzeltildi");

   printf(hata ? "\n%d TEST BASARISIZ\n" : "\nTUM TESTLER GECTI\n", hata);
   return hata != 0;
}
