/* Generic device layer: turns the port_* primitives into struct file_ops.
 * Contains no MCU-specific code. */
#include "hw_hal.h"
#include "hw_port.h"

/* ---- Flash: sequential read/write from offset 0 on each open ---- */
static uint32_t flash_pos;
static uint32_t flash_erased_upto;

static int flash_open(const char *path) {
    (void)path;
    flash_pos = 0;
    flash_erased_upto = 0;
    return 0;
}

static int flash_read(int fd, char *buf, int count) {
    (void)fd;
    if (count <= 0 || flash_pos >= PORT_FLASH_SIZE) return 0;
    if ((uint32_t)count > PORT_FLASH_SIZE - flash_pos)
        count = (int)(PORT_FLASH_SIZE - flash_pos);
    if (port_flash_read(flash_pos, (uint8_t *)buf, (uint32_t)count) < 0) return -1;
    flash_pos += (uint32_t)count;
    return count;
}

static int flash_write(int fd, const char *buf, int count) {
    (void)fd;
    if (count <= 0) return 0;
    if ((uint32_t)count > PORT_FLASH_SIZE - flash_pos) return -1;
    /* erase each sector the first time we enter it */
    while (flash_erased_upto < flash_pos + (uint32_t)count) {
        if (port_flash_erase_sector(flash_erased_upto) < 0) return -1;
        flash_erased_upto += PORT_FLASH_SECTOR_SIZE;
    }
    if (port_flash_write(flash_pos, (const uint8_t *)buf, (uint32_t)count) < 0) return -1;
    flash_pos += (uint32_t)count;
    return count;
}

static int flash_close(int fd) { (void)fd; return 0; }

struct file_ops flash_ops = {
    .open = flash_open, .read = flash_read,
    .write = flash_write, .close = flash_close
};

/* ---- UART ---- */
static int uart_timeout_ms = 100;
void hw_uart_set_timeout(int ms) { uart_timeout_ms = ms; }

static int uart_open(const char *path) { (void)path; return 0; }

static int uart_read(int fd, char *buf, int count) {
    (void)fd;
    return port_uart_read((uint8_t *)buf, count, uart_timeout_ms);
}

static int uart_write(int fd, const char *buf, int count) {
    (void)fd;
    return port_uart_write((const uint8_t *)buf, count);
}

static int uart_close(int fd) { (void)fd; return 0; }

struct file_ops uart_ops = {
    .open = uart_open, .read = uart_read,
    .write = uart_write, .close = uart_close
};

void hw_init(void) {
    port_init();
    vfs_register("flash", &flash_ops);
    vfs_register("uart", &uart_ops);
}
