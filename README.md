# STM32 Interactive Stepper Motor Control ⚙️⚡

![Microcontroller](https://img.shields.io/badge/Microcontroller-NUCLEO--F401RE-blue)
![Motor Driver](https://img.shields.io/badge/Motor_Driver-L6474-red)
![Framework](https://img.shields.io/badge/Framework-STM32CubeIDE%20%7C%20HAL-lightgrey)
![Language](https://img.shields.io/badge/Language-C-00599C)

## 📌 Overview
This repository contains an embedded C firmware designed to interactively control a **bipolar stepper motor** using the STM32 NUCLEO-F401RE development board and the X-NUCLEO-IHM01A1 expansion shield (equipped with the STMicroelectronics L6474 driver).

## 📦 Software Package & Base Setup
The project is built upon the official **X-CUBE-SPN1** software expansion package provided by STMicroelectronics:
🔗 [X-CUBE-SPN1 Download Page](https://www.st.com/en/embedded-software/x-cube-spn1.html)

The original compressed archive contains:
* Ready-to-use examples for various Nucleo boards.
* Drivers for motor control.
* Abstract libraries for the SPI interface.
* Technical documentation and user manuals.

Once downloaded and extracted, the main directory `STM32CubeExpansion_SPN1_V1.11.0` provides the fundamental folder structure for developing and understanding the project.

## 🚀 Project Modifications: Interactive UART Control
Starting from the basic single-motor example (`IHM01A1_ExampleFor1Motor`) provided in the ST package, the source code was significantly modified to introduce an **Interactive UART Interface**. 

Unlike the standard example which runs a hardcoded loop, this custom firmware allows the user to control the motor in real-time via a Serial Terminal (115200 baud). 
Features include:
* **Dynamic Step Mode Switching:** Seamlessly switch between **Full-Step** (max torque) and **1/16 Microstepping** (smooth movement). The firmware automatically recalculates internal multipliers (`stepsPerRev`) and adapts the `MaxSpeed`.
* **Angle-Based Positioning:** Move the motor to a specific relative angle (e.g., `90°`, `-180°`).
* **Advanced Motion Control:** Soft/Hard stops, forward/backward continuous rotation.

## 📄 Detailed Documentation (IT)
For a complete explanation of the hardware setup, HAL configurations, and the C code logic behind the UART interface, **please refer to the detailed PDF report (in Italian)** included in this repository: `Relazione Controllo StepperMotor - Salvatore Coppa.pdf`.

## 💻 UART Command Interface
Connect to the Nucleo board via a Serial Terminal (e.g., PuTTY, TeraTerm) using `115200 8-N-1` to access the interactive menu:

| Key | Command | Technical Description |
| :---: | :--- | :--- |
| `A` | **Forward** | Continuous forward rotation (`FORWARD`). |
| `D` | **Backward** | Continuous backward rotation (`BACKWARD`). |
| `S` | **Soft Stop** | Decelerates according to the active profile until completely stopped. |
| `H` | **Hard Stop** | Immediate stop, keeping the H-bridges active to maintain Holding Torque. |
| `G` | **Go to Angle** | Prompts for an angle in degrees and performs a relative move. |
| `F` | **Full Step Mode** | Stops the motor, sets `STEP_MODE_FULL`, limits MaxSpeed to 200 step/s, and sets steps/rev to 200. |
| `M` | **Microstepping Mode** | Stops the motor, sets `STEP_MODE_1_16`, increases MaxSpeed to 2000 step/s, and sets steps/rev to 3200. |

## ⚙️ How to Build and Flash
1. Clone this repository.
2. Open **STM32CubeIDE**.
3. Import the project: `File > Import > Existing Projects into Workspace`.
4. Compile and flash the binary onto the NUCLEO-F401RE board.
