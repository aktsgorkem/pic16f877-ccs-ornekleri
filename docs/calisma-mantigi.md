# Çalışma Mantığı

## 1. Görev planlayıcı (delay kullanmadan)

Timer1 her 10 ms'de bir kesme üretir ve sadece bir bayrak (`tik_10ms`) kaldırır.
Ana döngü bu bayrağı görünce işleri sayaçlarla sırayla yapar:

| Aralık | İş |
|---|---|
| 10 ms | Butonları tara, menü olaylarını işle, UART komutunu işle |
| 500 ms | Sensörleri oku → karar ver → çıkışlara uygula, alarm buzzer'ı |
| 1 s | LCD'yi yenile, çalışma süresini artır, LED'i çevir |
| 5 s | UART'tan durum raporu gönder |

**Neden?** `delay_ms(1000)` yazsaydık işlemci 1 saniye boyunca butona basıldığını göremezdi.

### Timer1 hesabı
- Fosc = 4 MHz → komut çevrimi Tcy = 4 / 4 MHz = 1 µs
- Ön bölücü 1:1 → her sayım 1 µs
- 10 ms = 10 000 sayım → başlangıç değeri 65 536 − 10 000 = **55 536**

## 2. Sensör dönüşümleri

| Sensör | Formül |
|---|---|
| LM35 | T(°C ×10) = ADC × 5000 / 1023 (10 mV/°C, ADC adımı 4.89 mV) |
| Nem | Nem(%) = 100 − ADC × 100 / 1023 (kuru toprak yüksek gerilim verir) |
| Işık | Işık(%) = ADC × 100 / 1023 |

Her kanal 8 kez okunup ortalaması alınır (`>> 3` = 8'e bölme).
Kayan nokta (float) yerine **×10 tam sayı** kullanılır: 8 bit işlemcide çok daha hızlı.

## 3. Karar mantığı (`kontrol.c`)

### Isıtıcı – histerezis
```
T < Hedef − Histerezis  → AÇ
T ≥ Hedef               → KAPAT
arada                   → önceki durumunu koru
```
Histerezis olmasaydı sıcaklık 25.0 °C civarında titrerken röle saniyede birkaç kez açılıp kapanırdı.

### Fan – oransal kontrol
```
hata = T − Hedef
hata ≤ 0 → duty = 0
hata > 0 → duty = 200 + hata(×10) × 20   (en fazla 1023)
```
Örnek: Hedef 25.0, T = 27.0 → hata = 20 → duty = 600 (≈ %59).
200 taban değeri, fanın dönmeye başlaması için gereken en düşük güç.

### Pompa – kuru çalışma koruması
Pompa 60 ölçüm (30 sn) boyunca kesintisiz çalışırsa ve nem üst sınıra ulaşmadıysa,
deponun boş veya hortumun kopuk olduğu varsayılır: pompa durur, 60 sn kilitlenir, alarm çalar.

### Sensör hatası
LM35'ten neredeyse 0 V geliyorsa (kablo kopuk) veya 100 °C üstü okunuyorsa her şey güvenli
konuma alınır: ısıtıcı ve pompa kapalı, fan tam hız, alarm açık.

## 4. EEPROM düzeni

| Adres | İçerik |
|---|---|
| 0 | İmza `0xA5` (daha önce kayıt yapılmış mı?) |
| 1–7 | `Ayarlar` yapısının 7 baytı |
| 8 | XOR sağlama toplamı |

Açılışta imza veya sağlama tutmazsa varsayılan ayarlar yüklenir.
EEPROM yaklaşık 1 milyon yazmaya dayanır; bu yüzden sadece OK'a veya `S` komutuna basınca yazılır.

## 5. PWM hesabı
PWM periyodu = (PR2 + 1) × 4 × Tosc × ön bölücü = 256 × 4 × 0.25 µs × 16 = 4.096 ms → **≈ 244 Hz**
