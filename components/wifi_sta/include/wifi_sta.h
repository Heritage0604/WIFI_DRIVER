#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WIFI_STA_CONNECTED_BIT       BIT0
#define WIFI_STA_IPV4_OBTAINED_BIT   BIT1
#define WIFI_STA_IPV6_OBTAINED_BIT   BIT2

typedef struct {
    const char *ssid;
    const char *password;
    bool auto_reconnect;     // reconnect on disconnect
} wifi_sta_cfg_t;

// event_group is required (you pass in xEventGroupCreate() from app_main)
esp_err_t wifi_sta_init(EventGroupHandle_t event_group, const wifi_sta_cfg_t *cfg);
esp_err_t wifi_sta_start(void);
esp_err_t wifi_sta_stop(void);
esp_err_t wifi_sta_reconnect(void);

#ifdef __cplusplus
}
#endif
