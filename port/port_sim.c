/* Host simulation port: flash = file (env SIM_FLASH, default flash.img),
 * UART = stdin/stdout. */
#include "hw_port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <poll.h>
#include <unistd.h>

static uint8_t flash_mem[PORT_FLASH_SIZE];
static const char *flash_path;

static void flash_persist(void) {
    FILE *f = fopen(flash_path, "wb");
    if (!f) return;
    fwrite(flash_mem, 1, sizeof flash_mem, f);
    fclose(f);
}

void port_init(void) {
    memset(flash_mem, 0xFF, sizeof flash_mem);
    flash_path = getenv("SIM_FLASH");
    if (!flash_path) flash_path = "flash.img";
    FILE *f = fopen(flash_path, "rb");
    if (f) { fread(flash_mem, 1, sizeof flash_mem, f); fclose(f); }
    setvbuf(stdout, NULL, _IONBF, 0);
}

int port_uart_read(uint8_t *buf, int count, int timeout_ms) {
    struct pollfd p = { .fd = 0, .events = POLLIN };
    if (poll(&p, 1, timeout_ms) <= 0 || !(p.revents & POLLIN)) return 0;
    ssize_t r = read(0, buf, (size_t)count);
    return r > 0 ? (int)r : 0;
}

int port_uart_write(const uint8_t *buf, int count) {
    return (int)fwrite(buf, 1, (size_t)count, stdout);
}

int port_flash_read(uint32_t addr, uint8_t *buf, uint32_t n) {
    if (addr + n > PORT_FLASH_SIZE) return -1;
    memcpy(buf, flash_mem + addr, n);
    return 0;
}

int port_flash_erase_sector(uint32_t addr) {
    addr &= ~(PORT_FLASH_SECTOR_SIZE - 1u);
    if (addr + PORT_FLASH_SECTOR_SIZE > PORT_FLASH_SIZE) return -1;
    memset(flash_mem + addr, 0xFF, PORT_FLASH_SECTOR_SIZE);
    flash_persist();
    return 0;
}

int port_flash_write(uint32_t addr, const uint8_t *buf, uint32_t n) {
    if (addr + n > PORT_FLASH_SIZE) return -1;
    for (uint32_t i = 0; i < n; i++) flash_mem[addr + i] &= buf[i]; /* NOR: 1->0 only */
    flash_persist();
    return 0;
}

int port_boot_window_ms(void) {
    const char *e = getenv("SIM_BOOT_WINDOW_MS");
    return e ? atoi(e) : 0;
}

void port_halt(int code) { exit(code); }
