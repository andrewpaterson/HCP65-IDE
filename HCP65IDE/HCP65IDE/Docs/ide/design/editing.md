# Editing

How the IDE's editing is built: the editor tab, the selection, the clipboard history, the file and code templates
new files and generated code are written from, the startup project and a page's Markdown preview.  What they do for the user is [The
Editor](../editor.md), [New Files and Templates](../templates.md) and [Solutions and
Workspaces](../solutions.md#the-startup-project).

The editing itself (the caret, the selection, box selection, Extend Selection, drag and drop, undo of one text and
the clipboard) isn't the IDE's: it is BaseLib's [`CTextEditing`] and WindowLib's [`CTextEditingInput`], shared by
every text area and field of every application, and its design is WindowLib's [Text
Area](../../libraries/windowlib/text-area.md) and [Input](../../libraries/windowlib/input.md).  This page is what
the IDE adds on top and why.

## The editor tab

An open file is a [`CIDEEditorTab`]: WindowLib's [`CCodeEditor`] in a scroll pane, with the bars round it (the Find
bar, breadcrumbs, sticky lines: [Navigation](navigation.md#the-outline-of-a-file)).  The tab keeps what the edits
thread worked out from its text, each with the editor's change count it was made at: the highlights, the syntax
ranges for Extend Selection, the outline, and the check's problems.  How the edits thread makes them is [The Code
Model](code-model.md).  When the tab is made it turns on the selected text's occurrences
([`CTextArea::SetHighlightOccurrences`]) and makes itself the editor's source of syntax ranges
([`CTextArea::SetSelectionRanges`]).

## The colours

<!-- tests TestCppHighlighterSource TestCppHighlighterSplices TestCppHighlighterRespelledAndRawTokens
TestCppHighlighterInactiveGroups TestCppHighlighterNames TestCppHighlighterHeaderIncludedTwice -->

The edits thread colours a file from the same parse it indexes ([The Code Model](code-model.md#the-edits-thread)):
CppCompilerLib's [`CCPPHighlighter`] makes a sorted list of spans ([`SCPPHighlight`]: line, column, length, kind and
whether it is a declaration) from the preprocessor's side tables and the parser's tokens and tree.  The kinds
([`ECPPHighlight`]) are the comments, the lines conditional compilation skipped, directives, a macro's name where it
is used, keywords, operators, numbers, characters and strings, and each kind of name the parser looked up: a class,
an enum and its enumerators, a function, a variable, a field, a parameter, a label, a member of a type the parser
doesn't know, and a name it didn't find.  A name's declaration is marked ([`CPPHF_DECLARATION`]), so the editor can
draw it apart `#!case TestCppHighlighterSource`.  A macro's expansion is coloured at its name and its arguments as
written, and a string continued over a splice has a span on each line `#!case TestCppHighlighterSplices`.

A span is as long as its token is written, not as the compiler holds it.  An identifier's universal character names
count as they are in the source, over a splice too, and a raw string's backslashes and new lines are its own, with a
span on each of its lines `#!case TestCppHighlighterRespelledAndRawTokens`.

A skipped group is inactive from the line after the directive that starts skipping to the line before the one that
stops it, its comments and nested conditionals too.  Blank lines have no span, and a comment after skipped code keeps
its own `#!case TestCppHighlighterInactiveGroups`.  A header included twice is skipped the second time by its include
guard, but what its first inclusion compiled isn't shown as skipped: only lines no inclusion compiled are
`#!case TestCppHighlighterHeaderIncludedTwice`.

Namespaces, typedefs, type parameters, built-in types with identifier names, and identifiers the parser doesn't look
up (attribute names) have their kinds.  `override` and `final` are keywords where they are specifiers and names
elsewhere `#!case TestCppHighlighterNames`.

The preprocessor's tables the spans come from are in [the front end's design](../../compiler/design/front-end.md).

## Selection

The selection was built from Selection.txt in nine steps, each a commit, all on 2026-11-12 (the plan is in the
history up to HCP65-IDE a8a62b0).  Most of it is in the libraries, so every text area has it:

| Step | Where | What |
|---|---|---|
| Double and triple click | [`SClickCount`], [`CTextNavigation::FindWordAround`], [`CTextNavigation::FindLineAround`] | A word, a line with its line feed; dragging on by words or lines. |
| Gutter | [`CTextEditingInput::StartLineDrag`] | A press on a line number selects the line; the glyph, icon, mark and change bar columns keep their clicks. |
| Drag and drop | [`CTextEditing::MoveText`], [`CTextEditingInput::SetTextDragEnabled`] | The selected text moved, or copied with Control, as one undo step. |
| Occurrences | [`CTextNavigation::FindOccurrences`], [`CTextArea::SetHighlightOccurrences`] | The selected text's other places, found at the next tick, at most 1000. |
| Usages at the caret | [`CIDECaretUsages`], [`CTextArea::SetOccurrenceRanges`] | The IDE's: below. |
| Extend and Shrink | [`CTextEditing::ExtendSelection`], [`CTextEditing::ShrinkSelection`], [`CTextSelectionRanges`] | Control+W and Control+Shift+W, over the text's ranges and those a view adds. |
| Syntax ranges | [`CCPPHighlighter::FindSyntaxRanges`], [`CIDEEditorTab`] | The IDE's: below. |
| Box engine | [`CTextEditing::BoxSelect`], [`STextBox`] | Rows between two corners; typing, paste and cut act on every row as one edit. |
| Box input and drawing | [`CIC_StartDragBox`], [`CTextAreaShapes::AddBox`] | Alt+Shift with the arrows, Home, End or button one; a rectangle on each row. |

Two reviews the same day tidied what the steps had left: the input has one drag with a kind
([`CTextEditingInput`]), the text area's own pass-throughs went ([`CTextArea::GetEditing`] is called instead), the
line commands act on a box's lines ([`CTextEditing::SelectBoxLines`]), and a selection's drag held still past the
view's edge goes on scrolling ([`CFocus::RepeatDrag`]).  The Edit menu has Extend Selection and Shrink Selection
after Select All.

### Usages at the caret

[`CIDECaretUsages`] is polled from the IDE's tick.  Once the active editor's caret has stayed 300 ms on a symbol,
and the index has the tab's text ([`CIDEEditorTab::IsIndexCurrent`]), it finds the symbol as every command does
([`CIDEDocuments::FindSymbolPlace`]) and its places in this file only ([`CIDECodeModel::FindFileReferences`], not
the overrides'), and gives them to the editor; declarations and definitions are drawn in the write colour.  Moving
the caret within them keeps them; moving off, another tab or an edit clears them.  The index has a tab's text when
the change count the edits thread last merged ([`CIDEEditorTab::Indexed`], from [`CIDEEditedFiles::TakeEditedFiles`])
is the editor's; while the solution is indexing nothing is looked up.  A selection hides them and shows the
selected text's own occurrences.

### Extend Selection's syntax

<!-- tests TestCppHighlighterSyntaxRanges -->

The parse the edits thread makes for an edited file's colours also gives every syntax node's range
([`CCPPHighlighter::FindSyntaxRanges`]): each node whose first and last tokens are written in that file (not made
by a macro, not from another file), as lines and columns, sorted, each once.  A node ending in a macro's tokens has none
`#!case TestCppHighlighterSyntaxRanges`.  The
thread puts them in [`SIDEEditedFile::asSyntaxRanges`]; the tab converts them once to ranges of its text
([`CIDEEditorTab::masSyntaxRanges`]) and gives Extend Selection those around the selection, mixed with the text's
own ranges (inside a string or a comment the parser has no nodes).  Lines and columns rather than bytes, as the
highlights are, so a file's carriage returns don't matter.

When the ranges are behind the text, the tab raises [`CIDEEditorTab::GetSyntaxBehindEvent`] and the documents work
the edited tabs out there and then ([`CIDEEditedFiles::UpdateEditedTabsNow`]), on the UI thread, as Find Usages does:
my choice was to parse on demand rather than fall back to the text's ranges.  A header gives only what its
includer's parse reached.

## The clipboard history

The history, its dialog and Paste from History are WindowLib's
([Input](../../libraries/windowlib/input.md#clipboard-history-and-paste-from-history)).  The IDE's part is
[`CIDEPasteHistory`], the history's [`CClipboardChooser`]: it shows WindowLib's [`CPasteHistoryDialog`] over
whichever window asked (the IDE's, or a dialog whose field had the keys), its preview in the code font; the script
watches it, as it does every dialog ([`CIDEScript::WatchDialog`]), so a check can answer it.  Every text in the IDE cuts and copies into
the one history.  Scripted runs detach the clipboard ([`CClipboard::SetDetached`]), so a check never touches what
the person at the machine copied.

## Undo

Undo and redo go through every open file's edits in the order they were made: [`CIDEEdit`] keeps a BaseLib
[`CUndoLog`] fed by each editor's undo events, each editor's own history being its [`CTextUndo`], and doesn't undo
what can't be seen ([`CRevealingUndo`]).  A refactoring's edits of several files, a file it renamed or made, are
one group.  How the refactorings use it is [Refactoring](refactoring.md); a text's own undo is [Text
Area](../../libraries/windowlib/text-area.md#undo).

## File and code templates

Every file the IDE makes and every piece of code its generators write comes from a template, as IntelliJ IDEA's
File and Code Templates: my intent was "templates always", so new files come out consistent.  Built from
CodeTemplates.txt in five steps on 2026-11-16 (the plan is kept beside the code as the record).  Before it, a
refactoring that made a file copied the old file's licence comment, guard form and blank lines; that inference is
gone, and only what a template can't know (the class's text, its includes) is taken from the code.

### TemplateLib

The engine is a library of its own, HCP65-IDE's TemplateLib, on BaseLib only, tested by TestTemplateLib.  It is a
subset of Apache Velocity, so a template written for IntelliJ or CLion works here and the other way:

- [`CTemplateText::Parse`] parses a template once into nodes ([`STemplateNode`]: text, references with method
  chains, `#!text #set`, `#!text #if`, `#!text #foreach`, `#!text #parse`, `#!text #include`) and expressions
  ([`STemplateExpression`]), or gives an error with its line and column.  A word after `#` that isn't a directive
  is text, so `#!text #include "x.h"` and `#!text #ifndef` pass through; a C++ `#!text #else` or `#!text #end` is
  written `\#else`.
- [`CTemplateText::FindSpans`] gives what its lexer reads (references, directives' words, comments, and where it
  stopped with an error), so the File and Code Templates page colours, and Save File as Template escapes, just
  what the engine would read, with no list of its own.
- A line with only directives and comments on it is taken out with its line end (Velocity 2's "lines"), so a
  template can have its `#!text #if` on lines of their own.
- [`CTemplateText::Evaluate`] applies it with [`CTemplateValues`] (strings and lists, a `#!text #foreach`'s
  variable over any of its name) and a [`CTemplateIncludes`] that finds what `#!text #parse` names.  A reference
  with no value is written as it is, as Velocity does; [`CTemplateText::FindMissing`] lists them, for New's dialog
  to ask.  An include that parses itself (20 deep) or a `#!text #foreach` past 10,000 stops with an error rather
  than running for ever.
- Strings have Java's methods (`#!text toUpperCase()`, `#!text substring(i, j)`, `#!text replace(a, b)` and the
  like) and three of the IDE's own that Velocity has no word for, kept as methods so the syntax stays Velocity's:
  `#!text toUpperSnakeCase()` ("IDEMoveClass" gives "IDE_MOVE_CLASS", the include guards' rule),
  `#!text toLowerSnakeCase()` and `#!text withoutPrefix()` ("CKeg" gives "Keg").

### In the IDE

[`CIDEFileTemplates`] has every template by its tab (Files, Includes, Code) and name: the built-in ones, compiled
in, and the Default and Workspace schemes' changes, read from each scheme's `#!text fileTemplates` directory (a
template's text in `#!text <Tab>\<Name>.ft`, all of them listed in `#!text Templates.xml`) when a solution opens
([`CIDESolutions::ReadFileTemplates`]).  Each scheme's template is an entry of its own, the latest used, so taking
a scheme's away ([`CIDEFileTemplates::Remove`]) gives the one under it back, as IntelliJ's Reset does.  It is the
[`CTemplateIncludes`] its templates' `#!text #parse("File Header")` reads.

- The predefined variables are filled by one function for every caller, [`SetIDETemplateFileVariables`]: the file's
  and class's names, the guard, the project, the directory, the dates, the author (Settings' field, else git's
  user.name) and the project's licence.
- A project's licence is kept in a file of the IDE's beside its `.vcxproj`, `#!text <Project>.hcp65project`
  ([`SProjectProperties`], IndexLib's), as the `.vcxproj.user` is the user's own: LGPL 3
  unless set, chosen in the project's Properties.  The checks' projects have `#!text Licence="None"`, as their
  files have no licence comment.
- The refactorings that make files (Move Class, Copy Class, Extract Superclass, Interface and Class) write them
  from C++ Header and C++ Source ([`CIDEMoveClass::AppendNewFileText`]); the generators write from the Code tab
  (Definition Banner, New Function Body, Getter and Setter Body, Template Interface Comment).
- The built-in templates write, byte for byte, what the IDE wrote before there were templates: every check passed
  unchanged when the generators moved onto them, which was the proof that nothing changed.
- [`CIDEFileTemplatesPage`] is the Settings page; [`CIDENewFile`] is New (Alt+Insert, File, New) and Save File as
  Template.  New's files are added to the project and its filters ([`CVcxProject::AddItem`]) and to a
  CMakeLists.txt that lists the files beside them, staged in git and opened, and one undo takes them away
  ([`CIDEMoveClass::BeginCreating`]'s machinery: the undo log keeps where New put them, for the redo).

### New Project

A project template isn't a TemplateLib template: it is a folder that builds as it is, and making a project is
copying it and rewriting what names it ([`CProjectTemplate`], BuildLib's, as it reads and writes every project file
kind; NewProjectPlan.txt).

- [`CProjectTemplate::Make`] copies the folder into a temporary folder beside the target and renames that into
  place, so a failure leaves nothing half made.  The word is replaced in three cases, each only where it is a whole
  part of a name: `Squares` with no small letter or digit against it (so `SSquaresJob` changes); `squares` with no
  letter or digit; and `SQUARES` with no capital or digit.  `Squaresque` doesn't change.
- A `.sln`, `.vcxproj` or `.filters` keeps its line endings and BOM; each project's and solution's GUID is given a
  new one everywhere it is written.  A relative path in a project, solution, workspace, card or run
  configuration that leads out of the template's folder is written again from the made project's folder; one that
  stays inside is left.
- [`CIDENewProject`] is the command and what Create does after: it stages the made folder in the working tree it is
  in, or, outside one and ticked, runs GitLib's [`InitGitRepository`], writes the `.gitignore` and calls
  [`CGitRepository::AddAll`].  It keeps the template and location in `Settings.xml`.
  [`CIDENewProjectDialog`] is the dialog; WindowLib can't hide a component, so the git box changes its caption.  A
  label is one line, so the description is a read-only [`CTextArea`] with word wrap, wrapped to the width the form
  gives it as the dialog is resized; it takes no focus or selection, as a label doesn't.
- A made coprocessor project's card is made from HCP65's blank image when F5 runs: the other solutions' programs
  are put on it ([`CBuildWorkspace::ApplyRunConfiguration`]), and a file that isn't built yet is named with the
  solution that builds it ([`FindBuildingSolution`]).
- The checks make every template and build it, and debug-coprocessor debugs a made project.  new-project-wraps
  resizes the dialog (its scripted edits' `size:`, run once it is drawn) and checks the description's rows.

## Reformat Code

[`CCodeFormatter`] (TemplateLib) lays a text out in the house style and [`CIDEReformat`] is its command.  The
formatter reads the file's own text, not the parsed unit: code an `#if` leaves out is laid out too, and a file
that doesn't parse still is.  It cuts the text into tokens (white space, line ends, comments, directives,
literals, names, punctuators), works out each brace's kind and each statement's start
([`CCodeFormatter::FindStructure`]), and then only changes, adds or removes white space tokens, but for a banner's
comment lines.  So the code's own tokens are never touched, and what it can't tell from tokens alone it leaves.
Its result is edits ([`SCodeEdit`]), each only the white space that differs, which the IDE makes as one edit of
each file ([`CIDETextEdits`]) and one undo of them all ([`CIDEFileEdits`]).

The rules were measured from CommonLibraries' 3,819 sources before any were written (a prototype, then the C++,
which gives the prototype's text on all 8,231 files of CommonLibraries, HCP65-IDE and HCP65's libraries and
kernal).  What the measuring settled:

- `case` and access labels level with their `switch` and `class` (3,406 of 3,739 cases), directives at the margin
  (all 20,829), braces on their own lines (68,840 to 10), `char* p` (59,907 to 351).
- A run's column isn't always the least it could be: half the headers' runs are lined up further right.  So a run
  keeps the column its names were put in: a name a tab takes further than it need go votes for its column, and
  only with no such name is it the commonest first tab stop after a type.  A type too long for the column has
  one tab, and doesn't move the others.
- One statement a line isn't a rule: nearly all of the 120 lines with two are matrix code laid out as tables
  (`Float4x4.cpp`).  For the same reason white space is only ever added, never taken out or made one space.
- A class's friends and macros ([`CONSTRUCTABLE`]) are at the margin, and its members can be written further in so
  their types line up after `virtual`: both are left.

Formatting twice changes nothing: only names with room to spare vote for a run's column, and the names put in
it have ([`CCodeFormatter::AlignRun`]).

## The startup project

A solution can have several applications, its projects that aren't static libraries (an HCP65 program's projects
are Makefile projects, so they count).  The startup project is the one built into the solution's program and run,
as Visual Studio's: the one chosen, kept by name in the workspace file (`#!text StartupProject="X"` on its
`#!text <Solution>`, written only when one was chosen), else the solution's first application
([`CBuildWorkspaceSolution::GetStartupProject`]).

- An HCP65 build links the whole solution into one program, so it builds only the startup project and the libraries
  ([`CBuild::GetProjects`] with one application); GCC and MSVC builds still build every application, as Visual
  Studio does.
- A run configuration with no tool, on a GCC configuration, runs what GCC linked of the startup solution's startup
  project, in the project's folder ([`CGCCBuild::GetExecutablePath`], from [`CIDEDebugging`]).  MSVC has no such
  default.
- Solution Explorer's Set as Startup Project ([`CIDESolutions::SetStartupProject`]) chooses it, and Solution Explorer
  shows it bold ([`CSolutionExplorer::IsStartupNode`]).
  `hcp65build -startup <project>` chooses it on the command line ([`CBuildCommandLine`]).

Its tests are TestBuildLib's, on Input/Workspace/Tools (First, Second and a shared library), and the checks
startup-project-default, -set, -library and -build (`#!text HCP65_IDE_STARTUP_PROJECT=<solution>:<project>`, the
script's `#!text printstartup` and `#!text printworkspace`).

## The Markdown preview

A documentation page's tab ([Documentation Pages](../documentation.md#the-preview)) has a
[`CIDEMarkdownPreview`]: a grid of a toolbar (a stretch, then the three layouts' buttons, at the right) over a
[`CSplitContainer`] of the editor's scroll pane and a [`CRichView`] (WindowLib's [Rich
View](../../libraries/windowlib/rich-view.md)).  [`CIDEEditorTab::MakePreview`] puts it in the tab's holder in the
editor's place.  Editor Only hides the split's second side; Preview Only swaps the sides and hides the editor.
[`CIDEMarkdownPreviews`], a feature and a part of the workspace's user file ([`CIDEUserPart`]), makes one for each
page tab opened, owns the View commands, keeps each page's layout (`#!text <PreviewLayout File="..."
Layout="..."/>`), and takes the link presses.

The page is parsed on the edits thread, with its colouring ([`CIDECodeModel::ParsePage`], [The Code
Model](code-model.md#the-edits-thread)), and the [`CMarkdownDocument`] is handed to the preview with the change count
it was made at.  The preview turns it into a [`CRichDocument`] ([`CIDEMarkdownPreview::MakeRichDocument`]) on the UI
thread: each block kind to its rich kind; a reference's run in its symbol kind's highlight colour (the editor's own,
[`CMarkdownHighlighter::GetSymbolHighlight`]) or, unresolved, the theme's failure colour; a page link the site
hasn't in the failure colour only when there is a site (without one every page link would be red); a ```` ```cpp
```` block coloured line by line by [`CMarkdownHighlighter::HighlightCppLine`], as the editor colours it; a mermaid
flowchart's nodes and edges to a rich diagram, a class diagram to a rich diagram holding the model the website's
pages draw ([`CPageDiagrams::MakeClassDiagram`]).  Each link's target is its index in the document's links, so a press
([`CIDEMarkdownPreviews::LinkPressed`]) finds the parsed link: a reference opens its place
([`CIDEDocuments::OpenLocation`], so Back returns), a page opens at its anchor's line (found in the open tab's parse,
or a parse of the file), an anchor scrolls both sides, anything else is copied.  The view keeps its components when
the new document shows the same ([`CRichBlock::Equals`]), so typing in a paragraph doesn't rebuild the page.

Scrolling is by source line, as [`CDiffView`] keeps its sides together: the editor's top line and the fraction of it
scrolled off become the view's height for that line ([`CRichView::FindLineY`]), and the view's top
([`CRichView::FindLineAtY`]) the editor's line.  Each side's scroll it sets is remembered, so the other side's
answer to it isn't taken as a new scroll and the two don't chase each other.  The first document scrolls the view to
the editor's top line; an edit after it keeps the caret's line in view, scrolling as little as it can.  A view that
isn't laid out yet can't place a line, so those scrolls wait ([`CIDEMarkdownPreview::Poll`], from the content's tick).

Find in Preview Only searches the preview (my decision 9 below): [`CIDEFindBar`] keeps whether it is searching
the preview, and then runs its search over the rich view's text areas in page order ([`CRichView::GetTextArea`]), each
match a range in its area and its area's index beside it.  Each area that has matches gets its own layer of highlights,
made the first time; the layers are forgotten when the view makes its components again ([`CRichView::NumBuilds`]), which
is also the change count [`CIDEFindBar::Update`] searches again on.  The matches are marked on the preview's scroll bar
([`CIDEFindBar::ShowPreviewMarks`]), a mark for each line of an area with one, at the area's place in the view's body;
as a new width wraps the text again, the marks are placed again whenever the body's height changes, or once a match's
area is laid out.  The current match is selected in its area, whose [`CTextArea::ShowCaret`] scrolls the preview's pane
to it.  Replace and Replace All do nothing there and In Selection is taken out of the bar's row
([`CIDEFindBar::ShowInSelection`]); the bar checks the layout at each tick, so it changes over to the editor and
back.

The preview's family is Inter at 14 pixels (its italic `InterVariable-Italic.ttf`), with the symbols the pages use
(bullets, dashes, quotes, arrows) added to its characters; its code family is the editor's.

## Checking it

The editor's checks drive it through the script ([Checking the IDE](../checks.md)): editor-clicks,
editor-gutter-select, editor-drag-text, editor-occurrences, editor-caret-usages, editor-extend-selection,
editor-box-selection, editor-paste-history and editor-paste-block, with steps such as `#!text doubleclick:L:C`,
`#!text gutterclick:L`, `#!text dragtext:`, `#!text printoccurrences`, `#!text printcaretusages`, `#!text extend`,
`#!text shrink`, `#!text keys:<keys>` and `#!text printbox`.  The templates' checks are new-class, new-class-undo,
new-class-refused, new-asks-variables, new-header, save-file-as-template, settings-templates (with
`#!text HCP65_IDE_TEMPLATE_EDITS`), settings-templates-keep, definitions-generate-scheme, project-licence and
move-class-licence.  The preview's are docs-preview, docs-preview-layouts, docs-preview-layout-kept,
docs-preview-links, docs-preview-scroll, docs-preview-scroll-off, docs-preview-edit and docs-preview-find, on a page
made to have every construct (`Checks/Input/Docs/Docs/preview.md`), with `#!text printpreview`,
`#!text previewlink:<text>` and `#!text previewscroll:<line>`.  The compiler's index page, its flowchart drawn, was
looked at in a snapshot.

Two things met building the selection: two presses within 4 pixels in quick succession are now a double click, so a
test presses somewhere else first; and the scripted IDE has no keyboard device to hold Control, so dragging text to
copy it is tested in TestWindowLib, not by the checks.

## Decisions

- Selection (2026-11-12): Extend and Shrink Selection, box selection, and the pointer's extras; not
  multiple carets.  Extend Selection parses on demand when the syntax ranges are behind.  Box selection is Visual
  Studio's (Shift+Alt with the arrows or a drag, every line edited).  The occurrences are both the selected text's
  matches and, as IntelliJ's, the usages of the symbol at the caret from the index.
- How a box and the line commands meet was left to the session (2026-11-12): back tab, delete line, duplicate and
  cut line act on the box's lines; enter and deleting a word end the box at its caret corner.
- Clipboard history (2026-11-12): "as close to IntelliJ as possible"; the rest is [Input's
  decisions](../../libraries/windowlib/input.md#decisions).
- Templates (2026-11-16): every file a refactoring makes is written from them, always.  Not Live
  Templates, which are a feature of their own; the engine is the one they would use.  T1: the File Header picks the
  licence by a project setting with `${PROJECT_NAME}` in it, every project meant to be LGPL (the AGPL was chosen by
  mistake on GitHub).  T2: the second scheme is the workspace's, not the solution's.  T3: Velocity's syntax, the
  IDE's own string functions as methods.  T4: `${AUTHOR}` from a Settings field, else git's user.name.  T5: New on
  Alt+Insert, not Control+Shift+A.
- The startup project (2026-11-11): I asked for one ("we have a startup solution but not a startup project
  within a solution - shouldn't that be a thing?") and for the run configuration side to be built properly.  What
  an application is, the first application as the default, an HCP65 build building only it and GCC running it were
  the session's choices, which I haven't reviewed.

- The Markdown preview (my decisions, 2026-12-06, `MarkdownPreviewPlan.txt`): the parser is IndexLib's; selection is within
  one block; the raw HTML the pages use is rendered, other HTML shown as its source; the mermaid flowchart is drawn, its
  layout SupportLib's [`CGraphLayout`]; a page opens in Editor and Preview, IntelliJ's default, and keeps the layout it
  was left in, in the workspace's `.hcp65user`; scroll sync both ways; the IDE's dark colours; an external link is
  copied, nothing outside the IDE run.  After it was built: Find in Preview Only searches the preview (decision 9).
  Replace not offered there, and F3 with no bar open opening it on the preview were the session's choices; In Selection
  shown only where it applies, and always in the editor, selection or not, mine.

- New Project (my decision, 2026-12-10): no IDE check makes a project from a template of your own; won't do, as
  TestBuildLib's tests make one.

## Not done

- Selection: multiple carets (not chosen); the status line doesn't say "Parsing..." before an on-demand parse (it
  would only show after it); the guard for ranges still behind after that parse (a tab whose project has gone)
  isn't checked; Alt+drag isn't checked in the IDE (the window manager may take it), only in TestWindowLib.
- Caret usages: an edited tab after the index is rebuilt from the files isn't checked.
- Reformat Code: no Optimise #includes with it (IntelliJ's tick), as [`CIDEIncludes`] works on the active file
  only; no Settings page (nothing in the house style turned out to vary but the banner, which is a template); it
  doesn't split two statements on a line or wrap a long one; and `*`, `&`, `<`, `>` aren't spaced, which needs the
  types.
- Templates: Overriding Function Body and Forward Declaration were planned and not made, as nothing writes them;
  `${NAMESPACES_OPEN}` and `${NAMESPACES_CLOSE}` are empty; of the variables the plan listed, `${SOLUTION_NAME}`,
  `${BASE_CLASS}`, `${BASE_INCLUDE}` and `${FORWARD_DECLARATIONS}` aren't set (a refactoring hands a template only
  `${INCLUDES}` and `${BODY}`); no Live Templates; no Other tab.
- The startup project: MSVC has no default run of it.
- The Markdown preview: ```` ```asm ```` blocks are plain, as the IDE doesn't colour assembly; keeping the caret's
  line in view with scroll sync off isn't checked.
