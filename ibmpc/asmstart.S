###########################################
## XXX Auto generated, DO NOT MODIFY XXX ##
##                                       ##
## This file resides under common/,      ##
## each build overwrites this file       ##
## under the individual subdirs          ##
###########################################


.code16
.arch i8086  #,nojumps             # see documentation

.global main
.global chunklist_init
.global _start
.global bios_putch
.global bios_getch


##################################################
.section .bss

.global pid_base
.comm pid_base, 2, 2


##################################################
.section .text

_start:

        mov     %cs, %ax
        mov     %ax, %ss                # All saved, set new stack
        mov     %ax, %ds                # And DS
        movw    $0xFFFE, %sp            # Set SP

        call    chunklist_init
        call    main                    # return value in %ax

        jmp     _start

# character on stack as int
bios_putch:
    push    %bp
    movw    %sp,%bp
    mov     0x4(%bp),%ax
    movb    $0x0E,%ah
    int     $0x10
    pop     %bp
    ret

# result in ax
bios_getch:
    movb   $0x00,%ah
    int    $0x16
    ret

