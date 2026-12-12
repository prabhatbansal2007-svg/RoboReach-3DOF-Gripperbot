# RoboReach — 3-DOF Robotic Arm & Gripper

3-DOF (4-servo) robotic manipulator arm and parallel-jaw gripper built by the IIT Mandi Robotronics contingent for **Techfest, IIT Bombay (Dec 2026)**.

![3-DOF Robotic Gripper CAD Assembly](<docs/final_assembly(2).png>)

## Overview
- **Mechanical & CAD Design:** Complete 3-DOF manipulator arm, locked base mount, and parallel-jaw gripper assembly modeled in **Onshape** for PLA 3D printing (`CAD/`).
- **Embedded Firmware:** Non-blocking **ESP32 (C++)** interrupt-driven PWM control firmware for 4-servo actuation (Shoulder, Elbow, Wrist, Claw) with FlySky receiver channel mapping, deadband filtering, and velocity ramping (firmware).

## Hardware & Tech Stack
- **Microcontroller:** ESP32
- **Actuators:** 4x Servo Motors (MG996R / MG995 / MG90S)
- **Control & Power:** FlySky 6-Channel PWM Receiver, 12V LiPo Battery + Buck Converter
- **Tools:** Onshape (3D CAD), Arduino IDE / C++

## Repository Structure
- [`CAD/`](CAD/) — Exported `.stl`  3D printable and engineering CAD files.
- [`firmware/`](firmware/) — ESP32 C++ interrupt-driven PWM servo control code.
- [`docs/`](docs/) — Isometric CAD renders and assembly views.

