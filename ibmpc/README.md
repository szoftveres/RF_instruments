## x86 standalone operating system

Implements [this System Software](https://github.com/szoftveres/RF_instruments/tree/main/os).

The build results in a position-independent binary, packaged into a 64kByte file, which the boot sector loader finds on the boot disk, loads into memory and runs. The boot sector loader source code is under [diskimg/bootsector](https://github.com/szoftveres/RF_instruments/tree/main/ibmpc/diskimg/bootsector).

### Memory layout

The memory model is *small*, i.e. everything (text, bss, data, heap, stack) fits into a single 64 kByte page (cs == ss == ds). This is not a technically necessary restriction, just simplifies the design as long as space is not an issue.

A 16kB RAM drive with a minimalist file system is occupying the adjacent memory segment.
```
+----------+ - - - - - -
|  .text   |
|  .data   |
|  .bss    |
|  brk__   |   0x0800
|  heap    |
|  stack   |
+----------+ - - - - - -
|          |
|  16 kB   |
| RAM drive|   0x1800
|          |
+----------+ - - - - - -
```

### Toolchian and build

Built with a [proprietary gcc-ia16 toolchain](https://web.archive.org/web/20171029190817/https://sourcery.mentor.com/GNUToolchain/release3298) that's no longer available to download (apparently, this was an April's fool joke release from Mentor from 2017; nevertheless it's fully functional).

The build doesn't use standard libraries, and is entirely freestanding/standalone; consequently, everything has to be written from scratch ([`malloc`/`free`](https://github.com/szoftveres/RF_instruments/tree/main/ibmpc/malloc.c), [`vsprintf`/`memcpy`](https://github.com/szoftveres/RF_instruments/tree/main/ibmpc/strlib.c), [assembly startup code](https://github.com/szoftveres/RF_instruments/tree/main/ibmpc/asmstart.S), [linker script](https://github.com/szoftveres/RF_instruments/tree/main/ibmpc/ls.ld), etc..).

Because of this (the build is fully self-contained), the project can be built using any available gcc-ia16 toolchain that is able to compile and link source code into 8086 machine code binary (e.g. [tkchia/gcc-ia16](https://github.com/tkchia/gcc-ia16), which the above mentioned Mentor April's fool release is most likely based on).

![run](unix.png)
