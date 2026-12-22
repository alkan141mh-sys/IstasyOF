#pragma once
#include <stdint.h>
#define ESP_OK 0
struct esp_task_wdt_config_t { uint32_t timeout_ms, idle_core_mask; bool trigger_panic; };
inline int esp_task_wdt_reconfigure(esp_task_wdt_config_t*) { return ESP_OK; }
inline int esp_task_wdt_init(esp_task_wdt_config_t*) { return ESP_OK; }
inline int esp_task_wdt_add(void*) { return ESP_OK; }
inline int esp_task_wdt_reset() { return ESP_OK; }
