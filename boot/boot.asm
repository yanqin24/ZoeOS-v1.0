; ZoeOS Boot Sector
; Loads the kernel from the boot disk image, sets up the GDT, switches
; from 16-bit real mode to 32-bit protected mode, and transfers control
; to the C kernel.
;
; Architecture reference: Nick Blundell, "Writing a Simple Operating
; System — from Scratch".

[org 0x7c00]
KERNEL_OFFSET equ 0x1000

    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x9000

    mov [BOOT_DRIVE], dl        ; BIOS stores boot drive in DL

    mov si, MSG_REAL_MODE
    call print_string
    call print_nl

    call load_kernel
    call switch_to_pm           ; never returns

    jmp $

%include "print.asm"
%include "disk.asm"
%include "gdt.asm"
%include "switch_pm.asm"

[bits 16]
load_kernel:
    mov si, MSG_LOAD_KERNEL
    call print_string
    call print_nl

    mov bx, KERNEL_OFFSET
    mov dh, KERNEL_SECTORS      ; set by assembler -DKERNEL_SECTORS=N
    mov dl, [BOOT_DRIVE]
    call disk_load
    ret

[bits 32]
BEGIN_PM:
    mov edx, 0xb8000
    mov esi, MSG_PROT_MODE
.pm_print:
    mov al, [esi]
    cmp al, 0
    je .pm_done
    mov ah, 0x0f
    mov [edx], ax
    add edx, 2
    inc esi
    jmp .pm_print
.pm_done:
    call KERNEL_OFFSET          ; jump into kernel_entry.asm
    jmp $

BOOT_DRIVE db 0
MSG_REAL_MODE db "ZoeOS: started in 16-bit real mode", 0
MSG_LOAD_KERNEL db "ZoeOS: loading kernel into memory", 0
MSG_PROT_MODE db "ZoeOS protected mode OK", 0

times 510 - ($ - $$) db 0
dw 0xaa55
