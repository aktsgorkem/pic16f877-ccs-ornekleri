// ============================================================================
//  AKILLI SERA KONTROL SİSTEMİ – PIC16F877
//  config.h : Pin atamaları, sabitler ve ortak veri yapıları
// ============================================================================
#ifndef CONFIG_H
#define CONFIG_H

// ---------------- Analog girişler (PORTA) ----------------
#define KANAL_SICAKLIK   0      // AN0 / RA0 : LM35 sıcaklık sensörü (10 mV/°C)
#define KANAL_NEM        1      // AN1 / RA1 : Toprak nem sensörü (ıslakken düşük gerilim)
#define KANAL_ISIK       2      // AN2 / RA2 : LDR gerilim bölücü (aydınlıkta yüksek gerilim)

// ---------------- Butonlar (PORTB, dahili pull-up, basınca 0) ----------------
#define BTN_MENU   PIN_B1
#define BTN_YUKARI PIN_B2
#define BTN_ASAGI  PIN_B3
#define BTN_OK     PIN_B4

// ---------------- Çıkışlar ----------------
#define ROLE_ISITICI PIN_C0     // Isıtıcı rölesi (transistör + röle)
#define ROLE_POMPA   PIN_C1     // Sulama pompası rölesi
//                   PIN_C2     // CCP1 -> Fan PWM (MOSFET kapısı)
#define ROLE_LAMBA   PIN_C3     // Bitki büyütme lambası
#define BUZZER       PIN_E0     // Alarm buzzer'ı
#define LED_CALISMA  PIN_E1     // "Sistem çalışıyor" LED'i (1 sn yanıp söner)
//                   PIN_C6 / PIN_C7 -> UART TX / RX (bilgisayar / Bluetooth)
//                   PORTD          -> 2x16 LCD (CCS lcd.c varsayılanı)

// ---------------- Zamanlama ----------------
// Timer1 her 10 ms'de kesme üretir. Aşağıdaki sayılar "kaç tik" demek.
#define TIK_BUTON      1        // 10 ms  : buton tarama
#define TIK_OLCUM     50        // 500 ms : sensör okuma + kontrol
#define TIK_EKRAN    100        // 1 s    : LCD yenileme
#define TIK_RAPOR    500        // 5 s    : UART'tan durum raporu

// ---------------- Güvenlik sınırları ----------------
#define POMPA_MAKS_SURE_S      30   // Pompa en fazla 30 sn kesintisiz çalışır (kuru çalışma koruması)
#define POMPA_KILIT_SURE_S     60   // Süre aşılırsa 60 sn kilitlenir
#define SENSOR_HATA_ALT_X10     0   // LM35 0.0 °C altını göstermez -> kablo kopuk sayılır
#define SENSOR_HATA_UST_X10  1000   // 100 °C üstü -> kısa devre / arıza sayılır

// ---------------- Ayarlar (EEPROM'da saklanır) ----------------
typedef struct {
   signed int16 t_hedef_x10;    // Hedef sıcaklık (°C x10). 250 = 25.0 °C
   int8  t_hist_x10;            // Isıtıcı histerezisi (°C x10). 10 = 1.0 °C
   int8  nem_min;               // Bu yüzdenin altında sulama başlar
   int8  nem_max;               // Bu yüzdeye gelince sulama durur
   int8  isik_esik;             // Işık yüzdesi bunun altındaysa lamba yanar
   int8  alarm_fark;            // Hedef + bu kadar °C aşılırsa alarm
} Ayarlar;

// ---------------- Ölçümler ----------------
typedef struct {
   signed int16 sicaklik_x10;   // °C x10
   int8  nem;                   // %
   int8  isik;                  // %
   int1  sensor_hatasi;
} Olcumler;

// ---------------- Çıkış kararları ----------------
typedef struct {
   int1  isitici;
   int1  pompa;
   int1  lamba;
   int16 fan_duty;              // 0 ... 1023
   int1  alarm;
   int1  pompa_kilitli;
} Cikislar;

#endif
