# Checking the IDE

The IDE is tested by running it: `HCP65-IDE/HCP65IDE/Checks/IDEChecks.py` starts it scripted, has it open a solution,
press keys, run refactorings, answer dialogs and print what it did, and checks what it printed.  There are over 380
checks, one or more for every feature on these pages.

```text
IDEChecks.py [ide executable] [-native] [-outputs <directory>] [-open <file>...] [check name...]
```

| Option | Meaning |
|---|---|
| ide executable | The IDE to run.  Without it, the Release build: `HCP65IDERef` (below), then a few smoke checks on the windowed IDE. |
| `-native` | Runs every check on the IDE in a real window instead. |
| `-outputs <directory>` | Writes what each check printed to `<directory>/<check>.txt`, to compare runs, and `<directory>/times.txt`: each check's seconds and how many of them were fixed waits (`wait:<ms>`). |
| `-open <file>` | Opens a workspace, a solution, or several solutions (one `-open` each) instead of the default ModPlay workspace.  `-open user` opens whatever you had open last. |
| check name... | Runs only those checks. |

Checks normally run on `HCP65IDERef`, the IDE drawn on a reference screen in memory: no display is needed, and nothing you
type or click can reach it.  Build it as the Reference configuration (Reference|x64 on Windows).

A check never changes what you had open: each run is given its own recent solutions, and anything that changed your
workspace's file or layout is put back when the checks end.  Most checks work on a copy of a small solution of their own,
in `Checks/Input`, so they are quick and their results don't move as other code changes.

## How a check is written

Each check is a name, the IDE's settings for it (`HCP65_IDE_*` environment variables: the solution to open, the file and
caret, the script of steps, the answers to dialogs), the lines it must print in order, and lines it mustn't:

```python
('move-namespace-function', dict(MakeNamespacesCopy(), **{
	'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
	'DEBUG': 'edit:renamesearch:---s,edit:caret:21:10,edit:movetonamespace:Shapes,printdisklines:Shapes.h'}),
	[r'^Move to Namespace status: Moved Geometry::Area to Shapes: 1 use; 1 label in assembly changed\.$',
	 r'^24\|\tGeometry::TLength\tArea\(Geometry::CPoint\* pcPoint\);$'],
	[r'Problems Detected']),
```

A check goes in its area's list, `CHECKS`, in `Checks/IDEChecksAreas`: `moving.py`, `renaming.py`, `introducing.py`
(Introduce, Extract, Inline), `refactoring.py` (the other refactorings), `navigation.py`, `usages.py`, `editor.py`,
`building.py`, `debugger.py` or `other.py`.  A `Make...Copy` fixture only that area uses goes beside its checks; the
constants and the fixtures several areas use are `IDEChecks.py`'s.  The checks run area by area.

The script's steps (`HCP65_IDE_DEBUG`, [`CIDEScript`] in `IDEScript.cpp`) move the caret, select text, run commands and
refactorings, press keys, and print the IDE's state: menus, keys, tabs, files on disk, the status line.  A dialog the IDE
shows is answered with the button named in `DIALOG_ANSWER`, and can be typed into first with `DIALOG_KEYS`.
A step the IDE can't read, a name it has no step for or an argument that isn't what the step takes prints
`Script step <step>: <what is wrong>`, and fails its check unless the check expects that line.

A check waits for what it needs, not for a time: `built` (no build running), `analysed` (no Analyse Solution
waiting for the index or running, its end shown), `stopped` (the debugger stopped),
`settled` (stopped, with everything the debugger's windows read of the stop come), `ended` (no debugging session),
`profiling` (the profiled program is being counted: a driver's once the kernal has loaded it),
`ran` (no run configuration's tool running), `searched` (no Find Duplicates search under way), `indexshown` (the
Indexing tab shows the end of the last indexing), `checked` (the active file's problems found for its text as it is
now), `gitread` (git's statuses read and shown), `editsdone` (the open files' edits worked out by the edits thread
and taken back), `placesshown` (usages, the Project tab's problems and bookmarks that edits moved shown where they
are now), `completed` (no completion list waiting for its parse), `claudedone` (no Claude request running)
and `diskfile:<name>` (the file, named from the first solution's folder, on the disk) each hold the script until that
is so.  `stopped` and `settled`, and the debugger's steps that wait for a stop (`stop`, `over`, `out`, `continue`, `restart`,
`toggle`), with no debugging session to stop say so and end at once.  A check of one of the IDE's own delays waits it
out by name with `waitdelay:<name>` (`tip`, `caretusages`, `userfile`, `recent`, `navigation`, `bookmarks`,
`doubleclick` (the next press a click of its own), `recolour` (an edited text given to the edits thread), or `edits` for
`EDITS_DELAY`'s), which waits the IDE's constant and a margin.  `wait:<ms>` is left for what has nothing to wait
for.  What goes on beside a long piece of work is checked by making it longer: `ANALYSIS_DELAY` holds Analyse Solution's
first run (the index held) and `BUILD_DELAY` an HCP65 build, each that many milliseconds, unless cancelled;
`printanalysis` says whether a run is going and whether Analyse Solution and Build > Cancel are offered.  A check whose
IDE runs past 300 s fails, timed out.

With `HCP65_IDE_VERIFY_REDRAW`, `HCP65_IDE_VERIFY_LAYOUT` or `HCP65_IDE_VERIFY_PRESENT` set, every paint, layout or
present is checked as well, and one that went wrong fails its check.
