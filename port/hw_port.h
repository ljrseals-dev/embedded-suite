#ifndef HW_PORT_H
#define HW_PORT_H
/* The ONLY layer you rewrite for a new MCU. Everything above it
 * (hw_hal.c -> VFS -> VM) stays identical. */
#include <stdint.h>

#define PORT_FLASH_SIZE        (64u * 1024u)
#define PORT_FLASH_SECTOR_SIZE 4096u

void port_init(void);

/* UART: read up to count bytes; wait up to timeout_ms for the first one.
 * Returns bytes read (0 on timeout). */
int  port_uart_read(uint8_t *buf, int count, int timeout_ms);
int  port_uart_write(const uint8_t *buf, int count);

/* External SPI flash. Programming requires a previously erased region. */
int  port_flash_read(uint32_t addr, uint8_t *buf, uint32_t n);
int  port_flash_write(uint32_t addr, const uint8_t *buf, uint32_t n);
int  port_flash_erase_sector(uint32_t addr);

/* How long to listen on the UART at boot for a firmware upload. */
int  port_boot_window_ms(void);

/* Stop: exit() on host, infinite loop on target. */
void port_halt(int code);

#endif
