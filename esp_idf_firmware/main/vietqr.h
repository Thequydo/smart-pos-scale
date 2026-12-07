#ifndef VIETQR_H
#define VIETQR_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Tính mã kiểm tra CRC16-CCITT theo chuẩn EMVCo (Polynomial 0x1021, Init 0xFFFF)
 */
uint16_t vietqr_crc16(const char *data, size_t length);

/**
 * @brief Sinh chuỗi VietQR chuẩn EMVCo NAPAS 24/7 (Hoạt động hoàn toàn Offline)
 * 
 * @param out_buf Bộ đệm đầu ra chứa chuỗi VietQR
 * @param out_buf_size Kích thước tối đa của bộ đệm (khuyên dùng >= 256 bytes)
 * @param bank_bin Mã BIN ngân hàng (ví dụ MB: "970422", VCB: "970436")
 * @param account_num Số tài khoản người nhận
 * @param amount Số tiền thanh toán (VNĐ)
 * @param order_desc Nội dung chuyển khoản (không dấu, tối đa 25 ký tự)
 * @return int 0 nếu thành công, -1 nếu tràn bộ đệm
 */
int vietqr_generate(char *out_buf, size_t out_buf_size, 
                    const char *bank_bin, const char *account_num, 
                    uint32_t amount, const char *order_desc);

#ifdef __cplusplus
}
#endif

#endif // VIETQR_H
