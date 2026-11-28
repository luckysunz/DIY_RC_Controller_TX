# DIY RC Controller – Sender (TX)

Arduino-Sender für eine selbstgebaute 2,4-GHz-Fernsteuerung auf Basis des **nRF24L01**.
Der passende Empfänger-Code liegt im Repo [DIY_RC_Controller_RX](https://github.com/luckysunz/DIY_RC_Controller_RX).
Die Grundidee stammt aus dem DIY-RC-Projekt von Dejan Nedelkovski ([HowToMechatronics](https://howtomechatronics.com)).

> Hinweise mit **(Annahme)** sind aus dem Code abgeleitet und nicht an der Hardware geprüft.

## Sketches im Überblick

| Sketch | Bedienelemente | Passender Empfänger | Funkadresse |
|---|---|---|---|
| `Frank_DIY_Black_Controller.ino` | 2 Joysticks, 2 Potis, 2 Kippschalter, 4 Taster | RX GoKart, RX Snowplow | `MAR23` |
| `Frank_DIY_Green_RC_Controller_TX.ino` | 1 Joystick, 1 Poti, OLED-Display, ACT-LED | RX 4Stepper | `FM14c` |

Sender und Empfänger finden sich nur, wenn **Funkadresse** und **Datenpaket (Struct)** übereinstimmen.

## Hardware

- **Arduino**: Der Black-Controller liest `A6`/`A7`, die es nur beim **Arduino Nano** bzw. Pro Mini gibt. Für beide Sender wird daher ein Nano (ATmega328P, 5 V) angenommen **(Annahme)**.
- **Funkmodul**: nRF24L01 bzw. nRF24L01+PA/LNA an Hardware-SPI (D11 MOSI, D12 MISO, D13 SCK), CE = D5, CSN = D6. 3,3 V Versorgung, 10-µF-Kondensator am Modul empfohlen.
- **Joysticks**: analoge 2-Achsen-Joysticks mit Taster (Typ KY-023 o. ä.) **(Annahme)**.
- **Green-Controller**: OLED **SSD1306 128×32** per I²C (Adresse `0x3C`, SDA = A4, SCL = A5), ACT-LED an D9 (PWM).
- **Black-Controller**: Unterstützung für ein **MPU6050** (I²C `0x68`) ist im Code vorhanden, aber deaktiviert.

## Pinbelegung

### Black-Controller

| Pin | Element | Struct-Feld |
|---|---|---|
| A1 | Joystick 1 X | `j1PotX` |
| A0 | Joystick 1 Y | `j1PotY` |
| A2 | Joystick 2 X | `j2PotX` |
| A3 | Joystick 2 Y | `j2PotY` |
| A7 | Poti 1 | `poti1` |
| A6 | Poti 2 | `poti2` |
| D0 | Joystick-Taster 1 | `j1Button` |
| D1 | Joystick-Taster 2 | `j2Button` |
| D7 | Kippschalter 1 | `tSwitch1` |
| D4 | Kippschalter 2 | `tSwitch2` |
| D8 / D9 / D2 / D3 | Taster 1 / 2 / 3 / 4 | `button1` … `button4` |
| D5 / D6 | nRF24 CE / CSN | – |

Alle digitalen Eingänge nutzen die internen Pull-ups: **0 = gedrückt / eingeschaltet**.

> **Achtung:** D0/D1 sind die seriellen Pins (RX/TX). Da der Sketch `Serial` mit 115200 Baud nutzt, stören sich Joystick-Taster und serielle Ausgabe. Beim Hochladen kann ein gedrückter Taster den Upload verhindern.

### Green-Controller

| Pin | Element | Struct-Feld |
|---|---|---|
| A0 | Joystick X | `j1PotX` |
| A1 | Joystick Y | `j1PotY` |
| A3 | Poti | `pot1` |
| D8 | Joystick-Taster | `j1Button` |
| D9 | ACT-LED (leuchtet bei bestätigtem Paket) | – |
| A4 / A5 | OLED SDA / SCL | – |
| D5 / D6 | nRF24 CE / CSN | – |

Das OLED zeigt nach dem Start die Zieladresse und den Funkkanal.

## Funk-Einstellungen

| Parameter | Black | Green |
|---|---|---|
| Adresse | `MAR23` | `FM14c` |
| Sendetakt | **20 ms** (50 Pakete/s) | **20 ms** (50 Pakete/s) |
| Datenrate | 250 kbit/s | 250 kbit/s |
| Sendeleistung | `RF24_PA_HIGH` | `RF24_PA_LOW` |
| Wiederholungen | `setRetries(4, 5)` | `setRetries(3, 5)` |
| Kanal | Standard der RF24-Library (76) | Standard (76) |

Vor den PRs #1 und #2 (gemergt) lag der Takt bei 240 ms (Black) bzw. 400 ms (Green), was die Servos ruckeln ließ. Die serielle Ausgabe ist auf alle 500 ms gedrosselt, damit sie den Sendetakt nicht bremst.

## Datenpaket

Max. 32 Byte (Puffergröße nRF24). Analogwerte werden von 0–1023 auf ein Byte 0–255 skaliert (Mitte ca. 127). Der Black-Controller mittelt dabei 4 Messungen pro Achse.

**Black-Controller** (15 Byte):

```cpp
struct Data_Package {
  byte j1PotX, j1PotY, j1Button;
  byte j2PotX, j2PotY, j2Button;
  byte poti1, poti2;
  byte tSwitch1, tSwitch2;
  byte button1, button2, button3, button4;
  byte act;   // Ergebnis (ACK) der vorherigen Sendung
};
```

**Green-Controller** (5 Byte):

```cpp
struct Data_Package {
  byte j1PotX, j1PotY, j1Button;
  byte pot1;
  byte tSwitch1;   // wird nicht gelesen, bleibt 1
};
```

Bei Änderungen am Struct immer Sender **und** Empfänger gemeinsam anpassen.

## Benötigte Bibliotheken

Über den Bibliotheksverwalter der Arduino IDE installieren:

- **RF24** von TMRh20 – <https://github.com/nRF24/RF24>
- **Adafruit SSD1306** und **Adafruit GFX** – nur Green-Controller
- **SPI** und **Wire** (in der Arduino IDE enthalten)

## Flashen

1. Arduino IDE (oder arduino-cli) installieren und die Bibliotheken oben hinzufügen.
2. Die gewünschte `.ino`-Datei öffnen. Die Arduino IDE verlangt einen gleichnamigen Ordner und bietet an, ihn anzulegen.
3. Board *Arduino Nano* wählen (ggf. Prozessor „ATmega328P (Old Bootloader)“).
4. Beim Black-Controller während des Uploads keinen Joystick-Taster drücken (D0/D1).
5. Hochladen und seriellen Monitor mit **115200 Baud** öffnen. Erwartet wird `TX Ready ...` bzw. `TX Starting`, danach `Tx Send ACK` oder `Tx failed`. Bei `radio hardware is not responding!!` Verkabelung und 3,3-V-Versorgung prüfen.

## Failsafe

Der Sender selbst hat keinen Failsafe, er sendet einfach im festen Takt. Ob ein Paket ankam, zeigt die ACT-LED (Green) bzw. die serielle Ausgabe `Tx Send ACK` / `Tx failed`.
Das Verhalten bei Signalverlust legt der Empfänger fest. Auf `main` behalten die Empfänger die letzten Werte; mit den offenen RX-PRs gehen GoKart/Snowplow nach 1 s und 4Stepper nach 500 ms auf Mittelstellung. Details im [RX-README](https://github.com/luckysunz/DIY_RC_Controller_RX#failsafe-verhalten-bei-signalverlust).

## Hinweis zu den Empfängern

Die Sender senden seit den gemergten PRs alle 20 ms. Die Empfänger auf `main` lesen noch nur alle 200 ms. Erst mit den offenen RX-PRs #2 und #3 wird jedes Paket verarbeitet, vorher bringt der schnellere Takt dort wenig.
