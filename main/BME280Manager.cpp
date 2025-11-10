#include <chrono>

#include "BME280Manager.hpp"
#include "esp_log.h"
#include "esp_pthread.h"

static constexpr const char* TAG = "BME280Manager";

BME280Manager::BME280Manager(gpio_num_t sda_pin, gpio_num_t scl_pin, uint32_t frequency, i2c_port_t i2c_bus)
                                : sda_pin_{sda_pin}, scl_pin_{scl_pin}, frequency_{frequency}, i2c_bus_port_{i2c_bus}
{
    auto ret = init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize BME280Manager: %s", esp_err_to_name(ret));
        return;
    }
    initialized_ = true;
    ESP_LOGI(TAG, "I2C bus initialized");
}

esp_err_t BME280Manager::init()
{
    ESP_LOGI(TAG, "Initializing I2C bus SDA pin: %d, SCL pin: %d, Freq: %lu, I2C Bus %d", sda_pin_, scl_pin_, frequency_, i2c_bus_port_);

    i2c_master_bus_config_t i2c_config{};
    i2c_config.i2c_port = i2c_bus_port_;
    i2c_config.sda_io_num = sda_pin_;
    i2c_config.scl_io_num = scl_pin_;
    i2c_config.clk_source = I2C_CLK_SRC_DEFAULT;
    i2c_config.glitch_ignore_cnt = 7;
    i2c_config.flags.enable_internal_pullup = true;

    auto ret = i2c_new_master_bus(&i2c_config, &bus_handle_);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize I2C bus: %s", esp_err_to_name(ret));
        return ret;
    }

    i2c_bus_ = std::make_unique<BME280::I2CBus>(bus_handle_, frequency_);
    sensor_ = std::make_unique<BME280::BME280>(*i2c_bus_);

    if (!sensor_ || !sensor_->isInitialized())
    {
        ESP_LOGE(TAG, "BME280 sensor initialization failed");
        return ESP_ERR_NOT_FOUND;
    }
    sensor_->setFilter(BME280::Filter::FILTER_16);
    sensor_->setOversmplingTemp(BME280::Oversampling::OVERSAMPLING_16X);
    sensor_->setOversmplingPress(BME280::Oversampling::OVERSAMPLING_16X);
    sensor_->setOversmplingHum(BME280::Oversampling::OVERSAMPLING_16X);
    return ESP_OK;
}

bool BME280Manager::isInitialized() const
{
    return initialized_ && sensor_ && sensor_->isInitialized();
}

SensorData BME280Manager::getLatestData()
{
    std::lock_guard<std::mutex> lock(latest_data_lock_);
    return latest_data_;
}

void BME280Manager::setPollingInterval(uint32_t interval_ms)
{
    // Forbid setting interval while polling task in ongoing to avoid data races
    if (polling_task_.joinable())
    {
        ESP_LOGW(TAG, "Unable to set Polling Interval! Stop polling task first");
    }
    polling_interval_ = interval_ms;
    ESP_LOGI(TAG, "Setting background polling interval to %u", interval_ms);
}

void BME280Manager::startBackgroundPolling()
{
    if (!initialized_ || polling_task_.joinable())
    {
        return;
    }

    auto cfg = esp_pthread_get_default_config();
    cfg.thread_name = "BME280_BG";
    cfg.prio = 5;
    esp_pthread_set_cfg(&cfg);

    polling_task_ = std::jthread([this](std::stop_token token)
    {
        this->pollingTaskFunction(token);
    });

    /* auto ret = xTaskCreate(pollingTaskFunction, "BME280_BG", 4096, this, 5, &polling_task_);
    if (ret != pdPASS)
    {
        ESP_LOGE(TAG, "Failed to create background polling task");
        return;
    } */
    ESP_LOGI(TAG, "Started background polling");
}

void BME280Manager::stopBackgroundPolling()
{
    /* if (polling_task_)
    {
        vTaskDelete(polling_task_);
        polling_task_ = nullptr;
        ESP_LOGI(TAG, "Stopped background polling");
    } */

    if (polling_task_.joinable()) {
        polling_task_.request_stop();
        polling_task_.join();
        ESP_LOGI(TAG, "Stopped background polling");
    }
}

SensorData BME280Manager::readCurrentData()
{
    using namespace std::chrono_literals;

    if (!initialized_ || !sensor_)
    {
        return SensorData{};
    }

    sensor_->setMode(BME280::Mode::FORCED_MODE);
    while (sensor_->isMesuring())
    {
        //vTaskDelay(pdMS_TO_TICKS(10));
        std::this_thread::sleep_for(10ms);
    }

    // Read fresh data from sensor
    SensorData data{};
    data.temperature = sensor_->compensationTempDouble();
    data.humidity = sensor_->compensationHumDouble();
    data.pressure = sensor_->compensationPressDouble();
    data.valid = true;

    ESP_LOGI(TAG, "Current reading: T=%.1fC, H=%.1f%%, P=%.1fhPa",
             data.temperature, data.humidity, data.pressure / 100.0f);

    return data;
}

void BME280Manager::pollingTaskFunction(std::stop_token token)
{
    using namespace std::chrono_literals;
    ESP_LOGI(TAG, "Background polling started");

    while (!token.stop_requested())
    {
        if (initialized_ && sensor_)
        {
            sensor_->setMode(BME280::Mode::FORCED_MODE);
            while (sensor_->isMesuring())
            {
                std::this_thread::sleep_for(10ms);
            }

            //Read sensor data to intermediate struct to avoid holding mutex for too long
            SensorData new_data;
            new_data.temperature = sensor_->compensationTempDouble();
            new_data.humidity = sensor_->compensationHumDouble();
            new_data.pressure = sensor_->compensationPressDouble();
            new_data.valid = true;

            {
                std::lock_guard<std::mutex> lock(latest_data_lock_);
                latest_data_ = new_data;
            }
            ESP_LOGI("BME280 Background Polling", "T=%.1fC, H=%.1f%%, P=%.0fhPa",
                    new_data.temperature,
                    new_data.humidity,
                    new_data.pressure / 100.0f);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(polling_interval_));
    }
}

/* void BME280Manager::pollingTaskFunction(void *bme280_manager)
{
    using namespace std::chrono_literals;
    auto manager = static_cast<BME280Manager*>(bme280_manager);
    ESP_LOGI(TAG, "Background polling started");

    while (true)
    {
        if (manager->initialized_ && manager->sensor_)
        {
            manager->sensor_->setMode(BME280::Mode::FORCED_MODE);
            while (manager->sensor_->isMesuring())
            {
                vTaskDelay(pdMS_TO_TICKS(10));
            }

            //Read sensor data to intermediate struct to avoid holding mutex for too long
            SensorData new_data;
            new_data.temperature = manager->sensor_->compensationTempDouble();
            new_data.humidity = manager->sensor_->compensationHumDouble();
            new_data.pressure = manager->sensor_->compensationPressDouble();
            new_data.valid = true;

            {
                std::lock_guard<std::mutex> lock(manager->latest_data_lock_);
                manager->latest_data_ = new_data;
            }
            ESP_LOGI("BME280 Background Polling", "T=%.1fC, H=%.1f%%, P=%.0fhPa",
                    new_data.temperature,
                    new_data.humidity,
                    new_data.pressure / 100.0f);
        }

        vTaskDelay(pdMS_TO_TICKS(manager->polling_interval_));
    }
} */
