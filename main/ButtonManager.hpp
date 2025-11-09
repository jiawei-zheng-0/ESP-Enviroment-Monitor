#pragma once
#include <atomic>

#include "driver/gpio.h"
#include "esp_err.h"
#include "iot_button.h"

enum class ButtonEvent {
    NONE,
    BUTTON_PRESSED,
};

class ButtonManager {
public:
    ButtonManager() = default;
    ~ButtonManager();
    ButtonManager(const ButtonManager&) = delete;
    ButtonManager& operator=(const ButtonManager&) = delete;
    ButtonManager(ButtonManager&&) = delete;
    ButtonManager& operator=(ButtonManager&&) = delete;
    
    esp_err_t init(gpio_num_t button_pin);
    bool isInitialized() const { return initialized_; }
    ButtonEvent getButtonPress();
    
private:
    static void buttonCallback(void* button_handle, void* usr_data);
    
    bool initialized_ = false;
    button_handle_t button_handle_ = nullptr;
    std::atomic<ButtonEvent> pending_event_ = ButtonEvent::NONE;
};