## Unix executable binary

Makes running, development and testing of the [System Software](https://github.com/szoftveres/RF_instruments/tree/main/os) possible on regular Linux PC.

A [UNIX file-system wrapper](unixfs_wrapper.c) makes the files under the current running directory accessible, under *drive letter* 'U'. A 32kB RAM drive is also available, as *drive* 'M'.

Build and run:

```
make
./instr_os_unix.bin

```

![run](unix.png)
