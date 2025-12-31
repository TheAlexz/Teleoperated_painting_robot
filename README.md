# 3 DOF Teleoperated Painting Robot

This project consists of a mechatronic robot designed for teleoperated painting, utilizing a 3 Degrees of Freedom (DOF) robotic arm mounted on a differential drive mobile base. The system is controlled remotely using an **Xbox One controller** interfaced through a laptop running **LabVIEW**, which transmits commands via Bluetooth to an **Arduino-based** receiver on the robot.

---

## System Architecture

The project is divided into two main environments:

1. **Control Station (Master):** A LabVIEW application (`proyecto_final_sin_delay_servo.vi`) reads inputs from an Xbox One controller, processes the data, and sends formatted command strings over a COM port via Bluetooth.
2. **Robotic Unit (Slave):** An Arduino microcontroller running `RECEIVER.ino` receives these strings, parses the data, and translates it into physical movement through various motor drivers.

---

## Hardware Components

### Actuators

* **DC Motors (2x):** Used for differential drive (movement of the base) controlled via an H-Bridge.
* **Bipolar Stepper Motor (1x):** Powers the **Translation Mechanism** (vertical movement) using an **A4988/DRV8825** driver.
* **Unipolar Stepper Motors (2x):** Control the **"Primer Eslabon"** (First Link) and **"Segundo Eslabon"** (Second Link) of the arm using **ULN2003** drivers.
* **Servo Motor (1x):** Used for the end-effector or manipulator actuation.

### Control & Communication

* **Microcontroller:** Arduino (Mega/Uno compatible).
* **Communication:** Bluetooth module (SoftwareSerial).
* **Input:** Xbox One Controller.

---

## Software Specifications

### LabVIEW Control Logic

The LabVIEW program performs three primary steps in a loop:

1. **Open Connection:** Establishes a connection with the Xbox One controller with events disabled.
2. **Read State:** Captures the current position of sticks, triggers, and buttons.
3. **Command Concatenation:** It bundles these values into specific strings (e.g., "PWMi", "PWMd", "Sizq") to be sent to the robot.

### Arduino Firmware (`RECEIVER.ino`)

The firmware manages the real-time execution of movements. It listens for strings ending with the **'%'** character.

**Command Parsing Table:**

| Command Prefix | Function | Description |
| :--- | :--- | :--- |
| `PWMi` / `PWMd` | DC Motor Speed | Sets PWM for Left/Right wheels. |
| `Sizq` / `Sder` | DC Motor Direction | Sets rotation direction for wheels. |
| `TrTra` | Translation Stepper | Controls the vertical movement (Up/Down/Stop). |
| `Pr` | First Link | Controls the first unipolar stepper link. |
| `SgEs` | Second Link | Controls the second unipolar stepper link. |
| `Servomot` | Manipulator | Sets the servo position (Open/Closed). |

---

## Pin Configuration (Arduino)

| Component | Pins | Details |
| :--- | :--- | :--- |
| **Bluetooth (SoftwareSerial)** | 0 (RX), 1 (TX) | 9600 Baud rate. |
| **Bipolar Stepper** | 2 (DIR), 3 (STEP) | 200 steps per revolution. |
| **Unipolar Stepper 1** | A0, A1, A2, A3 | IN11 - IN14. |
| **Unipolar Stepper 2** | A4, A5, 12, 13 | IN21 - IN24. |
| **DC Motor A (Right)** | 9 (PWM), 10, 8 | AI1, AI2 for direction. |
| **DC Motor B (Left)** | 5 (PWM), 7, 6 | BI1, BI2 for direction. |
| **Servo Motor** | 11 | Manipulator control. |

---

## How to Run

1. **Hardware Setup:** Ensure the robot's Bluetooth module is powered and the motor drivers are connected to their respective pins as defined in `RECEIVER.ino`.
2. **Arduino:** Upload `RECEIVER.ino` to the microcontroller.
3. **LabVIEW:**
    * Connect the Xbox One controller to the laptop.
    * Open `proyecto_final_sin_delay_servo.vi`.
    * Select the correct **COM port** associated with the Bluetooth module.
    * Run the VI to begin teleoperation.
