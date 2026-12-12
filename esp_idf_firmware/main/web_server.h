#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#if __has_include("local_config.h")
#include "local_config.h"
#endif

#define POS_WIFI_SSID      "POSEIDON_POS_SCALE"
#ifndef POS_WIFI_PASS
#define POS_WIFI_PASS      "12345678"
#endif
#define POS_MAX_ORDERS     50

esp_err_t web_server_init(void);
uint32_t web_server_last_order_id(void);

void web_server_update_live(float weight_kg, const char *product_name, uint32_t price_per_kg, bool is_waiting_qr);

void web_server_record_order(uint32_t order_id, const char *product_name, float weight_kg, uint32_t price_per_kg, uint32_t total_price);

#ifdef __cplusplus
}
#endif

#endif
