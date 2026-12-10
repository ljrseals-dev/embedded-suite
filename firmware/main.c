#include "vm.h"
#include "hw_hal.h"
#include "hw_port.h"
#include "console.h"
#include "loader.h"
#include "image.h"

int main(void) {
    static unsigned char bytecode[IMG_MAX_PAYLOAD];

    hw_init();                               /* port + mount VFS devices */
    if (console_init() < 0) port_halt(1);

    console_printf("--- Firmware Boot ---\n");

    /* Optional: accept a new program over UART right after reset. */
    int up = loader_poll(port_boot_window_ms());
    if (up > 0)  console_printf("New program programmed into flash.\n");
    if (up < 0)  console_printf("Upload failed.\n");

    int len = loader_load_image(bytecode);
    if (len < 0) {
        console_printf("No valid program in flash (err %d).\n", len);
        port_halt(2);
    }
    console_printf("Loaded %d bytes from Flash.\n", len);

    VM vm;
    vm_init(&vm, bytecode, len);
    console_printf("Executing Bytecode...\n");
    vm_run(&vm);

    port_halt(vm.error ? 3 : 0);
    return 0;
}
