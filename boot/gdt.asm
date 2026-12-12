; Global Descriptor Table for 32-bit protected mode
; Flat model: code and data segments cover the full 4GB address space.

gdt_start:
    ; null descriptor (required)
    dd 0x0
    dd 0x0

gdt_code:
    ; code segment: base=0, limit=0xFFFFF, access=0x9A, flags=0xCF
    dw 0xffff       ; limit (bits 0-15)
    dw 0x0          ; base (bits 0-15)
    db 0x0          ; base (bits 16-23)
    db 10011010b    ; access: present, ring0, code, executable, readable
    db 11001111b    ; flags + limit (bits 16-19): 32-bit, 4K granularity
    db 0x0          ; base (bits 24-31)

gdt_data:
    ; data segment: base=0, limit=0xFFFFF, access=0x92, flags=0xCF
    dw 0xffff
    dw 0x0
    db 0x0
    db 10010010b    ; access: present, ring0, data, writable
    db 11001111b
    db 0x0

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; size
    dd gdt_start                ; address

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start
