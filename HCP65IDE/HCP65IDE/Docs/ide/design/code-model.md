# Code Model

What the IDE knows of the code is an index of every name the workspace's C and C++ files declare and use, built by
the compiler's own front end as the build configuration compiles each file.  Navigation, Find Usages and every
refactoring ask it; none of them reads C++ as text.

| Part | Where | Does |
|---|---|---|
| [`CCPPIndex`] | CppCompilerLib | The index: each symbol's places, the classes' bases and the virtual functions. |
| [`CCPPSemanticPass`] | CppCompilerLib | Types a unit's expressions with the compiler's type checker, so `pc->Init()` and an overloaded call are resolved. |
| [`CWorkspaceIndex`] | IndexLib | A workspace indexed as its configuration compiles it, on worker threads, and its documentation pages. |
| [`CIDECodeModel`] | the IDE | Derives from [`CWorkspaceIndex`]: the edits thread and the queries the IDE's features make. |
| [`CIDEIndexServer`] | the IDE | Answers Claude Code's questions of the index ([below](#the-index-for-claude-code)). |
| [`CIDERefactorUnit`] | the IDE | One file parsed with a kept check, for a refactoring ([Refactoring](refactoring.md#building-blocks)). |

## Index

[`CCPPIndex`] is the compiler's, not the IDE's: the IDE drives it and shows what it finds.  Its tests are
TestCppCompilerLib's TestCppIndex, each written up below under what it shows.

### Symbols

<!-- tests TestCppIndexUnits TestCppIndexSignatures TestCppIndexConstructorDefinitions
TestCppIndexVariableTemplateSpecialisation TestCppIndexLabels -->

A symbol is the same symbol in every translation unit that names it, matched by its key ([`CCPPSymbolKey`]): its
qualified name; a function's with its parameter types (`#!text CChars::Append(char const*)`); a local's the place
it is declared (`#!text @File.cpp:12:5`); and a macro's `#` and its name (`#!text #MAX_ITEMS`).  Two units
that declare the same class have the same symbols, overloads are kept apart by their parameter types, and a
definition is found from its declarator, whatever the parser looked its name up as `#!case TestCppIndexUnits`.

A function is keyed by its signature, not by its first declaration's place, so a signature's types need normalising
(typedefs, where `const` is written).  Its key doesn't depend on how its declaration is spelled: `const` before or
after the type, a top level `const`, `(void)` or `()`, the parameters' names and defaults.  Some declarations and
uses need rules of their own:

- **Overloads.**  Without the semantic pass, a call is the overload its number of arguments fits.  A call that
  number doesn't decide is a reference of each overload it could be, flagged [`CPPIF_AMBIGUOUS`]
  `#!case TestCppIndexSignatures`.
- **Constructors.**  A constructor defined outside its class (`#!text CTank::CTank(int)`) is that overload's
  definition, though its name finds the class's own name inside the class.  The class before the `::` is a use of
  the class `#!case TestCppIndexConstructorDefinitions`.
- **Variable templates.**  A variable template's explicit specialisation (`#!text template<> int gmPi<int> = 3;`) is
  another declaration of the variable template, and its use is a reference of it
  `#!case TestCppIndexVariableTemplateSpecialisation`.
- **Labels.**  A label is a symbol of its function (its scope, [stmt.label] 1).  The labelled statement declares it,
  and each `goto`, before or after it, is a reference.  Another function's label of the same name, or a lambda's, is
  another symbol `#!case TestCppIndexLabels`.

[`CCPPIndex::FindSymbolAt`] gives the symbol whose name is written at a line and column, and nothing between names.

### Places

<!-- tests TestCppIndexUsageTypes TestCppIndexContainers TestCppIndexWriteRead TestCppIndexCLinkage
TestCppIndexInternalLinkage TestCppIndexPrivateMember TestCppIndexOffsetof TestCppIndexTypedefFlag -->

Each symbol ([`CCPPIndexSymbol`]) has its places ([`SCPPIndexLocation`]): the file, line, column and length of each
time its name is written, with

- its role ([`ECPPIndexRole`]): a declaration, a definition or a reference;
- its usage ([`ECPPUsageType`]): a call, a read, a write, a base class, a field's type, a template argument, a
  documentation page's reference and so on, worked out from the syntax round it, as IntelliJ groups Find Usages.
  A type named in a declaration is that declaration's kind (a field's, a parameter's, a local's, a global's, a
  function's, a typedef's, a base class); a cast's type is a type in an expression; a variable is read or written
  and a function called.  A class in a template's arguments, however deep, is a template argument wherever the
  template is named (a variable's type, a base class, a typedef, a call, `sizeof`, a type parameter's default)
  `#!case TestCppIndexUsageTypes`.  `#!text offsetof`'s member (`__builtin_offsetof`, as MinGW's and `g++`'s
  `<stddef.h>` write it) is a read of the field, each name of a path (`#!text p.a[1]`) its own class's
  `#!case TestCppIndexOffsetof`;
- the class or function definition it is in: a member's declaration is in its class, a use in the function whose
  body has it, a global's declaration in nothing `#!case TestCppIndexContainers`;
- flags:
    - [`CPPIF_AMBIGUOUS`]: a call the parser can't tell the overload of (above);
    - [`CPPIF_MACRO`]: a name a macro made (below);
    - [`CPPIF_C_LINKAGE`]: a function or variable declared inside `extern "C"`, braced or not, in a namespace too,
      whose label is only its name; not inside `extern "C++"`, a class's members, or the definition outside it
      `#!case TestCppIndexCLinkage`;
    - [`CPPIF_INTERNAL`]: a free function's declaration or definition with internal linkage (`static`, or in an
      unnamed namespace), whose key another file's function of the same name shares
      ([Analysis](analysis.md)); not a static member, a member of a class in an unnamed namespace, a static
      variable or an `extern` function `#!case TestCppIndexInternalLinkage`;
    - [`CPPIF_PRIVATE`]: a class's private member where its class declares it, those before any access specifier
      and those after `private:`; not a struct's, a public or protected one, a friend, the definition outside the
      class or a local `#!case TestCppIndexPrivateMember`;
    - [`CPPIF_WRITE_READ`]: a write whose expression's value is used, so a read too (an increment in a condition,
      an assignment compared); not one that is a statement of its own, a `for`'s increment or a comma's left side
      `#!case TestCppIndexWriteRead`;
    - [`CPPIF_TYPEDEF`]: a typedef's or an alias's declaration.  The index makes a typedef and a class of the same
      key one symbol, so this flag is how a file that declares a name with a typedef is told apart; not a class's
      declaration, nor either name's uses.  The flags are 16 bits wide, and a place is 24 bytes, as it was when
      they were 8 `#!case TestCppIndexTypedefFlag`;
    - [`CPPIF_INSTANCE`]: a name in a template's body that an instance resolved (below);
    - [`CPPIF_MACRO_BODY`]: a name a macro's body gives its expansions, placed at the body's token (below).

### Class hierarchy and template families

<!-- tests TestCppIndexOverrides TestCppIndexAnyBase TestCppIndexRemoveFile TestCppIndexRemoveFileHierarchy
TestCppIndexTemplateInstances TestCppIndexMemberHidingInstances TestCppIndexMemberNameStart -->

The class hierarchy is kept from what each file says (a class's bases, a function declared virtual), so it can be
forgotten with the file ([`CCPPIndex::RemoveFile`]).  [`CCPPIndex::FindOverrides`] answers from it.

The overrides of a virtual member function are those with its name and parameters up and down its class's
hierarchy, siblings too, whichever unit (and whichever class of them) said `virtual` or `override`.  A function no
class made virtual has none, nor has one in an unrelated class.  `override` and `final` say a function overrides a
virtual one.  With none virtual above it, they override nothing (an error), so no one of the family overrides another
`#!case TestCppIndexOverrides`.

A member function's class is read from its key.  [`FindCPPMemberNameStart`] finds where its name starts, after its
class's key and `::`, skipping the `< >` of templates.  [`FindCPPKeyNameEnd`] finds where a name ends, at its
parameters' `(` or its template arguments' `<` `#!case TestCppIndexMemberNameStart`.

A file that changed is forgotten and indexed again.  Its old places go, the other files' stay and its new ones are
found `#!case TestCppIndexRemoveFile`.  Its bases and virtual declarations go with it, so if it is indexed again
without them nothing overrides, while another file's are kept `#!case TestCppIndexRemoveFileHierarchy`.

[`CCPPIndex::AnyBase`] walks a class and every class above it, along each line of bases, asking a test of each
`#!case TestCppIndexAnyBase`:

- [`CCPPIndex::IsDerivedFrom`] asks whether it is the base given.  [`CIDECodeModel::FindOverriders`] uses it to find
  the overriders, for the gutter's marks and Safe Delete.
- The Analyse command's checks ask whether it is an object, whether it is a collection, whether its `Kill` releases
  something, and whether it and its bases are all value classes.

What a name in a template's body names depends on the arguments: `mp->Init()` in `CHolder<M>` is `CFoo::Init` in
`CHolder<CFoo>` and `CBar::Init` in `CHolder<CBar>`.  It is a reference of each, in whichever unit the instance is,
so Find Usages and Rename of either have it: when the unit that indexed the template's header has no instance, and
when one unit has two.  [`CCPPIndex::FindFamily`] answers from those places: a family is the members of different
classes one template's body names by one name, which a refactoring must change together.  A class with the same
member that no instance uses is in no family, nor is the template's own member
`#!case TestCppIndexTemplateInstances`.

A class whose base is an instance can declare a function of the same name as one of the base's.  A name in such a
class is looked up again in the base once the instance is known ([`CCPPNames::BindBaseMembers`]), but the name in the
function's own declaration is not: it names that function.  So a call of it is a reference of the class's own
function in every unit, whether or not the unit skipped the header's names
`#!case TestCppIndexMemberHidingInstances`.

### Macros

<!-- tests TestCppIndexMacroNames TestCppIndexMacroPlaces TestCppIndexMacroBodies TestCppIndexMacroBodyMacros -->

A macro is one symbol for its name, whatever `#define`s it ([`CCPPIndex::GatherMacros`], from the places the
preprocessor records, [`SMacroPlace`]).  Each `#define` is a definition.  These are its references, of usages
[`CPPUT_MacroUse`], [`CPPUT_MacroTest`] and [`CPPUT_MacroUndef`]:

- each expansion, and each name in another `#define`'s body that is a macro there;
- each `#ifdef`, `#ifndef` and `defined()` test;
- each `#undef`.

A name `##` pasting makes is placed at the use of the macro that pasted it, flagged as a name a macro made, with the
use itself first there `#!case TestCppIndexMacroPlaces`.  The macros are gathered before the unit's other names, so
where a macro's use declares something, the macro is the symbol at that place.  What only the configuration or the
compiler defines has no definition.

A class whose name a macro makes is defined where the macro was used ([`CPPIF_MACRO`]), so Go to Class and Go to
Definition find it.  BaseLib's `ARRAY_BLOCK` macro once made [`CArrayBlock`] this way and, with its header
included again, [`CArrayLargeBlock`]; both are now declared without it.  The names a macro's body only uses aren't
references where the macro is used `#!case TestCppIndexMacroNames`.

A name a macro's body gives its expansions is instead one reference at the body's token in the `#define`
([`CPPIF_MACRO_BODY`]), of what the expansion resolved it to, in whichever unit expands it, once however often it is
expanded: `COUNT(x)`'s `Count`.  Where expansions resolve it differently they are a family, as a template's names are
([`CCPPIndex::FindFamily`]): `CLEAR(o)`'s `Init` is `CFoo`'s in one unit and `CBar`'s in another.  A macro no unit
expands names nothing, nor does a name `##` pasting makes, which is written nowhere `#!case TestCppIndexMacroBodies`.
A macro a body uses that is defined only after the body's `#define` is placed at the body's token when an expansion
rescans it, though another unit indexed the body's header first `#!case TestCppIndexMacroBodyMacros`.

### Gathering and merging

A unit is gathered without touching the index ([`CCPPIndex::Gather`] into a [`CCPPIndexUnit`]), so units are
gathered on several threads at once, and then merged ([`CCPPIndex::Merge`]) one at a time.  A header's names are
the same in every unit that includes it, so a unit skips the names of a file another unit has indexed already
([`CCPPIndexedFiles`]), and needn't have parsed them ([Headers left unparsed](#headers-left-unparsed)).  It keeps the
names its semantic pass resolved there, because a template's body is typed only in the units that instantiate it, and
those a macro's body gives its expansions.

The units are merged in their jobs' order, whichever thread finished first ([`CWorkspaceIndex::MergeJobs`]): one
gathered before those ahead of it waits.  A unit that began before an earlier one was merged gathered that one's
headers too; the merge leaves out what it gathered in a file another job gave the index, as the unit would have
skipped it ([`CWorkspaceIndex::MergeJob`], [`SCPPIndexEntry::bKeptIndexed`]), and makes the symbols and texts what it
keeps names in the order a unit gathers them ([`CCPPIndex::AddKeptSymbols`]).  So a header is the first unit's that
includes it and the index is the same on any number of threads, run after run, as the Analyse command's findings are
(before this, the Analyse command over TestBaseLib's solution on 12 threads gave 864 to 866 warnings from run to
run).

### What the checks read

<!-- tests TestCppIndexSuppressions TestCppIndexMacroSuppressions TestCppIndexSuppressedNames TestCppIndexThreadMarks
TestCppIndexThreadResumes TestCppIndexBodies TestCppIndexMacroStatements -->

The index also keeps four things for the checks ([Analysis](analysis.md)).  They are merged with the rest of a unit
and forgotten with its file, so the edits thread keeps them current.

- **Suppressions.**  Each `//noinspection` comment ([`SCPPIndexSuppression`], [`CCPPIndex::GatherSuppressions`])
  applies to the outermost declaration or statement whose first token is the next after it.  The comments between
  and the blank lines don't matter, and one at the end of a line applies to the next line's
  `#!case TestCppIndexSuppressions`.  One above a macro's use applies to the statement or declaration the macro wrote,
  from the macro's name to the last thing written in the use that is part of it, or to the name alone if nothing is
  `#!case TestCppIndexMacroSuppressions`.  [`CCPPIndex::ReadSuppressedNames`] reads the names in the comment, and says
  where the last of them ends, as the IDE's Suppress adds another there `#!case TestCppIndexSuppressedNames`.
- **Thread marks.**  Each mark of [`BaseLib/ThreadRole.h`] is kept for ThreadRole: [`THREAD_ROLE`], [`THREAD_RUNS`],
  [`THREAD_WAITS`], [`THREAD_ON`] and [`THREAD_RESUMES`], each of a thread that [`THREAD_NAME`] declares
  ([`SCPPIndexThreadMark`], [`CCPPIndex::GatherThreadMarks`]).  The mark is read from its expansion, and its thread
  is the name it pastes onto `SThreadName_`.  As a `//noinspection` comment does, it applies to the declaration after
  it, passing semicolons and other marks, and it is of the first name that declaration declares.  A mark in a
  function's body marks nothing, and is kept as being there for the check to report.  So is a mark no declaration
  follows (one before a class's `}`) `#!case TestCppIndexThreadMarks`.  The last mark, [`THREAD_RESUMES`], is kept as
  the others are `#!case TestCppIndexThreadResumes`.
- **Function bodies.**  Each function body ([`CCPPIndexBodies`]) is kept as its tokens, with its locals (parameters
  and variables written alone) and literals marked, and with its blocks' statements, those that only declare marked,
  for DuplicatedCode.  A body is merged once `#!case TestCppIndexBodies`.  Each statement is kept with how many
  statements it is, itself and those inside it.  A statement a macro wrote ([`IsCPPMacroStatement`]) counts as one,
  whatever the macro put in it, and is flagged [`CPPIS_MACRO`].  The statements of a block the macro wrote count as
  none, and so does an empty statement, such as the `;` after the macro's use.  A statement whose own `;` is written
  after a macro's use, as `Assert(x);` is, counts as any other `#!case TestCppIndexMacroStatements`.
- **Findings.**  Some checks need a unit's syntax tree or its semantic pass.  They run as the unit is gathered, while
  those are there ([`CCPPIndexUnitChecks`], InspectionLib's [`CUnitInspections`], given by
  [`CWorkspaceIndex::SetUnitChecks`]).  What they find is kept as findings, each named by its check
  ([`SCPPIndexFinding`], [`CCPPIndexUnit::AddFinding`]), once for a place and check.

## Semantic pass

<!-- tests TestCppIndexSemanticPass TestCppSemanticPassQueued TestCppSemanticPassDeclarations
TestCppSemanticPassExceptionsOff TestCppSemanticPassLambdaBodies TestCppSemanticPassUndeclaredTypes
TestCppSemanticPassHost TestCppSemanticPassEnumeratorChain TestCppIndexSemanticPassWarnings
TestCppSemanticPassMemberPointers TestCppSemanticPassIncompleteBase TestCppSemanticPassHostGlobals -->

The parser alone can't say what `o.Init()` names or which overload `f(x)` calls.  [`CCPPSemanticPass`] runs the
compiler's own type checker over the unit, checking only (no code made; for the host, [`GetCPPHostTarget`], unless the
configuration is a 65's) and going on past what it can't type, and gives each such name the symbol and overload it
resolved to.  So members named through objects (`pc->Init(1)`, `c.miCount`) are references, a call is the one
overload its argument types pick, and a statement it can't type doesn't stop the others: the names in it are still
resolved where they can be `#!case TestCppIndexSemanticPass`.  The type checker is the front end the 65C64 and
W65C816 back ends share, not a checker of the IDE's own, so anything the front end gets wrong shows in both the IDE
and the build.

A name in a template's body can resolve to something different in each instance, and each is kept.  The index also
checks each template as itself ([`CCPPSemanticPass::SetTemplatesAsThemselves`]), so the names in a template nothing
instantiates are in it too.

It checks every function of the unit, called or not, as [the front end's design](../../compiler/design/front-end.md)
says of the check.  What it is shown to check as the compiler does:

- Checking a function queues those it calls, a template's instance not made yet among them, and they are checked
  in turn, so what is wrong in one of them is found `#!case TestCppSemanticPassQueued`.
- A variable's declaration is checked as it is compiled: what the compiler makes isn't an error (an aggregate's
  default member initialiser naming an earlier member, a character array from a string in braces, a `bool`
  initialised directly from `nullptr`, a `const` reference to an object made from a value, string literals for an
  array of `char*`), and what it refuses is (an object nothing can make, a reference with nothing to refer to)
  `#!case TestCppSemanticPassDeclarations`.
- Built without exceptions (the options' default), `throw` and `try` are refused as the compiler refuses them: a
  `try` block, and a function's or a constructor's function-try-block `#!case TestCppSemanticPassExceptionsOff`.
- A lambda's body is checked where the lambda is, whether anything calls it or not, a lambda inside it too
  `#!case TestCppSemanticPassLambdaBodies`.
- A type a declaration names that nothing declares is an error, whether what is declared is used or not: in a
  parameter, a return type, a field, a variable, a base class or a member held by value.  A class declared ahead of
  where it is named isn't one, nor is a name in a template that only an instance has
  `#!case TestCppSemanticPassUndeclaredTypes`.
- The host's own C++ checks without errors: calling conventions in declarators (`void* __cdecl f()`), its
  compiler's builtins and intrinsics (`__builtin_va_arg(ap, T)` is a `T`), and its 8 byte pointers and `#!text size_t`
  `#!case TestCppSemanticPassHost`.
- A global the compiler writes a start up routine for is no error for the host, which has no back end to generate
  the routine with: a struct, or a table of them, holding a string's or a variable's address, and one made by a
  call.  The routine is written and verified, and that is all ([`CCPP65IRFrontEnd::FinishWriting`]); what is wrong in
  such an initialiser is still an error `#!case TestCppSemanticPassHostGlobals`.
- A pointer to a member function, two pointers wide (16 bytes on the host), is a value the compiler does, not an
  integer too wide for it ([`CCPPUnit::Supported`]); an `__int128` still is one
  `#!case TestCppSemanticPassMemberPointers`.
- A pointer to a class only declared isn't a pointer to its base, as an argument, a variable's initialiser or past a
  `...`: what the class derives from isn't known until it is defined.  Defined, it is, and a pointer to it is still a
  `void*`.  g++'s `#!text NULL`, `__null`, is a null pointer constant, so a call with one is checked past it to its
  other arguments `#!case TestCppSemanticPassIncompleteBase`.
- An enum of chained enumerators is checked in a moment: an enumerator's value doesn't work out those before it
  again, which doubled the work with each `#!case TestCppSemanticPassEnumeratorChain`.
- What a build would warn of is kept apart from what it can't compile ([`CCPPSemanticPass::GetWarnings`]): an
  override not declared `override` is a warning, a name not declared an error
  `#!case TestCppIndexSemanticPassWarnings`.

### A kept check

<!-- tests TestCppSemanticPassKept TestCppSemanticPassTemplateAsItself TestCppSemanticPassRecordedEnum -->

A refactoring checks one unit with the check kept ([`CCPPSemanticPass::Check`]'s `bKeep`, through
[`CIDERefactorUnit`]).  A kept check remembers the type of every expression ([`CCPPSemanticPass::GetType`]), which
is written as C++ (a class in its namespace, a template's instance with its arguments, an enum by its name), and how
the place a name names is changed where it is used ([`CCPPSemanticPass::FindChanges`]): assigned, bound to a
reference that isn't `const`, its address taken, or a member function that isn't `const` called on it, through its
members and elements too.  A check that isn't kept, as the index's are, remembers none of it
`#!case TestCppSemanticPassKept`.

A kept check types a template's body as it is written, its parameters standing for themselves: `M*` and
`CHolder<M, N>*`, whatever it is instantiated with, and when nothing instantiates it.  What only an argument would
have (`pv->Init()`) has no type, but what is round it and in it has.  Code outside templates is typed as ever, an
instance by its arguments `#!case TestCppSemanticPassTemplateAsItself`.

[`CCPPSemanticPass::SetRecordedEnum`] names an enum to check as if it were an enum class, for the refactoring that
makes it one: each place its value would be refused is recorded ([`CCPPSemanticPass::GetEnumCast`]), not reported,
and the check goes on, so what follows from a cast is found too.  Another enum that is an enum class is still
refused `#!case TestCppSemanticPassRecordedEnum`.

## A file that doesn't parse

<!-- tests TestCppParserRecovery TestCppParserErrorRecovery -->

The index is built from files as they are being written, so most of a file must be indexed while part of it can't
be parsed.  A declaration (in a namespace or a class) or a statement that can't be parsed is skipped and kept as its
tokens, and the parser goes on as it was before it ([`CCPPParser::RecoverAt`]): in the same scope, so what follows is
declared where it should be `#!case TestCppParserRecovery`.  Each error is kept with its token
([`CCPPSyntaxTree::GetErrorToken`]) and its line, the declarations after it are still symbols, and the tree prints
the skipped text as it was written `#!case TestCppParserErrorRecovery`.  The rest of the parser is the compiler's
([the parser](../../compiler/design/front-end.md#parser-and-syntax-tree)).

## How a workspace is indexed

[`CWorkspaceIndex`] indexes the workspace the way its build compiles it:

- **The configuration.**  One name for the workspace ("Release|HCP65C816"); each solution builds its own solution
  configuration of that name, and each project the project configuration the solution maps it to, else its first.
  Choosing another configuration indexes again ([`CIDEConfigurations`]).
- **The projects.**  A CppCompilerLib project ([`CProject`]) for each of the workspace's, once however many
  solutions have it, with the project configuration's include directories and defines
  ([`CVcxProject::GetIncludeDirectories`], [`CVcxProject::GetPreprocessorDefinitions`]), and the defines MSVC makes
  itself (`_MSC_VER`, `_WIN32`, `_WIN64` for x64, `_DEBUG` for Debug).  The build configuration's compile options
  ([`CBuildConfiguration::SetCompileOptions`]: exceptions, the conversions allowed) go to the type checker, so a
  file is checked as it is built.
- **A 65 configuration.**  A project whose solution is read with a 65 build configuration (platform `HCP65C816`,
  `SFT65C816` or `HCP65C64`: the W65C816's or the 65C64's) is indexed as `hcp65build` compiles it.  It has the
  target's own defines in place of MSVC's, made by the code the build uses ([`CCPPTarget::AddDefines`]:
  `__W65C816__` or `__65C64__`, `__LIBC65__`), so the two can't differ, and its machine's define, `__HCP65__` or
  `__SFT65__` ([`CBuildConfiguration::GetMachineDefine`], which the build gives the compiler too).  Its system
  headers are Libc65's, not this machine's: those of the project called Libc65 that the solution's configuration
  builds, with that project's include directories, as the build finds them ([`CWorkspaceIndex::FindLibc65`]); a
  solution that builds none has the directory the index was handed ([`CWorkspaceIndex::SetLibc65Directory`]).  A
  project's own compile options take the place of the program's where it has any
  ([`CWorkspaceIndex::SetOwnOptions`]), as its build compiles it.  And it is type checked for its target
  ([`CBuildConfiguration::GetTarget`]), so an `int` is the size it is there.  The code in `#ifdef __W65C816__` is
  what Find Usages and Rename see; the `#ifdef _WIN32` beside it isn't indexed.
- **A GCC configuration.**  A project whose solution is read with a GCC build configuration (`Release|GCC-x64`) is
  indexed as `g++` compiles it on Linux: with the defines of the project's own GCC-x64 configuration
  ([`CBuildConfiguration::FindProjectConfiguration`], which the build finds it with too), `g++`'s for 64-bit Linux in
  place of MSVC's (`__GNUC__`, `__linux__`, `__x86_64__`, and `__INT_MAX__` and the others GCC's `<limits.h>` takes
  its values from), and Linux's headers in `g++`'s order ([`FindGCCHeaderDirectories`]) for the system's.  So an
  `#ifdef LINUX_GNU` block is what is indexed and the `#ifdef _WIN32` beside it isn't.  On Windows the headers are a
  WSL distribution's, the default first, read through `\\wsl$` (reading them starts WSL).  They are looked for when a
  project is first read with a GCC configuration ([`CWorkspaceIndex::FindGCCDirectories`]), not when the workspace
  opens, since that can take seconds.  Where none are found (no WSL, or no GCC in it), its `#include <...>` lines
  aren't found, and the Indexing tab shows one line saying why in place of each of them
  ([`CWorkspaceIndex::IsMissingGCCDirectories`]).  Its types are still the host model's (a `long` isn't made 64 bits).
- **The system headers.**  For any other configuration the compiler's own headers on this machine come after the
  project's directories ([`CWorkspaceIndex::AddDefaultSystemDirectories`], [`FindSystemHeaderDirectories`]).  On
  Linux MinGW's headers
  stand in for the Windows SDK's, so the index also defines GCC's names for the target (`__x86_64__`, `__i386__`),
  without which MinGW's `winnt.h` stops with an `#error`.  If they aren't installed, almost nothing parses, and
  [`CWorkspaceIndex::IsMissingSystemDirectories`] says so.
- **The files.**  Every `ClCompile` item that is C or C++ ([`IsIndexedSourceFile`]; an HCP65 project's `.asm` items
  aren't), each a job on 12 worker threads.  Headers are indexed through the units that include them, their
  preprocessed output kept for all the units in one [`CPPHeaderCache`].  The first unit, in the jobs' order, to
  include a header is its includer ([`CWorkspaceIndex::GetIncluder`]): an edited header is parsed in that unit.
  Once every unit is indexed, each `ClInclude` header that none included is indexed as a unit of its own, and is its
  own includer
  ([`CWorkspaceIndex::AddUnincludedHeaders`], [`IsIndexedHeaderFile`]): a class nothing uses yet, a template only
  a test instantiates, is still in the index, so Navigate, Find Usages and the website's references to code see it.
- **Problems.**  What a unit couldn't include is kept once and shown on the Indexing tab ([`CIDEIndexing`]), with
  the time the whole index took.

`hcp65index` makes a [`CWorkspaceIndex`] the same way, without a window, for the website's symbol table.  Its
`-config` names the build configuration, else each solution is read with its first.

`hcp65index` frees a project's cached headers as soon as that project's jobs are done
([`CWorkspaceIndex::SetForgetFinishedProjects`], [`CProject::ForgetCachedHeaders`]).  A cached header is keyed by
its project's own header files, so no other project's unit can replay it.  Kept to the end, over the website's five
solutions, they were more than 4 GB, and the index couldn't be made on a machine with 8 GB; freed, it peaks at
2.4 GB (Release, 2 threads, 2026-12-19).  Over LogiCim's and HCP65 Sculpt's solutions the symbol table is the same
byte for byte either way, and took 152 s against 148 s by the clock.  The IDE keeps them: its edits thread parses a
project's files again at any time.

What is left grows with the threads, each a whole unit.  With headers left unparsed, and so with the projects' records
of them and the gathered units that wait, it is 2.7 GB on two threads and 6.0 GB on twelve (the website's five
solutions, 2026-12-25): about 2 GB and 0.33 GB a thread.  So without `-threads` it runs as many threads as the memory
available holds ([`CWorkspaceIndex::ThreadsForMemory`], from [`SystemMemoryAvailable`], which a cgroup's limit
lowers): 2 GB and 0.5 GB a thread, up to twelve.  `-progress` prints how many.

`hcp65index` has two options for measuring the index itself:

- `-order <file>` writes the index in its own order ([`CIndexOrder`]): each file and symbol by its number, and each
  symbol's places as the index holds them.  The symbol table is sorted, so it can't show two indexes merged in
  different orders; this can.  It is how two runs, or one thread and many, are compared.
- `-times` prints how much of the threads' time went on each phase ([`CIndexTimes`], [`CWorkspaceIndex::SetTimes`]).
  For each project it also prints how many of the tokens its units parse are in headers that its first unit, its
  first two or its first four include.  It prints the most gathered units that waited at once to be merged.
  It says how many header declarations were left unparsed, how many of those were used after all, and how much memory
  the projects' records of them take.

The IDE runs the threads Settings' Indexing page says.  [`CIDEIndexing`] keeps the number and gives it to the code
model made for each workspace ([`CIDECodeModel::SetIndexingThreads`]).  With none set it runs as many as the memory
holds, by the same sum ([`CIDECodeModel::StartIndexing`]).  It keeps every project's cached headers, which the sum
doesn't count, so over many solutions at once a smaller number may have to be set.

### Headers left unparsed

A unit includes far more than it uses.  With [`CWorkspaceIndex::SetLazyHeaders`] a unit leaves a header declaration
unparsed until it uses one of its names, as the compiler's builds do ([`CCPPHeaderIndex`]; the compiler's front end
page, "Headers: skimmed, lazy and read back").  The IDE turns it on, and `hcp65index` does unless it is given
`-nolazy`, which is there to compare the two.

What a unit parses must not depend on which thread was first, or the index would change from run to run.  So it
depends on the jobs' order alone:

- Each project has records of its own.  Only its first [`WORKSPACE_INDEX_RECORDING_UNITS`] units add to them, one after
  another.
- The project's other units are started when those have been parsed ([`CWorkspaceIndex::RunProjectJobs`]), and only
  read the records.
- A header indexed as a unit of its own records and reads nothing.
- `hcp65index` frees a project's records with its cached headers.  The IDE keeps them, for its edits thread.
- They are all freed when an index is started, and when the projects are made again.

A gathered unit is kept in memory until those before it are merged.  All the projects' first units are started at
once, so units of later projects could pile up behind the first project's.  A thread therefore takes the first job in
the jobs' order that is ready, not the one that has waited longest ([`CWorkspaceIndex::TakeJob`]).

The index is the same with it as without, in its own order too: a header's names are given by the first unit that
includes it, and that unit parses it whole.  TestIndexLib's TestIndexLazy compares the two over a solution of two
projects, on one to four threads.  Over larger solutions the two were compared by hand on 3 threads (Release x64,
2026-12-25), with the class links and what couldn't be included the same too.  The most memory each took was
within 5% of the other's:

| Solution | Units | Whole | Lazy |
|---|---|---|---|
| The Kernal | 504 | 130 G instructions | 115 G, 11% fewer |
| HCP65 Sculpt | 1,318 | 2,161 G | 1,508 G, 30% fewer |
| LogiCim | 1,594 | 2,397 G | 1,716 G, 28% fewer |
| HCP65Emulator | 2,008 | 2,636 G | 1,894 G, 28% fewer |
| HCP65IDE | 2,391 | 5,512 G | 4,181 G, 24% fewer |

## Edits thread

The index is built from the files on disk; an open file with edits is indexed again from its editor.  That is
[`CIDECodeModel`]'s own work, on one edits thread beside the indexing threads:

1. A tab notices its editor changed (its change count).  Once it has been left alone for 400 ms
   ([`CIDEEditorTab::TakeEdits`]), or at once before Rename, Find Usages, Go to or a refactoring asks the index
   ([`CIDEEditedFiles::UpdateEditedTabsNow`]), a copy of its text is given to the edits thread
   ([`CIDECodeModel::ProcessEditedFiles`]).
   When one edited tab is due, every edited tab is given with it ([`CIDEEditorTab::IsIndexDue`]).  A refactoring opens
   the files it changes, and a tab just opened is due at once; a header whose tab was open already would be given
   400 ms later, after the files that include it had been parsed with its old text.
2. The thread parses the file once and makes everything from that parse: the highlights, the syntax ranges, the
   outline (breadcrumbs, File Structure), the index's places for the file (its old ones forgotten), and the
   problems a build would find (the Problems tab's Current File).  A header is parsed in the unit that includes it,
   with what comes before it there ([`CWorkspaceIndex::SetHeaderText`], which waits for any indexing, as the units
   being indexed read the header's old text); only the headers' cached output that depends on it is forgotten.
3. The UI thread takes the results ([`CIDECodeModel::TakeEditedFiles`]) and applies the highlights, outline and
   problems only if the editor hasn't changed since its text was copied.

When more than [`IDE_EDITS_ON_WORKERS`] (8) files are given at once, as by a refactoring's edit of many, they are
parsed side by side on worker threads of their own, as the workspace is when it is opened
([`CIDECodeModel::ProcessEditedFilesOnWorkers`]).  Each file's parse, highlights, problems and gathered places
([`CIDECodeModel::ParseEditedFile`]) read nothing of the index, and each parse makes its own unit.  Edits worked out
at once before a query ([`CIDECodeModel::ProcessEditedFiles`] with `bNow`) use the workers too, from the UI thread,
with the edits thread idle.

An edited file's unit leaves its headers unparsed as the indexing's do ([`CWorkspaceIndex::UseHeaderRecords`]): the
index has their names already, and only the edited file's places are given again.  A header that is edited or
highlighted is always parsed whole itself ([`CParsedUnit::AddWholeHeader`]).

An edit in one header can change what a declaration in another means, so a header's new text drops every project's
records ([`CWorkspaceIndex::DropHeaderRecords`]).  The next file indexed in a project is parsed whole and records them
again; until then its other parses are whole.  Among many files given at once, the project's first records and the
rest of its files wait for it ([`CIDECodeModel::RunWaitingWork`]), so what each parses depends on the order they were
given in and not on the workers.

So a source file edited again and again gains, and a header doesn't.  In instructions, a checked parse of
`IDEUsages.cpp` takes 16.2 G whole and 12.8 G with its headers left unparsed, 21% fewer; the first after a header's
edit, which also makes the records, takes 18.5 G, 14% more (Release x64, 2026-12-25).

The merges are the edits thread's.  Each file is merged once every file before it is merged, in the order given
([`CIDECodeModel::MergeEditedFile`]), so the index ends as it would one file at a time.  (A merge keeps a place two
units share once, so the order could show.)  A documentation page among the files isn't parsed on a worker: it is
resolved again when its turn in that order comes.

A Find Usages straight after Move to Namespace of [`CChars`] (906 uses) first indexes again every tab the move edited.
It took 44.4-44.8 s one file at a time and takes 7.2 s on the workers, its results the same (TestBaseLib's
solution, Release x64, two runs each, 2026-12-14; opening indexes the whole workspace in 8 s).

Each file is still checked twice, once as the index reads it (templates as themselves) and once as a build does,
since the two check different things.  The IDE checks set the number of files with `HCP65_IDE_EDITS_ON_WORKERS`:
the check rename-file-then-class-workers sets it to 0, so every edit goes to the workers.

An edited tab is indexed again only once the workspace's indexing has finished, and again whenever the index is
built afresh from the files.  A documentation page edited is resolved again the same way, and parsed for its
preview ([`CIDECodeModel::ParsePage`]): IndexLib's [`CMarkdownParser`] reads it against the website's map of pages
([`CWorkspaceIndex::GetDocsSiteMap`], read once when the site is found), and each reference link is given what the
page's resolve found for it on that line (its kind, the line it goes to, or its error).  The [`CMarkdownDocument`]
goes to the UI thread with the highlights, which gives it to the tab's preview
([Editing](editing.md#markdown-preview)).

## Index's locks

The index, the includers and the pages are behind one mutex, which the indexing threads and the edits thread hold
only to merge what they parsed (the parse is done outside it).  What the UI thread asks on every tick has mutexes of
its own, so a tick never waits for the index: the indexing's progress, problems and time
([`CWorkspaceIndex::IsIndexing`], [`CWorkspaceIndex::GetIndexingProgress`]) are behind `mcCountsMutex`, and whether
the edits thread is busy and its jobs' counts ([`CIDECodeModel::IsProcessingEditedFiles`],
[`CIDECodeModel::IsEditsJobDone`]) behind `mcEditsMutex`.  Before, they shared the index's mutex, and the IDE stopped
answering while Analyse Solution held it.  Where both are taken the index's comes first.  TestIndexLib asks the
counts while another thread holds the index (TestWorkspaceIndexProgressWhileHeld).

The index's mutex is a [`CSharedMutex`]: the queries, the include checks' reads and the pages' getters hold it
shared, so they run side by side, and only the merges (an indexed unit, an edited file, a resolved page) and what
empties the index ([`CWorkspaceIndex::StartIndexing`], [`CWorkspaceIndex::Reset`]) hold it alone.  It replaced a
[`CMutex`], whose shared lock was shared only on Windows.  [`CSharedMutex`] is an SRW lock on Windows and a
`pthread_rwlock_t` on Linux, asked to let a waiting writer in before later readers, as the SRW lock does.  A query
never writes: the project items' map ([`CWorkspaceIndex::FindProjectFiles`]) is filled outside the index's lock, and
only on threads the IDE waits for before it forgets it ([`CIDECodeModel::ForgetProjectFiles`]).

Analyse Solution runs on a thread of its own ([`CIDECodeModel::StartAnalysis`]).  It holds the index shared from
start to end, so the index it reads doesn't change under it and the UI's queries go on beside it.  A writer waiting
for the lock would hold up the readers that come after it, so nothing waits for the lock:

- No edit is given to be indexed while a run goes ([`CIDEEditedFiles`]); highlighting goes on.
- What wants the index as the editors have it ([`CIDEEditedFiles::UpdateEditedTabsNow`]) waits for the run in a
  dialog with Cancel ([`CIDEBuilding::WaitForAnalysisOnUIThread`]).  So do a file closed without saving its edits
  ([`CIDEEditedFiles::ReindexDiscarded`]) and files changed on the disk ([`CIDEEditedFiles::ReindexFromDisk`]).
- What wants only the text's syntax ([`CIDEEditedFiles::UpdateEditedSyntaxNow`]: Extend Selection, File Structure)
  parses without indexing.
- The edits thread's merge waits on a condition variable for the run to end ([`CIDECodeModel::WaitForAnalysisEnd`]),
  for an edit given just before a run started.

What writes into the index or remakes the projects the run reads cancels it first: [`CIDECodeModel::Reset`],
[`CIDECodeModel::StartIndexing`], [`CIDECodeModel::WaitForProjectUsers`] and [`CIDECodeModel::ForgetProjectFiles`].
The run reads the open files' texts as they were copied when it started ([`CIDEAnalysisTexts`]), as nothing of the
UI's may be read from its thread.

## Queries

[`CIDECodeModel`] answers the IDE's features from the index, copying places out of it ([`SIDELocation`]) so nothing
holds the index's own memory: [`CIDECodeModel::FindDefinition`], [`CIDECodeModel::FindReferences`],
[`CIDECodeModel::FindRenameTarget`], [`CIDECodeModel::FindOverriders`], [`CIDECodeModel::FindImplementations`],
[`CIDECodeModel::FindSuperMethods`], [`CIDECodeModel::FindCallers`], [`CIDECodeModel::FindClassBases`],
[`CIDECodeModel::FindGoToSymbols`] and the rest.  The `#include` queries read the files' texts, not the index, and
find an `#include` as the compiler would ([`CWorkspaceIndex::FindIncludeFile`]: beside the includer for `""`, then
the project's directories, then the system's), so Rename File and Optimise #includes change only the `#include`s
that find the file.

[`CClassRelations`] (`hcp65index -relations`) reads every link from one of the workspace's classes to another out of
the index's places, for the class explorer.  Each link has a kind, and the kinds have a strength:

- **Strong:** what a class is and holds.  `base`; `overrides`, to the topmost ancestor declaring virtual a function
  it overrides; and `value`, `pointer` and `contains`, by a field's type.
- **Then `uses`:** a member function's declaration in the class names it.
- **Weakest, `body`:** a member function's body names it, as a local's type, a cast, `new`, `sizeof` or the class of
  a `C::F`, but not in the definition's parameters, which the declaration already linked.

A body place's container is the function, not the class, so its class is its key's scope (`CMap::Add(Ptr<CImage>)`
is `CMap`'s).  A member called through a field (`mcCel.mpcImage->Draw()`) names no class: the field's class was
linked where the field is declared.

Each link also keeps the members making it ([`SClassRelationMember`], [`CClassRelations::GetMembers`]).  They are
what a class diagram's lines are labelled with:

- the fields holding the other class, and whether a collection of pointers holds it (a template named `...Ptr`,
  StandardLib's [`CArray`], [`CSet`] and [`CIndex`], or a pointer argument, `CHashMapTemplate<CImageCel*, size>`);
- the member functions whose declarations name it (the one declared last at or before the place, as parameters run
  on over lines), or whose bodies do;
- the functions overriding its virtual functions.

[`CClassRings`] chooses what a class's two ring diagrams show: out (what it derives from, holds and uses) and in
(what derives from, holds and uses it).  It builds them as SupportLib's diagram model, which [`CDiagramRingLayout`]
lays out, so the IDE's class explorer and the website's class pages use the same code.  Its rules were worked out
class by class over the prototype in the repository's `reports/Class explorer measurements`:

- **Ring 1** is a side's links, at most 16, ranked by their kind and then by their share of links among the centre
  and its neighbours.  The everyday classes (the object system, text, numbers, geometric types and BaseLib's and
  StandardLib's collections, [`CClassRings::FindGroup`]) are listed in the centre's box rather than drawn, unless
  one is an ancestor.  They count as everyday only for a centre outside their group and folder.
- **Ring 2** is the 12 most important classes a step further on the same side.  Importance is Adamic-Adar over the
  paths through ring 1, each path weighted by its links' strengths, its ring 1 class's share of links among the
  centre and ring 1, a hub's fan-in and the everyday classes counting a tenth ([`CClassRings::GetPathWeight`]).
- **The centre's box** lists its own fields, folded after 8, but not those holding a ring 1 class of the out side
  (they label its line).

Over the prototype's five classes (CSpriteMap, CImage, CCPPIndex, CW65C816, CTrueTypeFont) it chooses the
prototype's boxes.  Its labels find what the prototype's text matching missed, such as the functions a macro
declares.

## Code completion

Completion needs the type of the expression before a `.`, `->` or `::` in the time of a key, and a checked parse of
the file takes 47 ms in a BaseLib file and 1.7 s in `IDEUsages.cpp` (2026-11-21).  So it has two paths, both asked
at once (the user page is [the editor's](../editor.md#code-completion)):

- The light path ([`CIDELightTyper`]) works out the expression from the text and the index alone, with no parse:
  names, members, calls by what they return, indexings, `this`, casts, typedefs.  It answers only what it is sure
  of, so the list opens at once when it can.
- The kept parse ([`CIDEExpressionTyper`]) checks the file on the edits thread ([`CIDECodeModel::RunEditsJob`]) with
  the expression put in brackets where it was written and the line finished, so nothing unfinished is left for the
  parser: IntelliJ's dummy name done the other way round.  Where the light path had nothing, the list opens empty
  with a note that it is working, and closes if the parse has nothing either.  In a header it is a parse of a unit
  that includes it, the header's text given to that parse alone ([`CWorkspaceIndex::ParseUnit`], which has the
  preprocessor read it in the header's place: [`CCPPPreprocessor::AddFileOverride`], any number of headers in one
  parse).  It isn't set for every parse ([`CWorkspaceIndex::SetHeaderText`]): set that way from the edits thread, it
  waited for the edits thread's own jobs, this one among them, and the IDE hung.

The kept parse leaves its headers unparsed until they are used ([`CIDERefactorUnit::SetLazyHeaders`]), if the project
has records of them; it never makes any, so what they hold doesn't depend on when a key was pressed.  It may read
them because it is freed on the edits thread, which a header's edit waits for before it drops them.  A refactoring's
unit parses everything, as it reads other headers' declarations straight from the tree.

After `goto` the list is the function's labels ([`CIDELightTyper::FindLabels`]): a label is in no scope, so the
other names are left out of it, and labels out of every other list.

The list ([`CIDECompletion`]) is WindowLib's [`CChooserPopup`] driven by the editor, which keeps the keys; it only
grows ([`CChooserPopup::ItemsChanged`] keeps the selection).  The index has no access, so [`CIDEClassAccess`] reads
a class's from its text.  Complete Code by Type ([`CIDEExpectedTypes`]) uses the light path only and doesn't wait.
Members of a `CModPlayer*` took 15 ms from the key and the names in scope starting `C` (21,709) 33 ms (Release x64,
the ModPlay workspace, 2026-11-26); before the index was asked only for the names wanted, the member list took
385 ms.

## Documentation pages

A project's Markdown items are documentation pages ([Documentation Pages](../documentation.md)).  Once the C++ is
indexed, each page's references to code are resolved by [`CReferenceResolver`], the same code the website's build
runs through `hcp65index -resolve`, and each becomes a place of what it names with usage [`CPPUT_Documentation`]
([`CWorkspaceIndex::IndexPages`]).  So Find Usages lists the pages, and Rename changes them, as it changes code.

What the workspace doesn't declare is looked up in the website's symbol table
([`CWorkspaceIndex::SetSiteSymbols`]): such a reference links, but is no place in the index.  The website is the
`mkdocs.yml` that is an item of a project ([`CWorkspaceIndex::FindDocsSite`]), or else one a project's properties
name ([`CIDECodeModel::FindDocsSite`]).

[`CMarkdownParser`] reads a page as MkDocs does, with the extensions `mkdocs.yml` turns on.  It reads the page's
blocks (headings, paragraphs, lists, tables, code, quotes, admonitions, collapsibles, pictures, rules, the raw HTML
the pages use), each with its source lines, and its runs and links ([`CMarkdownDocument`]).  The parser is IndexLib's,
beside the site's other Markdown code ([`CDocsSite`], [`CReferenceResolver`]), and TestIndexLib parses every page of
the website's sources with it.

Two kinds of mermaid fence are read too:

- A flowchart ([`CMermaidFlowchart`]): its nodes, labels and edges.
- A class diagram, read as strict Mermaid ([`CMermaidClassDiagram`]).  It has classes, their annotations
  (`<<interface>>`, `<<abstract>>`) and their members.  A member has a visibility; a generic written `Ptr~CImage~` is
  shown as `Ptr<CImage>`; a method's return type is shown before its name as C++ declares it, `bool AddSprite(...)`;
  `*` makes it abstract, and `$` static and underlined when drawn.  Its relations are inheritance, realisation,
  composition, aggregation, association, dependency and plain links, with labels.  What strict Mermaid leaves out
  (notes, namespaces, cardinality, other annotations, a class's label or generic, styles) is an error at its line,
  not ignored.

A link to a class page, which the website makes as it builds (`libraries/<library>/classes/<Class>.md`), finds the
description beside the class's header that the page is made from ([`CDocsSite::FindClassPage`]: a `## [`Class`]`
section of a `Name.md` beside a `Name.h` in the library's folder).  A link to a library's Classes page
(`libraries/<library>/classes/index.md`), which the website makes for a library with any class page, finds the
library's first description, by path; a library without one has no Classes page, so the link names nothing.

The website's diagrams are drawn from the same parse.  [`CPageDiagrams`] (`hcp65index -diagrams`) makes each mermaid
flowchart and class diagram a SupportLib [`CDiagram`], and lays it out to the site's column.  It writes it as an SVG
named by a hash of the block's text with its blanks made single spaces ([`CPageDiagrams::GetName`]), which the
site's `tools/diagrams.py` computes from the fence alone.  A mermaid block it can't read fails the site's build at
its fence's line, and a class diagram fails it at the line breaking its rules.

A class diagram ([`CPageDiagrams::MakeClassDiagram`]) has a class box for each class, with its fields then its
methods.  A line to a base runs from the base, so bases are laid out above, and the diagram is never turned.  A
label that is a name is in the code font.  The diagram's title is the block's `accTitle:` line (Mermaid's accessible
title, which both readers read), else the heading it is under.

The highlighted box is the diagram's subject's ([`CPageDiagrams::FindCentre`]).  In a class description it is the
class whose section the diagram is in ([`CPageDiagrams::FindSubject`]: the last `##` or `###` heading before it,
`[`Class`]` or `[`Class::Member`]`).  Elsewhere it is the class with the most lines, ties going to the first with
members.

Given the site's symbol table (`-table`, the folder of `symbols.txt`, `files.txt` and `relations.txt`), a class
diagram is checked ([`CPageDiagrams::CheckClassNames`]).  A box must name a class, and a member line's name must be
one of its class's members, one it inherits too.  Each is resolved through [`CReferenceResolver::ResolveSymbol`] as a
page's reference is; types and parameters stay free text.  A name that fails stops the build at its line.

The boxes are ranked by the class explorer's own choice ([`CPageDiagrams::FindMinorBoxes`]).  Around the subject, a
box that [`CClassRings::Choose`] wouldn't draw on either side is drawn lighter, [`DBS_Minor`]: one not in ring 1 nor
among ring 2's most important (an everyday class among them), or one naming no class.  The class links come from
`relations.txt` ([`CClassRelations::Read`]: its classes and links, without the index, enough to choose but not to
build a ring diagram).

The IDE's preview draws a class diagram with the same [`CPageDiagrams::MakeClassDiagram`], unchecked and unranked.
SupportLib's [Diagrams](../../libraries/supportlib/diagrams.md) page is the layout's design.

The website's class pages are made from what [`CClassPages`] finds in the index for each description, a `Header.md`
beside its `Header.h`.  One index run, `hcp65index -out <table> -relations -classpages <folder>`, writes the site's
symbol table, prints the class links and makes the class pages.  For each description it finds:

- the classes the header declares (not nested classes or templates), and which are pages and which helpers.  A class
  only its own header's classes use, never a base, is a helper: a section of the page of the first of them that
  isn't a helper itself;
- each class's header comment and its `//Design page:` line ([`CClassQuery::ReadComment`]);
- its members in the order the header declares them, each with its access (the last label above it) and its
  declaration's text up to its `;` or `{`.

Each page's two ring diagrams are [`CClassRings`]' with their keys, laid out by [`CDiagramRingLayout`] and written as
SVG only when they change.  A box whose class has a page links to it, and a helper's box to its section, from the
page's place, `libraries/<library>/classes/<class>/`.  The library is the header's folder's name in lower case.

Each member function's line ends with how many other classes call it ([`CountOtherCallerClasses`], an override
counting the calls of what it overrides).  It is `-` for a field, a house method ([`IsHouseMethod`]) or a member of a
class no description describes.  The count orders the site's list of what the descriptions leave out.

For the page's Javadoc-like members:

- Each member function is followed by the functions it overrides, nearest first ([`CClassPages::PrintOverridden`],
  [`GatherOverridden`]).  Such a function is an ancestor's function of the same name and parameters that is
  virtual, or below one that is, as `CSquare::Area` is between [`CShape`]'s virtual `Area` and `CCircle`'s.  So a
  member without a description of its own shows the one it overrides.
- Each class has the classes it derives from, nearest first ([`CClassPages::PrintAncestors`]).
- Each of those ancestors that no description describes is printed once, with its members, so a page lists what it
  inherits ([`CClassPages::PrintBases`], its header read with [`CClassRelations::GetFileText`]).
- Each ancestor that is an everyday class, by the class diagrams' rule ([`CClassRings::FindGroup`]: the object
  system, text, numbers, geometric types and collections), is named once with its group
  ([`CClassPages::PrintEveryday`]).  A page folds what it inherits from those into one line, below its members'
  details: a page is about what its own class does.

What a description is written from is asked of the index too: `hcp65index -usages` ([Finding what a member's
description depends on](../analysis.md#finding-what-a-members-description-depends-on)) resolves each name as a page's
reference is ([`CReferenceResolver::ResolveSymbol`]), widens a function named without its parameters to every
overload of its class's ([`FindMemberSymbols`]: the index's keys up to their parameters), adds the functions it
overrides and those overriding it ([`CCPPIndex::FindOverrides`], as Find Usages does), and lists each one's places
that aren't declarations, with how each uses it (the place's [`ECPPUsageType`]) and the function or class definition
it is in, the place's container ([`FindMemberUsages`]).  The container is what makes it worth having: each use names
the next body to read.

## The index for Claude Code

Claude Code asks the running IDE's index through MCP tools ([Claude Tab](../claude-tab.md#asking-the-index)).  The
running IDE has the index already made, kept up with the files, and with the editors' unsaved edits in it; a program of
its own would have to index the solution first.

`hcp65mcp` is between them.  Claude Code starts it and talks to it on its standard input and output, a JSON-RPC message
a line; it finds the IDE, passes a call on over a loopback socket and gives back the answer.  So the IDE reads no JSON,
the tools are listed whether an IDE is open or not, and an IDE started again in the middle of a session is found by the
next call.

| Class | Where | Does |
|---|---|---|
| [`CMCPServer`] | ClaudeLib | A message in, the message to answer with out: the protocol, with no reading or writing of its own.  Its calls go to a [`CMCPTools`]. |
| [`CIndexClient`] | ClaudeLib | `hcp65mcp`'s [`CMCPTools`]: chooses the IDE, sends it the call and waits for its answer. |
| [`CIndexServerFile`] | ClaudeLib | The file an IDE says it is there with, and [`CIndexServerFiles`] those there are. |
| [`CIndexListener`] | ClaudeLib | The IDE's end of the connections, none of whose reads or writes wait. |
| [`CIndexAnswer`] | ClaudeLib | An answer as it is written, places with their lines of code, cut to a size. |
| [`CIDEIndexServer`] | the IDE | Listens, and answers from the window's tick once the index is up to date. |
| [`CIDEIndexCall`] | the IDE | One call answered: its symbols found from its arguments, and what the tool says of them. |

The tools' names, descriptions and arguments are ClaudeLib's ([`GetIndexTools`]), and what the model is told of them
together ([`GetIndexInstructions`]).  They are in every session's context, so they are short.

### Finding the IDE

An IDE listens on a port the system gives it and writes a file named by its process in the user's settings folder
(`Index`): the port, a token, the workspace's name and the folders its code is in.  It is written again when the
solutions open change and when the IDE's window is activated, and deleted when it stops listening.

[`CIndexClient`] takes the IDE whose folders hold the one Claude Code was started in, or are inside it, and of several
the one used last.  An answer's first line names the workspace that answered, so the wrong one shows.  A file whose port
refuses is of an IDE that was killed, and is deleted.  `HCP65_IDE_INDEX` names the one file to use, which the Claude tab
sets.

A scripted run doesn't listen, as the checks run many IDEs side by side as the same user, unless
`HCP65_IDE_INDEX_FOLDER` names a folder for its file.

### Who may ask

The tools only read, and only this computer can connect.  A request must begin with the token, 128 bits from the
system's random source ([`SystemRandomBytes`]) in a file only its user can read.  One that doesn't, is too long or
hasn't all come in two seconds is dropped, as is a program that stops reading its answer.  The token is never written to
a log or an answer.

### Answering without holding up the IDE

The queries fill maps with no lock, so they are the UI thread's, and a call is answered there: from a tick, which looks
for one every 250 ms, the interval changes on the disk are looked for at, so an idle IDE does nothing more for it.

A call waits, the IDE going on as usual, until every edit in the editors and every file seen to have changed on the disk
is in the index ([`CIDEIndexServer::IsAnswerable`]).  It waits 100 ms at least, since a file Claude has just written may
not have been noticed yet, and three seconds at most.  Nothing is hurried for it: bringing the index up to date at once
parses on the UI thread, which can take seconds.  What still isn't in the index when it is answered is named at the
answer's end ([`CIDEIndexCall::AddNotIndexed`]), and so are the files with unsaved changes, whose lines are the editor's.

### Naming a symbol

A symbol is named as a page's reference names it (`CChars::Append`, `CShape::Init(int)`, `MAX_ITEMS`) or by a file and a
line it is written on, which is how a local is asked about.

- A page's reference is resolved from a table of every symbol, made once a run.  The IDE's would have to be made again
  with each edit, so a name is looked up in the index itself ([`CSymbolNames::Find`]): 60 to 130 ms among the 374,000
  symbols of nine solutions.
- A function named without its parameters is every overload of it.  Its uses are taken with those of what overrides it
  and what it overrides, as [Find Usages](../navigation.md#find-usages) takes them.
- A name that is several things (a class and a macro) is answered with the list of them.
- [`CIDECodeModel::FindMatching`] matches part of a name as Go to Symbol does, and what is before a `::` with the scope.
- `find_callers` also gives the callers of the functions a virtual one overrides, since a call through a base may be a
  call of it, but not the calls that name their class.

An answer has at most 200 places and 24,000 characters, below the length Claude Code puts in a file instead of the
conversation.  One that was cut says so, and how to narrow it; `find_usages` then counts the uses in each folder.

## Speed

Measured 2026-11-06 on the 782 units of HCP65Kernal with 8 threads, a Linux Release build with frame pointers, by
instruction counts (other sessions loaded the machine): the startup index went from 1002G to 593G instructions,
14.1 s to 9.6 s on a quiet machine, with the index the same but for overloads now resolved.  The fixes:

- the syntax tree's child loops were quadratic, and are a visitor ([`CCPPSyntaxChildVisitor`]);
- a symbol's key is cached for the unit ([`CCPPIndex::GetUnitKey`]);
- the type table is looked up by kind and base chain, in the same first-match order;
- a header another unit indexed isn't gathered again ([`CCPPIndexedFiles`]), but the semantic pass's names in it
  are.

What was left was structural: every unit parsed and type checked all its headers again (parse about 35% of the time,
the semantic pass about 45%).  Leaving unparsed what a unit doesn't use cut that ([Headers left
unparsed](#headers-left-unparsed)).  On that run 16 threads took 11.6 s against 8's 13.6 s, for 700 MB more, which wasn't worth it then.

Measured 2026-12-13 on nine solutions opened as one workspace (2,322 files, Windows Release, 8 cores): more than 8
indexing threads were slower (8: 318 s, 12: 368 s, 16: 453 s), and stack samples at 16 had 60% of the threads waiting
for the heap's lock, taking and giving back the 64 KB chunks of each unit's syntax tree.  So an indexing thread
parses with a workspace of the compiler's ([`CCPP65UnitWorkspace`], [`CWorkspaceIndex::TakeUnitWorkspace`]), which
keeps a unit's tokens' and tree's memory for the next unit, as the compiler's own parallel builds do; the workspaces
are freed when the last unit is indexed ([`CWorkspaceIndex::KillUnitWorkspaces`]).  With it 8 threads take 302 s, 12
take 235 s and 16 take 231 s, each about 1 GB more at its peak than before (16.1 GB at 12 threads), so the index uses
12.

Checking each template as itself in the index was measured on 2026-11-15 on HCP65ModPlay.sln (793 files,
Debug|HCP65C816, a Release x64 IDE, three runs each): 25.1 to 25.3 s without, 26.7 to 27.0 s with, about 6% more.  It
is on.

Leaving headers unparsed was measured on 2026-12-25 in the IDE itself, over TestBaseLib's solution (Release x64, the
same build but for the switch): opening it takes 352 G instructions against 482 G, 27% fewer, and indexing again the 85
files a rename of [`CFileBasic`] edits takes 123 G against 147 G, 17% fewer.  By the clock little of it showed, on a
machine busy with other work.

## Not done

- Code an `#if` leaves out in the chosen configuration isn't in the index, and a file only another configuration
  builds is only text.  A `#define` or a macro's use in such code isn't either, so Rename, Safe Delete and Convert
  Macro don't see it (Safe Delete counts the `#define`s from the text and leaves them).
- A partial specialisation isn't checked as itself, and a template's value parameter is 1 in the check
  (`M maItems[N]` is an array of 1).
- The index is served to Claude Code by a running IDE only.  Without one, `hcp65index` answers the same questions a run
  at a time, after indexing the solution.
- An index call isn't answered while a dialog is open in the IDE: a window under a dialog isn't ticked.
- The index's server hasn't been run on Windows, only compiled for it (2026-12-25).
