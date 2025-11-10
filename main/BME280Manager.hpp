#pragma once
#include <memory>
#include <mutex>
#include <thread>

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "BME280.hpp"

struct SensorData
{
    float temperature;
    float humidity;
    float pressure;
    bool valid;
};

class BME280Manager
{
public:
    BME280Manager(gpio_num_t sda_pin, gpio_num_t scl_pin, uint32_t frequency, i2c_port_t i2c_bus);
    BME280Manager(const BME280Manager&) = delete;
    BME280Manager& operator=(const BME280Manager&) = delete;
    BME280Manager(BME280Manager&&) = delete;
    BME280Manager& operator=(BME280Manager&&) = delete;

    esp_err_t init();

    bool isInitialized() const;
    BME280::BME280& getSensor() const { return *sensor_; }

    void startBackgroundPolling();
    void stopBackgroundPolling();

    // Get last sensor reading from background task
    SensorData getLatestData();

    void setPollingInterval(uint32_t interval_ms);

    // On demand sensor reading
    SensorData readCurrentData();

private:
    gpio_num_t sda_pin_ = GPIO_NUM_21;
    gpio_num_t scl_pin_ = GPIO_NUM_22;
    uint32_t frequency_ = 400'000;
    i2c_port_t i2c_bus_port_ = I2C_NUM_1;
    i2c_master_bus_handle_t bus_handle_ = nullptr;
    std::unique_ptr<BME280::I2CBus> i2c_bus_;
    std::unique_ptr<BME280::BME280> sensor_;
    bool initialized_ = false;

    //TaskHandle_t polling_task_ = nullptr;
    std::jthread polling_task_;
    uint32_t polling_interval_ = 30'000;
    std::mutex latest_data_lock_;
    SensorData latest_data_;

    //static void pollingTaskFunction(void* bme280_manager);
    void pollingTaskFunction(std::stop_token token);
};