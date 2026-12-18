# DuinoBee

Arduino core for the **Silicon Labs EFM8BB21F16** (QFN20 and QSOP24). Write C-compatible Arduino sketches with GPIO, 10-bit ADC, timers, UART, [PWM, tachometer output and DShot telemetry](docs/Signals.md).

**Experimental.** Builds and protocol tests pass. Hardware validation is pending. The SDCC compiler supports C only, so C++ libraries and Arduino `String` are unavailable.

## Install on Windows

[Download the ZIP](https://github.com/Triso01/DuinoBee/archive/refs/heads/main.zip), extract it and run these commands from the project folder with Python 3.12 or newer.

```powershell
python install.py --sketchbook "$env:USERPROFILE\Documents\Arduino"
python -m pip install pyserial  # UART uploads only
```

The installer downloads SDCC into the core folder. Use `--system-sdcc` to use an existing installation. To upgrade, move the old `hardware/duinobee/efm8` folder outside your sketchbook first.

Restart the Arduino IDE, select **DuinoBee EFM8BB21F16** and choose your **Package**. Open **File → Examples → DuinoBee → BeeBlink** and click **Verify**. The example uses an external LED with a series resistor on P1.4.

## Pins and sketches

Use the port name in your sketch. For example, `P1_4`, `12` and `LED_BUILTIN` all select P1.4. The physical pin number depends on the package.

<details>
<summary>Full pinout · QFN20 and QSOP24</summary>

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
| GND | — | — | 3, 12 | 5 | Ground |
| RSTb | — | — | 5 | 7 | C2CK |
| `PIN_C2D` | 15 / 20 | — | 6 (P2.0) | 8 (P3.0) | Bootloader entry |

Keep C2D free for programming. GPIO 15 is C2D on QFN20 and P1.7 on QSOP24. See [datasheet tables 6.2 and 6.3](https://www.silabs.com/documents/public/data-sheets/efm8bb2-datasheet.pdf#page=41).

</details>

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

Use `Serial.println("Hello")` for text and `Serial.printNumber(analogRead(A8))` for numbers.

## Upload over UART

1. Connect a voltage-compatible USB UART adapter. Connect TX to P0.5, RX to P0.4 and GND to GND.
2. Hold C2D low, pulse RSTb low and release RSTb. Wait at least 50 µs before releasing C2D.
3. Close the serial monitor, select the port and click **Upload**.

| Package | C2D | RSTb |
| --- | --- | --- |
| QFN20 | Pin 6 | Pin 5 |
| QSOP24 | Pin 8 | Pin 7 |

Uploading replaces the application and requires the [factory bootloader](https://www.silabs.com/documents/public/application-notes/an945-efm8-factory-bootloader-user-guide.pdf). The core reserves the last 512 bytes of flash.

[Signal API](docs/Signals.md) · [Core header](hardware/duinobee/efm8/cores/duinobee/Arduino.h) · [Pinout](#pins-and-sketches) · [Tests](tests/)
