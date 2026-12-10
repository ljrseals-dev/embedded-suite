#ifndef HW_HAL_H
#define HW_HAL_H
#include "vfs.h"

void hw_init(void);
extern struct file_ops flash_ops;
extern struct file_ops uart_ops;

#endif
