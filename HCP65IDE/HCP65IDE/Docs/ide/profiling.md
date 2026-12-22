# Profiling

Profile (in the Debug menu, or the toolbar's stopwatch) runs the chosen run configuration's program in its emulator,
as Start Debugging does, and the emulator counts where the program spends its time: each function's calls and
cycles; each source line's cycles and entries; and the calls by the path of functions that made them.  Only the
program's own code is counted.  On the HCP65 that is its process, not the kernal it calls or the other programs.
A kernal's configuration counts the kernal's code wherever it runs, and a driver's configuration counts the
driver's code where the kernal loaded it, under whatever program the run configuration runs.  The program runs on
the whole emulated machine, devices and all, a little slower than unprofiled.

A profiled run takes no breakpoints and ends with the program: when its process ends, or when it stops the processor
(a 65C64 program).  Stop Debugging ends it early, keeping what was counted; a kernal's or a driver's run ends only
that way.  What it counted is added to the configuration's profile, the file beside the startup project that a
W65C816 build [reads](../compiler/building.md#the-programs-profile): `<project>.<configuration>.profile`
(`HCP65ModPlay.Release-HCP65C816.profile`).  The Build tab says which file it adds to, and the status line when it
was written.  Each run adds to it, so a profile can hold many runs; a function whose code has changed since it was
measured has its counts started again from that run.  Clear Profile deletes the file.

A host that loads coprocessor programs is profiled with them: each coprocessor program on the run configuration's
card (a solution of the workspace) is counted on each coprocessor given it, from when it is given it, and its counts
are added to its own project's profile (`Cubes.Debug-HCP65C816.profile` beside `Cubes.vcxproj`), the host's to the
host's.  A program loaded again, or on another coprocessor, adds to the same file.  The Build tab names every file it
adds to, and the status line every one written.

Profile builds the configuration first, as IntelliJ IDEA's does (Start Debugging doesn't), and runs it only if the
build succeeds: a profile is always of the code the editors show.  It needs the files the build writes beside the
program, its debug info and its map, and a driver must be on the run configuration's card for the kernal to load.

## The Profiler

When a profiled run ends, the **Profiler** tool window shows the configuration's profile, as IntelliJ IDEA's opens
on what its profiler recorded; Show Profile (in the Debug menu) shows it at any time.  It is a tool window as the
others are, in the View menu and on its side's stripe.  A box above its tabs has the profiles the run wrote, the
startup program's first and shown; choosing another shows that one, and the gutters follow it.  It has two tabs:

- **Functions**: each function the profile measured, with its own cycles (its lines' code and the runtime routines
  they called), its total cycles (with everything it called) and its calls, the most own cycles first.  Its context
  menu sorts it by any column.
- **Call Tree**: the calls by the path of functions that made them, from the program's start: each node's total and
  own cycles and its calls, its children the most cycles first, open down the hottest path.  A function that calls
  itself is one node, its inner calls counted there.

A double click (or Enter) on a function goes to the first line of it that was measured.  While the Profiler is
open, each editor shows its lines' cycles in the gutter, after the line numbers: the code of every function on the
line added up, shown as it is below 10,000 (`1234`), in thousands below 10 million (`34k`) and in millions above
(`56M`).  When the Profiler is closed, they go.  A function is shown by the C++ name its label stands for: `Sum`,
[`CCounter::Add`].

The profile is the [profile file](../compiler/reference/listings.md#the-profile-file), so the Profiler shows one the
Lib65 suites' runner wrote just as well.
