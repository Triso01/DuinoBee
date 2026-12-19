# DuinoBee

An Arduino core for the **Silicon Labs EFM8BB21F16** in QFN20 and QSOP24.

Write `setup()` and `loop()` in the Arduino IDE and use the pin names from your schematic. If your LED is on P1.4, here's the whole sketch.

```cpp
void setup() {
  pinMode(P1_4, OUTPUT);
}

void loop() {
  digitalWrite(P1_4, HIGH);
  delay(500);
  digitalWrite(P1_4, LOW);
  delay(500);
}
```

DuinoBee uses SDCC, so sketches need to be valid C. You can use `Serial.println("Hello")`, but Arduino `String` and C++ libraries won't compile.

**Experimental** · Builds and [protocol tests](tests/) pass. Hardware testing is still pending.

[Install](#install-on-windows) · [Pinout](#pinout) · [Flashing](#flashing) · [PWM, tach and DShot](docs/Signals.md) · [Core API](hardware/duinobee/efm8/cores/duinobee/Arduino.h)

## Install on Windows

[Download the ZIP](https://github.com/Triso01/DuinoBee/archive/refs/heads/main.zip) and unzip it. Open PowerShell in the folder containing `install.py` and run this with Python 3.12 or newer.

```powershell
python install.py --sketchbook "$env:USERPROFILE\Documents\Arduino"
```

If you keep your sketchbook elsewhere, change the path to match. The installer downloads SDCC unless you pass `--system-sdcc`. For an upgrade, move the old `hardware/duinobee/efm8` folder out of your sketchbook first.

1. Restart the Arduino IDE and select **DuinoBee EFM8BB21F16**.
2. Under **Tools → Package**, choose the package on your board.
3. Open **File → Examples → DuinoBee → BeeBlink** and click **Verify**.

## Pinout

![EFM8BB21F16 top views for QFN20 and QSOP24. Gold dots mark pin 1.](docs/pinout.svg)

`LED_BUILTIN` is an alias for `P1_4`. BeeBlink expects an external LED with a series resistor from that pin to ground. That's pin **9** on QFN20 and **16** on QSOP24.

<details>
<summary>Pin numbers, ADC aliases and programming pins</summary>

| Sketch pin | GPIO # | ADC alias | QFN20 pin | QSOP24 pin | Function |
| --- | ---: | --- | ---: | ---: | --- |
| `P0_0` | 0 | A0 | 2 | 4 |  |
| `P0_1` | 1 | A1 | 1 | 3 |  |
| `P0_2` | 2 | A2 | 20 | 2 |  |
| `P0_3` | 3 | A3 | 19 | 1 |  |
| `P0_4` | 4 | A4 | 18 | 24 | UART TX |
| `P0_5` | 5 | A5 | 17 | 23 | UART RX |
| `P0_6` | 6 | A6 | 16 | 22 |  |
| `P0_7` | 7 | A7 | 15 | 21 |  |
| `P1_0` | 8 | A8 | 14 | 20 |  |
| `P1_1` | 9 | A9 | 13 | 19 |  |
| `P1_2` | 10 | A10 | 11 | 18 |  |
| `P1_3` | 11 | A11 | 10 | 17 |  |
| `P1_4` | 12 | A12 | 9 | 16 | `LED_BUILTIN` |
| `P1_5` | 13 | A13 | 8 | 15 |  |
| `P1_6` | 14 | A14 | 7 | 14 |  |
| `P1_7` | 15 | A15 | — | 13 |  |
| `P2_0` | 16 | A16 | — | 12 |  |
| `P2_1` | 17 | A17 | — | 11 |  |
| `P2_2` | 18 | A18 | — | 10 |  |
| `P2_3` | 19 | A19 | — | 9 |  |
| VDD | — | — | 4 | 6 | Supply |
| GND | — | — | 3, 12, center pad | 5 | Ground |
| RSTb | — | — | 5 | 7 | C2CK |
| `PIN_C2D` | 15 / 20 | — | 6 (P2.0) | 8 (P3.0) | Bootloader entry |

Keep C2D free for programming. GPIO 15 is C2D on QFN20 and P1.7 on QSOP24. See [datasheet tables 6.2 and 6.3](https://www.silabs.com/documents/public/data-sheets/efm8bb2-datasheet.pdf#page=41).

</details>

## Flashing

### With a C2 programmer

Choose **Sketch → Export Compiled Binary** (Ctrl+Alt+S). Open the sketch folder (Ctrl+K) and look in `build/duinobee.efm8.bb21/`. Load **`YourSketch.ino.hex`** into your C2 programmer. A full chip erase can remove the factory bootloader.

### Over UART

You'll need the [factory bootloader](https://www.silabs.com/documents/public/application-notes/an945-efm8-factory-bootloader-user-guide.pdf) and pySerial (`python -m pip install pyserial`). DuinoBee leaves the last 512 bytes of flash for the bootloader.

1. Connect a voltage-compatible USB UART adapter. TX goes to P0.5, RX to P0.4 and GND to GND.
2. Hold C2D low and pulse RSTb low. Wait at least 50 µs after RSTb goes high before releasing C2D.
3. Close the serial monitor, select the port and click **Upload**.
