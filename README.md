# Akıllı Sera Kontrol Sistemi – PIC16F877 (CCS C)

Bir seranın **sıcaklık, toprak nemi ve ışık** değerlerini ölçüp ısıtıcı, fan, sulama pompası ve
büyütme lambasını **otomatik yöneten**, LCD menüsü ve bilgisayar bağlantısı olan bir gömülü sistem projesi.

Mikroişlemciler dersinde gördüğün her konu bu projede gerçek bir iş için kullanılıyor:
ADC, LCD, Timer1 kesmesi, UART kesmesi, CCP1 PWM, dahili EEPROM, buton tarama, durum makinesi.

## Özellikler

| Özellik | Nasıl yapılıyor |
|---|---|
| Sıcaklık ölçümü | LM35 → AN0, 8 örnek ortalaması, 0.1 °C çözünürlük |
| Isıtıcı kontrolü | Histerezisli aç/kapa (ör. 24.0 °C'de açılır, 25.0 °C'de kapanır) |
| Fan kontrolü | Hedefin üstündeki her 1 °C için PWM %20 artar (oransal / P kontrol) |
| Sulama | Nem alt sınırın altına inince başlar, üst sınırda durur |
| Kuru çalışma koruması | Pompa 30 sn çalışıp nem artmazsa durur, 60 sn kilitlenir, alarm verir |
| Lamba | Ortam ışığı eşiğin altına inince yanar |
| Alarm | Aşırı sıcaklık, sensör arızası veya pompa kilidi → buzzer + LCD uyarısı |
| Menü | 4 butonla 6 ayar, LCD'de düzenleme, 15 sn işlem yoksa çıkış |
| Kalıcı ayar | Ayarlar EEPROM'a imza + sağlama toplamı ile yazılır, elektrik gidince kaybolmaz |
| Bilgisayar bağlantısı | UART 9600 baud: komutla ayar değiştirme, 5 sn'de bir otomatik rapor |
| Görev planlayıcı | `delay` yok: Timer1 her 10 ms'de tik üretir, işler farklı aralıklarla yapılır |

## Klasör yapısı

```
pic-akilli-sera/
├── src/
│   ├── main.c          → donanım ayarı, Timer1 kesmesi, ana döngü (derlenecek tek dosya)
│   ├── config.h        → pin atamaları, sabitler, veri yapıları
│   ├── kontrol.c       → karar mantığı (ısıtıcı, fan, pompa, lamba, alarm)
│   ├── sensorler.c     → ADC okuma, filtreleme, çıkışları pinlere uygulama
│   ├── eeprom_ayar.c   → ayarları EEPROM'a kaydetme / okuma
│   ├── butonlar.c      → buton debounce ve basılı tutma tekrarı
│   ├── ekran.c         → LCD sayfaları ve ayar menüsü
│   └── uart_komut.c    → seri port komutları ve raporlar
├── test/
│   ├── test_kontrol.c  → kontrol mantığının bilgisayarda (gcc) testi
│   └── syntax_check.sh → bütün kodun söz dizimi kontrolü
└── docs/
    ├── devre-baglantilari.md → Proteus'ta kurulacak devre, pin tablosu
    ├── calisma-mantigi.md    → akış, zamanlama ve hesaplar
    └── gelistirme-fikirleri.md
```

## Derleme ve simülasyon

1. **CCS C (PCW)** → *Project → Open* değil, sadece `src/main.c`'yi aç (diğer dosyalar `#include` ile gelir).
2. *Compile* → `main.hex` oluşur.
3. **Proteus**'ta devreyi `docs/devre-baglantilari.md`'deki tabloya göre kur.
4. PIC16F877'ye çift tıkla → *Program File:* `main.hex`, *Processor Clock:* **4 MHz**.
5. Simülasyonu başlat. LM35'in oklarıyla sıcaklığı, potansiyometrelerle nem ve ışığı değiştir;
   çıkışların nasıl tepki verdiğini izle.
6. **Virtual Terminal**'i RC6/RC7'ye bağla (9600 baud) ve `?` yazıp Enter'a bas.

## Butonlar

| Buton | Ana ekranda | Menüde |
|---|---|---|
| MENU (RB1) | Ayar menüsüne gir | Sonraki ayara geç |
| YUKARI (RB2) | Sonraki sayfa | Değeri artır (basılı tutunca hızlı) |
| AŞAĞI (RB3) | Önceki sayfa | Değeri azalt |
| OK (RB4) | – | Kaydet ve çık |

## Seri port komutları

| Komut | Anlamı |
|---|---|
| `?` | Anlık ölçümler ve çıkışlar |
| `A` | Ayarları listele |
| `T=265` | Hedef sıcaklık 26.5 °C (değer ×10 yazılır) |
| `H=10` | Isıtıcı histerezisi 1.0 °C |
| `N=35` / `M=60` | Nem alt / üst sınırı (%) |
| `L=30` | Işık eşiği (%) |
| `R=8` | Alarm farkı (hedef + 8 °C) |
| `S` | Ayarları EEPROM'a kaydet |
| `V` | Varsayılan ayarlara dön |

## Testler

CCS derleyicisi olmadan da kontrol mantığını bilgisayarda deneyebilirsin (Linux / WSL / MinGW):

```bash
cd test
gcc -funsigned-char -I../src -o test_kontrol test_kontrol.c
./test_kontrol          # 21 test: histerezis, fan, pompa koruması, lamba, sensör hatası
./syntax_check.sh       # bütün kodun söz dizimi kontrolü
```

`kontrol.c` pinlere hiç dokunmadığı için bu mümkün: önce karar ver, sonra uygula (`cikislari_uygula`).
Bu ayrım gerçek projelerde de kullanılan iyi bir alışkanlık.

> Not: Kod CCS'ye özel yazımlar içeriyor (`#int_timer1`, `int1`, `printf(lcd_putc, ...)`).
> Testler mantığı doğruluyor ama gerçek derleme CCS'de yapılmalı. Derleyici hata verirse satır numarasıyla birlikte not al.
