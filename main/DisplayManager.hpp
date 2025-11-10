#pragma once
#include <array>

#include "esp_err.h"
#include "driver/gpio.h"
#include "ssd1306.h"
#include "font8x8_basic.h"
#include "BME280Manager.hpp"


class DisplayManager
{
public:
    DisplayManager(gpio_num_t sda_pin, gpio_num_t scl_pin, uint32_t frequency);

    static constexpr int DISPLAY_WIDTH = 128;
    static constexpr int DISPLAY_HEIGHT = 64;
    // ssd1306.h uses a 8x8 font, each char is 8x8 pixels
    // So display can fit DISPLAY_HEIGHT / 8 chars by DISPLAY_WIDTH / 8 chars
    static constexpr int NUM_LINES = DISPLAY_HEIGHT / 8;
    static constexpr int CHARS_PER_LINE = (DISPLAY_WIDTH / 8) + 1; // 16chars + 1 null term

    esp_err_t init();

    bool isInitialized() const { return initialized_; }
    void clear();

    void displaySensorData(const SensorData& data);
    void displayTextOnLine(int line, const std::string& text);

    void updateDisplay();

private:
    gpio_num_t sda_pin_ = GPIO_NUM_18;
    gpio_num_t scl_pin_ = GPIO_NUM_19;
    uint32_t frequency_ = 400'000;
    SSD1306_t display_{};
    bool initialized_ = false;

    //char display_buffer_[NUM_LINES][CHARS_PER_LINE];

    using LineBuffer = std::array<char, CHARS_PER_LINE>;
    using DisplayBuffer = std::array<LineBuffer, NUM_LINES>;
    DisplayBuffer display_buffer_;
};