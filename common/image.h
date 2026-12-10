#ifndef IMAGE_H
#define IMAGE_H
#include <stdint.h>

/* Program image stored in flash / sent over UART (little-endian):
 *   0  "VMB1"   magic
 *   4  u16      payload length
 *   6  u16      format version (1)
 *   8  u32      CRC-32 (zlib/IEEE) of payload
 *  12  payload  bytecode
 */
#define IMG_MAGIC0 'V'
#define IMG_MAGIC1 'M'
#define IMG_MAGIC2 'B'
#define IMG_MAGIC3 '1'
#define IMG_HDR_SIZE 12
#define IMG_VERSION  1
#define IMG_MAX_PAYLOAD 4096

uint32_t img_crc32(const uint8_t *data, uint32_t len);
/* returns payload length, or -1 if header is invalid */
int      img_parse_header(const uint8_t hdr[IMG_HDR_SIZE], uint32_t *crc);

#endif
