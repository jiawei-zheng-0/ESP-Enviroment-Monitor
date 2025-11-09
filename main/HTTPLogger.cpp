#include <string.h>
#include <stdio.h>

#include "HTTPLogger.hpp"
#include "esp_log.h"
#include "esp_timer.h"

static constexpr const char* TAG = "HTTPLogger";

HttpLogger::~HttpLogger()
{
    if (client_ != nullptr)
    {
        esp_http_client_cleanup(client_);
    }
}

esp_err_t HttpLogger::init(const std::string& server_url)
{
    if (server_url.empty())
    {
        ESP_LOGE(TAG, "No server URL specified");
        return ESP_ERR_INVALID_ARG;
    }

    initialized_ = true;

    esp_http_client_config_t config{};
    config.url = server_url.c_str();
    config.method = HTTP_METHOD_POST;
    config.timeout_ms = 5000;
    config.disable_auto_redirect = false;
    config.skip_cert_common_name_check = true; // Also enable ESP_TLS_INSECURE and ESP_TLS_SKIP_SERVER_CERT_VERIFY in menuconfig
    client_ = esp_http_client_init(&config);

    if (client_ == nullptr)
    {
        ESP_LOGE(TAG, "HTTP Logger initialization failed!");
        return ESP_ERR_NOT_FINISHED;
    }

    initialized_ = true;
    ESP_LOGI(TAG, "HTTP Logger initialized");
    return ESP_OK;
}

esp_err_t HttpLogger::sendSensorData(const SensorData& data)
{
    if (!initialized_)
    {
        ESP_LOGW(TAG, "HTTP Logger not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    if (!data.valid)
    {
        ESP_LOGW(TAG, "Invalid sensor data");
        return ESP_ERR_INVALID_ARG;
    }

    uint64_t timestamp_secs = esp_timer_get_time() / 1'000'000;
    std::string json_data = "{"
                            "\"timestamp\":" + std::to_string(timestamp_secs) + ","
                            "\"temperature\":" +std::to_string(data.temperature) + ","
                            "\"humidity\":" + std::to_string(data.humidity) + ","
                            "\"pressure\":" + std::to_string(data.pressure) +
                            "}";

    esp_http_client_set_header(client_, "Content-Type", "application/json");

    auto err = esp_http_client_open(client_, json_data.size());
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to open HTTP connection");
        return err;
    }

    int bytes_written = esp_http_client_write(client_, json_data.c_str(), json_data.size());
    if (bytes_written < 0)
    {
        ESP_LOGE(TAG, "HTTP Write failed");
        esp_http_client_close(client_);
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "Sending HTTP data: %s", json_data.c_str());

    int status_code = esp_http_client_fetch_headers(client_);
    if (status_code < 0)
    {
        ESP_LOGE(TAG, "HTTP fetch headers failed");
        esp_http_client_close(client_);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Server responded with HTTP %d", status_code);

    esp_http_client_close(client_);

    return err;
}
