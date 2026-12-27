# Solutions and Workspaces

The IDE works on Visual Studio's files as they are.  A **solution** (`.sln`) lists **projects**
(`.vcxproj`), and each project lists its files, its include directories and its defines for each
configuration.  The IDE reads them, shows them in Solution Explorer, indexes their code as their
configuration would compile it, and writes back only the parts it changes (a file added or
renamed, a project item moved), so Visual Studio still opens the same solution.

## Opening

| File menu | What it does |
|---|---|
| New, Project... | Makes a project from a template and opens it in place of what is open ([New projects](templates.md#new-projects)). |
| Open Project/Solution... | Asks for a workspace (`.hcp65workspace`), a solution (`.sln`) or a project (`.vcxproj`) and opens it in place of what is open.  A project on its own is put in a solution of its own, as Visual Studio does. |
| Add Solution... | Opens another solution beside those that are open, so a program and the kernal it runs on can be worked on together. |
| Close Solution | Closes everything. |
| Recent Solutions | The solutions and workspaces opened before, the latest first. |
| Clear Recent Solutions | Empties that list. |

Before anything closes, the IDE asks about files with changes that aren't saved (Save, Don't Save,
Cancel), as Visual Studio does.  The same happens when the IDE exits.

The IDE opens what was open when it was last closed.  `HCP65IDE <file>` opens that solution,
project or workspace instead.

## Workspaces: several solutions at once

A program for the HCP65 is usually worked on with the kernal it runs on, which is a solution of its
own.  Add Solution opens both together, as a **workspace**.  The workspace is written to a
`.hcp65workspace` file beside the first solution, with that solution's name.  Opening the solution
again opens the whole workspace, with the solutions it was open with last time.

```xml
<Workspace RunConfiguration="ModPlay" Configuration="Release|HCP65C816">
	<Solution File="ModPlay\HCP65ModPlay.sln" Startup="true" StartupProject="HCP65ModPlay"/>
	<Solution File="..\HCP65Lib\Kernal\HCP65Kernal.sln"/>
	<RunConfiguration Name="ModPlay" Configuration="Release|HCP65C816" Tool="..\Emulator.exe" Arguments="--fill-memory"/>
</Workspace>
```

Paths in it are relative to the workspace file.  It keeps:

- the solutions, and which is the **startup solution** (the one that is debugged);
- each solution's **startup project**, where one was chosen;
- the private [run configurations](building.md#run-configurations) (a shared one is a file of its own in its
  solution's `.run` folder: see [Private and shared](building.md#private-and-shared)), and the run and build
  configuration chosen last.

A project two solutions both have (BaseLib, say) is one project to the IDE: indexed once, searched
once, renamed once.

One configuration name is chosen for the whole workspace ("Release|HCP65C816"), and each solution
builds its configuration of that name.  Build builds every solution, in an order where a solution
whose program another loads (a kernal) is built first, and so is one with a project another
solution's project references (a `<ProjectReference>`): a coprocessor program before the host program
that loads it ([Coprocessor Programs](../hcp65/coprocessors.md)).

## Solution Explorer

Solution Explorer (View, Solution Explorer, or Alt+1, which also selects the active file) shows
each solution, its solution folders, its projects, each project's filters as folders, and the
files in them, as Visual Studio does.  Folders come first, then projects or files, each in
alphabetical order.  With more than one solution the startup solution's name is bold, and each
solution's startup project is bold, as Visual Studio shows them.

![Solution Explorer with a workspace of two solutions: Shapes, the startup solution, and its startup project Namespaces in bold, then Drawing](images/solution-explorer.png)

A file's icon is the one its tab has, a page with a badge that says what the file is: a blue `++` for C++, a slate `C`
for C, a violet `h` for a header, a green `A` for assembly (`.asm` and `.inc`) and a grey `M` for Markdown (`.md`).
Text and anything else is a page of lines with no badge.  Its name is coloured by its
[git status](git.md#colours): changed, added, not tracked or ignored.

Double-click a file, or press Enter on it, to open it.  Right opens the selected folder, project or
solution and Left closes it; **\*** (on the number pad, or typed) opens everything closed that you can
see by one level, so each press shows a level more.  The same keys work in every tree in the IDE.

Its right-click menu has the items for what you right-click, which is selected first.  Below the last row it has only
the last two.

| Item | On | What it does |
|---|---|---|
| Set as Startup Solution | A solution that isn't the startup one | Makes the selected solution the one that is debugged and run. |
| Remove Solution | A solution | Takes the solution out of the workspace.  Its files aren't touched. |
| Set as Startup Project | An application that isn't its solution's startup project | Makes the selected application the solution's startup project: the one an HCP65 build links into the solution's program, and the one a GCC or an MSVC build's run starts. |
| Rename... | A file | [Rename File](refactoring/rename.md#rename-file) on the selected file. |
| Open with System Program | A file | Opens the selected file in the program the system has for it (a PDF's, a spreadsheet's): `xdg-open`'s on Linux, the file type's on Windows.  The IDE doesn't wait for it. |
| Reformat Code | A solution, project or folder, or a C or C++ file | [Reformat Code](editor.md#reformat-code) on the selected file, or on every C and C++ file of the selected folder, project or solution. |
| Optimise #includes | A solution, project or folder, or a C or C++ file | [Optimise #includes](refactoring/includes.md) on the selected file, or on every file of the selected folder, project or solution. |
| Copy Name | Everything | Copies its name: a file's with its extension, a project's or a solution's without. |
| Copy Full Path | A solution, project or file | Copies the full path of the file, or of the project's `.vcxproj` or the solution's `.sln`.  Folders are the project's filters, which aren't on the disk. |
| Copy Relative Path | A solution, project or file | Copies the same path from the folder above its git repository, [as the IDE shows it](navigation.md#how-paths-are-shown): `CommonLibraries/Libraries/BaseLib/Chars.h`.  Not there if the file is in no repository and not in its solution's folder. |
| Git, Show History | A file git has commits of | Opens the selected file's [history](git.md#a-files-history) in the Git tool window. |
| Properties... | A project | The licence the project's new files are written with (LGPL 3, AGPL 3 or None), kept in `<project>.hcp65project` beside the `.vcxproj`.  See [New Files and Templates](templates.md#a-projects-licence). |
| Always Select Opened File | Everything | Ticked, the tree selects the file of whichever editor is shown as you go from tab to tab, without Alt+1. |
| Open Files with Single Click | Everything | Ticked, one click on a file opens it. |

The two ticks are off to begin with and are kept in your [settings](settings.md#where-settings-are-kept).

Alt+Insert in Solution Explorer makes a [new file](templates.md#new-files) in the selected project,
filter or file's directory.

## Startup project

The startup project is the one of a solution's applications (its projects that aren't static
libraries) that is built into the solution's program and run, as Visual Studio's is.  An HCP65 build
links it with the solution's libraries and leaves the other applications out.  It is the one chosen
with Set as Startup Project, or the solution's first application if none was chosen.

## Files kept beside the solution

| File | What is in it |
|---|---|
| `<workspace>.hcp65workspace` | The workspace, as above.  Yours alone, as Visual Studio's `.suo` is: it isn't committed. |
| `<solution>.hcp65solution` | The solution's [test data and exported headers](settings.md#solution), and the `#include`s Optimise #includes found needed.  Shared. |
| `<project>.hcp65project` | A project's licence for new files.  Shared. |
| `fileTemplates\` | The workspace's [file and code templates](templates.md#schemes), where it has changed any.  Shared. |
| `<workspace>.layout.user` | The window layout and the files that were open.  Yours alone. |
| `<workspace>.hcp65user` | Your [breakpoints](debugging.md#breakpoints) and watch expressions, [bookmarks](navigation.md#bookmarks), [recent files](navigation.md#recent-files), the classes and symbols [Go to](navigation.md#go-to-class-file-symbol-and-action) went to last, and the layout each page's [preview](documentation.md#preview) was left in.  Yours alone. |

With no workspace, the `.layout.user` and `.hcp65user` files are named for the solution, or for the
project opened on its own.

## How the IDE understands the code

The IDE keeps a **code model** of everything open:

- Each file is preprocessed and parsed as its project's configuration builds it: its include
  directories, its defines, and Visual Studio's own as MSVC would see them.
- An **index** of every name the solutions' `.cpp` files declare, define and use: each use read,
  written or called, in its class or function, with base classes and virtual functions.  It is built
  on worker threads when a solution opens, and the [Indexing tab](building.md#indexing-tab)
  shows how far it has got.
- As you type, the file is parsed again after a short pause, for its colours and so the index has
  its new text.

Navigation, Find Usages and every refactoring work from this.  A refactoring checks that the files
it would change haven't changed since they were indexed, and does nothing if they have.

## Files changed outside the IDE

Another program can change the files the IDE has open: another editor, a git checkout or pull, a script.  The IDE
notices, as IntelliJ IDEA does, and the status line says what changed and what was done:

- **An open file** is read again at once if you haven't edited it since it was last saved.  Undo puts back the
  text it had.  If you have edited it, the IDE asks which to keep: **Load Disk Changes** (your edits are one Undo
  away), **Keep My Changes** (Save writes them over the file) or **Show Difference** (the file on disk against your
  text, then the question again).
- **An open file deleted** keeps its tab and its text, with "(deleted)" in its title; Save writes it again.
- **A solution or project changed** (a file added to a project, a project's settings, a property sheet) is read
  again, once no build, debugged run or analysis is using it.  Solution Explorer keeps what you had expanded and
  selected.  If only the projects' files changed, only those files are indexed; if the projects' settings changed,
  the whole workspace is indexed again.
- **A project's file that isn't open** is indexed again, so Go to, Find Usages and the refactorings see its new
  text.  After a checkout or pull that changes many files the whole workspace is indexed again instead.

Changes are noticed in the folders of the files the solutions hold.  When the IDE's window is activated it also
looks at every file again, in the background, in case something was missed; **File | Reload All from Disk**
(Ctrl+Alt+Y) does the same at once, and the status line says if nothing had changed.  Files the IDE writes itself
(Save, a refactoring, a file added from Solution Explorer) aren't reported.
