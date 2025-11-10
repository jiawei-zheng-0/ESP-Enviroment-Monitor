#include "LEDManager.hpp"
#include "esp_log.h"

static constexpr const char* TAG = "LedManager";

LEDManager::LEDManager(gpio_num_t led_pin) :
                        led_pin_{led_pin}
{
    auto ret = init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize LEDManager: %s", esp_err_to_name(ret));
        return;
    }
    initialized_ = true;
    ESP_LOGI(TAG, "LEDManager initialized");
}

LEDManager::~LEDManager()
{
    if (initialized_)
    {
        gpio_reset_pin(led_pin_);
    }
}

esp_err_t LEDManager::init()
{
    ESP_LOGI(TAG, "Initializing LED on GPIO%d", led_pin_);

    gpio_config_t io_conf{};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = 1 << led_pin_;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;

    auto ret = gpio_config(&io_conf);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to init LED GPIO: %s", esp_err_to_name(ret));
        return ret;
    }

    // Turn LED off at start
    gpio_set_level(led_pin_, 0);
    led_state_ = false;

    initialized_ = true;
    ESP_LOGI(TAG, "LED manager initialized successfully");

    return ESP_OK;
}

void LEDManager::setTemperatureThresholds(float min_temp, float max_temp)
{
    min_temp_ = min_temp;
    max_temp_ = max_temp;
    ESP_LOGI(TAG, "Temperature thresholds set to %.1fC - %.1fC", min_temp, max_temp);
}

void LEDManager::setHumidityThresholds(float min_humidity, float max_humidity)
{
    min_humidity_ = min_humidity;
    max_humidity_ = max_humidity;
    ESP_LOGI(TAG, "Humidity thresholds set: %.1f%% - %.1f%%", min_humidity, max_humidity);
}

void LEDManager::updateLed(const SensorData& data)
{
    if (!initialized_ || !data.valid)
    {
        return;
    }

    bool turn_on = false;

    // Check temp thresholds
    if (data.temperature < min_temp_ || data.temperature > max_temp_)
    {
        turn_on = true;
        if (data.temperature < min_temp_)
        {
            ESP_LOGI(TAG, "Temp under threshold");
        }
        else
        {
            ESP_LOGI(TAG, "Temp over threshold");
        }
    }

    // Disabled for now
    // Check humidity thresholds
    /* if (data.humidity < min_humidity_ || data.humidity > max_humidity_)
    {
        turn_on = true;
        if (data.humidity < min_humidity_)
        {
            ESP_LOGI(TAG, "Humidity under threshold");
        }
        else
        {
            ESP_LOGI(TAG, "Humidity over threshold");
        }
    } */
    setLed(turn_on);
}

void LEDManager::setLed(bool state)
{
    if (!initialized_)
    {
        return;
    }
    // If curr state == desired state then do nothing
    if (state == led_state_)
    {
        return;
    }

    gpio_set_level(led_pin_, state ? 1 : 0);
    led_state_ = state;
    ESP_LOGI(TAG, "LED turned %s", state ? "ON" : "OFF");
}
