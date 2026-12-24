# Git

The IDE shows what git knows of the solutions' files as IntelliJ IDEA does.  It reads each repository the
solutions' files are in when a solution opens, when a file is saved and every few seconds after, and
whenever the IDE's window is activated (git may have been used outside it).  The toolbar shows the [branch](#branches)
that is checked out.

## Colours

A file's name, in Solution Explorer and on its editor tab, is coloured by what has happened to it since the
last commit:

| Colour | The file is |
|---|---|
| The text colour | Unchanged. |
| Blue | Changed, or renamed. |
| Green | Added (staged). |
| Grey | Deleted. |
| Red | Not tracked. |
| Olive | Ignored. |
| Pale red | In conflict: both sides of a merge changed it. |

A folder or project with changed files in it is blue too.

![Solution Explorer with Shapes.cpp changed since the last commit: it, its project Namespaces and the solution in blue](images/git-colours.png)

## Change bars

The lines changed since the last commit are marked in the editor's gutter, beside the line numbers: a bar
beside lines changed or added, and a mark where lines were removed.  Click one to see what changed and the
lines as they were in the last commit, with:

- **Rollback**, which puts them back as they were (one undo);
- **Show Diff**, which opens the file's diff against HEAD.

The bars follow your edits as you type.

![Change bars beside line 16, changed, and line 26, added; line 16's popup open: 1 line changed, Show Diff, Rollback, and the line as it was](images/git-change-bars.png)

## Committing

**Git, Commit...** (Ctrl+Alt+Shift+K) opens the **Commit** tool window, as IntelliJ IDEA's, with the files changed
since the last commit under **Changes** and those git doesn't track under **Unversioned Files**.  Each has a tick
box; a group's ticks all of it.  When the solutions' files are in several repositories, each repository has its own
part of the list.

A commit is of the ticked files, as they are on the disk, whether or not they are staged:

1. Tick the files.  Commit... ticks every changed file; the unversioned ones are yours to tick, and are added to git
   as they are committed.  (View, Commit shows the window with its ticks as you left them.)
2. Type the message.  **Messages** has the last twenty committed, to choose one again.
3. Click **Commit**.

![The Commit window: Shapes.cpp ticked under Changes, Rounded.txt under Unversioned Files, a message, and the Commit and Commit and Push buttons](images/git-commit.png)

Open files are saved first.  Files ticked in several repositories become a commit in each, with the one message; if
one fails the ones after it aren't made, and the status line says which were.  A hook that refuses the commit has what
it said shown in the [console](#console).

**Amend** changes the last commit instead of making one: its message is put in the box to edit, and the ticked files
are added to it.  With nothing ticked only the message changes.  A line under Amend says if the commit is on its
upstream already, as the next push then has to be forced.  Amend can't be used while files of several repositories are
ticked.

While a merge, a cherry-pick or a revert is under way git commits every change or none, so the boxes of its
repository's changed files stay ticked, and git's own message is there to use.  A file in conflict can't be committed
until it is resolved.

The list's right-click menu, and its keys:

| Command | Does |
|---|---|
| Show Diff (Enter, a double click or Ctrl+D) | Opens the file's [diff](#diffs) against the last commit. |
| Jump to Source (F4) | Opens the file. |
| Rollback... (Ctrl+Alt+Z) | Puts the selected files, or the whole group, back as they were in the last commit, once you have agreed to it.  A file that was only added is taken out of git and left on the disk. |
| Add to Git | Tracks the unversioned file. |
| Delete... | Deletes the unversioned file, once you have agreed to it. |

With the keys in an editor, Git, Rollback... is for its file.

### Console

The **Git** tool window's **Console** tab has every command the IDE ran to change a repository, and what git said.
A failure opens it.  How far a command is shows at the right of the status line while it runs, and nothing else waits
for it.

## Changing what is committed

These are on the [log](#history)'s right-click menu, and work on the branch checked out:

| Command | Does |
|---|---|
| Cherry-pick | Makes the commit's change again on the branch, as a commit of its own. |
| Revert Commit | Makes a commit that undoes it. |
| Reset Current Branch to Here... | Moves the branch to the commit.  *Soft* and *Mixed* leave your files as they are; *Hard* makes them as they are in the commit, and loses what isn't committed. |
| Undo Commit... | Takes the last commit back.  Its changes are uncommitted again, and its message is in the Commit window. |
| Edit Commit Message... | Changes the message of any commit on the branch that has no merge after it. |

Editing an earlier commit's message makes that commit and those after it again, so their hashes change.  If the commit
undone or edited is already on the branch's upstream you are told: the branch then needs a
[forced push](#pushing).

If changes you haven't committed are in the way of a cherry-pick or a revert, you can have them stashed and put back
after.  One that conflicts opens the [Conflicts](#conflicts) dialog.  A merge can't be cherry-picked or reverted here.

## Branches

The branch on the toolbar, or **Git, Branches...**, opens the branches of the active file's repository: those checked out
lately, the local ones, with what each follows and how many commits there are to push and to pull, and the remotes'.  Type
to filter them.  When the solutions' files are in several repositories the others are at the end, to change to.

![The branches' popup: New Branch, the branch checked out lately, the local ones, main with 3 commits to push, and origin/main](images/git-branches.png)

Choosing a branch opens its menu:

| Command | Does |
|---|---|
| Checkout | Checks the branch out.  A remote's is checked out as a local branch of its name that follows it. |
| New Branch from This... | Makes a branch there, and checks it out unless you clear its box. |
| Merge into Current | Merges it into the branch checked out. |
| Push... | Opens [Push](#pushing) for it. |
| Rename... | Renames a local branch. |
| Delete | Deletes a local branch, asking first if it has commits that would be lost. |

**New Branch...** at the top makes one from what is checked out.  The [log](#history)'s right-click menu has **New
Branch...** and **Checkout Revision** for a commit.

Open files are saved first, and are read again after.  Changes you haven't committed come with you.  If they are in the
way of a checkout, git refuses it, and you are asked:

- **Smart Checkout** puts them aside in a stash, checks out, and puts them back;
- **Force Checkout** loses them.

A merge offers **Smart Merge** in the same way.  If your changes conflict with what is there as they are put back, or
the merge itself stops, the [Conflicts](#conflicts) dialog opens.  A file git doesn't track that is in the way isn't
stashed: the status line names it, to be moved or deleted first.

## Fetching and updating

**Git, Fetch** asks the remotes of every repository what they have, and changes none of your files.  The branches and the
[log](#history) then show what came.  A fetch can be cancelled with **Git, Cancel Git Command**.

**Git, Update Project...** (Ctrl+T) gives the branch checked out in every repository the commits of the branch it
follows.  The first time it asks how:

- **Merge them into the current branch** makes a merge commit if both have commits the other hasn't;
- **Rebase the current branch onto them** makes your own commits again on top of the remote's.

What you choose is kept, and [Settings' Git page](settings.md#git) changes it.  Changes you haven't committed are put
aside meanwhile and put back after.  The status line says how many commits and files came to each repository, and which
were passed by and why: no branch is checked out, its branch follows no remote's, or a merge or a rebase is under way.

**Git, Pull...** does the same to one repository, from a remote and a branch you choose, by a merge, a rebase or only by a
fast-forward.

A merge or a rebase that stops opens the [Conflicts](#conflicts) dialog.  The changes put aside come back once it is
continued or aborted.

## Pushing

**Git, Push...** (Ctrl+Shift+K) shows every repository's branch, where it goes and the commits that aren't there yet.
Those with something to push are ticked.  **Commit and Push...** in the Commit window commits first, then opens it, and a
[branch](#branches)'s menu has **Push...** for a branch that isn't checked out.

![The Push dialog: main going to origin/main, with its three commits](images/git-push.png)

A branch that follows none on a remote goes to one of its own name.  Select it to choose another remote or type another
name; once pushed it follows that one.  Such a branch is ticked only in the repository you opened the dialog from.

**Force Push** makes the remote's branch what yours is, for one you have amended or rebased.  Commits there that yours
hasn't are lost, so it asks first, and git refuses it if there are some you haven't fetched.  It is offered for every
branch, `main` and `master` too.

If the remote has commits your branch hasn't, the push is rejected, and you can **Merge** them or **Rebase** onto them.
It is then pushed again.

The IDE never asks for a password.  A remote that needs one works through your SSH agent, or the credential helper or
askpass program git is set up with; otherwise git's message is in the Console.

## Conflicts

A merge, a rebase, a cherry-pick, a revert or an unstash stops when both sides changed the same lines of a file.  The
toolbar then says what is under way beside the branch ("main (Merging)"), and the files are in the conflicts' colour.

**Git, Resolve Conflicts...** lists them, with what each side did to each: modified, added or deleted it.  For the
files selected:

- **Accept Yours** takes your version, whole;
- **Accept Theirs** takes the other one.  A file that side deleted is deleted;
- **Merge...**, or a double click, opens the file in the [merge tool](#the-merge-tool).

The line at the top says which side is which.  In a rebase and an unstash yours is the work being put on top, which git
itself calls "theirs".

When no file is left, **Git, Continue** goes on with what stopped, which may stop again at a rebase's next commit.  A
merge can be concluded from the Commit window instead, with a message of your own.  **Git, Abort...** abandons it and
puts everything back as it was before.  An unstash has nothing to continue: it is done once its files are resolved, and
git keeps a stash you made yourself until you drop it.

### The merge tool

The merge tool is a window over the IDE with three panes, as IntelliJ IDEA's has.  Your version is on the left, the
other on the right, and the result, which you can edit, in the middle.  The result starts as the file was before
either side changed it.

![The merge tool: main on the left, rounded on the right and the result between them, with a conflict, a change from the right, and a change from the left that has been taken and is outlined](images/git-merge-tool.png)

Each change has a band in its side's pane, joined across the divider to its lines in the result: green for lines
added, blue for lines changed, grey for lines deleted, and red for a conflict, where both sides changed the same
lines.  On the divider, beside each change:

- the chevron takes that side's lines into the result (its tool tip is Accept);
- the cross leaves them out (Ignore).

In a conflict, taking one side and then the other keeps both, the second after the first.  Ctrl with a click on a
chevron takes that side and leaves the other out, as **Resolve Using Left** and **Resolve Using Right** in the
divider's right-click menu do.

A change you have dealt with stays marked, as IntelliJ IDEA marks it: its band goes, and a dotted line is left above
its lines and one below them, with a dotted shape on the divider.  A conflict with one side taken is dotted on that
side and still red on the other and in the result, until the other side is taken or left out too.

The keys do the same for the change the caret is in, in whichever pane has it:

| Key | What it does |
|---|---|
| Ctrl+Alt+R | Takes the left side's lines (Accept Left Change). |
| Ctrl+Alt+A | Takes the right side's lines (Accept Right Change). |
| Ctrl+Alt+Shift+R | Leaves the left side's lines out (Ignore Left Change). |
| Ctrl+Alt+Shift+A | Leaves the right side's lines out (Ignore Right Change). |

Next and Previous Difference put the caret on the change they go to, so F7 and then one of these keys deals with the
changes one after another.  The first two keys are IntelliJ IDEA's; all four can be changed on the
[Keymap page](settings.md#keymap).

The toolbar has:

| Button | What it does |
|---|---|
| Previous and Next Difference (Shift+F7, F7) | Goes to the change before or after, of those still to be taken or left out. |
| Apply Non-Conflicting Changes from the Left Side | Takes every change only your side made. |
| Apply All Non-Conflicting Changes | Takes every change only one side made. |
| Apply Non-Conflicting Changes from the Right Side | Takes every change only the other side made. |
| Resolve Simple Conflicts | Resolves each conflict whose sides changed different words of its lines, keeping both sides' words. |

You can type in the result as in any editor, and Ctrl+Z and Ctrl+Shift+Z undo and redo there: a change taken and
then undone is waiting again.  It has no completion, navigation or Find bar.

| Button | What it does |
|---|---|
| Accept Left | The file becomes your version, whole. |
| Accept Right | The file becomes the other version, whole.  If that side deleted the file, it is deleted. |
| Apply Changes | Writes the result to the file and marks it resolved, then opens the next file in conflict. |
| Cancel | Leaves the file in conflict, as it was. |

Each asks first only if something would be lost: Apply Changes while changes are still waiting, and the others once
you have taken a change or typed in the result.

A file that isn't text, a symbolic link, and a file the two sides renamed differently aren't opened in the tool:
Accept Yours or Accept Theirs takes one version of them.  A file one side deleted is opened, with that side empty.

**Git, Mark Resolved** is for a file you have opened yourself and edited git's conflict markers out of
(`#!text <<<<<<<` to `#!text >>>>>>>`), without the tool.

## History

**Git, Show Log** opens the **Log** tab of the **Git** tool window, as IntelliJ IDEA's: the commits, newest first, each
with its subject, author and date, and before the subject the names at it: the branch checked out, the other
branches, the remotes' and the tags, each kind in a colour of its own.  The commit selected is shown beside them: the
files it changed, coloured by what it did to them, and under those its message, its hash, who made it and when, and the
branches it is in.  A merge's files are what it brought in.

Lines join each commit to those it was made from, each branch's in a colour of its own.  They are drawn while the list
has every commit of a branch, or of all of them; under the other filters a commit's parents may not be listed.

![The log: the branch rounded merged into main, the names main, rounded and origin/main at their commits, and the latest commit's file and message beside them](images/git-log.png)

The filters over the list are used together:

| Filter | Passes |
|---|---|
| The search field | Commits with the text in their message, as a regular expression with **Regex** ticked, and with its letters' case counted with **Match Case**.  The start of a commit's hash, seven digits or more, finds that commit. |
| All branches | Those of the branch chosen. |
| User | Those whose author's name or address has the text in it. |
| Any date | Those of the last day, week, month or year, or between two dates (**Select...**), each as git reads one: `2026-12-01`, `2 weeks ago`. |
| Path | Those that changed the file or folder, from the repository's top. |

When the solutions' files are in several repositories a box before the filters chooses whose log it is.  The log is
read again when a commit or a checkout moves the repository's branch, in the IDE or outside it, and by its Refresh
button.  It has the latest 50,000 commits.

Right-click a commit for **Copy Revision Number**.  A file of the commit's has a menu too:

| Command | Does |
|---|---|
| Show Diff (Enter, a double click or Ctrl+D) | Opens the [diff](#diffs) of what the commit did to the file: against its first parent, or an empty side for a file it added or deleted. |
| Compare with Local | Opens the diff of the file in the commit and as it is now. |
| Jump to Source (F4) | Opens the file as it is now. |

### A file's history

**Git, Show History** opens a tab of the Git tool window with the commits that changed the active file, by the names it
had before too.  In [Solution Explorer](solutions.md#solution-explorer), **Git, Show History** in the right-click menu
does the same for the selected file.  Each file has a tab of its own, until you close it.  Enter, a double click or
Ctrl+D on a commit opens the diff of what it did to the file, and the right-click menu has that, **Compare with Local**
(the file as it was after the commit, against as it is now) and **Copy Revision Number**.  A merge isn't listed.

## Annotate

**Git, Annotate with Git Blame**, or the same item first in the gutter's right-click menu, shows who last changed each
line, as IntelliJ IDEA does: a column in the gutter, before the line numbers, of each line's date and author.  The
lines are shaded by age, the newest commits brightest.

- Rest the pointer on a line's annotation to see its commit: its hash, author and time, and its summary.
- Click it to open a diff of what that commit did to the file, against the commit before it.  The repository's first
  commit is compared with nothing, "(none)".
- Right-click the column for **Close Annotations**, **Copy Revision Number** (the line's commit's full hash) and
  **Show Diff** (the same diff as a click).
- A line you have edited, or one not yet committed, is blank.  The annotations move with your edits, and are taken
  again after a save or a commit.
- Choose Annotate with Git Blame again (it is ticked while the file is annotated), or Close Annotations, to close
  them.

The item is greyed for a file git doesn't have in its last commit: one not tracked, ignored, or only just added.

## Diffs

| Command | Compares |
|---|---|
| Git, Compare with HEAD | The selected file with its last commit. |
| Git, Compare with Branch... | With the file on a branch chosen from a list. |
| Git, Compare with Revision... | With the file at any revision git understands (`HEAD~1` to begin with, a commit, a tag). |
| File, Compare with File... | With another file chosen from the disk. |
| Compare with Clipboard (the editor's right-click menu) | The clipboard's text, on the left, with the selection; with nothing selected, with the whole file. |

A diff opens in a document tab of its own, as IntelliJ IDEA's diff viewer shows one: the old text on the
left, the new on the right, each with its line numbers, and a band behind each changed block in the colour
of its kind (inserted, deleted or changed), joined across the divider to the lines it became.  Within a
changed block the characters that differ are a stronger shade.  The two sides scroll together.  It is read
only, but its text can be selected and copied.

Its toolbar has Previous and Next Difference (Shift+F7 and F7), how whitespace is compared, how changes are
highlighted, and how many differences there are.  A diff follows its files: edit a side in its editor and
the diff is shown again a moment later, and a revision is read again when its repository gets a new
commit.  The clipboard's side and a selection's stay as they were when the diff was opened.  Right-clicking
in a diff gives Next and Previous Difference, Copy and Select All.

![Shapes.cpp compared with HEAD: the last commit on the left, the file on the right, line 16 changed and line 26 added, each band joined across the divider](images/git-diff.png)

## What the IDE does to git

The IDE runs your own git, with your settings, keys and hooks, version 2.26 or later.  It never asks for a password:
SSH keys in an agent, git's credential helpers and an askpass program of yours all work, and without one a command that
needs a password fails and says so.

Besides what you ask for, it keeps git's index in step with what the refactorings do to files:

- a file a refactoring or New makes is staged (`git add`), and taken out of the index again if that is
  undone;
- [Rename File](refactoring/rename.md#rename-file) renames a tracked file with `git mv`.
