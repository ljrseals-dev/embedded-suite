#include "hw_hal.h"
#include <string.h>
#include <stdio.h>

// --- Mock SPI Flash Implementation ---
// Simulates a memory array holding our bytecode
static unsigned char flash_memory[1024] = {
    // Simple bytecode: PUSH 5, PUSH 10, ADD, PRINT, HALT
    0x01, 5,   // PUSH
    0x01, 10,  // PUSH
    0x02,      // ADD
    0x03,      // PRINT
    0x00       // HALT
};
static int flash_read_pos = 0;

int flash_open(const char *path) {
    (void)path;
    flash_read_pos = 0; // Reset read pointer
    return 0;
}

int flash_read(int fd, char *buf, int count) {
    (void)fd;
    // Read from our mock SPI memory
    if (flash_read_pos + count > (int)sizeof(flash_memory)) {
        count = sizeof(flash_memory) - flash_read_pos;
    }
    if (count <= 0) return 0;
    memcpy(buf, &flash_memory[flash_read_pos], count);
    flash_read_pos += count;
    return count;
}

int flash_close(int fd) {
    (void)fd;
    return 0;
}

struct file_ops flash_ops = {
    .open = flash_open,
    .read = flash_read,
    .write = NULL,
    .close = flash_close
};

// --- Mock UART Implementation ---
// Simulates reading a file over a serial port
int uart_open(const char *path) {
    (void)path;
    return 0;
}

int uart_read(int fd, char *buf, int count) {
    (void)fd;
    const char *msg = "Hello from UART!\n";
    int len = (int)strlen(msg);
    if (count > len) count = len;
    memcpy(buf, msg, count);
    return count;
}

int uart_close(int fd) {
    (void)fd;
    return 0;
}

struct file_ops uart_ops = {
    .open = uart_open,
    .read = uart_read,
    .write = NULL,
    .close = uart_close
};

void hw_init(void) {
    vfs_register("flash", &flash_ops);
    vfs_register("uart", &uart_ops);
}
