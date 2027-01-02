# Building Programs

<!-- cpp
#include "CppCompiler65Lib/CPP65Builder.h"
#include "CppCompiler65Lib/CPPTargetW65C816.h"
char*	szLibc65;
char*	szCommonLibraries;
char*	szDirectory;
-->

`hcp65build` compiles and links HCP65 programs from the command line, the same way the HCP65
IDE does.  It builds in one of two ways:

- **From a solution.**  A Visual Studio `.sln` or `.vcxproj` says which files and include
  directories each project has, and the projects' HCP65 settings say how to build them for the
  HCP65.  The same solution still builds natively in Visual Studio.
- **From a plain command line.**  The sources, include directories and output are all given as
  arguments, with no solution.

Its source is in the HCP65 IDE's repository (`HCP65-IDE/HCP65Build`), and it is built with the IDE.  On Linux
it's `hcp65build`; on Windows `hcp65build.exe`.

## Building a solution

```text
hcp65build <file.sln | file.vcxproj | file.hcp65workspace> [options]
```

| Option | Meaning |
|---|---|
| <code>-config "Release&#124;HCP65C816"</code> | The configuration to build: one the solution lists.  Default: the workspace's last one, else the first HCP65 one. |
| `-run "ModPlay Debug"` | The [run configuration](../ide/building.md#run-configurations): it names the configuration to build, and its card file says which card `-card` writes.  Default: the first run configuration that builds the configuration. |
| `-rebuild` | Build everything.  Without it a GCC or MSVC build leaves what is up to date; an HCP65 build leaves the units already compiled (below). |
| `-startup <project>` | The project whose program is built.  Default: the one the workspace names, else the first. |
| `-no-profile` | Build without the [profile](#programs-profile) beside the startup project. |
| `-card` | Once the whole build has succeeded, also make the run configuration's SD card image as a run in the IDE makes it: a copy of the card file's base, its files and folders, `\OS\STARTUP.TXT` from the run configuration's start up lines, and each executable, module and carded image (such as `OS.SYS`) the workspace builds at the path the card file gives.  If the startup solution's program wouldn't go on a card (no run configuration builds the configuration, the one that does has no card file, or its card file has no `Program` for the program) it says which and builds nothing, with exit code 2. |
| `-show-plain <file>` | Write the build as a [plain command line](#a-plain-command-line) instead of building.  `hcp65build @<file>` then builds the same thing. |

The program goes in `Output/<platform>/<configuration>` and the listings in `Listing/<platform>/<configuration>`, beside
the solution (`Output/HCP65C816/Release`).  Each project's listings are in a folder with its name
(`Listing/HCP65C816/Release/BaseLib/Chars.lst`), at the source's path in the project; those of sources outside the
project's folder are in one with their folder's name too (`HCP65ModPlay.User`).  For example, from `HCP65/ModPlay`:

```text
hcp65build HCP65ModPlay.sln -config "Release|HCP65C816"
```

Beside the program is a `.objects` folder (`modplay.exe.objects`) with each unit's [object](reference/object-format.md),
which the next build uses for the units that haven't changed.  A unit is compiled again when its source, a header it
includes or an option it is compiled with has changed, or when a function it inlined from another unit has.  The build
lists the units it compiles, those with warnings, and how many it didn't need to:

```text
892 of 893 units were already compiled.
```

The units of each library project, and of Libc65, are also kept beside the library, in its own `Output` folder
(`BaseLib/Output/HCP65C816/Release/BaseLib.hcp65build.objects`).  The first build of another program with the same
library, compiled with the same options and defines, takes them from there and compiles little but its own sources.
The IDE keeps its own beside them (`BaseLib.HCP65IDE.objects`).  A program built with a [profile](#programs-profile)
neither uses these folders nor writes to them.

The program and its listings are the same as `-rebuild` makes them.  All of these folders can be deleted: what was in
them is compiled again.  Another `hcp65build` compiles everything, and so does another profile.

### Project's HCP65 settings

How a program is compiled and what it is linked into are in its project, the `.vcxproj`, in groups for the HCP65
platforms `HCP65C816` and `HCP65C64`, or `SFT65C816` for a ROM for the SFT board.  Visual Studio has no such platform
and reads none of them.  Each unit is compiled with its platform's machine define, `__HCP65__=1` or `__SFT65__=1`, so
code shared between the two machines can tell them apart.  This is
`HCP65/ModPlay/HCP65ModPlay.vcxproj`'s:

```xml
<ItemDefinitionGroup Condition="'$(Platform)'=='HCP65C816'">
  <HCP65Link>
    <Executable>modplay.exe</Executable>
    <Entry>UserStart</Entry>
    <Limit>0x200000</Limit>
    <Symbols>UserHeapSize=0x180000</Symbols>
  </HCP65Link>
</ItemDefinitionGroup>
```

A group for a platform is every configuration's of it; one for
<code>'$(Configuration)&#124;$(Platform)'=='Debug&#124;HCP65C816'</code> is that configuration's alone.  A group can
be in a property sheet the project imports: `CommonLibraries/HCP65Compile.props`, which every project the HCP65
compiler builds imports, has `Debug` for the Debug configurations.

`HCP65Compile` has the compile options, each named as in the table below with `true` or `false`.
They are of two kinds:

- **The whole program's**: `NoFloats`, `MathTables`, `PreferSize`, `Exceptions`, `KeepUnusedObjects`,
  `StubMissing` and `UseProfile`.  They are read from the program's own project (the solution's startup project)
  and apply to every library linked into it, so one BaseLib is built without floats in the kernal and with them in
  a program.
- **A project's own**: `Debug`, `Unoptimised`, `WarnMissingOverride`, `WarnStringToPointer`, `WarnNarrowing`,
  `MultiWordCasts` and `CConversions`.  Each project's settings apply to its own code.  A project that says nothing
  of one, and the runtime, have what the program's project says.

| Setting of `HCP65Compile` | Meaning |
|---|---|
| `NoFloats` `true` | Floating point is an error.  The kernal is built this way. |
| `MathTables` `false` | Build to run without the maths tables in memory: the multiplies use the table-free runtime.  For the kernal, its drivers and the operating system, which run before the tables are loaded. |
| `PreferSize` `true` | Prefer smaller code to faster where the compiler has the choice. |
| `Exceptions` `true` | Compiles the program with C++ exceptions: `throw`, `try` and `catch`.  Without it they are errors, and no code pays for them; with it a program is a few percent bigger and slower.  See [Exceptions](language.md#exceptions). |
| `WarnMissingOverride` `false` | No warning for a function that overrides a base class's virtual function without being declared `override` (or `final`).  The warning is on unless a project says this. |
| `KeepUnusedObjects` `true` | Link a global whose making or destroying runs code (a constructor, a destructor, an initialiser that isn't a constant) though nothing refers to it, so it is made and destroyed as the standard says.  Without it such a global goes with the rest of what nothing uses. |
| `WarnStringToPointer` `true` | Warn when a string literal, which is `const`, becomes a `char*`.  C++14 has no such conversion; the compiler still makes it, as code written before is full of it, and says nothing unless a configuration asks. |
| `WarnNarrowing` `true` | Warn when a value that isn't a constant becomes a narrower integer without a cast: a `long` stored in, passed as or returned as an `int`, which is 16 bits on the W65C816.  Off unless a project asks, as code written for a 32 bit `int` has many that are right (see [Diagnostics](reference/diagnostics.md#narrowing)). |
| `MultiWordCasts` `true` | Accept `unsigned int(3)`, a cast written as a type of more than one word and brackets, as the Microsoft compiler does.  Without it that is an error, as C++14 has it: write `unsigned(3)` or `(unsigned int)3`. |
| `CConversions` `true` | The sources are C: a `void*` becomes a pointer to any object, and a number an enum's value, with no cast; an enum is incremented; and a pointer is compared with `0` by `<` and `>`.  C++ refuses each of these. |
| `StubMissing` `true` | A function used but defined by no unit is a warning, and the program stops if it gets there.  Without it the build fails naming each one.  A module (a driver) is never checked: what it doesn't define is imported from the kernal when it is loaded. |
| `UseProfile` `false` | Build without the [profile](#programs-profile) beside the project, though it is there. |
| `Debug` `true` | Built for the debugger: each variable, parameters too, is kept in its frame where the debugger reads it, nothing is inlined, and every function has a frame of its own.  The rest is still optimised, so the kernal still fits.  Usually set on the <code>Debug&#124;HCP65C816</code> configuration. |
| `Unoptimised` `true` | The project is built for the debugger without the optimiser at all, so stepping follows every line as it is written: for a program that is being stepped through, at the cost of its size and speed. |

`HCP65Link`, in the program's project, says what is linked.  It names one file, which says what the build writes;
a project with none is only compiled.

| Setting of `HCP65Link` | Writes |
|---|---|
| `Executable`, with `Entry`, `Limit` and `Symbols` | A program the HCP65 kernal loads and runs.  `Symbols` are absolute symbols the loader or the program reads, `Name=Value` separated by semicolons, such as `UserHeapSize=0x180000`. |
| `Image`, with `Size`, `Fill`, `Limit`, `Load`, `Text` and `Regions` | A file of a fixed size, such as a ROM.  `Regions` say where the code linked at each range of addresses goes in the file, `Start-End@Offset` separated by semicolons. |
| An `Image`'s `HexFile` | The same image as Intel hex, in `HexFile` beside it, from its `Load` address and without what is only the fill: for a ROM programmer, or an emulator that loads one. |
| An `Image`'s `LateFile`, `LateRegion` and `LateEntries` | Its late code, which it loads itself, in `LateFile` beside it: what only the `LateEntries` (symbols separated by semicolons) lead to, linked in `LateRegion` (`Start-End`) as far as it holds ([Late code](../65c64/linking.md#late-code)).  The kernal's is `OS2.SYS`. |
| An `Image`'s `SeldomFile`, `SeldomEntries` and `SeldomForbidden` | Its seldom code, a module it loads itself anywhere, in `SeldomFile` beside it: what only the `SeldomEntries` (symbols separated by semicolons) lead to.  The link fails if a `SeldomForbidden` symbol reaches it ([Seldom code](../65c64/linking.md#seldom-code)).  The kernal's is `OS3.SYS`.  The build writes its debug info beside it (`OS3.SYS.debug`). |
| `Module`, with `Entry` and `Limit` | A relocatable driver the kernal can load anywhere in a bank. |
| `Coprocessor`, with `Entry` and `Limit` | A program for one of a Coprocessor Board's processors, which a host program loads into it: linked at the coprocessor's own addresses, `Limit` its 1MB (`0x100000`), and `Entry` HCP65/Coprocessor's `CoprocStart`.  Every unit is compiled with `__HCP65_COPROCESSOR__`, and Libc65 without its kernal calls: a program that calls the kernal ([`printf`]) fails to link, naming the Libc65 unit whose kernal call nothing defines.  A program built with `MathTables` lists HCP65/Coprocessor's `CoprocMathTables.asm`, and must end below the tables.  [Coprocessor Programs](../hcp65/coprocessors.md) is how to write one. |

`Limit` is where everything the linker places must end: nothing is placed at or above it.  Numbers are decimal or `0x`
hexadecimal.  A program the kernal loads can go up to `0xFB0000`, where a process sees the maths tables; the kernal's
programs keep `0x200000` as a check that they haven't grown by accident, and only those that need more (DRGView, and the
BaseLib and StandardLib test programs) are given `0xFB0000` ([Memory Management](../hcp65/memory.md#a-processs-memory)).

A program that starts threads (the kernal's [`KernalStartThread`]) asks for them by defining `__HCP65_THREADS__` in
its own project's preprocessor definitions.  The build gives the define to every unit, the libraries' it links as
well as the program's own, so Libc65 builds in its locks and its per-thread state ([Libc65](libc65.md#threads)),
which programs without threads leave out.  The build cache keys on a unit's defines, so a library is compiled once
each way.  A define in a library's own project stays that library's.

The solution says which configurations there are and what each builds: its solution configurations, a row for
each project.  The runtime, Libc65, is a project the solution lists and builds in its HCP65 configurations and in
no other; a build takes the system headers and the runtime from it, and says so if a solution's HCP65
configuration builds none.

How a program is debugged is its [run configuration](../ide/building.md#run-configurations)'s: the files loaded
into the emulator first (the boot loader's ROM), and a card file that says which SD card image each program is
copied onto and where, and which programs' line tables the debugger reads without loading them (the kernal,
`OS.SYS`, which the boot loader loads from the card).

A `<solution>.hcp65build` file beside a solution isn't read: a build of a solution that has one says so.

[Linker and Outputs](linker.md) describes the four kinds of file.  Beside the program the build writes its debug info,
`<program>.debug` (which source line each address is for, the frames and the variables), and the linker's map,
`<program>.map` (where each function's code is): the IDE's debugger and its Profile command read them.

### Program's profile

A W65C816 build of a solution is guided by a measured profile when there is one: the file
`<project>.<configuration>.profile` beside the startup project, the configuration's name with a `-` for its `|`
(`HCP65ModPlay.Release-HCP65C816.profile` beside `HCP65ModPlay.vcxproj`).  The IDE's Profile command runs the
program in the emulator and adds what it measured to that file, so the next build of that configuration uses it:
calls that ran often are inlined first, byte divisions that ran often read a table, and frames are aligned where
it saves cycles ([Profile-guided optimisation](optimiser.md#profile-guided-optimisation)).  A function whose code
has changed since it was measured is built as without a profile, until it is measured again.

A build given its profile says so, `Profile: HCP65ModPlay.Release-HCP65C816.profile`; one that can't read it fails.
`-no-profile`, or `UseProfile` `false` in the program's project, builds without it.  A 65C64 build is the same with a
profile or without.  The file is the [profile file](reference/listings.md#profile-file) the libraries'
[65 test suites](testing.md#test-suites) write, and can be kept with the project's sources.

## A plain command line

```text
hcp65build -program <name> [-dir <dir>] [-D <define>]... <source>... [-lib <name> ...]... [options]
```

Each `-program` or `-lib` starts a project, and the sources after it are its units.  A library's
units are linked only when something uses them.  Sources can be `.cpp` or `.asm`.

| Option | Meaning |
|---|---|
| `-program <name>`, `-lib <name>` | Start a project.  Its sources follow. |
| `-dir <dir>` | The project's directory.  Its sources are relative to it (default: the current directory). |
| `-D <name>[=<value>]` | A define for the project's units. |
| <code>-own &lt;option&gt;=true&#124;false</code> | One of the project's own compile options (`Debug`, `Unoptimised`, `WarnMissingOverride`, `WarnStringToPointer`, `WarnNarrowing`, `MultiWordCasts`, `CConversions`), whatever the program's is. |
| `-I <dir>`, `-I+ <dir>` | An include directory; `-I+` lists all the headers in its sub directories when the build starts.  Before the first `-program` or `-lib` it's every unit's; after, that project's. |
| <code>-target W65C816&#124;65C64</code> | The processor (default `W65C816`). |
| `-nofloats` | Floating point is an error. |
| `-no-mathtables` | Build without the maths tables. |
| `-prefer-size` | Prefer smaller code to faster. |
| `-no-override-warning` | No warning for an override not declared `override`. |
| `-exceptions` | C++ exceptions: `throw`, `try` and `catch` are compiled (see [Exceptions](language.md#exceptions)). |
| `-keep-unused-objects` | Link a global that is made or destroyed by code though nothing uses it. |
| `-warn-string-to-pointer` | Warn when a string literal becomes a `char*`. |
| `-warn-narrowing` | Warn when a value becomes a narrower integer without a cast. |
| `-multi-word-casts` | Accept `unsigned int(3)`, a cast whose type is more than one word. |
| `-c-conversions` | The sources are C: a `void*` and a number convert as C has them. |
| `-stub-missing` | As `StubMissing="true"`: a missing function stops the program instead of failing the build. |
| `-debug` | As `Debug="true"`: built for the debugger. |
| `-unoptimised <project>` | As `Unoptimised`: the project isn't optimised.  Give it again for each project. |
| `-exe <file> -entry <symbol> [-limit <n>] [-symbol <name>=<n>]...` | Link an executable. |
| `-image <file> -size <n> [-fill <n>] [-limit <n>] [-load <n>] [-text <n>] -region <start>,<end>,<offset>...` | Link an image (`-text`: where its code starts, if not `$10000`). |
| `-hex <file>` | Write the image as Intel hex too. |
| `-late <file>,<start>,<end> -late-entry <symbol>...` | The image's late code. |
| `-seldom <file> -seldom-entry <symbol>... [-seldom-forbidden <symbol>...]` | The image's seldom code. |
| `-module <file> -entry <symbol> [-limit <n>]` | Link a module (a driver). |
| `-coprocessor <file> -entry <symbol> [-limit <n>]` | Link a coprocessor program. |
| `-profile <file>` | Build the W65C816 code with this [profile](#programs-profile).  `-show-plain` writes it when the solution's build would use one. |
| `-o <dir>`, `-listings <dir>` | Where the program and the listings go (default: `Output/<platform>/Plain` and `Listing/<platform>/Plain`, the platform `HCP65C816` or `HCP65C64`).  A build that links nothing deletes the listings' directory first, with everything in it, so give it one of its own. |

Options for both ways of building:

| Option | Meaning |
|---|---|
| `-libc65 <directory>` | Libc65.  Default: the first `HCP65/Libraries/Libc65` found going up from the tool or the file. |
| `-quiet` | Leave out the progress lines. |
| `-layouts <file>` | Write each class as the build lays it out to the file (see [Class layouts](#class-layouts)). |
| `@<file>` | Read arguments from a file, one a line.  Lines starting with `#` are comments, and a file can name other `@` files. |
| `-help` | List the options. |

Numbers are decimal, `0x` or `$` hexadecimal.  The exit code is 0 when the build succeeded, 1
when it failed and 2 for a bad command line or file.

### Class layouts

`-layouts <file>` writes a line for each class the build's sources lay out: its name, where it's
defined, its size, its alignment, the most `alignas` asks of it, then where each base, the vtable
pointer and each field is.  A bit-field has its first bit after a dot.

```text
hcp65build -program Shapes Shapes.cpp -layouts Shapes.txt
```

```text
SInner Shapes.cpp(1) size 6 align 2 alignas 0 c@0 l@2
SOuter Shapes.cpp(2) size 16 align 2 alignas 0 base SInner@0 d@6 s@14
```

The lines are in order and each class is there once, so two files compare with any diff tool:
the same sources built for the 65C64 (`SInner` is 8 bytes there, with `l` at 4), or before and
after a class or the compiler changed.  A class no code needs whole isn't laid out and isn't
listed.  A build with no classes writes no file, and one of several solutions writes the last
solution's.

### An example

A program the HCP65 kernal runs needs HCP65/User's start up, `UserStart.asm`, and its kernal call
stubs, `UserCalls.asm`.  Libc65's units include BaseLib's headers, so `CommonLibraries/Libraries` must
be an include directory.  From a directory beside `HCP65` and `CommonLibraries`, with `Three.cpp` a
`main` that returns 3:

```text
hcp65build -program Three -I+ CommonLibraries/Libraries -I+ HCP65/User \
           Three.cpp HCP65/User/UserStart.asm HCP65/User/UserCalls.asm \
           -exe three.exe -entry UserStart -limit 0x200000 -symbol UserHeapSize=0x20000
```

A program that prints needs more.  Libc65's heap is BaseLib's bank allocator, so BaseLib is linked
as a library, and Libc65's floating point calls HCP65/User's maths routines, `UserMathTables.asm`.  A
library's units are listed one a line in a file named with `@`, here every `.cpp` file of BaseLib's:

```text
(cd CommonLibraries/Libraries/BaseLib && ls *.cpp) > BaseLib.units
hcp65build -program Hello -I+ CommonLibraries/Libraries -I+ HCP65/User \
           Hello.cpp HCP65/User/UserStart.asm HCP65/User/UserCalls.asm \
           HCP65/User/UserMathTables.asm \
           -lib BaseLib -dir CommonLibraries/Libraries/BaseLib @BaseLib.units \
           -exe hello.exe -entry UserStart -limit 0x200000 -symbol UserHeapSize=0x20000
```

with `Hello.cpp` a `printf("Hello\n")` in `main`, writes

```text
Hello: Plain|HCP65C816
BaseLib: Plain|HCP65C816
Hello.cpp (1/441)
AbstractFile.cpp (2/441)
...
Wrote 56958 bytes to Output/HCP65C816/Plain/hello.exe.
Wrote its debug info to Output/HCP65C816/Plain/hello.exe.debug.
Plain|HCP65C816 build succeeded.
```

A line for each unit as it is compiled, Libc65's and BaseLib's among them; only the units something
uses are linked.

For the 65C64 the start up is Libc65's `Start65C64.asm`, there is no kernal (so no HCP65/User), and the program is an
image loaded at `$10000`, which the [X65C64 Emulator](../ide/debugging.md#debugging-a-65c64-program) runs, printing
what the program prints:

```text
hcp65build -target 65C64 -program Hello -I+ CommonLibraries/Libraries \
           HCP65/Libraries/Libc65/Start65C64.asm Hello.cpp \
           -lib BaseLib -dir CommonLibraries/Libraries/BaseLib @BaseLib.units \
           -image hello.bin -size 0x100000 -load 0x10000 -region 0x10000,0x110000,0x0
X65C64Emulator Output/HCP65C64/Plain/hello.bin
```

Without BaseLib the link fails, naming what is missing:
`_CBankMallocator__Malloc.ax is used by stdlib.cpp but no unit defines it` on the W65C816.  The easiest way to get a
working command line for a real program is to let `-show-plain` write it from a solution, with a `.units` file for each
project.

Sources can be relative to the project's `-dir` or full paths.  An include directory given with
`-I` finds headers in its sub directories by their path (`#include "BaseLib/Chars.h"`), as a C++
compiler's does; `-I+` lists every header below it when the build starts.  An executable's,
module's or coprocessor program's entry is always kept, even when nothing in the program calls it.

Without `-exe`, `-image`, `-module` or `-coprocessor` the units are compiled but not linked, which is a quick way
to see what the compiler writes for a file:

```text
hcp65build -program Sum Sum.cpp -target 65C64 -listings Listing
```

writes `Listing/Sum/Sum.lst`.  [Listings, Profiling and Testing](testing.md#listings) shows one.

## From C++

`hcp65build` and the IDE drive [`CCPP65Builder`], which any program can use: the test suites do.

```cpp
CCPP65Builder		cBuilder;
CCPPTargetW65C816	cTarget;						//It has no state: one may be shared by every build.

cBuilder.Init();
cBuilder.SetTarget(&cTarget);					//Before anything is added: there is no default.
cBuilder.AddIncludeDirectory(szLibc65, false, true);
cBuilder.AddIncludeDirectory(szCommonLibraries, true, false);
cBuilder.AddUnit("Hello", szDirectory, "Hello.cpp");
cBuilder.AddLibc65(szLibc65);					//Libc65 and the runtime, linked as libraries.
cBuilder.SetRemoveUnused(true);
//...
cBuilder.Kill();
```

| Method | Does |
|---|---|
| `SetTarget` | The processor, a [`CCPPTarget`] the caller makes ([`CCPPTargetW65C816`] or [`CCPPTarget65C64`]); there is none until it is set, and until then nothing is added or built.  It picks the predefined macros, the back end, the assembler and the linker's bank size. |
| `GetOptions` | The [`CCPPCompileOptions`]: speed or size, the optimiser, inlining, register arguments, the assembly units. |
| `AddUnit`, `AddVisualStudioProject`, `AddProjectSources` | The units to compile.  `.asm` units are assembled. |
| `AddLibc65`, `AddRuntime`, `AddMathTables` | Libc65's units, the W65C816 runtime, and the maths tables, as libraries. |
| `SetNoFloats`, `SetMathTables`, `SetLimit`, `SetStubMissing` | As the options above. |
| `SetRemoveUnused` | Whether what nothing uses is left out of the program: it is, unless this is given `false`. |
| `SetCoprocessor`, `SetThreads` | A coprocessor's program, or one with threads: every unit, a library's too, gets `__HCP65_COPROCESSOR__` or `__HCP65_THREADS__`.  Called before anything is added. |
| `SetUnitsDirectory` | The folder that keeps the units' objects from one build to the next, and a text that says what the build is made with: what was made with another is not used. |
| `SetListingDirectory`, `SetLineTable` | Listings, and the line table a debugger reads. |
| `SetLayoutsFile` | The file each class's layout is written to (see [Class layouts](#class-layouts)). |
| `SetJobs`, `SetHeaderCache`, `SetLazyHeaders` | Compile units on several threads; share preprocessed headers between units; parse only the header code a unit uses. |
| `SetFrameProfile` | A measured profile for the W65C816's aligned frames (see [Calling Conventions](reference/calling.md#aligned-frames)). |
| `GetStatistics` | What the compile counted and timed. |
