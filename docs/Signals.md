# PWM, Tacho und DShot

Die Funktionen gehören zum Core. Im Sketch genügt die normale Arduino-Umgebung. Alle Pins in den Aufrufen sind Beispiele. Die Funktionen treffen keine Entscheidung über Drehzahl, Gaswert, Startfreigabe oder das Verhalten bei Signalausfall.

## Pinwahl

| Gehäuse | Frei wählbare Signalpins |
| --- | --- |
| QFN20 | `P0_0` bis `P0_7`, `P1_0` bis `P1_6` |
| QSOP24 | Zusätzlich `P1_7` und `P2_0` bis `P2_3` |

Jedes Signal braucht einen eigenen Pin. Bidirektionales DShot nutzt denselben Pin für Befehl und Antwort. C2D bleibt für den Bootloader frei. UART0 belegt bei aktivem `Serial` oder `DSHOT_KISS` die festen Pins P0.4 und P0.5. Die Begin-Funktionen geben bei einem erkannten Konflikt `false` zurück. Solange eine Funktion einen Pin belegt, diesen nicht zusätzlich mit `pinMode`, `digitalWrite` oder direkten Registerzugriffen umkonfigurieren.

## PWM lesen

| Aufruf | Bedeutung |
| --- | --- |
| `pwmBegin(P1_3)` | Einen PWM-Eingang einrichten. Ein weiterer erfolgreicher Aufruf ersetzt den bisherigen Eingang. |
| `pwmRead()` | Neue Messung, HIGH-Anteil in Prozent von 0 bis 100. |
| `pwmReadPermille()` | Neue Messung, HIGH-Anteil von 0 bis 1000. |
| `pwmReadHz()` | Gemessene Frequenz der letzten Messung in Hz. Vor der ersten Messung und bei fehlender Periode 0. |
| `pwmEnd()` | Eingang freigeben. |

Der PCA-Zähler erfasst zwei steigende Flanken und eine fallende Flanke. Der Eingang ist für schnelle PWM um 25 kHz ausgelegt. Bei konstant LOW oder HIGH liefert die Messung 0 oder 100 Prozent und 0 Hz. Der Core kann ein abgezogenes Kabel aufgrund des internen Pull-ups als HIGH sehen. 100 Prozent allein belegen daher kein gültiges Eingangssignal. Sehr kurze Pulse, Störungen und ausgelassene Flanken können die Messung verfälschen.

Der Aufruf wartet auf die Flanken. Pro Flanke liegt das Zeitlimit bei ungefähr 163 µs mit der Standardfrequenz. Bei niedrigerer PCA-Taktrate verlängert sich die Wartezeit um den Vorteiler 4 oder 12. Für normale 25-kHz-Signale ergeben sich in der Regel deutlich kürzere Messzeiten.

## PWM ausgeben

| Aufruf | Bedeutung |
| --- | --- |
| `analogWrite(P0_2, 128)` | Arduino-Schreibweise. Werte werden auf 0 bis 255 begrenzt. |
| `pwmWrite(P0_2, 128)` | Gleiche Ausgabe mit Rückmeldung. `false` bedeutet, dass Pin oder Kanal nicht verfügbar ist. |
| `pwmSetFrequency(25000)` | Wählt die nächste verfügbare Frequenz für alle Ausgänge und gibt die tatsächliche nominale Frequenz in Hz zurück. |
| `pwmDetach(P0_2)` | Ausgang abschalten und Pin als Eingang freigeben. |

Drei PCA-Kanäle stehen gemeinsam zur Verfügung. Mit einem Eingang bleiben zwei Ausgänge. Die Ausgänge arbeiten als Push-Pull. 0 bedeutet konstant LOW und 255 konstant HIGH. Zwischenwerte entsprechen Wert / 256. Die Frequenzoptionen betragen nominal 997, 1994, 2991, 3988, 5981, 11963, 23926 und 47852 Hz. Die Voreinstellung ist 23926 Hz. Eine neue Kanalbelegung oder Frequenz startet die PCA neu und kann laufende Pulse verkürzen. Eine reine Änderung des Tastgrads benötigt keine Neuzuweisung.

## Tacho erzeugen

| Aufruf | Bedeutung |
| --- | --- |
| `tachoBegin(P1_1, 2)` | Pin und Impulse pro Umdrehung wählen. 2 ist ein üblicher Wert. |
| `tachoWrite(1500)` | Eine Drehzahl in U/min vorgeben. Timer 3 erzeugt das Rechtecksignal im Hintergrund. |
| `tachoStop()` | Pulsfolge anhalten und Leitung loslassen. Entspricht `tachoWrite(0)`. |
| `tachoEnd()` | Stoppen und Pin freigeben. |

Der Ausgang ist Open Drain. Für die HIGH-Phase wird die Leitung freigegeben. Ein externer Pull-up muss elektrisch zum Pin passen. Bei unbekannter oder höherer Spannung eine geeignete Pegelanpassung vorsehen. Keine 12-V-Versorgung direkt mit einem GPIO verbinden.

Die Ausgangsfrequenz ist Drehzahl × Impulse je Umdrehung / 60. Bei 1500 U/min und zwei Impulsen ergeben sich 50 Hz. Erlaubt sind 1 bis 255 Impulse je Umdrehung und maximal 1000 Hz. Ein ungültiger Auftrag liefert `false` und lässt die bisherige Ausgabe bestehen. Die Begrenzung berücksichtigt die Zeit, in der DShot Interrupts sperrt.

## DShot senden

| Aufruf | Bedeutung |
| --- | --- |
| `dshotBegin(P1_0, DSHOT300, DSHOT_BIDIR)` | Einen Kanal einrichten. Wählbar sind `DSHOT150`, `DSHOT300`, `DSHOT600`. Der Aufruf sendet noch keinen Frame. |
| `dshotWrite(0)` oder `dshotStop()` | Einen Stopp-Frame senden. |
| `dshotWrite(wert)` | Ein einzelner Gas-Frame mit einem Wert von 48 bis 2047. 1 bis 47 werden hier abgelehnt. |
| `dshotCommand(n)` | Einen einzelnen Befehl von 0 bis 47 mit gesetztem Telemetriebit senden. |
| `dshotSend(wert, bitGesetzt)` | Direkter Zugriff auf die 11 Nutzbits und das Telemetriebit. Zulässig sind 0 bis 2047 einschließlich der Sonderbefehle. |
| `dshotEnd()` | Pin und gegebenenfalls UART freigeben. Sendet keinen Stopp-Frame. |

**Ein Aufruf sendet genau einen Frame.** Die zeitliche Folge der Frames, Wiederholungen, Freigaben und Ausfallbehandlung legt der Sketch fest. Manche ESCs verlangen mehrere Stopp-Frames vor dem Start und mehrere identische Befehle in Folge. Die Anforderungen hängen von der jeweiligen ESC-Firmware ab. Für erste Tests die mechanische Last entfernen und den Antrieb gegen unerwartetes Anlaufen sichern.

### Übertragungsarten

- `DSHOT_NORMAL` sendet das normale Signal. Ein erfolgreicher Aufruf besagt, dass der Core den Frame ausgegeben hat. Es gibt keine Empfangsbestätigung.
- `DSHOT_BIDIR` verwendet invertierte Pegel und die komplementierte Prüfsumme. Die Leitung wechselt für die Rückmeldung auf Eingang. Der Core erfasst die Antwort mit vier Abtastungen je Bit und wertet GCR, Prüfsumme, eRPM und EDT aus. Der ESC muss dieses Verfahren bei der gewählten Geschwindigkeit unterstützen. Die Leitung braucht einen geeigneten HIGH-Ruhepegel. Ein ausschließlich in Senderichtung arbeitender Pegelwandler blockiert die Antwort.
- `DSHOT_KISS` sendet normales DShot und empfängt die separate 10-Byte-Telemetrie des ESC an RX0 mit 115200 Baud. `dshotWrite` setzt dafür das Anforderungsbit. `dshotSend(wert, false)` sendet ohne Anforderung. UART0 ist währenddessen exklusiv belegt. Bei fehlender Antwort endet der Empfang nach wenigen Millisekunden. In diesem Modus müssen Interrupts aktiviert sein.

Mit erwarteter Antwort bedeutet `false` auch, dass ein Frame gesendet wurde, aber die Telemetrie fehlte oder ungültig war. Der ESC kann den Befehl dennoch ausgeführt haben. Der Core wiederholt ihn nicht automatisch. `dshotError()` liefert `DSHOT_OK`, `DSHOT_NOT_READY`, `DSHOT_RANGE`, `DSHOT_TIMEOUT`, `DSHOT_BAD_GCR`, `DSHOT_BAD_CRC` oder `DSHOT_BAD_PERIOD`.

### Telemetrie auslesen

Die letzte gültige Messung eines Feldes bleibt erhalten, wenn ein anderer Messwert oder ein Fehler eintrifft. Vor der ersten gültigen Messung sind die Felder null. Mit `dshotTelemetryType()` prüfen, welches Feld der letzte Sendeaufruf tatsächlich erneuert hat. Der Rückgabewert 0 bedeutet keine neue Messung.

| Aufruf | Rückgabe |
| --- | --- |
| `dshotERPM()` | Elektrische U/min. Die Stillstandskennung 0xFFF ergibt 0. |
| `dshotRPM(14)` | Mechanische U/min für einen Motor mit 14 Magnetpolen. Die Polzahl muss gerade und mindestens 2 sein. |
| `dshotRpmAge()` | Alter der letzten gültigen Drehzahl in ms. Vor dem ersten Empfang 0xFFFFFFFF. |
| `dshotTemperatureC()` | Temperatur in °C |
| `dshotVoltageMv()` | Spannung in mV |
| `dshotCurrentMa()` | Strom in mA |
| `dshotConsumptionMah()` | Verbrauch in mAh aus KISS-Telemetrie |
| `dshotStress()`, `dshotStatus()` | EDT-Rohbytes für Belastung und Status |
| `dshotRaw()` | Letzte gültige 12-Bit-Nutzlast der bidirektionalen Antwort, 0 bei KISS |

Die Typen heißen `DSHOT_RPM`, `DSHOT_TEMPERATURE`, `DSHOT_VOLTAGE`, `DSHOT_CURRENT`, `DSHOT_DEBUG1`, `DSHOT_DEBUG2`, `DSHOT_STRESS`, `DSHOT_STATUS` und `DSHOT_KISS_FRAME`. Ein KISS-Frame aktualisiert Temperatur, Spannung, Strom, Verbrauch und eRPM gemeinsam. Die Debug-Nutzdaten sind im unteren Byte von `dshotRaw()` enthalten.

EDT ist eine optionale Erweiterung des ESC. Die Konstanten `DSHOT_EDT_ENABLE` und `DSHOT_EDT_DISABLE` bezeichnen die Befehle 13 und 14. Zur Aktivierung sieht die EDT-Spezifikation mindestens sechs aufeinanderfolgende Aktivierungsbefehle vor. Der Core schaltet EDT nicht selbsttätig ein. Die verfügbaren Messwerte bestimmt der ESC.

## Zeitverhalten und Teststand

Die DShot-Übertragung läuft synchron. Während Senden und Abtasten sind Interrupts gesperrt. Die Tacho-Flanken können sich dadurch verschieben. Bei DShot150 mit Rückantwort sind bis zu ungefähr 310 µs Sperrzeit einzuplanen. KISS wartet mit eingeschalteten Interrupts auf die UART-Antwort. Die DShot-Funktionen aus dem normalen Sketch aufrufen. Das 24,5-MHz-Taktprofil und deaktiviertes Flash-Prefetch sind für die berechneten Zeiten erforderlich.

| Modus | Takte je Bit | Aktive Takte für 0 / 1 | Nominale Datenrate |
| --- | ---: | ---: | ---: |
| DShot150 | 163 | 61 / 122 | 150,3 kbit/s |
| DShot300 | 82 | 31 / 61 | 298,8 kbit/s |
| DShot600 | 41 | 15 / 31 | 597,6 kbit/s |

Die Tests prüfen den kompilierten Maschinencode anhand des CIP-51-Taktmodells sowie den Decoder mit synthetischen Antworten. Die realen Flanken, Pull-ups, ESC-Kompatibilität, Tacho-Abweichung und das Zusammenspiel der Signale auf Hardware sind noch nicht verifiziert.

### Referenzen

- [Silicon Labs EFM8BB2 Reference Manual](https://www.silabs.com/documents/public/reference-manuals/efm8bb2-rm.pdf) für CIP-51-Befehlszeiten, Crossbar, PCA und Timer
- [Betaflight DShot](https://betaflight.com/docs/wiki/guides/current/Dshot) für das Frameformat und die bidirektionale Übertragung
- [Extended DShot Telemetry](https://github.com/bird-sanctuary/extended-dshot-telemetry) für die Messwerttypen
- [Betaflight ESC sensor](https://github.com/betaflight/betaflight/blob/master/src/main/sensors/esc_sensor.c) für das KISS-Telemetrieformat
- [Noctua PWM specifications](https://cdn.noctua.at/media/Noctua_PWM_specifications_white_paper.pdf) für das übliche PWM- und Tachosignal bei PC-Lüftern
