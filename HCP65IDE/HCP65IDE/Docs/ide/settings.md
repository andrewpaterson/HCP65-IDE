# Settings and Keys

File, Settings... (Ctrl+Alt+S) has ten pages: **Keymap**, [File and Code
Templates](templates.md#templates), **Find Duplicates**, **Refactoring**, **Solution**,
[Claude](claude-tab.md), **Editor**, **TODO**, **Inspections**, **Indexing** and **Git**.  What OK changes applies straight
away, but for Indexing's.

## Keymap

The Keymap page lists every command of the IDE in the groups you know them by (File, Edit, Navigate,
Refactor, Build, Debug, Solution Explorer, Editor Actions...), each with its keys, as IntelliJ IDEA's does.
Type in its filter to find one.  The buttons beside the list:

| Button | What it does |
|---|---|
| Add Shortcut... | Opens **Add Shortcut**: press the keys you want for the selected command.  It says where they work ("Everywhere", or the editor) and what giving them to the command would mean (another command losing them, say).  OK isn't allowed for keys that can't be given. |
| Remove | Takes the selected keys away from the command. |
| Reset | Gives the command its own keys back. |
| Reset All | Gives every command its own keys back. |

- A key belongs to one command: giving it to another moves it, and the first loses it.
- Keys that type a character can't be given to a command.
- A command that works everywhere can't take the keys a dialog or a text field needs.

Only the keys you change are kept, in `Keymap.xml` in your settings directory, so a new version of the
IDE's own keys still reaches every command you haven't changed.

![Settings' Keymap page: the commands in their groups with their keys, the filter, and the Add Shortcut, Remove, Reset and Reset All buttons](images/settings.png)

## Find Duplicates

The smallest run of a function's statements that [Find Duplicates](navigation.md#find-duplicates)
lists: **Statements** (counting those inside an `if` or a loop, 3 to begin with) and **Tokens** (20).  Both
must be reached.  A function's whole body written elsewhere is always listed.  **Literals may differ** is
what the Find Duplicates dialog's tick starts as.

## Refactoring

**Units checked** is how many units, of those that include a header, [Optimise
#includes](refactoring/includes.md) checks the header's change in, the nearest first: 20 to begin with, 0 for all
of them.  More is slower and surer.

## Solution

The settings of a solution, shared by everyone who opens it: they are kept in `<solution>.hcp65solution` beside its
`.sln`, to be committed with it (a project opened alone has `<project>.hcp65solution`).  The drop-down chooses which of
the open solutions, the startup solution first.

- **Test data, left as it is**: the files [Optimise #includes](refactoring/includes.md#left-alone) and the
  IncludeHygiene inspection leave alone, as a test reads them.
- **Exported headers**: the headers whose `#include`s are what they give the files that include them.
- **#includes found needed**: the `#include`s [Optimise #includes](refactoring/includes.md#left-alone) found a
  file doesn't compile without, though nothing the file names comes from them.  The command writes this list
  itself, each time it runs on a file, and the IncludeHygiene inspection doesn't report what is in it.  Each entry
  is `File>Include` (`Sink.cpp>Units.h`: the file, relative to the solution's folder, then the `#include` as the
  file writes it), `;` between.  It is shown so that you can take an entry out, and have the inspection report
  that `#include` again, or put one in by hand.

The first two are lists of files, `;` between, relative to the solution's folder; see [Left
alone](refactoring/includes.md#left-alone).  OK writes the file of each solution whose settings changed.

## Editor

Three ticks for what the editor shows, all on to begin with: **Show breadcrumbs** (what the caret is in,
under the code), **Show sticky lines** (the first lines of what the top of the view is in, kept over the
code) and **Show what a name is when the pointer rests on it** (the tool tip over a name).  See
[Moving in a file](navigation.md#breadcrumbs) and [What a name is](navigation.md#what-a-name-is).

- **Repeat held keys** (on to begin with): a held key repeats its move of the caret; Page Up and Page
  Down; deleting; and typing.  **Held before repeating (milliseconds)** is how long it is held first (500,
  from 100 to 2000), and **Repeats a second** how fast it then goes (30, from 1 to 60).
- **Code font size (pixels)** (13, from 8 to 32) and **Change the font size with Control+Mouse Wheel**
  (on to begin with): see [Font size](editor.md#font-size).
- **Scroll a page's preview with its editor, and its editor with its preview** (on to begin with): see
  [Preview](documentation.md#preview).

## TODO

The patterns the [TODO tool window](navigation.md#todo) and the editor look for in comments, one a
line, each a [regular expression](navigation.md#regular-expressions) whatever its case: `\bTODO\b` and
`\bFIXME\b` to begin with.  The page says which line isn't a regular expression; OK keeps the others
(and all of them gone keeps the patterns there were).  The editors are coloured with them at once.

## Inspections

Every check of [Analyse Solution](analysis.md), by name, with a tick for one that is on and its severity, Warning or
For review, which you choose from the list in its cell; what the selected check finds, and what to do about it, is
shown under the list.  OK writes what you changed to the [`.inspections` file](analysis.md#turning-a-check-off) at the
root of the first solution's git repository (its own folder if it is in none), and keeps that file's comments.
Choosing [the severity the check is built with](analysis.md#changing-a-checks-severity) takes its line out of the file.
The findings already listed stay as they are until the next run.

![Settings' Inspections page: the checks with their ticks and severities, and under them what the selected one, DuplicatedCode, finds](images/settings-inspections.png)

The page shows the root's file only.  The folders that have one of their own, which can say otherwise for the files
under them, are named over the list.  With no solution open nothing can be changed.

## Indexing

**Threads** is how many threads the [code model's index](solutions.md#how-the-ide-understands-the-code) is built
on, up to 64.  0, to begin with, is as many as fit in the memory free when the indexing starts, up to twelve.  More
index faster, and each needs about half a gigabyte.  It applies the next time the solutions are indexed: when one is
opened, or the IDE is started again.

## Git

How **Git, Update Project** gives a branch [the remote's commits](git.md#fetching-and-updating): by merging them into it,
or by rebasing it onto them.  Until one is chosen it asks the next time, and keeps the answer here.

## Where settings are kept

| File | What is in it |
|---|---|
| `Keymap.xml` | The keys you have changed. |
| `Settings.xml` | How you left the IDE: Find Usages' groupings, filters, scope and preview; Find in Files' options and scope; Find Duplicates' scope, tick and minimums; the Call Hierarchy's scope; Rename's and Rename File's ticks; the template Author; the units Optimise #includes checks; where Claude is started, and whether it is served the index; the Editor page's ticks, key repeat and code font size; the TODO patterns; how Update Project updates; the Structure tree's sorting and whether it shows fields and macros; Find's Match Case, Words and Regex; Solution Explorer's Always Select Opened File and Open Files with Single Click; the commands Go to Action ran last; and New Project's template and location. |
| `RecentSolutions.xml` | File, Recent Solutions, and what was open last. |
| `fileTemplates\` | Your Default scheme's [templates](templates.md#schemes). |

They are in `%APPDATA%\HCP65IDE` on Windows and `~/.config/HCP65IDE` on Linux.  What is kept per
solution (the layout, the breakpoints) is beside the solution: see [Solutions and
Workspaces](solutions.md#files-kept-beside-the-solution).

## Every key

### File and windows

| Keys | Command |
|---|---|
| Ctrl+S, Ctrl+Shift+S | Save, Save All |
| Alt+Insert | New (a file from a template) |
| Ctrl+Alt+S | Settings |
| Ctrl+Alt+Y | Reload All from Disk |
| Ctrl+F4 | Close the document |
| Alt+1 | Solution Explorer, with the active file selected |
| Alt+2, Alt+3, Alt+4, Alt+5, Alt+6 | Bookmarks, Find Usages, Run, Debug, Build: shown, or hidden if the keys are in it |
| Alt+7 | Structure: the active file's outline (hidden if the keys are in it) |
| Alt+8, Alt+9, Alt+0 | Hierarchy, Find, Claude (the same) |
| Shift+Escape | Hide the tool window that has the keys |
| Ctrl+Shift+F12 | Hide All Tool Windows, and again to put them back |
| Ctrl+Tab, Ctrl+Shift+Tab | The Switcher: the open files and the tool windows |
| Ctrl+=, Ctrl+-, Ctrl+0 | Increase, Decrease and Reset Font Size |
| Ctrl+Shift+I | Quick Definition |
| Ctrl+P | Parameter Info |
| Ctrl+Shift+P | Type Info |
| Ctrl+Q | Quick Documentation |
| Alt+Right, Alt+Left | Select Next Tab and Select Previous Tab |
| Menu, Shift+F10 | The context menu |
| F4 | Jump to Source (from a tool window) |
| Delete, Insert, Ctrl+X | Exclude, Include and Remove a result (in a results tool window's tree; Bookmarks' Delete is Remove Bookmark) |
| F7, Shift+F7 | Next and Previous Difference (in a diff and in the merge tool) |
| Ctrl+Alt+R, Ctrl+Alt+A | Accept Left Change and Accept Right Change (the change at the caret, in the merge tool) |
| Ctrl+Alt+Shift+R, Ctrl+Alt+Shift+A | Ignore Left Change and Ignore Right Change |

### Edit

| Keys | Command |
|---|---|
| Ctrl+Z, Ctrl+Shift+Z | Undo, Redo (across every open file) |
| Ctrl+X, Shift+Delete | Cut (the line, with nothing selected) |
| Ctrl+C, Ctrl+Insert | Copy |
| Ctrl+V, Shift+Insert | Paste |
| Ctrl+Shift+V | Paste from History |
| Ctrl+Space | Complete Code |
| Ctrl+Shift+Space | Complete Code by Type |
| Ctrl+A | Select All |
| Ctrl+W, Ctrl+Shift+W | Extend Selection, Shrink Selection |
| Ctrl+F, Ctrl+R | Find and Replace in the file |
| F3, Shift+F3 | Find Next and Find Previous |
| Ctrl+F3 | Find Word at Caret |
| Ctrl+Shift+F | Find in Files |
| Ctrl+Shift+R | Replace in Files |
| Ctrl+Alt+Shift+D | Find Duplicates |

### In the editor

| Keys | Command |
|---|---|
| Arrows, Home, End, Page Up, Page Down | Move (with Shift: select) |
| Ctrl+Left, Ctrl+Right | Previous and Next Word (with Shift: select) |
| Ctrl+Home, Ctrl+End | Document Start and End (with Shift: select) |
| Ctrl+Up, Ctrl+Down | Scroll Up and Down |
| Alt+Shift+Arrows, Alt+Shift+Home, Alt+Shift+End | Column (box) select |
| Enter, Numpad Enter | Enter |
| Shift+Enter | Enter at Line End: a new line after this one |
| Ctrl+Shift+Enter | Enter at Line Start: a new line before this one |
| Tab, Shift+Tab | Tab (indent), Back Tab (outdent) |
| Backspace, Delete | Delete a character |
| Ctrl+Backspace, Ctrl+Delete | Delete Word Left and Right |
| Ctrl+D | Duplicate |
| Ctrl+Y | Delete Line |
| Ctrl+Shift+Up, Ctrl+Shift+Down | Move Line Up, Move Line Down |
| Ctrl+K then C | Comment Selection |
| Ctrl+K then U | Uncomment Selection |
| Ctrl+Shift+/ | Comment with Block Comment |
| Ctrl+Alt+L | Reformat Code |
| Ctrl+Alt+Shift+L | Reformat File, with its options |
| Insert | Toggle Overwrite |
| Escape | Clear the selection, end a box |

### Navigate

| Keys | Command |
|---|---|
| Ctrl+N | Go to Class |
| Ctrl+Shift+N | Go to File |
| Ctrl+Alt+Shift+N | Go to Symbol |
| Ctrl+Shift+A | Go to Action |
| Ctrl+B, Ctrl+click | Go to Source (or the usages, on a declaration) |
| F12 | Go to Definition |
| Ctrl+Alt+B | Go to Implementation(s) |
| Ctrl+U | Go to Super Method |
| Ctrl+Shift+B | Go to Type Declaration |
| Ctrl+Alt+Home | Go to Related Symbol |
| Ctrl+Alt+F7 | Show Usages |
| Alt+O | Switch between header and source |
| Ctrl+F12 | File Structure |
| Alt+Down, Alt+Up | Next and Previous Method |
| F2, Shift+F2 | Next and Previous Highlighted Error |
| Ctrl+G | Go to Line |
| Ctrl+F11, Ctrl+Shift+F11 | Toggle Bookmark, Toggle Bookmark with Mnemonic |
| Alt+F2, Alt+Shift+F2 | Next and Previous Bookmark |
| Ctrl+1 to Ctrl+9 | Go to Bookmark 1 to 9 (Go to Bookmark 0 has no key) |
| Ctrl+Alt+Shift+Down, Ctrl+Alt+Shift+Up | Next and Previous Change |
| Ctrl+Shift+F7 | Highlight Usages in File |
| Ctrl+H, Ctrl+Shift+H, Ctrl+Alt+H | Type Hierarchy, Method Hierarchy, Call Hierarchy |
| Ctrl+Alt+Shift+U, Ctrl+Alt+Shift+I | Show Class Uses Diagram, Show Class Users Diagram |
| Ctrl+E, Ctrl+Shift+E | Recent Files, Recent Locations |
| Ctrl+Shift+Backspace | Last Edit Location |
| Alt+F1 | Select In |
| Ctrl+Shift+M | Move Caret to Matching Brace |
| Ctrl+[, Ctrl+] | Move Caret to Code Block Start and End (with Shift, select to it) |
| Alt+F7 | Find Usages |
| Shift+F12 | Find All References |
| Ctrl+Alt+Shift+F7 | Find Usages Settings |
| Ctrl+Alt+Down, Ctrl+Alt+Up | Next and Previous Occurrence |
| Ctrl+Alt+Left, Ctrl+Alt+Right | Back and Forward |

### Git

| Keys | Command |
|---|---|
| Ctrl+Alt+Shift+K | Commit |
| Ctrl+Shift+K | Push |
| Ctrl+T | Update Project |
| Ctrl+Alt+Z | Rollback (the active file, or the Commit window's selected files) |
| Ctrl+D | Show Diff (in the Commit window's list) |

### Refactor

| Keys | Command |
|---|---|
| Alt+Enter | Show Context Actions |
| Shift+F6 | Rename |
| Alt+Delete | Safe Delete |
| Ctrl+F6 | Change Signature |
| F6 | Move |
| Ctrl+Alt+V | Introduce Variable |
| Ctrl+Alt+F | Introduce Field |
| Ctrl+Alt+C | Introduce Constant |
| Ctrl+Alt+P | Introduce Parameter |
| Ctrl+Alt+K | Introduce Typedef |
| Ctrl+Alt+N | Inline |
| Ctrl+Alt+M | Extract Method |
| Ctrl+Shift+D | Generate Definition |
| Ctrl+Alt+O | Optimise #includes |

The other refactorings have no keys: use the [Refactor menu](refactoring/index.md#refactor-menu) or
Alt+Enter.

### Build, run and debug

| Keys | Command |
|---|---|
| Ctrl+F9 | Build |
| Ctrl+Pause | Cancel the build or Analyse Solution |
| F5 | Start Debugging, Continue |
| Ctrl+F5 | Start Without Debugging |
| Shift+F5 | Stop Debugging |
| Ctrl+Shift+F5 | Restart |
| Ctrl+Alt+Pause | Break All |
| F11, F10, Shift+F11 | Step Into, Step Over, Step Out |
| F9 | Toggle Breakpoint |
