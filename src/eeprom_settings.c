// ============================================================================
//  eeprom_settings.c : store settings in the internal EEPROM
//  Layout: [0]=0xA5 signature, [1..7]=settings bytes, [8]=checksum
// ============================================================================
#define EE_SIGNATURE 0xA5
#define EE_START     0

int8 settings_checksum(int8 *p, int8 n)
{
   int8 i, c = 0;
   for(i = 0; i < n; i++) c ^= p[i];   // XOR checksum
   return c;
}

void settings_save(Settings *s)
{
   int8 i;
   int8 *p = (int8*)s;
   write_eeprom(EE_START, EE_SIGNATURE);
   for(i = 0; i < sizeof(Settings); i++)
      write_eeprom(EE_START + 1 + i, p[i]);
   write_eeprom(EE_START + 1 + sizeof(Settings), settings_checksum(p, sizeof(Settings)));
}

// Loads a valid record and returns TRUE, otherwise loads defaults
int1 settings_load(Settings *s)
{
   int8 i;
   int8 *p = (int8*)s;
   if(read_eeprom(EE_START) != EE_SIGNATURE)
   {
      settings_default(s);
      return FALSE;
   }
   for(i = 0; i < sizeof(Settings); i++)
      p[i] = read_eeprom(EE_START + 1 + i);
   if(read_eeprom(EE_START + 1 + sizeof(Settings)) != settings_checksum(p, sizeof(Settings)))
   {
      settings_default(s);             // Corrupted record
      return FALSE;
   }
   settings_clamp(s);
   return TRUE;
}
