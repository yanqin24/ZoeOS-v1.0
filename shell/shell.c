#include "shell.h"
#include "../drivers/screen.h"
#include "../drivers/keyboard.h"
#include "../fs/fs.h"
#include "../lib/string.h"

#define CMD_BUF_SIZE 160
#define MAX_ARGS     16

static void print_err(int err) {
    kprint_colored("Error: ", RED_ON_BLACK);
    kprint(fs_strerror(err));
    kprint("\n");
}

static void print_ok(const char* msg) {
    kprint_colored(msg, GREEN_ON_BLACK);
    kprint("\n");
}

static void cmd_help(void) {
    kprint("ZoeOS commands:\n");
    kprint("  list   [path]              List files/directories\n");
    kprint("  create <path>              Create a file\n");
    kprint("  mkdir  <path>              Create a directory\n");
    kprint("  rename <path> <newname>    Rename a file/directory\n");
    kprint("  move   <path> <dir>        Move into a directory\n");
    kprint("  delete <path>              Delete file/empty dir\n");
    kprint("  read   <path>              Display file contents\n");
    kprint("  write  <path> <text...>    Write text into a file\n");
    kprint("  help                       Show this help\n");
    kprint("  clear                      Clear the screen\n");
    kprint("\nPath syntax: name  or  dir/name  (from root)\n");
    kprint("Examples:\n");
    kprint("  list docs\n");
    kprint("  create notes.txt\n");
    kprint("  write notes.txt Hello World\n");
    kprint("  move notes.txt docs\n");
    kprint("  read docs/notes.txt\n");
}

/* Tokenize line into argv. Returns argc.
 * For write command, remaining text after path is joined later. */
static int tokenize(char* line, char* argv[], int max_args) {
    int argc = 0;
    char* p = line;

    while (*p && argc < max_args) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0') break;
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) {
            *p = '\0';
            p++;
        }
    }
    return argc;
}

/* For write: find original text after the path argument.
 * line_orig is a copy of the command line before tokenize mutated it.
 * Returns pointer to text after "<cmd> <path> " or NULL. */
static const char* find_write_text(const char* line_orig) {
    const char* p = line_orig;

    /* skip command */
    while (*p == ' ' || *p == '\t') p++;
    while (*p && *p != ' ' && *p != '\t') p++;
    while (*p == ' ' || *p == '\t') p++;

    /* skip path */
    if (*p == '\0') return NULL;
    while (*p && *p != ' ' && *p != '\t') p++;
    while (*p == ' ' || *p == '\t') p++;

    if (*p == '\0') return NULL;
    return p;
}

static void execute(char* line, const char* line_orig) {
    char* argv[MAX_ARGS];
    int argc;
    int err;

    argc = tokenize(line, argv, MAX_ARGS);
    if (argc == 0) return;

    if (strcmp(argv[0], "help") == 0) {
        cmd_help();
        return;
    }

    if (strcmp(argv[0], "clear") == 0) {
        clear_screen();
        return;
    }

    if (strcmp(argv[0], "list") == 0) {
        err = fs_list(argc >= 2 ? argv[1] : "");
        if (err < 0) print_err(err);
        return;
    }

    if (strcmp(argv[0], "create") == 0) {
        if (argc < 2) {
            kprint("Usage: create <path>\n");
            return;
        }
        err = fs_create(argv[1]);
        if (err < 0) print_err(err);
        else print_ok("File created successfully.");
        return;
    }

    if (strcmp(argv[0], "mkdir") == 0) {
        if (argc < 2) {
            kprint("Usage: mkdir <path>\n");
            return;
        }
        err = fs_mkdir(argv[1]);
        if (err < 0) print_err(err);
        else print_ok("Directory created successfully.");
        return;
    }

    if (strcmp(argv[0], "rename") == 0) {
        if (argc < 3) {
            kprint("Usage: rename <path> <newname>\n");
            return;
        }
        err = fs_rename(argv[1], argv[2]);
        if (err < 0) print_err(err);
        else print_ok("File renamed successfully.");
        return;
    }

    if (strcmp(argv[0], "move") == 0) {
        if (argc < 3) {
            kprint("Usage: move <path> <directory>\n");
            return;
        }
        err = fs_move(argv[1], argv[2]);
        if (err < 0) print_err(err);
        else print_ok("File moved successfully.");
        return;
    }

    if (strcmp(argv[0], "delete") == 0) {
        if (argc < 2) {
            kprint("Usage: delete <path>\n");
            return;
        }
        err = fs_delete(argv[1]);
        if (err < 0) print_err(err);
        else print_ok("File deleted successfully.");
        return;
    }

    if (strcmp(argv[0], "read") == 0) {
        char content[FS_CONTENT_MAX];
        if (argc < 2) {
            kprint("Usage: read <path>\n");
            return;
        }
        err = fs_read(argv[1], content, sizeof(content));
        if (err < 0) {
            print_err(err);
            return;
        }
        kprint(content);
        kprint("\n");
        return;
    }

    if (strcmp(argv[0], "write") == 0) {
        const char* text;
        if (argc < 3) {
            kprint("Usage: write <path> <text...>\n");
            return;
        }
        text = find_write_text(line_orig);
        if (!text) {
            kprint("Usage: write <path> <text...>\n");
            return;
        }
        err = fs_write(argv[1], text);
        if (err < 0) print_err(err);
        else print_ok("File written successfully.");
        return;
    }

    kprint_colored("Unknown command: ", RED_ON_BLACK);
    kprint(argv[0]);
    kprint("\nType 'help' for available commands.\n");
}

void shell_run(void) {
    char line[CMD_BUF_SIZE];
    char line_orig[CMD_BUF_SIZE];

    kprint("\n");

    for (;;) {
        kprint_colored("ZoeOS> ", YELLOW_ON_BLACK);
        keyboard_read_line(line, sizeof(line));
        strcpy(line_orig, line);
        execute(line, line_orig);
    }
}
