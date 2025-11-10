#pragma once
#include <string>

#include "esp_err.h"
#include "esp_event.h"

class Wifi
{
public:
    Wifi(const std::string& ssid, const std::string& password);
    static bool isWifiConnected();
    bool isInitialized() const { return initalized_; }

private:
    std::string ssid_;
    std::string password_;
    bool initalized_ = false;

    static void wifiEventHandler(void* wifi_instance, esp_event_base_t event_base, int32_t event_id, void* event_data);
    esp_err_t init();

};