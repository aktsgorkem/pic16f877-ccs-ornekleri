// ============================================================================
//  eeprom_ayar.c : Ayarları kalıcı hafızaya (dahili EEPROM) kaydetme
//  Düzen: [0]=0xA5 imza, [1..7]=ayar baytları, [8]=sağlama toplamı
// ============================================================================
#define EE_IMZA      0xA5
#define EE_BASLANGIC 0

int8 ayar_checksum(int8 *p, int8 n)
{
   int8 i, s = 0;
   for(i = 0; i < n; i++) s ^= p[i];   // XOR sağlama
   return s;
}

void ayar_kaydet(Ayarlar *a)
{
   int8 i;
   int8 *p = (int8*)a;
   write_eeprom(EE_BASLANGIC, EE_IMZA);
   for(i = 0; i < sizeof(Ayarlar); i++)
      write_eeprom(EE_BASLANGIC + 1 + i, p[i]);
   write_eeprom(EE_BASLANGIC + 1 + sizeof(Ayarlar), ayar_checksum(p, sizeof(Ayarlar)));
}

// Geçerli kayıt varsa okur ve TRUE döner, yoksa varsayılanları yükler.
int1 ayar_yukle(Ayarlar *a)
{
   int8 i;
   int8 *p = (int8*)a;
   if(read_eeprom(EE_BASLANGIC) != EE_IMZA)
   {
      ayar_varsayilan(a);
      return FALSE;
   }
   for(i = 0; i < sizeof(Ayarlar); i++)
      p[i] = read_eeprom(EE_BASLANGIC + 1 + i);
   if(read_eeprom(EE_BASLANGIC + 1 + sizeof(Ayarlar)) != ayar_checksum(p, sizeof(Ayarlar)))
   {
      ayar_varsayilan(a);              // Bozuk kayıt
      return FALSE;
   }
   ayar_sinirla(a);
   return TRUE;
}
