idf_component_register(SRCS "Wifi.cpp" "LEDManager.cpp" "HTTPLogger.cpp" "DisplayManager.cpp" "ButtonManager.cpp" "BME280Manager.cpp" "main.cpp"
                    INCLUDE_DIRS "."
                    REQUIRES "pthread" "esp_wifi" "nvs_flash" "esp_netif" "esp_event" "esp_http_client" "esp_timer")