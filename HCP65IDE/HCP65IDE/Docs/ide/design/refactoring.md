# Refactoring

Every refactoring is built on the [code model](code-model.md): what a name is and where it is written comes from
the index, and the types of expressions from the compiler's own type checker, never from the text.  What each
refactoring does is on the [Refactoring](../refactoring/index.md) pages; this page is how they are built, and
why.

The IDE refactors C++ as IntelliJ IDEA refactors Java, each refactoring whole, with its dialog, its preview and its
conflicts, and templates planned for from the start rather than left as a limit.  Every refactoring its plan,
`Refactorings.txt`, named is built: IntelliJ's, and C++ ones IntelliJ hasn't (declarations and definitions,
`#include`s, macros, templates, namespaces, pointers and references).

## Building blocks

| Block | Is |
|---|---|
| [`CIDECodeModel`] | What is at the caret and everywhere it is named: [`CIDECodeModel::FindRenameTarget`], [`CIDECodeModel::GetSymbolLocations`], [`CWorkspaceIndex::FindNeeds`] (what a file needs declared), [`CIDECodeModel::FindIncludesOf`] ... |
| [`CIDERefactorUnit`] | One file parsed as its project builds it, from its editor's text (a header in a unit that includes it), with its syntax tree to find the node at a place, and if asked a kept check of it ([`CCPPSemanticPass`]): the type of any expression, the type written as C++, and how a variable is changed where it is used ([`CCPPSemanticPass::FindChanges`]). |
| [`CIDERefactorUnits`] | The files a refactoring parses while it works: each parsed once, when it is first asked for ([`CIDERefactorUnits::Get`]), and kept until the refactoring is done with them ([`CIDERefactorUnits::Clear`]).  A member of each refactoring that has them, not a base: Move Members has two, the second made checked, for the types of its expressions. |
| [`CIDERefactorUnit::AppendDeclaredType`] | A variable's or function's type copied from its declaration, so [`uint32`] and [`size`] stay what they are: the compiler's types have no typedefs in them. |
| [`CIDETextEdits`] | One file's changes, given against its text as it is now and made as one edit of its editor.  Edits that overlap aren't made: [`CIDEFileEdits::Apply`] is false, nothing changes, and the refactoring says "its edits would overlap" ([`IDE_EDITS_OVERLAP`]) rather than write the two run together.  The same edit given twice is made once, and two deletions that overlap are one.  An insert at the start of a range replaced goes before what replaces it, whichever was given first.  Each edit is made in its own place ([`CTextArea::ReplaceRanges`] with a text for each range), so a bookmark, a breakpoint or a finding on a line between two of them stays on its text. |
| [`CIDEFileEdits`] | The changes to several files: each file's editor opened, not shown, when first asked for, and all applied as one undo group ([`CIDEFileEdits::Apply`]). |
| [`CIDEFileEdits::CountNewErrors`] | The errors the files would have that they haven't as they are: a refactoring that can't tell by itself whether what it leaves compiles asks, and does nothing if there are any.  Errors are compared as keys ([`CIDERefactorUnit::FindErrorKeys`]: the file's name and the message without its places or the macro use it was made in), not counted, so an error a change takes away doesn't hide one it brings. |
| [`CIDEConflicts::ShowConflicts`] | IntelliJ's Problems Detected, shared by the refactorings: what stands in the way, with Continue and Cancel, before anything changes.  A feature of its own, [`CIDEConflicts`] ([`CIDEContent::GetConflicts`]), not Change Signature's. |
| [`CIDESignatures::FindSignature`] | A function's signature as the code has it ([`SIDESignature`]): every declaration and definition of it and of what changes with it, every call, and where it is named without being called.  Change Signature changes what it finds; Convert Member, Introduce Parameter and the definitions' refactorings read it, or one declaration ([`CIDESignatures::ReadSite`]).  A feature of its own ([`CIDEContent::GetSignatures`]), not Change Signature's. |
| [`SIDECaretContext`] | What is at the caret or selected, found once for Show Context Actions; each refactoring's `AddContextActions` offers itself from it ([`CIDEContextActions`]). |
| [`CUndoLog`] | The undo across files (below). |

A refactoring runs in the same order every time: the edited tabs are indexed first
([`CIDEEditedFiles::UpdateEditedTabsNow`]), so the index has what the editors have; what is to change is found from
the index and the refactor unit; the dialog asks what is the user's to say; conflicts are shown; the edits are
worked out for every file, checked where the refactoring can't otherwise know the code still compiles, and applied
as one group; the status line says what was done.  Nothing changes if a file's editor no longer has the text that
was indexed or searched.

A refactoring that needs to know what the declaration and the definition of a member are to each other asks
[`CIDEDefinitions`] (a member declared in the header, defined in the `.cpp`, or a class template's defined outside
it in the header).  Flow over a selection (which variables it reads, changes and leaves live after it, and how it
exits) is worked out from the syntax and [`CCPPSemanticPass::FindChanges`] by Extract Method
([`CIDEExtractMethod`], [`CIDEExitFinder`]), not from the compiler's liveness, which is the IR's and which a check
doesn't make.

The dialogs of Change Signature, Pull Members Up, Push Members Down and the Extracts are made of WindowLib's editable
table, [`CTable`].

## Rename

[`CIDECodeModel::FindRenameTarget`] finds the symbol at the caret (the name the caret is in or just after, or a
selection inside one name) and every place its name is written: a class's constructors and destructor with it; a
virtual function with what it overrides and what overrides it; and a member with its family (below), and theirs in
turn until nothing new is found.  It refuses an operator, a destructor or a compiler type, and any symbol with a
place it couldn't change: in a file that isn't in the solution, made by a macro, or a call that can't be told from
a call to another overload.

The new name is checked by [`CIDERename::FindNameProblem`], which the dialog and the scripted `rename:` step both ask:
a C++ name, not a keyword, not the old name, not a name the symbol's scope has (its key with the new name), and for a
`goto` label not another label's of its function ([`CIDECodeModel::HasOtherLabel`]).  A label is a local, keyed by
where it is, so its function is told by the function definition its place is in (the index's container): a lambda's
labels are counted as its function's, which refuses a name only a lambda's own label has (`NextIDEWork.txt` item
14b).

[`CIDERename::RenameSymbol`] then changes each place in its file's editor, opening it unshown if it isn't open, one
edit per file ([`CTextArea::ReplaceRanges`]) and one undo across them all.  It first checks each place still reads
the old name.  Rename's searches, IntelliJ's two ticks, add places the index doesn't have:

- **comments and strings**: the old name as a word in them; for a parameter, only in its own function's text (the
  comment lines above each declaration and definition, and the body: [`CIDERename::SearchScopeComments`]), as
  IntelliJ searches a local's use scope, with its name in that text's code the index has nothing at (an `#if` this
  configuration leaves out) and no text occurrences elsewhere; a new name that text's code already has (another
  parameter's or a local's, or a member the body uses) stops it ([`CIDERename::IsNameInScope`]), as IntelliJ's
  conflicts do;
- **text occurrences**: the name as a word in code the index has nothing at ([`CIDECodeModel::FindRoleAt`]), which
  is code an `#if` leaves out in this configuration, and in the projects' `.txt` and `.md` items.

The ticks are remembered apart for types (on) and for everything else (off): a member's name as text is often
another thing's (`CPreprocessor::Kill` found 106 unrelated `Kill`s).  A documentation page's references are places
in the index ([`CPPUT_Documentation`]), so they are renamed as code is, ticks or not.  So are a class's links to
the page the website makes for it from its description, `classes/<Class>.md` ([`CIDERename::FindClassPageLinks`]):
each page's links that end with the old name's page and that the website's map resolves to a description
([`CDocsSite::FindClassPage`]), the name before `.md` changed and any `#anchor` kept.  The description's own
`## [`Class`]` heading is a reference, renamed with the rest, so the link still finds it.

**Hand written assembly.**  HCP65 programs call compiled C++ from assembly by the compiler's labels, so Rename also
changes the solution's `.asm` and `.inc` items ([`IDERenameAssembly.h`]).  How a symbol is named there is
its kind ([`EIDEAssemblyRename`]).  Rename changes:

- the name where a label has it (`#!text _CFatVolume__Init`);
- a type's name and length in a parameter list or template argument (`#!text PC17CFatInfoSectorCache`, its length
  and the lengths of the names round it);
- generated layout constants (`#!text SIZEOF_CFatVolume`, `#!text CFatVolume_muiID`);
- the name in `;` comments.

An overloaded function's label is changed only when its mangled parameters fit this overload and no other.  One
that could be another's (a parameter the key names by a typedef the IDE doesn't know fits any scalar) is left, and
counted on the status line.  The label is read by the compiler's own reader, beside the code that writes it
([`CCPPMangler::ReadFunctionLabel`], [`CCPPMangler::SkipTypeCode`]), as the profiler's function names are
([`CIDEProfiler::GetFunctionName`]).  So every code the compiler writes is read as it means it.  A function inside
`extern "C"` is labelled by its name alone (the index flags its declarations).  Rename finds labels as written, for
either processor.

Change Signature, and Convert Function to Member Function and back, ask the compiler for a function's label before
and after ([`CIDERefactorUnit::AppendFunctionLabel`], [`CIDERenameAssembly::FindLabels`]), for both processors
whatever configuration is chosen.  They change the assembly from the one to the other
([`CIDERenameAssembly::ChangeLabels`]), a feature of its own beside Rename's assembly edits.

What a return type made `void` leaves for the user (a variable now only assigned, a comment that says what it
returned) is found before the edits and placed through them ([`CIDEChangeSignature::PlaceNotes`]).  The notes are
then shown as lines of the Build tab ([`CIDEBuilding::ShowNotes`]), which adds them after what is there: the change
may be a finding's fix applied from that tab, whose other findings must stay.

**A class's files.**  A type with a one letter prefix whose files have its stem is renamed with them when Rename's
"Rename files" tick is on (below).

## Rename File

[`CIDEFileRename`] renames files in their directories and changes everything that names them, as IntelliJ's rename
of a file does:

1. Every `#include` that finds the file, found as the compiler would find it ([`CIDECodeModel::FindIncludesOf`],
   each resolved from its own file and project), so `"CPPPreprocessor.h"`, `"CppCompilerLib/CPPPreprocessor.h"` and
   `"../CppCompilerLib/CPPPreprocessor.h"` all change and an `#include` of another file of the same name doesn't.  The
   files are scanned as text, so `#include`s in code an `#if` leaves out change too.  Only the name changes.
2. The documentation pages' links and snippet paths that name it (through the website's map, [`CDocsSite`]).
3. The item in every project that has it, in the `.vcxproj` and its `.filters` ([`CVcxProject::RenameItem`]).  Not
   optional: the Linux builds read their sources from the projects' items.
4. The file on disk, with `git mv` where it is tracked ([`CGitRepository::Move`]).
5. Its editor tab, the undo log ([`CUndoLog::Renamed`]), and the code model, whose projects are made again
   ([`CIDECodeModel::Reset`]): their header lists were stale.

Everything is checked first (the new names are file names, none is taken on disk or in a project, every file is in
the workspace), and nothing changes if one check fails.  The files edited are saved, since the files on disk moved.

A type's files are found by one rule ([`CIDEFileRename::FindClassFiles`]): its name without the one letter prefix is
the stem ([`CCPPPreprocessor`]: `CPPPreprocessor`), and its files are `Stem.h`, `.hpp`, `.inl`, `.cpp` and `.c`, and
the house style's platform parts `Stem_Anything.cpp`, in the directory of the file that declares it, in the
workspace's projects, the index having it declared in one of them.  A file that only shares the name is never taken.
A header's description, `Stem.md` beside `Stem.h` (the website makes its classes' pages from it), is one of them too,
so it keeps its header's name.  Rename File offers the same files as a file's related files.  The new stem is the new
name without the same prefix (renaming `CPreprocessor` to [`CCPPPreprocessor`] renames `Preprocessor_Linux.cpp` to
`CPPPreprocessor_Linux.cpp`).

**Macros.**  Rename refuses a macro with no `#define` (the configuration's or the compiler's: to
[`CIDECodeModel::FindRenameTarget`] the index's symbol has no definition), and [`CIDERename::FindNameProblem`] a new
name another macro has.  Every `#define` of the name is renamed: one symbol for each name.  Safe Delete takes a
macro's ranges from the index's places ([`CIDESafeDelete::PlanMacro`]): each `#define` and `#undef` the whole
directive with its continuation lines, then a statement's comment and blank lines with it; its text search counts the
`#define`s in inactive code, which are left.

**Units that didn't parse.**  The index has no place in code the parser didn't read, so a function such a unit
defines and calls has no usages there: Safe Delete once took [`CCPPTokeniser::Floating`]'s declaration and left the
definition.  [`CIDEFeature::FindUnparsedOccurrences`] reads each unit whose last parse had errors
([`CWorkspaceIndex::GetUnparsedUnits`]) as text.  It gives the symbol's name where it is in code and the index has no
place ([`FindIDECppOccurrences`]; a comment's or a string's isn't one).  The refactorings use them:

- Safe Delete adds them to its usages ([`SIDESafeDeletion`]'s `uiUnparsed`), so it refuses.
- Change Signature lists a conflict ([`CIDEChangeSignature::FindConflicts`]).
- Rename says on the status line how many it left ([`CIDERename::RenameSymbol`]), unless its search for text
  occurrences renamed them.

It finds nothing for a local, a parameter or a macro, nor a name that isn't one word.  The name is all that is
matched: another symbol of the same name in such a unit counts too, which errs towards refusing.

**An enumerator's rows.**  Safe Delete of an enumerator ([`CIDESafeDelete::AddEnumeratorRows`]) looks at each
later enumerator of its enum that is a bound by its name ([`CUnusedEnumerator::IsBound`], the rule Analyse has),
and at each reference to it that is all of an array's bound ([`CCPPSyntaxArraySuffix`]) where the array's
initialiser ([`CCPPSyntaxInitializerList`]) has as many elements as the bound's value.  The element at the
enumerator's place is added to what is taken out, as a part with its comma
([`CIDESafeDelete::AddEnumeratorRow`]), so a use of the enumerator inside its own row isn't a usage.  The bound's
value is its place in the enum, so nothing is done if any enumerator is given a value.  [`ExtendIDEDeletion`]
leaves the blank after the last of a list taken with the comma before it: `{ 0, 4, 9 }` becomes `{ 0, 4 }`.

**What a deletion leaves unused.**  [`CIDESafeDelete::FindLeftUnused`] asks the index what the ranges taken out
name without declaring ([`CIDECodeModel::FindSymbolsUsedIn`]).  It keeps a function, field or variable whose every
reference is in those ranges, if nothing outside the solution can name it: a declaration flagged [`CPPIF_INTERNAL`]
or [`CPPIF_PRIVATE`], or a variable declared only in files something is taken out of.  It doesn't keep one a macro
declares, one with an overrider, nor a constructor, destructor or operator.

The command asks about them ([`CIDESafeDelete::AskLeftUnused`]) before it changes anything.  Those chosen are planned
as symbols of their own, and their keys and ranges are added to the deletion's ([`CIDESafeDelete::AddLeftUnused`]).
So [`CIDESafeDelete::Delete`] takes all of it out as one edit of each file and one undo group, and what is left
unused is found again over the larger deletion for the next round.

A path with no dialog (a script's step, a finding's fix applied without asking) names them on the status line and
leaves them.  Without this, only a second run of Analyse would find them, and a run takes minutes.

## Refactorings that make and delete files

Move Class, Copy Class, Extract Superclass, Extract Interface and Extract Class make files; Safe Delete deletes a
class's files when nothing else is left in them.  A file made is an item of every project the old one is an item of,
beside it ([`CVcxProject::AddItemBeside`]), a line of a `CMakeLists.txt` that lists the old one, staged in git
([`CGitRepository::Add`]), and a step of the undo log ([`CUndoLog::Created`]), so undo takes it away again (off the
disk, out of the projects, unstaged) and redo makes it again with its text.  A file deleted is the same the other way
round ([`CUndoLog::Deleted`]).  Safe Delete deletes a class's emptied files outright, not to a recycle bin.  New files
are written from the [file templates](../templates.md), so they come out as the New commands make them.

Move to File makes a new header and source file with what their templates give for nothing in them, and then moves the
function into them as into any others ([`CIDEMoveClass::MakeNewFunctionFiles`]).  The index has one symbol for the static
functions of a name and parameters in every file, so a static function's places are those in its own file
([`CIDEMoveClass::IsAnotherFilesOwn`]).

## Remove field and Remove variable

[`CIDERemoveVariable`] is IntelliJ's Remove Unused Variable quick fix.  It is a quick fix and not a menu item, as in
IntelliJ: Show Context Actions offers it under a caption naming what it removes ([`SIDECaretContext::OfferAs`]),
and the Analyse findings' fix ([`IF_RemoveVariable`]) runs it.

What counts as written but never read is the unused checks' test ([`CIDERemoveVariable::IsWrittenOnly`], as
[`CAnalysis::GetUses`]).  The index marks an assignment, a `++` or `--`, and an initialiser list's entry as writes,
and a write whose value is used as a read too ([`CPPIF_WRITE_READ`]).  So a write of such a variable is a
statement of its own, a `for` statement's increment, a comma's side or an initialiser list's entry, and the refactor
unit's syntax tree says which.

A write marked as a read too is an exception if it is an assignment: its value is what is assigned, so that takes its
place ([`CIDERemoveVariable::PlanValue`]).  The variable's type and the value's have to be the same, as an assignment
converts, and the variable's place can do nothing (`Next()->miLast = 3`).  Anything else is refused.

What a write does besides writing is found by [`FindIDEEffects`], on [`CIDEEffectFinder`]'s rules: a call, `new`,
`delete`, `throw`, `++`, `--` or assignment is taken whole, and so is a `?:`, `&&` or `||` that holds one, since its
parts run only as its condition says.  Extract writes each as a statement where the write was
([`JoinIDEStatements`]), or first in a constructor's body for an initialiser list's entry.  Several in place of an
`if`'s or a loop's whole body go in braces, since only the first would be the body.  A declaration goes as Safe
Delete takes one out ([`FindIDEDeclarationRange`], shared with it).

A variable whose writes do something though nothing reads it is refused ([`CIDERemoveVariable::FindTypeRefusal`]): a
reference that is written, a volatile one, a union's field and one of a class with a destructor, its own or a base's.
They are the ones the unused checks leave out or report with no fix ([`CVariableTypes`], on the [analysis
page](analysis.md#writes-that-do-something)), so their findings' fix isn't refused for it.  The declaration is read
with the same function ([`CVariableTypes::ReadDeclarator`]), from its tokens.

Taking a field out may change something without an error, and [`FindIDELayoutConflicts`] finds where, for Remove
field and for Safe Delete ([`CIDESafeDelete::FindLayoutConflicts`]):

- Its class's size is taken.  Each `sizeof` in the solution's files is read as text and its operand matched against
  the index: the class named in it, or a variable whose declaration's line names the class before it, a pointer
  counting only dereferenced.
- Its class's objects are given their values in order.  What follows the class's name where the index says a variable
  is declared with it, or an object constructed, is read as text for braces that hold more than zeros.  A class with a
  constructor ([`CIDECodeModel::HasConstructor`]) isn't given its fields so.

The units aren't parsed for either, so it is a net: it finds the common cases cheaply, and what it misses is listed in
Not done.

Fix All asks nothing ([`CIDERemoveVariable::Remove`] with `bAsk` false): it keeps the side effects, and what would
be shown in Problems Detected is a reason not to remove the field, which keeps its fix.

A finding's fix runs where its variable is now.  A field is found by its key, but a local's key is its place, which
an edit above it moves.  So the function each local is in is kept with its fix, and the local is found by that and
its name ([`CIDEFindingFixes::FindLocal`], [`CIDECodeModel::FindLocals`]).  Where the chooser is shown, the fix is
applied by what is chosen in it, after [`CIDEFindingFixes::Apply`] has returned: the finding's fix is forgotten then
([`CIDEFindingFixes::ForgetRemoved`]), and Escape leaves it.

## Templates

Templates are a large part of this code, and a name in a template's body is one of three kinds: one that doesn't
depend on the arguments (`muiUsedElements`), one that depends only on the template's own shape (`mcArray.Add(x)` where
`mcArray` is a `CArrayTemplate<M>`), and one only an instance decides (`pv->Init()`).

- **Every instance is evidence.**  A name only an instance decides is a reference of what it resolves to in each
  instance, in whichever unit the instance is.  Each instance's resolution is kept
  ([`CCPPSemanticPass::GetNextResolved`]) and flagged in the index, so Find Usages of `CFoo::Init` has `mp->Init()`
  in `CHolder<M>`.
- **Families.**  That `mp->Init()` ties together every class `CHolder` is instantiated with: an interface nobody
  wrote.  [`CCPPIndex::FindFamily`] gives the members that share such a place, and Rename, Change Signature and
  Make Member Function const change the family together, as a virtual function's overrides are.  A family is
  renamed all together or not at all: renaming one alone leaves the template not compiling for the others, so there
  is no choice to offer.  Write Template's
  Interface ([`CIDETemplateInterface`]) writes the family down, as a comment or an abstract class.
- **The template as itself.**  The type checker checks a template's body once with each type parameter a
  placeholder class written as its own name ([`CCPPInstantiator::PlaceholderClass`],
  [`CCPPCheck::CheckTemplatesAsThemselves`]), so a refactoring in a template writes types in the template's words
  (`M*`, not `CFoo*`).  What only an argument would have isn't there, so such an expression has no type, and a
  refactoring that would need it says its type depends on the template's arguments.
- **Where template code goes.**  A class template's member defined outside it is written
  `#!text template<class M> void CArray<M>::Add(...)` in the header, never in a `.cpp`.
- **Classes a macro made.**  BaseLib's arrays and strings were families of classes made by including one text with
  different macros: templates in what they did, macros in what they were, with no source of their own.  They were
  made real templates instead of teaching the refactorings about them: `CArrayBlockBase<SIZE>`,
  `CArrayTemplateBase<M, BLOCK>`, `CCharsBase<STRING, TEXT>` and the rest, their old names kept by classes deriving
  from them (`CommonLibraries/Libraries/BaseLib/ArrayTemplatesPlan.txt`).

## Undo

The editors' undo is LogiCim's kind: a snapshot of the text after each edit ([`CTextUndo`], on BaseLib's
[`CUndoStack`], which LogiCim's circuit editor uses too; see [the text area's
undo](../../libraries/windowlib/text-area.md#undo)).  Across files the IDE keeps [`CUndoLog`] ([`CIDEEdit`]): every
document's steps in the order they were made, as IntelliJ's global undo.  The edits made between
[`CUndoLog::BeginGroup`] and [`CUndoLog::EndGroup`] are one group, and undoing any of them (Ctrl+Z in any of the
files) undoes them all.  A step can also be a file renamed, made or deleted, undone by renaming it back, taking it
away or making it again.  The log only records: each editor undoes its own step with its own stack and tells the
log.

A refactoring's edits to a file are one step, but undoing and redoing it changes each of them in its own place
([`CTextUndo::FindPlaces`]).  The text between them isn't touched, so what is anchored to it, an inspection's finding
or a breakpoint, stays on its line.

## Optimise #includes

[`CIDEIncludes::FindFilePlan`] works out what becomes of each of a file's `#include`s ([`SIDEIncludePlan`]) before
anything changes, and [`CIDEIncludes::Optimise`] makes it and checks it (`IncludesPlan.txt`).  There is no plan for a
file that can't be parsed as its project compiles it (it has none), and [`CIDEIncludes::FindPlanOrSay`] says so.

- **What the file names** is the index's answer ([`CWorkspaceIndex::FindNeeds`]): each thing it names that another
  file declares, but a name it declares itself with a `typedef` or an alias, or a member of one: the index makes a
  typedef and a class of the same key one symbol, of the kind of whichever unit it read first, so the declaration's
  place is marked ([`CPPIF_TYPEDEF`], [`CWorkspaceIndex::IsTypedefOf`]).  A name a macro's body gives its expansions
  is a reference at the body's token in the `#define` ([`CCPPIndex::Gather`], [`CPPIF_MACRO_BODY`]), so the macro's
  own file needs what its expansions call; where expansions resolve it differently
  (`#!text #define CLEAR(o) (o).Init()`) the place is shared ([`CCPPIndex::IsSharedPlace`]) and isn't a need, and the
  symbols are a family ([`CCPPIndex::FindFamily`]), as a template's are, for Rename.  A name the file writes that the
  index has no use of (a macro never expanded, code an `#if` leaves out) still keeps the `#include` that brings it
  ([`CWrittenNames`]).  A macro used in another macro's body is a use the expansion rescanned ([`SMacroPlace`]'s
  `bBody`), a need of the outer macro's file ([`CWorkspaceIndex::FindFileMacroNeeds`],
  [`CIDEIncludes::AddMacroHeaders`]); until that file has the `#include`, a file expanding the macro keeps the one the
  inner macro comes from ([`CIncludeGraph::FindUsedThroughMacro`], which IncludeHygiene shares).
- **An `#include` is written** only with a spelling the file's own project's include directories resolve to the file
  meant ([`CIDEIncludes::AddPlannedWhy`]); a dependant whose build can't find a header keeps the header's `#include`
  that brought it instead ([`CIDEIncludes::KeepBringing`]).  Each `#include` the plan adds is tried, last first, and
  one the file has a new error with isn't added ([`CIDEIncludes::TakeBackAdditions`]).
- **Which `#include` a thing comes from** is [`CIncludeGraph::FindProvider`]: the one of its header, else the first
  exported header that reaches it, else the first that reaches it.
- **Forward declarations** are tried in the file's check one at a time ([`CIDEIncludes::FindWholeClasses`]): the type
  checker reports each use of a class not yet defined, which a forward declaration's place in the text can't say.
- **The check** compiles the file's unit, and for a header the units that include it, the nearest first, as many as
  Settings' Refactoring page allows ([`CIDEIncludes::FindUnitsChecked`], [`CIDEIncludes::IsPlanWorse`]).  Each trial
  compiles the unit with the header's new text and the new text of every dependant that is given an `#include`
  ([`CIDEIncludes::MakeDependantTexts`]): a unit reaches dependant headers too, and one left as it is on disk would
  fail the trial for nothing.  The check counts the units it passed over, and the status line says "checked in N of
  M".  An `#include` whose removal gives any of them an error it hadn't is put back.  Errors placed in a system header
  aren't counted: they are the front end's, not the file's.
- **The solution's settings** ([`SSolutionSettings`], `<solution>.hcp65solution`) name its test data and exported
  headers; [`CWorkspaceIndex::FindSolutionOfFile`] gives the solution a file is judged by, its project's, else the
  first whose folder has it.  They aren't in a per-user file, as everyone who opens the solution needs the same
  answer.  Its third list, `Needed`, is the command's own ([`CWorkspaceIndex::SetNeededIncludes`], from
  [`CIDEIncludes::Optimise`]): each `#include` the trial put back, and each kept for the `<>` header it brings,
  written `File>Include`; a file's entries are replaced on each run.  It is there for IncludeHygiene
  ([`CWorkspaceIndex::IsNeededInclude`]), and the Solution page keeps it when it writes the file.
- **One a comment keeps.**  An `#include` with a `//noinspection IncludeHygiene` comment above it is left as it is
  ([`CIncludeHygiene::IsKept`], the check's own function, so the two agree).  It is neither removed nor made a forward
  declaration.  In [`CIDEIncludes::MakeOrderedEdits`] it stays where it is, as the file's own header does: sorting it, or
  adding an `#include` before it, would part it from its comment.
- **Order.**  Optimise #includes sorts too (there is no Sort #includes): `<>` first, then each library's, the lowest
  library first ([`COrderer`] orders them), then the file's own directory's.  Forward declarations go after the
  `#include`s, in `.cpp` files too.  It shows the other files it would give an `#include` before changing them.
- **The workspace.**  It runs over the real solutions opened as one workspace, not a merged solution, so each
  project's include path is read with its own solution's folder.
- Solution Explorer's command ([`CIDEIncludes::OptimiseExplorerSelection`]) does the headers first, so the files that
  include them see their new `#include`s, and closes again the files it opened and didn't change.

## Inlining a function that returns early

A body can be copied to a call only if nothing in it leaves before the end.  [`CIDESingleExit`] writes one that does,
in the shape IntelliJ's Inline Method gives it.  [`CIDEInlineFunction::ReadBody`] has it read the body's syntax
([`CIDESingleExit::Read`]) into a tree of places in the file's text, since the parse has gone by the time the edits are
made, and the same body may be written at many calls.

[`CIDEInlineFunction::ChooseReturns`] says what the returns become at each call, taking the first of these that fits:

1. The call's value is returned: the body as it is written ([`IDE_RETURNS_KEPT`]).
2. `return !F();`, where every value can be written as its opposite: each is ([`IDE_RETURNS_NEGATED`]).
3. The call ends its function or its loop ([`CIDEInlineFunction::FindCallEnds`]): `return;` or `continue;`
   ([`IDE_RETURNS_ENDED`]).
4. The call is the condition of an `if` that only leaves ([`CIDEInlineFunction::ReadCallBranch`]): the returns that
   would run the branch are the branch ([`IDE_RETURNS_BRANCH`]).  A branch that does something is written once
   only.
5. Otherwise one exit: each return sets the result, or drops its value ([`IDE_RETURNS_RESULT`]).

IntelliJ also makes the returns throws at `throw F();`.  That isn't done here: in C++ it would throw each value's own
type, not the type the function returns.

### One exit

After an `if` one of whose branches always returns, the rest of the body goes in the other branch, so nothing has to
be remembered.  The rest is never written twice.  Where more than one way through the `if` reaches it, it goes after
the `if`, in a test of whether the body has finished.

A return in a loop or a `switch` is a `break`.  A loop or `switch` inside another loop is followed by a test that
breaks out of that one too.

[`CIDESingleExit::Plan`] chooses what is tested ([`SIDEExitPlan`]): the result, where no early return gives the value it
starts with, or else `bFinished`.  Where all that is left of the body is to return a constant, the result starts as
that constant and there is no test.

The result is what the call is assigned to, where that is a name.  If it would be set before the body has finished, it
must be a variable of the calling function that the body can't be reading
([`CIDEInlineFunction::IsOwnVariable`]); otherwise a new variable is set and then assigned.

### What it can't write

A return a macro makes has no text of its own to change, and one in the part an `#if` leaves out isn't in the syntax.
[`CIDESingleExit::GetWhyNot`] says so, and such a body is only written as it is.

### Declarations inside the body

The plain declarations a body starts with join the calling function's.  Any later one stays where it is, and the body
goes in braces: its name can't clash with the calling function's or with a second copy of the body, and an object with
a destructor, such as a lock's guard, ends where it did.  A name declared anywhere in the body that the call's
arguments, object, target or branch also use would hide theirs, and is a conflict
([`CIDEInlineFunction::FindHidden`]).

## Code written in another file

[`CIDEUsedNames`] is what a piece of code names that is declared outside it, each with the places that declare it.
Move to File gives the files a function moves to an `#include` for each they lack
([`CIDEMoveClass::AddUsedIncludes`]), and lists first what no `#include` can give them
([`CIDEMoveClass::FindFunctionConflicts`]).  Inline Function gives them to each file a body goes into other than its own
([`CIDEInlineFunction::AddNeededIncludes`]), in the same edits, so that one undo takes back both.  Pull Members Up and
Push Members Down do as Move to File does ([`CIDEMoveMembers::FindMemberIncludes`]).

[`CIDEUsedNames::FindMissing`] says what a file lacks of the names:

- **A header** is needed if none that declares the thing is reached from the file ([`CIncludeGraph::Reaches`]).  A class
  or an enum must have its definition reached, as a forward declaration may not do.  Of the headers needed, one that
  another of them reaches is left out.
- **A macro's body** is read as well ([`CIDEUsedNames::FindMacros`]), as the file that expands the macro needs what the
  body names.  A member it names isn't followed: it is a different class's in each expansion.
- **A name no `#include` can give** is a conflict ([`CIDEInlineFunction::FindFileConflicts`]).  It is the source file's
  own, or its header `#include`s the file.  Two source files that each define the name have two things, so a file with
  its own `SPair` still lacks the body's.
- **In the code's own file** a name declared only after the call is a conflict too ([`CIDEUsedNames::FindLater`]).  It
  isn't declared ahead for the user.
- **The compiler's names** ([`strlen`]) are found apart ([`CIDEUsedNames::FindMissingSystem`]).  The graph then follows the
  compiler's headers too ([`CIncludeGraph::FollowSystem`]), whatever `#if` an `#include` of theirs is in.  The `<>`
  `#include`s to add are chosen from those the code's own file has, or has through its headers: the one the fewest
  `#include`s lead from to the declaring header ([`CIncludeGraph::FindDistance`]).  The file has the name already only if
  it has a header as near as that, or one that leads there by none in an `#if`: GCC's `<stdlib.h>` has an `#include` of
  `<math.h>` that is always left out.  A name that none of them brings is left out.

Whether each call can name the members the body names is [`CIDEInlineFunction::FindNotPublic`]'s answer, from the
member's access, the class the call is in, the class of the object it is made on, and how the body's class inherits the
member ([`CIDEMoveMembers::FindBaseAccess`]).  A friend is taken to be outside, so its calls are listed though they would
compile.

The body's names must also still be what they were ([`CIDEInlineFunction::FindCaptured`]).  A variable of the calling
function hides a member or a global of its name, a member of its class hides a function or a global, and a derived class
hides what it declares again ([`CIDECodeModel::FindHiding`]).  The code may still compile and do something else, so each
is listed, except for an override.

A variable of the body's own that would clash there is numbered instead ([`CIDEInlineFunction::ReadVariables`]).  The
index gives every place the body names it.  Where a macro's body names it, or the index doesn't have it at some place
the body writes the word, it keeps its name and is listed.

[`CIDEIncludes::AddIncludes`] places the `#include`s, in the order Optimise #includes keeps.

## Merging duplicates

[`CIDEMergeDuplicates`] makes functions whose bodies are the same one.  It is given their keys: DuplicatedCode's
finding has them, or [`CDuplicatedCode::FindSameBodies`] finds them for a function.
[`CIDEMergeDuplicates::FindMerging`] compares each with each other before anything is changed, since which one is kept
decides what can be done with the rest.

Bodies are matched token for token as Find Duplicates matches them ([`CIDEDuplicateMatcher`]), any literal matching
another of its kind.  Then every other name in one must be the same symbol of the index as in the other
([`CIDEMergeDuplicates::CompareBodies`]): `miLevel` in two classes is two fields, though it is written the same.  The
match says what the copy calls each of the kept function's locals, and from that which argument goes where
([`CIDEMergeDuplicates::PairParameters`]), so the two may have their parameters in another order.  Their types are
compared as the keys have them.

A copy is deleted if each of its callers can call the kept function instead
([`CIDEMergeDuplicates::FindPairStays`]).  Otherwise it stays, and its body is a call.  It always stays where:

- it is virtual, or a template calls it by its name;
- something names it that isn't a call that can be changed: its address taken, a page, assembly, or a unit that
  doesn't parse;
- the kept function is virtual: the copy's body calls it with its scope (`CTally::Spread(iTimes)`), which no caller
  would write;
- the kept function has an overload of as many parameters, or a class below it another member of its name, that a
  caller could get instead;
- the kept function is less public than it is.

The function suggested is the one that most of the others can be merged into, then the one that most of those are
deleted for, then the one with the most calls ([`CIDEMergeDuplicates::ChooseKept`]).

[`CIDEMergeDuplicates::Merge`] makes the edits from the text each file has, all of them in one [`CIDEFileEdits`], so
they are one undo:

- a copy's declarations and definition are taken out as Safe Delete takes them out ([`FindIDEDeclarationRange`]);
- each of its calls has its name changed, and its arguments put in the kept function's order
  ([`CIDEMergeDuplicates::ChangeCall`], [`CIDEMergeDuplicates::ChangeArguments`]).  In a member function of a class that
  has something of the kept function's name, the name is `::Sum`;
- a copy that stays has its body replaced ([`CIDEMergeDuplicates::MakeBodyCall`]).

The files are then compiled as they would be ([`CIDEFileEdits::CountNewErrors`]), which finds what isn't looked for: a
local variable of the kept function's name where a copy is called.  If there is an error, the copies that were to be
deleted are made calls, which change nothing at their callers, and it is tried once more.

A header is only added to a file whose project already uses something of the header's
([`CIDEMergeDuplicates::IsProjectUsed`]): the lower of two libraries isn't made to #include the higher.

### Literals as parameters

Copies whose literals differ are made one with a parameter in place of them, for whole bodies and for runs of
statements alike ([`IDELiterals.h`]).

- [`FindIDELiteralDifferences`] finds the literals that differ between two copies, and refuses one that the compiler
  needs the value of (a `case`'s, an array's size), one a macro has, and one whose type isn't the other's.  A number's
  `-` is taken with it, so that the parameter is `-1`.
- [`ChooseIDELiteralParameters`] makes them parameters.  Places that hold one value here, and one in each copy, are one
  parameter.  The copies are taken in order, and one that would bring the parameters over
  [`DUPLICATED_CODE_MAXIMUM_LITERALS`] is left, so which are left depends on which function is kept.

Their types are the checked unit's, not guessed from how they are written, so a file whose literals differ is checked as
well as parsed.

The function kept gets them after its other parameters ([`CIDEMergeDuplicates::AddLiterals`]).  Its own calls change
too, which a merge without them never does, so it must be a function whose every use is a call that can be changed.  It
also can't have a default value, which a parameter without one can't follow, nor an overload its longer calls could
be of.

Two literals that are equal by chance are made one parameter, if each copy has one value for both.  Fix All, which has
no dialog to name a parameter in, passes [`CIDEMergeDuplicates::FindMerging`] false for its literals and leaves the
copy.

A selection's Duplicates Detected ([`CIDEExtractMethod::FindDuplicates`]) finds such places in its file as well.  The
function has the parameters of the places that are ticked and no others
([`CIDEExtractMethod::GiveLiterals`]), worked out again at each tick, since two literals can be one parameter for some
of the places and not for all.  A place that differs starts unticked: the function was named with the signature the first
dialog showed, and leaving the ticks as they are keeps it.  Places that would take more than two parameters between
them are all offered, and OK refuses them together, as which to leave is the person's to say.

What a tick adds is compiled before anything is changed, as a finding's run is.

### Runs of statements

A run of statements written in several functions is Extract Method's work ([`CIDEExtractMethod::FindRuns`]).  Where its
own Duplicates Detected looks through one file for what is selected, here the places are given, and may be in several
files.  Each is read as if it were the selection ([`CIDEExtractMethod::FindExtractionIn`]), since what a run is given
and gives back depends on the function around it.  The function is made from the place that most of the others can be
calls of, and of those the first in its file: a function of no class is only seen by what comes after it.

A place is left, and the dialog says why ([`CIDEExtractMethod::IsDuplicate`]), where:

- it is in another class, or in another file and the function would be of no class, which that file couldn't see;
- a variable it is given or returns is of another type, or is used otherwise by the code around it;
- it is in a const function and the new one wouldn't be const;
- in another file, something it names is that file's own ([`CIDEExtractMethod::IsSameUse`]).

The run's literals that differ are parameters after those of its variables
([`CIDEExtractMethod::ChooseLiterals`]).  The finding's hash of each place has its literals in it, so each place is still
found by its own once the code around it has changed.

What is made is compiled before anything is changed, as a merge of whole bodies is.

## What they write

Most of what each refactoring writes is on its own page.  These parts are not:

- **Change Signature**, making a function return nothing, rewrites its bodies' returns itself
  ([`CIDESignatures::ReadSiteReturns`] reads them, [`CIDEChangeSignature::EditSiteReturns`] writes them), and only
  names the variables left assigned and the comments that say what it returned: those are the user's.  What a
  return gave stays where it is in the text and only what is around it is edited, so a call's new arguments inside
  it don't overlap.
- **Change Signature** leaves a call whose arguments come out as they were unedited
  ([`CIDEChangeSignature::AppendCallArguments`]) unless the function is renamed too: its file must be indexed again
  for Rename to find the call under the declaration's new parameters.
- **Change Signature** writes a page's reference again where it writes the parameters
  ([`CIDEChangeSignature::EditPageReferences`]); a page that can't be opened keeps its reference and the code is
  still changed.  A reference that names the function isn't a conflict: it names the function, not its signature.
- **Change Signature** keeps a description's list of a method's parameters in step: a bullet each
  (`` - `pCel`: ... ``) under its `###` heading, which the website's class pages check is a parameter, in the
  declaration's order.  A parameter renamed is renamed there, one moved moves with its lines, one taken out goes;
  a new one isn't added, as the list is of those worth explaining ([`CIDEChangeSignature::EditParameterList`]).  A
  list naming something that isn't a parameter is left for the site's build to report.
- **The script's `changesignature:` step**: a list that names no parameter keeps them all (`return=void` changes only
  what is returned), and `-` takes them all out.
- **Inline Variable** has no dialog, and one undo takes it back.  Inline Function inlines a call on `&cOther` as
  `cOther.Kind()`, and one on `&` of a class with its own `operator &` (a [`Ptr`]) as it is written
  ([`CIDEInlineFunction::IsObjectAddress`]).
- **A member added to a class** goes in the column the class keeps for virtual and static.
- **Extract Class** leaves the members it extracts public.  An extracted interface has no virtual destructor.
- **Convert Macro** keeps the one-line form, the macro's name and its brackets; renaming is left as a separate step.
- **Convert Pointer to Reference** doesn't rename; a reference is named as the object it refers to.  A field may be
  made a pointer, but a pointer field is never made a reference: the classes here set fields in `Init`.
- **Write Template's Interface**'s class form offers, unticked, to make the classes used with it derive from it; the
  name is `C<Template>Interface`.
- **Copy Class** has no key (F5 is Start Debugging here) and is on Alt+Insert's New menu.

## What they refuse

- **Code a macro made.**  It has no source of its own, so a refactoring refuses where its selection or a place it
  would change is in a macro's expansion (the index flags such names), and says so.  A macro itself is the
  index's symbol (`#!text #NAME`, the [code model](code-model.md#index)), so Rename, Safe Delete, Convert Macro
  and Inline Macro find its `#define`s and uses there ([`CIDEConvertMacro::FindUses`]), and none of them sees a
  `#define` or a use in code a configuration leaves out.  A use `##` pasting makes is placed at the use of the macro
  that pasted it and flagged: Rename refuses the macro, Safe Delete counts it as a use, and Inline Macro won't take
  out the `#define`.
- **What a macro makes part of** is read as it is written: a parameter with `= NULL`, a call's argument that is a
  macro's use, a `return NULL;` ([`CIDERefactorUnit::GetArgumentRange`], [`CIDERefactorUnit::GetEnclosedRange`]:
  what is between the tokens either side, when the node's own first or last token isn't written in the file).  So
  Change Signature takes such a declaration and call.  A parameter's name made by a macro still refuses: its uses
  in the body can't be found.
- **Files outside the solution.**  A place in a file the workspace's projects don't have can't be changed; Rename
  refuses the symbol.
- **What can't be told apart**: a call the parser can't tell the overload of, an assembly label that fits more than
  one overload (left, and counted).
- **What wouldn't compile.**  Optimise #includes, Convert Macro, the pointer and reference conversions, Make Member
  Function const and static, the function and member function conversions, Introduce Typedef and the template
  refactorings check the changed files with [`CIDEFileEdits::CountNewErrors`] (Convert Macro with its own list of
  files, [`CIDEConvertMacro::FindErrors`]) and change nothing if there would be an error the files haven't now.  The
  check is the IDE's, not a build: a net, not a proof.  Rather than run a build after a refactoring, which the user
  can do, the checker is made stricter: a type used before it is declared is an error in every kind
  of declaration ([`CCPPCheck::ReportUndeclaredTypes`]).
- **A function template**, by Inline Function.  What its parameters are at a call is worked out by the compiler and
  isn't kept, and most are shared helpers ([`KillRecords`]) that aren't worth inlining.  A class template's member is
  inlined.
- **Code an `#if` leaves out**, and files only another configuration builds, aren't in the index: Rename's text
  search finds them, as unsure.

## Not done

- **Specialisations.**  A template and its explicit and partial specialisations aren't taken together: an explicit
  specialisation of a function template is another symbol to the index, and Change Signature doesn't change it.
- **Constructors** in Change Signature are told apart by how many arguments an object is made with; where another
  constructor takes as many the object is left.  A data member no constructor initialises isn't given an
  initialiser.
- **Safe Delete**: not from Solution Explorer on a file; a member of a template nothing instantiates doesn't say
  its uses may be incomplete; a parameter is refused (it is Change Signature's).
- **Move**: Pull Members Up and Push Members Down don't move a nested class with functions defined
  outside it, and don't check a member's use of the source template's parameters; members going down to
  more than one class keep their assembly labels.  Move Class refuses a class defined across several source files
  ([`CppCompilerLib/CPPPreprocessor_Linux.cpp`] and [`CppCompilerLib/CPPPreprocessor_Windows.cpp`]) and one that each
  needs the other with its header, and leaves a source file it emptied with only its `#include`s.  Move to File
  refuses a static function that is a template or `constexpr`.  What is in an unnamed or inline namespace can't be moved.
- **Extract Method**: a variable declared in the selection and used after it that has to be made where it is (with
  constructor arguments, a reference, a `const`) is refused.
- **#includes**: the compiler's own headers aren't followed, so `<>` `#include`s are never touched; a class
  template is never forward declared; the files given an `#include` aren't checked themselves; a header is checked in
  only as many of its units as Settings says.  A macro body's references are kept once per place, so one that was
  expanded in a unit that has changed since stays until its file is indexed again.
- **Convert Macro**: a macro `#define`d more than once or in the compiler's headers; variadic macros (inlined, not
  converted); only the first 30 files that use a macro are checked.
- **Templates**: Extract Template Parameter on a function or class that is a template already, and its inverse for
  a function template (its arguments aren't written at its calls); a class made a template again by it keeps its
  members inline in its header.  Assembly labels for a template argument that is a language type, for a function
  made a template, for overloads of template members and for a type nested in a class template
  (`#!text Outer<T>::Inner`): such labels are left, as unsure.
- **Make Member Function const** of a family has no check input.
- **The check's calls**: where the type checker reports an error in one of a call's arguments, it doesn't check the
  call's other arguments (CCL's overload resolution, [`CCPPBinder::Resolve`]), so a false error there can hide a real
  one the change brings in the same call.  g++'s `#!text NULL`, `#!text __null`, unknown to the tokeniser before
  2026-12-09, was such a false error, and hid 57 forward declarations that didn't compile.  It is left so: the calls
  that needed it have been right since, and overload resolution is the compiler's riskiest code.
- **Rename**: no preview of the non-code places it finds, and files outside the workspace's projects (plans, notes)
  aren't searched.
- **Remove field and Remove variable**:
    - A write whose value is used is refused if it is `++`, `--` or `+=`, or if it converts the value.  Analyse finds
      no variable that has one written so, as the index has it as read.
    - The layout check misses a class's size taken through a class that holds it as a field, through a typedef, in
      a macro's body, or of a variable declared on another line than its type.  It misses values given in order to an
      object inside another's braces, through a typedef, or returned (`return {1, 2};`).
    - A reference, a volatile type or a class with a destructor behind a typedef isn't seen, nor a class whose
      destructor is its fields' alone, so such a variable isn't refused.
    - A class's constructor or assignment operator that does something isn't a side effect: a local of a class with
      no destructor goes with what its constructor does.
