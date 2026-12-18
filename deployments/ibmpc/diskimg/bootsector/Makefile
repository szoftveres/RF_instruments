OBJDIR = .
SRCDIR = .
INCLDIR = .
OUTDIR = .

## General Flags
PROGRAM = bootsector
CC = ia16-elf-gcc
AS = ia16-elf-gcc
LD = ia16-elf-gcc
CFLAGS = -Wall -Werror -O1 -fno-PIC -funsigned-char -nostdlib -ffreestanding -march=i8086 -mtune=i8086 -I /home/martonk/mgc/embedded/codebench/lib/gcc/ia16-elf/6.2.0/include
ASFLAGS = -march=i8086 -mtune=i8086
LDFLAGS = -march=i8086 -mtune=i8086 -nostdlib -ffreestanding -T ls.ld  

## Objects that must be built in order to link
## XXX The order is important, asmstart MUST be the first one !!
OBJECTS = $(OBJDIR)/bootsector.o      \


## Build both compiler and program
all: binary

binary: elf
	ia16-elf-objcopy -O binary $(OBJDIR)/$(PROGRAM).elf $(OBJDIR)/$(PROGRAM).bin
	ia16-elf-objdump -M i8086 -D $(OBJDIR)/$(PROGRAM).elf > $(OBJDIR)/$(PROGRAM).objdump
	#hexdump -C $(OBJDIR)/$(PROGRAM).bin

## Compile source files
$(OBJDIR)/%.o : $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c -o $(OBJDIR)/$*.o $< 

## Compile source files
$(OBJDIR)/%.o : $(SRCDIR)/%.S
	$(AS) $(ASFLAGS) -c -o $(OBJDIR)/$*.o $<

elf: $(OBJECTS)
	$(LD) $(LDFLAGS) -o $(OBJDIR)/$(PROGRAM).elf $(OBJECTS)


clean:
	-rm -rf $(OBJECTS) $(OBJDIR)/$(PROGRAM).elf $(OBJDIR)/$(PROGRAM).bin $(OBJDIR)/$(PROGRAM).objdump

