; Load DH sectors from drive DL starting at LBA 1 (after the boot sector)
; into ES:BX using BIOS Extended Read (INT 13h AH=42h).

disk_load:
    pusha

    mov [.drive], dl
    mov [.count], dh
    mov [.buf_off], bx
    mov ax, es
    mov [.buf_seg], ax
    mov word [.lba], 1
    mov word [.lba+2], 0
    mov byte [.index], 0

.next:
    mov al, [.index]
    cmp al, [.count]
    jae .done

    ; Disk Address Packet at dap (must be in DS-addressable memory)
    mov byte [dap], 16
    mov byte [dap+1], 0
    mov word [dap+2], 1
    mov ax, [.buf_off]
    mov [dap+4], ax
    mov ax, [.buf_seg]
    mov [dap+6], ax
    mov ax, [.lba]
    mov [dap+8], ax
    mov ax, [.lba+2]
    mov [dap+10], ax
    mov word [dap+12], 0
    mov word [dap+14], 0

    mov dl, [.drive]
    mov si, dap
    mov ah, 0x42
    int 0x13
    jc disk_error

    add word [.buf_off], 512
    add word [.lba], 1
    adc word [.lba+2], 0
    inc byte [.index]
    jmp .next

.done:
    popa
    ret

.drive   db 0
.count   db 0
.index   db 0
.buf_off dw 0
.buf_seg dw 0
.lba     dd 0

dap:
    times 16 db 0

disk_error:
    mov si, DISK_ERROR_MSG
    call print_string
    call print_nl
    jmp $

DISK_ERROR_MSG: db "Disk read error", 0
