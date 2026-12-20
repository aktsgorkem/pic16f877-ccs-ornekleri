# Akıllı Sera Kontrol Sistemi – PIC16F877 (CCS C)

*[English](README.md)*

Bir seranın **sıcaklık, toprak nemi ve ışık** değerlerini ölçüp ısıtıcı, fan, sulama pompası ve
büyütme lambasını **otomatik yöneten**, LCD menüsü ve bilgisayar bağlantısı olan bir gömülü sistem projesi.
Kod ve belgeler İngilizcedir; bu dosya Türkçe özetidir.

## Özellikler

- LM35 ile 0.1 °C çözünürlükte sıcaklık ölçümü (8 örnek ortalaması)
- Histerezisli ısıtıcı, oransal (P) PWM fan kontrolü
- Nem sınırlarına göre sulama, 30 sn kuru çalışma koruması ve 60 sn kilit
- Işık eşiğine göre büyütme lambası
- Aşırı sıcaklık, sensör arızası ve pompa kilidi için alarm
- 4 butonlu LCD menüsü, imza ve sağlama toplamıyla EEPROM'da kalıcı ayarlar
- UART üzerinden komutla ayar ve 5 sn'de bir otomatik rapor
- `delay` kullanmayan, Timer1 tabanlı görev planlayıcı

## Dosyalar

| Dosya | Görevi |
|---|---|
| `src/main.c` | Donanım ayarları, Timer1 kesmesi, ana döngü (derlenen tek dosya) |
| `src/config.h` | Pin atamaları, sabitler, veri yapıları |
| `src/control.c` | Karar mantığı (ısıtıcı, fan, pompa, lamba, alarm) |
| `src/sensors.c` | ADC okuma ve çıkışları pinlere uygulama |
| `src/eeprom_settings.c` | Ayarları EEPROM'a kaydetme / okuma |
| `src/buttons.c` | Buton ark (debounce) filtresi |
| `src/display.c` | LCD sayfaları ve ayar menüsü |
| `src/uart_commands.c` | Seri port komutları |
| `test/` | Bilgisayarda (gcc) kontrol mantığı testleri ve söz dizimi kontrolü |
| `docs/` | Devre bağlantıları (`wiring.md`), çalışma mantığı ve hesaplar (`how-it-works.md`) |

## Derleme ve simülasyon

1. CCS C'de sadece `src/main.c`'yi aç ve derle.
2. Proteus'ta devreyi `docs/wiring.md`'deki tabloya göre kur, PIC'e `main.hex`'i yükle, saat **4 MHz**.
3. Virtual Terminal'i RC6/RC7'ye bağla (9600 baud), `?` yazıp Enter'a bas.

## Seri komutlar

| Komut | Anlamı |
|---|---|
| `?` | Anlık ölçümler ve çıkışlar |
| `P` | Ayarları listele |
| `T=265` | Hedef sıcaklık 26.5 °C (×10 yazılır) |
| `H=10` | Histerezis 1.0 °C |
| `L=35` / `U=60` | Nem alt / üst sınırı (%) |
| `G=30` | Lamba ışık eşiği (%) |
| `A=8` | Alarm farkı (hedef + 8 °C) |
| `S` | EEPROM'a kaydet |
| `D` | Varsayılan ayarlar |

## Testler

```bash
cd test
gcc -funsigned-char -I../src -o test_control test_control.c && ./test_control
./syntax_check.sh
```
