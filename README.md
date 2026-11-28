# FPV Ackermann Robot

An open-source FPV robotic car featuring Wi-Fi video streaming, Ackermann steering, custom electronics, and PC keyboard control using Python.

## Overview

This project is a Wi-Fi controlled robotic car with an Ackermann steering system and FPV video transmission.

An **ESP32-CAM** provides a live video stream at **320 × 320 pixels**, while a separate ESP32 NodeMCU controls the motors and steering through a custom-designed PCB integrating a DRV8833 motor driver and voltage regulator.

The robot is remotely operated from a PC using a Python application that displays the FPV video and allows real-time control through the keyboard.

The project includes the firmware, mechanical design, PCB design, schematic, and manufacturing files.

## Features

- FPV video streaming using ESP32-CAM.
- 320 × 320 video resolution.
- Wi-Fi remote operation.
- Ackermann steering system.
- Custom control PCB.
- ESP32 NodeMCU controller.
- DRV8833 dual motor driver.
- Integrated voltage regulator.
- Servo-controlled steering.
- PC-based Python control interface.
- Keyboard driving.
- 3D CAD model.
- PCB schematic and Gerber files.

## System Architecture

### FPV Camera — ESP32-CAM

The ESP32-CAM captures and streams video over Wi-Fi, providing the first-person view used by the operator.

- Hardware: ESP32-CAM
- Resolution: 320 × 320 pixels
- Communication: Wi-Fi
- Function: Live FPV video transmission

### Robot Control Board

A custom PCB integrates the main electronics required for robot operation.

| Component | Function |
|---|---|
| ESP32 NodeMCU | Main controller and wireless communication |
| DRV8833 | DC motor control |
| Voltage regulator | Power regulation |
| Steering servo | Ackermann steering control |
| Custom PCB | Electronic integration |

### PC Control Interface

The robot is operated from a PC through a Python application.

The interface provides:

- Live FPV video.
- Keyboard-based movement control.
- Forward and reverse movement.
- Steering control.
- Speed control and boost.

## Controls

| Keyboard | Function |
|---|---|
| `W` | Forward |
| `S` | Reverse |
| `A` | Steer left |
| `D` | Steer right |
| `Space` | Speed boost |
| `W + S` | Stop |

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

[View the 3D model on GrabCAD](GRABCAD_LINK)

### Electronics

#### Control Board

![Control PCB](images/placa_control.png)

#### PCB Design

![PCB design](images/placa_circuito.png)

#### Electronic Schematic

![Electronic schematic](images/esquematico.png)

## Repository Structure

```text
FPV-Ackermann-Robot/
│
├── wifiCam/                 # ESP32-CAM firmware
│
├── control/                 # Robot control firmware
│
├── images/                  # Project images
│   ├── esquematico.png
│   ├── modelo_3d.jpeg
│   ├── placa_circuito.png
│   ├── placa_control.png
│   ├── python.jpeg
│   └── real.jpeg
│
├── archivos pcb/             # Proteus project and Gerber files
│
└── README.md
```

## Electronics Design Files

The PCB design and manufacturing files are included in the repository.

- Proteus project files.
- Electronic schematic.
- PCB layout.
- Gerber files for PCB manufacturing.

## Software

### ESP32-CAM Firmware

Located in the `wifiCam/` directory.

Responsible for video capture and FPV streaming.

### Robot Control Firmware

Located in the `control/` directory.

Responsible for receiving wireless commands and controlling the drive motors and steering servo.

### Python PC Controller

The PC application receives the camera stream and sends movement commands to the robot over Wi-Fi.

## Technologies

- ESP32
- ESP32-CAM
- Python
- Wi-Fi
- DRV8833
- PCB Design
- Proteus
- Gerber
- CAD
- 3D Printing
- Robotics

## Author

Designed and developed as a robotics project integrating mechanical design, electronics, embedded programming, PCB development, and Python-based remote control.

