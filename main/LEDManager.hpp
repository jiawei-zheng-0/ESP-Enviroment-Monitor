#pragma once

#include "driver/gpio.h"
#include "esp_err.h"
#include "BME280Manager.hpp"

class LEDManager
{
public:
    LEDManager() = default;
    ~LEDManager();
    LEDManager(const LEDManager&) = delete;
    LEDManager& operator=(const LEDManager&) = delete;
    LEDManager(LEDManager&&) = delete;
    LEDManager& operator=(LEDManager&&) = delete;

    esp_err_t init(gpio_num_t led_pin);

    void setTemperatureThresholds(float min_temp, float max_temp);
    void setHumidityThresholds(float min_humidity, float max_humidity);

    void updateLed(const SensorData& data);
    void setLed(bool state);

    bool isInitialized() const { return initialized_; }

private:
    bool initialized_ = false;
    gpio_num_t led_pin_ = GPIO_NUM_NC;

    // Thresholds
    float min_temp_ = -100.0f;
    float max_temp_ = 100.0f;
    float min_humidity_ = 0.0f;
    float max_humidity_ = 100.0f;

    bool led_state_ = false;
};
