#include <string.h>

#include "wifi_sta.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static const char *TAG = "wifi_sta";

static esp_netif_t *s_wifi_netif = NULL;
static EventGroupHandle_t s_evt = NULL;
static wifi_sta_cfg_t s_cfg = {0};

static void on_wifi_event(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data);
static void on_ip_event(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data);

static esp_err_t nvs_init_safe(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    return err;
}

esp_err_t wifi_sta_init(EventGroupHandle_t event_group, const wifi_sta_cfg_t *cfg)
{
    if (!event_group || !cfg || !cfg->ssid) return ESP_ERR_INVALID_ARG;

    s_evt = event_group;
    s_cfg = *cfg;

    ESP_ERROR_CHECK(nvs_init_safe());

    // 1) init netif + default event loop (required by Wi-Fi)
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // 2) create default STA netif (binds Wi-Fi STA to TCP/IP stack)
    s_wifi_netif = esp_netif_create_default_wifi_sta();
    if (!s_wifi_netif) {
        ESP_LOGE(TAG, "Failed to create default Wi-Fi STA netif");
        return ESP_FAIL;
    }

    // 3) init Wi-Fi driver
    wifi_init_config_t wicfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&wicfg));

    // 4) register event handlers
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &on_wifi_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, &on_ip_event, NULL));

    // 5) set Wi-Fi config
    wifi_config_t wcfg = {0};
    strncpy((char *)wcfg.sta.ssid, cfg->ssid, sizeof(wcfg.sta.ssid));
    if (cfg->password) {
        strncpy((char *)wcfg.sta.password, cfg->password, sizeof(wcfg.sta.password));
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wcfg));

    return ESP_OK;
}

esp_err_t wifi_sta_start(void)
{
    return esp_wifi_start(); // triggers WIFI_EVENT_STA_START
}

esp_err_t wifi_sta_stop(void)
{
    return esp_wifi_stop();  // triggers WIFI_EVENT_STA_STOP
}

esp_err_t wifi_sta_reconnect(void)
{
    return esp_wifi_connect();
}

static void on_wifi_event(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    (void)arg;

    if (event_base != WIFI_EVENT) return;

    switch (event_id) {
        case WIFI_EVENT_STA_START:
            ESP_LOGI(TAG, "STA started -> connecting...");
            esp_wifi_connect();
            break;

        case WIFI_EVENT_STA_CONNECTED: {
            wifi_event_sta_connected_t *e = (wifi_event_sta_connected_t *)event_data;

            ESP_LOGI(TAG, "Connected to AP");
            ESP_LOGI(TAG, "SSID: %.*s", e->ssid_len, (const char *)e->ssid);
            ESP_LOGI(TAG, "BSSID: %02x:%02x:%02x:%02x:%02x:%02x",
                     e->bssid[0], e->bssid[1], e->bssid[2],
                     e->bssid[3], e->bssid[4], e->bssid[5]);
            ESP_LOGI(TAG, "Channel: %d", e->channel);

            xEventGroupSetBits(s_evt, WIFI_STA_CONNECTED_BIT);

#if CONFIG_LWIP_IPV6
            // Optional: create IPv6 link-local once connected
            esp_netif_create_ip6_linklocal(s_wifi_netif);
#endif
            break;
        }

        case WIFI_EVENT_STA_DISCONNECTED:
            ESP_LOGW(TAG, "Disconnected from AP");
            xEventGroupClearBits(s_evt,
                                 WIFI_STA_CONNECTED_BIT |
                                 WIFI_STA_IPV4_OBTAINED_BIT |
                                 WIFI_STA_IPV6_OBTAINED_BIT);

            if (s_cfg.auto_reconnect) {
                ESP_LOGI(TAG, "Reconnecting...");
                esp_wifi_connect();
            }
            break;

        case WIFI_EVENT_STA_STOP:
            ESP_LOGI(TAG, "STA stopped");
            xEventGroupClearBits(s_evt,
                                 WIFI_STA_CONNECTED_BIT |
                                 WIFI_STA_IPV4_OBTAINED_BIT |
                                 WIFI_STA_IPV6_OBTAINED_BIT);
            break;

        default:
            break;
    }
}

static void on_ip_event(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    (void)arg;

    if (event_base != IP_EVENT) return;

    switch (event_id) {
        case IP_EVENT_STA_GOT_IP: {
            ip_event_got_ip_t *e = (ip_event_got_ip_t *)event_data;
            ESP_LOGI(TAG, "Got IPv4: " IPSTR, IP2STR(&e->ip_info.ip));
            ESP_LOGI(TAG, "Mask:    " IPSTR, IP2STR(&e->ip_info.netmask));
            ESP_LOGI(TAG, "GW:      " IPSTR, IP2STR(&e->ip_info.gw));

            xEventGroupSetBits(s_evt, WIFI_STA_IPV4_OBTAINED_BIT);
            break;
        }

        case IP_EVENT_STA_LOST_IP:
            ESP_LOGW(TAG, "Lost IPv4");
            xEventGroupClearBits(s_evt, WIFI_STA_IPV4_OBTAINED_BIT);
            break;

#if CONFIG_LWIP_IPV6
        case IP_EVENT_GOT_IP6: {
            ip_event_got_ip6_t *e = (ip_event_got_ip6_t *)event_data;
            ESP_LOGI(TAG, "Got IPv6: " IPV6STR, IPV62STR(e->ip6_info.ip));
            xEventGroupSetBits(s_evt, WIFI_STA_IPV6_OBTAINED_BIT);
            break;
        }
#endif

        default:
            break;
    }
}
