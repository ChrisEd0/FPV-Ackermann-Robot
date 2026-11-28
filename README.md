# FPV Ackermann Robot

An open-source FPV robotic car featuring Wi-Fi video streaming, Ackermann steering, custom electronics, and PC keyboard control using Python.

## Overview

This project is a Wi-Fi controlled robotic car with an Ackermann steering system and FPV video transmission.

An **ESP32-CAM** provides a live video stream at **320 × 320 pixels**, while a separate ESP32 NodeMCU controls the motors and steering through a custom-designed PCB integrating a DRV8833 motor driver and voltage regulator.

The robot is remotely operated from a PC using a Python application that displays the FPV video and allows real-time control through the keyboard.

The project includes the firmware, mechanical design, PCB design, schematic, and manufacturing files.


## System Architecture

## Controls

| Keyboard | Function |
|---|---|
| `W` | Forward |
| `S` | Reverse |
| `A` | Steer left |
| `D` | Steer right |
| `Space` | Speed boost |

## Project Gallery

### Real Robot

Photograph of the assembled robotic platform.

![Real robot](images/real.jpeg)

### Python Control Interface

PC application used for FPV viewing and remote keyboard control.

![Python control interface](images/python.jpeg)

### Mechanical Design

3D CAD model of the robot assembly.

![3D robot model](images/modelo_3d.jpeg)

[View the 3D model on GrabCAD](https://grabcad.com/library/fpv-ackerman-robot-1)

### Electronics

#### Control Board

![Control PCB](images/placa_control.png)

#### PCB Design

![PCB design](images/placa_circuito.png)

#### Electronic Schematic

![Electronic schematic](images/esquematico.png)



## Author

Designed and developed as a robotics project integrating mechanical design, electronics, embedded programming, PCB development, and Python-based remote control.

