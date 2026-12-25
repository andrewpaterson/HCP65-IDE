# IDE Checks

The IDE is tested by running it.  [`HCP65IDE/Checks/IDEChecks.py`] starts it scripted, has it open a solution,
press keys, run refactorings, answer dialogs and print what it did, and matches what it printed.  How to run them
and how a check is written is on [Checking the IDE](../checks.md).  This page is why they are built the way they
are: an IDE drawn into memory, a scripted run that takes no input from outside, fixtures of their own, and nothing
of the user's changed.

## Why the IDE is run, not unit tested

Most of what the IDE does is the meeting of several parts: the index, the editor, the dock, a dialog, the undo log,
the build, an emulator.  The libraries under it have their own tests (TestWindowLib, TestCppCompilerLib,
TestCppCompiler65Lib, TestIndexLib, TestBuildLib, TestGitLib and the rest); the checks test the IDE as a whole,
through what a user does and what the IDE shows.  A check is a name; the `HCP65_IDE_*` variables that set the run
up; the lines it must print, in order; and lines it mustn't.  Matching printed lines rather than pictures keeps a
check's meaning readable and its failure explained: the last 40 lines of what the IDE printed come with it.

## HCP65IDERef: the IDE drawn into memory

The checks run on `HCP65IDERef` ([`HCP65IDERef.cpp`]): the same IDE, its window on WinRefLib's reference
screen instead of X11 or Windows (see
[Backends](../../libraries/windowlib/backends.md#reference-screen-winreflib)).  The three programs,
`HCP65IDE_Windows.cpp` (Windows), `HCP65IDE_Linux.cpp` (X11) and `HCP65IDERef.cpp`, only make their window factory and
native input and call the shared [`StartIDE`], [`RunIDE`] and [`StopIDE`] ([`IDEMain.cpp`]); the CMake
build makes them from one library, `HCP65IDELib`, and the Visual Studio solution has a Reference|x64 configuration
for it.  `HCP65IDERef`'s `main` is `__cdecl`, so Reference|x64 builds on Windows and the checks run there with no
window too.  So the checks:

- need no display, and nothing the person at the machine types or clicks can reach them;
- run beside the user's own IDE, or a second run of the checks, without fighting over the focus;
- see the reference screen's input devices ([`CWinRefInput`]: the standard keyboard and mouse, never pressed), as a
  real platform has them, rather than a program with no native input guarding against that everywhere;
- can check every present against what was drawn (`HCP65_IDE_VERIFY_PRESENT`), as well as every partial paint and
  every layout (`HCP65_IDE_VERIFY_REDRAW`, `HCP65_IDE_VERIFY_LAYOUT`), failing the check that showed one.

The reference windows wait for something to be due, as a real window does, unless `HCP65_IDE_CONTINUOUS` says to
paint continuously.  With `HCP65_IDE_VULKAN` their canvases are on a Vulkan device
([`CVulkanRefWindowFactory`]), read back to the reference screen, and a run with no device fails.  Every check passes
that way too (2026-12-07), once Move Class stopped unloading the units the code model had freed, though with eight
IDEs sharing the GPU `usages-thousands-open` can miss its time limits (alone it paints in 15 ms).
The windowed IDE isn't left untested: unless checks are named, a few smoke checks
(`NATIVE_SMOKE`, `explorer`) run on it too, and `-native` runs them all on it.  Run both ways, every check's output
was the same (2026-11-13), once an X11 window reported its creation size before it was shown: one check had found
it reporting 0 by 0 there.

## A scripted run

A variable the IDE's table of script variables (`gasIDEScriptVariables` in [`IDEScript.cpp`], asked by
[`IsIDEScriptedRun`]) marks as scripting a run makes it scripted.  The others ([Variables](#variables)) name a file or
a program, change what a script step does or change how a run is checked, and don't drive a run alone.  The variables the features read (a dialog's
edits, Clean Up's, the recent file's, the system program) are read once by the script, [`SIDEScriptVariables`]
([`CIDEScript::GetVariables`]).  A scripted run:

- has the platform's keyboard and mouse but takes no input from them: what is typed while its window has the focus
  would go into the files it edits, and a check saves them;
- has a script keyboard instead ([`CIDEScript::PressKey`]: the steps `press:`, `release:` and `tap:`), whose keys
  reach the window through the component input as a real keyboard's do, so a check of keyboard handling goes the
  real way (the `keys:` and `key:` steps run the bound command directly, and lay the window out after);
- keeps its window active whatever has the platform's focus ([`CWindow::SetKeepsActive`]): another program's window
  coming to the front mustn't make it ignore its script, as an inactive window would;
- has a clipboard of its own ([`CClipboard::SetDetached`]): its copies mustn't replace the person's, nor theirs
  land in the checks' clipboard history;
- reads none of the user's keymap or settings unless a variable names a file, and saves no layout or open solution
  unless `HCP65_IDE_SAVE_LAYOUT` says to ([`CIDEContent::SetKeepSettings`]);
- ends itself with `HCP65_IDE_SNAPSHOT`: the window is saved as a PNG that many ticks after the script has finished
  (waiting while the debugger's script or Claude is still running) and closed ([`CIDEWindowTick::SetSnapshot`]).
  IDEChecks.py sets it, three ticks, for every run.

### Variables

Every variable the IDE reads, each `HCP65_IDE_` and the name here; a check gives its name alone.  Those marked *yes*
script a run by themselves.  The check `variables-listed` fails if the IDE reads one that isn't here, or this lists one
it doesn't read, so a new one is written down when it is added.

| What is opened, at the start | Scripts | Does |
|---|---|---|
| `#!text ADD` | yes | Another solution opened beside the one given, as File, Add Solution. |
| `#!text STARTUP_PROJECT` | yes | `#!text <solution>:<project>`: a project made its solution's startup project, the solution by its place from 0.  Each solution's is printed. |
| `#!text CONFIGURATION` | yes | The build configuration chosen. |
| `#!text OPEN` | yes | Files opened, a comma separated list, each in a tab. |
| `#!text DOCK` | yes | Tool windows moved, a comma separated list: `#!text <action>:<pane ID>`, `#!text size:<pane ID>:<pixels>` or `#!text reset`. |
| `#!text CARET` | yes | `#!text <line>:<column>`, from 1: where the caret goes. |
| `#!text TYPE` | yes | Text typed at the caret. |
| `#!text WAIT_INDEX` | yes | The indexing is finished before the files are opened. |
| `#!text RECENT` | yes | The file the recent solutions are read from and kept in. |
| `#!text SETTINGS` | no | The settings file, in the user's place. |
| `#!text KEYMAP` | no | The keymap file, in the user's place. |
| `#!text SAVE_LAYOUT` | no | A scripted run saves its layout and open solution after all. |
| `#!text WINDOW_SIZE` | no | The window's size, `#!text 1920x1080`; 1280 by 800 without it. |

| What is done | Scripts | Does |
|---|---|---|
| `#!text DEBUG` | yes | The script: the debugger's commands and the IDE's, a comma separated list (Steps, below). |
| `#!text EDIT` | yes | The editor's and the tool windows' steps, a comma separated list (Steps, below). |
| `#!text GOTO` | yes | `#!text <tab>:<pattern>`: Go to's best results printed, and the first opened. |
| `#!text FIND` | yes | `#!text <scope>:<options>:<text>`: Find in Files' first results printed, and the first opened. |
| `#!text FIND_DIRECTORY` | no | The directory of a search in a directory. |
| `#!text FIND_MASK` | yes | Find in Files' file mask. |
| `#!text FIND_REPLACE` | yes | What Replace in Files replaces with; `#!text FIND` is a Replace in Files with it. |
| `#!text CHANGE` | yes | The git change at a line shown, as a click on its change bar does; `#!text ,rollback` or `#!text ,diff` after the line presses that button. |
| `#!text DEFINITION` | yes | Go to Definition at the caret. |
| `#!text LISTING` | yes | A line of the selected file, from 1, whose code is shown once it is built. |
| `#!text BUILD` | yes | The solution built. |
| `#!text CLAUDE` | yes | A request sent to Claude Code. |
| `#!text CLAUDE_EXECUTABLE` | yes | The program run in Claude Code's place. |
| `#!text CLEANUP` | no | `#!text all` ticks every box of Clean Up; whatever it is, each box is printed. |

| Dialogs | Scripts | Does |
|---|---|---|
| `#!text DIALOG_KEYS` | yes | The keys typed into a dialog, a comma separated list; those of one dialog and the next are parted by a vertical bar. |
| `#!text DIALOG_ANSWER` | yes | The button a dialog is answered with, by its caption; Cancel without it. |
| `#!text DIALOG_SNAPSHOT` | yes | The PNG a dialog is saved to. |
| `#!text DIALOG_SNAPSHOT_TITLE` | yes | Only a dialog whose title starts with this is saved. |
| `#!text SETTINGS_PAGE` | no | The page Settings opens on, by its title. |
| `#!text KEYMAP_EDITS` | yes | What is done on Settings' Keymap page. |
| `#!text TEMPLATE_EDITS` | no | On its File Templates page. |
| `#!text DUPLICATES_EDITS` | no | On its Duplicates page. |
| `#!text REFACTORING_EDITS` | no | On its Refactoring page. |
| `#!text INDEXING_EDITS` | no | On its Indexing page. |
| `#!text GIT_EDITS` | no | On its Git page. |
| `#!text SOLUTION_EDITS` | no | On its Solution page. |
| `#!text CLAUDE_EDITS` | yes | On its Claude page. |
| `#!text EDITOR_EDITS` | yes | On its Editor page. |
| `#!text TODO_EDITS` | yes | On its TODO page. |
| `#!text INSPECTIONS_EDITS` | yes | On its Inspections page. |
| `#!text BUILD_EDITS` | yes | What is done in Edit Build Configurations. |
| `#!text RUN_EDITS` | yes | In the run configurations' dialog. |
| `#!text NEW_PROJECT_EDITS` | yes | In New Project. |
| `#!text SIGNATURE_EDITS` | yes | In Change Signature. |

| What is held back, or stood in for | Scripts | Does |
|---|---|---|
| `#!text EDITS_DELAY` | yes | Milliseconds the edits thread waits before each start. |
| `#!text EDITS_ON_WORKERS` | yes | More edited files than this are parsed on worker threads. |
| `#!text INDEXING_DELAY` | yes | Milliseconds each parsed file waits before it is in the index. |
| `#!text ANALYSIS_DELAY` | yes | Milliseconds Analyse Solution's first run waits, the index held. |
| `#!text BUILD_DELAY` | yes | Milliseconds an HCP65 build waits before it compiles. |
| `#!text SYSTEM_ROOT` | yes | The folder the system's headers are looked for in, in place of the root. |
| `#!text SYSTEM_OPEN` | no | The program Open with System Program runs. |
| `#!text EMULATOR` | no | The emulator an HCP65C816 program runs in. |
| `#!text 65C64_EMULATOR` | no | An HCP65C64 program's. |
| `#!text SFT_EMULATOR` | no | An SFT65C816 program's. |
| `#!text DEBUG_VERSION` | no | The debug protocol's version the debugger says it speaks, to check an emulator that refuses it. |
| `#!text INDEX_FOLDER` | no | The folder the running IDE's index file goes in: a scripted run serves its index only with this. |
| `#!text INDEX` | no | The one index file to use.  Not for checking: the IDE sets it for the Claude Code it starts. |

| What is saved, checked or timed | Scripts | Does |
|---|---|---|
| `#!text SNAPSHOT` | yes | The PNG the window is saved to, after which the IDE closes. |
| `#!text SNAPSHOT_TICKS` | yes | The ticks after the script before it is saved, 30 without it. |
| `#!text SNAPSHOT_PART` | yes | The parts of the window saved, joined by `#!text +`; all of it without this. |
| `#!text VERIFY_REDRAW` | no | Every partial paint checked against drawing all of the window. |
| `#!text VERIFY_LAYOUT` | no | The window laid out at every paint, and anything that moved without being asked to reported. |
| `#!text VERIFY_PRESENT` | no | Every present of the reference screen checked against what was drawn. |
| `#!text STEP_TIMES` | no | Each step prints how long it took. |
| `#!text PRESENT_HASH` | no | The file every present is hashed to. |
| `#!text PRESENT_HASH_AREA` | no | `#!text screen` hashes the whole screen. |
| `#!text FRAMES` | no | The folder the windows' frames are saved in, as PNGs. |
| `#!text FRAME_INTERVAL` | no | Every how many frames one is saved. |
| `#!text CONTINUOUS` | no | Paints without waiting for something to be due. |
| `#!text VULKAN` | no | The windows' canvases are on a Vulkan device. |

### Pictures

The pictures in the IDE's pages are scripted runs too, drawn by `Checks/IDEImages.py` from `Checks/Input/Pictures`
(the site's build draws the missing ones).  Two variables are set only by them:

- `#!text HCP65_IDE_WINDOW_SIZE` makes the window 1920 by 1080.  The checks keep 1280 by 800, as what they scroll to
  depends on it.
- `#!text HCP65_IDE_SNAPSHOT_PART` saves only the part of the window that shows the feature, with a margin
  ([`CIDEScript::SaveSnapshot`]).  A part is a tool window by its pane's ID, the editor, some of its lines, the open
  popup, the menu bar or the toolbar, or several of them together ([`CIDEScript::FindSnapshotPart`]).  Each can be
  cut to a size from its top left where it is larger than what it shows ([`CIDEScript::FindSnapshotPartSized`]).
  The parts are named rather than measured, so a picture still shows its feature after the layout changes.

A dialog's picture is its own window (`#!text HCP65_IDE_DIALOG_SNAPSHOT`).  It is saved once its keys have run
(`#!text HCP65_IDE_DIALOG_KEYS`: a name typed, members ticked) and it has been painted again, just before it is
answered.  A refactoring's after picture is that dialog answered OK, so the two agree.  A dialog opened from
another, as the merge tool is from the Conflicts dialog, is chosen by how its title starts
(`#!text HCP65_IDE_DIALOG_SNAPSHOT_TITLE`).

Some pictures need the IDE opened to a place first:

- A settings page's picture opens Settings on that page (`#!text HCP65_IDE_SETTINGS_PAGE`).
- The Refactor menu's picture opens the editor's right-click menu and that submenu (`contextsubmenu:Refactor`).
- A tool window's picture makes its group taller than the bottom's 180 pixels with the dock move
  `size:<pane>:<pixels>` ([`CIDEScript::RunDockSize`]).

The snapshot's countdown is in ticks, which come faster than the frame rate paints.  So each tick lays out a window
whose layout changed (a preview's centring, posted to the next tick, waits for its size), and the window is painted
once more before it is saved.

### Steps

[`CIDEScript`] runs the steps (`HCP65_IDE_EDIT`, and the IDE's commands in `HCP65_IDE_DEBUG`).  Each step is a row
of a table: its name (whole, or a prefix an argument follows), whether it needs a file open, and the function that
runs it.  A command, too, comes on a tick, so a window whose layout has changed is laid out before it runs
([`CIDEDebugging::RunPostedCommand`]), as a person's next key comes after a paint.  The IDE's commands are
[`CIDEScript::FindCommandStep`]'s.  `HCP65_IDE_EDIT`'s steps are
[`CIDEScript::FindEditStep`]'s: the editor's, the usages', the output tabs' and the rest in turn, with their
functions in a file for each (`IDEScriptCommands.cpp`, `IDEScriptEdit.cpp`, `IDEScriptUsages.cpp`,
`IDEScriptOutput.cpp`, `IDEScriptView.cpp`).  A step that needs a file open, given with none, is looked for further
on; if no other row has it, it does nothing.

Each name has a function of its own.  It is given the step's argument (what follows a prefix, empty after a whole
name) and the active tab, never the whole step.  The names a feature has share a worker (`EditPullup` and
`EditPushdown` both call [`CIDEScript::MoveMembersStep`]), so no function tells names apart by reading the step's
letters.  The debugger's commands are [`CIDEDebugging::SetDebugScript`]'s: a table of steps with a function each,
its windows' among them ([`CIDEDebugging::FindDebugStep`]), given their argument the same way.  So each part's
script lives beside the part.

With `HCP65_IDE_STEP_TIMES` each step of `HCP65_IDE_EDIT` and each command prints how long it took
(`Step time: <microseconds> <step>`, [`CIDEScript::PrintStepTime`]), to measure a feature before and after a change
to it.

A step that no table has, or whose argument isn't what it takes (a place that isn't `<line>:<column>`), prints
`Script step <step>: <what is wrong>` ([`CIDEScript::SayScriptStepProblem`]).  A check fails on that line unless it
expects it, so a mistyped step isn't passed over in silence or left waiting for a stop that never comes.  The
debugger's steps with too few parts say `Debug script: [...] isn't ...` the same way.

A dialog the IDE shows is watched ([`CIDEScript::WatchDialog`]), so no feature asks for it.  The script is the
watcher of the content's dialog look, [`SDialogLook`], which [`CDialog::Show`] tells as each dialog is shown and
once it has closed.  A dialog shown over another is watched until it closes, and then the one under it again.
`HCP65_IDE_DIALOG_KEYS` are typed into the dialog, and then it is answered by the caption of the button named in
`HCP65_IDE_DIALOG_ANSWER`.  When the keys posted calls to the dialog's window (a button that opens a chooser), it is
answered once those have run, and what has its focus is printed again then.  A key that starts `#!text merge:` is a
step in the merge tool ([`CIDEMergeTool::ScriptStep`]): a change taken, the result typed into, an undo, a key for
the change at the caret.

Printing is the script's job too: menus, keys, tabs, files on disk, the status line, the Call Stack and each
debugger window.

Every check forbids the lines [`CWindow::ShowModal`] logs for a dialog shown while the window is handling input
("was shown from input to") or ticking ("was shown from a tick of"), as a dialog must be shown from a posted call
([`CWindow::Post`]): ticks go on while Windows drags the window's frame.  The checks' own input comes through the
window's input functions as a person's does, so a dialog a check's key or click would show from input fails that
check.  `HCP65_IDE_DEBUG`'s steps are run from the window's tick, a step at a poll, so the IDE's commands among
them are posted ([`CIDEDebugging::RunPostedCommand`]), and the step after one waits for the poll after it runs, as it
did when the command ran from the poll.

## Where the checks are

`IDEChecks.py` is the runner, its options, the constants and the fixtures several areas use.  The checks are in
`Checks/IDEChecksAreas`, a module for each area of the IDE (the refactorings that move, rename, introduce and the
rest; navigation; usages; the editor; building and running; the debugger; and the rest), each with its `CHECKS` and
the `Make...Copy` fixtures only it uses; `IDEChecks.CHECKS` is them joined, so a run goes area by area.  They were one
list of 7,000 lines, and what a check used was thousands of lines from it.  The areas take the constants and shared
fixtures with `from IDEChecks import *`; run as a program, `IDEChecks.py` puts itself in `sys.modules` as `IDEChecks`
before importing them, so they use it, not a second copy of it.  Each check runs in a process of its own on copies of
its own, so the order they run in doesn't matter: the split was checked by comparing the list before and after (the
same names, variables, and expected and forbidden lines) and by a full run.

`-jobs N` runs N checks at once, each its own IDE.  N is 1 unless given, so a run without it is one check after
another.  Because the checks are apart already, little had to change.  Each run gets its own snapshot file and its
own copy of the recent solutions it is given (`RecentForRun`).  The IDE writes that file as it opens and closes
solutions.  In one run with twelve jobs an IDE read it while another was writing it, opened nothing and wrote that
back, so every later check on the default workspace opened nothing.

Some checks share a folder, so they run one after another in a lane (`Lane`):

- The checks that build and debug the run's one copy of `Input/Debugging` have a lane for each of its folders
  (`Debugging`, `Debugging65C64`, `DebuggingDriver`, `DebuggingThreads`, `DebuggingSFT`).  Each lane's start empties
  only its own folder (`CleanDebugging` takes the folders).
- A check that makes something first (its `PREPARE` function) is in that function's lane: the two TestBaseLib checks
  share their copy, so they have a lane.

The lanes start first, the longest first, beside the others.  The report is in the checks' order, and the kernal's
breakpoints file is tidied once at the end.  Workers don't need their own copies of ModPlay and Kernal or their own
settings folders: a scripted run writes none of them (`WATCHED`), and nothing in them changed in the trial runs.

An IDE still running after `RUN_LIMIT` seconds (300) is stopped, and when it ends, by itself or stopped, everything it
started is stopped too (`RunLimited`: a job object on Windows that the IDE is put in as it starts, its process group
on Linux), and what it printed is waited for for ten seconds at most.  Python's own
time limit killed the IDE alone and then waited for its output pipes without one; an emulator the IDE had started
had them, inherited, and kept running, so on 13 December 2026 a run waited an hour each on three checks.  The
emulator also held the lane's card open, so the debugging checks after it found no debugging session, and their
emulators, never attached to, never closed either.  So the IDE starts its emulator to end with it
([`CProcess::SetEndsWithThis`]), however it ends; `IDEImages.py` runs its IDEs with `RunLimited` too.

A stopped IDE's output is only what it had flushed, and the scripted waits (`stopped`, `ended`, `built`) print
nothing, so on 18 December 2026 debug-data-tip timed out among twelve lanes with no output at all and passed in
the next three runs.  A step of `HCP65_IDE_DEBUG` that has waited two minutes says so, once, flushed:
`Script: still waiting at <step> after 120 s.` ([`CIDEDebugging::SayDebugStepWaiting`]), so the next run that
hangs shows where.

On 6 December 2026 (712 checks, Release x64, with other sessions' runs on the machine), one after another took
602–712 s and twelve at once about 170 s (sixteen no faster), with the same verdicts in the same order.  The IDEs
index with threads of their own, so the checks' summed time grows as more run at once (465 s alone, about 1,800 s
twelve at once).  The machine's cores are the limit, not the number of jobs.

## Fixtures, and the user's files

A check works on a solution of its own wherever it can: the small solutions in `Checks/Input` (one per refactoring
and feature: `Calculator`, `Navigation`, `RenameFile`, `Debugging`: 47 in all), each copied into a temporary folder
for the run by its `Make...Copy` function, so a check can save, rename and build without touching the repository
and its results don't move as other code changes.  Opening all of BaseLib for the checks that only look at its
calculator files was 90% of each one's time; they open `Checks/Input/Calculator`, a project of just those files.
Checks about indexing at a real program's scale still open the user's ModPlay workspace, the default.

Nothing of the user's may change.  Each run is given recent solutions of its own (`HCP65_IDE_RECENT`); the files a
check edits without saving and the user's own files a scripted run mustn't write (`WATCHED`) are hashed before and
after each run, and a change fails the check; the user's recent solutions, workspace and layout (`RESTORED`) are
put back at the end if anything changed them.

The debugger's checks build `Checks/Input/Debugging` (a class, a recursive function, an array, a `char*`, an enum
and a float) for each processor and debug it in its emulator:

- the W65C816's in `HCP65EmulatorRef`, the HCP65 Emulator drawn into memory, as the startup program of a sparse copy
  of TestHCP65Lib's boot card (so TestHCP65Lib must have run);
- the 65C64's in the X65C64 Emulator, a console program.

A solution of its own, `Checks/Input/DebuggingSFT`, is built for the SFT65C816 and debugged in `SFTEmulatorRef`,
SFT65's emulator drawn into memory, which the IDE starts as that platform's emulator when the run configuration
names none.

Each run works on a copy of its own beside `Input`, so two runs side by side don't empty each other's build.  Each
run starts from nothing: no build, and no saved breakpoints or watches.  A saved `.hcp65user` would turn a breakpoint
the script sets off again.  A scripted run writes no `.hcp65user` unless it keeps its settings
(`HCP65_IDE_SAVE_LAYOUT`); the checks that read one back set it.

The checks are written once, `DebuggingChecks(P)`, with what differs between the processors (the solution, the
emulator, how a pointer and an address print) in a table, and run on both.  See [Debugger](debugger.md).

Two checks run TestBaseLib on the HCP65: a copy of its solution beside it in CommonLibraries
(`Tests/IDEChecks-<process>`, so its paths up to the libraries, HCP65 and the base card hold), whose `main` runs
TestDate only, built with its own run configuration and card.  One runs it without the debugger and reads the totals
in the Run tab; the other stops at a breakpoint in the test, in a program INIT started rather than the debugger.  The
copy is made just before the check (it is a folder in another repository) and goes when the run ends; the whole
project builds for the W65C816 in about 10 seconds.

The Claude tab's checks run a stand-in for Claude Code (`Checks/Input/Claude/claude`, given by
`HCP65_IDE_CLAUDE_EXECUTABLE`), so they cost nothing and need no account.

## Real input

A scripted run takes no native input, so what only real input can test (dragging a docked pane, a press in a
component's empty box) is tried on the unscripted IDE in an X server of its own, Xephyr, driven through XTest:
nothing reaches the user's desktop, and nothing on it reaches the IDE.  It is never tried on the user's display.  It
is a recipe, not a check (`HCP65-IDE/CLAUDE.md`): the script keyboard
covers most keyboard bugs, and found the editor's Control+End not scrolling that way (2026-11-12).

## Not done

- On Windows the checks run through `Checks/runchecks.py`, which takes the CRs off the IDE's lines, and the debugger's
  checks there use `HCP65EmulatorRef.exe`, which `HCP65Emulator.vcxproj`'s Reference|x64 configuration builds.  The
  last full run recorded there (`NextIDEWork.txt`, 2026-12-10) had debug-coprocessor failing every time: its
  Processors window showed `Main: $01:5C38` without host.exe's function.
- Whether the Windows window, like X11's before its fix, reports no size before it is shown: noted to check on
  Windows (2026-11-13), and nothing records that it was.
