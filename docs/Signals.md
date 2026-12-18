# Signal API

Choose pins in your sketch. Each signal needs its own pin. Check the return value of each `Begin` call for conflicts.

| Package | Available pins |
| --- | --- |
| QFN20 | `P0_0`–`P0_7`, `P1_0`–`P1_6` |
| QSOP24 | All of the above plus `P1_7` and `P2_0`–`P2_3` |

C2D is reserved. UART0 uses P0.4 and P0.5 when active.

## PWM

Three hardware channels share one clock. Using one input leaves two outputs.

| Call | Effect |
| --- | --- |
| `pwmBegin(pin)` | Select the input for fast PWM around 25 kHz. |
| `pwmRead()` / `pwmReadPermille()` | Measure HIGH duty from 0–100 or 0–1000. |
| `pwmReadHz()` | Return the last measured frequency. Zero means no valid period. |
| `analogWrite(pin, duty)` | Set a push-pull output from 0–255. |
| `pwmWrite(pin, duty)` | Same output, returns false if unavailable. |
| `pwmSetFrequency(hz)` | Set all outputs to the nearest supported frequency and return it in Hz. Default is 23,926 Hz. |
| `pwmEnd()` / `pwmDetach(pin)` | Release the input or an output. |

A disconnected input can read 100% due to the weak pull-up. Check `pwmReadHz()` when you need to detect edges.

## Tachometer output

| Call | Effect |
| --- | --- |
| `tachoBegin(pin, 2)` | Set up open-drain output with two pulses per revolution. |
| `tachoWrite(1500)` | Generate 50 Hz in the background at 1,500 RPM and two pulses per revolution. |
| `tachoStop()` / `tachoEnd()` | Stop pulses or release the pin. |

Use a compatible pull-up voltage. Never connect 12 V directly to a GPIO. The maximum output is 1 kHz. Invalid requests return false and leave the previous rate active.

## DShot controller

`dshotBegin(pin, DSHOT300, DSHOT_BIDIR)` selects one channel. Speeds are `DSHOT150`, `DSHOT300` and `DSHOT600`.

| Mode | Feedback |
| --- | --- |
| `DSHOT_NORMAL` | Transmit only |
| `DSHOT_BIDIR` | Same-wire eRPM and optional [extended telemetry](https://github.com/bird-sanctuary/extended-dshot-telemetry) |
| `DSHOT_KISS` | Separate 115200 baud telemetry on P0.5. Uses UART0 exclusively. |

| Call | Effect |
| --- | --- |
| `dshotWrite(value)` | Send one throttle frame (48–2047) or stop (0). |
| `dshotCommand(n)` | Send one command (0–47) with the telemetry bit set. |
| `dshotSend(value, request)` | Set the 11-bit value and telemetry bit directly. |
| `dshotStop()` | Send one stop frame. |
| `dshotEnd()` | Release the channel without sending a stop frame. |

Your sketch controls frame timing, arming and command repetition. A failed telemetry read can still mean the ESC received the command. Test with the mechanical load removed. DShot briefly blocks interrupts, which can delay tachometer edges by roughly 310 µs at DShot150.

### Telemetry

| Calls | Result |
| --- | --- |
| `dshotError()`, `dshotTelemetryType()` | Last error and updated field. Type 0 means no new data. |
| `dshotERPM()`, `dshotRPM(14)` | Electrical RPM or mechanical RPM for a 14-pole motor. |
| `dshotRpmAge()` | Milliseconds since valid RPM, or `0xFFFFFFFF` before the first reading. |
| `dshotTemperatureC()`, `dshotVoltageMv()`, `dshotCurrentMa()` | °C, mV and mA |
| `dshotConsumptionMah()` | KISS consumption in mAh |
| `dshotStress()`, `dshotStatus()`, `dshotRaw()` | EDT stress, status and raw bidirectional payload |

Getters retain the last valid value. See [Signals.h](../hardware/duinobee/efm8/cores/duinobee/Signals.h) for error and telemetry constants.
