.code16
.arch i8086  #,nojumps             # see documentation

.global get_cs
.global get_ds
.global get_ss
.global cli
.global sti
.global far_memcpy
.global far_read
.global far_write
.global inb
.global outb
.global pic_eoi

# ASM helper funcitons 
##################################################
.section .text

get_cs:
        mov     %cs, %ax
        ret

get_ds:
        mov     %ds, %ax
        ret

get_ss:
        mov     %ss, %ax
        ret

cli:
        cli
        ret

sti:
        sti
        ret


#1:dst seg
#2:dst addr
#3:src seg
#4:src addr
#5:num of bytes

far_memcpy:
    push    %bp
    movw    %sp,%bp
    push    %cx
    push    %es
    push    %ds
    push    %si
    push    %di

    cld
    movw    0xc(%bp),%cx    # num of bytes
    movw    0xa(%bp),%si    # src addr
    movw    0x8(%bp),%ds    # src seg
    movw    0x6(%bp),%di    # dst addr
    movw    0x4(%bp),%es    # dst seg

    rep movsb

    pop     %di
    pop     %si
    pop     %ds
    pop     %es
    pop     %cx
    pop     %bp
    ret


#1:seg
#2:addr
far_read:
    push    %bp
    movw    %sp,%bp
    push    %si
    push    %es

    movw    0x6(%bp),%si    #addr
    movw    0x4(%bp),%es
    movw    %es:(%si),%ax

    pop     %es
    pop     %si
    pop     %bp
    ret


#1:seg
#2:addr
#3:data
far_write:
    push    %bp
    movw    %sp,%bp
    push    %di
    push    %ax
    push    %es

    movw    0x8(%bp),%ax
    movw    0x6(%bp),%di    #addr
    movw    0x4(%bp),%es
    movw    %ax,%es:(%di)

    pop     %es
    pop     %ax
    pop     %di
    pop     %bp
    ret


inb:
    push    %bp
    movw    %sp,%bp
    push    %dx
    
    movw    0x4(%bp), %dx   # port
    xor     %ax, %ax
    inb     (%dx), %al

    pop     %dx
    pop     %bp
    ret


outb:
    push    %bp
    movw    %sp,%bp
    push    %dx
    push    %ax

    movw    0x6(%bp), %ax   # data
    movw    0x4(%bp), %dx   # port
    outb    %al, (%dx)

    pop     %ax
    pop     %dx
    pop     %bp
    ret

pic_eoi:
    push    %ax
    movb    $0x20, %al
    outb    %al, $0xA0+0
    outb    %al, $0x20+0
    pop     %ax
    ret

