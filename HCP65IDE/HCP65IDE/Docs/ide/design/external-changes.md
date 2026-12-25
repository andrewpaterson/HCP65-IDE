# Files Changed Outside the IDE

Another program can change the files the IDE has open or reads its solutions from: an editor, a git checkout or
pull, a script, Claude Code.  The IDE notices, as IntelliJ IDEA does, and follows what changed: an open file is
read again, a solution whose projects changed is read again, and the index catches up.  What the user sees is on
[Solutions and Workspaces](../solutions.md#files-changed-outside-the-ide).  This page is how it is built:
BaseLib's [`CDirectoryWatcher`] and the IDE's [`CIDEExternalChanges`].

## Watcher

[`CDirectoryWatcher`] watches folders on a thread of its own: `ReadDirectoryChangesW` on Windows, inotify on Linux.
The folders are those of every file the IDE holds, not the solutions' whole trees, so a build writing its outputs
isn't news.  What the operating system says changed is a set of paths, taken whole by
[`CDirectoryWatcher::TakeChanges`].  When it loses track (Windows' buffer overflowing, inotify's queue) it says so
rather than guess.

The watcher also keeps a stamp ([`ReadFileStamp`]: size and write time, as finely as the platform keeps it) for
each file it is given ([`CDirectoryWatcher::Track`]), and compares them all again when asked
([`CDirectoryWatcher::CompareTracked`]) or when a change was lost, on its own thread, so even 5,000 files cost the
UI nothing.  Comparing is the backstop for anything not told: a network drive, a file changed while the watcher was
starting.

## What is held

[`CIDEExternalChanges`] gathers the files the IDE holds when the workspace is read and when tabs open or close:

- the workspace file, each solution, each Visual Studio project (named by the solution, so a project that couldn't
  be read, deleted say, is noticed coming back), its `.filters` (though it may not exist yet) and its property
  sheets: the *project files*;
- every project's items;
- every open file.

Their folders are watched, and the files tracked.  Nothing outside those is noticed: a new file in a project's
folder is not the project's until the project says so.

## IDE's own writes

The IDE writes files itself: Save, the workspace file, the projects when a file is added or renamed.  Those aren't
changes from outside.  The files the IDE has read into its model (the workspace's, the solutions', the projects'
and the open files) keep the stamp each had when the IDE read or wrote it; a path told changed whose stamp is still
that one is passed over.  Save, and Analyse's `.inspections` file when the IDE writes it, stamp their file again
([`CIDEExternalChanges::FileWritten`]), and
[`CIDESolutions::WorkspaceChanged`], which every write to a project ends in, stamps them all.  Any other file held
is stamped when it is first noticed, so the watcher telling of one write twice (Windows often does: the file
emptied, then written) is one change.

A git command the IDE runs writes the files itself.  Nothing is followed until it ends
([`CIDEExternalChanges::SetHeld`]), then every file held is compared once.  What changed is followed as any change is,
but isn't named on the status line, which says how the command went.  A solution that can't be read any more still is.

The tick ([`CIDEExternalChanges::PollExternalChanges`], every 250 ms while watching) takes the paths: WindowLib
has no way for another thread to wake a window.  Activating the window asks the watcher to compare everything
([`CIDEExternalChanges::WindowActivated`]), as IntelliJ IDEA synchronises on frame activation, and so does File >
Reload All from Disk ([`CIDEExternalChanges::ReloadAllFromDisk`]), which says on the status line if nothing had
changed once the watcher's compare is done and taken.

## Open files

An open file changed is read again at once if its tab has no edits of its own ([`CIDEDocuments::ReloadFromDisk`]);
all the files read again together are one undo step, so Undo puts the old text back.  A file deleted keeps its
tab and text, with "(deleted)" in its title and its text unsaved, as IntelliJ IDEA keeps it.

A tab with edits of its own is asked about, as IntelliJ IDEA's File Cache Conflict asks: *Load Disk Changes* (the
tab's edits are one undo step back), *Keep My Changes* (Save writes them over the file) or *Show Difference* (the
disk's text against the tab's, [`CIDEDiffs::CompareWithDisk`], then the question again).  Several are asked about
one after another.

## Solutions and projects

A project file changed means the solution is read again ([`CBuildWorkspace::ReopenSolution`]), but not while a
build, a debugged run or an analysis holds the projects: the status line says the projects are read again once it
ends, and the tick waits.  Then:

1. Every workspace project is described as indexing sees it: its file, what indexing takes from it
   ([`CWorkspaceIndex::DescribeProjectSettings`]: the configuration it is read with, include directories,
   defines and compile options) and its items.
2. The code model lets go of the projects ([`CWorkspaceIndex::Reset`]) and each changed solution is read again.
3. The projects are described again.  If the list of projects or any project's settings differ, the workspace is
   indexed again: anything else could leave units indexed with the wrong defines.  It is too if it was still being
   indexed, as letting go of the projects stops that partway.  If only the items differ, the
   items taken out are forgotten from the index ([`CIDECodeModel::ForgetFiles`]), those put in are indexed from the
   disk, the documentation pages are found again ([`CWorkspaceIndex::ReindexPages`]), and the open tabs are told
   their projects again (a file taken out of its project stays open with none).

[`CWorkspaceIndex::Reset`] keeps the index and which unit first included each header
([`CWorkspaceIndex::GetIncluder`]), as an open header is parsed in that unit.  A unit taken out is no header's any
more ([`CWorkspaceIndex::ForgetIncluder`]): a header it gave the index is parsed on its own until the workspace is
indexed again.

Solution Explorer is shown again either way, and keeps which nodes were expanded, the one selected and the scroll
([`CSolutionExplorer::ShowWorkspace`]): each node is known by the names from its solution down, not by its number,
since the numbers change when items are added.

The workspace file changing alone is only reported: the IDE writes it, and what it says (the solutions, the
configuration chosen) is read when the workspace is opened.

## Files that aren't open

A project item that isn't open, changed outside the IDE, is indexed again from the disk as a tab's discarded edits
are ([`CIDEEditedFiles::ReindexFromDisk`], on the edits thread); one deleted is forgotten.  Many at once (more than
256, `IDE_EXTERNAL_MAX_FILES`, or more than a quarter of the units: a checkout, a pull) mean the workspace is indexed
again instead, which is quicker than so many one by one.

One changed while the workspace is being indexed may have been read already, and while Analyse Solution runs the index
can't change.  It stays among those noticed ([`CIDEExternalChanges::GetNoticed`]) and is indexed again once that ends.

## Checking it

The scripted checks change files on the disk as another program would: `diskwrite:`, `diskreplace:` and
`diskdelete:` (each waits until the watcher is running, so it is told), then `waitexternal` waits until the change
is noticed and its index work is done, and `printexternal` prints what is watched.  The checks are
`external-changes`, `external-open-files`, `external-conflict`, `external-projects` and `external-reload`, on a copy
of TestVisualStudioLib's configurations solution.
