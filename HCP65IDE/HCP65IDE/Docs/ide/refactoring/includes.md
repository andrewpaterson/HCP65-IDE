# #includes

## Optimise #includes

**Ctrl+Alt+O**, Refactor, Optimise #includes (IntelliJ's Optimize Imports), for the file in the editor, puts its
`#include`s right.  In Solution Explorer's menu it does the same for the selected file, folder, project or solution, a
file at a time, the headers first; the files it changes are left open, changed and not saved, and the status line
says how many changed:

- **An `#include` nothing the file names comes from is removed.**  What the file names, and which file declares each thing,
  is the index's answer.  A thing declared in a header an `#include` only reaches through the headers it includes counts
  for that `#include`, if the file doesn't include the header itself.  One whose macros the file uses is kept (the macros
  are read from the texts).  A name a macro's body gives its expansions counts in the macro's own file, and so does a
  macro another macro's body uses: the macro's header is given the `#include` it lacks ("`MB` comes from it
  ([`SCRATCH_PAD_CHUNK_SIZE`]'s body)"), and until it has it, a file that expands the macro keeps the `#include` the inner
  macro comes from ("kept, `MB` comes from it, through [`SCRATCH_PAD_CHUNK_SIZE`]").  An `#include` that brings something
  whose name the file writes, though not in code the index sees (a macro never expanded, code an `#if` leaves out), is
  kept too.
- **An `#include` only classes come from, each named only as a pointer or a reference, becomes their forward
  declarations** (`class CGauge;`), written two lines below the `#include`s, with any the file has there already.  This is
  done in `.cpp` files too, not only headers.  Each is tried in the file's check first: if the file uses the whole class
  (converts a pointer to its base's, deletes it, names a member, measures it, in a macro too), the `#include` stays,
  "a forward declaration doesn't do".
- **A header that declares something the file names, and that none of its `#include`s reaches, is given an `#include`.**
  (The file compiled only because whoever included it had the header first.)  Only headers of the solution, and only
  with a spelling the file's own project's include directories find; with none it isn't added, and the status line says
  so ("not given `#include` of X: its project's include directories don't find it").  A name the file declares itself
  with a `typedef` or an alias, or a member of one, is never a reason to add one, though another header declares a class
  of that name.  Each `#include` added is tried in the file's check, the last first, and one the file has an error with
  that it hasn't without isn't added ("not added").
- **A name the file's check doesn't know, that one header of the solution declares, gets that header's `#include`**: type
  the name, then Ctrl+Alt+O.

A header's `#include` that goes may be what brought a name to the files that include the header: each of those that names
something it brought, and no longer reaches its header, is given its own `#include` of that header.  Those files are shown
first, with what each will get (Problems Detected), and Cancel changes nothing.  One whose project's include directories
don't find the header can't be given it, so the header keeps its `#include` ("kept, it brings Lamp.h to Dim.cpp, whose
build doesn't find it to `#include` it itself").

Then the file is checked as it would be, and a header in the units that include it too, the nearest first (20 of them;
Settings' [Refactoring](../settings.md#refactoring) page says how many, 0 for all; when fewer were checked than include
it, the status line says so: "checked in 20 of 33 files that `#include` it").  Each of those checks is of the whole
change: the header as it would be, and every file that is given its own `#include` as it would be, headers among them.
If one has an error it hadn't, the `#include`s that went are tried back one at a time, and those it needs are kept (a
header that needs another before it), saying which file didn't compile without it.  The errors are compared, not counted: an error the change takes away
doesn't hide one it brings.

### Order

The `#include`s are put in order too (there is no command to sort them alone):

1. the `<>` ones first, as they are;
2. then each library's (`"BaseLib/Chars.h"`: the directory a name is written with is its library), the lowest library
   first (one that another's headers reach comes before it), each library's own in the order they are, a new one after
   its last;
3. then the headers of the file's own directory, as they are, a new one last.

The file's own header stays where it is, and so does an `#include` that a comment keeps ([Left alone](#left-alone)).  The lines sorted are the run the file's last `#include` is in, with nothing
between them.  If the file has an error with them in order that it hasn't now (a header needs another before it), they
are left in the order they are, and a new one goes after the last.

### Left alone

`<>` `#include`s, `#include`s inside an `#if`, code included as text (an `#include` inside braces, or of a file that
isn't a header of declarations: `.inl`, `.inc`), and a file's `#include` of its own header.

An `#include` with a `//noinspection IncludeHygiene` comment on the line above it is left as it is, and stays under its
comment.  Use it for one that only another build needs: the command reads the file as the configuration chosen compiles
it, so on Linux an `#include` that only Windows' code uses looks unused.  Give the reason after a colon.  Analyse's
IncludeHygiene doesn't report it either ([Keeping a finding out](../analysis.md#keeping-a-finding-out)).

A file no project of the workspace has, or a header the file it was indexed in no longer includes, is left as it is
too: how it compiles isn't known, so neither is what it needs.  The status line says so.  A header with only macros is
put right as any other.

Two lists in the solution's settings (Settings' [Solution](../settings.md#solution) page, kept in the
`<solution>.hcp65solution` beside the `.sln`, so everyone who opens the solution has them):

- **Test data**: files a test reads as they are.  Their `#include`s are left as they are, in their order.
- **Exported headers**: headers that gather others on purpose for whoever includes them (as include-what-you-use's
  export pragma).  Their own `#include`s are never removed, and a file that includes one has what it brings: a thing it
  reaches is credited to it before another `#include` that only reaches it.

Each is a list of files, `;` between, relative to the solution's folder (`../` climbs out of it): a path with `*` and `?`
in a name; a folder ending in `/`, and all that is in it; or a name alone, a file of that name the solution has.  Any
case, `/` or `\`.  For example `TestUnit*.cpp;Input/` and `../../Libraries/TestLib/Assert.h`.  A file is judged by the
solution of the project it is an item of.

The same file keeps a third list that Optimise #includes writes itself: the `#include`s it found a file needs
though nothing the file names comes from them, because the file, or one that includes it, didn't compile without
(`Needed="Deep/IRBlock.h>IROpcode.h"`: the file, then the `#include` as written).  It is brought up to date each
time the command is run on a file, whether or not the file is then saved.  [Analyse](../analysis.md)'s
IncludeHygiene reads it and doesn't report those `#include`s: it makes no trial of its own, and would otherwise
tell you to remove what the command has just kept.  Commit the file with the change.  Settings'
[Solution](../settings.md#solution) page shows the list, where an entry can be taken out or put in by hand.

### Not done

The compiler's own headers aren't followed, so `<>` `#include`s are never touched, and a header's `#include` that brings one
to its includers stays.  A class template is never forward declared.  The files given an `#include` aren't checked
themselves.  The check is the IDE's, not a build: where it reports an error in one of a call's arguments it doesn't
check the call's other arguments, so an error there that the change brings isn't seen.
