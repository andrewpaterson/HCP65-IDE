# Navigation

How the IDE's navigation is built: going from a symbol, moving in a file and between files, what a name is, the
hierarchies, finding text, Find Usages, Find in Files, Find Duplicates and the Go to dialog.  What each does for
the user is [Finding Your Way](../navigation.md); the index the symbol features ask is the [code
model](code-model.md).  Every feature copies IntelliJ IDEA's, and each is a class of its own reached through
[`CIDEContent`]'s getters, with its commands named in the keymap ("Navigate.GoToImplementation") so their keys can
be changed.

Most of it was built from one plan, NavigationPlan.txt (2026-11-20 and 21, kept beside the code as the record), whose
aim was code kept reusable.  It was arranged by what the features share, twelve shared pieces built once each with
their first user, and the features thin users of them.  Find Usages' tool window, the Go to dialog and Find in Files
came before it; the plan made them users of the same pieces.  Most of what it left was built from
NavigationGapsPlan.txt (2026-12-06), also kept as the record.  [`Navigation.txt`] lists what IntelliJ has that
the IDE hasn't: a list to choose from, not to finish.

## The symbol at the caret

Every command that works on the symbol at the caret finds it with [`CIDEDocuments::FindSymbolPlace`], so they all
agree where that is, and asks [`CIDECodeModel::GetSymbolAt`] for its key and kind.  Before a command that needs the
index to have the editor's text (Find Usages, Rename, Go to), [`CIDEEditedFiles::UpdateEditedTabsNow`] gives the
edited tabs to the edits thread at once rather than after its pause; [`CIDEEditorTab::IsIndexCurrent`] says whether
a tab's text is what the index has.

What the index knows and doesn't decides how a feature is made:

| Feature needs | Comes from |
|---|---|
| Base and derived classes | [`CIDECodeModel::FindClassBases`], [`CIDECodeModel::FindClassDerived`] |
| Overrides, both ways | [`CIDECodeModel::FindOverrideLocations`], and from them [`CIDECodeModel::FindSuperMethods`] and [`CIDECodeModel::FindImplementations`] |
| Callers and callees | [`CIDECodeModel::FindCallers`]: the function's places that are calls, by the function each is in; [`CIDECodeModel::FindCallees`]: a scan of every symbol's call places for those inside the function |
| A variable's type | Not in the index: [`CIDENavigator::FindTypeOf`] reads it from the declaration's syntax ([`CIDERefactorUnit::FindDeclaredTypeName`]) |
| An expression's type | The checked parse ([`CIDEIntroduceVariable::FindCaretExpressionType`]), only where the symbol at the caret gives nothing |
| A macro | The index's symbol `#!text #NAME` ([code model](code-model.md#the-index)); one the index hasn't (in code a configuration leaves out) from the files' text, [`CIDEConvertMacro::FindDefine`] |
| What a file declares, in order | Not in the index: the file's outline (below) |

## Going to places

A "go to" ends in [`CIDENavigator::GoToTargets`]: no target, and the status line says so; one, and it is gone to;
several, and a chooser under the caret lists them with a preview.  Go to Implementation, Super Method, Type
Declaration, Related Symbol, Control+click, the gutter's override marks and the usages popup all end there.  Go to
Source keeps its own rule for the one place it wants.  Build is on Control+F9 so that Go to Type Declaration can have
Control+Shift+B.

The chooser is WindowLib's [`CChooserPopup`] (a filter field or none, a list, a preview, a button), each row made
by [`AddNameRow`] as the Go to dialog's are: the icon, the name with its matched characters, where it is, dimmer.
The IDE's [`CIDEChooser`] fills it with places and opens it under the caret ([`CIDEChooser::OpenAtCaret`], at
[`CIDEDocuments::GetCaretPoint`]); its preview is a [`CIDELocationPreview`], which shows a file as its editor has
it if it is open and has the edits thread colour it a moment later.  The usages popup, File Structure, Recent
Files, Recent Locations, the Switcher, Select In, Quick Definition and the breadcrumbs' siblings are all
[`CIDEChooser`]s.

Select In ([`CIDERecent::ShowSelectIn`]) lists only the targets that apply to the active file, keeping which is which
in its own list: Bookmarks when the file has a bookmark ([`CIDEBookmarks::SelectIn`] selects the nearest to the
caret) and Problems when it has a problem ([`CIDEProblems::SelectIn`], the first at or after the caret).  A results
window selects a row by its data with [`CIDEResultsPane::SelectResult`], which neither opens nor previews a place.

Everything that opens a place goes through [`CIDEDocuments::OpenLocation`] or [`CIDEDocuments::OpenFile`], which
tell [`CIDENavigationHistory`], so every jump is on Back.  Back and Forward are the session's: a hundred places, a
move of ten lines or more from where the caret had stayed for a second counting as one.  Going back or forward
([`CIDENavigationHistory::GoToLast`]) drops the places whose file can't be opened, and those on the caret's own line,
until one opens.  If none does, the caret and the other list are left as they were.

The places kept follow their files' edits: the history's (Back, Forward and the places edited), the results
windows' (Find Usages, Find in Files, Duplicates, the Hierarchy, Bookmarks, Problems with its Inspection Results tab,
and TODO) and the breakpoints.
[`CIDEDocumentAnchors::DocumentChanged`] calls each one's `#!text AdjustPlaces` (the results windows' through their
one list, [`CIDEContent::GetResultsWindows`]), and each moves its places with [`AdjustIDEPlace`].

When a tab is closed with edits that weren't saved, the places go back to where they are in the file on the disk
([`CIDEDocumentAnchors::RestorePlaces`]).  The edited text and the file are diffed ([`MakeIDESavedLines`]) and each
place's line is looked up, since an edit that took lines out doesn't say enough to be run backwards.  The file is
indexed again from the disk too ([`CIDEEditedFiles::ReindexDiscarded`]).

Control+click is the text area's link press ([`CTextArea::SetLinkEvent`]): with it set, Control and the left button
press the link instead of starting a selection drag, and [`CIDENavigator::LinkPressed`] puts the caret on the name
and goes where Go to Source would.  There is no middle click to go to a declaration.

## What a name is

What is shown about a name where it is written is four features, one for each popup:

- [`CIDELinkInfo`]: the link and declaration with Control held;
- [`CIDEQuickDefinition`]: Quick Definition;
- [`CIDEParameterInfo`]: Parameter Info and Type Info (one popup over the caret's line);
- [`CIDEQuickDocumentation`]: Quick Documentation and the tool tip over a name, which write the same text.

None has a hover or caret event to hear.  The link, Parameter Info and Quick Documentation each have a `Poll`
([`CIDELinkInfo::Poll`], [`CIDEQuickDocumentation::Poll`] ...) that, each window tick, asks the focus where the
pointer is and whether Control is down, and the editor where its caret is.  Quick Definition is shown by its
command.

The link is an underline layer of the editor's ([`CTextArea::AddUnderlineLayer`]), and the pointer is [`NC_Hand`]
over it ([`CIDELinkInfo::ShowLinkAt`]; [`CIDELinkInfo::ClearLink`] puts back the editor's [`NC_Text`] I-beam).  The
link's, Parameter Info's and Quick Documentation's popups are [`CInfoPopup`]s, which take no keys, so Escape is heard
by the editor ([`CIDEContent::QuickInfoEscapeAction`] hides the tool tip, Quick Documentation and Parameter Info,
whichever are shown).  Quick Definition's is a chooser ([`CIDEChooser`]), which Escape closes.  A tip of the pointer
resting on a name, the tool tip or the debugger's data tip, shows only while no other popup is open
([`CIDEFeature::CanShowRestingTip`]).

What is shown is read from the declaring file's text, not from a parse ([`ReadIDESymbolInfo`],
[`ReadIDEDeclaration`]): a declaration is the statement its name is in, from the end of the statement or block before
it to its body or semicolon; a parameter's is between the commas round it.  That needs nothing but the text and is
quick enough to do as the pointer moves.  The comment ([`ReadIDEComment`]) is the `//` lines directly over the
definition, or a `/* */` comment ending directly over it, or the `//` or `/* */` after it on its line (a Doxygen `<`
after the marks taken off), else the declaration's, without the marks, a block comment's stars down its side or a
banner's rules; no markup is read from it (no Doxygen; comments aren't Markdown).  [`ReadIDESymbolDocumentation`] adds
the documentation pages that name the symbol, from the index's places of usage [`CPPUT_Documentation`], at most eight.
Twenty lookups of three symbols' documentation took 3 to 6 ms together (Release x64, the ModPlay workspace, files not
open, 2026-11-26), so nothing is cached.

Parameter Info finds the call from the text before the caret ([`FindIDECall`]: the innermost open bracket after a name
that isn't a statement's), and lists the functions of that name that [`CIDECodeModel::FindSiblingFunctions`] gives,
then those [`CIDECodeModel::FindUsingFunctions`] gives: every function of the name in a scope that one of the class's
using-declarations names, found by the index's references of usage [`CPPUT_Alias`] whose container is the class.  A
call that resolves to the base's function itself (`p->Set(1)` on a `CDerived*`) lists the base's only.  Type Info
gives a name's declared type as it is written; for an expression it is the checked parse.

Type Info and Go to Type Declaration on an expression parse and check the file at each press, and only where the
symbol at the caret gives nothing: 47 ms in BaseLib's CalculatorParser.cpp, 1.7 s in IDEUsages.cpp (2026-11-21), over
the aim of about 100 ms from the key to the answer.  The wait is kept rather than leaving the feature out or parsing
on a thread.

A macro's name the index hasn't (in code a configuration leaves out) falls back to [`CIDEConvertMacro::FindDefine`],
which reads the files' text: a place the name is written is its `#define`'s if `# define` is all before it on its
line.  A name that isn't a macro costs 2 to 3 ms over the IDE's 190 files (2026-11-21), so the pointer asks it too.

Quick Documentation's press on a place or a page is acted on at the next tick: a press on a popup that can't have
the keys takes them from the editor ([`CFocus::GetPressEvent`] is heard, not an action of the popup's).  The
popup's scrolling keys go before the editor's own Page Up and Page Down by [`CInputAction::SetGoesFirst`].

## The outline of a file

[`CIDEOutline`] is what a file declares, in order and nested ([`SIDEOutlineEntry`]: kind, name as written, what
follows it, whether it is a definition, where its name and all of it are, the entry it is in).  It is gathered in
the IDE by a walk of the syntax tree the edits thread already has ([`CIDEOutline::Gather`]), not by the index, so
nothing in CppCompilerLib changed.  Its entries have no index keys and no access.

[`CIDEOutline::GatherMacros`] adds the file's own `#define`s from the preprocessor's places in the same parse
([`SMacroPlace`]), each at the top level.  It leaves out the include guard (the first `#ifndef` with only comments
before it, and a `#define` of its name next) and a name `##` pasting made.  A `#define` has no body to be in, so
[`CIDEOutline::FindEntryAt`] passes over macros, but for the Structure window and File Structure, which select the
`#define` the caret is on, as CLion's do.  The breadcrumbs, the sticky lines and Next Method don't stop at them.  The
Structure window's Hide Macros is [`CIDEStructurePane::SetShowMacros`], kept in the settings.

A tab keeps its outline with the change count it was parsed at.  What needs the outline at once (File Structure, Next
Method) has the tab parsed then and there, as Extend Selection does; what only shows it waits for the thread.

[`CIDEStructure`] reads it for File Structure, the Structure tool window ([`CIDEStructurePane`]), Next and Previous
Method (by [`FindIDEStepPlace`], the stepping that changed lines, bookmarks and highlighted usages use too) and Go
to Line ([`CPromptPopup`]).  It keeps each editor's breadcrumbs ([`CIDEBreadcrumbs`]) and sticky lines
([`CIDEStickyLines`]) up to date by polling at each tick ([`CIDEStructure::Poll`]).  The bars round an editor are
its tab's: [`CIDEEditorTab::SetTopBar`] (the Find bar), [`CIDEEditorTab::SetBottomBar`] (breadcrumbs) and
[`CIDEEditorTab::SetOverlay`] (sticky lines), round the holder the dock is given ([`CIDEEditorTab::GetHolder`]).

The brace commands (Control+Shift+M, Control+[ and Control+]) are WindowLib's, from the text alone, in every text
area: a bracket in a string or a comment counts.

## Marks on lines

The gutter has a column of icons for each kind of mark after the debugger's glyph column
([`CCodeEditor::SetIconColumns`]), so a line can have a breakpoint, a bookmark and an override mark.
[`CIDEBookmarks`] has the first column and [`CIDEMarks`] the second, both two characters wide.

An override mark has a character saying which it is, `^` for a function that overrides, `v` for one overridden
or a class with derived classes, `x` for both, but is drawn as IntelliJ's icon
([`CCodeEditor::SetLineIconCel`], [`CIDEIcons::CreateOverrideIcon`]): a ringed O, blue or green, and an arrow up
in red, down in grey, or both, the ring cut away round the arrows.  The override marks are
worked out on the main thread when the active tab's outline or the index changes ([`CIDEMarks::Poll`]), for at most
2000 of a file's functions and classes.

The gutter's right-click menu is [`CIDEBookmarks`]'s ([`CIDEBookmarks::CreateGutterMenu`], given to every editor
with [`CCodeEditor::SetGutterContextMenu`]).  Its items are made as it opens ([`CIDEBookmarks::GutterMenuOpening`])
for the line and column under the pointer ([`CCodeEditor::FindPointerColumn`]).  They are Annotate with Git Blame
and a separator ([`CIDEAnnotate::AddGutterItems`]), then IntelliJ's bookmark items from its `EditorGutterPopupMenu`
group: Add or Delete Bookmark, Remove Mnemonic, and Add Mnemonic Bookmark..., Assign Mnemonic... or Change
Mnemonic....  On the git annotations' column the menu is [`CIDEAnnotate`]'s alone: Close Annotations, Copy Revision
Number and Show Diff.  IntelliJ's Rename Bookmark and Add Bookmark to Another List are left out, as the bookmarks
here have no descriptions or lists, and so are its soft wrap, appearance and gutter icon settings, which the IDE
doesn't have.  The check is bookmarks-gutter-menu, with the steps `#!text guttermenu:L` and
`#!text guttermenuclick:<item>`.

The scroll bar's marks ([`CScrollBar::SetMarks`]) are on its own track, under the thumb: Find's matches, bookmarks,
changed lines in their bars' colours, kept usages, and the active check's problems.  Highlight Usages in File is a
second highlight layer of the editor's ([`CTextArea::AddHighlightLayer`]); an edit ends it, as the layer's ranges
are of the text as it was.

Next and Previous Highlighted Error ([`CIDEProblems::NextHighlightedError`]) step through the problems the active
tab's last check found ([`CIDEEditorTab::GetProblems`], the ones it underlines), by [`FindIDEStepPlace`] round the
file's ends: its errors, or its warnings when it has none, as IntelliJ's default.  A problem is a place of no width,
so the caret on one steps to the next.

IntelliJ's Show Bookmarks popup (its Shift+F11, here Step Out) isn't built: the Bookmarks tool window (Alt+2) is
the list.  The bookmarks, the
recent files and Go to's recent classes and symbols are parts ([`CIDEUserPart`]) of the
workspace's `.hcp65user` ([`CIDEUserFile`]), which several features write a part of.

## Between files

[`CIDERecent`] keeps the files shown in editors, most recent first and closed ones too.  It hears of the editor in
front from [`CIDEDocuments::SetActiveTab`], which every change of the active tab goes through, and of a closing tab
from [`CIDEContent::PaneClosed`].  The places edited are kept by [`CIDENavigationHistory`], which keeps Back's and
Forward's places too: it hears of edits from [`CIDEDocumentAnchors::DocumentChanged`] (an edit within three lines of
the last is the same place) and has Last and Next Edit Location.  The fifty most recent files are
written to the `.hcp65user` two seconds after they change, only where settings are kept
([`CIDEContent::IsKeepingSettings`]), so a check on a solution in the repository leaves no file beside it.

The Switcher, with Select Next and Previous Tab, is [`CIDESwitcher`]: a [`CIDEChooser`] of its own with nothing to
type in, whose list hears Control let go.  It lists the open files in [`CIDERecent`]'s order, then the tool windows.

The tool windows' keys, Hide All Tool Windows and Jump to Last Tool Window are [`CIDEToolWindows`].  A tool window
"has the keys" when it is in front and the window's focus is in its pane.  The last tool window is found as the
content ticks ([`CIDEToolWindows::Poll`]), not from the dock's active pane event: as a pane is hidden, the tab that
comes to the front is the active pane for a moment.

What Hide All hid is kept, each with its dock restore place ([`SIDEHiddenToolWindow`]), until it is put back.  The
restore place says what the window was (docked, floating or auto hidden), and WindowLib puts a hidden pane back as
that ([`CDockRestorer::Reopen`]), so Hide All hides floating and auto hidden windows too.  The list is kept in the
workspace's layout file, a `<HiddenByHideAll>` tag of the IDE's own ([`CIDEToolWindows::WriteHidden`] and
[`CIDEToolWindows::ReadHidden`], through the dock listener's [`CIDEContent::LayoutWriting`] and
[`CIDEContent::LayoutRead`]).  Building it found a docking bug, fixed in WindowLib ([`CDockRestorer::DockDefault`];
[Docking](../../libraries/windowlib/docking.md)).

## How paths are shown

[`CIDEPaths`] shows a path as the user reads it ([`CIDEPaths::AppendShown`]): from the folder above its git
repository, else from the folder of the open solution it is in, else in full, with the platform's separator.  The
repository is found with GitLib's [`FindGitRoot`], which looks for a `.git` in the path's folder and each folder
above it, and the folder each path is shown from is kept (`mcShownFrom`), so a path shown many times in a list of
results is looked up once; what is kept is forgotten when the solutions change ([`CIDEPaths::Forget`]).  It doesn't
ask [`CGitRepositories::FindRepository`], which would add the repository to the git status polling.  The root is
found from the repository, not set in Settings, so it needs nothing set up and follows any checkout; nothing gives it
to every program (CMake has one helper, `CODAPHELA_ROOT` in `CommonLibraries/CMake/Codaphela.cmake`, Python none).
A file built into `build/`, outside every repository and solution, is shown in full.

Everything that shows a path calls it: the Go to and chooser previews through [`CIDELocationPreview`]; Find in
Files through its searcher ([`CFindInFilesSearcher::FindPreviewShownTitle`]); the Switcher's, choosers' and Find
Usages' folders; and the messages.  A [`CCodePreview`]'s title is also the key [`CCodePreview::IsShowing`] compares,
so the header's text is given apart from it ([`CCodePreview::SetCode`]'s third argument).  [`CIDEDebugger`] and
[`CIDEFileTemplates`] aren't features, so the content gives them the paths ([`CIDEDebugger::SetPaths`],
[`CIDEFileTemplates::SetPaths`]).  The script step `printpath:` prints how a path is shown.

## Hierarchies

[`CIDEHierarchy`] is the one Hierarchy tool window, a tab for each hierarchy asked for.  A tab is a
[`CIDEHierarchySearch`] that keeps its rows ([`SIDEHierarchyNode`]) and makes its pane's tree from them; a row is a
results pane's result ([`CIDEResultsPane::AddSymbol`]), so the preview, Enter, Rerun and Next Occurrence are the
pane's.

- Type Hierarchy's class view is every way down to the class from a class with no base
  ([`CIDEHierarchy::FindBasePaths`]), the ways that start alike sharing their rows
  ([`CIDEHierarchy::FindOrAddClass`]): a class with several bases is under each, and the classes derived from the
  class asked about are under each place it is.
- Method Hierarchy's marks are read from the family [`CIDECodeModel::FindImplementations`] and
  [`CIDECodeModel::FindSuperMethods`] give, each one's class its key's scope; "abstract" is read from the
  declaration's text.
- Call Hierarchy finds callers as each row is opened: the tree says when a node opens
  ([`CTreeContainer::GetExpandedEvent`]), and a caller not yet looked into has a "..." row under it so that it can
  be.  A virtual function's callers are followed by the callers of what it overrides, marked "via", leaving out
  calls that name their class ([`CIDEHierarchy::RemoveQualifiedCalls`]: such a call isn't virtual).  Enter doesn't
  open and close a row here ([`CTreeContainer::SetActivationToggles`]).
- Call Hierarchy's scope is a [`CIDEScope`] on its tab ([`CIDEHierarchySearch`]), captured when it is shown, its class
  set to the function's ([`CIDEScope::SetClass`]); the callers' calls out of it are taken out, and callers left with
  none ([`CIDEHierarchy::RemoveCallsOutOfScope`]).  Its toolbar's Scope is a menu, as Find Usages' is, where
  IntelliJ has a combo box.

[`CIDENavigator::FindCaretFunction`] asks the file's outline for the function round the caret before it parses.

## Class diagrams

[`CIDEClassDiagram`] is the class explorer's popup, as IntelliJ IDEA's Show Diagram Popup.  It shows one side of a
class's ring diagram: [`CIDECodeModel::BuildClassDiagram`] builds it with [`CClassRings`], and
[`CDiagramRingLayout`] lays it out, so it is the diagram the website's class pages draw, without their key.  The two
sides are two commands, each with its own key, rather than a switch in the popup.

The popup holds a [`CRichDiagram`] that its maker lays out ([`CRichDiagram::Placed`]) in a scroll pane, under a
tool window's title bar ([`CDockTitleBar`]) with only its cross.  Making a class the centre replaces the diagram in
that component rather than the component.  A new component would leave the window's pointer on the old one until the
pointer moved, so the next press would go to a component no longer in the popup.

- It stays open ([`CPopup::SetStaysOpen`]), so it can be worked beside: F4 and Go to Source open the class and leave
  it open, and a press outside it doesn't close it.  Its cross closes it, and Escape while the keys are in it.
- Dragging the title bar moves it: the bar hands the rest of its drag to the popup's frame
  ([`CFocus::HandOverDrag`]), which moves the popup ([`CPopup::SetOpenPosition`]) by as far as the pointer has gone.
  The window keeps it inside itself.  The bar doesn't dock it, as it would a floating tool window.
- A button's release is only a click, sent to what has the keys, and whatever dragged ends its own drag.  So the
  diagram is given the keys when the drag begins, and its release ends it.
- Its pane is as big as the biggest diagram it has shown since it opened, no bigger than the window leaves room for,
  so it doesn't jump about as it is navigated.  A smaller diagram is centred in it.
- The title bar is the command of the side shown, and is lit while the keys are in the popup (the window's focus
  change event).
- A press anywhere in it leaves it the keys.  A press gives them to the nearest component under the pointer that can
  take them ([`CFocus::Request`]): the pane round a small diagram can't, so a press there gives them to the diagram
  (the window's press event).  The title bar and the arrows take them, so their release reaches them, and give them
  back to the diagram after it.
- Either command given outside it shows the caret's class in the open popup, where it has been moved to, its
  centres starting again.

- The diagram has 10 pixels of its own background round it ([`CRichDiagram::SetPadding`]), inside the popup's
  one-pixel border.
- The box under the pointer is drawn round ([`CRichDiagram::SetHoverColour`]).
- A press hit-tests the diagram ([`CRichDiagramDraw::HitTest`]) and selects the box, drawn round
  ([`CRichDiagram::Select`]); its release on the same box makes the class the centre.  Enter makes the
  selected class the centre.
- The popup keeps the centres it has shown, so Back and Forward step through them: their keys, or the arrows of a
  [`CToolbar`] under the diagram, whose commands are dimmed when there is no centre that way
  ([`CIDEClassDiagram::CanGoBack`]).  Making a class the centre after
  Back forgets the centres after the one shown, as a browser does.
- The open popup's diagram slides to each new one over 300 milliseconds ([`CRichDiagram::StartSlide`]): the classes
  in both move from their old places to their new ones, and the rest fade.  The ring layout isn't turned or
  reordered to keep them still; the movement is what keeps the reader's place.
- F4 and Go to Source open the class under the pointer, else the selected one, so a class can be opened by pointing
  at it without making it the centre.  Opening it gives the editor the keys ([`CIDEDocuments::OpenLocation`]), so the popup takes them back and the
  diagram can go on being explored.
- The keys of Go to Source, Back, Forward and the two diagram commands reach the popup first, as [`CIC_Command`]: it
  looks up which command they are bound to ([`CCommandSet::FindKeys`]) and acts on those.  So they are whatever the
  keymap binds.  The diagram commands' keys switch to their side of the class shown ([`CIDEClassDiagram::ShowSide`]),
  keeping the centres it has shown, rather than open the caret's class again.

The class links ([`CClassRelations`]) are made when the popup first asks, under the index's lock, and made again once
the index has changed ([`CWorkspaceIndex::GetIndexChanges`]).

## Results windows

Find Usages, Find, Duplicates, Hierarchy, Bookmarks, Problems, TODO and Breakpoints each show a
[`CIDEResultsPane`]: a tree, a [`CCodePreview`] across a sash ([`CSplitContainer`]), and a toolbar down its left.
Its owner, a [`CIDEResultsSource`], fills it between `#!text BeginShow` and `#!text EndShow` and says where each
result is.  The pane opens a result on Enter, steps through them, gives the keys back on Escape, and has Rerun,
Expand and Collapse All, Preview, Navigate with Single Click, Autoscroll from Source and Export
([`CIDEResultsPane::AddViewCommands`]).  Its commands are its own, with no keys.

The preview's gutter has an editor's columns ([`SetIDEGutterColumns`]), and [`CIDELocationPreview::ShowMarks`] fills
them with the shown file's breakpoints and bookmarks each time a place is shown, as IntelliJ IDEA's previews show
them.  A change made while the same place stays shown waits for the next one, except a Breakpoints row's check box,
which shows its place again.

A row's code is coloured by a scan of its own line ([`FindIDELineColours`]: directives, comments, strings,
characters, numbers, keywords) as it is added.  Its names are coloured by the index when its row is first made
([`CIDEResultsPane::NodeShowing`], from [`CTreeContainer`]'s showing event).  Each name outside the scan's parts and
the text found is looked up at its place ([`CIDECodeModel::FindSymbolKindAt`]) and coloured as the highlighter
colours its kind ([`GetIDESymbolHighlight`]).  Only the rows seen are looked up: on ModPlay (Release x64, 2026-12-06,
"Size", 10,000 matches), 32 µs a row on average and 0.44 ms at most, so a screenful is a few milliseconds.  A row of
a file whose editor has changed since it was indexed keeps the scan's colours, as the index's places are the old
text's.

The Problems tool window has a pane for each of its tabs.  Current File's and Project's are [`CIDEProblems`]'; the
Inspection Results tab's is [`CIDEInspectionResults`]', a results window of its own in the content's list, so that a
script, an edit and the settings reach it.  It isn't a [`CIDESteppable`] of its own: Next and Previous Occurrence step
the one steppable tool window that can be seen, so two in one tool window would stop them, and [`CIDEProblems::Step`]
steps whichever tab is shown.  Stepping passes through closed rows, which open as the row under them is selected
([`CTreeContainer::SelectNode`]).

Autoscroll from Source is told by [`CIDEOccurrences::Poll`] when the active caret has moved to another line, or
another editor has become the active one.  Typing in the tree finds a row ([`CListContainer::SetTypeToFind`], the
pattern in a note over the corner, [`CScrollPane::SetNote`]), as in Solution Explorer and the Structure tree; Space
opens nothing.  The tree makes rows only for what is in view: with 20,004 usages, opening every node went from
4800 ms to 1 to 3 ms (Release x64, 2026-11-17), so every file starts open.

Exclude, Include and Remove are the pane's, as IntelliJ's usage view's, for an owner whose
[`CIDEResultsSource::ExcludesResults`] says so.  An owner makes its whole tree again from its own list each time, each
result's data being its index in that list plus one, so the pane keeps which results are excluded and which removed
by their data, and they outlive the tree being made again (when a grouping changes).  Each time it is made,
[`CIDEResultsPane::EndShow`] strikes through the excluded results, and every row all of whose rows are excluded
([`CTreeContainer::SetNodeStruck`]).  An owner
leaves the removed out ([`CIDEResultsPane::IsResultRemoved`]), and any group then empty, counting without them; a
Remove has it make the tree again ([`CIDEResultsSource::ShowResultsAgain`]).  A new search clears both
([`CIDEResultsPane::ClearMarks`]).  Find in Files carries them through the search again after a replace by place
(file, line and column), as a result's index changes.

[`CIDEResultsTabs`] is the tabs and the pin, shared by Find Usages, Find and Hierarchy: each search derives from
[`CIDEResultsSearch`] and each owner is a [`CIDEResultsTabsOwner`].  A new search takes the chosen tab unless it is
pinned ([`CIDEResultsTabs::GetSearchForNew`]); a new tab's pane has the settings of the one before.

Next and Previous Occurrence ([`CIDEOccurrences`]) step the [`CIDESteppable`] that has the keys, or from an editor
the one steppable window that can be seen and has something to step to.  The steppables are named in one function,
not added to a list.

## Find Usages

[`CIDEUsages`] keeps every usage it found ([`SIDEFoundUsages`]), each with its project and class worked out when it
is found, as the index can be built again before the tree is regrouped.  Its tree shows those in its scope.
[`CIDEScope`] is shared with Find in Files: made for where the IDE is when something is looked for
([`CIDEScope::Capture`]: the active file, its project, the open files, the directory), so what was found stays the
same whatever is opened after, and its kind can change without looking again ([`CIDEScope::SetScope`]).  The index
is of the whole workspace: a scope leaves usages out, it doesn't look in less.  Find Usages finds no text
occurrences.

This Class ([`FindIDECaretClass`]) is the class the caret is in, captured with the rest.  It is read from the outline
last parsed and the index as they are, never making the edits thread's work happen now: the scopes are listed each
time a dialog opens, and that mustn't index an edited file early.  A usage is in it when the
class [`CIDECodeModel::GetUsageGroup`] gives it (the index's container) is the class or one inside it
([`CIDEScope::ContainsLocation`]).  Find in Files has only text, so it looks in the class's files
([`CIDECodeModel::FindClassFiles`]) and parses each for the ranges of the class's definition and its member functions'
([`CIDEScope::FindClassRanges`], from the file's outline): a parse of each file searched, which is a few files.
The usages popup is [`CIDEUsages::ShowUsagesPopup`]'s chooser, always of every usage.

## Finding text

The search is BaseLib's [`CTextSearch`], given a text and its length: case, whole words, or a regular expression
([`CRegex`], written for the IDE, not `#!text std::regex`), whose `$1` groups the replacement takes.  The Find bar
([`CIDEFindBar`], one for each editor tab, made when first opened) highlights its matches as a layer of the
editor's; of a layer with very many ranges the 2000 nearest the current one are drawn.  It searches again after an
edit by polling at each tick ([`CIDEFindBar::Update`]).  [`CIDEFind`] keeps what every bar shares.

Find in Files is WindowLib's [`CFindInFilesDialog`], whose searcher ([`CFindInFilesSearcher`]) is the IDE's
[`CIDEFindInFiles`].  The search ([`CIDEFindEngine`]) is a step at a time between the dialog's ticks
([`CIDEFindEngine::SearchSome`]), starting again with each character typed, so typing never waits.  Each result row
is a grid of its own, the line on the left and its file on the right, each shrinking in proportion to its width,
rather than columns of a table.  The preview is coloured by the edits thread ([`CIDEEditedFiles::HighlightPreview`]),
and the dialog's ticks ask for what it made.  Replace in Files edits the files in their editors, all as one undo
group ([`CIDEEdit::BeginUndoGroup`]), and leaves them for Save All, as Rename does.  A result whose text has changed
since it was found is left.  The Find tool window is [`CIDEFindWindow`], a feature of its own with its own search, so
Open in Find Window and Rerun don't use the dialog's.

## Find Duplicates

Find Duplicates ([Finding Your Way](../navigation.md#find-duplicates), its
[settings](../settings.md#find-duplicates)) is IntelliJ's Locate Duplicates: where else in a scope the code at the
caret is written, its names apart.  It was built on 2026-11-16 (HCP65-IDE f8289bc) as EndOfPlanTasks.txt's task a.

The comparison is [`CIDEDuplicateMatcher`]: a run of one unit's tokens against a run of another's, token for token,
but for the run's free names (the variables and parameters of the function it is in, named alone, not after `.`,
`->` or `::`), each of which may be another name at the other place, always the same other.  With literals free, a
literal may be another of the same kind.  The names found for the free names are kept in the free names' order and
filled in as [`CIDEDuplicateMatcher::Match`] goes, so a function's statements compared one after another share
them.  [`CIDEDuplicatePlaceFinder`] walks a unit's syntax for where a run could be written again: an expression of
as many tokens, or statements of one block that are as many tokens together.

Extract Method's duplicates ([`CIDEExtractMethod::FindDuplicates`]) were the first user of this kind of comparison,
in their own file only; the comparison was taken out of Extract Method into [`CIDEDuplicateMatcher`], which both
now use.  Extract Method still looks only in the selection's file, and keeps its own checks of what it found (the
same variables given and returned, a function of the same class).

[`CIDEDuplicates`] looks for a selected expression inside any statement, selected statements as a run of
statements, or, with nothing selected, the function the caret is in: the places its whole body is written, then the
runs of its statements written elsewhere ([`SIDEDuplicateGroup`]), longest first, no smaller than
[`CIDEDuplicatesPage`]'s minimum (3 statements, counting those inside them, and 20 tokens to begin with).  The
scope is a [`CIDEScope`], as Find Usages' and Find in Files' are.  The search is [`CIDEDuplicateSearch`], the
feature's: its files are searched a few at a time at each window tick, and a file is parsed ([`CIDERefactorUnit`])
only if it has every name some statement looked for must be written with.  What it finds goes in the feature's
lists, which outlive the search.  The Duplicates tool window is a [`CIDEResultsPane`] with a group for each part of
what was looked for; its places follow edits and Next Occurrence steps through them.  It has no tabs.

## TODO

The TODO tool window ([Finding Your Way](../navigation.md#todo), its [settings](../settings.md#todo)) is
[`CIDETodo`], IntelliJ's TODO window, built as NavigationGapsPlan.txt's stage E.  Its patterns are [`CRegex`]es,
compiled whatever their case into an array made once, so they don't move ([`CIDETodo::SetPatterns`]); one that
doesn't compile is kept as typed and finds nothing.  [`CIDETodo::FindTodos`] reads a file's comments as the code
model's scans skip them ([`SkipSourceNonCode`], from the file's top, so a `/* */` comment over several lines is known
on each line) and takes, on each comment line, the first match to the comment's end on the line, white space and a
closing `*/` left out.

The Project tab's files are the solutions' C and C++ files, from an [`CIDEScope`] of the solution; they are searched
20 at a time at each status tick ([`CIDETodo::Update`]) once the window is shown, each as its editor has it if it is
open.  The Current File tab follows the active editor's change count, and the file's items in the Project tab are
replaced by the tab's, so both follow edits.  Both are [`CIDEResultsPane`]s, so their keys, preview, Export and
stepping are the pane's; Rerun searches the Project tab again.

The editor colours an item in [`GetIDETodoColour`] (IntelliJ's Darcula TODO colour) over the comment's:
[`ApplyIDEHighlights`] calls [`CIDETodo::ColourTodos`] on the parser's comment spans.  The editor tab keeps the
last highlights it was given ([`CIDEEditorTab::Recolour`]), so a change of patterns colours the open editors at
once, without a parse.  Every editor that shows coloured code passes the feature (the diff view, Find in Files'
preview and the results panes' preview).

## The Go to dialog

Go to Class, File, Symbol and Action is WindowLib's [`CGoToDialog`], a native window, not a popup, with no All tab,
no Shift Shift and no Text tab.  WindowLib's key chords take Alt, so Go to Symbol has IntelliJ's
Control+Alt+Shift+N.  Its searcher
([`CGoToSearcher`]) is [`CIDENavigator`] ([`CIDENavigator::GoToSearch`]).  Names are matched by BaseLib's
[`CNameMatcher`]: camel humps ("CTA" finds CTextArea), `*` or a space letting the next character be anywhere, and
paths by folder pieces ([`CNameMatcher::MatchPath`]: "wl/tf" finds WindowLib/TextField.h).  Classes and symbols
come from [`CIDECodeModel::FindGoToSymbols`], which leaves out locals (their keys have an `@`); files from the code
model's list of the projects' files, so only the solutions' files are found.

A modal dialog doesn't run its owner's commands, so [`CGoToDialog::AddTab`] copies the keys of the command that
opens each tab into the dialog's own command set: pressed in the dialog, Control+N, Control+Shift+N and
Control+Alt+Shift+N change the tab and search the text already typed.  With nothing typed the recent items are
given the highest scores: Recent Files' files, the last thirty classes and symbols gone to (kept in the
`.hcp65user`), and the last fifteen actions (kept in the settings: they are the IDE's, not a workspace's).  The
Actions tab lists [`CIDEContent`]'s commands by caption and runs the one chosen at the next tick.

## Checking it

The checks drive all of this through the script ([`CIDEScript`]; [Checking the IDE](../checks.md)) on small
solutions of their own: Checks/Input/Navigation (CShape, CCircle, CSquare and a long file), QuickInfo,
Documentation and Bases.

| Hook | Does |
|---|---|
| `#!text HCP65_IDE_GOTO=<tab>:<pattern>` | Go to with the pattern typed: the best results printed, with the time, and the first opened. |
| `#!text HCP65_IDE_FIND=<scope>:<options>:<text>` | Find in Files (with `#!text HCP65_IDE_FIND_DIRECTORY`, `#!text _MASK`, `#!text _REPLACE`): the first results and preview printed. |
| `#!text HCP65_IDE_DIALOG_SNAPSHOT`, `#!text HCP65_IDE_DIALOG_ANSWER` | A dialog saved as an image, or answered ("Open in Find Window"). |
| `#!text edit:` steps | `#!text controlclick:L:C`, `#!text printchooser`, `#!text chooserbutton`, `#!text gotolist:`, `#!text printinfo` (with the pointer's shape), `#!text printcrumbs`, `#!text printtoolwindows`, `#!text switcher:close` and others. |

A scripted run only exits when `#!text HCP65_IDE_SNAPSHOT` is set.  The script's keyboard (`#!text edit:press:`,
`#!text edit:tap:`) has a fixed list of keys.  A scripted click needs its line in view, and a first pointer step
can run before the layout settles: print the breadcrumbs first.

## Not done

From [`Navigation.txt`]'s gaps and what building left:

- Not built, and not to be: a navigation bar and Go to Test; commands that split the editor and the count of usages
  over a declaration; the file manager in Select In, as nothing outside the IDE is run.
- A macro has no hierarchy, in CLion either.
- Type Info on an expression waits for a checked parse (1.7 s in a large file); a parse on a thread would remove it,
  and isn't to be built: the wait is kept.
- Quick Documentation reads no markup in a comment, and isn't meant to.
- Go to's recent actions are the IDE's and its recent classes and symbols the workspace's, each tab its own, as
  IntelliJ's are (checked against IntelliJ).
- The Duplicates window has one results pane, without [`CIDEResultsTabs`]' tabs and pin; Extract Method's
  duplicates are looked for in the selection's file only.
- Duplicates and Indexing have no tool window keys of their own (their View commands can be given some).  Panes
  that shared a floating window in a split come back as tabs of one group.
- The TODO colour can't be changed (the IDE has no colour settings).  A TODO row's code is coloured by a scan of its
  own line, so the rest of a `/* */` comment begun on an earlier line isn't coloured as a comment there.
- Not moved onto shared code: the refactorings' own "function the caret is in" and unit caches; the lists of who
  follows edits, who is stepped through and who has settings, still named where they are called.  Of the refactorings
  only the usages popup's callers use the shared pieces; each of the rest moves when it is next changed.
- The class diagram popup has no keys to move between boxes, no levels of detail and no zoom.  The class links are
  made again whole after any change to the index; how long that takes on a large solution isn't measured.
- A class in the diagram's outer ring that many of the inner ring's lead to hangs off only one of them, so nothing
  shows it is common to them.  A line made by a function a macro declares ([`CONSTRUCTABLE`]'s) has no label.
- F4 typed through the checks' script keyboard doesn't reach the class diagram popup, nor the Hierarchy tree; the
  checks give Jump to Source as its command instead.  Whether a real F4 reaches them isn't checked.
- Not run: the IDE on Windows, and a real pointer beyond the checks' script.  The MSVC build of the navigation work
  (its project files were edited by hand) has been tried since: `HCP65IDE.sln` built with MSBuild under Wine on
  2026-11-29 and 2026-11-30, no errors.
