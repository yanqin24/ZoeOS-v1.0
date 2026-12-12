#include "kernel.h"
#include "../drivers/screen.h"
#include "../drivers/keyboard.h"
#include "../fs/fs.h"
#include "../shell/shell.h"

void kmain(void) {
    screen_init();
    keyboard_init();
    fs_init();

    kprint_colored("========================================\n", CYAN_ON_BLACK);
    kprint_colored("           Welcome to ZoeOS\n", CYAN_ON_BLACK);
    kprint_colored("              Version ", CYAN_ON_BLACK);
    kprint_colored(ZOEOS_VERSION, YELLOW_ON_BLACK);
    kprint_colored("\n", CYAN_ON_BLACK);
    kprint_colored("========================================\n", CYAN_ON_BLACK);
    kprint("\nKernel loaded successfully.\n");
    kprint("File system initialized.\n");
    kprint("Type 'help' for available commands.\n");

    shell_run();
}
