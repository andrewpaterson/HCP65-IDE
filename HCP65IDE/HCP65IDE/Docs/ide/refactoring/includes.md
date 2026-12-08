# #includes

## Optimise #includes

**Ctrl+Alt+O**, Refactor, Optimise #includes (IntelliJ's Optimize Imports), for the file in the editor, puts its
`#include`s right.  In Solution Explorer's menu it does the same for the selected file, folder, project or solution, a
file at a time, the headers first; the files it changes are left open, changed and not saved, and the status line
says how many changed:

- **An `#include` nothing the file names comes from is removed.**  What the file names, and which file declares each thing,
  is the index's answer.  A thing declared in a header an `#include` only reaches through the headers it includes counts
  for that `#include`, if the file doesn't include the header itself.  One whose macros the file uses is kept (the macros
  are read from the texts).  A name a macro's body gives its expansions counts in the macro's own file; an `#include`
  that brings something whose name the file writes, though not in code the index sees (a macro never expanded, code an
  `#if` leaves out), is kept too.
- **An `#include` only classes come from, each named only as a pointer or a reference, becomes their forward
  declarations** (`class CGauge;`), written two lines below the `#include`s, with any the file has there already.  This is
  done in `.cpp` files too, not only headers.  Each is tried in the file's check first: if the file uses the whole class
  (converts a pointer to its base's, deletes it, names a member, measures it, in a macro too), the `#include` stays,
  "a forward declaration doesn't do".
- **A header that declares something the file names, and that none of its `#include`s reaches, is given an `#include`.**
  (The file compiled only because whoever included it had the header first.)  Only headers of the solution.
- **A name the file's check doesn't know, that one header of the solution declares, gets that header's `#include`**: type
  the name, then Ctrl+Alt+O.

A header's `#include` that goes may be what brought a name to the files that include the header: each of those that names
something it brought, and no longer reaches its header, is given its own `#include` of that header.  Those files are shown
first, with what each will get (Problems Detected), and Cancel changes nothing.

Then the file is checked as it would be, and a header in the units that include it too, the nearest first (20 of them;
Settings' [Refactoring](../settings.md#refactoring) page says how many, 0 for all).  If one has more errors than it had,
the `#include`s that went are tried back one at a time, and those it needs are kept (a header that needs another before
it), saying which file didn't compile without it.

### The order

The `#include`s are put in order too (there is no command to sort them alone):

1. the `<>` ones first, as they are;
2. then each library's (`"BaseLib/Chars.h"`: the directory a name is written with is its library), the lowest library
   first (one that another's headers reach comes before it), each library's own in the order they are, a new one after
   its last;
3. then the headers of the file's own directory, as they are, a new one last.

The file's own header stays where it is.  The lines sorted are the run the file's last `#include` is in, with nothing
between them.  If the file has more errors with them in order (a header needs another before it), they are left in the
order they are, and a new one goes after the last.

### Left alone

`<>` `#include`s, `#include`s inside an `#if`, code included as text (an `#include` inside braces, or of a file that
isn't a header of declarations: `.inl`, `.inc`), and a file's `#include` of its own header.

Two lists in the solution's settings (Settings' [Solution](../settings.md#solution) page, kept in the
`<solution>.hcp65solution` beside the `.sln`, so everyone who opens the solution has them):

- **Test data**: files a test reads as they are.  Their `#include`s are left as they are, in their order.
- **Exported headers**: headers that gather others on purpose for whoever includes them (as include-what-you-use's
  export pragma).  Their own `#include`s are never removed, and a file that includes one has what it brings: a thing it
  reaches is credited to it before another `#include` that only reaches it.

Each is a list of files, `;` between, relative to the solution's folder (`../` climbs out of it): a path with `*` and `?`
in a name, a folder ending in `/` and all that is in it, or a name alone, a file of that name the solution has.  Any
case, `/` or `\`.  For example `TestUnit*.cpp;Input/` and `../../Libraries/TestLib/Assert.h`.  A file is judged by the
solution of the project it is an item of.

### Not done

The compiler's own headers aren't followed, so `<>` `#include`s are never touched, and a header's `#include` that brings one
to its includers stays.  A class template is never forward declared.  The files given an `#include` aren't checked
themselves.
