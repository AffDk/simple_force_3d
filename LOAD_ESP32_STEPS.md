# ESP32 Force Sensor Code Loading and Build Status

## Pin Definitions (CRITICAL - DO NOT FORGET)

| Sensor | GPIO Pin | Description |
|--------|----------|-------------|
| **X1** | **32** | FSR X1 input pin |
| **X2** | **35** | FSR X2 input pin |
| **Y1** | **34** | FSR Y1 input pin |
| **Y2** | **39** | FSR Y2 input pin |
| **Z** | **36** | FSR Z input pin |


### Code Status: **UPLOADED AND RUNNING**

The firmware has been successfully built and uploaded to the ESP32. Key features:

**Sensor Reading Functionality:**
- 5 FSR sensors with correct pin mapping:
  - X1 (GPIO32)
  - X2 (GPIO35)
  - Y1 (GPIO34)
  - Y2 (GPIO39)
  - Z (GPIO36)
- Moving average filters (12-sample window) on all sensors
- X difference (X1 - X2)
- Y difference (Y2 reading, Y1 also available)
- Z reading (single sensor)
- Offset removal functionality
- JSON API output

**Bar Plot Fix Applied:**
- **maxVal = 2048** (ADC middle value) instead of 4095
- Bars centered at 50% (no force = 50% bar)
- Bars respond to force changes (above/below 50%)
- Bar text updated accordingly for X, Y, and Z

**Web Interface:**
- Create a web app
- Features:
  - Direct pin readouts: X1, X2, Y2, Z ADC values
  - X Diff, Y Diff, Z Raw differences
  - 3 Bar plots: X (blue), Y (yellow), Z (orange)
  - "Remove Offsets" button
  - Threshold control

## Your Bootloader Method

1. **Ground GPIO0 pin to GND** momentarily (6th pin from micro-USB on right side)
2. **See boot loader in Laptop Device Manager** - your key indicator
3. **Upload firmware** using Arduino IDE Ctrl+U or pio command with appeared COM port
4. **Connect to WiFi `uStepper-Force`**, open `http://192.168.4.1`
5. **Test** - sensor readings and bar plots should appear for all axes (X, Y, Z)



---

**Pin Reference Table for Future Use:**
```
X1 -> GPIO32
X2 -> GPIO35
Y1 -> GPIO34
Y2 -> GPIO39
Z  -> GPIO36
```