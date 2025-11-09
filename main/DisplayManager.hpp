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
    static constexpr int DISPLAY_WIDTH = 128;
    static constexpr int DISPLAY_HEIGHT = 64;
    static constexpr int NUM_LINES = 8;
    static constexpr int CHARS_PER_LINE = 22;

    esp_err_t init(gpio_num_t sda_pin, gpio_num_t scl_pin, uint32_t frequency);

    bool isInitialized() const { return initialized_; }
    void clear();

    void displaySensorData(const SensorData& data);
    void displayTextOnLine(int line, const std::string& text);

    void updateDisplay();

private:
    SSD1306_t display_;
    bool initialized_ = false;

    //char display_buffer_[NUM_LINES][CHARS_PER_LINE]; // 8 lines of 22 chars each

    using LineBuffer = std::array<char, CHARS_PER_LINE>;
    using DisplayBuffer = std::array<LineBuffer, NUM_LINES>;
    DisplayBuffer display_buffer_; // 8 lines of 22 chars each
};