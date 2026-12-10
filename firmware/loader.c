#include "loader.h"
#include "console.h"
#include "hw_hal.h"
#include "vfs.h"
#include "image.h"

enum { E_HDR = 1, E_TIMEOUT, E_CRC, E_FLASH };

static int read_exact(int fd, uint8_t *buf, int n) {
    int got = 0, idle = 0;
    while (got < n && idle < 20) {            /* ~2 s of silence at 100 ms */
        int r = vfs_read(fd, (char *)buf + got, n - got);
        if (r > 0) { got += r; idle = 0; } else idle++;
    }
    return got == n ? 0 : -1;
}

static void reply_err(int fd, int code) {
    char m[2] = { 'E', (char)('0' + code) };
    vfs_write(fd, m, 2);
}

int loader_poll(int window_ms) {
    static uint8_t img[IMG_HDR_SIZE + IMG_MAX_PAYLOAD];
    int fd = console_fd();
    if (fd < 0 || window_ms <= 0) return 0;

    char c = 0;
    hw_uart_set_timeout(window_ms);
    int r = vfs_read(fd, &c, 1);
    hw_uart_set_timeout(100);
    if (r != 1 || c != 'U') return 0;

    vfs_write(fd, "A", 1);

    uint32_t crc; 
    if (read_exact(fd, img, IMG_HDR_SIZE) < 0) { reply_err(fd, E_TIMEOUT); return -1; }
    int len = img_parse_header(img, &crc);
    if (len < 0) { reply_err(fd, E_HDR); return -1; }
    if (read_exact(fd, img + IMG_HDR_SIZE, len) < 0) { reply_err(fd, E_TIMEOUT); return -1; }
    if (img_crc32(img + IMG_HDR_SIZE, (uint32_t)len) != crc) { reply_err(fd, E_CRC); return -1; }

    int ffd = vfs_open("flash");
    if (ffd < 0) { reply_err(fd, E_FLASH); return -1; }
    int total = IMG_HDR_SIZE + len;
    int w = vfs_write(ffd, (const char *)img, total);
    vfs_close(ffd);
    if (w != total) { reply_err(fd, E_FLASH); return -1; }

    vfs_write(fd, "K", 1);
    return 1;
}

int loader_load_image(unsigned char *out) {
    uint8_t hdr[IMG_HDR_SIZE];
    uint32_t crc;
    int fd = vfs_open("flash");
    if (fd < 0) return -1;
    int n = vfs_read(fd, (char *)hdr, IMG_HDR_SIZE);
    int len = (n == IMG_HDR_SIZE) ? img_parse_header(hdr, &crc) : -1;
    if (len < 0) { vfs_close(fd); return -2; }          /* no valid image */
    n = vfs_read(fd, (char *)out, len);
    vfs_close(fd);
    if (n != len) return -3;
    if (img_crc32(out, (uint32_t)len) != crc) return -4; /* corrupt */
    return len;
}
