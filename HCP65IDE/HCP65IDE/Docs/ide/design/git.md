# Git

The IDE shows what git knows of the solutions' files as IntelliJ IDEA does: the branch on the toolbar, file names
coloured by their state, change bars in the editors' gutters, and diffs.  What the user sees is on
[Git](../git.md).  This page is how it is built: GitLib, which runs git, and the IDE's [`CIDEGitStatus`],
[`CIDEDiffs`] and [`CIDEAnnotate`], which show what it read.

## GitLib: the git command line

GitLib (`HCP65-IDE/Libraries/GitLib`) runs the git program, as IntelliJ IDEA does, rather than linking a library or
reading `.git` itself: the user's own git, with its settings, credentials, hooks and attributes, is the one that
answers.  [`CGitCommand`] is one run of it in a repository:

- `#!text git -C <repository> --no-pager --no-optional-locks -c core.quotepath=off`, so its output is the same
  whoever runs it (never paged or coloured, file names as they are), and looking at a repository takes no locks
  that would get in the way of the user's own commands;
- its output kept byte for byte and its errors apart ([`CProcess::StartCapture`], [`CProcess::PollCapture`]), since
  much of it is data: a file's text, or names split by `'\0'`;
- run without waiting (Start, then Poll from a window's tick) or waited for (Run);
- with empty input: nothing that might ask for a password (fetch, push) is run.

| Class | Is |
|---|---|
| [`CGitRepositories`] | The repositories the solutions' files are in, which can be several (IntelliJ's version control roots): a solution's projects can come from other repositories.  A repository is added the first time a file in it is asked about ([`FindGitRoot`]: the closest folder up with a `.git`, no git run), and each folder's repository is cached. |
| [`CGitRepository`] | One repository: its status, read again whenever asked, and its files' text at a revision ([`CGitRepository::ReadHeadText`], [`CGitRepository::ReadRevisionText`]: `#!text cat-file --filters`, so the text is as checked out, line endings and all).  Also its branches, whether a file is tracked, and the three writes the IDE makes: `mv`, `add` and `rm --cached`. |
| [`CGitStatus`] | `#!text git status --porcelain=v2 -z --branch --ignored` parsed: the branch, head, upstream, ahead and behind, and each file listed with its [`EGitFileState`].  git lists a folder of only untracked or only ignored files as the folder, so a file's state is found from it or the folders it is in. |
| [`CGitLineChanges`] | A file's text, edited or not, compared line by line with its text in the last commit ([`CTextDiffProducer`], whitespace counted): the change bars. |
| [`CGitBlame`] | `#!text git blame --porcelain -- <file>` parsed: each line's commit, each commit kept once with its author, time, time zone, summary, path and the parent its lines were blamed past.  It keeps the blamed text, so an editor's text, edited since, is matched to it line by line ([`CGitBlame::MapLines`], with [`CGitLineChanges`]).  [`FormatGitDate`] writes a time in its author's time zone. |

Solution and project paths are relative and contain `..`, so every GitLib entry point makes its paths full first
([`MakeFullGitPath`]); git is given paths relative to the repository's top.

## Statuses

[`CIDEGitStatus`] finds the repositories from the open solutions' files ([`CIDEGitStatus::FindRepositories`]) and
reads their statuses at once, waiting, so the first look at Solution Explorer is coloured.  After that it reads
them without waiting ([`CIDEGitStatus::PollGit`] from the content's tick): every 5 s (`IDE_GIT_REFRESH`), looking
every 20 ms while a read is under way; at once for a file's repository when it is saved
([`CIDEGitStatus::GitFileSaved`]), then 5 s from then; and when the window is activated, since git may have been
used outside it ([`CIDEGitStatus::WindowActivated`]).  A read asked for while one is under way is made again after
it ([`CGitRepository::RefreshStatus`]): the one under way may be from before the file changed.  Each repository
counts the statuses it has read, and only a new one is shown.

A file's colour is IntelliJ's for its state ([`GetGitStateColour`]); Solution Explorer colours files, and folders,
projects and the solution with changed files in them (not untracked or ignored ones), with
[`CSolutionExplorer::ColourFiles`].  The editor tabs take the same font ([`GetGitStateFont`]).  The branch label
follows the selected file's repository.

## Change bars

An open file's text in the last commit is read when the file is opened, and again when its state or its
repository's last commit changes ([`CIDEGitStatus::ReadGitBase`]).  An untracked or ignored file has none and no
bars; one added since the last commit has an empty one, so every line is added.  At each tick, an editor whose
change count isn't the one its bars were made for is compared again ([`CIDEEditorTab::NeedsChangeBars`],
[`CIDEGitStatus::UpdateChangeBars`]), so the bars follow typing; the whole file is compared each time.  The bars
are WindowLib's ([`CCodeEditor::AddChangeBar`]; [The Text Area](../../libraries/windowlib/text-area.md)).

A click on one ([`CCodeEditor::GetChangeBarClickEvent`]) shows a popup with the old lines, Show Diff and Rollback
([`CIDEGitStatus::ShowChange`]).  Rollback replaces the lines in the editor ([`CIDEGitStatus::RollbackChange`]), so
it is one undo like any edit.  A scripted run queues a change to show, roll back or diff for the tick after the
editor is laid out (`HCP65_IDE_CHANGE`, [`CIDEGitStatus::QueueChange`]), as a click would find it.

## Diffs

A diff is a document tab of its own ([`CIDEDiffTab`]) showing WindowLib's [`CDiffView`] of two sides, each a file
at a revision git knows or the file as it is (its editor's text if open, else the disk's).  [`CIDEDiffs`] opens
them: Compare with HEAD, a branch, a revision, or another file.  A tab follows its sides: 400 ms after an edit in a
side's editor it is made again ([`CIDEDiffTab::NeedsRefresh`]), and a revision is read again when its repository's
last commit changes ([`CIDEDiffs::RefreshMovedDiffs`]).  The view itself, unaligned and read only as
IntelliJ's default view is, is on [The Diff View](../../libraries/windowlib/diff-view.md).

## Annotate

[`CIDEAnnotate`] is Annotate with Git Blame.  Its command, `Git.Annotate`, is a toggle, ticked while the active file
is annotated and greyed when git can't blame the file (untracked, ignored, or added since the last commit).  It is
at the end of Git's menu, and first in the gutter's right-click menu with a separator after it, as IntelliJ's
`EditorGutterVcsPopupMenu` is.  [`CIDEBookmarks`] builds that menu as it opens: on the annotations' column itself it
is Close Annotations, Copy Revision Number and Show Diff for the line it opened on, as IntelliJ's menu on its
annotations area ([`CCodeEditor::FindPointerColumn`]); the last two are greyed on a blank line.

Each annotated file has a [`CIDEAnnotation`]: its [`CGitBlame`], run without waiting and looked at from the content's
tick ([`CIDEAnnotate::PollAnnotations`]).  When it ends the commits are shaded, and the editor's column is filled
([`CIDEAnnotate::Show`]):

- each line is matched to the blamed lines ([`CGitBlame::MapLines`]); a line edited since, or one git blamed on its
  uncommitted commit, is blank;
- a line's text is its commit's date and author, in the theme's text colour (the line numbers' grey doesn't read on
  the shades), its tool tip the commit's hash, author and time on lines of their own and its summary after an empty
  line, as IntelliJ's (a tool tip's [`CLabel`] is multi-line, [`CLabel::SetMultiLine`]);
- its background is between the gutter's colour and the accent by the commit's rank in age among the file's
  commits, the newest [`IDE_ANNOTATE_SHADE`] of the way to the accent.

An editor whose change count isn't the one its column was shown for is matched again at the next tick, so the column
follows typing, as the change bars do.  A save blames the file again ([`CIDEAnnotate::FileSaved`]), so a line saved
back as it was committed shows its commit again; so does a new head in its repository (a commit, a checkout).

A click on a line's annotation ([`CCodeEditor::GetAnnotationClickEvent`]) opens [`CIDEDiffs::OpenCommitDiff`]: the
file in the commit's parent, by the path it had there, against the file in the commit, each by the first
[`IDE_ANNOTATE_HASH`] characters of its hash.  A root commit has no parent, so its left side is empty, named "(none)",
and the whole file shows as inserted.  The column itself is WindowLib's ([`CCodeEditor::SetLineAnnotation`]; [The Text
Area](../../libraries/windowlib/text-area.md)).

## What the IDE writes to git

Only what keeps git's index in step with what the refactorings do to files: [Rename
File](../refactoring/rename.md#rename-file) renames a tracked file with `git mv` ([`CGitRepository::Move`]), and a
file a refactoring or New makes is staged ([`CGitRepository::Add`]) and taken out of the index again when that is
undone ([`CGitRepository::Unstage`], [`CIDEMoveClass::RemoveCreatedFile`]).  Nothing commits, pushes or pulls.

## Tests

TestGitLib parses statuses and blames as git writes them, compares lines, and makes a real repository under its
`Output` folder to run git on: paths, statuses, the repositories a solution's files are in, commands, `git mv`, and
blames (two authors, a line changed in the work tree, a rename).  The IDE's checks `git-and-diffs`,
`git-change-popup-closes` and `git-dialogs` drive the statuses, bars, popup and diffs; `annotate`, `annotate-edit`,
`annotate-close`, `annotate-click`, `annotate-menu` and `annotate-not-in-git` drive the annotations on a copy of a
project in a repository of its own, with two commits at fixed times ([The IDE Checks](checks.md)).

## Not done

- A commit window; history; branches (checking out, making); fetch, pull and push: none started.  Commands that might
  ask for a password aren't run at all yet.
- Annotations: IntelliJ's options (which fields show, the colours, ignoring whitespace), annotating a previous
  revision, and closing them with a middle click on the column.
- After a save or a commit the column is blamed again, but no check drives that.
- An editable right side in a diff ([The Diff View](../../libraries/windowlib/diff-view.md#not-done)).
- [`CProcess`]'s capture on Windows was written with the Linux half but, as of 2026-11-05, never run.
