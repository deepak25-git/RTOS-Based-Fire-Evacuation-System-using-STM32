# ARM Cortex-M4 Intelligent Fire Evacuation System

**Developed by: [Deepak Yadav K](https://github.com/deepak25-git)**


![STM32](https://img.shields.io/badge/Platform-STM32_F446RE-blue?style=flat) ![FreeRTOS](https://img.shields.io/badge/RTOS-STM32FreeRTOS-orange?style=flat) ![Python](https://img.shields.io/badge/Python-3.x-blue?style=flat) ![Language](https://img.shields.io/badge/Language-C%2B%2B-yellowgreen?style=flat) ![Sensors](https://img.shields.io/badge/Sensors-DS18B20_%7C_MQ--2-lightgrey?style=flat)

## Overview
An RTOS-based intelligent fire evacuation system built on the STM32 Nucleo F446RE (ARM Cortex-M4) using STM32FreeRTOS. The system features concurrent sensor monitoring, fire detection logic, actuator control, and LCD display updates using FreeRTOS tasks to ensure a deterministic, low-latency response to fire events.

## Features
- **Dual-Sensor Fire Detection**: Uses a DS18B20 temperature sensor and an MQ-2 smoke/gas sensor for verification.
- **Automated Emergency Exit**: Uses an SG90 servo motor to automatically open an exit gate upon fire detection.
- **Real-time Feedback**: 16x2 I2C LCD displays live temperature, smoke levels, and system status (FIRE / SAFE).
- **Immediate Actuation**: Buzzer and LED alarms trigger instantly upon fire detection.
- **PC Audio Alert System**: Python-based audio alert system streams MP3 fire alerts on a PC upon receiving UART serial trigger codes.
- **True Multitasking**: Built with FreeRTOS, managing multiple concurrent tasks (Sensor Reading, Logic, Actuators, and LCD).

## Components Used
- ARM Cortex-M4 STM32 Nucleo F446RE
- DS18B20 Temperature Sensor (Pin D2)
- MQ-2 Smoke / Gas Sensor (Pin A1)
- SG90 Servo Motor (Pin D9)
- 16x2 I2C LCD Display (PCF8574 at address 0x27)
- Buzzer (Pin D8) & LED (Pin D7)
- PC / Laptop for Python Audio Alert System

## System Architecture

```mermaid
graph LR
    subgraph Sensors
        DS[DS18B20 Temp]
        MQ[MQ-2 Smoke]
    end
    
    subgraph STM32F446RE Cortex-M4
        RTOS[FreeRTOS Core]
    end
    
    subgraph Outputs
        S[Servo Exit Gate]
        A[Buzzer & LED]
        L[16x2 I2C LCD]
        PC[PC Audio Alert]
    end

    DS -->|1-Wire| RTOS
    MQ -->|ADC| RTOS
    
    RTOS -->|PWM| S
    RTOS -->|Digital| A
    RTOS -->|I2C| L
    RTOS -->|UART| PC
```

## Software Architecture (FreeRTOS)
The system uses FreeRTOS to manage four concurrent tasks. Below is the scheduling and data flow architecture:

```mermaid
sequenceDiagram
    participant S as TaskSensors<br/>(Pri 2)
    participant Q as FreeRTOS Queues
    participant L as TaskLogic<br/>(Pri 2)
    participant A as TaskActuators<br/>(Pri 1)

    loop Every 1500ms
        S->>Q: Write Temp & Smoke
        S->>UART: Transmit Telemetry
    end
    
    loop Every 300ms
        L->>Q: Read Sensor Data
        alt Fire condition met
            L->>L: Set fireDetected = true
            L->>UART: Transmit "FIRE"
        else Safe condition
            L->>L: Set fireDetected = false
        end
    end
    
    loop Every 200ms
        A->>L: Check fireDetected
        A->>Hardware: Update Servo, Buzzer, LED
    end
```

## File Structure
- `sketch_apr7a/sketch_apr7a.ino`: The main FreeRTOS application code for the STM32 microcontroller.
- `audio.py`: A Python script that listens to UART serial data to play the emergency audio alert on the PC.
- `fire_alert.mp3`: The audio file used by the PC alert system.
- `endsem.ioc`, `Core/`, `Drivers/`, `MDK-ARM/`: STM32CubeIDE/CubeMX project files.

## How to Run
1. **STM32 Hardware**: 
   - Connect the sensors, LCD, servo, buzzer, and LED to the STM32 Nucleo according to the defined pins.
   - Flash the `sketch_apr7a/sketch_apr7a.ino` code using the Arduino IDE (ensure STM32duino and STM32FreeRTOS support are installed).
2. **Audio Alert System (PC)**:
   - Make sure you have Python 3 installed.
   - Install required dependencies: `pip install pyserial pygame`
   - Modify the COM port in `audio.py` (e.g., `COM7`) to match your STM32 Nucleo's serial port.
   - Run the script: 
     ```sh
     python audio.py
     ```
   - *Note: ensure `fire_alert.mp3` is in the same directory as the script or update its absolute path inside `audio.py` before running.*

## Hardware Results

### Hardware Setup
*(Hardware connections before fire detected)*
![Hardware Setup](assets/hardware_setup.png)

### After Fire Detected
*(LED ON, Servo Opens, LCD shows "FIRE")*
![After Fire Detected](assets/after_fire_detected.png)

### Serial Monitor Outputs

| Condition | UART Output | System Response |
| :--- | :--- | :--- |
| System startup | `SYSTEM_START` | Servo closes (0°), LED OFF, LCD shows T:-- S:-- |
| Normal operation (no fire) | `DATA:28.3,122` | LCD updates, all actuators idle |
| Smoke only detected (smoke > 500) | `DATA:29.1,612 → FIRE` | Servo opens (90°), Buzzer ON, LED ON, Python plays alert |
| Temperature only exceeded (>35°C) | `DATA:36.5,140 → FIRE` | Full evacuation actuation triggered |
| Both conditions triggered | `DATA:38.2,780 → FIRE` | All actuators active, audio looping |
| Fire condition cleared | `DATA:27.0,98 → SAFE` | Servo closes (0°), Buzzer OFF, LED OFF, audio stops |
