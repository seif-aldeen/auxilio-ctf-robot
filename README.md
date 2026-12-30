# Auxilio CTF robot

**1st place · Robotics** &nbsp; · &nbsp; [Full case study](https://seif-aldeen.github.io/project.html?id=ctf-robot) · [Demo 1](https://drive.google.com/open?id=1q6E4peKtgWZiOEpSG3EqRzhe38YigY9x&usp=drive_fs) · [Demo 2](https://drive.google.com/open?id=160FFuD6hZGsMTHrk2Tj1dGeK4_R4V9nf&usp=drive_fs)

## What should the robot do when its path is blocked?

A state machine separates ordinary motion from obstacle recovery. My contribution was the control logic and sensor integration. Our team won first place at the IEEE HSB Capture the Flag competition.

[Auxilio competition robot with its sensing and drive hardware.](https://seif-aldeen.github.io/assets/projects/ctf-robot/01.webp) | [Auxilio V0.2 · Controller board and sensor headers in KiCad 3D Viewer.](https://seif-aldeen.github.io/assets/projects/ctf-robot/auxilio-top.webp) | [Auxilio V0.2 · KiCad routing around the controller and peripheral connectors.](https://seif-aldeen.github.io/assets/projects/ctf-robot/auxilio-layout.webp)
:---: | :---: | :---:
[![Auxilio competition robot with its sensing and drive hardware.](https://seif-aldeen.github.io/assets/projects/ctf-robot/01.webp)](https://seif-aldeen.github.io/assets/projects/ctf-robot/01.webp) | [![Auxilio V0.2 · Controller board and sensor headers in KiCad 3D Viewer.](https://seif-aldeen.github.io/assets/projects/ctf-robot/auxilio-top.webp)](https://seif-aldeen.github.io/assets/projects/ctf-robot/auxilio-top.webp) | [![Auxilio V0.2 · KiCad routing around the controller and peripheral connectors.](https://seif-aldeen.github.io/assets/projects/ctf-robot/auxilio-layout.webp)](https://seif-aldeen.github.io/assets/projects/ctf-robot/auxilio-layout.webp)

## Firmware · V0.2

[Controller sketch](Firmware/Auxilio/Auxilio.ino) · [Control logic](Firmware/Auxilio/Pilot.h) · [Setup and checks](Firmware/README.md)

The code here follows the competition build. It targets the original ESP32 with Bluepad32 4.1.0. It has a separate validation cycle.

## My contribution

I was responsible for the robot control system and software logic, including sensor integration, navigation behavior, and state machine development.

## Engineering decisions

- Used an explicit state-machine architecture
- Combined multiple sensors rather than trusting a single navigation input
- Designed recovery behavior for unpredictable competition states

> Sensors → navigation state → drive commands  
> Revised controller → separate bench verification

## Validation

Our team won first place. The revised controller has not been tested in that competition.

**Tools** &nbsp; ESP32 · Embedded Systems · Robotics · Sensor Fusion · State Machines · C++

[Portfolio](https://seif-aldeen.github.io/) · [More engineering projects](https://github.com/seif-aldeen)
