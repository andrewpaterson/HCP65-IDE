# Checking the IDE

The IDE is tested by running it: `HCP65-IDE/HCP65IDE/Checks/IDEChecks.py` starts it scripted, has it open a solution,
press keys, run refactorings, answer dialogs and print what it did, and checks what it printed.  There are over 800
checks, one or more for every feature on these pages.

```text
IDEChecks.py [ide executable] [-native] [-outputs <directory>] [-open <file>...] [-jobs N] [check name...]
```

| Option | Meaning |
|---|---|
| ide executable | The IDE to run.  Without it, the Release build: `HCP65IDERef` (below), then a few smoke checks on the windowed IDE. |
| `-native` | Runs every check on the IDE in a real window instead. |
| `-outputs <directory>` | Writes what each check printed to `<directory>/<check>.txt`, to compare runs, and `<directory>/times.txt`: each check's seconds and how many of them were fixed waits (`wait:<ms>`). |
| `-open <file>` | Opens a workspace, a solution, or several solutions (one `-open` each) instead of the default ModPlay workspace.  `-open user` opens whatever you had open last. |
| `-jobs N` | Runs N checks at once, each in its own IDE (one after another without it).  Checks that share a folder still run one after another. |
| check name... | Runs only those checks. |

Checks normally run on `HCP65IDERef`, the IDE drawn on a reference screen in memory: no display is needed, and nothing you
type or click can reach it.  Build it as the Reference configuration (Reference|x64 on Windows).

A check never changes what you had open: each run is given its own recent solutions, and anything that changed your
workspace's file or layout is put back when the checks end.  Most checks work on a copy of a small solution of their own,
in `Checks/Input`, so they are quick and their results don't move as other code changes.

## How a check is written

Each check is a name, the IDE's settings for it (`HCP65_IDE_*` environment variables: the solution to open, the file and
caret, the script of steps, the answers to dialogs), the lines it must print in order, and lines it mustn't (a check of
`moving.py`, shortened):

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
`building.py`, `inspections.py`, `debugger.py`, `git.py`, `claude_index.py` (the index served to Claude Code) or
`other.py`.  A `Make...Copy` fixture only that area uses goes beside its checks;
the constants and the fixtures several areas use are `IDEChecks.py`'s.  The checks run area by area.

The script's steps (`HCP65_IDE_DEBUG`, [`CIDEScript`] in `IDEScript.cpp`) move the caret, select text, run commands and
refactorings, press keys, and print the IDE's state: menus, keys, tabs, files on disk, the status line.  A dialog the IDE
shows is answered with the button named in `DIALOG_ANSWER`, and can be typed into first with `DIALOG_KEYS`.
A step the IDE can't read, a name it has no step for or an argument that isn't what the step takes prints
`Script step <step>: <what is wrong>`, and fails its check unless the check expects that line.

A check waits for what it needs, not for a time.  Each of these steps holds the script until what it names is so:

- `built`: no build is running.
- `analysed`: no Analyse Solution is waiting for the index or running, and its end is shown.
- `fixed`: no finding's fix is still being applied, and the index has the open files' edits.
- `stopped`: the debugger has stopped.
- `settled`: the debugger has stopped, and everything the debugger's windows read of the stop has come.
- `ended`: there is no debugging session.
- `profiling`: the profiled program is being counted (a driver's once the kernal has loaded it), or the session has
  gone.
- `ran`: no run configuration's tool is running.
- `searched`: no Find Duplicates search is under way.
- `indexshown`: the Indexing tab shows the end of the last indexing.
- `checked`: the active file's problems have been found for its text as it is now.
- `gitread`: git's statuses have been read and shown.
- `gitdone`: nothing the IDE is doing to a repository is still running, and git's statuses have been read and shown.
- `annotated`: every Annotate with Git Blame's blame has ended and is shown as its editor's text is now.
- `editsdone`: the edits thread has worked out the open files' edits and they have been taken back.
- `placesshown`: the usages, the Project tab's problems, the Inspection Results tab's findings and the bookmarks that
  edits moved are shown where they are now, and the findings whose fixes have been made are shown so.
- `completed`: no completion list is waiting for its parse.
- `claudedone`: no Claude request is running.
- `indexcalls:<n>`: that many calls of the index's tools have been answered, and the last answer has been sent.
- `diskfile:<name>`: the file, named from the first solution's folder, is on the disk.

`stopped` and `settled` need a debugging session.  So do the debugger's steps that wait for a stop (`stop`, `over`,
`out`, `continue`, `restart`, `toggle`, `processor:` and `thread:`).  With no session, each says so and ends at once.

A check of one of the IDE's own delays waits it out by name with `waitdelay:<name>`, which waits the IDE's constant
and a margin.  The names are `tip`, `caretusages`, `userfile`, `recent`, `navigation`, `bookmarks`, `doubleclick`
(the next press is a click of its own), `recolour` (an edited text has been given to the edits thread), and `edits`
for `EDITS_DELAY`'s.  `wait:<ms>` is left for what has nothing to wait for.

What goes on beside a long piece of work is checked by making it longer.  `ANALYSIS_DELAY` holds Analyse Solution's
first run (the index held), the step `edit:analysisdelay:<ms>` holds the next one, `BUILD_DELAY` holds an HCP65 build,
and `INDEXING_DELAY` has the workspace indexed again with each file held between being parsed and being in the index,
each for that many milliseconds, unless cancelled.  `printanalysis` says whether a run is going and whether
Analyse Solution and Build > Cancel are offered.  A check whose IDE runs past 300 s fails, timed out.

A program can be run beside the IDE.  A check's `BESIDE` is a function, called on a thread of its own once the IDE has
started, that is given the run (its environment, and `WaitForLine`, which waits until the IDE has printed a line), a
list for the lines to add after the IDE's output, and a list for what mustn't be shown, such as the index's token: the
check fails if one is in the output.  The IDE serves its index in such a run, with its file in a folder of the run's
own.  `printindexserver` says whether it does.  `claude_index.py`'s checks run `hcp65mcp` this way, as Claude Code would.

`printregistration` prints what Settings' Register with Claude Code said last, and `registerindex` registers without the
settings.  The stand-in for Claude Code takes the commands and registers nothing.

The Inspection Results tab is a results pane, so the steps that select, open and print a pane's rows
(`resultsselect:`, `resultsmenu:`, `resultstool:`, `printshownresults:`) work on it as `inspections`.  Its right side
has steps of its own:

- `edit:printinspectiondetail` prints its buttons, those that are dim marked, and the message or the report under them.
- `edit:inspectionfix` and `edit:inspectionsuppress` press the finding's fix and Suppress.
- `edit:inspectionlink:<text>` presses the link of a check's report that has that text.

`INSPECTIONS_EDITS` works Settings' Inspections page when the dialog opens: `tick:<check>`, `severity:<check>`
(the other of the two is chosen), `select:<check>` and `print`, with a `;` between them.

With `HCP65_IDE_VERIFY_REDRAW`, `HCP65_IDE_VERIFY_LAYOUT` or `HCP65_IDE_VERIFY_PRESENT` set, every paint, layout or
present is checked as well, and one that went wrong fails its check.
