// main.c (ESP-IDF v5.5.2)
// Uses your wifi_sta module to connect to Wi-Fi and wait until IPv4 is obtained.

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#include "esp_log.h"
#include "esp_err.h"

#include "wifi_sta.h"

#define WIFI_SSID      "ADEGBITE"
#define WIFI_PASSWORD  "Dunmade2412"

static const char *TAG = "main";

void app_main(void)
{
    // 1) Create event group used by wifi_sta module
    EventGroupHandle_t eg = xEventGroupCreate();
    if (eg == NULL) {
        ESP_LOGE(TAG, "Failed to create event group");
        return;
    }

    // 2) Configure Wi-Fi credentials
    wifi_sta_cfg_t cfg = {
        .ssid = WIFI_SSID,
        .password = WIFI_PASSWORD,
        .auto_reconnect = true,
    };

    // 3) Initialize Wi-Fi STA module
    esp_err_t ret = wifi_sta_init(eg, &cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "wifi_sta_init failed: %s", esp_err_to_name(ret));
        return;
    }

    // 4) Start Wi-Fi (this triggers STA_START -> connect)
    ret = wifi_sta_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "wifi_sta_start failed: %s", esp_err_to_name(ret));
        return;
    }

    // 5) Wait until we have IPv4 (DHCP succeeded)
    ESP_LOGI(TAG, "Waiting for IPv4...");
    xEventGroupWaitBits(
        eg,
        WIFI_STA_IPV4_OBTAINED_BIT,
        pdFALSE,   // don't clear on exit
        pdTRUE,    // wait for all requested bits (only one bit here)
        portMAX_DELAY
    );

    ESP_LOGI(TAG, "Wi-Fi connected and IPv4 obtained.");

    // 6) Your application loop
    while (1) {
        EventBits_t bits = xEventGroupGetBits(eg);

        if (bits & WIFI_STA_CONNECTED_BIT) {
            ESP_LOGI(TAG, "Status: connected");
        } else {
            ESP_LOGW(TAG, "Status: not connected");
        }

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
