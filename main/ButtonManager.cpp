#include "ButtonManager.hpp"
#include "button_gpio.h"
#include "esp_log.h"

static constexpr const char* TAG = "ButtonManager";

ButtonManager::ButtonManager(gpio_num_t button_pin) :
                                button_pin_{button_pin}
{
    auto ret = init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize ButtonManager: %s", esp_err_to_name(ret));
        return;
    }
    initialized_ = true;
    ESP_LOGI(TAG, "ButtonManager initialized");
}

ButtonManager::~ButtonManager()
{
    if (initialized_)
    {
        iot_button_delete(button_handle_);
    }
}

esp_err_t ButtonManager::init()
{
    ESP_LOGI(TAG, "Initializing button on GPIO%d", button_pin_);

    button_config_t button_config{};
    button_config.long_press_time = 1000; // 1 sec long press
    button_config.short_press_time = 50;  // 50ms debounce short press

    button_gpio_config_t gpio_config{};
    gpio_config.gpio_num = button_pin_;
    gpio_config.active_level = 0;
    gpio_config.enable_power_save = false;
    gpio_config.disable_pull = false;

    auto ret = iot_button_new_gpio_device(&button_config, &gpio_config, &button_handle_);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to create button: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = iot_button_register_cb(button_handle_,
                                 BUTTON_SINGLE_CLICK,
                                 nullptr,
                                 buttonCallback,
                                 this);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to register button callback: %s", esp_err_to_name(ret));
        iot_button_delete(button_handle_);
        button_handle_ = nullptr;
        return ret;
    }

    initialized_ = true;
    ESP_LOGI(TAG, "Button manager initialized");

    return ESP_OK;
}

void ButtonManager::buttonCallback(void* button_handle, void* usr_data)
{
    auto manager = static_cast<ButtonManager*>(usr_data);
    manager->pending_event_ = ButtonEvent::BUTTON_PRESSED;
    ESP_LOGI(TAG, "Button pressed");
}

ButtonEvent ButtonManager::getButtonPress()
{
    return pending_event_.exchange(ButtonEvent::NONE);
}
