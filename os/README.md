# Small embedded system software

### What is this?

Most small embedded operating systems emphasize on driving the hardware and on supporting a set of platforms (CPUs); high-level functionalities are usually custom to the OS, and hence only available on the supported platforms. When a new high-level functionality is needed (e.g. a new, custom command line interface over UART for a microcontroller project, EEPROM storage), it's usually extremely basic (e.g. strcmp() command interpreter and printf() output, EEPROM pages storing fixed-length data), due to the effort needed to properly implement these functions.

This software provides a platform-independent, high-level functionality layer, common user experience and development environment, irrespective of the underlying hardware and low-level implementation. It is not a full operating system, but a collection of useful high-level functions, like an advanced, expression-evaluating, interactive command line shell, BASIC-like programming language, abstract file system and file access abstraction layers, etc.. It also includes an extremely small file system implementation that can be deployed on any small block-access device, a canonical console driver, various commands and functions for complex maths and string manipulation, etc... It emphasizes on universally usable common functions and platform-independence, while trying to maintain a small footprint. Modularity and extendability is also important: new, custom parametrizable and object-returning functions and CLI command can be easily added and used even in BASIC programs.

## Development goals and priorities
1) Platform independent, ANSI-C
   * Anything platform-specific should be external, HAL is essential.
2) Self-contained, no 3rd party dependencies
   * This is a general-purpose building-block of larger system, therefore should not depend on anything that would preclude its integration.
3) Small memory footprint

## Contents

* Use
  * [Command-line interface](#command-line-interface)
  * [Programming](#programming)
  * [Program examples](#program-examples)
* Development
  * [Abstract file system](#abstract-file-system)
  * [Building a complete system](#building-a-complete-system)
  * [Adding a new CLI command](#adding-a-new-cli-command)
* [Deployment examples](#deployment-examples)

## Command-line interface
The CLI is the default user interface of the system. The list of available commands can be printed using the `help` command. The recursive descent parser is implemented in [parser.c](parser.c).

### Syntax

A *keyword* may refer to a command, or a function. Commands follow the `keyword <arg1:expr> <arg2:expr> ...` format, function syntax is `retval = keyword(<arg1:expr>, <arg2:expr>, ...)`. Note that the same *keyword* may implement both a command and a function, the use determines the actual syntax to be used. Example: the `rnd <int>` *command* initializes the random-number generator seed, while the `rnd()` *function* returns a random number:
```
> rnd 1234 
> print rnd() % 100
23
```
### Data types

 * **Integer** (e.g.: `123, -123, 0` , etc..)
 * **Character string** (e.g.: `"string", "special chars\n", " \"nested\" ", ""` , etc..).

###  Operations

The parser has a built-in expression evaluator, with operation precedence rules and parentheses.

* Integer operations:
  * `int + int`, `int - int`, `int * int`, `int / int` basic math operations
  * `int % int` modulo division
  * `int > int`, `int < int`, `int == int`, `int != int`, `int >= int`, `int <= int` arithmetic comparison
  * `int << int`, `int >> int` bitwise shift
  * `int & int`, `int | int`, `int ^ int` bitwise or, and, xor
* String & Integer operations:
  * `str * int(>=0)` Repeat `str` `rval` times (negative right value gives an error)
  * `str << int(>=0)` Insert `rval` sapce characters after the string (negative right value gives an error)
  * `str >> int(>=0)` Insert `rval` sapce characters before the string (negative right value gives an error)
* String & String operations:
  * `str + str` String concatenation
  * `str == str`, `str != str` String comparison

Examples:
```
> print 1+2*3+4*5
27
> print (1+2)*(3+4)*5
105
```
```
> str = (("str" + "ing1") << 2) * (2*2)
> vars
str : "string1  string1  string1  string1  "
```

###  Variables

New variables can be declared (or existing variables overwritten) using the `varname = expression` command-line statement. The type of the variable is the type of the result of the last expression assigned to it ([duck typing](https://en.wikipedia.org/wiki/Duck_typing)).

All variables are global, and exist until the global variable space is cleared by the `clr` command. Existing variables can be listed using the `vars` command.

## Programming

A program comprises of numbered character strings, each containing a program line. Program line syntax is identical to the CLI syntax, as described in the [command-line interpreter](#command-line-interpreter) section. The overall program structure strongly resembles to **BASIC**.

Programs can be saved to- and loaded from the file system, using the `loadprg "filename"` and `saveprg "filename"` commands.

Program lines can be entered (or modified) by typing the line number, followed by the program line in a **string** format:
```
> new
> 0 "a = 3"
> 1 "print fmt(\"Hello %i world\", a)"
> 2 "a -= 1"
> 3 "if a \"goto 1\""
> list
 0 "a = 3"
 1 "print fmt(\"Hello %i world\", a)"
 2 "a -= 1"
 3 "if a \"goto 1\""
> run
Hello 3 world
Hello 2 world
Hello 1 world
Done
```
A program line may contain consecutive commands, separated by `;`. Example:
```
print "going asleep"; sleep 2000; print "awake"
```

### Program control related commands

* `new` new program (all program lines are set to an empty string)
* `list` list the program
* `run` run the program, starting at line 0
* `goto <n>` jump to line number `n` and continue from there
* `gosub <n>` save the next line number, then jump to line number `n` and continue from there
* `return` continue from line number saved by the previous `gosub` command. Any consecutive command following the previous `gosub` command in the same line (e.g. `"gosub 12; print \"will not be printed\""`) will not be executed.
* `end` end program, and give the control back to the interactive CLI
* `if expr "cmdline"` if *expr* is true (non-zero), execute *"command"* (`"cmdline"` command line may contain multiple consecutive commands, separated by `;`, or another nested `if`)

## Program examples

#### Printing the sin(x) function

```
M:> list
 0 "a = 0"
 1 "c = 24"
 2 "n = (256 + sin(a, c)) / 16"
 3 "print fmt(\"[a = %2i] %s\", a, (\"*\" >> n))"
 4 "a += 1"
 5 "if a < c \"goto 2\""
M:> run
[a =  0]                 *
[a =  1]                    *
[a =  2]                        *
[a =  3]                            *
[a =  4]                              *
[a =  5]                                *
[a =  6]                                *
[a =  7]                                *
[a =  8]                              *
[a =  9]                            *
[a = 10]                         *
[a = 11]                     *
[a = 12]                 *
[a = 13]             *
[a = 14]         *
[a = 15]     *
[a = 16]   *
[a = 17] *
[a = 18] *
[a = 19] *
[a = 20]   *
[a = 21]     *
[a = 22]        *
[a = 23]            *
Done
```

The `fmt("fmt string", ...)` function returns a formatted string (its use is similar to `sprintf`).


#### Number guessing game

```
0 "rnd(ticks())"
1 "num = rnd() % 100"
2 "ntry = 1"
3 "gs = prompt(\"Guess [0-99]?\")"
4 "if gs > num \"str = \\"high\\"; goto 7\""
5 "if gs < num \"str = \\"low\\"; goto 7\""
6 "print fmt (\"Found out from %i guesses\", ntry); end"
7 "print fmt(\"Too %s\", str); ntry += 1; goto 3"
```

#### Calculating and printing prime numbers between 3 and 1000

```
0 "n = 3; f = 1000"
1 "d = 1"
2 "d += 1"
3 "if d >= n \"goto 7\""
4 "r = n * (f*10) / d % (f*10)"
5 "if r==0 \"goto 8\""
6 "goto 2"
7 "print n"
8 "n += 1"
9 "if n < f \"goto 1\""
```

## Abstract file system

A hierarcy of abstract classes are available to integrate all underlying data storage formats, character- and block devices under a single file system. Once everything is set up, common functions (like `open_f`, `close_f`, `read_f`, `write_f`, etc..) and CLI commands (`copy`, `del`, `hexdump`, etc..) can operate (and inter-operate) on *any* file in this file system, irrespective of file type-, location-, or underlying physical file system type and device layout.

An actual [configurable, small and efficient, bare minimal FAT filesystem](fatsmall_fs.c) implementation also is provided (for storing and managing files on devices of extremely small volume, like several kbyte I2C EEPROM, RAM drive, etc...), and can seamlessly integrate into the root FS of a system.

### File name syntax

Files are referred to by using their name, in a `"filename"` format if the file is on the *actual drive*, or by `"D:filename"` if the file is on another *drive*. 

### Design

By layer ([implementation](fs_broker.c)):
* fs_broker
  * Singleton object, its main function is to aggregate multiple file systems as *drives*. File systems appear as *DOS-style drives*, and can be referred to by their *drive letter* in the file name ("E:file1"). 
* individual file system wrappers, or generic_fs
  * A wrapper is an interface that aggregates *functions* of a specific file system (UNIX, FAT, SDCARD, etc..)
  * generic_fs is an abstract file system class that can be used to implement a custom file system (e.g. "D" *drive* for character devices, which would be equivalent to `/dev` in a UNIX enviroonment)
* generic_file
  * Underlying abstraction layer, for implementing *generic* files under a *generic_fs* (e.g. a UART can be set up as a character file, with the name "con", under "D" generic file system (*drive*), which would be equivalent to "/dev/con" in UNIX-like systems)

### File system related commands
* `cd "D"` switch *drive* (note that directory hierarchy is not supported, hence reusing `cd` for this purpose)
* `dir` list files on the *current drive*

### File handling and access related commands
Files can be referred to by `"filename"` if the file is on the *actual drive*, or by `"D:filename"` if the file is on another *drive*, where `D` is the *drive letter*. 
* `copy "src" "new" <opt:[bytes]>` copy files
* `del "file"` delete file from file system
* `hexdump "file"` Hex dump content in `| xxxxxxxx xxxxxxxx | ASCII |` format

### File system related system calls
* `open_f (char* name, int flags);` Open a file, return value is a new `fd`
* `close_f (int fd);` Close an open `fd`
* `read_f (int fd, char* buf, int count);` Read from file
* `read_f_all (int fd, char* buf, int count);` Wrapper to `read_f`, blocking read until `count` characters are read
* `read_f_line (int fd, char* buf, int count);` Wrapper to `read_f`, blocking read until `\n` character is received
* `watch_read_f (int fd, int timeout);` return `true` if there's anything to read
* `write_f (int fd, char* buf, int count);` Write to file
* `write_f_all (int fd, char* buf, int count);` Wrapper to `write_f`, blocking write until `count` characters are written
* `rewind_f (int fd);` Reset the r/w position to zero
* `delete_f (char* name);` Delete a file

## Building a complete system

### Hardware abstraction layer 

After integrating the source code of this software into an existing project (e.g. copying the entire os/ directory into the source tree), platform-specific functions (listed in [hal_plat.h](hal_plat.h)) need to be implemented. E.g. `void *t_malloc (size_t size);`, `char *t_strdup (const char *c);` and `void t_free (void *ptr);` are mandatory. These are normally just wrappers for the off-the-shelf `malloc`, `free` and `strdup`, however they also can be used for tracking memory allocations and detecting leaks.

### Startup and initialization

#### An example `main.c` of a theoretical project:

Some necessary headers

```
#include "os/hal_plat.h" // HAL
#include "os/commands.h" // Commands
#include "os/globals.h" // Global definitions
#include "os/resource.h" // Variables
#include "os/parser.h" // Command line parser
#include "os/fatsmall_fs.h" // Small footprint FS
#include "os/terminal_input.h" // Canonical / non-canonical line reader
```

We're going to reserve a 32kByte chunk of memory for RAM drive, this will be drive 'M' in our file system. The filesystem on this device will be a [configurable, small and efficient, bare minimal FAT filesystem](fatsmall_fs.c). So first, we define 64 byte block size R/W functions for this device. We can also implement I2C EEPROM (or even SD card) page read and write functions in a similar way:

```
#define RAMDRIVE_PAGE (64)
#define RAMDRIVE_SIZE (32768)
#define RAMDRIVE_MAX_PAGEADDRESS ((32768) / (RAMDRIVE_PAGE))

int ramdrive_read_page (blockdevice_t* blockdevice, int pageaddress) {
    if (pageaddress >= RAMDRIVE_MAX_PAGEADDRESS) {
        return 0;
    }
    memcpy(blockdevice->buffer, blockdevice->context + (pageaddress * RAMDRIVE_PAGE), RAMDRIVE_PAGE);
    return RAMDRIVE_PAGE;
}


int ramdrive_write_page (blockdevice_t* blockdevice, int pageaddress) {
    if (pageaddress >= RAMDRIVE_MAX_PAGEADDRESS) {
        return 0;
    }
    memcpy(blockdevice->context + (pageaddress * RAMDRIVE_PAGE), blockdevice->buffer, RAMDRIVE_PAGE);
    return RAMDRIVE_PAGE;
}
```
Next, we implement some basic console character I/O wrapper functions:
```
char get_online_char (void) {
    char c = your_platform_specific_way_of_reading_a_single_character_from_your_console(); // Blocking read
    return c;
}

int wait_online_char (int timeout) {
    int a = your_platform_specific_way_of_checking_whether_character_is_ready_to_be_read_from_your_console(timeout); // returns after timeout
}

void put_online_char (char c) {
    your_platform_specific_way_of_writing_a_single_character_on_your_console(c); // Blocking write
}
```
Here we go:
```
int main (void)
{
  blockdevice_t *ramdrive; // Block device for RAM drive 'M'
  fs_t *ramfs;             // File system object for RAM drive 'M'

  /* Allocating 32kByte for the RAM drive */
  void* ramdrvmem = t_malloc(RAMDRIVE_SIZE);  // t_malloc must be implemented, for any platform. Normally it's just a malloc wrapper
  if (!ramdrvmem) {
      console_printf("RAMDRIVE alloc error"); // Definition of console_printf is in hal_plat.h, this needs to be implemented for this platform
      cpu_halt();                             // Definition of cpu_halt is in hal_plat.h, this needs to be implemented for this platform
  }

  /* Instantiating the block device object for RAM drive */
  ramdrive = blockdevice_create(RAMDRIVE_PAGE, RAMDRIVE_MAX_PAGEADDRESS, ramdrive_read_page, ramdrive_write_page, ramdrvmem); // Instantiating with the above defined R/W functions
  if (!ramdrive) {
      console_printf("RAMDRIVE bd init error");
      cpu_halt();
  }

  /* Instantiating a fatsmall_fs object for the RAM drive */
  ramfs = fs_create(ramdrive);  // Instantiating with the above defined RAM drive block device
  if (!ramfs) {
      console_printf("ramFS init error");
      cpu_halt();
  }
  fs_format(ramfs, 16); // RAM drive always needs formatting at each startup

  /* Instantiating the fs_broker singleton object, this is our main File System access and aggregation object */
  fs = fs_broker_create(); // fs is a singleton, it's defined in globals.c
  if (!fs) {
      console_printf("FSbroker init error");
      cpu_halt();
  }

  /* Registering the RAM drive, as drive 'M'. From now on, we can refer to it using the drive letter */
  fs_broker_register_fs(fs,
                        ramfs,
                        'M',
                        (int (*)(void*, char*, int)) fs_open,
                        (void (*) (void*, int)) fs_close,
                        (void (*) (void*, int)) fs_rewind,
                        (int (*) (void*, int, char*, int)) fs_read,
                        (int (*) (void*, int, int)) fs_watch_read,
                        (int (*) (void*, int, char*, int)) fs_write,
                        (int (*) (void*, char*)) fs_delete,
                        (int (*) (void*)) fs_opendir,
                        (int (*) (void*, char**, int*)) fs_walkdir,
                        (int (*) (void*)) fs_closedir);

  /*
   * Creating a terminal_input object; later on, we'll create a 'D' device file system
   * and a 'D:con' generic file, so that we can read from and write to the console
   * using read_f and write_f functions, as if the console was a regular character file,
   * similar to UNIX /dev file access
   */
  terminal_input_t* terminal = terminal_input_create(get_online_char,
                                                     wait_online_char,
                                                     put_online_char,
                                                     1,
                                                     8); // line not used
  if (!terminal) {
        console_printf("terminal init error");
        cpu_halt();
  }
  /* Creating the generic file for the console */
  generic_file_t *confile = generic_file_create ("con", terminal,
                                                      nullfile_open,
                                                      nullfile_close,
                                                      consolefile_readline_raw,
                                                      consolefile_watch_read,
                                                      consolefile_write);

  /* Finally, creating the generic filesystem 'devfs' */
  generic_fs_t *devfs = generic_fs_create();
  if (!devfs) {
      console_printf("devfs init error");
      cpu_halt();
  }

  /* Registering the 'con' console generic file in the 'devfs' generic filesystem */
  if (generic_fs_register_file(devfs, confile) < 0) {
      console_printf("file reg error");
      cpu_halt();
  }

  /*
   * And at last, registering (mounting) the generic 'devfs' file system. Now we have 'D:con' file
   * and we can read and write to it.
   * To the user, access to 'D:con' or any file on the RAM drive 'M:' are fully identical and transparent.
   */
  fs_broker_register_fs(fs,
                        devfs,
                        'D',
                        (int (*)(void*, char*, int)) generic_fs_open,
                        (void (*) (void*, int)) generic_fs_close,
                        (void (*) (void*, int)) generic_fs_rewind,
                        (int (*) (void*, int, char*, int)) generic_fs_read,
                        (int (*) (void*, int, int)) generic_fs_watch_read,
                        (int (*) (void*, int, char*, int)) generic_fs_write,
                        (int (*) (void*, char*)) generic_fs_delete,
                        (int (*) (void*)) generic_fs_opendir,
                        (int (*) (void*, char**, int*)) generic_fs_walkdir,
                        (int (*) (void*)) generic_fs_closedir);


  /* OPTIONAL: registering a 'null' file under 'D' drive. Similar to /dev/null in UNIX */
  generic_file_t *nullfile = generic_file_create ("null", NULL,
                                                      nullfile_open, // The implementation is 
                                                      nullfile_close,
                                                      nullfile_read,
                                                      nullfile_watch_read,
                                                      nullfile_write);

  if (generic_fs_register_file(devfs, nullfile) < 0) {
      console_printf("file reg error");
      cpu_halt();
  }

  /* Instantiating the main program object */
  program = program_create(20, 80); // 20 lines, 80 characters each -> 1.6k max program size
  if (!program) {
      console_printf("program init error");
      cpu_halt();
  }

  /* Setting up the commands */
  setup_commands();

  program_ip = 0; // Resetting some globals
  program_run = 0; // 
  subroutine_sp = 0;

  iostack = NULL;

  /* Opening the console, as STDIO */
  int fcon = open_f(fs, "D:con", 0);
  if (fcon < 0) {
      console_printf("conio file error");
      cpu_halt();
  }
  stdiostack_push(&iostack, fcon, fcon, fcon);

  // Endless loop of user interaction
  command_line_loop(); // implemented in globals.c

  // EOF, Done 
  console_printf("\nDone");
  return 1;
}
```

## Adding a new CLI command

Lots of examples in [commands.c](commands.c)

Example: `incr(n)` funciton, taking one `<int>` argument, incrementing it, and returning the result:
```
int incr_func (cmd_context_s* ctxt) {
    int num;

    // Getting the argument, expecting INT
    // The parser evaluates any complex expression for us before providing the final value here:
    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, "Not a number");
        return 0;
    }
    num = ctxt->params->n;
    obj_consume(&(ctxt->params)); // Subsequent argumets could follow

    // Incrementing, this is the main function
    num += 1;
    
    // Pushing the return value onto the return stack.
	  obj_add_num(&(ctxt->ret), num);
	
	  // rc==0 means failure, rc!=0 means success
    return 1;
}
```
Finally, we register the keyword. A small hint text is printed next to the command when typing `help`:
```
keyword_add("incr", "(<int>) - increment a number", incr_func);
```
Once registered, it's ready to be used:
```
> help
  ...
  incr (<int>) - increment a number
  ...
> print incr(6*8) - 10
39
```

## Deployment examples
* STM32
  * [6 GHz RF signal generator](https://github.com/szoftveres/RF_instruments/tree/main/siggen) runs this system software as its main human access and programming interface and driver library. RF signal generator functionalities are added as application-specific commands.
  * [Custom DSP/dev board](https://github.com/szoftveres/RF_instruments/tree/main/dsp_stm32H7) also uses this system software as its main human interface and device driver library.
  * The system can be deployed on *any* STM32 Nucleo board 
* x86 bare metal
  * [16-bit IBM PC operating system](https://github.com/szoftveres/RF_instruments/tree/main/ibmpc), bootable from a floppy disk. 16-bit x86 and a single 64k segment serves as a good representation of a *small* system, which this software is intended to be able to be deployed to.
* Linux executable binary
  * [Unix executable](https://github.com/szoftveres/RF_instruments/tree/main/unix) makes an instance of this system software runnable as a Linux binary (thanks to its hardware abstraction layer). It's useful for development and testing of new features, on a regular Linux PC.


