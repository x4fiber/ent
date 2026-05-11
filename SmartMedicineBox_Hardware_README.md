# SmartMedicineBox Hardware

SmartMedicineBox is a family-connected smart medicine box prototype based on **ESP32**.  
It combines **BLE communication**, **OLED display**, **voice playback**, and **buzzer alerts** to support safer medicine management at home.

The hardware prototype works together with a mini program.  
The mini program sends BLE commands to the medicine box, and the box responds with screen messages, audio prompts, and alert sounds.

---

# 1. Main Functions

- BLE connection with the mini program
- OLED display for medicine status and medicine name
- Voice playback through DFPlayer Mini
- Buzzer alerts for reminders and expiry warnings
- Support for medicine-related commands:
  - add medicine
  - delete medicine
  - take-medicine reminder
  - expired medicine alert
  - stop alert

---

# 2. Hardware Components

- ESP32 development board
- OLED display (I2C)
- RTC module
- Active buzzer
- DFPlayer Mini
- Speaker
- External power supply module
- Connecting wires / breadboard

---

# 3. Technology Stack

- **Microcontroller:** ESP32  
- **Communication:** Bluetooth Low Energy (BLE)  
- **Display:** OLED via I2C  
- **Audio:** DFPlayer Mini + speaker  
- **Alert:** buzzer  
- **Development Environment:** Arduino IDE  

---

# 4. Hardware Connections

## OLED

- VCC -> 3.3V
- GND -> GND
- SDA -> GPIO21
- SCL -> GPIO22

## Buzzer

- IO -> GPIO18
- VCC -> 5V or 3.3V
- GND -> GND

## DFPlayer Mini

- RX <- ESP32 TX (default: GPIO17)
- TX -> ESP32 RX (default: GPIO16)
- VCC -> external 5V
- GND -> GND
- Speaker -> SPK_1 / SPK_2

## RTC

- Connected through I2C with the OLED
- SDA -> GPIO21
- SCL -> GPIO22

> Note: All modules must share a common GND.

---

# 5. Voice Track Mapping

The DFPlayer Mini uses fixed audio files stored on a TF card.

- `0001.mp3` - medicine added successfully
- `0002.mp3` - medicine type 1
- `0003.mp3` - medicine type 2
- `0004.mp3` - medicine deleted
- `0007.mp3` - time to take medicine
- `0008.mp3` - medicine expired

---

# 6. BLE Command Protocol

The mini program sends simple BLE commands in the following format:

```text
COMMAND|MEDICINE_CODE|MEDICINE_NAME
```

## Examples

```text
ADD|MED1|Ibuprofen
ADD|MED2|VitaminC
DELETE|MED1|Ibuprofen
REMIND|MED1|Ibuprofen
EXPIRED|MED1|Ibuprofen
STOP||
```

## Command Meaning

### ADD

OLED shows medicine information and DFPlayer plays the add prompt.

### DELETE

OLED shows delete status and DFPlayer plays the delete prompt.

### REMIND

OLED shows a take-medicine reminder and DFPlayer plays the reminder audio.

### EXPIRED

OLED shows expired status, DFPlayer plays the expiry warning, and the buzzer keeps alerting.

### STOP

Stops buzzer and audio alerts.

---

# 7. Current Prototype Logic

The current prototype already supports:

- medicine name display on OLED
- long medicine name scrolling on OLED
- BLE-triggered audio and buzzer response
- different voice feedback for different medicine states
- family-care related reminder interaction through the mini program

This version is designed as a working prototype for demonstration and validation.

---

# 8. Development Notes

This hardware system was built as part of the SmartMedicineBox project, which focuses on:

- medicine expiry management
- active reminders
- family-connected medication supervision
- low-cost household healthcare support

The prototype was developed under real project constraints and has been iterated based on user feedback.

---

# 9. Future Improvement Directions

Planned future improvements include:

- stronger RTC-based independent reminder logic
- richer medicine-specific voice support
- better family supervision features
- cloud synchronization
- pharmacy integration
- upgrade from mini program to app-based services

---

# 10. Arduino Libraries Used

Please install the following libraries in Arduino IDE before uploading the code:

- `Adafruit GFX Library`
- `Adafruit SSD1306`
- `DFRobotDFPlayerMini`
- ESP32 BLE libraries:
  - `BLEDevice`
  - `BLEServer`
  - `BLEUtils`
  - `BLE2902`

---

# 11. How to Run

1. Open the project in **Arduino IDE**
2. Install the required libraries
3. Select the correct **ESP32 board**
4. Select the correct **COM port**
5. Upload the `.ino` file
6. Power the hardware correctly
7. Open the mini program and connect to the device named:

```text
MedicineBox
```

---

# 12. Project Positioning

SmartMedicineBox is not just a medicine reminder device.  
It is a **family-connected smart medication management system** designed to improve medication safety, support elderly users, and reduce caregiver anxiety.

---

# 13. Authors

SmartMedicineBox hardware prototype developed by the project team for academic innovation and entrepreneurship application.
