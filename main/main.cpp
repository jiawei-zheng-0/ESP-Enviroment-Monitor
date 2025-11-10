#include <stdio.h>
#include <thread>
#include <chrono>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "BME280Manager.hpp"
#include "DisplayManager.hpp"
#include "HTTPLogger.hpp"
#include "BUttonManager.hpp"
#include "LEDManager.hpp"
#include "Wifi.hpp"

// Wifi config
constexpr const char* WIFI_SSID = "SSID"; // REMEMBER TO FILL WIFI IN
constexpr const char* WIFI_PASSWORD = "PASSWORD"; // REMEMBER TO FILL WIFI IN
constexpr const char* SERVER_URL = "http://192.168.1.2:3000"; // REMEMBER TO FILL WIFI IN

// I2C config
constexpr uint32_t I2C_FREQUENCY = 400'000;
// Note: We could have display and BME280 on same bus but can't due to limitations in SSD1306 lib
constexpr i2c_port_t BME280_I2C_BUS = I2C_NUM_1;
constexpr gpio_num_t BME280_SDA_PIN = GPIO_NUM_21;
constexpr gpio_num_t BME280_SCL_PIN = GPIO_NUM_22;

// I2C bus for display is handled by menuconfig, it is I2C_NUM_0 by default
//constexpr i2c_port_t DISPLAY_I2C_BUS = I2C_NUM_0;
constexpr gpio_num_t DISPLAY_SDA_PIN = GPIO_NUM_18;
constexpr gpio_num_t DISPLAY_SCL_PIN = GPIO_NUM_19;

// Button pin
constexpr gpio_num_t BUTTON_PIN = GPIO_NUM_4;

// LED pin
constexpr gpio_num_t LED_PIN = GPIO_NUM_5;

// Sensor thresholds to trigger LED
constexpr float MIN_TEMPERATURE = 15.0f; // celsius
constexpr float MAX_TEMPERATURE = 30.0f; // celsius
constexpr float MIN_HUMIDITY = 30.0f;    // percentage
constexpr float MAX_HUMIDITY = 70.0f;    // percentage

// 30 secs default polling delay for background polling
constexpr uint32_t SENSOR_POLL_INTERVAL_MS = 30'000;

// Types of sensor reads, instant and last polling data
enum class SensorReadType
{
    READ_POLLING_DATA,
    READ_INSTANT_DATA
};

static constexpr const char* TAG = "MAIN_APP";

// Read data from sensor
SensorData readSensor(BME280Manager& bme_manager, SensorReadType read_type)
{
    SensorData new_data = (read_type == SensorReadType::READ_POLLING_DATA)
                            ? bme_manager.getLatestData() 
                            : bme_manager.readCurrentData();
    if (!new_data.valid)
    {
        return new_data;
    }
    return new_data;
}

extern "C" void app_main(void)
{
    using namespace std::chrono_literals;

    ESP_LOGI(TAG, "Starting..");

    ESP_LOGI(TAG, "Creating Components...");
    Wifi wifi{WIFI_SSID, WIFI_PASSWORD};

    BME280Manager bme_manager{BME280_SDA_PIN, BME280_SCL_PIN, I2C_FREQUENCY, BME280_I2C_BUS};
    bme_manager.setPollingInterval(SENSOR_POLL_INTERVAL_MS);
    bme_manager.startBackgroundPolling();

    DisplayManager display_manager{DISPLAY_SDA_PIN, DISPLAY_SCL_PIN, I2C_FREQUENCY};

    HttpLogger http_logger{SERVER_URL};

    ButtonManager button_manager{BUTTON_PIN};

    LEDManager led_manager{LED_PIN};
    led_manager.setTemperatureThresholds(MIN_TEMPERATURE, MAX_TEMPERATURE);
    led_manager.setHumidityThresholds(MIN_HUMIDITY, MAX_HUMIDITY);

    ESP_LOGI(TAG, "System ready!");

    //We do an inital sensor read but don't send out since high chance wifi hasnt connected
    auto inital_data = readSensor(bme_manager, SensorReadType::READ_INSTANT_DATA);
    display_manager.displaySensorData(inital_data);
    led_manager.updateLed(inital_data);

    uint64_t last_polling_update_ms = 0;

    // Main application loop
    while (true)
    {
        // Check for button press for instant reading
        if (button_manager.getButtonPress() == ButtonEvent::BUTTON_PRESSED)
        {
            ESP_LOGI(TAG, "Button Pressed!");
            SensorData new_data = readSensor(bme_manager, SensorReadType::READ_INSTANT_DATA);
            display_manager.displaySensorData(new_data);
            led_manager.updateLed(new_data);
            http_logger.sendSensorData(new_data);
            ESP_LOGI(TAG, "Current reading: T=%.1fC, H=%.1f%%, P=%.0fhPa",
                    new_data.temperature,
                    new_data.humidity,
                    new_data.pressure / 100.0f);
        }
        // Automatic background display update
        else if (uint64_t current_time_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
                current_time_ms - last_polling_update_ms >= SENSOR_POLL_INTERVAL_MS)
        {
            SensorData new_data = readSensor(bme_manager, SensorReadType::READ_POLLING_DATA);
            display_manager.displaySensorData(new_data);
            led_manager.updateLed(new_data);
            http_logger.sendSensorData(new_data);
            ESP_LOGI(TAG, "BME280 Background Polling T=%.1fC, H=%.1f%%, P=%.0fhPa",
                    new_data.temperature,
                    new_data.humidity,
                    new_data.pressure / 100.0f);
            last_polling_update_ms = current_time_ms;
        }

        //vTaskDelay(pdMS_TO_TICKS(100));
        std::this_thread::sleep_for(100ms);
    }
}
