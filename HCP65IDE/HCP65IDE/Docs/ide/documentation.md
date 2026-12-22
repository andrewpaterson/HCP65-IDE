# Documentation Pages

The IDE treats a project's Markdown pages as part of its code, as the website does.  A page is a `.md` item of a
project, kept next to the code it describes (the website gathers them; see `mkdocs.yml`'s `extra.sources`).

## References to code

A page names code with a reference, a code span in square brackets:

```text
A [`CTextArea`] is drawn by [`CTextArea::Paint`]; [`CShape::Init(int)`] picks one overload.
The header is [`WindowLib/TextArea.h`].
```

A reference names a class, function, variable, enumerator or file the way the website's build resolves it, with
the same code ([`IndexLib/ReferenceResolver.h`]): an overloaded function without its parameters is its first
declaration; a member can be named through a class that inherits it ([`CChars::Split`] is CCharsBase's, its
template base: the class's own members first, then each base's in the order they are written); an enumerator can
leave out its enum; a file is named by the end of its path.  In the IDE:

| You | The IDE |
|---|---|
| Ctrl+B on a reference | Opens what it names where the website's link goes: a function's declaration in its header, a class's definition, a file. |
| Find Usages on a symbol | Lists the pages that name it in their own group, *Usage in documentation*. |
| Ctrl+Q on a symbol | [Quick Documentation](navigation.md#quick-documentation) lists the pages that name it; click one to open it at the reference. |
| Rename a symbol | Changes the references to it in the pages of the open solutions, as it changes code. |
| Rename File | Changes the links to the file in the pages, and the snippet paths (`--8<--`) that name it. |
| Edit a page | Its references are resolved again as you type. |

A reference that names nothing is an error, underlined and in the Problems tab, as the website's build fails on
it.  A plain code span that names a real symbol is a warning: it could be a reference.  A keyword isn't one, even where
a header `#define`s it (`__cdecl`, `restrict`).  A span that isn't C++ but looks like C++ is written with a
language, `` `#!text abs` ``.

What the open solutions don't have (a kernal structure named in a compiler page while only the IDE's solution is
open) is looked up in the website's symbol table, which its build keeps in `.symbols` beside its `mkdocs.yml`:
Ctrl+B still works, but Rename and Find Usages only cover the open solutions.  A page outside them that names an
old name fails the website's next build, with its line.

## Examples

A page's ```` ```cpp ```` blocks are examples that compile: the website's build compiles each as the project the page
is an item of compiles it, and fails on an error with its line.  The page names what they need once, in a hidden
comment under its title:

```text
<!-- cpp
#include "Assembler65Lib/Asm65C64Assembler.h"
char*	szSource;
-->
```

A block of statements is compiled as the body of a function; one that declares (a function written out, a class) as
it is.  A block that shows an edit rather than code that compiles, as the refactoring pages do, is written
```` ```{.cpp .no-check} ````.  The IDE colours both as C++.

## Which website

The website is the `mkdocs.yml` that is an item of a project in the workspace (`Website.vcxproj` has it).
Without one, a project's **Properties...** (in Solution Explorer's menu) can name it, relative to the project's
folder; it is kept in the project's `.hcp65project`.  Without either, references are still resolved against
the open solutions, and links between pages are taken as relative to their page.

## Colours

A page is coloured as Markdown: headings, code spans, HTML comments and fences; a reference in the colour of what
it names (a class, a function...), or as an error when it names nothing; a ```` ```cpp ```` block's C++ by its
words (keywords, strings, numbers, comments).

## The preview

A page's tab shows the page as the website will show it, beside its text, as IntelliJ IDEA's Markdown editor does.
Three buttons at the top right of the tab choose what it shows, and View has the same three commands (no keys to
begin with; the [keymap](settings.md#the-keymap) can give them some):

| Layout | What the tab shows |
|---|---|
| **Editor Only** | The page's text alone. |
| **Editor and Preview** | The text on the left and the preview on the right.  A page opens this way. |
| **Preview Only** | The preview alone. |

![A page in Editor and Preview: its Markdown on the left with its references to code coloured as what they name, the page drawn on the right with its table, and the three layout buttons at the top right](images/documentation.png)

Each page keeps the layout it was left in, in the workspace's `.hcp65user` file, so it opens that way again.

The preview follows the text: after a pause in typing it is drawn again, and the line being typed is kept in view.
In Editor and Preview, scrolling either side scrolls the other to the same line of the page; the
[Editor page](settings.md#editor) of Settings can turn that off.  Text in the preview can be selected within a
paragraph, a table's cell or a code block, and copied.

In Preview Only, Find (Ctrl+F) searches the preview's text, not the page's source: each match is highlighted and marked
on the preview's scroll bar, the current one selected and scrolled to, and Enter, Shift+Enter, F3 and Shift+F3 step
through them in page order.  The preview can't be edited, so Replace (Ctrl+R) opens Find there, and In Selection isn't
shown.  Change the layout with the bar open and it searches what is shown.

It shows what the website's pages use: headings; paragraphs with bold, italic and code; lists; tables (the raw HTML
`<table>` too); code blocks; quotes; admonitions; collapsible blocks; pictures; rules; and mermaid flowcharts and class
diagrams, drawn as the website draws them.  Other raw HTML is shown as its source.  The colours are the IDE's: a
```` ```cpp ```` block is coloured as the editor colours C++; a reference is in the colour of what it names, or the error colour when it names
nothing, as is a link to a page the website hasn't.

A press on a link:

| Link | What it does |
|---|---|
| A reference to code | Opens what it names, as Ctrl+B on it does; Back returns. |
| A page (`other.md#anchor`) | Opens the page in its own tab, at the heading the anchor names. |
| An anchor in the page (`#anchor`) | Scrolls the page to its heading, the text too. |
| Anything else (a web address) | Shows the address on the status line and copies it.  Nothing outside the IDE is run. |

## Building the website

`Website.sln` is the website as a Visual Studio solution: its projects are Makefile projects, and building one
runs its build command (`python3 ../web.py build`).  Their output goes to the Build tab, and its problems, each
`<file>:<line>:<column>: error:`, to the Problems tab.

## Files that aren't text

**Open with System Program**, in Solution Explorer's menu, opens the selected file in the program the system has
for it: a PDF, the 65C64's spreadsheet, a KiCad schematic or board, a picture.
