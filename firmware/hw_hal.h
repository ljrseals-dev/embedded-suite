#ifndef HW_HAL_H
#define HW_HAL_H
#include "vfs.h"

void hw_init(void);                 /* port_init() + register "flash" and "uart" */
void hw_uart_set_timeout(int ms);   /* RX wait for uart read(); default 100 ms */

extern struct file_ops flash_ops;
extern struct file_ops uart_ops;

#endif
