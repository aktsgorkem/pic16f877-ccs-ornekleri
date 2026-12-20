// ============================================================================
//  AKILLI SERA KONTROL SİSTEMİ – PIC16F877 / CCS C
//  main.c : Donanım ayarları, zamanlayıcı kesmesi ve ana döngü (görev planlayıcı)
//
//  Proje yapısı: CCS C tek dosya derler. Diğer .c dosyaları aşağıda #include
//  ile eklenir, bu yüzden projeye sadece main.c'yi ekleyip derlemen yeterli.
// ============================================================================
#include <16F877.h>
#device ADC=10
#fuses XT, NOWDT, NOPROTECT, NOBROWNOUT, NOLVP, PUT, NOWRT, NODEBUG, NOCPD
#use delay(clock=4000000)
#use rs232(baud=9600, xmit=PIN_C6, rcv=PIN_C7, parity=N, bits=8)
#include <lcd.c>
#include <stdlib.h>

#include "config.h"
#include "kontrol.c"
#include "sensorler.c"
#include "eeprom_ayar.c"
#include "butonlar.c"
#include "ekran.c"
#include "uart_komut.c"

// ---------------- Global durum ----------------
Ayarlar   ayar;
Olcumler  olcum;
Cikislar  cikis = {0, 0, 0, 0, 0, 0};

// ---------------- Zamanlayıcı ----------------
// Timer1, 4 MHz'de 1 us adımla sayar. 10 ms = 10000 sayım.
// 65536 - 10000 = 55536 değerinden başlatınca 10 ms'de taşar.
#define TIMER1_BASLANGIC 55536

int1 tik_10ms = FALSE;

#int_timer1
void timer1_kesme()
{
   set_timer1(TIMER1_BASLANGIC + get_timer1());   // Kesmeye girerken geçen sayımı telafi et
   tik_10ms = TRUE;
}

void donanim_baslat()
{
   set_tris_a(0xFF);                       // PORTA giriş (analog)
   set_tris_b(0xFF);                       // PORTB giriş (butonlar)
   set_tris_c(0b10000000);                 // RC7 (RX) giriş, diğerleri çıkış
   set_tris_e(0b100);                      // RE0, RE1 çıkış
   port_b_pullups(TRUE);
   output_c(0);
   output_low(BUZZER);

   setup_adc_ports(AN0_AN1_AN2_AN3_AN4);   // RA0, RA1, RA2 (ve RA3, RA5) analog
   setup_adc(ADC_CLOCK_DIV_8);             // 4 MHz için uygun ADC saati (Tad = 2 us)

   setup_timer_2(T2_DIV_BY_16, 255, 1);    // PWM ≈ 244 Hz
   setup_ccp1(CCP_PWM);
   set_pwm1_duty((int16)0);

   setup_timer_1(T1_INTERNAL | T1_DIV_BY_1);
   set_timer1(TIMER1_BASLANGIC);
   enable_interrupts(INT_TIMER1);
   enable_interrupts(INT_RDA);
   enable_interrupts(GLOBAL);

   lcd_init();
}

void main()
{
   int16 sayac_olcum = 0, sayac_ekran = 0, sayac_rapor = 0;
   int32 calisma_sn = 0;
   int8  olay;

   donanim_baslat();

   printf(lcd_putc, "\fAkilli Sera v1.0");
   lcd_gotoxy(1, 2);
   if(ayar_yukle(&ayar)) printf(lcd_putc, "Ayarlar yuklendi");
   else                  printf(lcd_putc, "Varsayilan ayar");
   printf("\r\nAkilli Sera basladi. Komutlar: ? A S V T= H= N= M= L= R=\r\n");
   delay_ms(1500);

   sensorleri_oku(&olcum);

   while(TRUE)
   {
      if(!tik_10ms) continue;              // 10 ms dolmadıysa bekle
      tik_10ms = FALSE;

      // ---- Her 10 ms: butonlar ve menü ----
      olay = buton_tara();
      if(menu_olay(olay, &ayar))
      {
         ayar_kaydet(&ayar);
         printf(lcd_putc, "\fKaydedildi");
      }
      menu_zaman_asimi();

      // ---- UART komutları ----
      if(uart_isle(&olcum, &ayar, &cikis)) { /* ayar canlı değişti, S ile kaydedilir */ }

      // ---- Her 500 ms: ölç, karar ver, uygula ----
      if(++sayac_olcum >= TIK_OLCUM)
      {
         sayac_olcum = 0;
         sensorleri_oku(&olcum);
         kontrol_hesapla(&olcum, &ayar, &cikis);
         cikislari_uygula(&cikis);
         // Alarm: buzzer kesik kesik öter
         if(cikis.alarm) output_toggle(BUZZER); else output_low(BUZZER);
      }

      // ---- Her 1 s: ekran ve çalışma süresi ----
      if(++sayac_ekran >= TIK_EKRAN)
      {
         sayac_ekran = 0;
         calisma_sn++;
         output_toggle(LED_CALISMA);
         if(ayar_index == 0) ekran_ana(&olcum, &ayar, &cikis, calisma_sn);
         else                ekran_menu();
      }
      else if(olay != OLAY_YOK && ayar_index != 0)
      {
         ekran_menu();                     // Menüde tuşa basınca hemen güncelle
      }

      // ---- Her 5 s: otomatik rapor ----
      if(++sayac_rapor >= TIK_RAPOR)
      {
         sayac_rapor = 0;
         durum_raporu(&olcum, &cikis);
      }
   }
}
