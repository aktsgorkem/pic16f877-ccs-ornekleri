# Devre Bağlantıları (Proteus)

## Proteus parça listesi

| Parça | Proteus adı | Adet |
|---|---|---|
| Mikrodenetleyici | PIC16F877 | 1 |
| Kristal 4 MHz + 2 × 22 pF | CRYSTAL, CAP | 1 + 2 |
| Reset butonu + 10 kΩ | BUTTON, RES | 1 + 1 |
| Sıcaklık sensörü | LM35 | 1 |
| Nem ve ışık sensörü yerine | POT-HG (10 kΩ) | 2 |
| LCD 2×16 | LM016L | 1 |
| Butonlar | BUTTON | 4 |
| Röle sürücü transistör | BC547 (NPN) + 1 kΩ baz direnci | 3 |
| Röle | RELAY (5 V) + 1N4007 diyot | 3 |
| Fan | MOTOR-DC + IRFZ44N (N-MOSFET) | 1 |
| Buzzer | BUZZER | 1 |
| LED | LED-GREEN + 330 Ω | 1 |
| Seri terminal | VIRTUAL TERMINAL | 1 |

## Pin tablosu

| PIC pini | Bağlantı | Yön |
|---|---|---|
| RA0 / AN0 | LM35 çıkışı (Vout) | Giriş (analog) |
| RA1 / AN1 | Nem potansiyometresi orta ucu | Giriş (analog) |
| RA2 / AN2 | Işık potansiyometresi orta ucu (gerçekte LDR + 10 kΩ bölücü) | Giriş (analog) |
| RB1 | MENU butonu → GND | Giriş (dahili pull-up) |
| RB2 | YUKARI butonu → GND | Giriş |
| RB3 | AŞAĞI butonu → GND | Giriş |
| RB4 | OK butonu → GND | Giriş |
| RC0 | Isıtıcı rölesi (1 kΩ → BC547 bazı) | Çıkış |
| RC1 | Pompa rölesi (1 kΩ → BC547 bazı) | Çıkış |
| RC2 / CCP1 | Fan MOSFET kapısı (100 Ω seri) | Çıkış (PWM) |
| RC3 | Lamba rölesi (1 kΩ → BC547 bazı) | Çıkış |
| RC6 / TX | Virtual Terminal RXD | Çıkış |
| RC7 / RX | Virtual Terminal TXD | Giriş |
| RD0 | LCD E | Çıkış |
| RD1 | LCD RS | Çıkış |
| RD2 | LCD RW | Çıkış |
| RD4–RD7 | LCD D4–D7 | Çıkış |
| RE0 | Buzzer | Çıkış |
| RE1 | Çalışma LED'i (330 Ω) | Çıkış |
| OSC1/OSC2 | 4 MHz kristal, her ucundan 22 pF GND'ye | – |
| MCLR | 10 kΩ ile +5 V, reset butonu GND'ye | – |

## Röle sürücü devresi (her röle için aynı)

```
PIC pini ──[1k]──┐
                 B   BC547 (NPN)
        +5V      C ─────┬───────────┐
         │              │           │
       [Röle bobini]  [1N4007]  (katot +5V tarafına)
         │              │
         └──────────────┘
                 E ── GND
```

Diyot (serbest dönüş diyotu), röle bırakırken bobinin ürettiği ters gerilimin transistörü yakmasını önler.
Sınavda / mülakatta sık sorulur.

## Neden fan için MOSFET?

PWM ile hız kontrolünde anahtar saniyede yüzlerce kez açılıp kapanır. Röle bu hıza dayanamaz.
MOSFET kapısı gerilimle sürülür, PIC pini doğrudan sürebilir (lojik seviye MOSFET tercih edilir).
Motorun uçlarına da ters paralel bir diyot koy.
