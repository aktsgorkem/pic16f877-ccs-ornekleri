// ============================================================================
//  ekran.c : LCD sayfaları ve ayar menüsü
// ============================================================================
#define AYAR_SAYISI 6

int8 sayfa       = 0;      // Ana ekranda gösterilen sayfa (0..2)
int8 ayar_index  = 0;      // 0 = menü kapalı, 1..AYAR_SAYISI = düzenlenen ayar
int16 menu_zaman = 0;      // Menüde işlem yapılmayan süre (10 ms tik)
Ayarlar gecici;            // Menüde düzenlenen kopya (OK'a basılınca kalıcı olur)

// x10 değeri "24.5" şeklinde yazar (negatif de olabilir)
void lcd_x10_yaz(signed int16 v)
{
   if(v < 0) { lcd_putc('-'); v = -v; }
   printf(lcd_putc, "%ld.%ld", v / 10, v % 10);
}

void ekran_ana(Olcumler *o, Ayarlar *a, Cikislar *c, int32 calisma_sn)
{
   lcd_putc('\f');
   switch(sayfa)
   {
      case 0:                                  // Ölçümler
         if(o->sensor_hatasi) printf(lcd_putc, "SENSOR HATASI!");
         else { printf(lcd_putc, "T:"); lcd_x10_yaz(o->sicaklik_x10);
                printf(lcd_putc, "C H:"); lcd_x10_yaz(a->t_hedef_x10); }
         lcd_gotoxy(1, 2);
         printf(lcd_putc, "Nem:%u%% Isik:%u%%", o->nem, o->isik);
         break;

      case 1:                                  // Çıkışlar
         printf(lcd_putc, "Isi:%c Fan:%lu%%", c->isitici ? 'A' : 'K',
                (int16)((int32)c->fan_duty * 100 / 1023));
         lcd_gotoxy(1, 2);
         printf(lcd_putc, "Pmp:%c Lmb:%c", c->pompa ? 'A' : (c->pompa_kilitli ? 'X' : 'K'),
                c->lamba ? 'A' : 'K');
         break;

      default:                                 // Sistem
         if(c->alarm) printf(lcd_putc, "!! ALARM !!");
         else         printf(lcd_putc, "Durum: Normal");
         lcd_gotoxy(1, 2);
         printf(lcd_putc, "Sure:%02lu:%02lu:%02lu",
                (int16)(calisma_sn / 3600), (int16)((calisma_sn / 60) % 60), (int16)(calisma_sn % 60));
         break;
   }
}

void ekran_menu()
{
   lcd_putc('\f');
   printf(lcd_putc, "AYAR %u/%u", ayar_index, AYAR_SAYISI);
   lcd_gotoxy(1, 2);
   switch(ayar_index)
   {
      case 1: printf(lcd_putc, "Hedef T: "); lcd_x10_yaz(gecici.t_hedef_x10); lcd_putc('C'); break;
      case 2: printf(lcd_putc, "Histerez: "); lcd_x10_yaz(gecici.t_hist_x10); lcd_putc('C'); break;
      case 3: printf(lcd_putc, "Nem min: %u%%", gecici.nem_min); break;
      case 4: printf(lcd_putc, "Nem max: %u%%", gecici.nem_max); break;
      case 5: printf(lcd_putc, "Isik esik:%u%%", gecici.isik_esik); break;
      case 6: printf(lcd_putc, "Alarm +%uC", gecici.alarm_fark); break;
   }
}

// Taşma olmadan (0'ın altına inip 255'e atlamadan) bir adım değiştir
int8 adim(int8 v, signed int8 yon, int8 en_az, int8 en_cok)
{
   if(yon < 0 && v <= en_az) return en_az;
   if(yon > 0 && v >= en_cok) return en_cok;
   return v + yon;
}

// Seçili ayarı yön kadar değiştir (+1 / -1)
void ayar_degistir(signed int8 yon)
{
   switch(ayar_index)
   {
      case 1: gecici.t_hedef_x10 += yon * 5;                         break; // 0.5 °C adım
      case 2: gecici.t_hist_x10 = adim(gecici.t_hist_x10, yon, 2, 50); break; // 0.1 °C adım
      case 3: gecici.nem_min    = adim(gecici.nem_min,    yon, 0, 90); break;
      case 4: gecici.nem_max    = adim(gecici.nem_max,    yon, 5, 100); break;
      case 5: gecici.isik_esik  = adim(gecici.isik_esik,  yon, 0, 100); break;
      case 6: gecici.alarm_fark = adim(gecici.alarm_fark, yon, 2, 20); break;
   }
   ayar_sinirla(&gecici);
}

// Buton olayını işler. Ayar kaydedildiyse TRUE döner.
int1 menu_olay(int8 olay, Ayarlar *a)
{
   if(olay == OLAY_YOK) return FALSE;
   menu_zaman = 0;

   if(ayar_index == 0)                         // Ana ekran
   {
      if(olay == OLAY_MENU)   { gecici = *a; ayar_index = 1; }
      if(olay == OLAY_YUKARI) { if(++sayfa > 2) sayfa = 0; }
      if(olay == OLAY_ASAGI)  { if(sayfa == 0) sayfa = 2; else sayfa--; }
      return FALSE;
   }

   // Menü açık
   switch(olay)
   {
      case OLAY_MENU:   if(++ayar_index > AYAR_SAYISI) ayar_index = 1; break;
      case OLAY_YUKARI: ayar_degistir(1);  break;
      case OLAY_ASAGI:  ayar_degistir(-1); break;
      case OLAY_OK:
         *a = gecici;
         ayar_index = 0;
         return TRUE;
   }
   return FALSE;
}

// 10 ms'de bir çağrılır: 15 sn işlem yoksa menüden kaydetmeden çık
void menu_zaman_asimi()
{
   if(ayar_index == 0) return;
   if(++menu_zaman >= 1500)
   {
      ayar_index = 0;
      menu_zaman = 0;
   }
}
