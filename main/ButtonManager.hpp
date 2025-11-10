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
    ButtonManager(gpio_num_t button_pin);
    ~ButtonManager();
    ButtonManager(const ButtonManager&) = delete;
    ButtonManager& operator=(const ButtonManager&) = delete;
    ButtonManager(ButtonManager&&) = delete;
    ButtonManager& operator=(ButtonManager&&) = delete;
    
    esp_err_t init();
    bool isInitialized() const { return initialized_; }
    ButtonEvent getButtonPress();
    
private:
    gpio_num_t button_pin_ = GPIO_NUM_NC;
    bool initialized_ = false;
    button_handle_t button_handle_ = nullptr;
    std::atomic<ButtonEvent> pending_event_ = ButtonEvent::NONE;

    static void buttonCallback(void* button_handle, void* usr_data);
};