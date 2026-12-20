# Geliştirme Fikirleri

Projeyi büyütmek veya bitirme / Teknofest projesine dönüştürmek istersen:

1. **Gerçek saat (DS1307, I2C):** Lambayı saate göre aç (ör. 06:00–20:00), sulamayı sabah yap.
2. **DHT11 / DHT22:** Havadaki nemi de ölç (tek telli protokol, zamanlama hassas).
3. **Veri kaydı:** Harici 24C256 EEPROM'a her 10 dakikada bir ölçüm yaz, UART ile indir.
4. **PID kontrol:** Fan için şu anki P kontrolüne I ve D terimi ekle, aşmayı (overshoot) azalt.
5. **Bluetooth (HC-05):** UART'a bağla, telefondan "Serial Bluetooth Terminal" uygulamasıyla komut gönder.
6. **Watchdog:** `#fuses WDT` ve ana döngüde `restart_wdt()` ile kilitlenmeye karşı koruma.
7. **Güç kesintisi tespiti:** Brown-out reset açılınca, açılışta "Elektrik kesildi" mesajı göster.
