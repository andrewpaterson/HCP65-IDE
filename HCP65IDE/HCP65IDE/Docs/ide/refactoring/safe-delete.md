# Safe Delete

**Alt+Delete**, or Refactor, Safe Delete...: the symbol at the caret is taken out, with every declaration
and definition of it in every file, but only once you know nothing uses it.

What goes with it:

- a class, with its members and their definitions outside it;
- an enum, with its enumerators;
- a namespace, with what is in it;
- a function, with its declarations and its definition;
- a macro, with each of its `#define`s, continuation lines and all, and its `#undef`s.

A whole declaration goes with its lines, the comment lines straight above it, and the blank lines that were
between it and what follows.  One declarator of several (`int a, b;`), or one enumerator, goes with its
comma.

## The dialog

It says what will be deleted, and has:

| Tick | What it does |
|---|---|
| Search in comments and strings | Counts the name in comments and strings as uses. |
| Search for text occurrences | Counts the name as text where the index doesn't have it (code a configuration leaves out, macro bodies, the projects' `.txt` and `.md` files). |
| Delete files (`Keg.h`, `Keg.cpp`) | Shown for a class whose files would have nothing else left in them: the files are deleted too, and taken out of their projects. |

A file that didn't parse (a bracket left open, say) is read as text, ticks or no ticks: the index has nothing for
code the parser couldn't read, so the name in that file's code is counted as a use, and the dialog says so
(`1 usage (1 in Broken.cpp, which didn't parse)`).  Fix the file, or delete anyway if you know the name there is
something else.

Deleting `Drawing::Clear`, which nothing uses: before, the dialog, and after.

![Shapes.h with the caret on Clear in extern "C" void Clear(void);](../images/refactor-safe-delete-before.png)

![The Safe Delete dialog: Delete 'Drawing::Clear'?, the two searches unticked, Refactor and Cancel](../images/refactor-safe-delete-dialog.png)

![After: the namespace Drawing without the declaration](../images/refactor-safe-delete-after.png)

## When it is used

What counts as a use:

- a reference to it that isn't in what is being deleted (a call from a function that is itself deleted
  doesn't count);
- a function in a derived class that overrides it;
- a label of it in hand written assembly;
- a template's body naming it through an instance;
- for a macro, a use, an `#ifdef`, `#ifndef` or `defined()` test, or its name in another `#define`'s body.  A use
  that `##` pasting makes counts, and is said to be one ("1 usage (1 made by ## pasting)").

A macro's `#define` in code a configuration leaves out isn't deleted: the dialog and the status line count it
("1 #define in inactive code left").

If it has uses, **Usages Detected** says how many ("'Fill' has 3 usages in 2 files."):

![Usages Detected: 'Geometry::Detail::Twice' has 2 usages, with View Usages, Delete Anyway and Cancel](../images/refactor-usages-detected.png)

| Button | What it does |
|---|---|
| Delete Anyway | Deletes it; the uses are left, and won't compile. |
| View Usages | Shows them in [Find Usages](../navigation.md#find-usages), and deletes nothing. |
| Cancel | Deletes nothing. |

## Refused

It can't be deleted, and the status line says why, when a declaration of it is made by a macro or left out
by the configuration, is in a file that isn't one of the solutions', or when it is a parameter: a
parameter is removed with [Change Signature](change-signature.md), which changes the calls too.  A macro
the project's configuration or the compiler defines can't be deleted: it has no `#define`.
