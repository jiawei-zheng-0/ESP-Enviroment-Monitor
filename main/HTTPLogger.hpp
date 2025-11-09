#pragma once
#include <string>

#include "esp_err.h"
#include "esp_http_client.h"
#include "BME280Manager.hpp"

class HttpLogger
{
public:
    HttpLogger() = default;
    ~HttpLogger();
    HttpLogger(const HttpLogger&) = delete;
    HttpLogger& operator=(const HttpLogger&) = delete;
    HttpLogger(HttpLogger&&) = delete;
    HttpLogger& operator=(HttpLogger&&) = delete;

    esp_err_t init(const std::string& server_url);
    esp_err_t sendSensorData(const SensorData& data);
    bool isInitialized() const { return initialized_; }

private:
    esp_http_client_handle_t client_;
    bool initialized_ = false;
    char server_url_[256];
};