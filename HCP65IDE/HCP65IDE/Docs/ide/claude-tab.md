# Claude Tab

The Claude tab under the editor sends requests to [Claude Code](https://claude.com/claude-code) and shows
what it does, so you can ask for a change ("make this function a member of CTank", "write the tests for
CPipe") without leaving the IDE.  It runs your own `claude` command, signed in as you are, with your
settings and the `CLAUDE.md` of the folder it runs in, so Claude Code must be installed and on the path.

Claude runs in the startup solution's folder (the open file's if no solution is open).  File, Settings, Claude
can start it in that solution's repository instead, or in a folder you name.  It may also read and change the
repository of every solution and project in the workspace, and it reads their `CLAUDE.md` files too.

## Asking

Type the request in the box at the bottom and press **Send**, or Enter (Shift+Enter starts a new line in the
box).  With it, Claude is told which file is active and where its caret and selection are, so "this function"
and "the selected lines" mean what you can see.  Before a request is sent the IDE saves every file, so Claude
reads what you see.

What Claude writes is shown as it writes it.  Each tool it uses is a line of its own (the tool, and the
file or command it used it on, named from the folder Claude runs in); a tool's result is shown only when it
fails.  A line under the conversation says how the request is going.  **Stop** ends a request.

The conversation carries on from one request to the next, as a conversation with Claude Code does.
**New Conversation** starts a fresh one, and so does a request run in another folder than the last.

![The Claude tab: the request "What does Area return for the point Plot makes?", Claude reading Shapes.cpp and Shapes.h, its answer, and Done, $0.02](images/claude-tab.png)

**Ask Claude...**, in the editor's right-click menu, shows the tab and puts the keyboard focus in the request
box, so a selection can be asked about without reaching for the tab.  Right-clicking in the conversation gives
Copy, Copy All, Select All, Stop and New Conversation.

## What Claude may do

A request run this way can't stop to ask you anything, so Claude may read and change files in the folder it
runs in and the workspace's repositories without asking (Claude Code's `acceptEdits` mode).  Anything it would
have to ask about, such as running a command, is refused, and the finished request lists what was refused.

When Claude changes a file that is open, the editor reads it again as it changes, so the changes show up in
its tab.  They can be undone there like any other edit.  A file with unsaved changes in its tab isn't read
again, and the conversation says so.

## Asking the index

Claude can ask the IDE what a text search answers badly: where a symbol is defined, what uses, calls or overrides it,
a class's bases and derived classes, and which documentation pages name it.  The answers come from the index the IDE's
own Find Usages uses, with the unsaved edits in the editor, so a call of one `Init` isn't lost among those of every
other.  Claude sees them as tools:

| Tool | Answers |
|---|---|
| `find_symbol` | The symbols whose names match part of a name, as [Go to Symbol](navigation.md) matches it. |
| `find_definition` | Where a symbol is defined and declared, and what a virtual function overrides. |
| `find_usages` | Every use: its line, the function it is in, and whether it is a call, a read or a write.  It can be kept to a folder or a kind of use. |
| `find_pages` | The pages that name a symbol, its class's description and its design page. |
| `find_hierarchy` | A class's bases and what derives from it, or what overrides a virtual function. |
| `find_callers` | The functions that call one, or that it calls. |

They only read.  A solution must be open, and the answers cover the open solutions' projects: a use in code that none
of them has isn't in them, so open the solutions you are working across.  An answer waits up to three seconds for what
has just been changed to be indexed; what still isn't is listed at its end.  While a dialog is open in the IDE it
can't answer, and Claude is told the IDE is busy after ten seconds.

The Claude tab's requests have the tools as they are.  For Claude Code in a terminal, press **Register with Claude
Code** in File, Settings, Claude, once: every session you start afterwards has them, whichever folder it starts in, and
asks the IDE that has that folder's code open (the one used last, if several do).  With no IDE open Claude is told so,
and searches the text instead.  Press it again if you build the IDE somewhere else.

A session in a terminal asks you before it first uses each tool.  To allow them all, type `/permissions` in it and
allow the rule `mcp__hcp65`, as the button's dialog says.  The IDE doesn't change Claude Code's settings itself.

Untick **Serve the index to Claude Code** on the same page to have the IDE answer nobody.  While it is ticked the IDE
listens on this computer only, and only a program that can read your own files can ask it.

## Limits

- The request goes on the command line as one argument, which Windows limits to about 32,000 characters
  (the whole command line) and Linux to 128 KB.  The IDE doesn't check the length, so ask about a file and
  its lines rather than pasting long text into the box.
- The IDE's fonts only have ASCII, so the punctuation Claude writes in Unicode (curly quotes, dashes,
  arrows) is shown as the nearest ASCII, and other characters as `?`.
