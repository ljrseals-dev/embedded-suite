#ifndef CONSOLE_H
#define CONSOLE_H
int  console_init(void);                    /* opens "uart"; returns fd or -1 */
int  console_fd(void);
void console_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#endif
