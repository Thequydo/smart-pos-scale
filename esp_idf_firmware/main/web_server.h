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

#ifndef POS_STA_SSID
#define POS_STA_SSID "YOUR_WIFI_SSID"
#endif
#ifndef POS_STA_PASS
#define POS_STA_PASS "YOUR_WIFI_PASSWORD"
#endif
#define POS_WIFI_SSID      "POSEIDON_POS_SCALE"
#ifndef POS_WIFI_PASS
#define POS_WIFI_PASS "change-me-1234"
#endif
#define POS_MAX_ORDERS     50

/**
 * @brief Khởi tạo NVS, Wi-Fi SoftAP (192.168.4.1) và HTTP Web Server quản trị bán hàng
 */
esp_err_t web_server_init(void);
uint32_t web_server_last_order_id(void);

/**
 * @brief Cập nhật trạng thái cân trực tiếp để hiển thị real-time trên Web
 */
void web_server_update_live(float weight_kg, const char *product_name, uint32_t price_per_kg, bool is_waiting_qr);

/**
 * @brief Ghi nhận một đơn hàng đã thanh toán thành công vào thống kê doanh thu & lịch sử
 */
void web_server_record_order(uint32_t order_id, const char *product_name, float weight_kg, uint32_t price_per_kg, uint32_t total_price);

#ifdef __cplusplus
}
#endif

#endif // WEB_SERVER_H
