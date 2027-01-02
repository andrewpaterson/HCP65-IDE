# Quick Start

This page goes from nothing to a C++ program running on the emulated HCP65, from the command line.  It
builds the Program template, `hello.exe`, which prints a line and ends, then runs it on the emulator,
then compiles a function of your own and reads the assembly the compiler wrote for it.  Everything
here is for the W65C816, the HCP65's own processor.

The commands are run from the folder that holds the checkouts: `HCP65`, `HCP65-IDE` and
`CommonLibraries` side by side.  They are the Linux ones; on Windows the tools end in `.exe`.

## 1. Build the tools

`hcp65build`, the command line compiler, comes with the HCP65 IDE.  The emulator is a program of its
own.

```text
cmake -S HCP65-IDE/HCP65IDE -B build/HCP65IDERelease -DCMAKE_BUILD_TYPE=Release
cmake --build build/HCP65IDERelease --target hcp65build
cmake -S HCP65/HCP65-Emulator/HCP65Emulator -B build/HCP65EmulatorRelease -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON
cmake --build build/HCP65EmulatorRelease
```

## 2. Build what the HCP65 boots

A program runs under the kernal, from an SD card, on a machine started by the boot loader, and the
console it prints to needs the UART and Video Boards' drivers.  Build them once:

```text
build/HCP65IDERelease/hcp65build HCP65/Boot/HCP65Boot.sln -config "Release|HCP65C816"
build/HCP65IDERelease/hcp65build HCP65/Kernal/HCP65Kernal.sln -config "Release|HCP65C816"
build/HCP65IDERelease/hcp65build HCP65/Drivers/UARTBoard/HCP65UARTBoard.sln -config "Release|HCP65C816"
build/HCP65IDERelease/hcp65build HCP65/Drivers/VideoBoard/HCP65VideoBoard.sln -config "Release|HCP65C816"
```

Started from the command line, the emulator loads the boot loader's ROM from TestHCP65Lib's
`Output/Boot.rom` (the IDE loads Boot's own).  TestHCP65Lib makes it; its Shell group is enough:

```text
cmake -S HCP65/HCP65-Emulator/TestHCP65Lib -B build/TestHCP65Lib64Release -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON
cmake --build build/TestHCP65Lib64Release
TEST_HCP65_KERNAL_ONLY=Shell ctest --test-dir build/TestHCP65Lib64Release
```

## 3. Make a program

Copy the Program template, `HCP65/Templates/Program`, to a folder of your own **beside it**, here
`HCP65/Templates/MyHello` (its project finds HCP65's libraries, the kernal and CommonLibraries by relative paths, so it
must stay at the same depth), or make one in the IDE with File, New, Project..., which writes the paths again for
wherever the project goes ([New Projects](../ide/templates.md#new-projects)).  Its program is `Hello/Hello.cpp`:

```cpp
#include <stdio.h>


int main(void)
{
	printf("Hello from hello.exe.\n");
	return 0;
}
```

`main`'s return value is the program's exit code.

## 4. Build it

```text
cd HCP65/Templates/MyHello
../../../build/HCP65IDERelease/hcp65build Hello.hcp65workspace -card
```

which ends with

```text
Wrote 56649 bytes to .../Hello/Output/HCP65C816/Debug/hello.exe.
Wrote its debug info to .../Hello/Output/HCP65C816/Debug/hello.exe.debug.
Debug|HCP65C816 build succeeded.
Copied .../HCP65-Emulator/HCP65Emulator/Input/SDCard.img to .../Hello/Output/Hello.img.
Wrote .../Hello/Output/HCP65C816/Debug/hello.exe onto .../Hello/Output/Hello.img as \hello.exe.
...
Copied .../Fonts/CONSOLE.SFT onto .../Hello/Output/Hello.img as \OS\Fonts\CONSOLE.SFT.
Wrote \OS\STARTUP.TXT onto .../Hello/Output/Hello.img: \hello.exe, console uart
```

The build compiles `Hello.cpp`, Libc65 (the C library) and BaseLib, which Libc65's heap uses, and
links them into `hello.exe`.  `-card` then makes the card it runs from, `Hello/Output/Hello.img`: the
kernal, the drivers, the console's font, `hello.exe`, and an `\OS\STARTUP.TXT` that runs it and sends
the console to the UART as well as the screen (`console uart`; [STARTUP.TXT](../hcp65/boot.md#startuptxt)).
What goes on the card is in `Hello/Hello.hcp65card`, and what `STARTUP.TXT` says is in the run configuration,
`Hello/.run/Hello.hcp65run` ([Run configurations](../ide/building.md#run-configurations)).

`-card` makes the card of the run configuration that builds the configuration, and the template's run
configuration, `Hello`, builds `Debug|HCP65C816`.  With `-config "Release|HCP65C816"` there is no card to make, and
`hcp65build` says so and builds nothing:

```text
-card makes no card: no run configuration builds Release|HCP65C816.  There are: Hello (Debug|HCP65C816).
```

## 5. Run it

The emulator reads its machine descriptions from its own folder, so it is run from there:

```text
cd HCP65/HCP65-Emulator/HCP65Emulator
../../../build/HCP65EmulatorRelease/HCP65Emulator --card ../../Templates/MyHello/Hello/Output/Hello.img --fast --exit-when-done
```

The line is on the emulator's screen, and the emulator prints what the UART sends:

```text
Hello from hello.exe.
```

`--fast` runs the HCP65 as fast as this computer can, `--exit-when-done` closes the emulator once the
program has ended, and the emulator exits with the program's exit code: `echo $?` says `0`.  Change
`main` to `return 7;`, build again, and the emulator exits with `7`.

### In the IDE

Open `Hello.hcp65workspace` in the HCP65 IDE.  F5 builds the program, makes the card and debugs it on
the emulator, with breakpoints in `Hello.cpp` ([Debugging](../ide/debugging.md)); Ctrl+F5 runs it without
the debugger and shows the exit code in the Run tab ([Running](../ide/building.md#running)).

## 6. See what the compiler writes

A file can be compiled on its own, without linking, to read its assembly.  `Sum.cpp`:

```cpp
int Sum(int* pai, int iCount)
{
	int	i;
	int	iTotal;

	iTotal = 0;
	for (i = 0; i < iCount; i++)
	{
		iTotal += pai[i];
	}
	return iTotal;
}
```

```text
hcp65build -program Sum Sum.cpp -listings Listing
```

writes `Listing/Sum/Sum.lst`, the function's W65C816 assembly with each line of C++ as a comment over the
code compiled from it:

```text
L2:
		; Sum.cpp(9): iTotal += pai[i];
		lda [[D + 23]:24]
		clc
		adc [D + 29]
		sta [D + 29]
		; Sum.cpp(7): for (i = 0; i < iCount; i++)
		inx
```

`-target 65C64` compiles it for the 65C64 instead.  [Listings and Profiles](reference/listings.md) says
how to read a listing, and [W65C816 Code](w65c816.md) why the code looks as it does.

## Next

- [Building Programs](building.md): every `hcp65build` option, a project's HCP65 settings, and the
  plain command line.  For a program of your own, `-show-plain` writes the command line a solution's
  build uses.
- [Supported C++](language.md): what the compiler takes, and the sizes of the types on each processor
  (`int` is 16 bits on the W65C816).
- [Libc65](libc65.md): the C library.
- `HCP65/Templates/README.md`: the templates, and the Coprocessor template, for a program that uses a
  Coprocessor Board.
