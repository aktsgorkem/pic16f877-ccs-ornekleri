// ============================================================================
//  uart_komut.c : Bilgisayardan / Bluetooth'tan komut alma ve rapor gönderme
//  Bağlantı: 9600 baud, 8N1. Proteus'ta "Virtual Terminal", gerçekte USB-TTL
//  dönüştürücü veya HC-05 Bluetooth modülü.
//
//  Komutlar (Enter ile bitir):
//    ?        -> anlık durum
//    A        -> ayarları listele
//    T=255    -> hedef sıcaklık 25.5 °C (x10 yazılır)
//    H=10     -> histerezis 1.0 °C
//    N=35     -> nem alt sınırı %35
//    M=60     -> nem üst sınırı %60
//    L=30     -> ışık eşiği %30
//    R=8      -> alarm farkı 8 °C
//    S        -> ayarları EEPROM'a kaydet
//    V        -> fabrika ayarlarına dön
// ============================================================================
#define UART_TAMPON 16

char  rx_tampon[UART_TAMPON];
int8  rx_index = 0;
int1  rx_hazir = FALSE;

#int_rda
void uart_kesme()
{
   char k = getc();
   if(rx_hazir) return;                    // Önceki satır işlenmeden yenisini alma
   if(k == '\r' || k == '\n')
   {
      if(rx_index > 0)
      {
         rx_tampon[rx_index] = 0;
         rx_hazir = TRUE;
      }
   }
   else if(rx_index < UART_TAMPON - 1)
   {
      if(k >= 'a' && k <= 'z') k -= 32;    // Küçük harfi büyüğe çevir
      rx_tampon[rx_index++] = k;
   }
}

// "T=255" içindeki sayıyı okur (negatif destekli)
signed int16 sayi_oku(char *s)
{
   signed int16 v = 0;
   int1 negatif = FALSE;
   if(*s == '-') { negatif = TRUE; s++; }
   while(*s >= '0' && *s <= '9')
   {
      v = v * 10 + (*s - '0');
      s++;
   }
   return negatif ? -v : v;
}

void durum_raporu(Olcumler *o, Cikislar *c)
{
   printf("T=%ld.%ld C, Nem=%u%%, Isik=%u%%, ", o->sicaklik_x10 / 10,
          abs(o->sicaklik_x10 % 10), o->nem, o->isik);
   printf("Isi=%u Fan=%lu Pompa=%u Lamba=%u Alarm=%u\r\n",
          c->isitici, c->fan_duty, c->pompa, c->lamba, c->alarm);
}

void ayar_raporu(Ayarlar *a)
{
   printf("Hedef=%ld Hist=%u NemMin=%u NemMax=%u Isik=%u AlarmFark=%u\r\n",
          a->t_hedef_x10, a->t_hist_x10, a->nem_min, a->nem_max, a->isik_esik, a->alarm_fark);
}

// Satır geldiyse işler. Ayar değiştiyse TRUE döner.
int1 uart_isle(Olcumler *o, Ayarlar *a, Cikislar *c)
{
   int1 degisti = FALSE;
   signed int16 v;
   if(!rx_hazir) return FALSE;

   v = sayi_oku(&rx_tampon[2]);

   if(rx_tampon[0] == '?') durum_raporu(o, c);
   else if(rx_tampon[0] == 'A') ayar_raporu(a);
   else if(rx_tampon[0] == 'S') { ayar_kaydet(a); printf("Kaydedildi\r\n"); }
   else if(rx_tampon[0] == 'V') { ayar_varsayilan(a); degisti = TRUE; printf("Varsayilan\r\n"); }
   else if(rx_tampon[1] == '=')
   {
      degisti = TRUE;
      switch(rx_tampon[0])
      {
         case 'T': a->t_hedef_x10 = v;      break;
         case 'H': a->t_hist_x10  = (int8)v; break;
         case 'N': a->nem_min     = (int8)v; break;
         case 'M': a->nem_max     = (int8)v; break;
         case 'L': a->isik_esik   = (int8)v; break;
         case 'R': a->alarm_fark  = (int8)v; break;
         default:  degisti = FALSE; printf("Bilinmeyen: %s\r\n", rx_tampon);
      }
      if(degisti) { ayar_sinirla(a); ayar_raporu(a); }
   }
   else printf("Bilinmeyen: %s\r\n", rx_tampon);

   rx_index = 0;
   rx_hazir = FALSE;
   return degisti;
}
