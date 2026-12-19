# FSR Force Sensor Web App — Hardware Setup & User Guide

## 1. Hardware Overview

You have 5 FSR (Force Sensitive Resistor) sensors:
- 2 sensors for the **X axis** (X1, X2)
- 2 sensors for the **Y axis** (Y1, Y2)
- 1 sensor for the **Z axis** (force / size)

Each FSR is wired as a voltage divider:
- FSR between **VCC (3.3 V)** and the ADC pin
- 10 K pull-down resistor between the ADC pin and **GND**

When force increases, the FSR resistance drops, so the ADC pin voltage rises toward 3.3 V.

### Wiring Table

| Sensor | ESP32 GPIO | Role |
|--------|------------|------|
| X1     | GPIO32     | X axis sensor 1 |
| X2     | GPIO35     | X axis sensor 2 |
| Y1     | GPIO34     | Y axis sensor 1 |
| Y2     | GPIO39     | Y axis sensor 2 |
| Z      | GPIO36     | Z axis force sensor |

All 5 pins are **ADC1** on the ESP32 WROOM-32, which are safe to use while WiFi is active.

### Schematic (per sensor)

```
3.3 V ----\
           [FSR] ----+---- GPIO pin (ADC)
GND ----[10 K]--------+
```

Do not exceed 3.3 V on any GPIO pin. The ESP32 ADC is 12-bit (0–4095).

---

## 2. Software Setup (PlatformIO)

This project uses PlatformIO with the Arduino framework. No separate Arduino IDE installation is needed.

### Project structure

```
force_sensor_3d/
├── platformio.ini
├── src/
│   └── force_sensor_web.cpp   (main firmware + web server)
└── USAGE_AND_HARDWARE.md      (this file)
```

### platformio.ini

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
upload_port = COM4
monitor_speed = 115200
```

### Build & upload

From the project root:

```powershell
python -m platformio run -t upload --upload-port COM4
```

To capture all output (including errors) to a file:

```powershell
python -m platformio run -t upload --upload-port COM4 *> build_errors.txt
```

Or watch live while saving:

```powershell
python -m platformio run -t upload --upload-port COM4 | Tee-Object -FilePath build_errors.txt
```

---

## 3. First-Time Bootloader (Flash) Mode

If the upload fails with "Failed to connect" or "Timed out", put the ESP32 into bootloader mode:

1. Hold **GPIO0** to **GND** (the 6th pin from the micro-USB on the right side of the WROOM-32 dev board).
2. Press and release the **EN / RESET** button.
3. Release GPIO0.
4. In Device Manager, you should see a new COM port (the bootloader).
5. Run the upload command again.
6. After upload, power-cycle the board (unplug/replug USB) to run the app.

---

## 4. Using the Web App

### Connect

1. Power on the ESP32.
2. On your phone/laptop, connect to WiFi network: **`uStepper-Force`** (open network, no password).
3. Open a browser and go to: **`http://192.168.4.1`**

The page will auto-poll the ESP32 every 150 ms (adjustable).

### What the page shows

| Section | Meaning |
|---------|---------|
| **X1, X2, Y1, Y2, Z cards** | Filtered ADC value (0–4095) and raw ADC value for each sensor |
| **X Diff** | X1 − X2 (useful for differential X force) |
| **Y Diff** | Y2 − Y1 (useful for differential Y force) |
| **Z Raw** | Z axis filtered reading |
| **Force Bars (X, Y, Z)** | Diverging bar graphs centered at 50% (ADC = 2048). Bar grows right for force above center, left for below center. |
| **Remove Offsets** | Subtracts the current resting reading from all sensors so no-force = 0 diff. |
| **Clear Offsets** | Disables offset subtraction. |
| **Reconnect** | Reloads the page. |

### Offset removal (tare)

Before measuring, press **Remove Offsets** with no force applied. This stores the resting ADC values as the baseline. Subsequent readings show only the change from rest. Press **Clear Offsets** to return to raw values.

---

## 5. Troubleshooting

| Symptom | Likely cause | Fix |
|---------|--------------|-----|
| All values read ~0 | FSR/resistor wiring reversed, or GND not connected | Check that 10 K goes to GND and FSR to 3.3 V; verify common GND |
| All values read ~4095 | Pin shorted to 3.3 V | Check for solder bridges |
| Values never change | FSR not making contact, or wrong pin | Verify pin mapping matches table above |
| "Failed to connect" on upload | ESP32 not in bootloader mode | Use GPIO0-to-GND + EN reset sequence |
| WiFi AP not visible | ESP32 crashed or not running | Power-cycle; check Serial Monitor at 115200 for boot log |
| Bars don't move | Offsets active masking changes | Press **Clear Offsets** |

---

## 6. Pin Reference (for future use)

```
X1 -> GPIO32
X2 -> GPIO35
Y1 -> GPIO34
Y2 -> GPIO39
Z  -> GPIO36
```

Web UI: `http://192.168.4.1`
WiFi SSID: `uStepper-Force`
