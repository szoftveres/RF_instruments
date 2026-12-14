.code16
.arch i8086  #,nojumps             # see documentation

.global _start

.equ    FAT_BASE_ES,            0x0600
.equ    LOAD_BASE_ES,           0x0800

.equ    DIRENT_NAME,            0x0000
.equ    DIRENT_EXT,             0x0008
.equ    DIRENT_FIRST_CLUSTER,   0x001A
.equ    DIRENT_LEN,             0x0020

#
# Generic FAT12 boot sector
#
# Loads the first file from the root
# directory to 0800:0000 then runs it
#

##################################################
.section .bss


##################################################
.section .text

_start:
        jmp     init

    .ascii  "PC-OS   "      #

# The BIOS Parameter Block (1.44Mb 3.5" disk)
.org    0x000B
bpb_144:
    .word   0x0200          # (0B) Sector size in bytes (512b)
    .byte   0x01            # (0D) Logical sectors per cluster
    .word   0x0001          # (0E) Reserved logical sectors
    .byte   0x02            # (10) Number of FATs
    .word   0x00E0          # (11) Maximum number of root directory entries (224)
    .word   0x0B40          # (13) Total logical sectors (2880)
    .byte   0xF0            # (15) Media descriptor (F0 = 1.44 disk)
    .word   0x0009          # (16) Logical sectors per FAT

    .word   0x0012          # (18) Physical sectors per track for disks with INT 13h CHS geometry
    .word   0x0002          # (1A) Number of heads for disks with INT 13h CHS geometry
    .word   0x0000          # (1C) (L) Count of hidden sectors preceding the partition
    .word   0x0000          # (H) Count of hidden sectors preceding the partition
    .word   0x0000          # (20) (L) Total logical sectors
    .word   0x0000          # (H) Total logical sectors

    .byte   0x00            # (24) Physical drive number
    .byte   0x00            # (25) Reserved
    .byte   0x29            # (26) Extended boot signature
    .word   0x0000          # (27) (L) Volume Serial ID
    .word   0x0000          # (H) Volume Serial ID
    .ascii  "PC-OS      "   # (2B) Volume label (11 bytes)
    .ascii  "FAT12   "      # (26) File System Type (8 bytes)


init:

        # set up registers 

        cli
        movw    $0x07C0,%ax
        movw    %ax,%ds

        xor     %dx,%dx
        movw    %dx,%ss
        movw    %dx,%ax
        movw    $0x7C00, %sp
        sti

        movw    $text_loading, %si
        call    print_str

        # reset the disk system

        int     $0x13               # %ah=0x00 disk reset
        jc      disk_error

        # calculating the first sector of the root dir

        xor     %ax,%ax
        cmp     %ax,(0x0013)        # Total Logical Sectors (2880)
        jz      1f
        movw    (0x0013),%cx
        movw    %cx,(0x0020)        # Total Logical Sectors in eBPB (2880)
1:
        movb    (0x0010),%al        # Number of FATs (2)
        mulw    (0x0016)            # Sectors per FAT (9)
        addw    (0x001C), %ax       # Hidden sectors (L)
        adcw    (0x001E), %dx       # Hidden sectors (H)
        addw    (0x000E), %ax       # Reserved logical sectors

        push    %ax

        # Load the FAT table 

        movw    $FAT_BASE_ES, %bx
        movw    %bx, %es
        xorw    %bx, %bx
        movw    (0x000E), %cx       # first FAT is after the hidden sectors
        call    lba_to_chs
        movw    (0x0016), %ax       # sectors per fat (9)
        movb    $0x02, %ah          # load the FAT table
        int     $0x13
        jc      disk_error

        # Load the root directory

        movw    (0x0011),%ax        # num of root dir entries
        movw    $DIRENT_LEN,%bx     # 32 bytes per entry
        mulw    %bx
        xorw    %dx,%dx
        divw    (0x000B)            # bytes per sector
        movw    $LOAD_BASE_ES, %bx
        movw    %bx, %es
        xorw    %bx, %bx
        pop     %cx                 # First sector of the root dir
        push    %cx
        call    lba_to_chs
        movb    $0x02, %ah          # load the root directory
        int     $0x13
        jc      disk_error

        # Find the first entry in the root dir
        
        movw    (0x00E0),%cx        # max root dir entries
        xor     %si,%si
1:
        cmpb    $0xE5,%es:(%si)
        jnz     2f
        addw    $DIRENT_LEN,%si
        loop 1b                     # try to find the first entry
2:
        cmpb    $0x00,%es:(%si)
        jnz     3f
        movw    $text_booterror, %si
        call    print_str
        jmp     halt
3:

        # Calculate the first sector of data space

        movw    (0x0011),%ax        # num of root dir entries
        movw    $DIRENT_LEN,%bx     # 32 bytes per entry
        mulw    %bx
        divw    (0x000B)            # 512 bytes per sector
        pop     %cx                 # cx has the fisrt sector of the root dir
        addw    %cx,%ax             # got the first sector of the data space
        push    %ax                 # ax is the first sector after the root dir

        # Load the file

        movw    %es:DIRENT_FIRST_CLUSTER(%si),%ax   # first logical cluster of the file
1:        
        pop     %cx                 # first sector after the root dir (first logical cluster)
        push    %cx
        addw    %ax,%cx
        call    fat12_entry         # get the next FAT entry
        push    %ax

        xorw    %bx,%bx 
        dec     %cx
        dec     %cx                 # first 2 fat entries are reserved
        call    lba_to_chs 
        movw    $0x0201, %ax          # load the sector
        int     $0x13
        jc      disk_error

        movw    %es,%bx             # shift ES 512 bytes down 
        movw    (0x000B),%ax
        shr     %ax 
        shr     %ax 
        shr     %ax 
        shr     %ax 
        addw    %ax,%bx
        movw    %bx,%es

        pop     %ax 
        cmpb    $0x0F,%ah
        jnz     1b

        movw    $text_booting, %si
        call    print_str

        jmp     $LOAD_BASE_ES,$0x0000

#################################################
# cx: input
# cx: cylinder + sector  (in INT13h format)
# dh: head

lba_to_chs:
        push    %si
        push    %ax
        push    %bx
        movw    $dpt_144,%si

        # calculating head
        movw    %cx,%ax
        xor     %dx,%dx
        divw    2(%si)          # LBA / Sectors
        xor     %dx,%dx
        divw    6(%si)          # (LBA / Sectors) mod Heads
        xchg    %dl,%dh
        xor     %dl,%dl
        push    %dx             # head in dh

        # calculating sector
        movw    %cx,%ax
        xor     %dx,%dx
        divw    2(%si)          # LBA mod Sectors
        inc     %dx             # (LBA mod Sectors) + 1
        push    %dx             # Sector

        # calculating cylinder
        movw    2(%si),%ax      # Sectors
        mulw    6(%si)          # (Heads * Sectors)
        movw    %ax,%bx
        movw    %cx,%ax
        xor     %dx,%dx
        divw    %bx             # LBA / (Heads * Sectors)
        movw    %ax,%cx         # Cylinder in cx

        xchg    %cl,%ch
        andb    $0x03, %cl
        ror     %cl
        ror     %cl             # cylinders are done

        pop     %ax             # Sector
        andb    $0x3F,%al       # Lower 6 bits
        orb     %al,%cl         # Sectors are done
        pop     %dx             # head is done

        pop     %bx
        pop     %ax
        pop     %si
        ret

dpt_144:
    .word   0x0200      # (0) sector size, 0x0200 == 512b
    .word   0x0012      # (2) sectors per track (18, 0x12)
    .word   0x0050      # (4) cylinders (80)
    .word   0x0002      # (6) heads (2)

#################################################
# ax: input (entry number)
# ax: output (contents)

fat12_entry:
        push    %si
        push    %es
        movw    $FAT_BASE_ES, %si
        movw    %si, %es

        movw    $3, %si
        mulw    %si
        shr     %ax
        movw    %ax, %si
        movw    %es:(%si), %ax
        jnc     1f
        shr     %ax
        shr     %ax
        shr     %ax
        shr     %ax
1:
        andb    $0x0F, %ah

        pop     %es
        pop     %si
        ret

#################################################

disk_error:
        movw    $text_diskerror, %si
        call    print_str
        jmp     halt

halt:
        jmp     $0xFFFF,$0x0000
        cli
        hlt
        jmp     halt

##################################################


# Print null-terminated string from current CS
# si: address
print_str:
        push    %ax
        push    %si
1:
        movb    (%si), %al
        inc     %si
        and     $0x00FF, %ax
        jz      2f
        movb    $0x0E, %ah
        int     $0x10
        jmp     1b
2:
        pop     %si
        pop     %ax
        ret

##################################################

text_loading:
        .asciz   "\r\nLoading OS ... "
text_diskerror:
        .asciz   "Disk error\r\n"
text_booterror:
        .asciz   "Boot error\r\n"
text_booting:
        .asciz   "done.\r\n"

##################################################
# Boot sector signature 

.org        0x01FE
bootsector_signature:
.word     0xAA55



