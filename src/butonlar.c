// ============================================================================
//  butonlar.c : 4 butonun ark (debounce) filtresi ve basılma olayları
//  Her 10 ms'de buton_tara() çağrılır. Bir buton 3 tarama (30 ms) boyunca
//  aynı okunursa durum değişmiş sayılır. Basılı tutulunca 0.5 sn sonra
//  her 150 ms'de bir tekrar olayı üretir (değeri hızlı artırmak için).
// ============================================================================
#define OLAY_YOK     0
#define OLAY_MENU    1
#define OLAY_YUKARI  2
#define OLAY_ASAGI   3
#define OLAY_OK      4

int8 btn_sayac[4]   = {0, 0, 0, 0};
int1 btn_durum[4]   = {0, 0, 0, 0};    // 1 = basılı (kararlı)
int8 btn_tutma[4]   = {0, 0, 0, 0};

int1 buton_ham(int8 i)
{
   switch(i)
   {
      case 0: return !input(BTN_MENU);   // Pull-up: basılıyken 0 -> tersini al
      case 1: return !input(BTN_YUKARI);
      case 2: return !input(BTN_ASAGI);
      default: return !input(BTN_OK);
   }
}

int8 buton_tara()
{
   int8 i;
   int8 olay = OLAY_YOK;
   int1 ham;

   for(i = 0; i < 4; i++)
   {
      ham = buton_ham(i);
      if(ham != btn_durum[i])
      {
         if(++btn_sayac[i] >= 3)          // 30 ms aynı kaldı -> gerçek değişim
         {
            btn_durum[i] = ham;
            btn_sayac[i] = 0;
            btn_tutma[i] = 0;
            if(ham) olay = i + 1;          // Basılma anı
         }
      }
      else
      {
         btn_sayac[i] = 0;
         // Basılı tutma tekrarı (sadece YUKARI / AŞAĞI için)
         if(btn_durum[i] && (i == 1 || i == 2))
         {
            if(++btn_tutma[i] >= 65)       // 50 tik bekleme + 15 tik tekrar
            {
               btn_tutma[i] = 50;
               olay = i + 1;
            }
         }
      }
   }
   return olay;
}
