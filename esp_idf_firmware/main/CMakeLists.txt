# main/CMakeLists.txt
idf_component_register(SRCS "main.c"
                            "vietqr.c"
                            "qrcode.c"
                            "hx711.c"
                            "ssd1306.c"
                            "lcd_i2c.c"
                            "st7789.c"
                            "web_server.c"
                       INCLUDE_DIRS "."
                       REQUIRES driver esp_timer freertos esp_rom esp_wifi esp_netif esp_http_server nvs_flash esp_event)
