; Kernel entry point — called after the bootloader enters protected mode.
; Clears BSS, then jumps into the C kmain().

[bits 32]
[extern kmain]
[extern _bss_start]
[extern _bss_end]

global _start
_start:
    ; Zero BSS so static/global C variables start at 0
    mov edi, _bss_start
    mov ecx, _bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb

    call kmain
    jmp $
