# ZoeOS — A Lightweight Operating System

**Purpose**

ZoeOS is a lightweight, independently bootable operating system developed as a final project for an Operating Systems course. The purpose of this project is to demonstrate fundamental operating system concepts, including the boot process, kernel initialization, device drivers, command-line interaction, and file management. Users can run ZoeOS in QEMU and interact with the system without relying on the host operating system's file management APIs.

**System Architecture**

ZoeOS was developed using Assembly and C, following the basic architecture introduced in Nick Blundell's *Writing a Simple Operating System — from Scratch*. The bootloader loads the kernel into memory and switches the CPU from 16-bit real mode to 32-bit protected mode. The kernel then initializes the screen driver, keyboard driver, in-memory file system, and interactive command shell.

**Implemented Functions**

ZoeOS supports ten commands. The `list` command displays files and directories, while `create` and `mkdir` allow users to create files and directories. The `rename`, `move`, and `delete` commands support basic file management operations. Users can also use `write` to store text in a file and `read` to display its contents. Additionally, `help` displays available commands, and `clear` clears the screen.

The system includes error handling for duplicate names, missing files, invalid destinations, storage limits, and attempts to delete non-empty directories.

**Lines of Code**

The project contains a total of **1,413 lines of source code**, including Assembly files, C source files, header files, and the linker script. Generated binaries, documentation, screenshots, scripts, and the Makefile are excluded from this count.

**Limitations and Conclusion**

ZoeOS uses an in-memory file system, meaning that files are lost when the system restarts. Advanced features such as multitasking, networking, and persistent storage are outside the scope of this project. Overall, ZoeOS demonstrates how essential operating system components work together to provide a functional, interactive computing environment.
