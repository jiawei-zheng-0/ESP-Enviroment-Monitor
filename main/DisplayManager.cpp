#include <string.h>
#include <stdio.h>

#include "DisplayManager.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "ssd1306.h"

static constexpr const char* TAG = "DisplayManager";

DisplayManager::DisplayManager(gpio_num_t sda_pin, gpio_num_t scl_pin, uint32_t frequency)
                            : sda_pin_{sda_pin}, scl_pin_{scl_pin}, frequency_{frequency}
{
    auto ret = init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize DisplayManager: %s", esp_err_to_name(ret));
        return;
    }
    
    initialized_ = true;
    for (auto& line : display_buffer_)
    {
        line.fill(0);
    }
    clear();
    displayTextOnLine(0, "Ready!");
    updateDisplay();
    ESP_LOGI(TAG, "DisplayManager initialized");
}

esp_err_t DisplayManager::init()
{
    ESP_LOGI(TAG, "Initializing SSD1306 display on SDA pin:%d SCL pin:%d", sda_pin_, scl_pin_);

    i2c_master_init(&display_, sda_pin_, scl_pin_, -1); // -1 = no reset pin
    ssd1306_init(&display_, DISPLAY_WIDTH, DISPLAY_HEIGHT);

    for (auto& line : display_buffer_)
    {
        line.fill(0);
    }

    return ESP_OK;
}

void DisplayManager::clear()
{
    if (!initialized_)
    {
        ESP_LOGW(TAG, "Display not initialized");
        return;
    }

    ssd1306_clear_screen(&display_, false);

    for (auto& line : display_buffer_)
    {
        line.fill(0);
    }
}

void DisplayManager::displaySensorData(const SensorData& data)
{
    if (!initialized_)
    {
        ESP_LOGW(TAG, "Display not initialized");
        return;
    }

    clear();

    // Convert temp to fahrenheit °F = (°C * (9/5)) + 32
    float temp_fahrenheit = (data.temperature * (9.0f / 5.0f)) + 32.0f;

    snprintf(display_buffer_[0].data(), sizeof(display_buffer_[0]), "Environment Mon");
    snprintf(display_buffer_[1].data(), sizeof(display_buffer_[1]), "----------------");
    snprintf(display_buffer_[2].data(), sizeof(display_buffer_[2]), "T: %.1fC/%.1fF", data.temperature, temp_fahrenheit);
    snprintf(display_buffer_[3].data(), sizeof(display_buffer_[3]), "H: %.1f%%", data.humidity);
    snprintf(display_buffer_[4].data(), sizeof(display_buffer_[4]), "P: %.0fhPa", data.pressure / 100.0f);
    snprintf(display_buffer_[5].data(), sizeof(display_buffer_[5]), "----------------");

    // Get uptime
    uint64_t uptime_in_secs = esp_timer_get_time() / 1'000'000;
    uint64_t mins = uptime_in_secs / 60;
    uint32_t secs = uptime_in_secs % 60;
    std::string uptime_str = "Up: " + std::to_string(mins) + "m " + std::to_string(secs) + "s";
    snprintf(display_buffer_[6].data(), sizeof(display_buffer_[6]), uptime_str.c_str()); // Will have display issues if uptime becomes too long
    snprintf(display_buffer_[7].data(), sizeof(display_buffer_[7]), "----------------");
    snprintf(display_buffer_[7].data(), sizeof(display_buffer_[8]), "JIA WEI ZHENG");

    updateDisplay();
}

void DisplayManager::displayTextOnLine(int line, const std::string& text)
{
    if (!initialized_)
    {
        ESP_LOGW(TAG, "Display not initialized");
        return;
    }

    if (line < 0 || line >= NUM_LINES)
    {
        ESP_LOGW(TAG, "Invalid line number: %d", line);
        return;
    }

    strncpy(display_buffer_[line].data(), text.c_str(), sizeof(display_buffer_[line]) - 1);
    display_buffer_[line][sizeof(display_buffer_[line]) - 1] = '\0';

    updateDisplay();
}

void DisplayManager::updateDisplay()
{
    if (!initialized_)
    {
        ESP_LOGW(TAG, "Display not initialized");
        return;
    }

    ssd1306_clear_screen(&display_, false);

    for (auto line = 0; line < NUM_LINES; line++)
    {
        if (strlen(display_buffer_[line].data()) > 0)
        {
            // Display text line by line
            ssd1306_display_text(&display_, line, display_buffer_[line].data(), strlen(display_buffer_[line].data()), false);
        }
    }

    ESP_LOGI(TAG, "Display updated");
}