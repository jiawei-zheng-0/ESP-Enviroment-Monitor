# Environmental Monitoring System

This ESP32 project demonstrates interfacing with a BME280 sensor for both on-demand data reading and background periodic polling of temperature, humidity, and air pressure data.
This project is able to send this sensor data to a display or a server.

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

## Running
   - Requires esp-idf to be installed in order to build and flash onto ESP32
   - esp-idf Main task stack size (ESP_MAIN_TASK_STACK_SIZE) must be set to 5120 or above
   - BME280 sensor is mandatory
   - Wifi, button, LED, display are optional

## Config
  - Most config settings can be found at top of main.cpp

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

### Terminal Output
```
I (295365) ButtonManager: Button pressed
I (295435) BME280Manager: Current reading: T=26.4C, H=55.7%, P=1004.6hPa
I (295635) DisplayManager: Display updated
I (295635) MAIN_APP: Logging to server
I (295885) HTTPLogger: HTTP POST Status = 201, content_length = 38
I (301195) DisplayManager: Display updated
I (301195) MAIN_APP: Logging to server
I (301465) HTTPLogger: HTTP POST Status = 201, content_length = 38
I (301945) BME280 Background Polling: T=26.4C, H=56.0%, P=1005hPa
```