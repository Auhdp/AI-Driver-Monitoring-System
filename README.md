# AI-Integrated HMI System for Driver Monitoring 🚗👁️

![Python](https://img.shields.io/badge/Python-3.8%2B-blue)
![Qt](https://img.shields.io/badge/Qt-6.x-green)
![YOLOv8](https://img.shields.io/badge/YOLOv8-AI-yellow)
![MediaPipe](https://img.shields.io/badge/MediaPipe-Vision-orange)
![ESP32](https://img.shields.io/badge/Hardware-ESP32-red)

## Overview
A real-time, closed-loop Driver Monitoring System (DMS) designed to prevent traffic accidents. This project uses Computer Vision to detect driver drowsiness and distraction, synchronizing the AI inferences with a Qt-based HMI dashboard and an ESP32 microcontroller for immediate visual, voice, and physical hardware alerts.

## Key Features
* **Drowsiness Detection:** Analyzes Eye Aspect Ratio (EAR) to detect sleepiness.
* **Distraction Detection:** Monitors Head Pose (Pitch, Yaw, Roll) to identify if the driver is not looking at the road.
* **Object Detection:** Fine-tuned YOLOv8 model to detect phone usage, eating/drinking, and seatbelt status.
* **Smart HMI Dashboard:** Built with Qt/QML to simulate a car's instrument cluster (Speed, RPM, Fuel) and display real-time AI status.
* **Hardware Intervention:** Communicates with an ESP32 via UART to trigger a buzzer and a steering wheel vibration motor (Servo).

## Tech Stack
* **AI & Vision:** Python, OpenCV, Ultralytics YOLOv8, Google MediaPipe.
* **UI/UX (HMI):** C++, Qt Framework, QML, QtTextToSpeech.
* **Hardware:** ESP32, Servo Motor, Buzzer.
* **Communication:** TCP/IP Socket (Localhost), Serial (UART).

## Tác giả
- **Họ tên:** Huỳnh Đặng Phương Âu  
- **Vai trò:** Thiết kế – Lập trình – Tích hợp hệ thống  
- **Sinh viên Công nghệ Kỹ thuật máy tính**
