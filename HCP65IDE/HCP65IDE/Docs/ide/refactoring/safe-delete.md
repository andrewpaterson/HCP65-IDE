# Safe Delete

**Alt+Delete**, or Refactor, Safe Delete...: the symbol at the caret is taken out, with every declaration
and definition of it in every file, but only once you know nothing uses it.

What goes with it:

- a class, with its members and their definitions outside it;
- an enum, with its enumerators;
- a namespace, with what is in it;
- a function, with its declarations and its definition;
- an enumerator, with its row in each table the enum's count sizes (below);
- a macro, with each of its `#define`s, continuation lines and all, and its `#undef`s.

A whole declaration goes with its lines, the comment lines straight above it, and the blank lines that were
between it and what follows.  One declarator of several (`int a, b;`), or one enumerator, goes with its
comma.

An enumerator's row.  Where an enum ends with a count and an array has that count for its bound, with a value for
each enumerator, the array has a row too many once an enumerator is gone, and won't compile.  So the row at the
enumerator's place goes with it, and the dialog and the status line name the array:

```cpp
enum EShapeKind { SK_Circle, SK_Square, SK_Spare, SK_NumKinds };

const char* gaszKindNames[SK_NumKinds] = { "circle", "square", "spare" };
```

Deleting `SK_Spare` takes `"spare"` out too (`with its row of gaszKindNames`).  The count is a later enumerator
whose name, after its prefix, starts Num, Max, Count, First, Last or End.  An array with fewer values than the
enum has enumerators is left alone, and so is every array if the enum gives an enumerator a value.

What only it used.  The deleted code may be all that used something else: a static function, a class's private
member, or a variable declared only in the files it is taken out of, that it named and nothing left does.  As
IntelliJ does, Safe Delete asks about them in a dialog, **Unused Symbols**, which lists each with a tick:
**Delete** takes the ticked ones out with it, and **Keep** (or Escape) leaves them all.  What those in turn were
alone in using is asked about the same way, until nothing more is found.  It asks before anything is changed, so
the whole deletion is one undo.  The status line then says what went and what stayed
(`Deleted with it: gaiLookups.  Nothing else uses Scale.`).  One you keep isn't asked about again in that
deletion.

## Dialog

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

**A layout.**  A field nothing uses may still count: its class's size may be a file's or a device's, or its class's
objects may be given their values in order.  **Problems Detected** names each such place before the field is deleted,
as for [Remove field](#remove-field-and-remove-variable).  Nothing is asked for a class deleted whole.

## Refused

It can't be deleted, and the status line says why, when a declaration of it is made by a macro or left out
by the configuration, is in a file that isn't one of the solutions', or when it is a parameter: a
parameter is removed with [Change Signature](change-signature.md), which changes the calls too.  A macro
the project's configuration or the compiler defines can't be deleted: it has no `#define`.

## Remove field and Remove variable

A field or a function's own variable that is written but never read has a quick fix in Show Context Actions
(**Alt+Enter**), as IntelliJ has: **Remove field 'miLevel'**, or **Remove variable 'iCount'**.  It is offered on
its declaration or anywhere it is named, and on a local that is never used at all.  It has no key and isn't in the
Refactor menu.  Safe Delete would refuse such a variable, since its writes are uses of it.

Its declarations go, as Safe Delete takes a declaration out, and so does every place it is written:

- a statement that is the write alone (`miLevel = 3;`, `++miLevel;`, `miLevel += 2;`) is deleted;
- where that statement is an `if`'s or a loop's whole body it is left an empty statement (`if (bFull) ;`);
- a write in a `for` statement's increment, or a side of a comma (`i++, miTicks++`), is taken out of it;
- an assignment whose value is used is replaced by the value: `if ((miLast = Next()) != 0)` becomes
  `if (Next() != 0)`;
- an entry of a constructor's initialiser list goes with its comma, or with the colon if it was the only one.

A local's value where it is declared is one of its writes.

**Side effects.**  A write may do something besides: `miLevel = Measure() * 2;` calls `Measure`.  When one does,
the **Remove Unused Variable** popup asks what to do with it:

- **Extract possible side effects** keeps each call (or `new`, `++`, assignment) as a statement of its own where
  the write was, so `miLevel = Measure() * 2;` becomes `Measure();`.  Several that were an `if`'s or a loop's whole
  body are put in braces.  An initialiser list's entry's call goes first in the constructor's body.
- **Delete possible side effects** takes them out with the writes.

Escape changes nothing.  Where nothing besides is done, it is removed without asking.

**A layout.**  Two things may change without an error when a field goes:

- its class's size, where it is taken (`sizeof(SHeader)`, or `sizeof(*psHeader)`): it may be a file's or a device's
  layout.  A pointer's size (`sizeof(psHeader)`, `sizeof(SHeader*)`) doesn't count.
- what each value is given to, where the class's objects are given theirs in order (`SRow sRow = {1, 2};`): the
  values after the field's own would go to other fields.  Zeros (`{0}`) don't count.

**Problems Detected** names each place first: Continue removes the field, Cancel changes nothing.

It is refused, with why, for a variable something reads; one whose value is used as `++`, `--` or `+=` changes it
(`if (++miLast > 3)`), or as an assignment converts it (`fHalf = miLast = fSize`, which
drops the fraction); one a macro names; and one declared in a `for` statement.  A value that does something
where a field is declared, or where a static one is defined, has nowhere to be kept, so Extract refuses it.

It is also refused for a variable whose writes do something though nothing reads it:

- one of a class that has a destructor, its own or a base's, which does its work as it is made and destroyed (a
  guard, or a [`Ptr`]);
- a reference that is written, as a write to it is a write to what it is bound to;
- a volatile one, as a write to it may do something in a device;
- a union's field, as another field of the union may read what is written to it.

It is also the fix of the [Analyse](../analysis.md#applying-a-findings-fix) findings for such fields and locals.
