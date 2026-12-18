# DuinoBee 0.2.0

Arduino-Core für den **Silicon Labs EFM8BB21F16** im QFN20 oder QSOP24. Diese Version verwendet SDCC für den 8051 und kompiliert C-kompatible Arduino-Sketches. Der Build und das Upload-Protokoll sind am Rechner getestet. Messungen am Mikrocontroller stehen aus.

[Installation](#installation) · [Pinbelegung](#pinbelegung) · [PWM, Tacho und DShot](docs/Signals.md) · [UART-Upload](#uart-upload-über-den-werksbootloader)

## Signalfunktionen

Die Pins werden im Sketch gewählt. Die Schnittstellen lassen sich unabhängig voneinander und gemeinsam verwenden. Der Core enthält keine anwendungsspezifische Regelung.

| Funktion | Initialisierung | Verwendung |
| --- | --- | --- |
| PWM-Eingang | `pwmBegin(P1_3)` | `pwmRead()`, `pwmReadHz()` |
| PWM-Ausgang | `pwmSetFrequency(25000)` | `analogWrite(P0_2, 128)` |
| Tachosignal | `tachoBegin(P1_1, 2)` | `tachoWrite(1500)`, `tachoStop()` |
| DShot-Controller | `dshotBegin(P1_0, DSHOT300, DSHOT_BIDIR)` | `dshotWrite(0)`, `dshotRPM(14)` |

Die [API-Dokumentation](docs/Signals.md) beschreibt Rückgabewerte, verfügbare Pins, DShot150/300/600, bidirektionales DShot, EDT, separate KISS-Telemetrie und Timing-Grenzen. Der Stand ist experimentell und noch nicht an einem ESC getestet.

## Start in der Arduino IDE

Nach der Installation die IDE neu starten. Unter **Werkzeuge → Board** das Board **DuinoBee EFM8BB21F16** wählen. Über **Werkzeuge → Package** das Gehäuse einstellen. QFN20 ist die Voreinstellung.

1. Unter **Datei → Beispiele → DuinoBee → BeeBlink** den ersten Sketch öffnen und auf **Überprüfen** klicken.
2. Für den Test eine externe LED mit passendem Vorwiderstand zwischen P1.4 und GND anschließen. Bei 3,3 V eignet sich beispielsweise eine rote LED mit 1 kΩ in Reihe und der Kathode an GND. P1.4 ist Pin 9 am QFN20 und Pin 16 am QSOP24.
3. Den unten beschriebenen Bootloader-Modus aktivieren und hochladen. Die LED sollte je eine halbe Sekunde ein- und ausgeschaltet bleiben.

~~~c
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);
  delay(500);
  digitalWrite(LED_BUILTIN, LOW);
  delay(500);
}
~~~

Der nackte Chip hat keine eingebaute LED. `LED_BUILTIN` ist die Konvention dieses Cores für `P1_4`. Für eine andere Platine im Sketch stattdessen den tatsächlich verdrahteten Pin einsetzen.

## Installation

[Quellcode herunterladen](https://github.com/Triso01/DuinoBee/archive/refs/heads/main.zip), das ZIP entpacken und im Ordner mit `install.py` eine PowerShell öffnen. Python ab 3.12 verwenden. Den Sketchbook-Pfad aus den Einstellungen der IDE übernehmen.

~~~powershell
python install.py --sketchbook "$env:USERPROFILE\Documents\Arduino"
python -m pip install pyserial
~~~

Der zweite Befehl wird nur für den UART-Upload benötigt. Unter Windows lädt das Skript die [MCS-51-Ausgabe von SDCC aus ch55xduino](https://github.com/DeqingSun/ch55xduino/releases/tag/0.0.20) herunter, prüft die SHA-256-Summe und installiert den Compiler nur im Core-Ordner. Es ändert den Systempfad nicht. Wer bereits SDCC und sdar im Suchpfad hat, kann `--system-sdcc` ergänzen. Unter anderen Betriebssystemen ist das die Voraussetzung. Getestet wurde Windows.

Eine vorhandene Installation bleibt unangetastet. Für ein Update den bisherigen Ordner `hardware/duinobee/efm8` bei geschlossener IDE aus dem Sketchbook heraus verschieben und das Skript erneut starten. Für die Deinstallation genügt das Entfernen dieses Ordners.

## Pinbelegung

Die Werte im Sketch sind logische Pinnummern. Die beiden rechten Spalten nennen die physischen Anschlüsse aus den Tabellen 6.2 und 6.3 des [Datenblatts](https://www.silabs.com/documents/public/data-sheets/efm8bb2-datasheet.pdf). Die ADC-Aliasse entsprechen den logischen Nummern.

| Sketch | Port | ADC-Alias | Funktion im Core | QFN20 | QSOP24 |
|---:|---|---|---|---:|---:|
| 0 | P0_0 | A0 | | 2 | 4 |
| 1 | P0_1 | A1 | | 1 | 3 |
| 2 | P0_2 | A2 | Tasterbeispiel | 20 | 2 |
| 3 | P0_3 | A3 | | 19 | 1 |
| 4 | P0_4 | A4 | TX0 | 18 | 24 |
| 5 | P0_5 | A5 | RX0 | 17 | 23 |
| 6 | P0_6 | A6 | | 16 | 22 |
| 7 | P0_7 | A7 | | 15 | 21 |
| 8 | P1_0 | A8 | ADC-Beispiel | 14 | 20 |
| 9 | P1_1 | A9 | | 13 | 19 |
| 10 | P1_2 | A10 | | 11 | 18 |
| 11 | P1_3 | A11 | | 10 | 17 |
| 12 | P1_4 | A12 | LED_BUILTIN | 9 | 16 |
| 13 | P1_5 | A13 | | 8 | 15 |
| 14 | P1_6 | A14 | | 7 | 14 |
| 15 | P2_0 | – | C2D nur am QFN20 | 6 | – |
| 15 | P1_7 | A15 | | – | 13 |
| 16 | P2_0 | A16 | | – | 12 |
| 17 | P2_1 | A17 | | – | 11 |
| 18 | P2_2 | A18 | | – | 10 |
| 19 | P2_3 | A19 | | – | 9 |
| 20 | P3_0 | – | C2D nur am QSOP24 | – | 8 |

`PIN_C2D` möglichst für die Programmierung frei halten. GND, VDD, Abblockung, Exposed Pad und Reset gemäß Datenblatt beschalten. Die Beispielschaltungen setzen eine bereits versorgte, betriebsbereite Platine voraus.

## UART-Upload über den Werksbootloader

Der Upload ersetzt die Anwendung auf dem Zielchip. Er setzt einen vorhandenen und aktivierten Silicon-Labs-UART-Bootloader voraus. Ein per C2 vollständig gelöschter Chip kann einen externen C2-Programmer benötigen.

1. Einen USB-UART-Adapter mit zur Versorgung passendem Logikpegel verwenden. GND verbinden, Adapter-TX an P0.5 und Adapter-RX an P0.4 anschließen. Keine RS-232-Pegel verwenden. Den seriellen Monitor schließen und den richtigen Port auswählen.
2. C2D auf LOW halten. RSTb kurz auf LOW ziehen, dann freigeben. C2D für mindestens weitere 50 µs auf LOW lassen und danach freigeben. Am QFN20 ist C2D Pin 6 und RSTb Pin 5. Am QSOP24 ist C2D Pin 8 und RSTb Pin 7.
3. Auf **Hochladen** klicken. Der Uploader verwendet 115200 Baud und prüft vor dem Löschen die Kennung `0x3203` für QFN20 oder `0x3202` für QSOP24. Unbekannte Kennungen werden abgelehnt. Die Zuordnung folgt den G-Derivaten im Referenzhandbuch.
4. Bei Erfolg bestätigt das Programm die CRC-Prüfung und das Startkommando. Nach einem Abbruch den Bootloader erneut aktivieren und das vollständige Programm nochmals hochladen.

Der Uploader löscht die vom Image belegten 512-Byte-Seiten. Daten in diesen Seiten gehen verloren. Er schreibt das erste Byte des Resetvektors erst nach der Prüfung des restlichen Images und prüft anschließend nochmals das gesamte Image mit CRC-16/XMODEM. Er sendet keine Sperrkommandos. Die letzte 512-Byte-Seite des 16-KiB-Codebereichs bleibt vorsorglich frei. Die Obergrenze beträgt 15 872 Byte, einschließlich Lücken im Image.

## API und Grenzen

- `setup()` und `loop()`, `byte`, `boolean`, `word`, `HIGH`, `LOW` und übliche Bitmakros. SDCC verwendet ein 16-Bit-`int` und ein 32-Bit-`long`. Klassen, Templates, `String` und C++-Bibliotheken werden nicht unterstützt.
- `pinMode`, `digitalRead` und `digitalWrite` mit `OUTPUT`, `OUTPUT_OPEN_DRAIN`, `INPUT` und `INPUT_PULLUP`. Die schwachen Pull-ups sind global aktiv. Beide Eingangsmodi geben den Pin frei und haben denselben schwachen Pull-up. Ein LOW auf einem Open-Drain-Pin zieht ihn aktiv nach Masse.
- `analogRead(A8)` liefert 0 bis 1023 mit VDD als Referenz. Den Eingang zwischen GND und VDD betreiben. Ein ungültiger oder durch UART belegter Eingang liefert −1. Der Pin bleibt analog, bis `pinMode` ihn wieder digital schaltet.
- `millis`, `micros`, `delay`, `delayMicroseconds`, `interrupts` und `noInterrupts`. Timer 2 zählt mit nominal 24,5 MHz und löst jede Millisekunde einen Interrupt aus. Lange Interruptsperren können Zeit verlieren. Kurze Verzögerungen enthalten die Laufzeit des Funktionsaufrufs. Der Watchdog wird beim Start deaktiviert.
- `Serial.begin(115200)` aktiviert UART0 mit Timer 1, 8N1. Zulässige Baudraten sind 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200 und 230400. Andere Werte liefern `false`. `Serial.write` sendet ein Byte. `Serial.print` und `Serial.println` erwarten Zeichenketten. Zahlen mit `Serial.printNumber(wert)` ausgeben und für einen Zeilenumbruch `Serial.println("")` anhängen. `Serial.available`, `Serial.read` und `Serial.end` sind verfügbar. Der Empfang wird abgefragt und hat keinen Softwarepuffer. Während langer Pausen können Zeichen verloren gehen.
- SDCC-Speichermodell `small` mit 256 Byte internem RAM einschließlich Stack. Größere Puffer explizit mit `__xdata` im 2-KiB-XRAM anlegen. Der Core belegt Timer 2, bei aktivem UART zusätzlich Timer 1. Für das Tachosignal wird Timer 3 verwendet. PWM nutzt die PCA. SPI, Wire/I²C und `attachInterrupt` sind in dieser Version noch offen.

## Beispiele und Kommandozeile

Die vier Sketches liegen in `hardware/duinobee/efm8/libraries/DuinoBee/examples`. `BeeButton` liest einen Taster nach GND, `BeeAnalog` sendet Messwerte mit 115200 Baud und `BeeEcho` antwortet mit 9600 Baud. Mit der Option `--export firmware` des Build-Tests lassen sich die HEX-Dateien beider Varianten exportieren.

Nach der Installation im Standard-Sketchbook aus dem entpackten Projektordner ausführen. Für QSOP24 im Boardnamen `qfn20` durch `qsop24` ersetzen.

~~~powershell
$board = "duinobee:efm8:bb21:package=qfn20"
$sketch = ".\hardware\duinobee\efm8\libraries\DuinoBee\examples\BeeBlink"
arduino-cli compile -b $board $sketch
~~~

Erst nach Prüfung von Gehäuse, Port und Bootloader-Modus hochladen. `COM5` ist ein Beispiel.

~~~powershell
arduino-cli upload -b $board -p COM5 $sketch
~~~

## Prüfung

Mit Arduino CLI 1.6.1 und SDCC 4.2.2 wurden beide Varianten für alle vier Beispiele gebaut. Der zusätzliche CoreAPI-Test bindet PWM, Tacho, DShot und Serial gemeinsam ein und prüft die kompilierten DShot-Routinen nach dem CIP-51-Taktmodell. Geprüft wurden auch die Intel-HEX-Prüfsummen, der Resetvektor, der Timer-2-Vektor und die Flash-Grenze. Das Bootloader-Modell im Test prüft Protokoll und Speicherinhalt. Es simuliert weder die CPU noch die Peripherie.

~~~powershell
python -B tests/test_upload.py -v
$env:DUINOBEE_SDCC = "$env:USERPROFILE\Documents\Arduino\hardware\duinobee\efm8\tools\sdcc\bin"
python -B tests/build_examples.py
~~~

Der zweite Test benötigt Arduino CLI im Suchpfad. Bei Verwendung eines systemweit installierten SDCC die Zuweisung der Umgebungsvariable weglassen.

Für den Decoder-Test mit einem C-Compiler auf dem Rechner aus dem Projektordner ausführen.

~~~sh
cc -std=c99 -Ihardware/duinobee/efm8/cores/duinobee hardware/duinobee/efm8/cores/duinobee/codec.c tests/test_codec.c -o test_codec
./test_codec
~~~

Der Test prüft 4096 Nutzdatenwerte, unterschiedliche Abtastphasen, die GCR-Codierung, Prüfsummen, eRPM, EDT und KISS. Er benötigt keine serielle Verbindung.

Für den ersten Hardwaretest die LED-Periode prüfen, mit BeeEcho einzelne Zeichen zurücklesen und mit BeeAnalog A8 abwechselnd an GND und VDD messen. Erwartet werden Werte nahe 0 und 1023. Diese Prüfungen wurden am realen Bauteil noch nicht durchgeführt.

## Technische Grundlagen

- [Silicon Labs EFM8BB2 Reference Manual](https://www.silabs.com/documents/public/reference-manuals/efm8bb2-rm.pdf) für Register, Speicher, Derivatkennungen, Timer und Crossbar
- [Silicon Labs AN945](https://www.silabs.com/documents/public/application-notes/an945-efm8-factory-bootloader-user-guide.pdf) für den Bootloader-Einstieg und das UART-Protokoll
- [Arduino Platform Specification](https://docs.arduino.cc/arduino-cli/platform-specification/) für die Integration der Build-Rezepte
- [SDCC](https://sdcc.sourceforge.net/) für Compiler und Laufzeitbibliothek
