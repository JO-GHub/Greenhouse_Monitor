# Greenhouse Environmental Monitor
**IoT system for automated environmental control with real-time monitoring**

## Description
Complete greenhouse monitoring solution with WiFi connectivity and web dashboard. Automatically controls ventilation based on sensor readings and provides remote monitoring capabilities.

## Features
- Multi-sensor environmental monitoring (air/soil temperature, humidity, light)
- WiFi connectivity with ThingSpeak data logging
- Real-time web dashboard hosted on Azure
- Automated fan control with hysteresis logic
- Custom PCB design with mixed-signal layout
- Watchdog timer for system reliability
- Sensor validation and error handling
- LCD display for local status monitoring

## Hardware Requirements
- ATmega328P microcontroller
- DHT20 air temperature/humidity sensor
- DS18B20 waterproof soil temperature sensor
- ESP8266 WiFi module
- RGB LCD display (16x2)
- Light dependent resistor (LDR)
- 5V relay module with 12V DC fan
- Custom PCB with professional layout
- Power supply (12V DC)

## File Structure
```
firmware/     - ATmega328P C code
hardware/     - Eagle schematics, PCB layout, BOM
web/          - HTML dashboard with live data
docs/         - Complete project documentation
```

## Build Instructions
```bash
# Upload firmware using Arduino IDE
# Deploy web files to Azure Web App
# Configure ThingSpeak API channel
```

## Usage
**Remote Monitoring:**
Access live dashboard at [Environment Monitor](https://project-environmentcontroller-hvdreth6h9dwdsaj.northeurope-01.azurewebsites.net/)

**Local Operation:**
System displays readings on LCD and automatically controls fan based on environmental conditions.

## Technical Specifications
- **Language:** C/C++ (Arduino framework)
- **Architecture:** Custom PCB with ATmega328P
- **Communication:** I2C (DHT20, LCD), 1-Wire (DS18B20), UART (ESP8266)
- **Connectivity:** WiFi 802.11 b/g/n, ThingSpeak API
- **Control Logic:** Hysteresis-based fan control with user-adjustable thresholds
- **Reliability:** Hardware watchdog timer, automatic WiFi reconnection

## System Modules
- `Environmental_Controller_Final_Version.ino` - Main firmware with sensor integration
- `ControllerWebsite.html` - Real-time web dashboard
- `style.css` - Dashboard styling and responsive layout
- Eagle PCB files - Custom circuit board design
- Project documentation - Complete technical report

## Author
Joseph Oddi Obong - Computer Engineering Student, TU Dublin

## Acknowledgments
Built using course-provided sensor libraries from TU Dublin Project module.

## License
MIT License - see LICENSE file for details
