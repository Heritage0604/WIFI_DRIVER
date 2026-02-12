# ESP32 Wi-Fi Station Driver (ESP-IDF)

A lightweight Wi-Fi Station (STA) driver component for ESP32 built on Espressif’s ESP-IDF framework.  
Provides structured initialization, event-driven connection handling, automatic reconnection, and IP state signaling using FreeRTOS event groups.

Designed as a reusable ESP-IDF component for embedded networking applications.

---

## Features

✔ Clean ESP-IDF component architecture  
✔ Event-driven Wi-Fi lifecycle management  
✔ Automatic reconnect support  
✔ IPv4 handling  
✔ Optional IPv6 support  
✔ FreeRTOS event signaling  
✔ Public ESP-IDF APIs only  
✔ Example application compatible  

---

## Hardware

Tested with:

- ESP32 DevKit boards  
- Standard 2.4 GHz Wi-Fi access points  

---

## Software Requirements

- ESP-IDF v5.5 or newer  
- FreeRTOS (bundled with ESP-IDF)

---

## Installation

Add the component to your ESP-IDF project:

```
your_project/
│
├── components/
│   └── wifi_sta/
│       ├── wifi_sta.c
│       ├── CMakeLists.txt
│       └── include/
│           └── wifi_sta.h
│
└── main/
    └── main.c
```

ESP-IDF will automatically detect and build the component.

---

## Usage

### Create event group

```c
EventGroupHandle_t eg = xEventGroupCreate();
```

---

### Configure Wi-Fi

```c
wifi_sta_cfg_t cfg = {
    .ssid = "YOUR_SSID",
    .password = "YOUR_PASSWORD",
    .auto_reconnect = true
};
```

---

### Initialize and start driver

```c
wifi_sta_init(eg, &cfg);
wifi_sta_start();
```

---

### Wait for connection

```c
xEventGroupWaitBits(
    eg,
    WIFI_STA_IPV4_OBTAINED_BIT,
    pdFALSE,
    pdTRUE,
    portMAX_DELAY
);
```

---

## Event Flags

| Flag | Description |
|------|-------------|
| `WIFI_STA_CONNECTED_BIT` | Connected to access point |
| `WIFI_STA_IPV4_OBTAINED_BIT` | IPv4 address acquired |
| `WIFI_STA_IPV6_OBTAINED_BIT` | IPv6 address acquired |

---

## Configuration Notes

- IPv6 requires enabling LWIP IPv6 in `menuconfig`  
- Credentials are supplied at runtime  
- Uses ESP-IDF default network interface integration  

---

## Example Workflow

```
System boot
   ↓
Driver initialization
   ↓
Wi-Fi start
   ↓
Connect to AP
   ↓
DHCP IP acquisition
   ↓
Application runtime
```

---

## Repository Structure

```
wifi_sta_driver/
│
├── components/
│   └── wifi_sta/
│       ├── wifi_sta.c
│       ├── CMakeLists.txt
│       └── include/
│           └── wifi_sta.h
│
├── main/
│   └── main.c
│
└── README.md
```

---

## License

MIT License

---

## Author

Heritage Adegbite  
Embedded Systems Engineering

---
