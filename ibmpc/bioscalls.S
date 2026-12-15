.code16
.arch i8086  #,nojumps             # see documentation

.global bios_putch
.global bios_getch
.global bios_get_ram

.global bios_disk_reset
.global bios_disk_read_chs



# ASM helper funcitons 
##################################################
.section .text

# character on stack as int
bios_putch:
    push    %bp
    movw    %sp,%bp
    mov     0x4(%bp),%ax
    movb    $0x0E,%ah
    int     $0x10
    pop     %bp
    ret


# return: ax
bios_getch:
    movb   $0x00,%ah
    int    $0x16
    ret


# return: ax
bios_get_ram:
    int     $0x12
    ret



# return: ax
bios_disk_reset:
    push    %dx
    xor     %dx, %dx        # dl: drive no
    xor     %ax, %ax
    int     $0x13
    jc      1f
    xor     %ax, %ax
    jmp     2f
1:
    movb    %ah, %al
    xorb    %ah, %ah
2:
    pop     %dx
    ret


# character on stack as int
bios_disk_read_chs:
    push    %bp
    movw    %sp,%bp

    push    %cx
    push    %dx
    push    %es
    push    %bx

    push    %ds             # ES:BX: buffer
    pop     %es
    movw    0xA(%bp), %bx

    movw    0x6(%bp), %dx   # head
    xchg    %dl, %dh 
    movb    $0x0, %dl        # drive no.
    
    movw    0x8(%bp), %cx   # sector
    andb    $0x3F, %cl      # 6 bits

    movw    0x4(%bp), %ax   # cylinder
    movb    %al, %ch
    rorb    $1, %ah
    rorb    $1, %ah
    andb    $0xC0, %ah
    orb     %ah, %cl
        
    movb    $0x02,%ah       # AH=02h: Read Sectors From Drive
    movb    $0x01,%al       # 1 sector to read
    int     $0x13
    jc      1f
    xor     %ax, %ax
    jmp     2f
1:
    movb    %ah, %al
    xorb    %ah, %ah
2:
    pop     %bx
    pop     %es
    pop     %dx
    pop     %cx

    pop     %bp
    ret

