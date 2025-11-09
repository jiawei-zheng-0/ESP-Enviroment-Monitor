#include <stdio.h>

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

// Wifi config
constexpr const char* WIFI_SSID = "SSID"; // REMEMBER TO FILL WIFI IN
constexpr const char* WIFI_PASSWORD = "PASSWORD"; // REMEMBER TO FILL WIFI IN
constexpr const char* SERVER_URL = "http://192.168.1.2:3000";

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

static constexpr const char* TAG = "MAIN_APP";

bool isWifiConnected()
{
    wifi_ap_record_t ap_info;
    return esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK;
}

void wifiEventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        ESP_LOGI(TAG, "Wifi disconnected, retrying...");
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        auto event = static_cast<ip_event_got_ip_t *>(event_data);
        ESP_LOGI(TAG, "Wifi connected! IP: " IPSTR, IP2STR(&event->ip_info.ip));
    }
}

esp_err_t initWifi()
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifiEventHandler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_START, &wifiEventHandler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &wifiEventHandler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifiEventHandler, NULL));

    wifi_config_t wifi_config = {};
    strcpy((char *)wifi_config.sta.ssid, WIFI_SSID);
    strcpy((char *)wifi_config.sta.password, WIFI_PASSWORD);

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Wifi connecting to %s...", WIFI_SSID);
    return ESP_OK;
}

// Instant read for button press
SensorData instant_read(BME280Manager& bme_manager, DisplayManager& display_manager, LEDManager& led_manager)
{
    SensorData new_data{};
    if (bme_manager.isInitialized())
    {
        ESP_LOGI(TAG, "Button pressed: Instant read");
        new_data = bme_manager.readCurrentData();

        if (new_data.valid)
        {
            ESP_LOGI(TAG, "Instant: T=%.1fC H=%.1f%% P=%.0fhPa",
                        new_data.temperature,
                        new_data.humidity,
                        new_data.pressure / 100.0f);
            if (display_manager.isInitialized())
            {
                display_manager.displaySensorData(new_data);
            }
            if (led_manager.isInitialized())
            {
                led_manager.updateLed(new_data);
            }
        }
        else
        {
            ESP_LOGW(TAG, "Read from sensor failed");
        }
    }
    return new_data;
}

// Auto read every 30 secs
SensorData auto_read(BME280Manager& bme_manager, DisplayManager& display_manager, LEDManager& led_manager)
{
    SensorData new_data{};
    if (bme_manager.isInitialized())
    {
        new_data = bme_manager.getLatestData();

        if (new_data.valid)
        {
            ESP_LOGI(TAG, "Background Polling: T=%.1fC H=%.1f%% P=%.0fhPa",
                        new_data.temperature,
                        new_data.humidity,
                        new_data.pressure / 100.0f);

            if (display_manager.isInitialized())
            {
                display_manager.displaySensorData(new_data);
            }
            if (led_manager.isInitialized())
            {
                led_manager.updateLed(new_data);
            }
        }
    }
    return new_data;
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Starting..");

    initWifi();

    ESP_LOGI(TAG, "Creating Components...");
    BME280Manager bme_manager;
    DisplayManager display_manager;
    HttpLogger http_logger;
    ButtonManager button_manager;
    LEDManager led_manager;

    // Initialize BME280 sensor
    auto ret = bme_manager.init(BME280_SDA_PIN, BME280_SCL_PIN, I2C_FREQUENCY, BME280_I2C_BUS);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "BME280 setup completed successfully!");
        bme_manager.setPollingInterval(SENSOR_POLL_INTERVAL_MS);
        bme_manager.startBackgroundPolling();
    }
    else
    {
        ESP_LOGE(TAG, "BME280 initialization failed");
    }

    // Initialize display
    ret = display_manager.init(DISPLAY_SDA_PIN, DISPLAY_SCL_PIN, I2C_FREQUENCY);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "Display setup completed successfully!");
    }
    else
    {
        ESP_LOGE(TAG, "Display initialization failed");
    }

    // Initialize HTTP logger
    vTaskDelay(pdMS_TO_TICKS(3000)); // Give wifi time to connect
    ret = http_logger.init(SERVER_URL);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "HTTP Logger setup completed successfully!");
    }
    else
    {
        ESP_LOGE(TAG, "HTTP Logger initialization failed");
    }

    // Initialize button
    ret = button_manager.init(BUTTON_PIN);
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "Button Manager setup completed successfully!");
    }
    else
    {
        ESP_LOGE(TAG, "Button Manager initialization failed, continuing without button...");
    }

    // Initialize LED manager
    ret = led_manager.init(LED_PIN);
    if (ret == ESP_OK)
    {
        led_manager.setTemperatureThresholds(MIN_TEMPERATURE, MAX_TEMPERATURE);
        led_manager.setHumidityThresholds(MIN_HUMIDITY, MAX_HUMIDITY);
        ESP_LOGI(TAG, "LED Manager setup completed successfully!");
    }
    else
    {
        ESP_LOGE(TAG, "LED Manager initialization failed, continuing without LED...");
    }

    if (display_manager.isInitialized())
    {
        display_manager.displayTextOnLine(0, "Waiting for ");
        display_manager.displayTextOnLine(1, "Inital Read...");
    }

    uint64_t last_polling_update_time = 0;
    ESP_LOGI(TAG, "System ready!");
    instant_read(bme_manager, display_manager, led_manager);
    instant_read(bme_manager, display_manager, led_manager);

    // Main application loop
    while (true)
    {
        SensorData new_data{};
        uint64_t current_time_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;

        // Check for button press for instant reading
        if (button_manager.getButtonPress() == ButtonEvent::BUTTON_PRESSED)
        {
            new_data = instant_read(bme_manager, display_manager, led_manager);
        }

        // Automatic background display update
        if (current_time_ms - last_polling_update_time >= SENSOR_POLL_INTERVAL_MS)
        {
            new_data = auto_read(bme_manager, display_manager, led_manager);
            last_polling_update_time = current_time_ms;
        }

        // Send HTTP POST if new sensor data was received
        if (new_data.valid)
        {
            if (isWifiConnected() && http_logger.isInitialized())
            {
                ESP_LOGI(TAG, "Logging to server");
                http_logger.sendSensorData(new_data);
            }
            else
            {
                ESP_LOGI(TAG, "Wifi not connected, skipping HTTP log");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}