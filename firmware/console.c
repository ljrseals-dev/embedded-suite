#include "console.h"
#include "vfs.h"
#include <stdarg.h>
#include <stdio.h>

static int con_fd = -1;

int console_init(void) { con_fd = vfs_open("uart"); return con_fd; }
int console_fd(void)   { return con_fd; }

void console_printf(const char *fmt, ...) {
    char line[128];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n < 0 || con_fd < 0) return;
    if (n >= (int)sizeof line) n = (int)sizeof line - 1;
    vfs_write(con_fd, line, n);
}
