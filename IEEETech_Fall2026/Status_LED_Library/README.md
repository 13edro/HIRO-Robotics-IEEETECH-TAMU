# HIRO Status

IEEE Tech – Texas A&M University | HIRO Vanguard Project

An Arduino add-on for the Blinky System Heartbeat & Power Status Indicator project (TR-01-A Cortex). It uses the official HIRO and HIRO_RealTime libraries and runs a separate FreeRTOS task for LED updates.

## Requirements and installation

- Raspberry Pi Pico family board using the Arduino-Pico (rp2040) core with **FreeRTOS SMP** enabled.
- Official [HIRO](https://github.com/TakamoriRobot/HIRO) and [HIRO_RealTime](https://github.com/TakamoriRobot/HIRO_RealTime) libraries, and their Servo dependency.
- Arduino IDE: Sketch > Include Library > Add .ZIP Library, then select HIRO_Status.zip. Alternatively place the HIRO_Status directory in the Arduino sketchbook libraries directory and restart the IDE.
- Open File > Examples > HIRO Status > Status_Test. Use Serial Monitor at 9600 baud.

## API

```cpp
#include <HIRO.h>
#include <HIRO_Status.h>
HIRO hiro;

void setup() {
  if (!startup_blue(hiro)) return;
}
void loop() {}
```

Call `startup_blue(hiro)` once from setup, **instead of** `hiro.begin()`. It waits for a new Button A press, permanently stops blue LED writes, calls `hiro.begin()`, and uses `neutralStanceRT()` to establish the neutral stance. It returns true on successful initialization; if false, do not issue movement commands. Reset to retry. Do not start a motion task before it returns true.

After startup, call `active_green()` before an action and `idle_green()` after it finishes or safely stops. Call `error_red()` when your application detects a problem. These are status setters, not motion or emergency-stop commands. They are ignored until startup succeeds. Error indication after startup can be cleared with `idle_green()` when the application has resolved the problem. Coordinate calls from multiple tasks: the latest state wins. Do not write RGB pins elsewhere.

| State | LED pattern |
| --- | --- |
| Standby | Blue: 100 ms on / 100 ms off; servo signals not attached |
| Initializing | Solid green while establishing neutral stance |
| Idle | Green: 100 ms on / 900 ms off |
| Active | Solid green |
| Error | Red: three 100 ms pulses every 2 seconds |

Task creation failure uses solid red as a fallback. Startup detects task-creation failure, LED startup timeout and neutral-stance timeout. It does not measure battery voltage or confirm physical servo position. Servos may still receive electrical power in standby, and a startup failure after attachment may leave them attached. Error indication does not remove power or stop movement by itself.

## Examples (v1.0.2)

- Status_Test: serial commands 0, 1, 2 test the patterns without additional motion.
- Rotate_Test: send 1 for a short rotation (ROTATION_SPEED = 12, 3-second automatic stop), 0 to interrupt and return to neutral. Green stays solid through the return, then blinks again. Support the robot while testing.

- Dance_Test: send 1 to execute one cycle of the official [Demo_Dance](https://github.com/TakamoriRobot/HIRO/blob/main/examples/Demo_Dance/Demo_Dance.ino) choreography. Uses the original HIRO movement library at the original speeds, with HIRO_RealTime for the final neutral stance. Send 0 to stop between movement calls (not immediately; the movement functions are blocking). The independent status task holds solid green during the dance and return, then restores the heartbeat. No random RGB writes. A neutral-stance timeout sets red and inhibits additional actions until reset. The original choreography is credited in THIRD_PARTY_LICENSES.txt. Repair damaged legs before running movement examples.

## Hardware and limitations

Pins: red GP7, green GP6, blue GP8, Button A GP1 (active HIGH, INPUT_PULLDOWN). These match the working startup sketch and TR-01-A pinout. The blue LED is only written before servo attachment to mitigate the observed loss of servo holding torque; its root cause is not diagnosed. Never call startup_blue again to return to standby while the servos are attached.

This package refactors the working sketch; the refactor and examples still need compilation and hardware validation on the target board.
