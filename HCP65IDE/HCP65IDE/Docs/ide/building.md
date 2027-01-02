# Building and Running

## Toolbar

The two combo boxes at the left of the toolbar choose the **build configuration**, as Visual Studio's do: one the
configuration (`Debug`, `Release`), the other the platform (`HCP65C816`, `Win32`).  Build builds that pair, and the
code model parses the files as its solution configuration builds them.  A pair the solutions don't have keeps the
box just changed and takes the first configuration with it.  Each box's last item, Edit Build Configurations...,
edits the build configurations.

Beside them are IntelliJ IDEA's Run (the green triangle: Start Without Debugging, Ctrl+F5), Debug (a grey bug: Start
Debugging, F5) and Profile (a grey stopwatch: [Profile](profiling.md)), the last two with a small green triangle in
their corner.  What they run is the **run configuration**
that builds the chosen pair: the first in the workspace's list that does, or, if none does, a default one named
after the pair (`Debug|Win32`), made when the pair is chosen.

![The toolbar's configuration box opened: Debug, Release and Edit Build Configurations...; beside it the platform box, HCP65C816, and the Run, Debug and Profile buttons](images/build-run-configuration.png)

## Build configurations

A build configuration is one way a solution is built.  It has a name, a **toolchain**, and the Visual Studio
solution configuration ("Release|MSVC-x86") whose projects' files, include directories and defines it builds
with.  Its name is its configuration and platform either side of a `|`, as Visual Studio names them:
`Release|HCP65C816`.  A configuration's files are in folders named for it: `Output\HCP65C816\Release\`.

Each toolchain has a platform of its own: `HCP65C816` and `HCP65C64` for the HCP65 compiler, and `GCC-x64` for
GCC.  The HCP65 compiler's W65C816 toolchain has a second, `SFT65C816`, for a program on the SFT board, a
single-board W65C816 computer (SFT65's `SFTBoard/SFTBoard.props` is its ROM's layout).  A platform says the
machine as well as the processor: each unit an HCP65 or SFT board configuration builds is compiled with the machine's
define, `__HCP65__=1` for `HCP65C816` and `HCP65C64`, `__SFT65__=1` for `SFT65C816`, and is indexed with it.  An
MSVC configuration's platform is one of the solution's own, and a solution names its platforms as it likes.  The
Codaphela solutions call Visual Studio's platforms `MSVC-x86` and `MSVC-x64`, and each builds its projects' `Win32`
or `x64` configurations, which keep those names.  A solution that calls them `Win32` and `x64`, as Visual Studio does
itself, is read the same.

A configuration named with a platform's old name is still read, and taken as the name it has now, in a workspace
file and in `hcp65build -config`.  The old names are `Release|W65C816`, `Release|65C64` and `Release|GCC`, and
`Release|Win32` or `Release|x64` where the solution now says `Release|MSVC-x86` or `Release|MSVC-x64`.

| Toolchain | What builds it |
|---|---|
| W65C816 | The [HCP65 C++ compiler](../compiler/index.md), for the HCP65's own processor. |
| 65C64 | The HCP65 C++ compiler, for the [65C64](../65c64/index.md). |
| MSVC | MSBuild, as Visual Studio builds the solution configuration (Windows only; the newest Visual Studio's MSBuild, found with vswhere, or the one on the path). |
| GCC | `g++` and `ar` from the path, on Linux: each project compiled into `Output\GCC-x64\<configuration>\Objects\<project>\`, each static library archived (`lib<project>.a`), each application linked with all of the solution's libraries into `Output\GCC-x64\<configuration>\<project>`. |

A project can have a configuration of its own for a toolchain: a group for the toolchain's platform
(`Release|GCC-x64`), in the project or in a property sheet it imports, which Visual Studio never sees.  A GCC or
HCP65 build uses it when the project has it, whichever solution configuration the build configuration names:

- GCC is given the configuration's defines, then its `ClCompile` `AdditionalOptions` as `g++`'s own arguments; the
  link is given its `Link` `AdditionalOptions` and its `AdditionalDependencies`, a bare name as `-l<name>` (`X11` is
  `-lX11`).
  The configuration's type (library or application) and include directories are those of the project's x64
  configuration of the same name.
- A project without one is built as its x64 configuration, with that one's include directories and defines and no
  options, and the build says which projects those are.  The Codaphela projects get theirs from a property sheet
  (`CommonLibraries/Common.props`), which CommonLibraries' CMake builds read too.

The HCP65 compiler and GCC compile a project's source files except those excluded from the solution configuration
built (Visual Studio's Excluded From Build, on the file or on every file of a project), as MSBuild does.

A solution can list a toolchain's configurations itself: a solution configuration whose platform is a toolchain's
(`Release|GCC-x64`) is that toolchain's build configuration, and its rows say which projects it builds, as they do
for Visual Studio's.  A solution that lists none is given each toolchain's for each of its configuration
names.

How an HCP65 configuration compiles and links is in the projects (their `HCP65Compile` and `HCP65Link` groups).
That, and the command line tool `hcp65build` that builds the same way outside the IDE, are on
[Building Programs](../compiler/building.md).

### Edit Build Configurations

Build, Edit Build Configurations... shows the startup solution's build configurations on the left, which are
its solution configurations, and the one selected on the right.  What it edits is in the solution, its projects
and the property sheets they import, each file changed only in the lines meant, so Visual Studio and git see an
ordinary edit.

![Edit Build Configurations: the solution's four configurations on the left, Debug|HCP65C816 selected, and its toolchain, project and options on the right, each with where its value is from](images/build-configurations.png)

Above the options are the configuration's name, its toolchain and the project whose own code's options show.
A name can't have `#!text & < > " '` in it, as a project file can't hold them (a `'` would end the string of
every condition naming it), nor `|` or `=`, nor start with `~`; OK says why.
The options are its toolchain's: the HCP65 compiler's for an HCP65 configuration, g++'s for a GCC one, and
MSVC's for any other.  They are in two parts:

- **The whole program**: the startup project's options, which everything linked into the program is compiled
  with, and what the program is linked into.
- **The project's own code**: the options of the project chosen in the Project drop-down.

An HCP65 configuration's:

| Option | Meaning |
|---|---|
| No floating point | Floating point is an error (a kernal has none). |
| Maths tables in memory | Ticked to begin with.  Unticked builds it to run without the maths tables in memory (the kernal, its drivers and the operating system, which loads them). |
| Prefer size to speed | The compiler picks smaller code where it has the choice (a ROM's kernal). |
| C++ exceptions | The program is compiled with `throw`, `try` and `catch`, which are errors without it. |
| Keep unused globals that are made or destroyed | A global nothing refers to is linked, made and destroyed; without it, it is left out with its constructor and destructor. |
| A missing function stops the program, not the build | A function used but defined by no unit is a warning, and the program stops if it gets there; without it, it is an error in the Build tab, naming it. |
| Built with the profile beside the project | Ticked to begin with: a W65C816 build reads the program's [profile](profiling.md), the file beside the startup project, when there is one.  Unticked builds without it. |
| Executable, Module, Coprocessor program, Image | The file the program is linked into: one of the four. |
| Entry, Limit | An executable's, a module's or a coprocessor program's entry, and the address the program must end before. |
| Executable's symbols | `Name=Value`, separated by semicolons. |
| Image's size, fill, load address, text address, regions | An image's; its regions are `Start-End@Offset`, separated by semicolons. |
| Image's Intel hex file; late code file, region and entries; seldom code file and entries; Roots seldom code is forbidden to | An image's other files: the same image as Intel hex, and the late and seldom code it loads itself (the kernal's `OS2.SYS` and `OS3.SYS`), as [Building Programs](../compiler/building.md#projects-hcp65-settings) says. |
| Built for the debugger | Every variable is kept where the [debugger](debugging.md) reads it, nothing is inlined and every function has a frame of its own, the rest still optimised. |
| Compiled without the optimiser | The project is built for the debugger without the optimiser at all, so stepping follows every line. |
| Warn about overrides not declared override | Ticked to begin with: a function that overrides a base class's virtual function without `override` (or `final`) is a warning in the Build tab. |
| Warn when a string literal becomes a char* | Each string literal given to a `char*` is a warning in the Build tab. |
| Warn when a value becomes a narrower integer | Each value that isn't a constant converted to a narrower integer without a cast, a `long` given to an `int`, is a warning in the Build tab. |
| Accept casts like unsigned int(3) | A cast written as a type of more than one word followed by brackets is accepted, as the Microsoft compiler accepts it; without it, it is an error. |
| C sources: void* and numbers convert as in C | For a project written in C: a `void*` becomes any object's pointer and a number an enum's value with no cast. |
| Defines, Additional include directories, Include directories | The project's defines, and its include directories as the compiler's setting and as the project's `IncludePath`, separated by semicolons.  They add up, as g++'s do (below). |

A GCC configuration's:

| Option | Meaning |
|---|---|
| Libraries linked | What the program is linked with besides the solution's libraries, separated by semicolons: a plain name is `-l<name>` (`X11` is `-lX11`). |
| Linker options | g++'s options when it links, separated by spaces. |
| Defines | The project's defines, separated by semicolons. |
| Additional include directories, Include directories | The project's include directories, separated by semicolons: the compiler's setting, and the project's `IncludePath`. |
| Compiler options | g++'s options when it compiles the project, separated by spaces. |

These add up.  Each place that says an option (the project, or a property sheet it imports) has a line of its own,
and a line that names the setting itself (`%(AdditionalOptions) -g`) adds to what the less particular places say, so
the option is all of them: the line under the field, **In all**, says what they come to.  The field shows one
place's line, and the drop-down beside it chooses which place, without moving anything.  It starts on the project's
own line, so what is typed is the project's: a sheet's line, which every project that imports the sheet shares, is
changed only by choosing the sheet first.  A line typed for the project is written so that it adds (its options
after the sheet's, where one of them can undo one of the sheet's); emptying a field takes that place's line away.  A
sheet has a line for the platform and may have one for the configuration too: each is its own place in the
drop-down, and changing either changes it for every project that imports the sheet.

An HCP65 or a GCC configuration is read beside one of Visual Studio's (Release|HCP65C816 beside Release|Win32),
and its include directories are that one's.  So those rows show that configuration's lines, and their drop-down
says so: "This project, every Win32 (HCP65C816 reads it)".

An MSVC configuration's are the settings of Visual Studio's own property pages, some three hundred and forty of
them, under the names and with the values Visual Studio gives them.  Most have values to choose from; **(not
set)** is one of them, and choosing it takes the setting's line away where its value was from.  The lists (the
defines, the include and library directories, the libraries, the warnings turned off) and the other options add
up as g++'s do.

The page is in sections, which are the property pages' own, each under a heading that opens it and folds it away
again.  They start folded, and a heading says how many of its settings are set ("C/C++: Optimization
(3 set)"), so what a project sets can be found without opening every one.

| Sections | What they have |
|---|---|
| Linker: General, Input, Manifest File, Debugging, System, Optimization, Embedded IDL, Windows Metadata, Advanced, Command Line | The program's linking. |
| Project, Project: Advanced, Directories | The project's properties, which are no tool's: its configuration type, toolset and character set, its target name and output directories, and its include, library and executable directories. |
| C/C++: General, Optimization, Preprocessor, Code Generation, Language, Precompiled Headers, Output Files, Browse Information, External Includes, Advanced, Command Line | The compiler. |
| Librarian | A static library's. |
| Resources; MIDL; Manifest Tool; Browse Information; XML Document Generator | The other tools. |
| Build Events, Custom Build Step | The commands run before the build, before linking and after it, and the project's own step. |

A property of the project is written as a property, not in a tool's group.  One that is a configuration's own
(its type, its toolset, its character set) is kept in that configuration's group, so it can be said for one
configuration only; the directories add up, a line naming itself as `$(IncludePath)`.

A setting the dialog doesn't show is left as it is in the files.  The few it doesn't show are the project's
globals (its Windows SDK version), which aren't a configuration's, and what is kept on each reference to another
project.

Beside each option is a drop-down that says where its value comes from:

| Comes from | Meaning |
|---|---|
| This project, Release only | A line of the project's own for the one configuration. |
| This project, every HCP65C816 | A line of the project's own for the platform: Debug's too. |
| Shared.props, 14 projects | A property sheet the project imports, with how many of the solution's projects share it. |
| The program's (Kernal) | Nothing of the project's says it: its own code is compiled as the startup project's is. |
| Default | Nothing says it. |

Changing an option's value writes it where the drop-down says, so a sheet's value changes for every project that
takes it.  The program's and the default are no line to change: the value then becomes the project's own, for the
platform.  Choosing another place moves the value: one of the project's own makes it the project's, and choosing
the sheet, the program or the default again takes the project's lines away.  A sheet that doesn't say an option
isn't offered for it: add it to the sheet's file.

**Add** copies the configuration selected under a new name, on the same toolchain; **Remove** takes one away; and
editing the name renames it.  All three change only the solution's rows: a new configuration builds each project as
the one it copies does, and the projects keep the configurations they have.  A project is given a configuration of
its own, a copy of the one it was built as, when one of its options is first made to differ for the new one alone;
the note under the options says so before OK does it, and the status line after.

**Clean Up** saves as OK does and then lists the projects' configurations that no open solution builds, which
Remove and renaming leave behind, each a box to tick, and removes those ticked.  None is ticked to begin with: a
solution that isn't open may build one.

It works on a copy, so Cancel changes nothing, and OK isn't allowed while a name is empty, used twice or has a `|`
in it, or the linking couldn't be read by a build (two files named to link, a number that isn't one).  How a
program is debugged (its card, what is loaded with it) is a [run configuration's](#run-configurations).

## Building

Build, Build (Ctrl+F9) builds every solution of the workspace in the chosen build configuration, in
order, a solution whose program another loads (a kernal) first.  The IDE goes on working while it builds.
It builds the files as they are on disk, so save first (Ctrl+Shift+S saves them all).

**Build > Cancel** (Ctrl+Pause, as in Visual Studio) stops the build, and the Build tab ends `build cancelled.`  An
HCP65 build stops at once: the units being compiled finish, no more are started and nothing is linked, so no
program is written.  An MSVC or GCC build is asked to stop as Ctrl+C in a terminal asks it, with every program it
started: MSBuild cancels its build, and make and the compilers delete what they were half way through writing.
What hasn't stopped three seconds later is stopped outright.  Cancel stops Analyse Solution too ([Analysing a
Solution](analysis.md#while-it-runs)).

A GCC build leaves what is up to date.  A source is compiled again only if it, a header it includes or the command
line it is compiled with has changed since its object was made; a library is archived and a program linked only if
something they are made from was.  The Build tab says how much was left (`Up to date: 41 of 43.`).  Build, **Rebuild
All** builds everything whatever is there.  An MSVC build is MSBuild's, which keeps its own account of what is up to
date and is told to rebuild; an HCP65 build leaves the units that haven't changed
([Building Programs](../compiler/building.md)).

Every toolchain compiles several files at once.  A GCC build compiles as many as the machine has hardware threads,
then archives the libraries and then links the programs one at a time; a Makefile project's command runs on its own, in
the project's turn.  A file's name and its messages are added to the Build tab together when it has compiled, so the
files are in the order they finished.  When one doesn't compile, those already being compiled finish and say what is
wrong with them, and no more are started.  MSBuild is run with `/m`, which builds projects side by side, and a project
whose Multi-processor Compilation is on (`/MP`) compiles its files side by side too.

### Build tab

The Build tab under the editor shows what the build writes, kept scrolled to its end, over a bar showing
how far it has got: blue while it runs, green when it has succeeded, red when it hasn't.  With more than
one solution, a line says which is being built.

Next and Previous Occurrence (Ctrl+Alt+Down and Up) step through the build's errors and warnings,
opening each in the editor.  Enter, a double click or F4 on a message's line opens it too.

![The Build tab after a build that failed: the compiler's error on Debugging.cpp's line 41 in red among the files it compiled, and the bar red](images/build-error.png)

Right-clicking in the tab gives Copy, Copy All (the whole output, whatever is selected), Select All, Jump
to Source (what F4 does) and Clear All, which empties the tab.  The Indexing tab has the same menu.

### Indexing tab

The Indexing tab beside it follows the code model's index as it is built: a bar (blue while it runs,
then green, or red if some files had problems), the files it couldn't find for an `#include`, each once,
and how long it took.  [Settings' Indexing page](settings.md#indexing) says how many threads it is built on.

![The Indexing tab: 12 files indexed for Debug|HCP65C816, and the bar green](images/build-indexing.png)

### Listings in the editor

An HCP65 build writes a listing of the code each line compiled to.  After a build the editor shows a
mark in the gutter beside each line that has code; click it to show that code under the line, titled
with its listing and function ("Main.lst - _main").  A line whose code is in several places (a `for`'s
parts) shows each, with `...` between them.  Click again to hide it.  See [Listings, Profiling and
Testing](../compiler/testing.md#listings).

![The code main's call of Sum compiled to, shown under its line, titled Debugging.lst - _main](images/build-listing.png)

## Run configurations

Edit Configurations... (in the Debug menu)
shows the run configurations on the left, Add and Remove under them, and the one selected in a form:

| Field | Meaning |
|---|---|
| Name | Its name in the list. |
| Build configuration | The build configuration it builds and debugs ("Release&#124;HCP65C816"). |
| Tool | The program Start runs.  Empty for the default (below). |
| Working directory | The folder it runs in. |
| Arguments | Given to the tool, split at spaces. |
| Load first, At | For an HCP65 program: a file the debugger loads into the emulator first, and the address it goes at (the boot loader's ROM at `0x0`). |
| Card | For an HCP65 program: the card it runs on, chosen by name from the card files found in the solutions' folders, the three folders above each, and a `Cards` folder of any of those.  What the card file says is shown under it: its image, then each program's path on the card and the file that goes there. |
| Stored in | Where the run configuration is kept: your workspace (private) or beside one of the solutions (shared). |

![Edit Configurations: the run configurations Debugging Debug and Debugging Release, and the first's build configuration, the boot loader loaded first, its card and what is on it, and where it is kept](images/run-configurations.png)

**Open Card File** closes the dialog and opens the selected run configuration's card file, where its programs
are edited.

Paths may be relative to where the run configuration is kept: the workspace's file for a private one, its
solution's folder for a shared one.

Without a tool, one that builds with the HCP65 compiler starts its platform's emulator (the HCP65 Emulator, the SFT
Emulator or the X65C64 Emulator).  One that builds with GCC or MSVC starts the program it built of the startup
solution's startup project, in the project's folder.  An MSVC program is where the project's properties say (its
output directory, target name and extension, or the linker's output file), or where Visual Studio puts one that says
nothing.

The dialog works on copies, so Cancel changes nothing.  OK isn't allowed while a name is empty or used twice, and
neither OK nor another row is while the address of the file loaded first isn't a number.

### Private and shared

A private run configuration is kept in the [workspace file](solutions.md#workspaces-several-solutions-at-once),
which is yours alone (Stored in: My workspace (private)).  A shared one is a file of its own, `<Name>.hcp65run` in
the `.run` folder beside a solution, committed with the solution so everyone has it, as IntelliJ IDEA's "Store as
project file" does.  It is read with its solution, and its paths are relative to the solution's folder.

A shared run configuration says how its solution's program is debugged, so the toolbar's boxes choosing its pair
also make its solution the startup solution, and making a solution the startup solution chooses its run
configuration for the configuration being built (Debug stays Debug).  A private one belongs to no solution and
leaves the startup solution as it is.  If a private one has the name of a shared one, the private one is renamed
(`ModPlay (private)`).  A private one that is nothing but a build configuration's name, as each build configuration
is given when there are no others, is removed once a shared one builds that configuration, or once no open solution
has that configuration (its platforms changed outside the IDE).

### Debugging an HCP65 program

A run configuration for an HCP65 program also says how it is debugged.  This is
`HCP65/ModPlay/.run/ModPlay Debug.hcp65run`:

```xml
<RunConfiguration Name="ModPlay Debug" Configuration="Debug|HCP65C816" Arguments="--machine Machines/Sound.xml" Card="..\Cards\BootCard.hcp65card">
	<Load File="..\Boot\Output\HCP65C816\Release\Boot.rom" Address="0x0"/>
</RunConfiguration>
```

| | Meaning |
|---|---|
| `Arguments` | The emulator's: here the machine with the Sound Board, which ModPlay plays through. |
| `Card` | The card it runs on: a card file (below). |
| `<Load File Address/>` | A file the debugger loads into the emulator first: the boot loader's ROM. |
| `BreakpointSpace` | The emulator's address space the breakpoints go in (`Kernel` or `User`).  Left out, it is worked out: `User` for an executable, `Kernel` for a module or an image. |

The dialog edits the card and one file loaded first.  A run configuration with more than one `<Load>` shows the
first and keeps them all, and `BreakpointSpace` isn't in the dialog: both are written in the file.  Moving a run
configuration with Stored in writes its paths again for where it now is, so they name the same files.

A **card file** (`BootCard.hcp65card`) says what is on one SD card image, once, for every run configuration that
debugs on it.  This is `HCP65/Cards/VIACard.hcp65card`:

```xml
<Card Image="..\HCP65-Emulator\TestHCP65Lib\TestHCP65Lib\Output\VIACard.img">
	<Program File="..\Drivers\VIABoard\Output\$(Platform)\$(Configuration)\VIA.DRV" Path="\OS\Drivers\VIA.DRV"/>
	<Program File="..\Kernal\Output\HCP65C816\Release\OS.SYS" Path="\OS\OS.SYS" Lines="Kernel"/>
	<Program File="..\Kernal\Output\HCP65C816\Release\OS2.SYS" Path="\OS\OS2.SYS"/>
	<Program File="..\Kernal\Output\HCP65C816\Release\OS3.SYS" Path="\OS\OS3.SYS" Lines="Kernel"/>
	<Program File="..\VIATest\Output\$(Platform)\$(Configuration)\viatest.exe" Path="\viatest.exe"/>
</Card>
```

Each `<Program>` is a file a build makes and its path on the card's FAT volume; paths are relative to the card
file.  `$(Configuration)` and `$(Platform)` are those of the build configuration being debugged, so one line
serves Debug and Release.  When debugging starts, each solution of the workspace whose program the card lists is
built, its program is written to the card at its path, and its line table is read as the kernal starts or loads
it.  An image's late and seldom code files (the kernal's `OS2.SYS` and `OS3.SYS`) are written to the card beside
it.

`Lines` names a breakpoint space, and is for a program whose solution the workspace hasn't.  On a program that runs
where it is linked, as the kernal does, its line table is read from the file as it is, its breakpoints go in that
breakpoint space, and the Build tab says if the card's copy isn't the one built.  On a module, such as the kernal's
seldom code `OS3.SYS`, it says the kernal loads the module from its path, and the module's line table is moved to
where the kernal put it.

### Running a test suite on the HCP65

A program that needs files of its own on the card, as a test suite does, has a card that starts each run as a copy
of another and has host folders and files copied onto it.  CommonLibraries' TestBaseLib built for the HCP65 is
HCP65's `HCP65/Tests/TestBaseLibHCP65`, a project of TestBaseLib's files where they are; its card,
`HCP65/Tests/TestBaseLibHCP65/TestBaseLibHCP65.hcp65card`, shortened:

```xml
<Card Image="TestBaseLibHCP65\Output\HCP65Card.img" Base="..\..\HCP65-Emulator\TestHCP65Lib\TestHCP65Lib\Output\SDCard.img">
	<Program File="Output\$(Platform)\$(Configuration)\TESTBASE.EXE" Path="\TESTBASE\TESTBASE.EXE"/>
	<Folder Source="..\..\..\CommonLibraries\Tests\TestBaseLib\TestBaseLib\Input" Path="\TESTBASE\Input"/>
	<File Source="..\..\..\CommonLibraries\Tests\TestBaseLib\TestBaseLib\First.xml" Path="\TESTBASE\First.xml"/>
</Card>
```

| | Meaning |
|---|---|
| `Base` | An image the card's `Image` is made a copy of before each run, so a run starts from the same card: here the system card TestHCP65Lib makes, with the kernal, `INIT.EXE`, the drivers and the maths tables.  Left out, the card keeps what runs before wrote to it. |
| `<Folder Source Path/>` | A folder on this computer copied onto the card at `Path`, with everything in it, in the order this computer lists it. |
| `<File Source Path/>` | One file copied onto the card at `Path`. |

Its run configuration, `HCP65/Tests/TestBaseLibHCP65/.run/TestBaseLib HCP65.hcp65run`, says what
`\OS\STARTUP.TXT` is for the run and where the card is kept afterwards:

```xml
<RunConfiguration Name="TestBaseLib HCP65" Configuration="Release|HCP65C816" Arguments="--machine Machines/Large.xml --fast" Card="TestBaseLibHCP65.hcp65card" KeepCard="TestBaseLibHCP65\Output\HCP65Kept.img">
	<Load File="..\..\Boot\Output\HCP65C816\Release\Boot.rom" Address="0x0"/>
	<StartUp Line="\OS\INIT.EXE"/>
	<StartUp Line="console uart"/>
	<StartUp Line="run \TESTBASE\TESTBASE.EXE"/>
</RunConfiguration>
```

| | Meaning |
|---|---|
| `Arguments` | The emulator's: the Large machine (with a Video Board and three Memory Boards), and `--fast`, which runs the HCP65 as fast as this computer can rather than at its 20MHz clock (how fast: [Emulator](../hcp65/design/emulator.md)). |
| `<StartUp Line/>` | A line of the card's `\OS\STARTUP.TXT`, written before each run; without any the card's own is left.  It is written in Latin-1, as the kernal reads it, and a line with a character Latin-1 hasn't stops the run with a message.  Here `INIT.EXE` loads the maths tables and runs the suite, and the console's text goes to the UART as well, which the emulator prints ([STARTUP.TXT](../hcp65/boot.md#startuptxt)). |
| `KeepCard` | A file the emulator writes the card to as it closes (`--keep-card`), to look at what the program wrote; the card's own image is left as it was made. |

The Build tab (debugging) or the Run tab (Start Without Debugging) says what was copied and written.  The dialog
doesn't show these: they are written in the files.  Moving the run configuration with Stored in writes `KeepCard`
again for where it now is, as it does its other paths.

A run needs TestHCP65Lib run first, as it makes the base card, and the kernal and the boot loader built
(`Release|HCP65C816`): the card file and the run configuration take them from their `Output` folders.  The tests the
`65` suites leave out are left out here too (the guards in `TestBaseLib.cpp`).  A test file added to TestBaseLib is
added to TestBaseLibHCP65's project too.  TestStandardLib has the same, `HCP65/Tests/TestStandardLibHCP65` with its
run configuration TestStandardLib HCP65 (`TESTSTD.EXE`).  A failed assert stops the program under the debugger, at
the assert; run without the debugger, the failure is counted and the run goes on to its totals, as `BASELIB_BREAK=0`
does on the host.  On the Large machine the whole TestBaseLib run passed when last measured (2026-12-04): 263,857
asserts, none failed, exit code 0, in about five and a half minutes built and run from the IDE.

## Running

Start Without Debugging (Ctrl+F5, or the toolbar's Run) runs the chosen run configuration's tool without
the debugger.  The **Run** tab shows what the tool writes and, along its bottom, that it is running (blue)
or has finished well (green) or not (red).  An HCP65 program on a card has its card made ready as debugging
makes it, and the emulator is told to boot that card and to close once the program has ended
(`--exit-when-done`), with the program's exit code: a test suite's run ends green when nothing failed.  What
debugging would load into the emulator is loaded first, as debugging loads it: the run configuration's Load
first files (the boot loader), then a ROM built for no card (an SFT board program's).  The emulator is started
on a debug channel, the files go in, and it is reset running and let go, so the Run tab says what was loaded
and the emulator runs the program just built, not the one it had.  Stop
Running (the Run button, a red square while the tool runs) ends it, and it is stopped when the IDE closes.
Right-clicking in the tab gives Copy, Copy All, Select All, Clear All, Start Without Debugging and Stop Running.

![The Run tab after Start Without Debugging: the program written onto its card, the emulator's command line, what the emulator printed, the boot loader loaded into it, and "Exited with code 0." over a green line: the program checked its answer and returned 0](images/run-output.png)

To run and debug in the emulator, see [Debugging](debugging.md); to measure a program there for the build, see
[Profiling](profiling.md).
