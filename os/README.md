# Small embedded system software

### What is this?

Most small embedded operating systems emphasize on driving the hardware, any higher level functionality is up to the developer to implement. When e.g. a simple command line interface over UART is needed for a microcontroller project, it's usually custom and extremely basic (e.g. strcmp() command interpreter and printf() output).

This software provides a platform-independent, high-level functionality layer, common user experience and development environment, irrespective of the underlying hardware and low-level implementation. It is not a full operating system, but a collection of useful high-level functions, like an advanced, expression-evaluating, interactive command line shell, BASIC-like programming language, abstract file system and file access abstraction layers, etc.. It also includes an extremely small file system implementation that can be deployed on any small block-access device, a canonical console driver, various commands and functions for complex maths and string manipulation, etc... It emphasizes on universally usable common functions and platform-independence, while trying to maintain a small footprint. Modularity and extendability is also important: new, custom parametrizable and object-returning functions and CLI command can be easily added and used even in BASIC programs.

## Development goals and priorities
1) Platform independent, ANSI-C
   * Anything platform-specific should be external, HAL is essential.
2) Self-contained, no 3rd party dependencies
   * This is a general-purpose building-block of larger system, therefore should not depend on anything that would preclude its integration.
3) Small memory footprint

## Contents

* [Command-line interpreter](#command-line-interpreter)
* [Programming](#programming)
* [File system](#file-system)
* [Program examples](#program-examples)
* [Integration into an embedded system](#integration-into-an-embedded-system)
* [DSP chain](#dsp-chain)

## Command-line interpreter
The command-line interpreter is the main interactive interface of the system. The list of available commands can be printed using the `help` command.

### Syntax

Commands follow the `keyword <arg1> <arg2> ...` format.
A command can have a return value and be used as a function; in this case the syntax is `retval = keyword(<arg1>, <arg2>, ...)`. Note that the same keyword may be used either as a command, or a function. The use determines the actual syntax to be used.

Example: the first `rnd <int>` *command* initializes the random-number generator seed, while the `rnd()` *function* returns a random number (print *command* then prints it).
```
> rnd 1234 
> print rnd()
```
The actual implementation behind the keyword is the same, however the command-line parser expects parentheses in case a keyword is being used as a function.
```
> print sqrt(256)
16
> sqrt 256
unused retval
```

### Data types

The parser currently supports two data object types:
 * **Integers** (e.g.: `123, -123, 0` , etc..)
 * **Character strings** (e.g.: `"string", "special chars\n", " \"nested\" ", ""` , etc..).

###  Operations

The parser has a full-blown expression evaluator, with built-in operator precedence and parentheses. Currently supported operations:
* `int + int` addition
* `int - int` subtraction
* `int * int` multiplication
* `int / int` division
* `int % int` modulo division
* `int > int`, `int < int`, `int == int`, `int != int`, `int >= int`, `int <= int` arithmetic comparison
* `int << int`, `int >> int` bitwise shift
* `int & int`, `int | int`, `int ^ int` bitwise or, and, xor

* `str * int(>=0)` String multiplication (negative right value gives an error)
* `str << int(>=0)` Insert `int` sapce characters after the string (negative right value gives an error)
* `str >> int(>=0)` Insert `int` sapce characters before the string (negative right value gives an error)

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

New variables can be declared using the `varname = expression` command-line statement; the same syntax can be reused for overwriting the value stored in an existing variable. The type of the variable is the type of the last expression assigned to it ([Duck typing](https://en.wikipedia.org/wiki/Duck_typing)).

Variables declared at any time exist in the global context of the system, and can be identified and referred to by their unique variable name. Existing variables can be listed using the `vars` command, and the entire global variable space can be cleared by the `clr` command.

## Programming

A program comprises of lines of character strings, containing commands and expressions. The syntax is described in the [command-line interpreter](#command-line-interpreter) section. The overall program structure strongly resembles to **BASIC**.

Programs can be saved to- and loaded from the file system, using the `loadprg "filename"` and `saveprg "filename"` commands.

Program lines can be entered (or overwritten) by typing the program line number, followed by the program line in a **string** format:
```
> new
> 0 "a = 3"
> 1 "print \"Hello world\""
> 2 "a -= 1"
> 3 "if a \"goto 1\""
> list
 0 "a = 3"
 1 "print \"Hello world\""
 2 "a -= 1"
 3 "if a \"goto 1\""
> run
Hello world
Hello world
Hello world
Done
```
A program line may contain consecutive commands, separated by `;`. Example:
```
print "hang on"; sleep 2000; print "ok, continue"
```

### Program control related commands

* `new` new program (all program lines are set to an empty string)
* `list` list the program
* `run` run the program, starting at line 0
* `goto <n>` jump to line number `n` and continue from there
* `gosub <n>` save the next line number, then jump to line number `n` and continue from there
* `return` continue from line number saved by the previous `gosub` command. Any consecutive command following the previous `gosub` command in the same line (e.g. `"gosub 12; print \"will not be printed\""`) will not be executed.
* `end` end program, and give the control back to the interactive command-line interpreter
* `if expr "command"` if *expr* is true (non-zero), execute *"command"* ("command" may be a command line containing multiple consecutive commands, separated by `;`)

## File system

The system provides file access functions `open_f`, `close_f`, `read_f` and `write_f`, irrespective file type-, location-, or underlying file physical system type and device layout. This level of abstraction is achieved using an architecture comprised of hierarchical layers abstraction classes, which helps integrate different devices and file-systems.

Files are referred to by using their name, in a `"filename"` format if the file is on the *actual drive*, or by `"D:filename"` if the file is on another *drive*. 

### Design

By layer:

* fs_broker
  * Singleton object, its main function is to aggregate multiple file systems. File systems appear as *DOS-style drives*, and can be referred to by their *drive letter* in the file name ("E:file1"). 
* individual file system wrappers, or generic_fs
  * A wrapper is an interface that aggregates *functions* of a specific file system (UNIX, FAT, SDCARD, etc..)
  * generic_fs is an abstract file system class that can be used to implement a custom file system (e.g. for character devices)
* generic_file
  * Underlying abstraction layer, for implementing *generic* files under a *generic_fs* (e.g. a character file, under "D" generic file system, which is similar to "/dev" in UNIX systems)

The system includes a [configurable, small and efficient, bare minimal FAT filesystem](fatsmall_fs.c) (class implements layer 2 in the above hierarchy), for storing and managing files on devices on extremely small volumes (I2C EEPROM, several kbyte RAM drive, etc...).

### File system related commands
* `cd "D"` switch file system (note that directory hierarchy is not supported, hence reusing `cd` for this purpose)
* `dir` list files on the *current drive*

### File handling and access related commands
Files can be referred to by `"filename"` if the file is on the *actual drive*, or by `"D:filename"` if the file is on another *drive*, where `D` is the *drive letter*. 
* `copy "src" "new" <opt:[bytes]>` copy files
* `del "file"` delete file from file system
* `hexdump "file"` Hex dump content in `| xxxxxxxx xxxxxxxx | ASCII |` format

### File system related system calls
* `open_f (char* name, int flags);` Open a file, return value is a new `fd`
* `close_f (int fd);` Close and open `fd`
* `read_f (int fd, char* buf, int count);` Read from file
* `read_f_all (int fd, char* buf, int count);` Wrapper to `read_f`, blocking read until `count` characters are read
* `read_f_line (int fd, char* buf, int count);` Wrapper to `read_f`, blocking read until `\n` character is received
* `watch_read_f (int fd, int timeout);` return `true` if there's anything to read
* `write_f (int fd, char* buf, int count);` Write to file
* `write_f_all (int fd, char* buf, int count);` Wrapper to `write_f`, blocking write until `count` characters are written
* `rewind_f (int fd);` Reset the r/w position to zero
* `delete_f (char* name);` Delete a file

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

## Integration into an embedded system

### Hardware abstraction layer 

After integrating the source code of this software into an existing project (e.g. copying the entire os/ directory into the source tree), the necessary platform-specific functions listed in [hal_plat.h](hal_plat.h) need to be implemented. E.g. `void *t_malloc (size_t size);`, `char *t_strdup (const char *c);` and `void t_free (void *ptr);` are mandatory. These are normally just wrappers for the off-the-shelf `malloc`, `free` and `strdup`, however they also can be used for tracking memory allocations and detecting leaks.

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

## DSP chain

Features:
 * 16 bit unsigned integer samples (0 - 65535)
 * Sample rate: 1 - 65535 Hz
 * Correct sample rate is always communicated down the chain
 * Arbitrary order and number of elements

DSP chain can be realized by using special DSP commands and adding the `->` operator between them (similar to Unix-pipes). After entering a command line, a pseudo-scheduler begins a *job* and waits until all the DSP elements are finished. Sample rate is communicated down the chain so that each DSP chain element is aware of its sample rate. 

The following line implements a simple WAV file player, playing the audio through the DAC (these lines can be part of a program, e.g. implementing a simple playlist):
```
wavfilesrc "fraise.wav" -> dacsnk
```

`wavfilesrc` opens a WAV file and reads its parameters, then then attaches to one end of the *inter-element pipe* (represented by the `->` symbol) and communicates the sample rate, then streams the samples till it reaches the end of the file. The command `dacsnk` attaches to the other end of the *pipe*, reads the sample rate and starts the DAC, and plays the samples on the analog output until there's data to read from the pipe. When `wavfilesrc` finishes and detaches from the *pipe* (*EOF* condition), the reader also detaches from the other side and exits. When all *elements* detached from all pipes and exited, the command line interpreter cleans up all the pipes.

```
wavfilesrc "wav44100.wav" -> df 2 4 -> gain -6 -> wavfilesnk "wav22050.wav"
```
This *job* opens up a WAV file, sends the samples into a downsampling (decimating by a factor of 2) halfband filter, followed by an attenuator element, which in turn sends the samples into a *wav file sink*, an element that creates a WAV file from the samples it received. Hence, this job realizes a WAV file downsampling and amplitude halving function. The filter element calculates and communicates the correct (/2) sample rate downstream so that the WAV file header of the *new* file will contain the correct new sample rate.

```
adc1src 8000 -> wavfilesnk "audio1.wav"
```
Simple 8 kHz sample rate audio recorder. Moving the side-switch to the *Break* position on the [STM32H7 DSP / controller board](https://github.com/szoftveres/RF_instruments/tree/main/dsp_stm32H7) signals the job elements to finish, in this case to stop recording.

### DSP chain elements

#### wavfilesrc "file"
Type: source

Description: Opens up a WAV file and streams its samples out. The samples are always converted to 16-bit mono (e.g. two channels of a stereo file are mixed into one).

#### adc1src [samplerate]
Type: source

Description: Starts ADC1 at the given sample rate (max: 65535) and streams its samples out.

Note: platform-dependent (e.g. [STM32H7 analog / DSP / controller board](https://github.com/szoftveres/RF_instruments/tree/main/dsp_stm32H7) implements it).

#### wavfilesnk "file"
Type: sink

Description: Records incoming samples into a mono 16-bit WAV file. At the end it updates the WAV file header with the up-to-date WAV file information (lenght, sample rate, etc..).

#### dacsnk
Type: sink

Description: Starts the DAC at the received sample rate and plays the samples on the analog output.

Note: platform-dependent (e.g. [STM32H7 analog / DSP / controller board](https://github.com/szoftveres/RF_instruments/tree/main/dsp_stm32H7) implements it).

#### nullsnk
Type: sink

Description: Receives samples, then prints out statistics (sample rate, number of samples, min, max, etc..)

#### sine [samplerate] [frequency] [samples]
Type: source

Description: Generates a full-amplitude pure sine tone for the given number of samples. 

#### noise [samplerate] [samples]
Type: source

Description: Generates full-amplitude noise for the given number of samples. 

#### df [decimation factor] [bf]
Type: through

Description: Downsampling filter with settable parameters and built-in FIR lowpass filter synthesis. The first parameter sets the decimation factor, the second parameter (bf - beautiness factor, min: 1 max: 24) is the number of zero-crossings of the impulse-response of the synthesized FIR filter (i.e. how close it is to an ideal brickwall lowpass filter), and consequently the number of taps required to realize it.

bf = 1:

 * ![bf1](doc/bf1.png)


bf = 2:

 * ![bf2](doc/bf2.png)


bf = 3:

 * ![bf3](doc/bf3.png)


bf = 4:

 * ![bf4](doc/bf4.png)

#### gain [dB]
Type: through

Description: Attenuates (negative dB) or amplifies (positive dB) at 1 dB granularity.

### OFDM modem

Description: Audio OFDM modem; 4 QPSK carriers + 1 center pilot, 8 bits (1 byte) per symbol, 100 sybols per second. The center carrier frequency can be anywhere within the audio spectrum, both the Rx and Tx sides use down- and upsampling to achieve required (high) center frequency and sufficiently low baseband sample rate for efficient processing (Fourier transform).

#### Receiver

The packet starts with 4 identical preamble symbols, the receiver autocorrelates them and detects the trailing edge of the preamble pulse train and thereby the symbol boundary. This is done by comparing the result of the (power-compensated) autocorrelation and a delayed copy of it; when the first training symbol (which is different from the preambles) arrives, the autocorrelation drops off while its delayed copy still maintains unity.
After the training symbol (which is used for per-carrier equalization and phase compensation) the rest of the packet follows a conventional packet structure (length, CRC and data, all encoded into OFDM symbols), except that more training symbols are periodically inserted within the packet payload after a certain number of payload symbols. This is to give the receiver an opportunity to track and compensate for any phase shift during (a potentially long) packet transmission, due to frequency mismatch or phase variation.

Implementation [here](https://github.com/szoftveres/RF_instruments/blob/main/os/modem.c).

![ofdmmodem_rx](doc/ofdmmodem_rx.png)

![ofdmtiming](doc/ofdmtiming.png)

Spectrum of one packet (pilot centered at 4 kHz):

![ofdm_spectrum](doc/ofdm.png)


## Projects using this system software
 * [6 GHz RF signal generator](https://github.com/szoftveres/RF_instruments/tree/main/siggen) runs this system software as its main human access and programming interface and driver library. RF signal generator functionalities are added as application-specific commands.
 * [STM32H7 analog / DSP / controller board](https://github.com/szoftveres/RF_instruments/tree/main/dsp_stm32H7) also uses this system software as its main human interface and device driver library.
   * [6 GHz Vector Network Analyzer](https://github.com/szoftveres/RF_instruments/tree/main/vna)
 * [Unix runtime / development environment](https://github.com/szoftveres/RF_instruments/tree/main/unix) makes this system software runnable on Linux (thanks to its hardware abstraction layer), thereby enabling its development on a regular PC without any specific hardware.


