#pragma once
#include <string>

#include "esp_err.h"
#include "esp_http_client.h"
#include "BME280Manager.hpp"
#include "Wifi.hpp"

class HttpLogger
{
public:
    HttpLogger(const std::string& server_url);
    ~HttpLogger();
    HttpLogger(const HttpLogger&) = delete;
    HttpLogger& operator=(const HttpLogger&) = delete;
    HttpLogger(HttpLogger&&) = delete;
    HttpLogger& operator=(HttpLogger&&) = delete;

    esp_err_t init();
    esp_err_t sendSensorData(const SensorData& data);
    bool isInitialized() const { return initialized_; }

private:
    std::string server_url_;
    esp_http_client_handle_t client_;
    bool initialized_ = false;
};