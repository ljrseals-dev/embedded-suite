#include "image.h"

uint32_t img_crc32(const uint8_t *data, uint32_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    while (len--) {
        crc ^= *data++;
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)-(int32_t)(crc & 1u));
    }
    return ~crc;
}

int img_parse_header(const uint8_t h[IMG_HDR_SIZE], uint32_t *crc) {
    if (h[0] != IMG_MAGIC0 || h[1] != IMG_MAGIC1 ||
        h[2] != IMG_MAGIC2 || h[3] != IMG_MAGIC3) return -1;
    uint32_t len = (uint32_t)h[4] | ((uint32_t)h[5] << 8);
    uint32_t ver = (uint32_t)h[6] | ((uint32_t)h[7] << 8);
    if (ver != IMG_VERSION || len == 0 || len > IMG_MAX_PAYLOAD) return -1;
    *crc = (uint32_t)h[8] | ((uint32_t)h[9] << 8) |
           ((uint32_t)h[10] << 16) | ((uint32_t)h[11] << 24);
    return (int)len;
}
