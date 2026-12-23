# IoT-Based Safe Security System with Fingerprint Verification

An ESP32 smart safe that opens with a registered fingerprint, tracks items stored inside, and reports activity to the owner through a Telegram bot.

**My role:** Circuit Design, Embedded Dev, and IoT Dev.

## Prototype

<img src="public/images/safe-design.webp" alt="Safe prototype with OLED and fingerprint sensor" width="600">

## Features

- Fingerprint access with the AS608 sensor
- User enrollment, deletion, and listing from Telegram (admin only)
- Item detection that reports who stored or removed an item
- Automatic locking after the door stays closed for 5 seconds
- Alarm and notification after 3 failed attempts
- Fingerprint access keeps working without Wi-Fi

## How It Works

```mermaid
flowchart TD
    A[Scan fingerprint] --> B{Registered?}
    B -- No --> C[Deny and beep]
    C --> D{3 failed attempts?}
    D -- Yes --> E[Alarm and Telegram alert]
    B -- Yes --> F[Unlock and notify]
    F --> G[Door closed for 5 s]
    G --> H[Lock and check item]
    H --> I[Report item changes]
```

## Hardware

| Component            | Function                 |
| -------------------- | ------------------------ |
| ESP32                | Main controller          |
| AS608                | Fingerprint verification |
| HC-SR04              | Item detection           |
| HW-201 IR sensor     | Door status              |
| SG90 servo           | Lock                     |
| Buzzer               | Feedback and alarm       |
| 0.96" OLED (SSD1306) | Status display           |
| 2x 18650 battery     | Power                    |

## Pin Map

| Device                | ESP32 pin |
| --------------------- | --------- |
| Servo                 | 13        |
| AS608 (ESP32 RX / TX) | 16 / 17   |
| HC-SR04 (TRIG / ECHO) | 18 / 19   |
| OLED (SDA / SCL)      | 21 / 22   |
| Buzzer                | 27        |
| IR sensor             | 32        |

> The HC-SR04 ECHO pin outputs 5 V. Use a voltage divider before GPIO 19.

## Schematic

<img src="public/images/safe-schematic.webp" alt="Wiring diagram" width="600">

## Telegram Bot

<img src="public/images/safe-telegram.webp" alt="Telegram bot conversation" width="300">

| Command   | Action                           |
| --------- | -------------------------------- |
| `/start`  | Show the menu                    |
| `/enroll` | Register a fingerprint (ID 1-10) |
| `/delete` | Remove a user                    |
| `/list`   | List registered IDs              |

## Folders

- `final/` - main firmware
- `testing/` - component test
- `public/images/` - photo, schematic, and bot screenshot

## Setup

1. Install ESP32 board package 2.0.17.
2. Install these libraries: Adafruit Fingerprint Sensor, Adafruit SSD1306, Adafruit GFX, ESP32Servo, UniversalTelegramBot, ArduinoJson.
3. Create a bot with @BotFather and get your numeric Telegram ID.
4. Upload with board `ESP32 Dev Module`, send `/start` to the bot, then `/enroll`.
