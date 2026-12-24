# Git

The IDE shows what git knows of the solutions' files as IntelliJ IDEA does: the branch on the toolbar, file names
coloured by their state, change bars in the editors' gutters, and diffs; and it commits.  What the user sees is on
[Git](../git.md).  This page is how it is built: GitLib, which runs git; the IDE's [`CIDEGitStatus`], [`CIDEDiffs`] and
[`CIDEAnnotate`], which show what it read; and [`CIDEGitCommands`] and [`CIDECommit`], which change repositories.

## GitLib: the git command line

GitLib (`HCP65-IDE/Libraries/GitLib`) runs the git program, as IntelliJ IDEA does, rather than linking a library or
reading `.git` itself: the user's own git, with its settings, credentials, hooks and attributes, is the one that
answers.  [`CGitCommand`] is one run of it in a repository:

- `#!text git -C <repository> --no-pager --no-optional-locks -c core.quotepath=off`, so its output is the same
  whoever runs it (never paged or coloured, file names as they are), and looking at a repository takes no locks
  that would get in the way of the user's own commands;
- its output kept byte for byte and its errors apart ([`CProcess::StartCapture`], [`CProcess::PollCapture`]), since
  much of it is data: a file's text, or names split by `'\0'`;
- run without waiting (Start, then Poll from a window's tick) or waited for (Run).

Nothing it runs waits for an answer nobody can give.  Its input is empty; on Linux it has a session of its own
([`CProcess::SetOwnSession`]), so neither git nor ssh finds the terminal the IDE was started from (on Windows it has no
console to ask on); and its environment ([`CProcess::SetEnvironment`]) has `#!text GIT_TERMINAL_PROMPT=0` and
`#!text GIT_EDITOR=:`, git's own name for an editor that does nothing, so a merge's message is taken as it is.  The user's
own askpass program is left alone: a window that asks is something that can be answered.  `#!text LANGUAGE=en` keeps
git's messages in English, as some are read.  A command stopped ([`CGitCommand::Terminate`]) is asked to stop with
what it started, so git takes its locks away.

| Class | Is |
|---|---|
| [`CGitRepositories`] | The repositories the solutions' files are in, which can be several (IntelliJ's version control roots): a solution's projects can come from other repositories.  A repository is added the first time a file in it is asked about ([`FindGitRoot`]: the closest folder up with a `.git`, no git run), and each folder's repository is cached. |
| [`CGitRepository`] | One repository: its status, read again whenever asked, and its files' text at a revision ([`CGitRepository::ReadHeadText`], [`CGitRepository::ReadRevisionText`]: `#!text cat-file --filters`, so the text is as checked out, line endings and all).  Also whether a file is tracked, what it is in the middle of ([`CGitRepository::GetOperation`]), and the writes the refactorings make: `mv`, `add` and `rm --cached`. |
| [`CGitStatus`] | `#!text git status --porcelain=v2 -z --branch --ignored=matching --untracked-files=all` parsed: the branch, head, upstream, ahead and behind, and each file listed with its [`EGitFileState`].  git lists an ignored folder as the folder, so a file's state is found from it or the folders it is in. |
| [`CGitChanges`] | What of a status could be committed, as the Commit window lists it: the changed files, then the untracked ones, by name. |
| [`CGitTask`] | Something done to a repository that is one thing to the user and one or more commands ([below](#tasks)); [`CGitCommitTask`] and [`CGitRollbackTask`] are two. |
| [`CGitLineChanges`] | A file's text, edited or not, compared line by line with its text in the last commit ([`CTextDiffProducer`], whitespace counted): the change bars. |
| [`CGitBlame`] | `#!text git blame --porcelain -- <file>` parsed: each line's commit, each commit kept once with its author, time, time zone, summary, path and the parent its lines were blamed past.  It keeps the blamed text, so an editor's text, edited since, is matched to it line by line ([`CGitBlame::MapLines`], with [`CGitLineChanges`]).  [`FormatGitDate`] writes a time in its author's time zone. |
| [`CGitLog`] | `#!text git log --date-order` parsed as it is written, of every branch or one, filtered as git filters ([`SGitLogFilter`]).  [`ReadGitRefs`] reads the names at a commit. |
| [`CGitGraph`] | The lines from each commit of a log to its parents, a lane for each branch. |
| [`CGitCommitDetails`] | One commit in full (`#!text git show -m --first-parent --name-status`): its message, its files as a [`CGitChanges`], and the branches it is in. |
| [`CGitBranches`] | The local and remote branches, what each follows and how far apart they are, and the recent ones. |
| [`CGitFetchTask`], [`CGitPushTask`], [`CGitUpdateTask`] | What a remote has, a branch's commits given to one, and a branch given a remote's. |
| [`CGitPickTask`], [`CGitRewordTask`] | A commit cherry-picked or reverted, and an earlier commit's message changed. |
| [`CGitConflicts`] | The files in conflict, and what each side did to each ([Conflicts](#conflicts)). |
| [`CGitSavedStash`] | The stash of the changes put aside for a task, until they are put back ([Changes put aside](#changes-put-aside)). |

A status doesn't say that a merge, a rebase, a cherry-pick or a revert is under way.  [`CGitRepository::ReadOperation`]
looks for the files git keeps in its folder meanwhile (`MERGE_HEAD` and the others), as git's own prompt script does,
each time a status is read.  The folder is `.git`, or the one a work tree's `.git` file names ([`FindGitFolder`]).

Solution and project paths are relative and contain `..`, so every GitLib entry point makes its paths full first
([`MakeFullGitPath`]); git is given paths relative to the repository's top.

### Tasks

A [`CGitTask`] is written as its [`CGitTask::Next`]: called to start with and after each command, it gives the next
command's arguments, looking at how the last one went, or says there are no more.  It is started and polled as a
command is, so the tests run the same code by waiting for it ([`CGitTask::Run`]).

A command that fails fails the task, with what git said of why, unless Next said it might ([`CGitTask::Allow`]).  Next
is still called after a failure, so a task can undo what it did: a commit takes the new files it added out of the
index again.  What was run and what git said is kept as text for a console, a line that progress was written over as
it was last.

- **A commit** ([`CGitCommitTask`]) is of the paths given and nothing else that is staged: the untracked ones are
  added, then `#!text git commit --only` with the message and the paths in files ([`CGitTask::AddPathsFile`]), as there
  can be more than a command line holds.  A renamed file is both its paths.  While a merge, a cherry-pick or a revert is
  under way git refuses that, so every path is staged and the commit is of the index.
- **A rollback** ([`CGitRollbackTask`]) restores changed, deleted and renamed files from the last commit.
  `#!text git restore` would delete an added file, so one is only taken out of the index.

Each path in a file is written `:(literal)<path>`, so a `*` in a name is a `*`.  git's option that says it of every path
would be passed on to the user's hooks.

git lets one program write a repository's index at a time.  A repository knows the task running on it
([`CGitRepository::SetTask`]), and its own writes for the refactorings run that task to its end first, unless it only
talks to a remote.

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
are WindowLib's ([`CCodeEditor::AddChangeBar`]; [Text Area](../../libraries/windowlib/text-area.md)).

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
IntelliJ's default view is, is on [Diff View](../../libraries/windowlib/diff-view.md).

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
and the whole file shows as inserted.  The column itself is WindowLib's ([`CCodeEditor::SetLineAnnotation`]; [Text
Area](../../libraries/windowlib/text-area.md)).

## Running tasks

[`CIDEGitCommands`] owns the tasks, runs them one after another and polls them at the tick, so nothing holds the window
up.  How far the one running is shows at the right of the status line ([`CIDEGitCommands::AppendProgress`]).  When one
ends its console text goes in the Git tool window's Console tab, its repository's status is read as it is now, and
whoever asked is told ([`CIDEGitListener`]).

Before a task that reads or changes the files of a work tree, every open file is saved.  Until it has ended, files
changed on the disk aren't followed ([`CIDEExternalChanges::SetHeld`]): the watcher would otherwise start reading
files, and a solution, from a checkout git was half way through.  Then every file is compared with the disk once.

Only a task that talks to a remote can be cancelled ([`CGitTask::CanCancel`]).  A checkout stopped half way would leave
some of its files changed.  When the solutions close, what is running is let finish ([`CIDEGitCommands::StopAll`]).

The features need a git that reads paths from a file everywhere, 2.26; an older one is refused with its version
([`CIDEGitCommands::CanRun`]).

## Commit window

[`CIDECommit`] is the Commit tool window.  It keeps, for each repository, the changes it lists and which are ticked
([`CIDECommitChanges`]), and at each tick while it can be seen takes the statuses that have been read since
([`CIDECommit::PollCommit`]).  A file's tick is kept by its path; one that appears is ticked if everything in its
group is ([`CIDECommitChanges::Update`]).  The tree's boxes stand for those under them, partly ticked while some are
([`CTreeContainer::SetChecksNested`]).

What can be done, and the line that says why something can't, is worked out in one place whenever a box, the message
or a status changes ([`CIDECommit::UpdateState`]):

- Amend is for one repository: the ticked files', or with none ticked the active file's.  With files of several ticked
  one press would rewrite the last commit of each, so it isn't offered.
- While a merge, a cherry-pick or a revert is under way the repository's boxes are put back when they are cleared, as
  git would commit the files anyway.
- While a rebase is under way Commit can't be used: git would let it, and make a commit the rebase doesn't expect.

A commit over several repositories is a task for each.  The next is asked for only when the one before has succeeded.
The messages committed are a part of the workspace's per-user file ([`CIDEUserFile`]).

## Log

[`CIDEGitLog`] is the Git tool window's Log tab.  All of a repository's commits are read in one run of git: the 7,300 of
CommonLibraries take it 0.16 s, so there is no reading of pages.  [`CIDEGitLog::PollLog`] gives those written since the
last tick their rows, so the first are there at once.  The rows of the reading before stay until the new one has some.

The log is read while it can be seen, when what its repository's status says of the branch, its head and its upstream
isn't what it was at the last reading, when the IDE has run a task on the repository
([`CIDEGitLog::RepositoryChanged`]), when a filter is chosen, or 400 ms after the last character typed in one.  Nothing
is read while a task is running on the repository.

git is asked for `#!text --all` without `refs/stash`, as a stash is kept as commits.  A search for seven or more hex
digits that begin a commit's hash is a search for that commit ([`CGitLog::FindHash`]).

The lines between the commits are GitLib's [`CGitGraph`], which gives each commit a lane and says which lines go through
its row and to where, from the commits above it alone, so it keeps up with a log being read.  [`CIDEGitGraphDraw`]
draws them in the space a tree gives its owner before each name ([`CTreeRowDraw`]).  Lanes aren't moved left when one
ends: the next branch takes it.  Past 20 lanes they aren't drawn.

[`CIDEGitCommitPane`] is the commit beside the log.  Its diffs are [`CIDEDiffs::OpenCommitDiff`]'s, as an annotation's
are, with a side empty where the commit added or deleted the file.  Its rows are made by the Commit window's own code
([`AddIDEChangeNode`]).

[`CIDEGitHistory`] opens a [`CIDEGitHistoryTab`] for each file whose history is shown: a log that follows the one file
(`#!text --follow`), where git says the file's path in each commit and in the one before.  Its rows and its diffs are
the log's ([`AddIDECommitRow`], [`OpenIDECommitDiff`]).  The tabs are closed with the solutions, as their repositories
go.  Solution Explorer's menu has it for the selected file ([`CIDEGitHistory::AddExplorerItems`]); it and Annotate are
offered for a file in its repository's last commit ([`CIDEGitStatus::IsCommitted`]).

## Branches

GitLib's [`CGitBranches`] reads the local and remote branches in one run of git, with what each local one follows and
how far apart they are.  The recent ones are read from the head's own log, where git writes each checkout.

[`CIDEGitBranches`] is the popup the toolbar's button opens, a chooser whose items have menus
([`CChooserPopup::SetItemMenu`]), and what the menus do.  The commands are posted, as most ask something and a dialog
isn't shown from the input that chose them.

A checkout and a merge are a [`CGitWorkTreeTask`], one command that git may refuse as something is in its way
([`ReadGitRefusal`] reads which files, and whether git tracks them).  A smart one stashes the uncommitted changes first
and puts them back after ([Changes put aside](#changes-put-aside)), whether the command did its work or failed.  The
feature keeps the command it last ran, to run it again smart or by force once that has been chosen.

`#!text git switch` checks out rather than `#!text git checkout`, which would take a file's name for a branch's.

## Changing what is committed

The log's menu gives its selected commit to [`CIDEGitLogCommands`], which asks what there is to ask and runs one task:

- a cherry-pick and a revert are a [`CGitPickTask`], a checkout's kind of task, so uncommitted changes in the way can be
  stashed.  git stops at a cherry-pick that changes nothing, for its user to decide; the task skips it and says so;
- a reset, and Undo Commit, which is a soft reset to the commit's parent, are one git command;
- the last commit's message is changed by a [`CGitCommitTask`] that amends it with no files;
- an earlier one's by a [`CGitRewordTask`].

That last is an interactive rebase nobody has to edit.  The task writes the rebase's list itself: each commit from the
one edited on is picked, and after the first an `#!text exec` line amends its message from a file.  The editor git is told
to open the list with is `#!text cp`, which puts the task's list in its place.  No commit's files change, so nothing can
conflict; if the rebase does stop, it is aborted and the branch is as it was.

A rebase leaves merges out, so a commit with one after it is refused ([`HasGitMergesAfter`]).

## Fetching and updating

[`CIDEGitUpdate`] has Fetch, Update Project and Pull.  Each makes a task a repository and runs them one after another:
[`CGitFetchTask`], or [`CGitUpdateTask`], which fetches the remote, counts what came, and then is a checkout's kind of
task, smart from the start, whose command is `#!text git merge` or `#!text git rebase`.  It isn't `#!text git pull`, so the
commits can be counted first, and nothing is stashed when there are none.

One repository that fails or stops with conflicts doesn't keep the others from being updated; one cancelled does.  A task
can be cancelled only while it fetches, as stopping git later would leave the files half changed.  What came of each is
gathered for one status line at the end, and the first that stopped has its conflicts shown.

Every repository's status is read again before it is decided which to pass by, as git may have been used outside the IDE.

## Pushing

[`CIDEGitPush`] is the Push dialog and what follows it.  A repository's commits are a [`CGitLog`] of its branch without
those of the branch it goes to ([`SGitLogFilter::szNotIn`]), or, when that is new, without those of any of the remote's.
They are read once, as the dialog opens: changing the name a branch goes to doesn't change what is pushed.

The repositories ticked are pushed one after another, each a [`CGitPushTask`].  git is asked for a line a branch
(`#!text --porcelain`), which says why one was rejected.  A rejection for want of the remote's commits
([`GRJ_Behind`]) is asked about, and Merge or Rebase runs an update's task, then the push again.  It is offered only for
the branch checked out, as no other can be updated.

A forced push is `#!text --force-with-lease`, so commits on the remote that haven't been fetched aren't lost unseen.
It is offered for every branch, `main` and `master` too, as an amended commit there needs it; it asks first.

## Conflicts

GitLib's [`CGitConflicts`] reads the files in conflict from the versions git's index keeps of each: the one both sides
began from, ours and theirs.  A side with no version deleted the file, and one with a version but nothing before it
added it.

git's "ours" is what was checked out when the merge, or whatever it was, began.  In a rebase that is what the user's
commits are being put on top of, and in an unstash it is what was committed, so there the user's own work is git's
"theirs" ([`CGitConflicts::IsTheirsYours`]).  Conflicts with nothing under way are taken to be an unstash's.

[`CGitResolveTask`] takes one side's version (`#!text git checkout --ours`) and adds the file, which is what marks it
resolved, or removes a file that side deleted.  [`CGitOperationTask`] goes on with what stopped, or abandons it.  A
cherry-pick or a revert resolved to what was there before has nothing to commit, and git refuses to go on with it, so it
is skipped, as a rebase skips such a commit itself.

Stopping for conflicts isn't failing: a task that can stop is a [`CGitStoppingTask`], and says that it did.

[`CIDEGitConflicts`] is the dialog, Mark Resolved, Abort and Continue.  The window doesn't tick while a dialog is over
it, so the dialog's own ticks poll [`CIDEGitCommands`].  What leaves conflicts ends in a tick, from which a dialog can't
be shown, so it posts the dialog ([`CIDEGitConflicts::PostConflicts`]).

### The merge tool

Merge... opens a file in conflict in a three-pane merge tool, as IntelliJ IDEA's.  It is in three places:

| Where | What |
|---|---|
| StandardLib | The merge itself, with no window: [`CTextMerge`] ([Text Diff](../../libraries/standardlib/text-diff.md#merging-three-texts)). |
| WindowLib | The three panes: [`CMergeView`] ([Merge View](../../libraries/windowlib/merge-view.md)). |
| GitLib and the IDE | The file's versions ([`CGitConflictFile`]) and the window ([`CIDEMergeTool`]). |

[`CGitConflictFile::Read`] reads the version before either side, and each side's, as git would check them out, byte
for byte.  It says which is the left, the user's own work, and what each is: a branch, the commit a rebase is moving,
a commit picked or reverted, or changes that were stashed.  A file both sides added has no version before, and one a
side deleted has that side empty; both are still merged.  The tool isn't opened for a file with a zero byte in any
version, a symbolic link, or a file the two sides renamed apart ([`EGitConflictKind`]).

The left is git's ours in a merge, a cherry-pick and a revert, and git's theirs in a rebase and an unstash, as the
Conflicts dialog's Yours is.  With nothing under way the conflict is taken to be an unstash's, as the dialog takes it.

[`CIDEMergeTool::Merge`] shows the window over the Conflicts dialog, from a posted call, and returns what it was
closed with.  The buttons only close it.  What they would lose is asked about after it has closed
([`CIDEMergeTool::Closed`]), and if the answer is no the same window is shown again, as it was.  So no question is
shown from a button's click.

| Closed with | What follows |
|---|---|
| Accept Left, Accept Right | [`CIDEGitConflicts::ShowMergeTool`] resolves the file as that side has it ([`CGitResolveTask`]), which deletes it if that side did. |
| Apply Changes | The tool writes the result ([`CIDEMergeTool::WriteResult`]); the file is then marked resolved as it is, and the tool opens for the file that takes its place in the list. |
| Cancel | Nothing: the file stays in conflict. |

The result is written as an editor tab saves a file ([`AppendIDESavedText`]): its bytes, with a carriage return before
a bare line feed if its first line ends with one.  Rows the tool puts in keep their own bytes, carriage returns too.
The write is told to [`CIDEExternalChanges`] as the IDE's own, and a tab of the file reads it again.

The panes are coloured as editors are.  The sides are coloured once, as the window opens
([`CIDEDiffs::HighlightText`]).  The result is given to the edits thread a moment after each change of it
([`CIDEEditedFiles::HighlightPreview`]), from the window's own ticks, and an answer for a result edited since is
dropped.

A pane's title is what its version is ([`CIDEMergeTool::AppendTitle`]): a branch's name; "Rebasing" with the commit
and its branch, and "Already rebased commits and commits from" the branch it is moved onto, as IntelliJ's; "Local
changes" for changes the IDE put aside and "Stashed changes" for any other stash.

The tool's window is given tool tips of its own ([`CIDEMergeTool::CreateDialog`], a [`CToolTips`]), as a dialog's
window shows none otherwise: the toolbar's buttons', the dividers' marks' and Accept Left's and Accept Right's.  The
keys that take and ignore the change at the caret are the merge view's
([Merge View](../../libraries/windowlib/merge-view.md#the-change-at-the-caret)); they are WindowLib's standard
commands, so they are on the Keymap page with the window's other keys.

### Changes put aside

A task that needs the uncommitted changes out of its way stashes them.  Another stash may be made over that one before
it is put back, so it is known by its commit's hash ([`CGitSavedStash`]), never as the newest.  The hash is kept in a
file in git's folder, `#!text HCP65IDE_STASH`, as the task can stop for conflicts and the IDE be closed before they
are resolved.

- While what stopped is still under way the stash waits.  Continue, Abort or a commit that ends it puts it back
  ([`CIDEGitConflicts::OperationEnded`]).
- If putting it back leaves conflicts, git keeps it, and it is dropped once the last of them is resolved.  That is only
  done while the commit checked out is the same as then: if it isn't, those conflicts were resolved some other way, and
  these are something else's.
- A stash the IDE didn't make is never dropped.

If what stopped is ended outside the IDE the stash isn't put back.  It stays in git's list, its name starting with
"HCP65 IDE:".

## What the refactorings write to git

Only what keeps git's index in step with what they do to files: [Rename
File](../refactoring/rename.md#rename-file) renames a tracked file with `git mv` ([`CGitRepository::Move`]), and a
file a refactoring or New makes is staged ([`CGitRepository::Add`]) and taken out of the index again when that is
undone ([`CGitRepository::Unstage`], [`CIDEMoveClass::RemoveCreatedFile`]).

## Tests

TestGitLib parses statuses and blames as git writes them, compares lines, and makes a real repository under its
`Output` folder to run git on (`TestGitFixture.h`): paths, statuses, the repositories a solution's files are in,
commands, `git mv`, blames (two authors, a line changed in the work tree, a rename), what is under way, commits,
amending, a hook that refuses, rollbacks, and logs (a merge, a clock that was wrong, each filter, a file followed
through a rename), conflicts (each side taken, a merge, a rebase, a cherry-pick and a revert gone on with and abandoned,
a stash put back over others), branches (made, renamed, deleted, checked out over changes), and the graph's lanes (a merge, branches side by side, a merge of three, and a repository's log, each
line leaving a row joined to one entering the next).  The user's own git settings are left out of them.  The IDE's checks `git-and-diffs`,
`git-change-popup-closes` and `git-dialogs` drive the statuses, bars, popup and diffs; `annotate`, `annotate-edit`,
`annotate-close`, `annotate-click`, `annotate-menu` and `annotate-not-in-git` drive the annotations on a copy of a
project in a repository of its own, with two commits at fixed times ([IDE Checks](checks.md)); `commit` and the checks
whose names start with it drive the Commit window on repositories of their own, some left in the middle of a merge or
a rebase; `conflicts` and those whose names start with it drive the Conflicts dialog, Abort and Continue on a merge, a
rebase and an unstash that stopped; `branches` and those whose names start with it drive the branches popup, with a
bare repository beside the copy as its remote; `git-fetch`, `git-update` and `git-pull`, and those whose names start
with them, have another clone push what they fetch; `git-push` and those whose
names start with it drive the Push dialog; and `git-log` and those whose names start with it drive the log, and
`git-history` a file's history, on one with a merge, a tag, a rename and a second author.

`merge-tool` and those whose names start with it drive the merge tool, on a merge, a rebase and an unstash that
stopped with a file in conflict.  A check's steps there are its dialog keys that start `merge:`
([`CIDEMergeTool::ScriptStep`]): a change taken or ignored, a conflict resolved using a side, the changes applied,
typing in the result, undo and redo, the caret put on a row of a pane, a key for the change at the caret, and the
pointer rested on a divider's mark.  They check the result written and the file resolved, the next file opened,
each question the tool asks, lines that end with carriage returns, an open tab read again, the four keys and a
mark's tool tip.

A key for the change at the caret is given as the command it gives ([`CIDEMergeTool::ScriptCaretKey`]).  A script's
keys in a dialog aren't read as the keyboard's are: a scripted run has no keyboard for the keymap's keys to be bound
on, so "Control+Alt+R" there finds no command.  WindowLib's `TestKeymap.cpp` presses the real keys with a keymap
bound.  GitLib's
`TestGitConflictFile.cpp` tests the versions read and which side is whose, for each thing that can stop.

## Not done

- The merge tool: a viewer for a file in conflict that isn't text, as IntelliJ has; Resolve All Simple Conflicts over
  every file at once; "Automatically apply non-conflicting changes" as a setting; and an editor tab's features in the
  result (completion, Go to Definition, the Find bar).
- The merge tool's titles for a cherry-pick ("Cherry-picking" and the commit) and a revert ("Before" and the commit)
  are this IDE's own: IntelliJ's weren't found.  Nor was whether it has a Save and Close.
- The merge tool's keys haven't been pressed in its own window by a check, only given as their commands: that needs
  real input.
- What the merge itself and its view leave undone is on their pages
  ([Text Diff](../../libraries/standardlib/text-diff.md#not-done),
  [Merge View](../../libraries/windowlib/merge-view.md#not-done)).
- Squash, Fixup, Drop and an interactive rebase of several commits, and picking several at once.
- Branches: favourites, comparing two, folders by the `/` in their names, and rebasing onto one.
- Committing part of a file, changelists, a staging area, and IntelliJ's checks before a commit.
- Annotations: IntelliJ's options (which fields show, the colours, ignoring whitespace), annotating a previous
  revision, and closing them with a middle click on the column.
- After a save or a commit the column is blamed again, but no check drives that.
- An editable right side in a diff ([Diff View](../../libraries/windowlib/diff-view.md#not-done)).
- Trying it on Windows: it compiles there, with MinGW, and hasn't been run.
