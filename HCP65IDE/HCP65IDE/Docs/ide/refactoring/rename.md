# Rename

## Rename

**Shift+F6**, or Rename... in the editor's right-click menu: the symbol at the caret, or the name the selection is
in, is renamed everywhere the index has it.  Any symbol can be: a class, struct, union or enum; an enumerator; a
typedef; a namespace; a function; a member function; a variable; a field; a parameter; a local variable; a template;
a template's parameter; or a `goto` label.  A label is renamed with its `goto`s, and the dialog refuses a name
another label of its function has (a label's scope is its function).  A field named in `offsetof(S, m)` is
renamed there too.

What it renames with it:

- a class's constructors and destructor, and every place its name is written;
- a virtual function's overrides, and the function it overrides: they must stay one function (the dialog
  says how many: "Rename 'Fill' and 2 overrides to:");
- the members of other classes a template's body calls by the same name (`mp->Init()` in `CHolder<M>`): see
  [families](index.md#templates);
- its labels in hand written assembly (`_CTank__Fill`, and the length before a name in a parameter list,
  `PC5CTank`);
- with **Rename files**, a type's files.

A macro is renamed too, on its name at a `#define` or a use: every `#define` of the name, its uses, its `#ifdef`,
`#ifndef` and `defined()` tests and its `#undef`s, as the index has them.  A `#define` in code a configuration
leaves out is left as it is (it is a text occurrence).  Refused for a macro the project's configuration or the
compiler defines (it has no `#define` to rename); one a use of which `##` pasting makes (`JOIN(SIZE, _A)` for
`SIZE_A`: the name isn't written there); and a new name another macro has.

The dialog:

| Field | What it does |
|---|---|
| The new name | Starts as the old one, selected. |
| Search in comments and strings | Also renames the old name as a whole word in comments and strings.  For a parameter, only those of its own function: the comments above it and in its body. |
| Search for text occurrences | Also renames it where the index doesn't have it: code a configuration leaves out, macro bodies, the projects' `.txt` and `.md` files.  What it finds this way is unsure, and is listed first. |
| Rename files | For a type with files of its own (below): they are renamed too. |

The two searches are remembered, separately for types and for everything else.  Nothing is changed if a
file has changed since it was indexed.  The changes are one undo.

A file that didn't parse has nothing in the index, so the name in its code isn't renamed.  The status line says
how many places were left and where (`1 place in Broken.cpp, which didn't parse, is left: rename there by hand.`).
With **Search for text occurrences** ticked they are renamed as text occurrences, and nothing is left.  This
isn't said for a local, a parameter or a macro.

Renaming `CPoint::Sum` `Total`: before, the dialog, and after.

![Shapes.cpp with the caret on Sum in CPoint::Sum's definition, and Area calling pcPoint->Sum() below it](../images/refactor-rename-before.png)

![The Rename dialog: Rename 'Sum' to: Total, the two searches unticked, Refactor and Cancel](../images/refactor-rename-dialog.png)

![After: CPoint::Total(void) defined and Area calling pcPoint->Total(), each changed line with a change bar](../images/refactor-rename-after.png)

```{.cpp .no-check}
// Before: Shift+F6 on Fill, renamed Top
class CTank
{
public:
	virtual void	Fill(int iAmount);
};

class CBigTank : public CTank
{
public:
	void	Fill(int iAmount) override;   // renamed too: it overrides it
};

void Start(CTank* pcTank)
{
	pcTank->Fill(2);                     // pcTank->Top(2);
}
```

### A type's files

A type whose name has a one-letter prefix (`CPreprocessor`) has files of its own when they are named by the
rest of its name, its **stem** (`Preprocessor`), in the directory of the file that declares it:

- `Preprocessor.h`, `.hpp`, `.inl`, `.cpp` and `.c`;
- `Preprocessor_<anything>.cpp`, the house style's parts for each platform (`Preprocessor_Linux.cpp`).

The index must have the type declared in one of them, so a file that only shares the name is never taken.
Renamed [`CCPPPreprocessor`], its files become `CPPPreprocessor.h`, `CPPPreprocessor_Linux.cpp` and so on, by
[Rename File](#rename-file), with all that changes.  `PreprocessorHeaderCache.cpp` isn't one of its files,
whatever is in it.

## Rename File

Refactor, **Rename File...** (on the editor tab's menu too), or Rename... on a file in Solution Explorer,
renames a file and everything that names it, as IntelliJ's rename of a file does:

1. the file on disk (with `git mv` if git tracks it, so the rename is staged);
2. every `#include` that finds it, as the compiler would find it (beside the includer for `""`, then the
   project's include directories), whether it is written `"Preprocessor.h"`,
   `"CppCompilerLib/Preprocessor.h"` or `"../CppCompilerLib/Preprocessor.h"`.  Only the file's name in it
   changes; its directories stay.  An `#include` of another file of the same name is left alone.  Includes
   in code an `#if` leaves out are changed too;
3. the item in every project that has the file, in the `.vcxproj` and its `.vcxproj.filters`, changing only
   the file's name there, so the rest of the project file stays as Visual Studio wrote it (the Linux CMake
   builds read their sources from them);
4. every link and snippet path in the workspace's documentation pages that names the file;
5. its editor tab, its place in the undo history, and the index.

The dialog has the new name (its stem selected, not its extension), and:

| Tick | What it does |
|---|---|
| Rename related files | The other files of the same stem in the same directory: renaming `Preprocessor.h` to `CPPPreprocessor.h` offers `Preprocessor.cpp`, `Preprocessor_Linux.cpp` and `Preprocessor_Windows.cpp`, listed under it, each given the new stem with its own ending. |
| Search in comments and strings | The old file name as a word in comments and strings. |
| Search for text occurrences | And in the projects' `.txt` and `.md` files. |

It saves the files it changes, and one undo renames everything back.  What the IDE keeps of the file goes with
it: its open tab; its places in the navigation history, the recent files and edit locations; its bookmarks and
breakpoints; and its results in Find Usages, Find in Files, Find Duplicates, Problems and the hierarchies.  The
file stays in its directory: to move a class to other files, see [Move](move.md).

The status line says what it did: "Renamed Preprocessor.h to CPPPreprocessor.h and 3 more files: 14
#includes in 13 files, 2 projects."

It refuses a name that isn't a file name, one taken on disk or in a project, and a file that isn't one of
the solutions'.  It refuses a name with `&`, `<`, `>`, `"`, `;`, `%`, `$`, `@`, `'`, `?` or `*` in it, new or
old: a project file can't name such a file as the IDE edits it, so it would be left naming one that's gone.  Such a
file is opened and built as any other; it is renamed outside the IDE.
