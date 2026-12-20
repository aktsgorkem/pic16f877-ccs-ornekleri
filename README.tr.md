# Akıllı Sera Kontrol Sistemi (PIC16F877)

*[English](README.md)*

Mikroişlemciler dersinde kullandığımız PIC16F877 için CCS C ile yazılmış küçük bir sera kontrol sistemi.
"LED yak", "ADC oku" gibi ayrı ayrı alıştırmalar yerine, dersteki her konunun gerçek bir işe yaradığı tek bir
proje istedim: ADC, LCD, timer ve UART kesmeleri, PWM, EEPROM ve buton okuma.

## Ne yapıyor?

Sıcaklığı (LM35), toprak nemini ve ışığı ölçüyor ve neyin açılacağına karar veriyor:

- **Isıtıcı** sıcaklık hedefin altına inince açılıyor, hedefe gelince kapanıyor. Arada küçük bir histerezis
  bandı var, böylece röle sürekli açılıp kapanmıyor.
- **Fan** hızı, sıcaklık hedefin ne kadar üstündeyse o kadar artıyor (PWM ile basit oransal kontrol).
- **Pompa** toprak kuruyunca suluyor, üst sınıra gelince duruyor. 30 saniye çalışıp toprak hâlâ ıslanmadıysa
  deponun boş olduğunu varsayıyor, kendini bir dakika kilitliyor ve alarm veriyor.
- **Büyütme lambası** hava kararınca yanıyor.

Ayarlar LCD menüsünden dört butonla (ya da seri porttan) değiştiriliyor ve elektrik gidince kaybolmasın diye
EEPROM'a kaydediliyor. Sıcaklık sensörünün kablosu koparsa her şey güvenli konuma geçiyor.

## Çalıştırma

1. CCS C'de sadece `src/main.c`'yi açıp derle; diğer dosyalar `#include` ile geliyor.
2. Proteus'ta devreyi [docs/wiring.md](docs/wiring.md)'deki pin tablosuna göre kur, `main.hex`'i PIC'e yükle,
   saati 4 MHz yap.
3. LM35 ve iki potansiyometreyle oynayıp çıkışların nasıl tepki verdiğini izle.
4. Virtual Terminal'i RC6/RC7'ye 9600 baud ile bağla, durum için `?` yaz.

Seri komutlar: `?` durum, `P` ayarlar, `T=265` hedef 26.5 °C, `H=10` histerezis 1.0 °C,
`L=35` / `U=60` nem sınırları, `G=30` ışık eşiği, `A=8` alarm farkı, `S` kaydet, `D` varsayılanlar.

## Zorlandığım kısımlar

- **Yavaş bir çipte birkaç işi "aynı anda" yapmak.** Ana döngüde `delay()` yok. Timer1 her 10 ms'de bir tik
  üretiyor ve her iş kendi aralığında çalışıyor: butonlar her tikte, sensörler 500 ms'de, LCD saniyede bir.
  Timer1 başlangıç değeri hesabı [docs/how-it-works.md](docs/how-it-works.md)'de.
- **Float kullanmamak.** 8 bitlik PIC'te kayan nokta işlemleri yavaş, bu yüzden sıcaklıklar ×10 tam sayı
  olarak tutuluyor (25.3 °C, 253 olarak saklanıyor).
- **Mantığı donanımdan ayırmak.** `control.c` sadece karar veriyor, hiçbir pine dokunmuyor. Mantığı bilgisayarda
  test edebilmemi sağlayan şey bu tek kural oldu.

## Test

Proje sadece simülasyonda ve birim testleriyle denendi, gerçek bir kartta değil. Kontrol mantığı için gcc ile
çalışan 21 test var, bir betik de bütün kaynak dosyaların geçerli C olduğunu kontrol ediyor:

```bash
cd test
gcc -funsigned-char -I../src -o test_control test_control.c && ./test_control
./syntax_check.sh
```

Kod henüz CCS ile derlenmedi, bu yüzden ilk gerçek derlemede küçük düzeltmeler gerekebilir.

## Sırada ne var?

Lambayı saate göre yakmak için DS1307 saat modülü, havadaki nem için DHT22 ve ölçümleri harici bir EEPROM'a
kaydetmek.

---
*Bu bir öğrenme projesi. Claude adlı yapay zekâ asistanıyla birlikte yazdım ve her parçanın nasıl çalıştığını
öğrenmek için kullanıyorum.*
