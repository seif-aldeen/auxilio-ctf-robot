# Auxilio

Open Auxilio/Auxilio.ino with the ESP32 + Bluepad32 4.1.0 board package and select ESP32 Dev Module (original ESP32, 30-pin DevKit V1). Keep Pilot.h beside it. The Arduino package index is [here](https://raw.githubusercontent.com/ricardoquesada/esp32-arduino-lib-builder/master/bluepad32_files/package_esp32_bluepad32_index.json). This is the later V0.2 firmware.

Pair one GameSir Nova Lite in Android mode with Home + A. For the next connection use Home in the same mode. The serial monitor at 115200 shows range, mode and PWM. Lift the wheels and disconnect the gripper horn for the first check. Verify motorSign, steering and gripper travel before installing the horn.

- Connect with both sticks centred and buttons released for 250 ms. Manual becomes ready automatically. No Start button required. Manual never applies sonar braking.
- Left stick controls drive and steering. Right X can steer when left X is neutral. B toggles the manual PWM ceiling between 225 and 105 out of 255. LB or D-pad Up opens to 160 degrees and RB or D-pad Down closes to 70 degrees in Manual.
- X with sticks centred starts autonomous obstacle navigation directly. Release it. Leave the controller connected and untouched. Another X returns to Manual after neutral. A immediately disables drive and gripper PWM and requires neutral before Manual resumes.
- Deflecting a stick during Auto latches a stop in Auto. Release and press X to exit. Missing or stale sonar, insufficient clearance, four unsuccessful pivots or 20 seconds also latch a stop. A lost controller or 300 ms without fresh reports disables outputs and resets to Manual.
- Read the serial monitor for MANUAL, LIMIT, AUTO and BLOCKED. Calibrate gripper limits, PWM ceiling, stopping distance and pivot time before driving.

## Connection and gripper checks

- With only the ESP32 connected to USB you can check the controller and PWM commands. Leave JP1 open when using USB. The gripper and rangefinders need regulated 5 V at J5. For standalone operation disconnect USB before fitting JP1.
- WAIT DATA means the Bluetooth link is up but a gamepad report has not arrived. A failed initial link is released after 3.5 seconds. Normal idle controls do not trigger this startup timeout. STALE PAD means the report stream stopped. Centre the sticks and release the controls to rearm after reports resume.
- In RUN MANUAL, hold Down or RB for one second, then Up or LB. Look for GRIP CLOSE 70deg 1300us and GRIP OPEN 160deg 2200us after travel. BTN and HAT show the last decoded buttons and D-pad bits. The angle is a target and the pulse is calculated from the PWM duty register. Neither confirms physical movement.
- With USB facing down, J4 reads GND, +5 V, signal from left to right. If the pulse changes but the gripper does not move, check J4 supply during motion and the signal path from GPIO13 through R11 (330 ohms). Disconnect power before checking resistance or changing wiring.
- To turn off the Nova Lite hold Home for five seconds. Its [internal sleep timer](https://gamesir.com/support/manuals/gamesir-nova-lite) operates independently of the robot.

## Match strategy

The local rule book on pages 6–8 includes a 10-point deduction for switching to manual during specified autonomous stages. Align before the obstacle corridor, start Auto with X and keep the sticks centred. Only return to Manual for the next stage when permitted, or stop immediately if needed. Use limited speed for flag pickup and full speed on a clear return. The four rangefinders cannot identify flags, opponents, the exit or scoring zones. This code does local obstacle navigation and cannot certify a scoring run. It does not reverse autonomously.

## Wiring on the assembled robot

Read the connectors from top to bottom. The two front sensors are plugged into the opposite printed labels to keep the cables straight. The firmware already accounts for this.

| Connector | Printed position | Installed sensor | TRIG GPIO | ECHO GPIO |
| --- | --- | --- | --- | --- |
| J6 | Left | Left (L) | 23 | 22 |
| J7 | Front right | Front left (FL) | 21 | 19 |
| J8 | Front left | Front right (FR) | 18 | 17 |
| J9 | Right | Right (R) | 16 | 4 |

The serial monitor lists L, FL, FR and R in this order. With the drive disabled and the sensors powered, move a target close to each sensor separately. Check the corresponding distance before enabling Auto.

L298N ENA IN1 IN2 IN3 IN4 ENB use 32 33 25 26 27 14. Gripper is GPIO13.
