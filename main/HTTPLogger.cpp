#include <string.h>
#include <stdio.h>

#include "HTTPLogger.hpp"
#include "esp_log.h"
#include "esp_timer.h"

static constexpr const char* TAG = "HTTPLogger";

HttpLogger::HttpLogger(const std::string& server_url) :
                        server_url_{std::move(server_url)}
{
    auto ret = init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize HttpLogger: %s", esp_err_to_name(ret));
        return;
    }
    initialized_ = true;
    ESP_LOGI(TAG, "HttpLogger initialized");
}

HttpLogger::~HttpLogger()
{
    if (client_ != nullptr)
    {
        esp_http_client_cleanup(client_);
    }
}

esp_err_t HttpLogger::init()
{
    if (server_url_.empty())
    {
        ESP_LOGE(TAG, "No server URL specified");
        return ESP_ERR_INVALID_ARG;
    }

    initialized_ = true;

    esp_http_client_config_t config{};
    config.url = server_url_.c_str();
    config.timeout_ms = 5000;
    config.disable_auto_redirect = false;
    config.skip_cert_common_name_check = true; // Also enable ESP_TLS_INSECURE and ESP_TLS_SKIP_SERVER_CERT_VERIFY in menuconfig
    client_ = esp_http_client_init(&config);

    if (client_ == nullptr)
    {
        ESP_LOGE(TAG, "HTTP Logger initialization failed!");
        return ESP_ERR_NOT_FINISHED;
    }
    return ESP_OK;
}

esp_err_t HttpLogger::sendSensorData(const SensorData& data)
{
    if (!initialized_)
    {
        ESP_LOGE(TAG, "HTTP Logger not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    if (!data.valid)
    {
        ESP_LOGE(TAG, "Invalid sensor data");
        return ESP_ERR_INVALID_ARG;
    }

    if (!Wifi::isWifiConnected())
    {
        ESP_LOGW(TAG, "Cant send logs due to Wifi not connected");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Logging to server");
    uint64_t timestamp_secs = esp_timer_get_time() / 1'000'000;
    std::string json_data = "{"
                            "\"timestamp\":" + std::to_string(timestamp_secs) + ","
                            "\"temperature\":" +std::to_string(data.temperature) + ","
                            "\"humidity\":" + std::to_string(data.humidity) + ","
                            "\"pressure\":" + std::to_string(data.pressure) +
                            "}";

    esp_http_client_set_header(client_, "Content-Type", "application/json");
    esp_http_client_set_method(client_, HTTP_METHOD_POST);
    esp_http_client_set_post_field(client_, json_data.c_str(), strlen(json_data.c_str()));
    auto err = esp_http_client_perform(client_);
    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "HTTP POST Status = %d",
                esp_http_client_get_status_code(client_));
    }
    else 
    {
        ESP_LOGE(TAG, "HTTP POST request failed: %s", esp_err_to_name(err));
    }

    esp_http_client_close(client_);

    return err;
}
