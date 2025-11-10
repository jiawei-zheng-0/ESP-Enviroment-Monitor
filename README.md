# Environmental Monitoring System

This ESP32 project demonstrates interfacing with a BME280 sensor for both on-demand data reading and background periodic polling of temperature, humidity, and air pressure data.
This sensor data can then be:
   - Displayed on a SSD1306 display
   - Sent to a web server via HTTP request
   - Turn on/off a LED depending on thresholds

## Demo
Demo video can be found at root of repo: Demo.mp4
https://github.com/standardbots-candidate/take-home-jia-wei-zheng/blob/main/Demo.mp4
<img src="./Demo.png" width="1080">

## Architecture

### Main Components:

1. **main.cpp**: Main application with FreeRTOS tasks
   - WiFi initialization
   - Background and active sensor polling task
   - Checks button press and whether 30 secs has elapsed for a sensor read

2. **Wifi**
   - Wrapper around ESP32 wifi station
   - Handles connection to AP

3. **BME280 Manager**
   - Wrapper for BME280 sensor driver
   - Handles initialization of BME280 sensor and I2C bus
   - Must be on a seperate bus from Display
   - Supports a background periodic sensor polling task (30 secs default) and instant sensor polling

4. **Display Manager**
   - Wrapper for SSD1306 display driver
   - Handles initialization of SSD1306 sensor
   - Allows for updating individual lines or entire screen with sensor data
   - Auto refreshes screen with each sensor poll
   - Display allows for 16x8 char display

5. **Button Manager**
   - Handles button setup and initialization
   - Contains callback for when button is pressed to signal to main loop for sensor poll

6. **LED Manager**
   - Handles LED setup and initialization
   - Allows turning on/off in response to sensor data and custom thresholds

7. **HTTP Logger**
   - Sets up a HTTP client to a web server
   - Sends a HTTP POST request to a server with sensor data in JSON format
   - Only tries to send if Wifi is connected
   - Allows for a server to store historical data and easy viewing

## Config
  - Most config settings can be found at top of main.cpp
  - esp-idf Main task stack size (ESP_MAIN_TASK_STACK_SIZE) must be set to 5120 or above

## Running
   - Requires esp-idf to be installed in order to build and flash onto ESP32 https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/index.html
   - BME280 sensor is mandatory
   - Wifi, button, LED, display are optional

## Button: Get current sensor reading
  - Takes immediate sensor measurement
  - Displays reading on screen

## LED: Temperature warning
  - Turns on when sensor detects temperature outside of threshold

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
I (1982666) BME280 Background Polling: T=27.5C, H=51.6%, P=1004hPa
I (1983116) DisplayManager: Display updated
I (1983126) HTTPLogger: Logging to server
I (1983206) HTTPLogger: HTTP POST Status = 201
I (2012676) BME280 Background Polling: T=27.5C, H=51.8%, P=1004hPa
I (2013196) DisplayManager: Display updated
I (2013206) HTTPLogger: Logging to server
I (2013276) HTTPLogger: HTTP POST Status = 201
I (2042686) BME280 Background Polling: T=27.5C, H=51.9%, P=1004hPa
```