#ifndef VIETQR_H
#define VIETQR_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

uint16_t vietqr_crc16(const char *data, size_t length);

int vietqr_generate(char *out_buf, size_t out_buf_size,
                    const char *bank_bin, const char *account_num,
                    uint32_t amount, const char *order_desc);

#ifdef __cplusplus
}
#endif

#endif
