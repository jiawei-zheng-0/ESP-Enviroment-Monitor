# Environmental Monitoring System

This ESP32 project demonstrates interfacing with a BME280 sensor for both on-demand data reading and background periodic polling of temperature, humidity, and air pressure data.


## Architecture

### Main Components:

1. **main.cpp**: Main application with FreeRTOS tasks
   - WiFi initialization
   - Background and active sensor polling task
   - Checks button press and whether 30 secs has elapsed for a sensor read

2. **BME280 Manager**
   - Wrapper for BME280 sensor
   - Handles initialization of BME280 sensor
   - Contains background periodic sensor polling task and instant polling

3. **Display Manager**
   - Wrapper for SSD1306 display
   - Handles initialization of SSD1306 sensor
   - Allows for updating individual lines or entire screen with sensor data

4. **Button Manager**
   - Handles button setup and initialization
   - Contains callback for when button is pressed to signal to main loop for sensor read

5. **LED Manager**
   - Handles LED setup and initialization
   - Allows turning on/off in response to sensor data

6. **HTTP Logger**
   - Sets up a HTTP client
   - Sends a HTTP POST request to a server with sensor data
   - Allows for a server to store historical data and easy viewing
   - If Wifi is off, this Logger wont run

## Button: Get current sensor reading
  - Takes immediate sensor measurement
  - Displays reading on screen

## LED: Temperature warning
  - Turns on when sensor detects temperature outside of given range

### Data Format
The ESP32 sends JSON data every 30 seconds by default to a server:
```json
{
   "timestamp":1502,
   "temperature":26.437319,
   "humidity":44.636055,
   "pressure":101054.453125
}
```
