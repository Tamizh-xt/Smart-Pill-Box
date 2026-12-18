# 💊 IoT Smart Pill Box

An ESP32-based smart pill box that **reminds patients to take their medicine and automatically detects whether it was actually taken**. Missed doses are logged to the cloud so caregivers and family can monitor them remotely from an Android app.

## 📌 Problem Statement
Medication non-adherence is a major healthcare problem, especially for elderly patients and people with chronic illnesses. Patients forget doses, and caregivers have no way to know whether medicine was really taken. Commercial smart pill dispensers are expensive.

## 💡 Solution
This project places a **1 kg load cell under the pill box**. Before each scheduled dose, the system records the box's weight. If the weight drops during the monitoring window, the pills were taken and all alarms are cancelled automatically. If not, a buzzer alarm sounds and the missed dose is logged to **Firebase**. The patient never has to press a button.

## ✨ Features
- Automatic pill-taken detection using a load cell (no manual input)
- Accurate scheduling with a DS3231 real-time clock, even through power cuts
- Buzzer alarms when the dose is not taken
- Missed-dose history stored in Firebase Realtime Database
- Alarm time can be changed remotely from Firebase, with no reprogramming
- Live status, weight and baseline weight sent to an Android app
- 16×2 LCD shows time, period (Morning/Evening) and status
- Detects when the pill box is removed ("BOX MISSING")
- Low cost: under ₹1500

## 🧰 Hardware Used
| Component | Purpose |
|---|---|
| ESP32 NodeMCU | Main microcontroller with built-in Wi-Fi |
| HX711 + 1 kg load cell | Measures pill box weight |
| DS3231 RTC (CR2032 backup) | Keeps accurate time |
| 16×2 LCD (I²C) | Local display |
| Passive piezo buzzer module | Medication alarm |
| Breadboard + jumper wires | Prototyping |

## 🔌 Pin Connections
| Component | Pin | ESP32 |
|---|---|---|
| DS3231 RTC | VCC / GND / SDA / SCL | 3V3 / GND / GPIO 21 / GPIO 22 |
| HX711 | VCC / GND / DT / SCK | VIN (5V) / GND / GPIO 4 / GPIO 5 |
| LCD 16×2 (I²C) | VCC / GND / SDA / SCL | VIN / GND / GPIO 21 / GPIO 22 |
| Buzzer | VCC / GND / I/O | 3V3 / GND / GPIO 13 |

The LCD and RTC share the same I²C bus (SDA/SCL).

![Circuit Diagram](images/circuit-diagram.png)

## ⚙️ How It Works
1. **Startup:** the ESP32 connects to Wi-Fi and Firebase, then starts the RTC and load cell.
2. **Schedule:** it reads the medicine time (hour and minute) from Firebase every second.
3. **Baseline capture:** at `m+1` minutes past the scheduled time, it records the box weight as the baseline.
4. **Monitoring:** if the weight falls more than 0.3 g below the baseline, the status becomes **PILLS TAKEN** and the alarms are skipped.
5. **Alarm:** if the pills are not taken, the buzzer sounds.
6. **Reset and log:** at `m+3` minutes the system resets and saves the result (date, time, period, status) to Firebase.
7. **Live updates:** weight, baseline and status go to Firebase every second for the Android app.

### LCD Display
- Line 1: `HH:MM:SS Morning`
- Line 2: `St:Waiting` / `St:PILLS TAKEN` / `St:BOX MISSING`

## ☁️ Firebase Structure
```
test/
 ├── period: "Morning"
 ├── Morning/  { h: 8,  m: 0 }
 ├── Evening/  { h: 20, m: 0 }
 ├── currentStatus
 ├── currentWeight
 ├── baseLine
 └── log/  (missed dose history)
```

## 📚 Libraries Required
`Wire` · `LiquidCrystal_I2C` · `RTClib` · `HX711` · `WiFi` · `Firebase ESP Client`

## 🚀 Getting Started
1. Open `smart_pill_box/smart_pill_box.ino` in Arduino IDE.
2. Install the libraries above.
3. Copy `secrets.h.example` to `secrets.h` and add your Wi-Fi and Firebase details.
4. Calibrate your load cell and update `MY_OFFSET` and `MY_SCALE`.
5. If the LCD shows blank squares, change the I²C address from `0x27` to `0x3F`.
6. Select **ESP32 Dev Module**, upload, and open Serial Monitor at 9600 baud.

## 📱 Android App
Built with Android Studio. It reads from Firebase every 2 seconds and shows the live status, weight, baseline weight and the full missed-dose log.

## 🌍 Applications
- Elderly home care
- Hospital medication monitoring
- Chronic illness management (diabetes, hypertension, cardiac)
- Remote caregiver monitoring

## 🔮 Future Work
- Multiple compartments (Morning / Afternoon / Evening)
- Push notifications in the Android app
- AI-based missed-dose pattern prediction
- Weight history and dosage trend analysis
- PIN or fingerprint access to logs
- Temperature-compensated load cell
- Rechargeable battery
- Multi-user support for whole families

## 🎯 SDG Alignment
- **SDG 3:** Good Health and Well-Being
- **SDG 10:** Reduced Inequalities, as a low-cost alternative to commercial smart pill dispensers

## 🙏 Acknowledgment
Thanks to Wokwi Online Simulator, Arduino IDE, the Electronics Club of GRI, and my teammates, seniors and course teacher.

## 🔗 References
[Wokwi](https://wokwi.com) · [Arduino IDE](https://www.arduino.cc/en/software) · [ESP32 Docs](https://docs.espressif.com) · [Android Studio](https://developer.android.com/studio) · [Firebase](https://firebase.google.com)
