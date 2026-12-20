# The Debugger

The IDE debugs W65C816 programs in the HCP65 Emulator and 65C64 programs in the X65C64 Emulator, with Visual
Studio's Debug menu, keys and windows.  What it shows and how it is used is on [Debugging](../debugging.md).  This
page is how it is put together, from the compiler to the windows.

| Part | Where | Does |
|---|---|---|
| The compiler | CppCompilerLib | Writes debug records into the assembly: functions, frames, variables and where they are, types, inlined calls. |
| The linker | Assembler65Lib | Links them into `<program>.debug` beside the program ([`CAsmDebugInfo`], CommonLibraries' AssemblerLib's: the line table and [`CAsmDebugRecords`]). |
| The stack walker | Assembler65Lib | [`CAsm65StackWalker`]: the calls a stopped processor is in, from its registers, memory and records, as AssemblerLib's frames ([`SAsmStackFrame`]). |
| Values and watches | CppCompilerLib | [`CCPP65DebugValues`] (a value formatted, its children, an edit) and [`CCPP65DebugWatch`] (a watch expression). |
| The protocol | EmulatorDebugLib | [`CDebugClient`], [`CDebugServer`], [`CDebugTarget`]: the debugger and an emulator, over shared memory or the network. |
| The emulators | HCP65 | [`CHCP65DebugTarget`] in the HCP65 Emulator; [`CFlat65C64DebugTarget`] in the X65C64 Emulator. |
| The IDE | HCP65IDE | [`CIDEDebugging`] (the Debug menu), [`CIDEDebugger`] (the client's owner), [`CIDEDebugStop`] (a stop), [`CIDEDebugWindows`] and [`CIDEValuesPane`] (the windows). |

The walker, values and watches are libraries, not the IDE's, so the compiler's tests use the same code: a compiled
program is run on the fast emulator, stopped, walked and its variables read with nothing of the IDE's.

## The emulator and the protocol

The IDE knows nothing of a processor.  The emulator says what it is in its welcome: its registers (with their
flags' letters), how its addresses are written, whether it decodes instructions, has processes, loads modules or
takes data breakpoints or profiles (`DEBUG_CAN_*`); and it disassembles its own code ([`EDebugMessage::DM_Disassemble`]).  The
Debug tab ([`CIDEDebugView`]) shows what it was told.  So one debugger serves both processors; the only processor
knowledge on the IDE's side is what the debug records carry.

[`EmulatorDebugLib/DebugProtocol.h`] (version 17) is a request and reply protocol.  Each request has an ID, and a
request that moves the processor (continue, pause, step, step range, step over, step out, reset) is always answered
by a stop or running message with its ID.  So the debugger knows what the processor is doing without guessing.

The IDE starts the emulator itself on a shared memory channel named for it.  The name is `HCP65IDE`, then the IDE's
thread id, which no other live thread on the machine has, then the time and a count, so IDEs debugging side by side
never share one.  The emulator holds before its first instruction (`--debug-shm`, `--debug-wait`, from
[`EmulatorDebugLib/DebugLaunch.h`]) until the IDE has loaded what it loads and given the breakpoints.  Attach
connects to an emulator started with `--debug-tcp`.  The emulator's end, the channel and the server, is
[`CEmulatorDebugger`], shared by both emulators.

The first request is the hello, with the protocol's version.  An emulator built from other sources refuses it
([`CDebugClient::IsRefused`]), and the IDE ends it and says so ([`CIDEDebugger::Refused`]) rather than wait for a
welcome that won't come.

A target with a kernel and user mode has breakpoint **spaces** ("Kernel", "User"); one that runs processes tells of
each started and ended, stopping before a new one runs so its breakpoints can be given first; one that loads
modules (the kernal's drivers) tells where each went.  Memory is read in a space too
([`CDebugTarget::PeekSpaceMemory`]): a stop in a kernal call reads the calling process's stack in user mode's
space, as that process sees it ([`SDebugStopped::uiUserProcess`]).

A computer with more than one processor (a Coprocessor Board's, version 12, [`DEBUG_CAN_PROCESSORS`]) lists them in
its welcome, the main one first, each with its name and its breakpoint space.  A processor's space is where its
breakpoints go, where its memory is read, and where a data breakpoint watches its memory.  The main processor's
spaces are its modes', and a breakpoint in every space is in the main processor's only.

The requests that read or move a processor name one ([`SDebugProcessorChoice`], and a field of the others).
Continuing and pausing are the whole computer's; any stop stops them all, and the stop says whose it is.  The target
has a chosen processor ([`CDebugTarget::SelectProcessor`]) that its registers, memory and steps follow.  So the
server's stepping serves each processor unchanged, and stepping one runs the others alongside.  What each processor
runs is told as it is loaded ([`EDebugMessage::DM_ProcessorProgram`]), stopping a run as a module does.

A stop gives every processor's program address, and registers say whose they are (version 13), so the IDE can show
any processor, not only the one stopped.  Since version 16 a stop also gives each processor's space and processes.
A computer may have 64 processors and 64 spaces ([`DEBUG_MAX_PROCESSORS`], [`DEBUG_MAX_SPACES`]), enough to name
every processor of an HCP65 Mainboard Full with a full set of coprocessors.

The IDE has a chosen processor ([`CIDEDebugger::ChooseProcessor`], HCP65's `Kernal/CoprocessorPlan.txt` D5): the
one stopped at each stop, or the one chosen in the Processors window ([`CIDEDebugWindows`], shown once a session
has more than one).  The windows, the editor's arrow and the steps follow it: its registers are asked for, its
stack is walked in its space with only its program's line table, and the requests that move or read a processor
name it.  A coprocessor's program is found among the workspace's solutions by its `<Coprocessor>` output and
read when the session starts ([`CIDEDebugger::AddCoprocessorLineTable`]); it isn't moved, as a `.cop` runs where it
was linked.

A target whose processes run threads (version 17, [`DEBUG_CAN_THREADS`], HCP65's `Kernal/ThreadsPlan.txt` F1) gives
a process's threads when asked ([`EDebugMessage::DM_ReadThreads`], answered by [`EDebugMessage::DM_Threads`]): each
one's ID, process, state (running, ready, waiting, ended), stack room, where it goes on, and its registers as it
would have them if it ran now ([`SDebugThread`]).  The HCP65's kernal tells the emulator once, as it starts, where
its slot table is and how a slot is laid out (`HCP65_DEBUG_SLOTS`); the emulator reads the table when asked, so
threads cost the kernal nothing more.  A thread that isn't running has the registers it entered the kernal with,
and the interrupt's frame on its stack ([`CHCP65DebugTarget::GetThread`]).  Every thread of a program stops at any
stop, as one processor runs them in turns.  A step, step over or step out keeps to its thread
([`CDebugServer::IsStepProcess`] compares the thread too), so another thread running the same code doesn't end it.

The IDE asks for the stopped program's threads at each stop of an MPU ([`CIDEDebugger::Stopped`]).  The one stopped
is chosen; another chosen in the Threads window ([`CIDEDebugger::ChooseThread`], shown once a session stops with
more than one thread) has its registers given to the stack walk, its stack walked in user mode's space, and so
its calls, locals and source shown.  The steps still step the one stopped, as Visual Studio's do.

A processor whose space is every space ([`CDebugClient::GetProcessorSpace`] is [`DEBUG_SPACE_ANY`]) is one like the
main processor: HCP65 Mainboard Full's MPU1 and MPU2 (HCP65's `Kernal/MultiprocessingPlan.txt` D1), each running
the kernal and processes in its own Kernel and User spaces ("MPU1 Kernel", "MPU1 User"), not a coprocessor
([`CIDEDebugger::IsCoprocessor`]).  Its stack is walked in those spaces ([`CIDEDebugger::FindMPUSpace`]), with the
line tables the main processor's would use: a table's space is the main processor's, so the MPU's is matched to it
by name ([`CIDEDebugger::ToMainSpace`]), and a program's process, wherever it runs, keeps its lines apart.  Where it
stopped is the stop's place for each processor (version 16, [`CIDEDebugger::GetChosenSpace`]).  A program run as a
process breaks only in its process, its ID naming its MPU, so its breakpoints need no space of their own.

Memory is read through a page cache ([`CDebugMemoryCache`]): [`CDebugClient::ReadMemory`] answers from the pages
read since the last stop and is false for the rest, and [`CDebugClient::FetchMemory`] asks for every page anything
missed in one request.  The Call Stack, Locals, Autos and the Watches each read without waiting on the others, a
page is read once a stop, and whoever missed something is shown again when its reply comes.  This replaced replies
kept by request ID (2026-11-24, protocol 7): the IDE looks at the debugger every 20 ms (`IDE_DEBUG_POLL`) while the
emulator answers about every millisecond, so a walk that waited for each frame's bytes in turn would have cost a
tick a frame.

## Breakpoints and line tables

[`CIDEBreakpoints`], a feature, keeps the breakpoints, by address, on data and by source line, whether or not it
is debugging, with their UI: the editors' glyph columns, F9 and the Debug menu's breakpoint commands.
[`CIDEDebugger`] gives them all to the emulator whenever one changes, and draws its arrows over them
([`CIDEDebugging`]'s `ShowArrows`).  A source breakpoint is bound through the line tables ([`CIDELineTables`], the
debugger's) of up to eight programs ([`SIDESourceBreakpoint`], [`IDE_DEBUG_LINE_TABLES`]): to each place its line's
code starts, or the next line with code.  Whose a table's breakpoints are says where they go ([`SIDELineTableTarget`]):

| The table's program | Its breakpoints |
|---|---|
| The configuration's own | In the configuration's breakpoint space; only in its process if the kernal runs it as one. |
| Loaded with it (a kernal) | Every space and process. |
| Another solution's program the kernal runs ([`CIDEDebugger::AddProcessLineTable`]) | In its space, in its process only, unbound while it isn't running. |
| A driver the kernal loads ([`CIDEDebugger::AddModuleLineTable`]) | Moved to where the module was loaded; unbound until it is. |
| A coprocessor program ([`CIDEDebugger::AddCoprocessorLineTable`]) | In the space of every coprocessor running it, sent again as each is given it, though another already runs it ([`CIDEDebugger::FindCoprocessorTables`]); unbound while none does. |

At a stop the table closest to where it stopped wins ([`CIDEDebugger::GetTableRank`]: the process, then the space,
then every space), since programs in different processes share addresses.  The kernal is loaded by the boot loader
from the card, not by the IDE, so its table is only right if the card's `OS.SYS` is the one built.
[`CIDEDebugging::CheckCardImages`] compares them and says so in the Build tab, and debugging goes on either way.

Source breakpoints and watches are saved in the workspace's `.hcp65user` ([`CIDEUserFile`]); data breakpoints
aren't.  Any breakpoint can be disabled and enabled again without being removed, as IntelliJ's can:

- Alt+click on it in the glyph column;
- Disable or Enable Breakpoint (Alt+Enter on its line, or at the Disassembly's caret for one by address;
  [`CIDEBreakpoints::SetSourceEnabled`]);
- a data breakpoint's values window menu.

A disabled source breakpoint is drawn hollow and saved as `Enabled="false"`.  The emulator is given a disabled one
marked so, but isn't given a disabled data breakpoint at all.

A source breakpoint follows its file's edits, as the places the open files keep do
([`CIDEBreakpoints::AdjustPlaces`], told by [`CIDEDocumentAnchors`]).  Lines put in or taken out above it move it,
and a line joined to the one above takes it along.  Its line taken out whole takes it away, but it is kept to be put
back if an undo returns the text to the state before that edit ([`CIDEBreakpoints::EditorUndoChanged`]).  A
session's program wasn't built from the edited text, so the addresses it was bound to stay until the next build
binds it again.

The line tables are read when a build finishes and when the configuration changes, but never while a session is
live: the stopped calls, the values' types and the inline-call state point into them, and the emulator runs the
program they were read for.  [`CIDEDebugging::ReadLineTables`] then only marks them due, and they are read when the
session ends ([`CIDEDebugging::CheckSession`], which also stops the toolbar's configuration and platform being chosen
while debugging, as Visual Studio's can't be).  Build and Rebuild All while debugging ask whether to stop debugging first
([`CIDEBuilding::AskToStopDebugging`]), as Visual Studio does.  (Before CleanupPlan3 H2, a build, the run
configuration or a file renamed while stopped read them again under the stopped frames.)

## Stepping

Instruction steps are the emulator's: it decodes calls, so Step Over and Step Out need nothing from the IDE.  A
line step ([`CIDEDebugger::StepLine`]) is one step range ([`EDebugMessage::DM_StepRange`]) over the line's code in
every place it is.  [`CDebugServer::StepRange`] steps over calls by counting calls and returns, as Step Out does
([`CDebugServer::StepOutStep`]), not by the stack's depth: a line's ranges include every place its code is, so in a
recursion the depth alone took the deeper call's run of the same line for the line's end (fixed 2026-11-24).

Step Into from a line goes on by itself, up to 64 steps, until it is on a new line ([`CIDEDebugger::StepOnInto`]):
a function's entry code before its first line is stepped over, and a function with no lines (a runtime routine) is
stepped out of.

Inlined calls are steps of their own.  Step Over adds the spans of the calls inlined at the line to the range
([`CIDEDebugger::AddInlinedCalls`]); Step Out of an inlined call is a step range over its spans, since the
emulator's call counting can't see it.  A line step that stops at the first instruction of an inlined call it
didn't start in is **at the call** ([`CIDEDebugger::FindAtCall`]): none of the call has run, so the windows and the
editor show the call's line in its caller, as Visual Studio does ([`CIDEDebugStop::HideAtCall`] takes its rows out
of the walk).  Step Into from there enters it without running anything; Step Over steps over its spans.

## A stop: walking the stack

At each stop [`CIDEDebugStop`] ([`CIDEDebugging`]'s, beside the debugger) walks the stack, works out each call's
line, and makes the values each window shows, all read through [`CIDEDebugMemory`], the client's page cache as the walker's memory.  When memory it missed comes,
it walks and shows again ([`CIDEDebugStop::Update`]).

- **The registers** are matched to the records' by name ([`CIDEDebugger::GetStackRegisters`]), the names from the
  description of the processor the emulator says it is ([`Asm65DebugProcessorNamed`]), so the walker needs nothing
  of the emulator's numbering.
- **The walker** is the one for the processor the emulator says it is ([`Asm65NewStackWalker`]), made when it first
  walks one ([`CIDEDebugStop::UseWalker`]).
- **The records** of every program running there are given to it, each in the memory it runs in
  ([`CIDEDebugger::AddStackRecords`]): a kernal's in kernel mode's, the process's in user mode's.  So a walk from a
  kernal call goes on through "[Kernal call]" into the program that made it.
- At most 64 calls ([`IDE_DEBUG_MOST_FRAMES`]); code with no records ends the walk as "[External Code]".

### The frame model

A call's **frame address** is S as its caller had it just before the call: the return address is just below it, and
it doesn't move while the call runs.  So everything about a call (its variables in memory, the registers it saved
for its caller, its return address) is a fixed distance from it, whatever the code does with its registers.  What a
function's records say is how to find the frame address once its body runs: a register plus an offset (V after
`#!text cpy V, S`, D after `#!text tcd`, S itself), the address held at a register plus an offset (the W65C816's
aligned frame, S kept in the frame), or "follow S" (frameless code: the walker follows the instructions from the
function's start).  In a prologue or epilogue the walker always follows the instructions.  The directives are in
[Debug Records](../../compiler/reference/debug.md#frames).

One walker interprets the rules for both processors.  [`CAsm65StackWalker`] has the records, the walk, the rules,
the saved registers and the return; a processor's part ([`CAsmW65C816StackWalker`], [`CAsm65C64StackWalker`]) gives
only what the rules can't: how to follow its instructions, how its calls push their return, its address widths.
The W65C816's frame kinds were rewritten as rules (records version 4) with every walk unchanged frame for frame.

The kernal's hand written entry code describes itself in the same directives ([`Kernal/Start.asm`]'s COP and IRQ
stubs, [`Kernal/KernalInterrupts.asm`]'s dispatch, [`UserLib/UserCalls.asm`]): a kernel's interrupt from user mode
has the process's S and D saved on the kernal's stack, which the stub pushes before it calls into C++.  Stopped in
the few instructions where a stub has moved S but not yet pushed them, the walk ends at the stub.

An inlined call is a row of its own above the function it was inlined into ([`CAsm65StackWalker::Walk`] with
inlines), with its own variables, its line the innermost code's and its caller's row at the call.

### Checking walks

A wrong walk is the worst a debugger can do, so the walker has an oracle: [`CAsm65FrameCheck`] (and
[`CAsmW65C816FrameCheck`], [`CAsm65C64FrameCheck`]) follows a running program's calls a step at a time, and
[`CAsm65FrameCheck::RunWalking`] walks before every step and compares.  Every W65C816 and 65C64 test program built
with debug records is walked at every step in the normal runs of TestCppCompiler65Lib; those that compare generated
code or cycle counts build without records.  Turned on for all of them (2026-11-24), the suite went from about 75 s
to 84 s (12 jobs), and it found two W65C816 bugs the first day.  TestCPP65Debug's every-step check
([`TestCppCompiler65Lib/TestCPP65Debug.cpp`]) also reads each described variable at every step of a Release run and
checks the value is one it held in the Debug run.

## Values, watches and the windows

[`CCPP65DebugValues`] formats a value as Visual Studio's Locals do, lists its children (bases, fields, elements,
what a pointer points at), finds an object's dynamic class from its vtable's type information (`CShape* {CSquare}`,
no records needed), and turns typed text into a write ([`SCPP65DebugWrite`]: memory in a space, or a register).  It
lives in CppCompilerLib because the vtable layout and the records' reader are there.  The processor's address width
and `int` size come from the records, which say which processor they are for.

[`CCPP65DebugWatch`] evaluates watch expressions with a small grammar of its own, not [`CCPPParser`]: the parser
needs a unit's declarations to tell a cast from an expression, and its type checker has the host's sizes.  It binds
names as it goes: locals in scope at the line, `this`'s members, statics, globals, enumerators.  A type an
expression needs that no unit described (a `bool`, a pointer to a class) is added to the records
([`CAsmDebugRecords::FindTypeIndex`]).  Autos' rule and the Call Stack's text are its too
([`CCPP65DebugWatch::Autos`], [`CCPP65DebugValues::AppendCall`]).

The windows ([`CIDEDebugWindows`]) are docked together beside the editors on the right, not with the Debug tab, and
hidden until shown; Call Stack and Locals are shown when debugging starts.  Locals, Autos, Watch 1 to 4, QuickWatch
and a data tip are each a [`CIDEValuesPane`], one tree of values on WindowLib's [`CTreeTable`] (Name | Value |
Type):

- children are read when a value is opened (until then one empty child, so its chevron shows);
- which values are open, and which is selected, are kept by path ("cSquare/CShape") from one showing to the next;
- a value is red when it differs from what the same path showed at the stop before;
- a written value is read back, not assumed: every window shows again after a write.

A variable in a register is written to the register ([`CIDEDebugger::WriteStackRegister`]), in the innermost call
only: a caller's register is wherever its callee saved it, or nowhere.  A data tip shows after the pointer has
rested on a name for 500 ms.

QuickWatch is a modal dialog, and the IDE's window isn't ticked while it is shown, so the dialog has a ticker of its
own ([`CIDEDebugWindows::QuickWatchTick`]) that takes the debugger's replies and shows them, as the window's tick
does; its values pane is made for the dialog's window, and its body is the expression's row over the table, which
fills the rest (as a form's row the table kept its own height).  A data tip is a popup sized by its table
([`CIDEValuesPane::SetSizedByContent`]: a popup is its content's desired size, and a table has none of its own), with
the panel's colour and a border, as the change bars' popup.  Both were drawn empty until the pages' pictures showed
it (2026-12-07).

## What the compiler records

Debugging needs the compiler's help: by default it packs temporaries, promotes locals out of memory and inlines,
and nothing tied a variable to where it was.  A build configuration's `Debug="true"` and `Unoptimised` (see
[Building Programs](../../compiler/building.md)) choose between three builds:

| Build | The optimiser | Variables | Inlining |
|---|---|---|---|
| Debug ([`CCPPCompileOptions::mbDebuggable`]) | On | Each named variable and parameter in a frame slot of its own that always holds its value | None; frames keep their shape |
| Unoptimised (per project) | Off | As Debug; every line steps as written | None |
| Release | On | Where the optimiser left them: in memory, in a register, or a constant, over address ranges | Inlined calls are rows of their own |

Debug is a middle mode, as GCC's `-Og`, because an unoptimised kernal doesn't fit.  Measured 2026-11-23
(Release|HCP65C816 builds of HCP65 at the time): the kernal's `OS.SYS` is 186,537 bytes optimised, ending at $03DBDB
of its region's $040000; with no optimiser it grows 18% and runs past the region, and so does the boot loader ROM.
ModPlay optimised needs 8.9 M cycles a second of audio; unoptimised, 34.6 M, more than the board's 25 MHz.  The
middle mode (optimiser on, slots kept, no inliner) made the kernal 4% bigger, 2.3 KB to spare, and ModPlay 22.1 M
cycles.

Release describes what it can without changing a byte of code.  The optimiser leaves a debug value marker where
promotion takes a variable out of its slot ([`SIRDebugValue`], kept beside a block's instructions, not among them:
[IR and Optimiser Design](../../compiler/design/ir.md)); [`CIRDebugPlaces`] works out which value each variable
holds before each instruction, live values only; each back end says where that value is (a register, a pseudo
register, the frame, or a constant) and the front end writes it as address ranges.  Outside its ranges a variable
is "(optimised away)".

Two rules hold for all of it:

- **Debug information never changes code.**  [`CCPPBuild::SetCheckDebugCode`] (`TEST_CPP65_SAME_CODE=1` on
  TestCppCompiler65Lib) compiles everything with and without it and compares the code.
- **Never show a wrong value.**  A slot is described only while it is the variable's own; a register only while the
  value is live in it; a caller's register only if its callee saved it.  Anything else is "(optimised away)".

The markers' cost was measured before more was built on them (2026-11-24, `hcp65build` Release x64 from clean
copies, the kernal built Release|HCP65C816, callgrind): 27% more instructions to compile the kernal, mostly the place
markers taken out and put back as source markers are, and a place string made for every variable before every
instruction.  One marker pass for both kinds and places made only where a value changes brought it to 8.0% (483.2 G
instructions against 447.4 G; the clock 6.5%), and the debug file 22% bigger.

## Data breakpoints

The simulators watch memory with [`CDataWatches`] (a read set and a write set of [`CBreakpoints`] bitmaps, any
number of addresses).  The W65C816's reads and writes go through bank tables that leave out the banks a watch is
in, and the 65C64's fast paths have limits that drop to zero while a kind is watched; instruction fetches have
their own paths and are never watched.  So a run with no data breakpoints costs nothing: measured 2026-11-24
(Release x64, a load and store loop, three runs) at 170 to 178 M instructions a second on the W65C816 and 107 to
111 on the 65C64, before and after, and no separate run loop was needed.

The server keeps the data breakpoints and fills each space's watches from them, adding each byte's alias in another
space ([`CDebugTarget::GetWatchAlias`]).  The HCP65's alias space is physical main memory, a watch space that isn't a
breakpoint space ([`CDebugTarget::NumWatchSpaces`]).  It holds a process's memory through its remap page, and kernel
mode's main memory.  So the kernal, its copier, a device's DMA and other processes writing a program's buffer stop
too ([`CDebugTarget::GetOtherWatchHit`]; decided 2026-12-04, HCP65's `Kernal/LowBanksPlan.txt`).  The stop names the
breakpoint's own byte.

Where an alias is moves as the kernal gives banks and starts and ends processes.  The target says so
([`CDebugTarget::TakeWatchAliasesChanged`]), and the server fills the watches again after the run or step.  A watched
access that isn't one of its breakpoints' (another process's, or an alias that has moved) only ends the run early.

The IDE ([`SIDEDataBreakpoint`]) keeps each one's type and last bytes to say what changed.  A value no window had
read is read from the emulator while stopped, as the breakpoint is made or as the session starts
([`CIDEDebugger::ReadDataValues`]; the user, 2026-12-10), so its first stop says what it changed from too.  At the
start the IDE waits for these values before the run goes on: memory asked for before a run and sent after it is
dropped ([`CDebugClient::ForgetMemory`]).

A coprocessor's memory is watched too (HCP65's `Kernal/CoprocessorDebugPlan.txt` D1-D4):

- A data breakpoint made while a coprocessor is chosen goes in its space only
  ([`CIDEDebugger::GetDataBreakpointSpace`]), and its [`CFastW65C816`]'s watches are that space's.
- Its addresses are aliased in physical main memory where its board's window puts its 1MB.  So the host writing the
  coprocessor's memory stops too, as the main processor's stop, found by its address in whichever space it is
  ([`CIDEDebugger::AppendDataStop`]).
- A coprocessor's watched access stops the whole machine as its stop, named in the status ("... on Coprocessor 0").
- A step of one processor that another stopped is that one's stop, as a run's is.  A watched access of another's
  that is no data breakpoint's is stepped past ([`CDebugServer::IsStrayWatch`]).

With no data breakpoint on a coprocessor the board runs as before.  TestHCP65Lib's `TestHCP65CoprocessorFour` (four
coprocessors, 64-bit Release, callgrind, 2026-12-10) ran 8,843,079,336 host instructions before D1-D4 and
8,843,954,375 after (0.01% more), 8,835,040,021 with P1-P2 too.

## The emulators

The **HCP65 Emulator** is the HCP65's W65C816, memory map, kernal and devices ([`CHCP65DebugTarget`]; see [The
HCP65 emulator](../../hcp65/emulator.md)).  `HCP65EmulatorRef`, built beside it, is the same emulator
drawn into memory with no display or sound, for the IDE's checks ([`HCP65Emulator/HCP65EmulatorRef.cpp`]).

The **X65C64 Emulator** ([`X65C64Emulator/X65C64Emulator.h`]) is a console program: a 65C64 on [`CAsm65Memory`]'s
flat 2MB with its console and host file device, what the 65C64's compiler tests run programs on, through
[`CFlat65C64DebugTarget`].  There is no 65C64 computer to emulate, so it has no kernal, processes, interrupts or
timers.  Console input is a register the program writes to take the next byte ([`CAsm65Memory::SetConsoleInput`]),
so a debugger reading memory changes nothing; the IDE starts it with no input, so [`stdin`] reads end of file.  A
65C64 program lists Libc65's [`Libc65/Start65C64.asm`] as a source, as a W65C816 program lists
[`UserLib/UserStart.asm`]; it is the compiler's own startup, and a test keeps the two the same.

Each toolchain has a default emulator ([`CIDEDebugging::SetDefaultEmulator`]): the HCP65 Emulator for W65C816
configurations, the X65C64 Emulator for 65C64 ones, from the shared build folders on Linux.  `HCP65_IDE_EMULATOR`
and `HCP65_IDE_65C64_EMULATOR` name others (the checks' reference emulator); they don't make a run scripted.

A program that calls a function nothing defines fails to build ([`CHCP65Build::CheckMissing`]): the linker would
otherwise stub it with a stop, and the program would build, run and stop with no reason given.  A configuration
that wants the stubs says `StubMissing="true"`.  A module's (a driver's) missing names are its imports, which the
kernal's loader resolves, so modules aren't checked.

## Profiling

A profiled session ([Profiling](../profiling.md)) counts the program in the emulator, not in the IDE: a
trace of every instruction would be gigabytes for seconds of a run, and running the program again on the compiler's
own core ([`CAsm65ProfiledCore::Run`]) would leave out the kernal and the devices it waits on.  The counting is
[`CAsmProfileCounter`], which [`CAsm65ProfiledCore::Run`] and the emulators share: it is given the program as numbers,
its functions' ranges, the addresses that start a call and where each line starts ([`CAsmProfileProgram`]), and
an instruction at a time ([`CAsmProfileCounter::Record`]) counts by index into [`CAsmProfileCounts`].  The IDE
makes the program from the linker's map (`<program>.map`, which the build writes beside it) and the line table,
by [`CAsm65ProfileRecorder`]; the emulator sends back the counts, and the recorder adds them to the profile by label
([`CAsm65ProfileRecorder::AddCounts`]), so the emulator needs no names.

The protocol has three messages for it (since version 11):

- [`EDebugMessage::DM_Profile`] gives the program and the space and process to count in, in parts of a message (a
  program's lines can be many times a message's size);
- [`EDebugMessage::DM_EndProfile`] asks for the counts;
- [`EDebugMessage::DM_ProfileCounts`] sends them, in parts.

Since version 14 several programs are counted at once, each with an ID ([`SDebugProfileData::uiProfile`]), so a
coprocessor's program is counted in its space beside the host's (HCP65's `Kernal/CoprocessorDebugPlan.txt` P1).  The
server ([`CDebugServer`]) keeps a [`CDebugProfiler`] for each in a [`CDebugProfilers`] and gives them to the target
([`CDebugTarget::SetProfilers`]).  The target feeds each instruction to the one counting in its space and process
([`CDebugProfilers::Find`]) and to nothing else, and runs as fast as before when there is none.

The counts are sent when the process counted ends (before its end is told), on a reset, or when asked; a detach
throws them away.  A profiled session takes no breakpoints: those there are cleared when counting starts, and one
set while it counts is refused.

On the HCP65 ([`CHCP65::ProfiledStep`]) the program's process is counted in user mode only, so its kernal calls, the
interrupts (which enter kernel mode) and the other processes aren't in its counts.  A kernal is counted in kernel
mode in every process.  A coprocessor whose space is counted runs an instruction at a time, each described as the
CPU's are ([`StepW65C816Profiled`], which the flat W65C816 shares), its cycles its own clock's.  The other
coprocessors, and the CPU while only coprocessors are counted, run as fast as before
([`CHCP65DebugTarget::SetProfilers`]).

The IDE sends the program when its process starts ([`CIDEDebugger::SendProfile`], at the process's stop).  A kernal
or a bare processor's program is sent from the reset: a program the IDE loads is reset stopped and sent at the
reset's stop, then run.  Sent after a reset that ran, it came after the program had started, and under load after
its first calls: the `profile-65C64` check, whose `main` runs in 549 cycles, once counted the second run's `main`
0 times (2026-12-18).

On the flat W65C816 an interrupt's entry isn't counted but its handler is.  The 65C64 enters an interrupt in the
step of the instruction before it.

A driver (a module) is counted as a kernal is, in kernel mode in every process, but only once the kernal has loaded
it: at the module's stop ([`CIDEDebugger::SendModuleProfile`]) the program is moved to where it was put
([`CAsmProfileProgram::Move`]), as the debugger's line tables are, and sent with the module's range as its code
([`CAsmProfileProgram::msCode`], version 11): the kernal's code round it, which has no lines, would otherwise be
counted as the driver's runtime.  Its map is at the link's addresses
(from `__text_start`) and its line table from the module's start, so [`CIDEProfileRun::Prepare`] first moves the
line table to the map's.  Nothing it does ends the run, so it ends when stopped, as a kernal's does
(NextIDEWork.txt item 17 question 18).

What it costs, measured with callgrind on TestHCP65Lib's profiled card program (64-bit Release, 2026-12-07): a
step of the HCP65 is about 88 host instructions, and a counted instruction about 147 more (describing it, then
[`CAsmProfileCounter::Record`]), so the program's own code runs about 2.7 times slower; every step not counted
pays about 1.7 more for the question ([`CFastW65C816::IsInstructionNext`], [`CDebugProfiler::IsCountedIn`]), 2%.

The coprocessor programs on the run's card are counted in the same session (HCP65's
`Kernal/CoprocessorDebugPlan.txt` P3).  Each gets a [`CIDEProfileRun`] of its own, from its `.cop`'s map and line
table, and is written into its own project's profile file ([`CIDEDebugging::PrepareProcessorProfiles`]):

- When a coprocessor is given a program (its [`DS_Program`] stop), the IDE sends the program to be counted in that
  coprocessor's space under an ID of its own ([`CIDEDebugger::SendProcessorProfiles`]).  So two coprocessors
  running one program are counted apart, and their counts are both added to its file.
- A coprocessor given another program, the same one again, or none, has its count ended alone (version 15:
  [`EDebugMessage::DM_EndProfile`] naming its ID, [`CIDEDebugger::EndProcessorProfiles`], seen by
  [`CDebugClient::NumProgramChanges`]), and its counts are kept.  The new program is counted under a free ID
  ([`CIDEDebugger::FindFreeProfile`]: one whose counts have come).  The protocol has 64 IDs, enough for an HCP65 with
  a Coprocessor Board in every slot (the user's rulings, 2026-12-10).
- The rest of the counts come when the session is stopped, after the host's ([`CIDEDebugger::EndProfile`] waits for
  every ID sent, [`CIDEDebugger::IsEveryProfileCounted`]).

The Profiler's box ([`CIDEProfiler::ShowFiles`]) has the files written, the startup program's first and shown; the
tabs and the gutter notes are the chosen one's (P4).

Showing TestBaseLib's W65C816 profile (from TestBaseLib65 with `TEST_PROJECT65_PROFILE`: 13 MB, 3,404 functions,
78,245 lines in 572 files) takes 0.54 s (Reference x64, 2026-12-15).  It took 188 to 297 s, nearly all of it
[`CAsmProfile::Read`] giving `sscanf` the rest of the file for each line.  Then it took 3.3 to 5.1 s, 82% of it
[`CIDEProfiler::MakeNotes`] walking every line once for each file.  Now it makes two passes over the lines, each
file numbered as it is first named (ExistingFacilitiesPlan.txt item 29).  Filling the two tabs doesn't show.

What counting a coprocessor costs (`TestHCP65CoprocessorProfile`'s 100,000 CPU cycles, coprocessor 0 counted and
coprocessor 1 not, 64-bit Release, callgrind, 2026-12-10): the run's host instructions go from 21.3 million to 48.2
million, [`StepW65C816Profiled`] 31.4 million of them for about 94,000 instructions counted: about 330 host
instructions each, a third the single step and the rest describing and recording it.  Not counted, a coprocessor
costs what it did (the four-coprocessor measure above, which counts none).

Profile builds first ([`CIDEDebugging::StartProfiling`]): the build's end ([`CIDEBuilding::FinishBuild`]) tells
debugging ([`CIDEDebugging::BuildFinished`]), which starts the profiled session on the next tick if it succeeded, so
the session's lines follow the build's in the Build tab.  Start Debugging builds nothing first; Profile copies
IntelliJ IDEA's, which builds before it launches (NextIDEWork.txt item 17 question 16).

When the session ends the IDE adds the counts to the configuration's profile file ([`CIDEProfileRun`]) and shows
it in the Profiler ([`CIDEProfiler`]): two [`CTreeTable`]s, the functions and the call tree, read from the file as
written, so the window shows a file the Lib65 suites' runner wrote the same way.  Each line's cycles go in the
editors' gutters as notes ([`CCodeEditor::SetLineNote`]), all the functions' code on a line added, while the
window is open.  Functions are named by their labels read as the C++ names they are of; the labels are what the
map and the profile have, and the debug records' names are by address, not label.

## Tests

| Test | Checks |
|---|---|
| TestAssembler65Lib | The directives linked and read back; the walker on hand written frames of each shape, every step ([`TestAssembler65Lib/TestAsm65StackWalker.cpp`] and its 65C64, interrupt and inline variants). |
| TestCppCompiler65Lib ([`TestCppCompiler65Lib/TestCPP65Debug.cpp`]) | On both processors, Release, Debug and unoptimised: frames, the stack in a recursion, values, edits, watches, the windows' text, Release variables, inlined rows, constants, every value Release shows one the Debug run held. |
| TestEmulatorDebugLib | The protocol on both flat targets: memory pages, steps, step ranges in a recursion, data breakpoints, another bus master's watch space and its aliases moving, data breakpoints in another processor's space, a profiled session's counts and their messages in parts, two processors' programs counted at once under their IDs (`TestDebugServerProfileProcessors`), one ended alone and its ID given again (`TestDebugServerEndOneProfile`), a step kept to its thread while another runs its code (`TestDebugServerThreads`). |
| TestMicroprocessorLib | Each simulator's data watches. |
| TestHCP65Lib | The kernal's Walk (each of a program's kernal calls walked up to `main`), data breakpoints in kernel and user space, and in physical memory: the copier's, the kernal's and the SD card's DMA writes (LowWatch); a card program profiled in its process (Profile); a coprocessor's watched writes, its own and the host's through the window, and a step of one stopped by the CPU's (`TestHCP65CoprocessorDataWatches`); a coprocessor's program counted in its space and not its neighbour's (`TestHCP65CoprocessorProfile`); the threads read from a slot table, their states and saved registers (`TestHCP65DebugThreads`), and from the kernal's own at a stack overflow's stop (Threads). |
| The IDE's checks | The `debug-*` and `profile*` checks, written once and run on both processors ([The IDE Checks](checks.md)). |

## Decisions

- Visual Studio's windows, not IntelliJ's single Debug window: separate Call Stack, Locals, Autos and Watch 1-4,
  Name | Value | Type, values edited in place, as the Debug menu and keys already were (2026-11-23).
- No function calls in watches: a call runs the program inside a stop, can hit a breakpoint, change memory or never
  return, and the kernal's single COP save area makes it unsafe there (2026-11-23; asked again with F on
  2026-11-24 and left unbuilt).
- The W65C816 first, the 65C64 after; data tips as a late step; the call stack through the kernal's COP and IRQ
  stubs in the first version, since the kernal and a program are debugged together (2026-11-23).
- Debug builds: first unoptimised, then, once the kernal and boot loader were measured not to fit and ModPlay not
  to keep up, re-decided as "Middle + per-project -O0": the optimiser on with every named variable kept in its
  slot, and a per-project tick for no optimisation at all (2026-11-23).
- The file is `<program>.debug`, replacing `.lines`; values can be edited; format suffixes and Hexadecimal Display
  as Visual Studio's; watches kept per workspace beside the breakpoints (Claude's choices of 2026-11-23, not asked).
- The frame model for both processors, the W65C816's records rewritten in it with its walks unchanged ("That sounds
  good, move both to it please", 2026-11-24).  It came from my correction: "Reconsider this plan in terms
  of release builds (you're focusing on V as the only frame again, which it needn't be)".  A frame is never
  described by V or D alone.
- Release variables on both processors, and every register a function saves described, not only those a walk needs
  (2026-11-24).
- One walker base interpreting the rules, a derived class per processor, not composition ("Those choices are fine",
  2026-11-24).
- The 65C64 is debugged on a flat 65C64 console emulator in the HCP65 repository, X65C64-Emulator; the same day
  HCP65/W65C64 became HCP65/X65C64-Proposal and Kicad/W65C64 Kicad/X65C64, "to keep the 65C64 near the end
  alphabetically" (2026-11-24).
- A 65C64 program lists its startup, Libc65's `Start65C64.asm`, as a W65C816 program lists `UserStart.asm`;
  BuildLib adds nothing (2026-11-24).
- Release describes a parameter where it was passed in memory, which needs no copy ("describe parameters that were
  already passed in memory, which needs no copy", 2026-11-24).
- `this` in Release left to the markers rather than a copy that costs Release code ("Leave it until F1",
  2026-11-24); the markers then gave it.
- The every-step walk check on for every test program that doesn't compare generated code, both processors (2026-11-24).
- A missing function is a build error; `StubMissing="true"` for a configuration that wants stubs ("Your
  recommendation", 2026-11-24).
- No console input in the IDE for now ("none for now", 2026-11-24).
- After the first version: data breakpoints, then optimised code's variables, then inlined frames ("F5, F1, F2
  (Recommended)", 2026-11-24); calls in watches not built.
- Optimised code's variables as location ranges from debug value markers ("Location ranges (Recommended)"), with
  full markers in the IR rather than a single-value subset ("We're going to do full markers"), 2026-11-24.
- A caller's variable in a register its callee didn't save shows "(optimised away)", the same text as a variable
  that is nowhere: no new wording and no guessing (2026-11-24).
- A Call Stack row per inlined level, "[inlined]", each selectable as a call ("A row per inlined level
  (Recommended)", 2026-11-24).
- Data breakpoints stop on writes, with reads as an option ("Writes and an option for reads."), cost nothing while
  none is set, watch the processor's accesses only ("CPU writes only"), and one on a local stays set until removed
  or debugging stops ("Stays until removed (Recommended)"), all 2026-11-24.
- The values the optimiser knows (constants, addresses in the frame) are shown, as Visual Studio does; Step Into at
  an inlined call enters it running nothing; the markers' cost measured, then cut, before more was built on them
  (2026-11-24).
- Debug information never changes code, and a value is never shown where it might be wrong (the rules of the plan
  for the later items, 2026-11-24).
- A data breakpoint on a coprocessor's memory watches the chosen coprocessor only; one in the main processor's
  memory stops on the host's accesses only, not a coprocessor's; and a coprocessor's stay across its reset or
  reload (HCP65's `Kernal/CoprocessorDebugPlan.txt` Q1, Q4, Q5, 2026-12-10).
- One Profile counts the host and every coprocessor program on the card, each into its own project's profile file;
  the Profiler has a box of the run's profiles, the startup program's first (Q2, Q3, 2026-12-10).
- A data breakpoint's first stop says what the value changed from, read when the breakpoint is made; a coprocessor
  given another program while counted has its first count ended and the new one counted; and a run counts every
  coprocessor a machine can have (2026-12-10).

The plans this was built from were `DebuggerPlan.txt` (last changed in HCP65-IDE f8523d8), `Debugger65C64Plan.txt`
(04f4dfe), `DebuggerGapsPlan.txt` (e4c9499), `DebuggerFPlan.txt` (8788ce5) and `DebuggerFixesPlan.txt` (e874819),
in `HCP65IDE/HCP65IDE`.

## Not done

- Function calls in watch expressions (decided against, 2026-11-23).
- Writes that aren't the processor's in the X65C64 Emulator: its drive and host file commands don't stop a data
  breakpoint (decided, 2026-11-24).  In the HCP65 Emulator the kernal's, a device's DMA and other programs' writes
  do ([Data breakpoints](#data-breakpoints)).
- Dragging a selection into a Watch (Add Watch and QuickWatch take the selection instead); the Call Stack has no
  Copy and no Show External Code, and no keys (Visual Studio's Control+Alt+C is Introduce Constant here).
- A caller's variable kept in a 65C64 pseudo register unit its callee saved: the walker skips memory saves, and the
  C++ back end keeps no units across calls yet, so no compiled program has one (TestIR65Backend covers the
  records).
- A walker test on a made-up processor: the two processors' tests exercise every part of the base.
- Console input for a program the IDE starts; interrupts, timers, a kernal and processes on the X65C64 Emulator,
  which wait for a 65C64 computer.
- The time from a stop to Locals filled was worked out from the code, not measured.
- `HCP65EmulatorRef` on Windows: `HCP65Emulator.vcxproj`'s Reference|x64 configuration builds
  `x64/Reference/HCP65EmulatorRef.exe`, where the IDE's debugging checks look for it, but no Windows run of them has
  been tried.
