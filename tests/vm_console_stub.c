#include "console.h"
#include <stdarg.h>

/* VM unit tests do not need a UART or simulator console. */
void console_printf(const char *fmt, ...) {
    (void)fmt;
}
