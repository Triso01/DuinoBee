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

## Upload over UART

1. Connect a voltage-compatible USB UART adapter. Connect TX to P0.5, RX to P0.4 and GND to GND.
2. Hold C2D low, pulse RSTb low and release RSTb. Wait at least 50 µs before releasing C2D.
3. Close the serial monitor, select the port and click **Upload**.

| Package | C2D | RSTb |
| --- | --- | --- |
| QFN20 | Pin 6 | Pin 5 |
| QSOP24 | Pin 8 | Pin 7 |

Uploading replaces the application and requires the [factory bootloader](https://www.silabs.com/documents/public/application-notes/an945-efm8-factory-bootloader-user-guide.pdf). The core reserves the last 512 bytes of flash.

[Signal API](docs/Signals.md) · [Core header](hardware/duinobee/efm8/cores/duinobee/Arduino.h) · [Chip pinout](https://www.silabs.com/documents/public/data-sheets/efm8bb2-datasheet.pdf) · [Tests](tests/)
