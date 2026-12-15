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


