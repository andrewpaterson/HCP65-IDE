# Analysis

Analyse Solution (Build > Analyse Solution, and `hcp65index -analyse` on the command line) runs checks over a whole
solution and shows what they find in the Inspection Results tab (`hcp65index` prints it, as a build prints its
warnings).  Its purpose is the code an agent
writes that needs fixing or cleaning up: what is dead, repeated, superseded or speculative.  What the user sees is on
[Analysing a Solution](../analysis.md).  This page is how it is built.  The plan it is built from, with its
measurements, its questions and the order the checks come in, is [`AnalysisPlan.txt`].

## Parts

| Part | Is |
|---|---|
| InspectionLib (`HCP65-IDE/Libraries/InspectionLib`) | The checks and their run.  It depends on CppCompilerLib's index, IndexLib's workspace (its projects, #includes and pages) and BaseLib only, not on the IDE, so the IDE, `hcp65index` and the inspections to come share it. |
| [`CInspection`] | A check: its name (the one a `//noinspection` comment gives), its tier, what it finds and what to do about it ([`CInspection::GetFinds`], [`CInspection::GetDo`]), and [`CInspection::Inspect`], which adds its findings to the run. |
| [`CAnalysis`] | One run: every check over an index ([`CAnalysis::Run`]), its findings in the files under a root, those a comment suppresses taken out, printed with a summary ([`CAnalysis::Print`]). |
| [`CUnusedStaticFunction`] | A static function nothing in its file calls: the first check. |
| [`CDuplicatedCode`] | Bodies and runs of statements written again. |
| [`CCPPIndexBodies`] | Each function body's tokens and statements, kept by the index for the checks that read code. |
| [`CValueTests`] | Each body's tests of one expression against values: case groups, chains of `==` or `!=`, single compares. |
| [`CRepeatedValueSet`] | The same set of values tested in several places. |
| [`CEnumFactScatter`] | An enum's facts written in the functions that use it. |
| [`CHelperBypassed`] | An expression written out that a short function returns. |
| [`CUnusedLocal`], [`CUnusedParameter`], [`CUnusedPrivateMember`] | Locals, parameters and private members nothing uses ([`CAnalysis::GetUses`]). |
| [`CUnusedFunction`], [`CUnusedLibraryFunction`] | Functions nothing calls, a program's and a library's ([`CWorkspaceIndex::GetProgramFiles`]). |
| [`CDeadCluster`] | A program's functions only dead functions call. |
| [`CForwardingFunction`] | A function that only passes its parameters on, with one caller. |
| [`CAnalysis::IsConditional`] | Whether a body may do more under another configuration: an `#if` round it or in it. |
| [`CConstantParameter`], [`CConstantResult`] | A parameter every call passes the same constant; a function that always returns success. |
| [`CSingleImplementation`], [`CNeverOverriddenVirtual`], [`CTemplateOneInstantiation`] | An abstract class with one derived class, a virtual nothing overrides, a template with one set of arguments. |
| [`CRedundantDeclaration`] | A function declared in two files or more. |
| [`CUnreachableCode`] | A statement after a jump in its block. |
| [`CNameVariantPair`] | An unused function beside a used variant of its name. |
| [`CDeadOption`] | A bool or enum field only ever set to one constant. |
| [`CUnusedField`] | A public or protected field nothing reads. |
| [`CUnusedEnumerator`] | The enumerators nothing names, an enum's in one finding. |
| [`CUnusedResult`] | A function whose result no call reads. |
| [`CFieldNeverWrittenAfterInit`] | A field only set where its object starts, always to the same constant. |
| [`CLongParameterList`] | A function of eight parameters or more. |
| [`CHiddenArgumentMember`] | A member set round a function's calls and put back: an argument those calls' code reads. |
| [`CDataClump`] | Parameters passed together to several functions. |
| [`CStringDispatch`] | An if-else ladder of string compares, each branch giving one target a constant. |
| [`CNearDuplicates`], [`CNearDuplicate`] | Bodies nearly the same: copied and then changed. |
| [`CCloneInconsistency`] | A name a near copy renames everywhere but one place. |
| [`CRepeatedExpression`] | A statement, or two, written the same in several places. |
| [`CRepeatedPattern`] | The same four calls one after another in several functions. |
| [`CHandLoop`] | A loop written by hand where a helper does it. |
| [`CWordInList`] | A loop looking for a text in a list of texts. |
| [`CCharacterTest`] | A test for a letter or `_` (and a digit) written out with its ranges. |
| [`CMallocObject`] | One object allocated with a cast and its size, where `NewMalloc<T>()` does it. |
| [`CScratchArray`] | An array allocated and freed in one function by hand, where a local [`CArrayTemplate`] does it. |
| [`CListByHand`] | A linked list walked by hand along a next or previous field. |
| [`CUndescribedMethod`] | A method of a described class given its first caller from another class, with no section in the description. |
| [`CNotForNewCode`] | A class Collection Choice marks "not for new code" used on a changed line. |
| [`CFacilityCopy`] | A function body near a facility's the facility pages name. |
| [`CChangedLines`] | The lines a change touches, from `git diff -U0` and the files git doesn't track: Print shows only the findings on them ([`CAnalysis::SetChanged`]). |
| [`CStatementTokens`] | A statement's tokens, its grouping parentheses (and its braces, unless asked to keep them) left out, each with its index in the body, as the shape checks read them. |
| [`CInconsistentDeclarationParameterName`] | A declaration whose parameters are named otherwise than its definition's. |
| [`CVirtualNearMiss`] | A member function a letter from a base's virtual it doesn't override. |
| [`CBaseKnowsDerived`] | A base's virtual returning a class derived from it. |
| [`CLookupDowncast`] | A lookup whose result its callers cast to the classes derived from what it returns. |
| [`CPlanReference`] | A comment citing a plan. |
| [`CClassFieldsMissing`] | A [`Ptr`] or [`Weak`] field its class's `Class()` doesn't name. |
| [`CCommentInspection`] | A file's comments, outside strings, for the checks that read them (StaleCommentName, PlanReference). |
| [`CRepeatedBranch`] | Branches the same but for names, one after another: an if-else chain's or a switch's. |
| [`COptionalCollaborator`] | A pointer tested for NULL before calling it or another object the same way, again and again. |
| [`CLongFunction`] | A function of more than 150 lines that isn't a table of rows. |
| [`CClassBodies`] | The analysed bodies grouped by their class, for the checks of a class as a whole. |
| [`CClassInspection`] | Each class with member functions in the analysed code, for the checks of a class's functions as a whole (LargeClass, ClassCohesion, FeatureEnvy). |
| [`CLargeClass`] | A class of 80 member functions or more, and the members only forwarding to one field. |
| [`CClassCohesion`] | A class whose member functions fall into groups sharing no field and no call (LCOM4). |
| [`CSymbolInspection`] | Each symbol of a kind the index has, for the checks of one symbol (ClassFieldsMissing, MemberPrefix, ObjectRules, SupersededCall). |
| [`CBodyInspection`] | Each analysed function body, for the checks of one body at a time (HouseCalls, ByValueParameter, CoChange). |
| [`CClassFields`] | Each class's fields, linked, for the checks of a class's fields as a whole (MemberNotInitialised, ByValueParameter). |
| [`CMemberPrefix`] | A member whose prefix doesn't follow its type. |
| [`CHouseCalls`] | A call the house writes another way: strcmp and its forms ignoring case, new and delete. |
| [`CSupersededCall`] | A call of a function the code's own comment says not to call. |
| [`CObjectRules`] | A Ptr, a Weak or an object held by a class that isn't an object. |
| [`CTransientMark`] | A UI project's class whose `Class()` chain has no `Transient()`, and a transient class's Save or Load returning only false. |
| [`CLifecycleInspection`] | Each class with an Init: its Init and Kill bodies and what they call, for the two below. |
| [`CInitKillMembers`] | A field inited and never killed, inited twice, or killed before a field given its address. |
| [`CMemberNotInitialised`] | A field an Init never names. |
| [`CByValueParameter`] | A `#!text CChars`, or a large struct, passed by value and never changed. |
| [`CNamingConvention`] | A type's name that doesn't follow the house's table. |
| [`CParameterPrefix`] | A parameter's prefix that doesn't follow its type. |
| [`CCoChange`], [`CChangeHistory`] | Functions the history changed together that don't call each other; the functions each commit changed. |
| [`CFeatureEnvy`] | A member function using more of another object's fields than its own class's. |
| [`CStaleCommentName`] | A name in a comment that nothing in the solution is called. |
| [`CHeaderIncludeCycle`] | Headers that #include each other. |
| [`CLayerViolation`] | Projects whose files #include each other's headers. |
| [`CIncludeHygiene`] | An #include nothing comes from; a function defined in a header without inline. |
| [`CProjectLayers`] | Which projects' files #include which's: what LayerViolation and HelperBypassed share ([`CAnalysis::GetProjectLayers`]). |
| [`CThreadModel`] | Each function's threads, from the [`BaseLib/ThreadRole.h`] marks, and each thread's starts and waits: what the three thread checks share. |
| [`CThreadRoleInspection`] | A job that waits for its own thread. |
| [`CBodyPattern`] | Each analysed body's tokens, one at a time, for the checks of a pattern inside a statement: operands, arguments and brackets found in the tokens, and one finding a statement. |
| [`CSelfAssignment`], [`CRedundantExpression`], [`CIdenticalBranches`], [`CAssignmentInCondition`], [`CBitwiseLogicalMix`], [`CSimplifyBooleanReturn`], [`CNoEffectStatement`], [`CSuspiciousMemset`] | Slips: the same operand twice, the same branch twice, `=` for `==`, precedence, a statement that does nothing, a memset's arguments swapped. |
| [`CUnboundedFormat`], [`CTerminatorRoom`], [`CAllocationSizeArithmetic`], [`CSizeofPointer`] | Unsafe buffers: a write with no bound, no room for a terminator, a size that may wrap, a pointer's sizeof. |
| [`CStubBody`], [`CShadowedName`], [`CCheckAfterUse`], [`CIntegerDivisionToFloat`], [`CUnnecessaryCast`], [`CRedundantCondition`], [`CSwappedArguments`] | A placeholder body, a name hiding another, a NULL test after a use, an integer division put in a float, a cast that does nothing, a condition already known, arguments swapped. |
| [`CTautologicalAssert`], [`CTestWithoutAssert`] | A test's assert that can't fail; a test that asserts nothing. |
| [`CUnitInspections`] | The checks made on each unit as the index gathers it, while its syntax tree and its semantic pass are there: their findings are kept in the index for their check to report. |
| [`CIntegerWidth`] | The compiler's 16 bit warnings, as a 65 configuration's check gives them. |
| [`CFlowGraph`] | A function body's control-flow graph, over its typed syntax tree: blocks of whole expressions, and which way a condition goes. |
| [`CFlowAnalysis`] | A data-flow analysis over a graph, forward or backward: a bit a fact, joined by union or intersection, solved to a fixed point. |
| [`CLocalFlow`] | A flow over a function's locals, found by the symbols the parser resolved their names to, what each is read from its declaration. |
| [`CFlowConditions`] | A few of a function's conditions, for a flow that keeps its facts apart for each value of them: worlds of the state, a condition's way dropping those it contradicts. |
| [`CUninitialisedLocal`], [`CKillPaths`], [`CDeadStore`] | A local read before it is set; a local Init and not Killed on a path, Killed twice, or used after its Kill; a value stored to a local that no path reads. |
| [`CUnboundedIndex`] | An index past a for loop's bounds: `i + k` where the loop's condition counts the array, `i - k` from a start below k. |
| [`CUnguardedParameterFlow`], [`CUnguardedParameter`] | A parameter used with no test first, kept in each unit with each call passing NULL or 0; matched across the units. |
| [`CCallOutcomes`], [`CSwallowedError`], [`CIgnoredResult`] | What the index's bodies do with each call's result, by the function each call resolved to; a failed call returning true where its others return false; a result ignored where its others are tested. |
| [`CSharedPool`] | A thread object waited for from two threads. |
| [`CLockConsistency`] | A field used on two threads with no lock held at both. |
| [`CSourceLines`] | Source files' lines, read once, for the checks that read what the index doesn't keep. |
| [`CVariableTypes`] | Which fields and locals the unused checks leave out for their type or their union. |
| [`CIDECodeModel::StartAnalysis`] | The run in the IDE, on a thread of its own ([`CIDECodeModel::RunAnalysisThread`]), with the index held shared and the units that didn't parse added.  The index's mutex isn't re-entrant, so the checks ask the index only through what doesn't take it: the `Held` forms ([`CWorkspaceIndex::FindNeedsHeld`], [`CWorkspaceIndex::FindWrittenNamesHeld`], [`CWorkspaceIndex::FindIncludesInHeld`]) and the include graph made with [`CIncludeGraph::InitHeld`].  One that takes it would wait behind a writer waiting for the run. |
| [`CIDEBuilding::Analyse`] | The Build.Analyse command: it waits for the index to be up to date, starts the run over the open files' texts as they are then ([`CIDEAnalysisTexts`]), shows its progress in the Build tab, and once it has ended gives its findings to the Inspection Results tab ([`CIDEInspectionResults::Keep`]) and writes its summary to the Build tab ([`CIDEBuilding::PollAnalysis`]).  Build > Cancel ([`CIDEBuilding::Cancel`]) cancels it ([`CAnalysis::Cancel`]). |
| `hcp65index -analyse` | The same run from the command line, after indexing the solutions cold. |
| [`CWorkspaceIndex::GetUnparsedUnits`] | The units whose last parse had errors, for the summary. |

## Run

What is analysed is the open solutions' files under the repository the first solution is in, or under its folder if it
isn't in a repository.  On the command line `-root` can name another folder.  The index is the code model's, in the
chosen build configuration only.  A finding's file must be under the root, so system headers and other repositories'
code are left out, and not in a `#!text ThirdParty` folder ([`CAnalysis::IsThirdParty`]: UnusedField found 1,908 and
UnusedEnumerator 106 there, in code the house doesn't change); [`CAnalysis::AddFinding`] drops both.
[`CAnalysis::IsAnalysed`] takes `/` and `\` as the same separator: on Windows the index's files have `\` and a
repository's root `/`.

Each check adds its findings.  They are sorted by file, line, column and check, because the index's order differs
from run to run, and then the suppressed ones are taken out.  The rest are printed Warnings first, then Review:

```text
<file>:<line>:<column>: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).
```

A Review finding's kind is `note`.  `hcp65index` prints the paths relative to the root, so a terminal's reader sees
short ones.  The IDE asks for the summary without the findings ([`CAnalysis::Print`] with `bFindings` false): thousands
of lines in the Build tab would say again what the tree shows by check and file.

The summary follows.  It gives:

- the files analysed and the findings of each tier, with the suppressed ones counted;
- each check's count, against the last run's;
- the units whose parse had errors, since no check sees the code the parser skipped (CLion falls back to local
  checks for such a unit).

The last run's counts are a file beside the first solution, its extension replaced by `.analysis`
([`CAnalysis::GetCountsFile`]): a line a check, its name, a tab and its count ([`CAnalysis::ReadCounts`],
[`CAnalysis::WriteCounts`]).  The IDE and `hcp65index` both read it before printing and write it after, so a terminal
run and an IDE run compare with each other.  Every repository's `.gitignore` has `*.analysis`.

`hcp65index -analyse`'s exit code is 0 whatever it finds, and 1 only if the solutions couldn't be read: the findings
are a list of work to do, not a failure.

## Checks' descriptions

What a check finds and what to do about it are said once, in the check: [`CInspection::GetFinds`] and
[`CInspection::GetDo`] return the text of its row in the table on [Analysing a Solution](../analysis.md#checks).
They are Markdown as that page is written, with its references to code and its links.

`hcp65index -checks` prints the checks in the order of their names, a row each ([`CAnalysis::PrintChecks`]), and the
site's `inspection_table.py` writes the rows into the page between two marker comments.  The page holds the table
itself, not a mark that the site's build fills in, because the site links a reference to code only where it stands in
a page's own text, and because the page is read in the IDE too.  The site's checks fail when the page and the checks
differ.

## Tiers

A check is a Warning once its precision has been measured on this code, by reading a sample of its findings.  A new
check comes in as Review, and is promoted when its false positives are gone.  A
library's public function the open solution doesn't call is Review (UnusedLibraryFunction), not a Warning, because
the other solutions that use the library can't all be known.

So the tier says how sure a check is, not how much its findings matter in a given folder.  A `.inspections` file says
the second: `warning` or `review` there gives the check's findings the other tier under that folder
([`CInspectionProfile::GetTier`]).  Each finding keeps the tier its own file has ([`CAnalysis::AddFinding`]), so one
check can have findings of both.  The summary then shows both counts; the last run's count beside them is the check's
whole one, so runs compare whatever the files say.

Set Severity in the Inspection Results tab ([`CIDEInspectionResults::SetState`], Disable Inspection's function too)
writes the root's file and gives the check's findings the tiers the files now say, with no run.  The tier a check is
built with needs no line, so choosing it takes the line out.

With Group by Severity a check with findings of both tiers has a row under each.  The one under the tier that isn't its
own has a key of its own ([`CIDEInspectionResults::AppendKey`]), so each is open or closed by itself, and neither says
how many the last run found, which is a count of both.

## Suppression

A `//noinspection Name` comment keeps a finding out of the next run.  It applies to the declaration or statement whose
first token follows it: a finding anywhere in that span, from its first token to its last, is suppressed.  So a
comment on its own line covers what comes below it, even with other comments between them, and a comment at a line's
end covers the next line's declaration, not its own line's.  One before a closing `}` applies to the `}`, where what is
found at a function's end is reported.  Several names are separated by commas
(`//noinspection UnusedLocal, UnusedStaticFunction`).  This is IntelliJ IDEA's comment.  The summary counts the
suppressions, so a run shows how many findings were silenced.

A finding of a pair, DuplicatedCode's or NearDuplicate's naming the only other copy, keeps that copy's place
([`CAnalysis::SetFindingPair`]), and a comment at either place keeps both out: what isn't a copy one way isn't the other
way, and a comment on code just written needn't go into the library it resembles as well
([`CAnalysis::IsSuppressed`]).  With more copies, the others are still
each other's, and stay.

The comments come from the preprocessor's list of them ([`CSourceFile::GetComments`]).  The index keeps only those
that start `noinspection` ([`SCPPIndexSuppression`]: the file, the names, and the span of the outermost syntax node
whose first token is the first after the comment; [`CCPPIndex::GatherSuppressions`], CommonLibraries commit
48d041497), so they are merged, removed with their file and kept current by the IDE's edits thread like the rest of
the index: a comment just typed and not saved counts once it is indexed.  What the index keeps of the comments, and
their test, are on [Code Model](code-model.md#what-the-checks-read).  [`CAnalysis::IsSuppressed`] matches a
finding's file, check name and place against them.

An #include is no declaration or statement, so the index has no span for a comment above one.  IncludeHygiene reads
that comment from the file's text ([`CIncludeHygiene::IsKept`]): one on the `//` lines directly above the #include, with
no blank line between, and for that #include only.  It still adds the finding, marked as suppressed
([`SInspectionFinding::bSuppressed`]), so that the summary counts it.  [`CIDEIncludes`] asks the same function, so
Optimise #includes leaves an #include whose finding the comment keeps out.

## Checks turned off

[`CInspectionProfile`] reads the `.inspections` files over the files a run analyses, as far up as the run's root, so a
root above several repositories finds each one's own.  Each folder's file is read once, through the run's texts
([`CWorkspaceFileTexts`]), which give an open file as its editor has it.

- [`CAnalysis::Run`] reads the files first ([`CAnalysis::ReadProfile`]).  A check that the root's file turns off and no
  other file turns on isn't run at all ([`CInspectionProfile::IsOnAnywhere`]).
- Any other check runs over every file, as one that compares files must, and [`CAnalysis::AddFinding`] drops what it
  finds in a file it is off for ([`CInspectionProfile::GetState`]).
- A check that wasn't run has no count, in the summary or in the counts kept for the next run, as a 0 would read as
  "nothing left to fix".  The summary names what each file turns off, and the tiers it gives
  ([`CAnalysis::PrintProfile`]).
- A line that a change adds or changes and that turns a check off, or sets it for review, is named in the summary of a
  run over the change's lines ([`CAnalysis::SetChanged`]): a change can't hide or play down its own findings without
  the run saying so.  A `warning` line taken out isn't seen, only lines added.

The IDE changes the root's file only ([`CIDEProfileFile`]).  It edits the text line by line
([`CInspectionProfile::SetLine`]), so the file's comments and its other lines stay, and a check turned on again loses
its line.  A file open in an editor is changed there, as one undo step, and saved.  Disable Inspection resolves the
findings the files now turn off, so not those in a folder whose own file turns the check on.  The settings page
([`CIDEInspectionsPage`]) changes nothing in the tab.  It names the folders with a file of their own, found over the
solutions' files as a run finds them, but not what those say.

## UnusedStaticFunction

The first check, chosen because the index answers it exactly.  A free function with internal linkage (`static`, or
in an unnamed namespace) can only be called from its own unit.  If nothing in its file names it, it is dead.

- The index marks such a declaration [`CPPIF_INTERNAL`] (CommonLibraries commit 93a7b4600, 2026-12-07).
- Two files' static functions of one name have the same key (the key has no file in it), so each definition is
  judged by the references in its own file only.
- A reference from inside the function itself (recursion) doesn't count, because its container is the function.
  Two unused functions that call each other are left for DeadCluster.
- A function defined `static` in a header is left alone: every unit that includes the header has a copy, and most
  never call it.
- A reference in a file that isn't a unit counts: a unit may include a `.inl` or a header that calls its static
  functions (`TimSort.cpp` includes `TimSort.inl` four times, and the calls are there).  A reference in another
  `.cpp` names that unit's own function of the name.
- A use the configuration leaves out (`#if`) isn't in the index, so the function is reported.  That is the check's
  known false positive.

It found nothing in CommonLibraries' libraries or HCP65-IDE on 2026-12-07, and a search of the text agreed.  It is
a Warning because what it reports is exact.

## DuplicatedCode

IntelliJ IDEA's name for the inspection.  A function's body, or a run of a block's statements, that is written again:
the same token for token but for the locals (parameters and variables named alone, not after `.`, `->` or `::`), each
of which is always the same other name, as Find Duplicates matches ([`CIDEDuplicateMatcher`]).

The index keeps what it needs ([`CCPPIndexBodies`], CommonLibraries commits 96766a678 and 316b927e1): as each unit is
gathered, each function body's tokens, a local or a literal marked, the text of each kept once, and the statements
of its blocks, with how many statements each is ([`CountCPPStatements`], which Find Duplicates also uses) and
whether it only declares.  The bodies are merged once per place and forgotten with their file, so the edits thread
keeps them current as it does the rest of the index ([Code Model](code-model.md#what-the-checks-read)).

The check:

1. Whole bodies of 30 or more tokens (boilerplate not counted) are hashed, the locals all alike, and the bodies of a
   hash split into groups that match.
2. From each statement, the fewest statements of its block that are six statements (those inside counted) and 30
   tokens make a window; windows are grouped the same way, a window overlapping one of its group in the same body
   left out.
3. A group of windows whose places, a statement on, are another group's is chained into it: a chain is one run at
   each place, matched again over its whole length.
4. Where groups overlap (a run inside a duplicated body, or the same statements matched at another alignment), only
   the one of most tokens times places is kept.
5. A finding at each place names the first other place in order of file and line, and how many more there are.  Where
   the two have different literals it says how many, and the first as each has it
   ([`CDuplicatedCode::AppendLiteralsDiffering`]): `2` and `3` match, but the copies do different things.
6. A finding's fix is Merge Duplicates ([`IF_MergeDuplicates`]), given the keys of the copies whose literals are the same
   as its own, or that at most [`DUPLICATED_CODE_MAXIMUM_LITERALS`] parameters would do for
   ([`CDuplicatedCode::GiveFixes`]).  Two places with `2` here and `3` there would be one parameter
   ([`CDuplicatedCode::CountLiteralParameters`]).  A copy a `//noinspection` comment keeps is in none, and one with no
   other copy that near gets no fix.  A body has only its function's name and place, so overloads are told apart
   by where each is defined ([`CAnalysis::FindBodyFunction`]).

Boilerplate is a statement that can't tell a copy from code that only looks alike, because once the locals are
renamed every function has it.  It is:

- a declaration that sets nothing (`CChars sz;`), or a call with no arguments of a local's function (`sz.Init();`,
  `sz.Kill();`);
- while literals are free, a call given literals only ([`CDuplicatedCode::IsLiteralCall`]: `printf("...\n");`).  A
  usage text's lines are then any usage text's (the commit hook's first runs reported a usage text's lines as copies);
- while literals are free, a table of values by case.  That is a switch whose statements, past their case labels,
  are only a local set to a literal, `true` or `false` (`iWidth = 4;`), `break;`, or a literal returned (its
  default's `return false;`) ([`CDuplicatedCode::IsTableSwitch`]).  Its lines are boilerplate too, but for those
  returns ([`CDuplicatedCode::IsTableStatement`]).  Every such table is then any other.

Only a table's lines are boilerplate.  Outside a switch, `iCount = 0;` opens a run as much as any statement does.  In
a switch that does more, its `break;`s are part of the copy, as Sound.cpp's sample conversion is the image
resampler's (2026-12-15: the optimiser's table of remainder widths had been the PNG reader's of samples).

Boilerplate doesn't start a run, and doesn't count towards a run's six statements or a body's 30 tokens.  But a run
goes on over it: chaining windows into a run steps to the next statement that isn't boilerplate
([`CDuplicatedCode::NextCounted`]), so a `break;` in a copied switch doesn't cut the copy in two.
[`CDuplicatedCode::FindBoilerplate`] finds whether each statement is boilerplate once in each run of the check, as a
table's lines depend on the switch they are in.

A literal may be another of its kind, as Find Duplicates' option lets it.  But a copy with a place in a test must have
the same literals ([`CDuplicatedCode::KeepTestsLiterals`]): a test written again with other values is how tests are
written.  [`CDuplicatedCode::SetLiteralsFree`]`(false)` wants them the same everywhere.

A test itself isn't checked ([`CDuplicatedCode::IsTestFunction`]): a function in a test's file
([`CAnalysis::IsTestFile`]) whose own name, after its class's, starts with the word Test (`TestListAdd`,
`Test65C64Load`; not `Tester`), and the test program's `#!text main`.  A test is written out step by step, much as
the one before it is, and a `#!text main` starts and ends what its tests use as every test program's does, so their
bodies and statements are neither reported nor a copy of anything: a helper whose only copies are in tests has none.
What else a test's file has, its helpers and the classes it makes, is checked as other code is, and so is a
function named Test in a file that is no test's.  Measured 2026-12-24 over every solution, before this: 1,056 of the 1,142
findings in tests' files were in such functions, of 2,578 in all.

An overload isn't a copy of the function it overloads ([`CDuplicatedCode::DropOverloads`]).  Of a group of whole
bodies, those with one name and parameters that differ (their symbols' keys do) are left with the first of them:
`#!text CCodabase::Add(OIndex, const char*, ...)` and `#!text CCodabase::Add(OIndex, CChars*, ...)` each pass their
arguments on to a call that is overloaded too, so one body can't be written for both without a template.  A group
left with one place isn't reported; a function of another name with the overloads' body is still a copy of the
first, and two functions of one name with the same parameters (a static function of two files) are copies as any
are.  The index keeps no symbol for an operator, so two bodies of one name in one file are taken for overloads: a
file can't define one function twice.  It is done last, after the group has taken its bodies from the runs inside them
([`CDuplicatedCode::DropWholeRuns`], [`CDuplicatedCode::DropOverlapping`]), so two overloads' statements aren't
reported as a run in the group's place.  An overload that needn't be one, with a body of its own that is the
other's, isn't reported either.  Measured 2026-12-25: 80 of the
338 whole bodies reported were overloads.

A macro's use is one statement, as it is written.  [`CountCPPStatements`] with the unit's tokeniser counts a
statement a macro wrote ([`IsCPPMacroStatement`]: its last token is the macro's) as one, whatever the macro put in
it, a block a macro wrote likewise, and the statements of such a block as none; an empty statement, the `;` after
the use, is none ([`IsCPPEmptyStatement`]).  BaseLib's `#!text SafeKill(p);` was five statements (an
`#!text if`, the three in its block and the `;`), so two lines of it were a run of nine and four a run of nineteen.
A statement counted as none neither starts a run nor ends one ([`CDuplicatedCode::FindsBoilerplate`]).  Find
Duplicates still counts what a macro expands to.

A `//noinspection` comment above a macro's use applies to the statement the macro wrote
([`CCPPIndex::GatherSuppression`]): the comment's next token is a macro's token at the place the macro is used
([`CCPPIndex::GetMacroUse`]), and the range it covers runs from the macro's name to the last thing written in the
use.  Before, a macro's tokens were skipped, so the comment applied to the macro's first argument and the finding,
at the macro's name, stayed.

Measured 2026-12-07 (Release, hcp65index on HCP65IDE.sln):

- The index's bodies: 34,743 bodies, 2.9 million tokens, 304,368 statements, 63,060 texts: about 30 MB, about what
  its 1.3 million symbol locations take.  The whole analysis run takes 0.05 s.
- Findings in HCP65-IDE: 2,886 at first.  Keeping only the biggest of overlapping groups: 1,098.  Literals the same
  rather than of a kind: 241 (they had matched every test's asserts).  A sample read: 14 of 20 real, the rest runs
  of declarations.  Declarations that set nothing left out: 138, 17 of 20 real, the rest clean-up tails
  (`sz.Kill(); ...; return b;`).  Those left out too: 84, 20 of 20 real.
- In CommonLibraries (`-root`): 920, 19 of 20 real; the other a run of read-and-check pairs.  Many are functions
  written once per type (BaseLib's vectors), which a template would be.
- With literals of a kind and tests' the same: 169 in HCP65-IDE and 2,489 in CommonLibraries, 929 of those in tests
  (their literals the same), 676 in BaseLib (the vectors' functions, which differ by type), 247 in TestLib: 238 of
  them its word lists (`#!text Words.cpp`, a run of `#!text pasz->Add("...")` calls, each six a copy of the next), the
  rest its asserts, one for each type, whose shared body is now written once (`#!text FailedValues`).
- So it stays a Warning.  What it found includes a highlight switch written in both the IDE and CppCompilerLib, the
  refactorings' "Can't ..." status lines, and the statement counter this check's work had copied into CppCompilerLib
  (now shared).

## RepeatedValueSet

The same knowledge written again in other text, the kind of problem readers of this code found most often and no
other check caught.  [`CValueTests`] reads each body's tokens for the tests of one expression against values
(enumerators, macros, string and character literals):

- a case group: `case` labels together, unless one isn't a value or `default` is among them.  It counts when the
  statement it leads to returns or assigns `true` or `false` (a test, not a dispatch to different code);
- a chain: two or more compares of the same tokens with values, joined by `||` (`==`) or `&&` (`!=`), brackets
  allowed.  A compare that is an operand of the other operator (`c == '/' && d == '/'`) isn't in one.

An enumerator is known by its name (the last part of a qualified one), its enum the last defined before it in its
file; a name two enums have is neither's.  A macro is one the index has.

The check groups the tests of three or more values with the same set.  A group of two places, or three when they are
all in one file, is reported at each place.  A helper is a function whose body is the test (`return e == A || ...;`,
in brackets or not, or a switch with that case group and perhaps a `return` after it).  A helper other files can call
(a class's member, or one a header defines) is preferred; the others are told to call it, and another helper of the same
set is one to keep or remove.  Sets of characters are compared only within one folder (two libraries testing for
the same punctuation share no knowledge), but a helper other files can call is named to every folder's places: that
is how BaseLib's [`CTextNavigation::IsWhitespace`] is found written out across the IDE.

Measured 2026-12-07 (Release, hcp65index on HCP65IDE.sln): 79 findings in HCP65-IDE, 38 in CommonLibraries.  A sample
of 20 read: 14 real, 4 real but small, 2 matched wrongly (a `//` test, `c == '/' && d == '/'`, taken as a test of `c`;
the rule about the other operator came from them).  None was right as it was.  The most: `' ', '\t', '\n', '\r'`
written out about 30 times where [`CTextNavigation::IsWhitespace`] is; "a variable, field or parameter"
([`CPPSK_Variable`], [`CPPSK_Field`], [`CPPSK_Parameter`]) 7 times; a type checker's error path repeating the
operators [`CCPP65Types::Operation`] allows.  A Warning, promoted after the sample (18 of 20 read real).

Not done: near sets (one value more or less; none a prototype found and readers sampled was drift), tables (array
initialisers are outside bodies, which the index keeps only for functions), and helpers that skip a set in a loop
([`SkipIDEBlanksAndReturns`]) named where a loop does the same.

## EnumFactScatter

Fowler's Repeated Switches, the same knowledge in other text: an enum whose facts are written in four or more
functions outside its own files (those of its file's name), reported once at the enum with the first three
functions.  A function has a fact of the enum when it has two or more case groups of its values whose statements
return or assign an expression that calls nothing (a size, a name, another value: a switch of facts), or a chain
testing two or more of its values (a set of them).

The first measure counted any switch on the enum, or three of its values compared in one function: 29 enums in
CommonLibraries; a sample of 20 read 8 real, 5 small, 7 right as they were (dispatch: each value's own work, a
visitor, a parser's handling of each token, a result checked by callers).  Counting only switches of facts and chains
left 19; of the 12 sampled enums still reported, 6 are real (the FAT types' constants each in its own switch, the
dock side's geometry, the 65C64's register widths) and 5 small, and the one right as it is is [`ETristate`], a result.
The size of an enum doesn't separate them (enums of 4 values were both).  Review.

A result's type is left out: an enum more functions return than fields, locals, parameters, globals and aliases
declare together (the index's [`CPPUT_Function`] places against the others).  [`ETristate`] is returned 533 times
against 320; of the other enums listed, the most returned, [`EDockSide`], is 14 against 63.  Of the 19, it leaves out
[`ETristate`] alone, and 18 are left.

Not done: an enum's own files are only those of its file's name, so functions of it written elsewhere
(`DockPane.cpp` for [`EDockPaneState`]) count against it.

## HelperBypassed

Kawrykow and Robillard's idea: code that does what an existing function does, instead of calling it.  A helper is a
function whose body is `{ return expression; }`.  Its expression is a pattern: each parameter a hole any operand fills
(a name, perhaps qualified, a literal or a bracketed expression, with `*` or `&` before it and member accesses,
subscripts and calls after it), the same each time it is used; a member of its class (or a base's) matches alone only
in that class or one derived from it, or after an object (`p->m`, `o.m`) where the index has a reference to that
class's member.  That rule avoids the five wrong bindings a sample of a prototype's findings showed.  Its other tokens
match exactly.

A helper must have an operator, a parameter or a member (one with neither returns a constant: a macro's expansion,
[`ARRAY_ELEMENT_NOT_FOUND`], matched every use of the macro), and three or more parts that aren't parameters or
brackets, one of them a name that isn't a type, a member, or a string or character (a cast, `(size)(i - 1)`, names
nothing).  A chain of compares with three or more values is RepeatedValueSet's.  Each helper is searched for from
its rarest token's places, starting back as far as its holes before that token may reach.  A match must be a whole
expression where it is: what is before and after it binds less tightly than its loosest operator.  A match that is
the whole of another helper is that helper, not a bypass; helpers with the same pattern are duplicates, the one more
code can call kept (a class's member or one a header defines, then a .cpp's, then a static one).

A static helper another file writes out is reported as one to move, unless it is only parameters and literals
(`c >= '0' && c <= '9'`): the readers judged all seven such places right as they were.  A relational helper written
as a `for` or `while` condition is the loop's bound, not a call.

Only a helper the code can call as the projects are is suggested ([`CProjectLayers::CanUse`]): one of its own project,
or of a project its project #includes, through any others. BaseLib was told to call LogiCim's and Libc65's functions.
Where a helper can't be called, a duplicate of it that can is suggested instead; two helpers neither of which can call
the other are each their project's own, and both are kept. Without a workspace any helper may be called.

Measured 2026-12-07 (Release, hcp65index on HCP65IDE.sln): 1,198 findings in CommonLibraries and 896 in HCP65-IDE at
first, almost all returned constants and casts, and template classes' members taken for other names (a template
class is now found without its arguments); then 362 and 219.  A sample of 20 read: 8 real, 4 small (a member compared
with a constant in its own class), 8 right as they were (the seven static ASCII tests and a loop bound), none matched
wrongly.  With the two rules above: 283 and 130, the sample's 12 real kept.  The most: 71 places that test a space or
a tab where [`CTextNavigation::IsSpaceOrTab`] is.  Review.

Not done: helpers of more than a `return` (up to three statements were planned), and the call written out with its
arguments.

## Unused checks

UnusedLocal, UnusedParameter and UnusedPrivateMember read the index's places only. [`CAnalysis::GetUses`] says how a
symbol is used: read (any reference but a write or a documentation page's) or written.  A write whose value is used,
`if (i++ > 3)` or `while ((c = Next()) != 0)`, is a read too: the index flags it [`CPPIF_WRITE_READ`]
(CommonLibraries, 2026-12-07) and keeps its usage a write, which the refactorings rely on.  A reader found the first
version reporting such a counter.

- **UnusedLocal**: a local (a `@file:line:column:name` key) with no read.  Not one a macro declares, nor one whose
  writes do something though nothing reads it (below).
- **UnusedParameter**: a parameter whose container is a function (a parameter of a declaration that isn't a definition
  has its class or none) and that has no reference.  Not when something else sets the signature: a virtual function or
  an override ([`CCPPIndex::FindOverrides`]); a function whose address is taken (a reference that isn't a call);
  `main`; an overload with as many parameters (`CObjectsGuard(const void*)` beside `CObjectsGuard(const CObjects*)`:
  the type picks it); a member whose name and parameters another class has and whose same parameter, by position, that
  class's definition uses (a template's or a macro's contract, `Load(CFileReader*)`); a function type's parameter,
  `void (M::*)(int x, int y)` (the index has it in no function).  The shared-signature rule is narrowed to "and uses
  it": a parameter no class with the signature uses is reported in each.  It changed no count (12 and 116): every
  shared signature it hid has a class that uses the parameter, so [`CClasses::Init`] is still hidden, as seven other
  `Init(CObjects*)` use theirs.
- **UnusedPrivateMember**: a member the index flags [`CPPIF_PRIVATE`] where its class declares it (CommonLibraries,
  2026-12-07; [`CCPPAccess::DeclaredAccess`], a friend isn't a member): a function nothing calls but its own body,
  a field (or static member) nothing reads.  Not a constructor, destructor or operator (made private to forbid
  them), nor a virtual function or an override.  Only the class and its friends can use it, and they are in the
  solution, so it is a Warning.

A documentation page's reference isn't a use, but Safe Delete refuses on it.  So the unused checks' findings (the
function checks, UnusedPrivateMember, UnusedField and UnusedEnumerator) end with [`CAnalysis::AppendPages`]: "It is
named only in front-end.md:124 and 1 more place: change the page with it."  (In a run over CppCompilerLib,
[`InvalidCPPNameCharacter`] and [`IRI_Memcpy`] were reported unused and Safe Delete refused both, rightly for the
second, which a page says is kept on purpose).

A unit that didn't parse has no places in the index, so what it uses looks unused.  The checks that report a
symbol unused (UnusedFunction and UnusedLibraryFunction, UnusedPrivateMember, UnusedParameter, UnusedField,
UnusedEnumerator and UnusedResult) ask [`CAnalysis::IsNamedUnseen`] last, of what they would report: it is true
when such a unit's text has the symbol's name ([`CAnalysis::FindUnparsedNames`], read once;
[`CAnalysis::IsUnseenName`] takes a function's name from its key), the check leaves the symbol out, and the
summary's count ([`CAnalysis::NumLeftOut`]) says how many were.

Code the configuration leaves out is the same gap.  [`CCPPPreprocessor::AddNumberDefine`] has 13 calls, all in a file
that is `#ifdef _WIN32` from its first line.  A run over CppCompilerLib read a GCC configuration and reported it
unused; Safe Delete, in an MSVC configuration, refused.

The index doesn't keep which lines were left out, so [`CAnalysis::FindConditionalNames`] reads the projects' files
(without a workspace, the index's files under the root).  It takes each name in the code of a line inside an `#if`
that isn't an include guard, where the index has no place for it ([`CCPPIndex::FindSymbolAt`]).  Compiled
conditional code has places, so what is left is nearly all left-out code.

[`CAnalysis::IsNamedUnseen`] asks it second, and counts what it leaves out apart
([`CAnalysis::NumLeftOutConditional`]).  It costs a read of every project file, once a run, and only when a check
has something to report.  A parameter is left out only when the unit has its function's name too.
`hcp65index -analyse` prints each solution's configuration after the summary
([`CWorkspaceIndex::GetSolutionConfiguration`]), as the answer depends on it.  A run over solutions for the PC and for
the 65s takes the PC's configuration with `-hostconfig` ([`CWorkspaceIndex::SetHostConfiguration`]): `-config` would
take the 65s' solutions out of theirs, as most have an MSVC configuration too.

Before 2026-12-12 only the field and enumerator checks did this, without a count.  [`CCPPTokeniser::Floating`],
defined and called in `CppTokeniser.cpp`, was reported unused while that unit didn't parse, and Safe Delete took
its declaration out, leaving the definition and a build that failed.  UnusedLocal and UnusedStaticFunction don't
ask: what they report is in one unit, and a unit that didn't parse has nothing reported.

Measured 2026-12-07 (Release, hcp65index on HCP65IDE.sln): at first 6 locals, 11 parameters and no private members
in HCP65-IDE, and 73, 123 and 11 in CommonLibraries.  A sample of 20 locals and parameters read:

- 12 real;
- 2 small (a debug overload's parameter, an empty uncalled function's);
- 5 right as they were (three guards and holders, an overload's type, a `Load` contract);
- 1 wrong (the counter read in a test).

The rules above remove those 6.  All 11 private members read were real: a stub class whose functions nothing calls,
five fields only ever assigned, an uncalled function.  After the rules: 5, 11 and 0 in HCP65-IDE; 56, 100 and 11 in
CommonLibraries.

UnusedPrivateMember and UnusedLocal are Warnings; UnusedParameter is Review.  A reader found one of the parameters to
be a bug rather than a leftover: [`CTypeParser::Parse`] took `cOpen`, `cSplit` and `cClose` and passed none of them on
to the vector parsers.  It has passed them on since CommonLibraries commit 5fd35f1b7 (2026-12-07).

### Writes that do something

A write to some variables does something though nothing reads the variable.  UnusedLocal, UnusedField and
UnusedPrivateMember leave them out ([`CVariableTypes::FindReports`]), and Remove field and Remove variable refuse
them:

- One of a class with a destructor, its own or a base's: a guard (`CUnknownsGuard cGuard(&mcLock)`) or a holder
  (`Ptr<CWindow> pHeld = this`) does its work as it is made, assigned and destroyed.
- A reference that is written: what is written is the variable it is bound to.  One never named again is judged,
  unless its class has a destructor (`const CGuard& cGuard = CGuard();` keeps the guard to the scope's end).  A field
  bound in a constructor's initialiser list counts as written.
- A volatile one: the write is a device's register's.  In `volatile int* pi` it is what `pi` points at that is
  volatile, so `pi` itself is judged.
- A union's field: another field of the union reads what is written.

A member that is a [`Ptr`] is reported all the same, with no fix ([`EVariableReport::VR_NoFix`]).  It is dead unless it
is there to keep its object alive, and only a person can say which.  A local [`Ptr`] nothing reads is nearly always
there for that, so is left out.

Nearly every [`Ptr`] member is named in its class's `Class()`, which tells the object system where it is.  That isn't a
use: one named nowhere else is reported ([`CVariableTypes::GetUses`]).  Another field's entry there is one, as it has
the field saved with its object.

The index keeps a destructor's name as its class's.  So a class has one if it has two definitions, or a declaration
after its definition begins, in its file (a destructor whose definition isn't in the solution); its base classes are
asked too, as [`Ptr`]'s destructor is [`CPointer`]'s ([`CVariableTypes::HasDestructor`]).

A variable's class is the one named as a local's or a field's type on its
declaration's line, nearest before its name; a template's argument isn't it.  The rest is read from the
declaration's line ([`CVariableTypes::ReadDeclarator`]) and from the braces around it
([`CVariableTypes::IsInUnion`]).

## UnusedFunction

A program's function nothing in the solution calls is dead; a library's may be another solution's to call, so is
UnusedLibraryFunction's, said as "nothing in this solution calls it".  A program's files are the C and C++ items of
the projects that aren't static libraries ([`CWorkspaceIndex::GetProgramFiles`], as
[`CBuildWorkspaceSolution::IsApplication`] tells them apart); the IDE and `hcp65index` give them to the run
([`CAnalysis::AddProgramFile`]).  A function is judged at its first declaration, else its definition.  A static or
private one is UnusedStaticFunction's or UnusedPrivateMember's; a virtual function or an override; a constructor,
destructor or operator ([`CAnalysis::IsSpecialMember`]); an `extern "C"` one (assembly may call it); one a macro
writes; and `main` aren't judged.

The index misses calls: through a [`Ptr`] (`pTick->SetSnapshot(...)`), through a getter's result
(`GetGitStatus()->QueueChange(...)`), and those a macro or an `#include` in a body writes.  The first run listed 36
in HCP65-IDE's program, most of them called that way.  So a function whose name another function's body has (its
tokens after preprocessing, [`CAnalysis::FindNamesInBodies`]) is taken as used.  That hides a real one whose name
another function shares, a smaller cost than calling a used function dead.  UnusedStaticFunction uses
the same names, from its own file's bodies only (a static function's name in another file is another function):
it had listed 8 test helpers reached through macros and an `#include` inside a function.

Measured 2026-12-07 (Release): HCP65-IDE (HCP65IDE.sln) 5 and 2, 6 of the 7 real (the seventh is called only under
`#else` of `LINUX_GNU`); CommonLibraries with its 16 native test solutions indexed together, 26 and 798.  A sample of
20 there: of 10 programs' functions, 5 real (one a test that never runs: TestBaseLib calls `TestArrayVoidPtrGet`
where `TestArrayVoidPtr` was meant), 3 kept on purpose (a unit the test compiles as data, a disabled test, a handler
of a family the others are bound from), 1 called under `#ifndef _DEBUG`, 1 whose address a macro's global
initialiser takes (the index doesn't see it); of 10 libraries' functions, 3 real and 7 of families whose other
members are used (the vectors' `Vec2`, `Vec3` and `Vec4` functions, `PutKeyShort` beside `PutKeyInt`, the
trigonometry).  None of the ten had a caller in HCP65, HCP65-IDE, LogiCim or HCP65-Sculpt either.  Both checks are
Review.

A family is reported once: UnusedLibraryFunction's functions of one scope whose names are the same without their type
words (`Int`, `Short`, `Long`, `Float`, `Double`, `Vec`, `Size` and the like) and digits are one finding at the first
of them, naming each; a family with one unused function is reported as itself.  The family is the name's alone, not
the parameters', so overloads are one too.  A later run than the one above found 826 in CommonLibraries (where that
one found 798); by family they became 603, 42 of them families (the vectors' [`Float64Vec2Lerp`] to
[`Float64Vec4Lerp`], [`CIndexAccess`]'s [`CIndexAccess::PutKeyShort`] and [`CIndexAccess::PutKeyLong`]).  A free
family can span files: [`Float32Vec4Dot`] and [`Int64Vec2Dot`] are one.

Not done: names in global initialisers, and a second configuration's calls.

## DeadCluster

Chen's dead code by reachability: a program's function that only dead functions call.  The function nothing calls is
UnusedFunction's (or UnusedStaticFunction's, UnusedPrivateMember's); DeadCluster reports the helpers it keeps alive,
and two or more functions that call only each other, which the unused checks can't see. Its candidates are
UnusedFunction's, in a program's files, with static and private ones too.  Every other function counts as run: a
library's (another solution may call it), and the virtuals, overrides, special members, `extern "C"` ones and `main`
UnusedFunction leaves out.  A candidate a run function calls, or one referred to outside any function, is run; so is
each candidate a run one calls, until nothing changes.  A candidate left with a caller is reported at its first
declaration, with its first caller.  The names in other bodies count as calls, as in UnusedFunction: from one body, a
call of that body's function; from several, it is run.

Measured 2026-12-07 (Release): none in HCP65-IDE; 4 in CommonLibraries' 17 native test solutions indexed together,
all dead: `TestArrayVoidPtrFind` (the test TestBaseLib never runs), the helpers of two Java parser tests commented out
in their suite, and of a string test its suite doesn't call.  Review, as UnusedFunction is, since what is dead
includes tests turned off on purpose.

## ForwardingFunction

Speculative generality: a body that only passes its parameters on, `{ return Other(a, b); }` (each parameter once, in
any order, or none), whose function only one call calls: a layer that adds nothing, to inline.  Read from the bodies
([`CCPPIndexBodies`]): a local in a body that declares nothing is a parameter.  The function is the body's by its name
([`CAnalysis::FindBodyFunctions`]), so an overload isn't judged.

The first run listed 31 in HCP65-IDE, 30 of them callbacks: a command's handler (`GenerateDefinitionCommand` calling
`GenerateDefinition`), a button's, a queued call's, whose one reference takes its address.  A callback's signature is
the one its caller wants, so the one reference must be a call ([`CPPUT_Call`]).  The thirty-first was a public member
passing on to a protected one, the class's interface: a member is judged only when a member of its own class calls
it.  In CommonLibraries 8 of 11 were a configuration's shims: [`memcpy32`] calling [`memcpy`] everywhere but the W65C816,
`SpinPause`, the Linux `FreeSlab`.  The index is made under one configuration, so a body inside an `#if` (not an
include guard), or with one in it, isn't judged ([`CAnalysis::IsConditional`], reading the file's lines).

Measured 2026-12-07 (Release): none in HCP65-IDE; 3 in CommonLibraries' 17 native test solutions, 1 real
([`CW65CCore::IsOverflowSet`], another name for `IsOverflowFlag`), a library's function giving [`LoadRAW`] its family's
argument order, and a test that returns through two calls on purpose.  Review.

## Speculative generality checks

Generality nothing uses.  Each was measured on HCP65-IDE (HCP65IDE.sln) and CommonLibraries' 17 native test solutions
indexed together (Release, 2026-12-07), samples of 20 read, the rules below made from what the readers found, and
measured again.  All five are Review.

ConstantParameter: a parameter every call passes the same constant (a literal, `true`, [`NULL`], an enumerator, with
or without its enum's name), or that every call leaves to its default.  The calls are read from the bodies
([`CCPPIndexBodies`]).  So only a function whose name no other symbol has is judged, as a call written with the name
is then its call.  Every reference must be a call the bodies have.

The first run listed 282; samples read 3 and then 3 real of 20.  The rules:

- a library's public function isn't judged, only a program's or a static or private one.  HCP65-IDE and HCP65 call
  CommonLibraries' functions with other values: all 5 in the first sample were wrong;
- it needs three calls at least;
- not when a function of the same file has a parameter of the name that varies (the instruction encoders' `eStack`
  and `bSigned`, a family), nor when its partner varies (`iLow` and `iHigh`, `Expected` and `Actual`);
- not when the function's files or its calls' have an `#if` ([`CAnalysis::HasConditional`]).  A call may be compiled
  out: a static function's one varying call was;
- not a test's helper ([`CAnalysis::IsTestFile`]): tests are parameterised on purpose.

Left: 7 in HCP65-IDE, 1 in CommonLibraries.  Of those read, `AppendSignature`'s `bQualified`, `AppendBlockLines`'
indent and `SceneViewPhrases`' separator are real.  [`FindIDEVisualColumn`]'s tab width is [`IDE_TAB_WIDTH`] at some
calls and `4` at others: the macro is expanded before the check sees it.

ConstantResult: a function that does some work and returns success on every path (`true` or [`TRITRUE`]), so its
callers' tests of it are dead.  The first run listed 170; of 20 read, 2 real.  The rules: not a callback (its
address is taken: its type is its table's); not one a body returns, `return Fail(...)` (an error helper: its constant
is its caller's result); only success (every function that always returned `false` or [`TRIERROR`] was an error's
reporter, `Warning`, `FailFlush`, `ReportErrorAt`; a constant count is a fact).  Left: 4 and 13; of the 20 read
before the last rule, the 7 real ones (`CreateGoTo` and `CreateFind`, tested by some callers; `ReadNames` under
[`ReturnOnFalse`]; `DefineMemberTemplate`, tested by four) are all kept.

SingleImplementation: an abstract class (a virtual function of it declared and never defined, which the index takes
as pure) that one class derives from, and nothing from that.  Of 20 read, 2 real and 7 wrong: the one derived class
indexed was a test's, the real implementations in HCP65-IDE, HCP65 and LogiCim, which weren't indexed.  The rules:
not when the derived class is a test's, nor a pure interface (no base, no field, every member pure: a callback's type,
a library calling back into another, as [`CVulkanTarget`] and [`CIRInterpreterHost`]).  Left: none in HCP65-IDE, 6 in
CommonLibraries, the three `Config` classes real, [`CHashFile`] and [`CSoundModifier`] frameworks' bases.

NeverOverriddenVirtual: a virtual function (not a destructor) that overrides nothing and nothing overrides.  Of 20
read, 7 real ([`CPPToken::IsFile`], always false; [`CRefered::ReferenceAdded`]), 10 wrong: [`CDebugTarget`]'s, which
HCP65's debug target overrides.  A library's virtual may be another repository's to override, and no rule the index
supports tells those apart.  Tests' are left out.  Left: 1 and 51.

A library's virtuals and abstract classes stay in both checks, in Review, judged against the open solution: their
findings say so ("a library's virtual, but in this solution ...", "a library's abstract class and in this solution
only ..."), as UnusedLibraryFunction's do.  A library's users can never all be known, as some aren't in a repository
or on this computer, so indexing every repository together wouldn't settle it either.

TemplateOneInstantiation: a class template of a program's files only written with one set of arguments, read from
each reference's line.  A reference in another template is left out (its arguments may be that template's
parameters): the two found in CommonLibraries' tests were.  None left in either.

## RedundantDeclaration

clang-tidy's readability-redundant-declaration: a function declared in two files or more, a prototype to keep in step
in each.  clang-tidy looks in one translation unit; across them each `.cpp` needs its own declaration, so the fix is
one declaration in a header the others include (or the header's kept, where one has it). Reported once per function,
at its first declaration, naming the next file and how many more.  Two declarations in one file aren't reported: all
14 found were a function and a template the index gives one key (`Get(OIndex)` and `template<class M> Get(OIndex)`).
Measured 2026-12-07 (Release): none in HCP65-IDE; 35 in CommonLibraries, 34 of them tests' helpers each test file
declares for itself (`StartCapturingLog` in 6 files), and the Linux sockets' [`SocketHandle`].

Shared test helpers have a header, so the findings were work: the helpers of TestGerberLib, TestSupportLib,
TestStandardLib, TestWindowLib and TestCppCompilerLib went into headers beside their definitions (`TestMenu.h`,
`TestObjectFreeOrdering.h`, `TestCPPW65C816.h` and the rest), and [`SocketHandle`] into [`BaseLib/Socket_Linux.h`].
Four were wrong: each of TestBaseLib, TestThreadLib and TestStandardLib has its own `TestMutex.cpp` (and
`TestSafeArrayBlock`, `TestSafeLinkedListBlock`, `TestIndexTreeMemory`), each declared by its own main, and the index,
given all the solutions, gives them one key.  A function defined in two files is such a pair, not one function
declared twice, and is left out ([`CRedundantDeclaration::IsDefinedTwice`]).  None left in either.

## UnreachableCode

Liu's dead code: a statement after a `return`, `break`, `continue`, `goto` or `throw` in the same block
([`SCPPIndexStatement`]'s block), reported at that statement.  Not one a `case`, `default` or label starts, nor an
empty one.  The one found, in [`CMSVCBuild`], followed a `return` inside `#ifndef _WIN32`: under Windows the rest
runs.  So a jump inside an `#if` isn't judged ([`CAnalysis::IsConditional`]).  Measured 2026-12-07 (Release): none in
either repository after that.  Review until it has found some.

## NameVariantPair

Ebrahimi's old code kept beside its replacement: a function nothing calls, its signature its own
([`CAnalysis::IsOwnSignature`]), whose name in the same scope is a used function's with a marker taken off, put on or
changed for another: `Old`, `#!text New`, `Orig`, `Original`, `Backup`, `Legacy`, `V1` or `V2`, at the name's end or
its start (`ParseOld` beside `Parse`, `DrawV2` beside `DrawV1`).  A function is used if a call reads it or a body
other than its own has its name, as UnusedFunction judges.  The first run had digits, `Prev` and `Copy` as markers:
its 4 in CommonLibraries were [`Min`] beside `Min3`, `GetInt2` and `GetInt3` beside `GetInt`, and `ClearPrev` beside
`Clear`, none of them a replaced version, so those markers were taken out.  Measured 2026-12-07 (Release): none in
either repository.  Review until it has found some.

## DeadOption

An option nothing changes (a review of this code found a breakpoint's `bEnabled` never set false): a `bool` or enum
field that is read, but that every write and its default initialiser set to the same constant, reported at its
declaration.  The index says which references write ([`CPPUT_Write`]); what each writes is read from its line
([`CSourceLines`]): `= value` to the `;`, `,` or `)`, or an initialiser list's `(value)`.  A value that isn't `true`,
`false`, a number or an enumerator (its scope taken off) leaves the field out.  The first run found 16 in HCP65-IDE
and 46 in CommonLibraries, and each rule after it came from reading them:

- A struct's flag set to `true` in one place was most of them: the struct is zeroed (`#!text memset`, `= {}`) and the flag
  set when something is so.  So one write must start the field: its default initialiser, a constructor, or a member
  whose name starts `Init`, `Clear`, `Reset` or `Zero`.  A class that zeroes itself (`memset(this, ...)`) is left out,
  as its fields' starting value is that 0.
- `&CBuildPlain::mbSize` in a table of options is written through: a reference with `&` before it, past `.`, `->`
  and `::`, leaves the field out, as does one in a macro's arguments (`U_Enum(meAddressU)` takes its address).
- [`CCTInt`]'s `mbDecimal` is written in `CppTokeniser.cpp`, a unit that didn't parse, so its writes aren't in the
  index: a field whose name a unit that didn't parse has is left out (the unit parses since 2026-12-12).

Measured 2026-12-07 (Release): none in HCP65-IDE; 6 in CommonLibraries, all options nothing changes:
[`CMD5HashFile`]'s two reset flags, `CGerberParser`'s `mbSkipWhitespace`, [`SBC7Settings`]'s least squares and
partition filter, and [`CWinInput`]'s `mbNotInitialised`.  Review: a tuning switch kept for experiments is one too.

## UnusedField

The unused checks widened, for 7 of the problems reviews of this code found: a public or protected field nothing
reads, written or not (a private one is UnusedPrivateMember's).  A library's field may be read by a program the
solution doesn't have, so as with UnusedLibraryFunction its finding says "in this solution" and stays in Review.  The
first run found 191; reading them gave the rules that leave out:

- a class whose code isn't all in the solution: a member function declared and not defined (not a virtual, which may
  be pure).  X11Lib's headers are included by solutions that don't compile its `.cpp` files: 34 of the first run's.
- a static member: a template names it through its parameter (`M::NotFound`).
- a layout's fields: a struct with a field whose name has pad, reserved, unused or spare in it, a file with
  `#pragma pack`, and a hash map's or set's key (hashed and compared whole, [`SCPPHeaderPlace`]).
- a test's, one a macro declares, and one whose name a unit that didn't parse has
  ([`CAnalysis::IsNamedUnseen`]).

Of 20 read after the first rules, 14 were real and 2 small (a magic number never checked); of the 4 wrong, two gave
the last two rules, one is read only in HCP65-IDE (right "in this solution"), and one,
[`CFatInfoSectorCache::muiCaches`], is held in place by the W65C816 assembly's offsets.  Measured 2026-12-07
(Release): 8 in HCP65-IDE, 91 in CommonLibraries.

## UnusedEnumerator

The unused checks widened: the enumerators nothing names.  An enum's are one finding, at the first, naming them and
counting the enum's (as UnusedLibraryFunction reports a family once); a library's says "in this solution".  An
enumerator's enum is found from its key (`EMode::M_Fast`): its declaration's container isn't the enum. The finding
ends with the arrays a bound of the enum sizes ([`CUnusedEnumerator::AppendSizedArrays`]: the bound's reference
written `Name[Bound]` with `=` or `{` after it, read from the file's line), as an enumerator's row there must go with
it; Safe Delete takes it (it didn't when `CPPCC_ReportedAgain` was deleted: `gaszCPPCompileCounts` kept its row, and
the build failed with "too many initializers").  Left out:

- an enum something casts a value to ([`CPPUT_TypeInExpression`]): its values come as numbers, from a file, a
  protocol or a table ([`EThemeColour`]'s colours, [`ESoundSpeaker`]'s channels).
- its enum's first enumerator, the value a zeroed object has; a bound, whose name after its prefix starts Num, Max,
  Count, First, Last or End.
- a test's, one a macro declares, and one whose name a unit that didn't parse has.

The first run, one finding an enumerator, found 154; grouped, and with the cast rule working, 22.  Of those read, the
vocabularies a reader doesn't use yet are most (17 of [`EWavefrontMTLPrefix`]'s 18, 13 of the W65C816's mnemonics),
[`DME_Cleared`] is used only by HCP65 (right "in this solution"), and [`IRI_Memcpy`] is kept on purpose, as its comment
says.  Measured 2026-12-07 (Release): none in HCP65-IDE, 22 in CommonLibraries.

## UnusedResult

The unused checks widened: a function that returns a value no call reads.  A call's result is discarded when its
statement ([`SCPPIndexStatement`]) is only the call: names joined by `.`, `->` or `::`, then `Name(...)` and `;`.
Calls are judged by name, as the bodies keep names, not symbols: a name any call reads, of any class, leaves every
function of that name out.  The return type is read from the declaration's line.  Left out:

- a function returning void, or a pointer or reference to its own class or to a parameter's type (the destination it
  was given, for chained calls: BaseLib's vectors' [`Float32Vec3Cross`], which took the first run from 276 to 205).
- a function returning a pointer in a family whose results are read: a class's functions whose names start with the
  same word, as a builder's `Add...` return what they made for the callers that want it (`CGerberCommands`).  Only a
  pointer's: the rule first took bools and counts too, and with them real findings ([`CIDELightTyper::FindMembers`]).
- one whose address is taken: what it is given to may read the result (a command's handler).
- one whose signature isn't its own ([`CAnalysis::IsOwnSignature`]), and a test's.

Of 20 read before the last two rules, none was wrong: 7 real (a count the callers read from the array instead, an
"anything changed" no one asks), 2 errors ignored (the fix is to check them, as the message offers), 11 small (a UI
action's bool, and 7 the builder families).  Measured 2026-12-07 (Release): 51 in HCP65-IDE, 113 in CommonLibraries.

## FieldNeverWrittenAfterInit

Cotroneo's ImmutableField: a field that is read but only ever set where its object starts (its default initialiser, a
constructor or an `Init`, `Clear`, `Reset` or `Zero` member), always to the same constant: a constant kept in every
object.  Java's and IntelliJ's form, a field that could be `final`, doesn't fit the house's `Init` and `Kill`: a field
set from `Init`'s parameters can't be `const` here, and most fields are set so.  So only the constant is reported, and
the fix is `static const` or a `#define`.  It is DeadOption's reading of writes with two changes
([`CDeadOption::IsOptionType`], [`CDeadOption::IsOnlyInInit`]): any type but `bool` and the enums (those are
DeadOption's), and every write where the object starts, none after.  Measured 2026-12-07 (Release): none in HCP65-IDE;
2 in CommonLibraries, both real: [`CNativeSoundMixer`]'s dropped frames, which nothing counts, so `NumDroppedFrames`
is always 0, and [`CPPBlockSet`]'s `miColumn`, always 0.

## LongParameterList

Fowler's Long Parameter List: a function of eight parameters or more ([`LONG_PARAMETER_LIST_MINIMUM`]), counted
from its key, reported at its first declaration (or its definition if it has none).  The message counts its bools
when there are two or more.  The rules, from reading a sample of a prototype's findings:

- a virtual family is reported once, at its base ([`CLongParameterList::IsOverride`]).  A member is left out when
  another member of its family has a class among whose derived classes is the member's class;
- a function whose parameters are all of one type, each name ending in a digit, is one value written out (a
  matrix's `f11` to `f33`, a determinant's `a1` to `c3`), and is left out.

The ranking planned with them isn't built: Init functions that only copy their parameters lower; two or more bools or
out parameters, or ten or more, higher.  Findings have no rank, so the message names the bools instead.

Measured 2026-12-07 (Release): 23 in HCP65-IDE, 136 in CommonLibraries (35 in tests).  Of 20 read, none was wrong:

- 11 real: parameters a struct already holds ([`SIRInstruction`] and [`STextParserConfig`]); the float printer's
  format constants in three functions; three bools steering one function;
- 6 small;
- 3 right as they are: an `Init` taking one value per field, a table row's helper, an inline kernel.

That is 85%, 55% strict.  Review.

## HiddenArgumentMember

Fowler's Temporary Field, as a hidden argument.  Within one block of a body, it finds a member that is either:

- saved to a local, set, and put back after a call ([`CHiddenArgumentMember::IsSaved`],
  [`CHiddenArgumentMember::IsRestored`]);
- or set to `true`, 1 or 0, and reset to the opposite after a call, with no other write between
  ([`CHiddenArgumentMember::IsSet`]).

Only the body's own class's members count ([`CHiddenArgumentMember::FindField`]): another object's member, set round
a call, is a test's setup.  Left out:

- a member every read of which is in an `if`'s condition: a guard against re-entrancy or an update's events
  ([`CHiddenArgumentMember::IsGuard`]; a mention in `Class()` isn't a read);
- one no other function reads (it is dead), or more than [`HIDDEN_ARGUMENT_MOST_READERS`] do (it is the class's
  state, [`CHiddenArgumentMember::IsFewReaders`]);
- one set so in [`HIDDEN_ARGUMENT_CONTEXT_FUNCTIONS`] functions of its class or more (a parser's scope, its context);
- a function setting [`HIDDEN_ARGUMENT_SNAPSHOT_MEMBERS`] members or more so (a snapshot round a nested parse).

There is one finding per function, at its first member's statement.  [`CHiddenArgumentMember::Report`] makes them
after every body is read, as the context rule counts across them.

Measured 2026-12-07 (Release): before the last four rules, 37 in HCP65-IDE and 82 in CommonLibraries, and of 20 read
none was real; after, 4 and 9.  Of those 13, 46% were real:

- 6 real, with one or two readers a call or two down: the parser's `mbMemberName` and `mbLambdaDeclarator`,
  [`CVcxProject`]'s reading file and folder, DuplicatedCode's `mbLiteralsFree`;
- 7 right as they are: a visitor's context, whose callbacks' signature is fixed; a modal flag another class reads
  through a getter; a value reset round a nested call.

Review.

## DataClump

A data clump: the same parameters passed together to several functions.  The check reads the parameters of every
function's definition, as "type name".  Each three of a function's parameters ([`CDataClump::AddFunction`]) gathers
the functions passed it, by identity ([`CDataClump::GetIdentity`]).  A virtual's identity is its name, so its
overrides count once; another's is its scope and name, so its overloads do.  Each slot keeps the function that has the
three, not its identity's first overload.

Threes passed to [`DATA_CLUMP_MINIMUM_FUNCTIONS`] functions or more join into a clump when they are passed to the same
functions ([`CDataClump::FindClumps`]).  Clumps are reported largest first, each only if three of its functions are
in none reported already.  So a function's parameters make one finding, not one for each three of them.  Left out:

- a buffer's plumbing: a name whose stem ends in Size, Length, Len, Count, Stride, Data, Address, Buffer or Bytes
  ([`CDataClump::IsPlumbing`]);
- an output: a pointer or reference not to const, whose name's stem starts Dest, Out, Status or Result
  ([`CDataClump::IsOutput`]);
- three of one type named as a value's components, or by one letter and a number (r, g, b; psA, psB, psC; x1, y2:
  [`CDataClump::IsComponents`]);
- a test's function (its name starts `Test` or `Assert`);
- a clump whose functions all have one name, or whose names begin with one word of four letters or more
  ([`CDataClump::IsOneName`]: each class's `Init` in a family, [`LoadBMP`] and [`LoadPNG`]);
- fewer than [`DATA_CLUMP_HELPERS_PARAMETERS`] parameters between fewer than [`DATA_CLUMP_HELPERS_FUNCTIONS`]
  functions, all of one class or one file ([`CDataClump::IsHelpers`]: a context handed down its own helpers).

Measured 2026-12-07 (Release): first 103 in HCP65-IDE and 497 in CommonLibraries.  With the rules a prototype's sample
gave and the first three above, 46 and 188.  A sample of 20 of those was 5 real, 2 small, 12 right as they are and 1
wrong (35%).  With the helpers and tests rules, 28 and 138: they leave out 8 of those 12 and keep the 5 real ones.
They include [`SIDELocation`]'s file, line and column passed to 9 of [`CIDECodeModel`]'s queries, the float printer's
12 format parameters, and the undo log's step key.  Review.

## StringDispatch

A table written as code.  An if-else chain is one statement of its block, so each statement starting `if` is read rung
by rung ([`CStringDispatch::InspectStatement`]).  A rung's condition compares a subject with one string literal
([`CStringDispatch::MatchCompare`]: `StringCompare(s, "x") == 0`, `!strcmp(s, "x")`, the literal first,
`s.Equals("x")`).  Its branch, braced or not, is one statement, `return constant;` or `target = constant;`
([`CStringDispatch::MatchConstantStatement`]).  A constant is a literal, a negative number or a name not a local's
([`CStringDispatch::IsConstant`]).

Every rung, and the last `else` if there is one, must have the same subject and target.  A chain of
[`STRING_DISPATCH_MINIMUM_RUNGS`] rungs or more is reported, at the first `if`.  The rules, from reading a sample
of a prototype's findings:

- separate ifs aren't joined;
- a rung whose branch does more or sets another target, or that compares another subject, makes the whole chain
  not a ladder, and it isn't reported;
- a subject naming an argument (`szArg`, `argv[i]`: its text has `arg` in it, in any case) is a command line's, and
  is left out.

Measured 2026-12-07 (Release): 1 in HCP65-IDE, 2 in CommonLibraries, all real ([`CVcxItem::TypeOf`]'s item kinds,
the character encodings' names, the Gerber layer functions).  The prototype's other ladders set different targets
in different branches.  Review.

## NearDuplicate

A function's body copied and then changed, so not the same token for token (DuplicatedCode's). [`CNearDuplicates`]
reads the index's bodies ([`CCPPIndexBodies`]) of [`NEAR_DUPLICATES_MINIMUM_TOKENS`] tokens and
[`NEAR_DUPLICATES_MINIMUM_STATEMENTS`] statements or more (DuplicatedCode's minimums), and no more than
[`NEAR_DUPLICATES_MOST_TOKENS`], leaving out tests' ([`CNearDuplicates::IsCandidate`]): tests are written alike, a
case each.

1. Candidates, as SourcererCC finds them: each body's names (its identifiers and keywords, not its locals or
   literals) are a bag, and two bodies are compared when they share [`NEAR_DUPLICATES_PERCENT`] of the larger's.
   Each body's rarest names are its prefix, n - 0.7n + 1 of them, and only bodies sharing a name of their prefixes
   can share that much ([`CNearDuplicates::FindCandidates`]), so not every pair is compared.
2. A candidate is near when the two bodies' tokens in order share 70% of the larger's (their longest common
   subsequence, NiCad's measure), a local matching any local and a literal any of its kind
   ([`CNearDuplicates::Compare`]).  Two that share all of them are DuplicatedCode's.
3. The pair's tokens aligned, each gap where one has a single name and the other another is a swap, and the tokens of
   every other gap are other differences ([`CNearDuplicates::CountDifferences`]).  A pair whose swaps, times
   [`NEAR_DUPLICATES_SWAP_WEIGHT`], are as many as its other differences or more is a family's
   ([`SNearPair::IsFamily`]): the same shape calling another function or naming another field, merged only through a
   function pointer.
4. [`CNearDuplicate`] reports each body of a near pair at its definition, naming the body most like it and how many
   more there are.  A body in a family's pair isn't reported: its other pairs are the family's shape again.  Nor is a
   pair alike only in shape ([`CNearDuplicates::IsShapeOnly`]; about a dozen of the HCP65 emulator's 24 pairs were
   such): two bodies that each call nothing and are, besides their declarations, one switch, or ifs and a last
   return, sharing no constant (a literal, or a name written as another's: a capital or `_` first; a macro's constant
   is its number in a body); or two in different folders, under [`NEAR_DUPLICATES_APART_PERCENT`] (90%) the same,
   that share no name but their locals (a capital or `_` first, or a field's `m` name). A binary search written twice
   names nothing either, but is in one folder or more alike.

[`CNearDuplicates::Align`] gives the alignment of a pair's own tokens (locals by name), for CloneInconsistency.

Measured 2026-12-08 (Release, hcp65index on HCP65IDE.sln and CommonLibraries' test solutions, which hold some of
HCP65-IDE's and HCP65's libraries too): 375 and 5,066 at first, 3,254 of those in tests.  Tests left out: 236 and
1,982.  Two samples of 20 were read, each finding judged TP (a merge worth making), weak (real but small), idiom
(right as it is) or tool (wrong): 4, 8, 8, 0 in HCP65-IDE and 4, 11, 5, 0 in CommonLibraries.

The readers agreed what separates them.  Where what differs is only which function is called or which field is set
(the Codabase's session wrappers, Kill's and Class()'s lists, the script steps, the scene writer's chunks), a merge
needs a callback and isn't worth it.  The real ones differ in literals, arguments or a few statements.  Families left
out (item 3 above): 172 and 1,091, and the samples' 24 left are 6 real and 16 small (92%, 25% strictly).

What it found includes:

- [`CIDEConvertEnum::Refuse`] building again the refusal text [`KeepIDERefusal`] builds;
- a file name's characters checked in a copy of the IDE's file-name loop (both call BaseLib's [`FindPathFileName`]
  now);
- InputLib's chord criteria printed by two copies of one switch;
- the assembler's number attribute reading written again from [`CMarkupTag::GetInt64Attribute`].

Its time is lost in the indexing's: hcp65index over CommonLibraries' solutions takes 67 s with it alone, as with
DuplicatedCode alone.  Review.

Item 4's shape rules, measured 2026-12-17 (HCP65IDE.sln and HCP65Emulator.sln with `-root` above the checkouts): they
take out 5 pairs, 10 findings. Four are false: the clock's [`HCP65ClockIsTimeRegister`] and the assembler's
[`AsmW65C816IsCall`] (each a switch returning true or false), the clock's register bits and the WAV channel mask,
[`CSNESKeys::FindButton`] and [`CIR65Code::RegisterIndex`], and [`CHCP65VIABoard::NumVIAs`] and
[`SIR65Frame::NumSaved`]. One is a real copy the "names" rule loses: the Navigate menu's `#!text EndsWithIDEPath` and
[`IsSameWorkspaceFile`] folded a path's characters (a `\` to `/`, a capital to small) the same way in two libraries;
the first is now [`EndsWithWorkspaceFile`], calling the second.

## CloneInconsistency

The slip of a copy changed by hand (a copied line left unchanged): CP-Miner's renaming rule over NearDuplicate's
pairs, families' included ([`CCloneInconsistency::Inspect`]). Each pair's own tokens are aligned
([`CNearDuplicates::Align`]); each name matched to the same name, and each gap of one name on each side (a rename), is
kept ([`CCloneInconsistency::AddRenames`]), and read each way, since the slip may be in either body. A name one body
renames to one other name in [`CLONE_INCONSISTENCY_MINIMUM_RENAMES`] places or more, and has as it was in exactly one,
is reported at that one's statement ([`CCloneInconsistency::InspectRenames`]); not when the other name is renamed back
to it (a mirror, [`CCloneInconsistency::IsMirrored`]), nor when the body has the name anywhere else (its own there). A
name is an identifier not a keyword nor called ([`CCloneInconsistency::IsRenameable`]): a type, a field or a constant.

Measured 2026-12-08 (Release, as NearDuplicate): locals and called names included, 60 findings, 39 places. Called
names out (Clear where the other calls Init again): 36. Mirrors out: 24, read whole: 1 bug, 1 slip, 21 right as they
were, 1 wrong. 19 of the 21 were a local or parameter of the flagged body named as the other body's local in another
role, so locals were left out, which kept both real ones (types in a cast and a sizeof): 6 findings, 2 real. The bug
is [`SIntToString`]'s 32-bit branches casting to int16 (BaseLib LogString.cpp); the slip [`CText::AllocateNewLine`]
allocating the size of the class of the line above it. The message asks what the name should be rather than naming
the rename: for SIntToString the other body's name is wrong too.

The plan's two other forms were built and measured, and left out: statements alike one after another, two names
changing together in all but one (the last line effect): 43 at first, 6 when the names were only names (tables of
numbers agree by chance), none real (an empty range set on purpose, overlap tests); and a group of three near bodies
or more, a call all but one make: 74, 20 read, none real (Include beside Exclude, ReInit beside Init, a different
helper for the same job). Review.

## RepeatedExpression

The plan's fragment below DuplicatedCode's six statements, scored by size times places (the cheap form of idiom
mining).  [`CRepeatedExpression`] takes each body's statements with none inside them, and each two of them one after
the other in a block, of [`REPEATED_EXPRESSION_MINIMUM_TOKENS`] tokens or more
([`CRepeatedExpression::AddFragments`]).  It leaves out:

- tests' bodies;
- a statement a macro wrote ([`CPPIS_MACRO`]): `#!text SafeKill(mpcFile);` is one statement since a macro's use is
  counted as one, and the macro is already the name the check asks for;
- the boilerplate DuplicatedCode leaves out whatever the literals: a declaration that sets nothing, or a call with
  no arguments of a local's function;
- a statement on its own that is one call whose arguments are all variables
  ([`CRepeatedExpression::IsCallOfVariables`]).  A variable is a name the house gives a variable, lower
  case first, or `this`, with `&`, `*`, members and empty calls.  Written again, such a statement is the call itself,
  with nothing to write once, where a literal or a constant passed again is a value.

Each fragment is hashed with its locals named by the order they are first used ([`CRepeatedExpression::Normalise`]:
a = b + a is c = d + c, not c = c + d), and its literals as they are.  The same hash and tokens make a group.  A
place overlapping another of its group (two pairs of three statements alike) isn't counted
([`CRepeatedExpression::AddGroup`]).

The groups are reported most tokens times places first ([`CRepeatedExpression::ReportGroups`]).  A place in or
beside one already reported is left out, so a copied block is reported once, through its largest repeated part.
What is left is reported when it is still [`REPEATED_EXPRESSION_MINIMUM_PLACES`] places in two bodies or more, and
no more than [`REPEATED_EXPRESSION_MOST_PLACES`].  There is one finding a group, at its first place in file and line
order.

Measured 2026-12-08 (Release, as NearDuplicate): 332 and 745 groups at first. Two samples of 20 read: 8, 6, 3, 3
(TP, weak, idiom, tool) in HCP65-IDE; 7, 4, 9, 0 in CommonLibraries. The tool errors were overlapping places in one
run of parallel-array writes; the readers saw one copied block (a dialog's list and buttons) reported four times
through its pairs, and groups of eight places or more as the house's way (Class()'s fields, VisitFields, a status
message, a matrix's cells). With those three rules: 256 and 574, and of the samples left 9 real, 9 small, 7 idiom
(72%, 36% strictly). What it found includes the W65C816's rule that SH is 01 in emulation mode written in four
places, a float's bits read through a pointer cast (a strict aliasing risk) in several, the locked branch of the
Codabase's reads written again beside [`CCodabase::StoredGetIndex`], and a results row built the same in three of
[`CIDEResultsPane`]'s functions. Review.

## RepeatedPattern

The same calls in the same order in several functions, a helper not written (Engler's deviant behaviour the other way
round: what is common is the finding).  [`CRepeatedPattern`] lists each body's calls in order, with the innermost
statement holding each, leaving out tests' bodies ([`CRepeatedPattern::AddCalls`]).  A call is a name followed by its
`(`, but not:

- a keyword;
- a `__builtin`;
- a name ending ToString: it writes a value into a message, and messages are written alike everywhere.

Each [`REPEATED_PATTERN_CALLS`] calls one after another make a place ([`CRepeatedPattern::AddPlaces`]) when:

- [`REPEATED_PATTERN_MINIMUM_RARE`] of them or more aren't common.  A common function is one called in more than
  [`REPEATED_PATTERN_COMMON_PERMILLE`] thousandths of the bodies, and in more than
  [`REPEATED_PATTERN_COMMON_MINIMUM`]: Init, Append, Kill;
- they call [`REPEATED_PATTERN_MINIMUM_NAMES`] different functions or more;
- they are in one block, no further apart than [`REPEATED_PATTERN_MOST_STATEMENTS`] statements
  ([`CRepeatedPattern::AreClose`]).

Places calling the same names make a pattern.  A pattern in [`REPEATED_PATTERN_MINIMUM_BODIES`] bodies or more is
reported, most bodies first, with one place a body and none overlapping a place already reported
([`CRepeatedPattern::FindPatterns`]).  There is one finding a pattern, at its first place.

Measured 2026-12-08 (Release, as NearDuplicate), each sample's findings counted as TP, weak, idiom and tool:

- at first, 63 and 192.  A sample of 20 read: 4, 5, 10, 1.  The idioms were one function called four times and the
  compiler's builtins;
- with three names or more and no builtins, 49 and 138.  A second sample of 20: 6, 4, 9, 1.  The idioms were an
  error logged with its ToString calls, a loop's NumElements and Get, and a call in another's arguments read as the
  step after it.  The tool error was a fourth call far from the other three;
- with ToString calls left out and the calls in one block, 34 and 85.  Of that sample 11 were left: 5 real, 2 small,
  3 idiom, 1 wrong (64%, 45% strictly).

What it found includes the test of whether the active tab's editor has the focus, written out in
[`CIDEBreakpoints::FindCaretBreakpoint`] and four other functions.  It found a directory entry written back to its
sector in both [`CFatFile::FlushCacheUpdateAccess`] and [`CFatVolume::UpdateDirectoryEntry`], and
[`CNumber::One`]'s single-digit setters written again for each digit.  Review.

## HandLoop

The plan's loop where a project helper does it (Tran: agents write twice the loops and use less of the library).
[`CHandLoop`] matches each body's for and while statements of [`HAND_LOOP_MOST_TOKENS`] tokens or fewer against a
table of shapes, each a helper's: the loop's tokens with their grouping parentheses left out (a ( after a name or a
keyword is kept), $0 to $3 a name the same each time, ... a run of tokens with its brackets balanced
([`CStatementTokens::Gather`], [`CHandLoop::Matches`]). Not tests', nor the helper's own body
([`CHandLoop::IsHelper`]). One finding a loop, at it, naming the helper and its header.

The table was mined first (2026-12-08, 5,475 loops of 80 tokens or fewer in HCP65-IDE and CommonLibraries, not
tests'): about 30 loops had a helper already, mostly small or in the helper's own class (copies, a few ints zeroed,
an element found in the array classes, a character found), and the loops written again and again had none: 98 skipped
or stepped back over blanks, 11 read decimal digits. So BaseLib got the helpers, [`SkipBlanks`], [`SkipBlanksBack`]
and [`ReadDecimal`], and the table is their shapes and [`StrLen`]'s. memcpy's and memset's were measured and left
out: one copy forwards overlapped on purpose ([`CInflater::InflateCodes`]), and the arrays zeroed were of a few
elements. A loop skipping spaces only, or other characters with the blanks, isn't SkipBlanks's: it isn't reported.

Measured 2026-12-08 (Release, as NearDuplicate): 26 and 14. Of 20 read, 18 real and 2 small (an int index the
helper's size would need casts for); the four reading digits read into int32s (one real, three small). What it found
includes the IDE's own [`SkipIDEBlanksBack`], SkipBlanksBack written again. Review.

## WordInList

A facility written again, found by its shape: a loop looking for a text in a fixed list of texts.  It is the commonest
shape a survey of the code written since 2026-10 found written again (39 in the IDE and the compiler). Its variants
are too many for [`CHandLoop`]'s table: a list ended by a NULL or counted, the index declared in the loop or not,
compares written three ways, a return or a break, braces or none, a row's field.  So [`CWordInList`] reads the loop's
structure instead.

[`CStatementTokens::Gather`] gathers each body's for statements of 80 tokens or fewer, with their grouping
parentheses and braces left out.  [`CWordInList::MatchLoop`] then wants `for ( i = ... ; ... ; i ++ )` (or `++ i`,
or `int i =`), then one `if`, its condition a compare, and nothing after the `return` or `break` that leaves.

[`CWordInList::MatchCompare`] takes `compare ( a , b ) == 0`, `0 == compare ( a , b )` and `! compare ( a , b )`.
The compare is [`StringCompare`] or `#!text strcmp`, or one ignoring letters' case.  One side must be the list's text
at the index ([`CWordInList::IsIndexed`]: `list [ i ]`, or `rows [ i ] . name` for a table).  The other must not use
the index: two lists compared side by side aren't a look-up.

Tests' bodies and the helpers' own aren't read.  The finding names the helper: [`FindStringInListIgnoreCase`] for a
compare ignoring case, [`FindStringInTable`] for a row's field, else [`FindStringInList`].

The tokens can't say a row's field is a pointer: VulkanLib's HasVulkanValidation compares a layer's name, an array in
Vulkan's struct, which [`FindStringInTable`] can't read, and is kept out with `//noinspection WordInList`.

Measured 2026-12-14 (Release x64, HCP65IDE.sln and LogiCim.sln under D:/gameengine, after the IDE's and the compiler's
45 had been changed): 17 found, all real, 16 changed to the helpers (BaseLib, EmulatorDebugLib, KicadLib,
MicroprocessorLib, WindowLib, Assembler65Lib, KicadImporterLib, LogicimLib and LogiCim) and the one above kept out.
Review.

## CharacterTest

A facility written again, found by its shape: a test for a name's character with its ranges written out,
`(c >= 'a') && (c <= 'z') || (c >= 'A') && (c <= 'Z') || (c == '_')`, the digits' range with them or not.  The survey
found it 24 times, and two helpers both libraries could reach: IndexLib's IsSourceNameChar and the compiler's
[`IsIdentifierCharacter`], which takes `$` too.  So BaseLib was given [`IsAsciiNameStart`] and
[`IsAsciiNameCharacter`] in [`BaseLib/StringHelper.h`], the copies were deleted and the places changed to call them.
The finding names them.

[`CCharacterTest`] gathers each statement of [`CHARACTER_TEST_MOST_TOKENS`] tokens or fewer, with its braces
([`CStatementTokens::Gather`]).  It finds `S >= 'a' && S <= 'z'`, and walks back to where S starts: a stop token or
an unmatched bracket ([`CCharacterTest::FindSubjectStart`]).  It then wants the same S tested for `'A'` to `'Z'` and
for `'_'`, and for the digits' range if it is there ([`CCharacterTest::FindTerm`]).

Each term must be joined to the others by `||` ([`CCharacterTest::IsJoined`]).  All of them must be in one
condition, with no `{`, `}` or `;` between them ([`CCharacterTest::IsOneCondition`]): two ifs testing the letters
and the `_` apart aren't one test.  A test is reported once, at the innermost statement holding it
([`CCharacterTest::AddFound`]).  Tests' bodies and the helpers' own aren't read.

A `(` after `return`, `case`, `else`, `do` or `throw` groups, as one after an operator does, so
[`CStatementTokens::Gather`] leaves it out: before that a `return` of the test wasn't found.

Measured 2026-12-14 (Release x64, HCP65IDE.sln and LogiCim.sln, after 31 places had been changed to call them): 9
found, 8 real and changed (BaseLib's [`CTextNavigation`], the compiler's [`IsCPPNameStart`], its IR parser and source
files, StandardLib's text comparison, TemplateLib's formatter, HCP65's assembler tokeniser and IR65 places), and
XMLIdentifier's, whose letters and `_` are tested in two ifs, which made [`CCharacterTest::IsOneCondition`]. Review.

## MallocObject

A facility written again, found by its shape: one object allocated by hand with a cast and its size,
`#!text (T*)malloc(sizeof(T))` or `#!text (T*)calloc(1, sizeof(T))`, where [`NewMalloc`]`<T>()`
([`BaseLib/ConstructorCall.h`]) allocates it, zeroes it and runs its constructor (the house's way of making a heap
object, CommonLibraries' CLAUDE.md). [`CMallocObject`] reads each body's raw tokens: a cast to one type's pointer of
[`MALLOC_OBJECT_MOST_TYPE_TOKENS`] tokens or fewer ([`CMallocObject::MatchCast`]), then the allocation with the same
type's tokens in its sizeof ([`CMallocObject::MatchAllocation`]). Reported at the innermost statement holding it
([`CMallocObject::Report`], through [`CAnalysis::FindInnermostStatement`], which CloneInconsistency uses too). Not
tests', nor NewMalloc's and New's own bodies.

Measured 2026-12-14 (Release x64, the two solutions): 31 found (the survey's 15 in its seven libraries; the rest in
BaseLib, SupportLib, MicroprocessorLib, ThreadLib, VisualStudioLib and LogicimLib), all real, all changed to
[`NewMalloc`]. None of the types declares a constructor, so what changed is the zeroing. Review.

## ScratchArray

A facility written again, found by its shape: an array a function allocates and frees by hand,
`#!text p = (T*)malloc(n * sizeof(T))` or `#!text (T*)calloc(n, sizeof(T))`, n not 1, then `#!text free(p)` or
[`SafeFree`]`(p)` later in the same body, where a local [`CArrayTemplate`] counts its elements and frees itself
(Collection Choice's row). [`CScratchArray`] is a [`CMallocObject`] reading the same tokens: the name before the
`=` must be one name, not a field reached through `.` or `->`, nor through `*`; the size must have the sizeof beside a
`*` at its own level ([`CScratchArray::IsCounted`]); the name must be freed after it ([`CScratchArray::IsFreedHere`])
and not handed on, returned or copied into something else ([`CScratchArray::IsHandedOn`]), as an array given to its
caller is.

Measured 2026-12-14 (Release x64, the two solutions): 58 found, against the survey's 11: 49 are in libraries the
survey didn't read, mostly SupportLib's image resamplers, sound, TrueType and mesh editors, buffers of a size known
before the loop that fills them. InspectionLib's own two, HandLoop's shapes and RepeatedPattern's calls by body, were
fields kept across a check's functions and are CArrayTemplates now. The rest are left as they are: the finding stays,
shown on a change's lines. Review.

## ListByHand

A collection written by hand, found by its shape: a linked list walked by hand, a for or while loop stepping a pointer
along a field of what it points at (`#!text p = p->psNext`).  A [`CArrayTemplatePtr`] does it if the list is only
added to, and a [`CLinkedListTemplate`] if elements leave its middle.

[`CListByHand`] reads each body's raw tokens for `p = p -> f`, not itself after a `.` or `->` and not followed by
`(`, `->`, `.` or `[` ([`CListByHand::InspectBody`]).  It must be inside a for or while statement, and is placed at
the innermost one ([`CListByHand::FindLoop`]).  Tests' bodies aren't read, nor any in BaseLib, whose own collections
are there.

The field's name must say it is the next or previous element: Next or Prev in it, or starting `next` or `prev`
([`CListByHand::IsSiblingField`]).  The first run found 18, 11 of them climbing a parent chain (mpcParent in 110
loops, mpcOuter, mpOwner, mpParentMenu) or stepping into an array.  A parent chain is a tree's, which no list
replaces.

Fields are told apart by name only, as the body index interns a token by its text.  So one finding covers every
field of that name, at its first walk in the files' order ([`CListByHand::IsEarlier`]), with how many loops walk it.

Measured 2026-12-14 (Release x64, the two solutions), after the name rule: 7 found. Six are chains hanging off a map's
entry, the next of the same key: the compiler's functions of one name, types of one kind and base, an enum's types, a
name's other declarations in a scope, header declarations starting at one place and a lazy class's outside members.
A map of chains needs no array for each key, so they are kept out, each with its reason. LogicimLib's
[`CViewPath::GetTop`] climbs mpcPrevious, which is the path's parent in CViewPaths' tree despite its name, and is kept
out too. Review.

## InconsistentDeclarationParameterName

The first of the checks of drift between places, clang-tidy's readability-inconsistent-declaration-parameter-name: a
function's declaration naming its parameters otherwise than its definition does, one renamed and the other left (an
agent's edit to one of them).  [`CInconsistentDeclarationParameterName`] reads both parameter lists from the files, as
the index keeps no names for a declaration's parameters.  [`CInconsistentDeclarationParameterName::ReadParameterList`]
reads from the `(` after the name to its `)`, across lines, with comments left out.

[`CInconsistentDeclarationParameterName::ReadParameterName`] takes each parameter's name, without its default value
and array bounds.  It is its last word, if a word of a type comes before it, or a function pointer's word after its
`(*` or `(&`.

The names are compared by position.  These aren't compared:

- a parameter one of them leaves unnamed;
- a list whose count differs;
- a macro's declaration;
- names differing only in their prefix or case (iLen and uiLen, pcinterruptVector).

There is one finding a declaration, at it, naming the names that differ and the definition's.

Measured 2026-12-08 (Release, as NearDuplicate): 1 and 331. Of 20 read, none misread: 3 real, where the header's name
is wrong ([`CFileHeader::IsWriterVersion`]'s copied from IsEngineVersion beside it, [`CIndexTreeNode::SetDeletedNode`]'s
bDirty, a tree's data pointer named a node), and 17 small, 7 of them a prefix or a letter's case. Leaving those out
left 1 and 227, the sample's 3 real and 11 small. A swap it found: [`CArrayBlockBase::InsertBlockAt`]'s header has
iIndex, iLength where the definition and every call have iLength, iIndex. Review.

## VirtualNearMiss

clang-tidy's bugprone-virtual-near-miss: a misspelt override is a new function, and the compiler's missing-override
warning can't see it, as it overrides nothing. [`CVirtualNearMiss`] groups each class's member functions
([`CVirtualNearMiss::GroupMembers`]); a member of a class with bases that overrides nothing
([`CCPPIndex::FindOverrides`]) is compared with every virtual of every base above it with the same parameters
([`CVirtualNearMiss::InspectMember`]). One a letter from it (one added, dropped or changed, or two next to each other
swapped) or the same but for its letters' case ([`AreVirtualNamesNear`]), where the class doesn't override that virtual
too, is reported at the member. Names shorter than [`VIRTUAL_NEAR_MISS_SHORTEST`] aren't compared. Not a test's, nor
a constructor or destructor.

Measured 2026-12-08 (Release, as NearDuplicate): with names of four letters, 1 in HCP65-IDE, wrong
([`CIDECompletion::Fill`] a letter from [`CKillable::Kill`]), and none in CommonLibraries; with five, none. It stays to
catch an agent's misspelt override as it is written. Review.

## StaleCommentName

ReCite's stale references: a rename or a move that left a comment naming what was. [`CStaleCommentName`] keeps every
symbol's name without its scope, each member's as Scope::Name, and each class's, struct's, enum's and namespace's
symbol ([`CStaleCommentName::FindNames`]), then reads each analysed file's comments ([`CStaleCommentName::InspectFile`];
strings and characters skipped) for two shapes ([`CStaleCommentName::InspectComment`]):

- Scope::Member, where the scope is a class, struct, enum or namespace the index has, not std (whose headers it reads
  only in part), and neither it nor a base above it has the member ([`CStaleCommentName::IsStaleMember`],
  [`CStaleCommentName::HasMember`]).  A template parameter (Class::member) isn't a scope.
- A class-shaped name (C, S or E, a capital, a small letter) that the index hasn't, starting with the same
  [`STALE_COMMENT_NAME_PREFIX`] letters as [`STALE_COMMENT_NAME_FAMILY`] or more of its classes, structs and enums
  ([`CStaleCommentName::IsProjectShaped`]): the project's names (CCPP, CIDE) and not an example's (CGauge, CLion).
  Not a plural of a name it has (CLogicPorts), nor one with an _ (an assembler's CFat__Init).

A name in double quotes in the comment is an example ("CShape::Draw (Shape.cpp:12)") and is skipped, as is a call
(Name() names a function the index may have under another scope). Each name is reported once a file, at its first
place.

Measured 2026-12-08 (Release, as NearDuplicate): first 234 and 277, nearly all examples (CGauge, NS::CFoo, A::B);
with the scope and prefix rules, inherited members, plurals and underscores, 30 and 122, of 20 read 12 real, 7 idiom
(examples in quotes, test input's names), 1 wrong (CConversions, a project setting); with quoted names skipped, 12 and
116, of 20 read 14 real, 1 small, 5 idiom, none wrong. The real ones are nearly all CCPPUnit::X, the functions moved
to [`CCPPUnit`]'s parts when it was split ([`CCPPDesugarings::GetLiteralCall`], [`CCPPBuiltins::FindBuiltin`]).
Review.

## Includes checks

HeaderIncludeCycle, LayerViolation and IncludeHygiene read the files' #includes as Optimise #includes does, so the
command and the IDE agree. That reading is IndexLib's ([`IndexLib/WorkspaceIncludes.h`], moved from the IDE's
[`CIDEIncludes`] and code model, and the text helpers it needs moved to [`IndexLib/SourceText.h`]): a file's #includes
and the file each finds, through its project's include directories ([`CWorkspaceIndex::FindIncludesIn`]); what a file
needs of others ([`CWorkspaceIndex::FindNeeds`]); and which file #includes which ([`CIncludeGraph`]). The checks need
the workspace the index was made from and the files' texts, which the bare index hasn't: [`CAnalysis::SetWorkspace`]
gives them (the IDE its code model and its editors' texts; `hcp65index` the disk's, [`CDiskFileTexts`]), and
[`CAnalysis::GetIncludeGraph`] makes the graph they share. Without them the checks find nothing. The command runs with
the index's mutex held, so they ask [`CWorkspaceIndex::FindNeedsHeld`].

## HeaderIncludeCycle

clang-tidy's misc-header-include-cycle. [`CHeaderIncludeCycle`] takes each analysed header of the projects' (whether a
unit #includes it or not) and looks for its shortest way round back to itself through the graph
([`CHeaderIncludeCycle::FindCycle`], breadth first; a <> #include isn't followed). A cycle is reported once, at
the #include of the header that found it that goes on round it ([`CHeaderIncludeCycle::Report`]); a header
that #includes itself has a message of its own.

Measured 2026-12-08 (Release): none in HCP65-IDE; 3 in CommonLibraries, all real and all a header that #includes
itself ([`BaseLib/IntAndPointer.h`], `InputLib/InputCategory.h`, `JavaParserLib/JavaSyntaxMemory.h`). No two
headers #include each other. Review.

## LayerViolation

The plan's rule, an #include of a project the including project doesn't reference, can't be read here: no library's
`.vcxproj` references another (only the programs' do), so every #include between libraries would break it. So the
layers are the ones the #includes themselves make. [`CProjectLayers::FindEdges`] reads every project file's #includes
and keeps, for each project that #includes another's file ([`CWorkspaceIndex::FindProjectOfFile`]), one edge with its
first #include and how many there are; <> #includes and files of no project aren't edges. Then, while any edge is in a
cycle (its far project reaches its near one, [`CLayerViolation::FindPath`]), the one with the fewest #includes is
reported, with the way back round, and taken out: the fewest #includes to move to give the projects an order.

Measured 2026-12-08 (Release): none in HCP65-IDE or CommonLibraries, whose libraries are layered (BaseLib, then
StandardLib and ThreadLib, then the rest; a grep of their #includes agrees). It stays to catch a cycle as it is
written. Review.

## IncludeHygiene

clang-tidy's misc-include-cleaner and misc-definitions-in-headers.  [`CIncludeHygiene`] asks for every file's needs
once ([`CWorkspaceIndex::FindNeedsHeld`]): each thing a file names, and the file that declares it.  For each analysed
file of the projects', it credits each need to the #include that brings it first ([`CIncludeGraph::FindProvider`]).
A thing of no project's (the compiler's headers) is credited to each #include that reaches a <> one
([`CIncludeGraph::ReachesOpaque`]).

[`CIncludeHygiene::InspectIncludes`] reports an #include with no credit, whose header has no macro the file uses
([`CIncludeGraph::FindUsedMacro`]), nor a macro used in the body of one the file uses.  These are the parts of
Optimise #includes, so the command and the check agree.  It doesn't report:

- a <> #include, one inside an #if, or one that finds nothing;
- code #included as text (inside braces, or an .inl);
- a source file's #include of its own header;
- any in a header that is only #includes and its guard ([`CIncludeHygiene::IsUmbrellaHeader`]: it gathers others
  for its #includers), or that its solution's settings name an exported header ([`CWorkspaceIndex::IsExported`]);
- any in the solution's test data ([`CWorkspaceIndex::IsTestData`]: the folders and files the solution's settings
  list, which Optimise #includes leaves as they are too).

One with a `noinspection` comment above it is counted as suppressed ([Suppression](#suppression)).

A name a macro's body gives its expansions is a need of the macro's file.  A name the file only writes (a macro
never expanded, code an #if leaves out) keeps the #include that brings it, as in Optimise #includes.  An #include in
a header that its #includers needed is still reported: Optimise #includes removes it and gives them their own.

The command and the check part ways at the command's last step: it compiles the file, and the units that include
it, without the #include, and puts back one that was needed after all.  The check makes no such trial (a compile
for each finding, in every run).  So the command records what it put back in the solution's settings
([`CWorkspaceIndex::SetNeededIncludes`]) and the check leaves those out ([`CWorkspaceIndex::IsNeededInclude`]),
asked only of an #include it would report.  Until the command has been run on a file the check still reports them
(in a run over CppCompilerLib, five of seven findings were #includes the command then kept).

The second part ([`CIncludeHygiene::InspectDefinitions`]) takes each function defined in an analysed header, not a
template's, not static and not in its class ([`CIncludeHygiene::IsDefinedInClass`]: a member whose name isn't
qualified where it is defined), with no inline, static, constexpr or template before it, a word ending in inline
counting (`__inline`, [`FORCE_INLINE`]; [`CIncludeHygiene::IsDeclaredInline`]), and reports it if two or more of the
projects' units reach the header ([`CIncludeHygiene::CountUnits`]): one unit defining it links.

IWYU's other half, a thing named through another header's #include that the file should #include itself, isn't
reported: Optimise #includes doesn't add those (only a name the file can't see, and the #includes a removal takes
away), and the check reports only what the command would change.

Measured 2026-12-08 (Release): 53 in HCP65-IDE and 690 in CommonLibraries, 397 of them in headers; none of the second
part. First the second part found 37, all [`FORCE_INLINE`] or `__inline` functions or headers only one unit #includes;
the umbrella headers took 93 away. Of 20 read, all real: 16 go as they are (one a second #include of the same
header), 3 in headers whose #includers need them through it (Optimise #includes gives them their own) and 1 an
umbrella header's, since left out. Review.

Measured again 2026-12-23 (Release, on Linux) over CommonLibraries, HCP65, HCP65-IDE, HCP65-Sculpt and LogiCim: 193.
Optimise #includes removed 174 and found 15 needed when it compiled the files without them.  The other 4 are used by
Windows' code only, and each has a `noinspection` comment that keeps it.

## ThreadRole, SharedPool and LockConsistency

The thread checks find the two thread faults a review of the IDE found by hand: a job waiting for its own thread, and
a field filled on the window's thread and read on the edits thread.  The plan they were built from, kept as the
record, is CommonLibraries' [`StandardLib/ThreadSafetyPlan.txt`].  All three take each function's threads from
[`CThreadModel`].  It is built from the [`BaseLib/ThreadRole.h`] marks the index keeps ([`SCPPIndexThreadMark`]): the
threads are the [`THREAD_ROLE`] objects' names and Window.

[`CThreadModel::ReadCall`] reads each call:

- a function given to a marked object's Run or Start (on [`CJobs`] or a class derived from it, or [`CNativeThread`]),
  or to a [`THREAD_RUNS`] function, starts on its thread;
- Wait and Join, and a [`THREAD_WAITS`] function, wait for it;
- a virtual's call goes to its overrides in derived classes, unless there are more than
  [`THREAD_MODEL_MAX_OVERRIDES`] ([`CBaseObject`]'s Free has hundreds);
- a call in a template's body that calls another function at the same place depends on the template's parameters,
  and isn't read ([`CThreadModel::IsDependentCall`]).  The index joins the instantiations: [`OLMalloc`]'s Init
  called every class's.

A pool passed on through a `CJobs*` parameter or assigned to a field is followed ([`CThreadModel::Flow`]).  The
threads spread from the starts along the index's calls, not into other starts ([`CThreadModel::Infer`]).  A function
no start reaches is the window's, and so is what it calls.  A test's functions, and those only tests call, aren't
the window's: a test is its own program ([`CThreadModel::FindOffWindow`]).  Nor is a library's function that nothing
in the index can call, or that only such functions call: a program or a test that wasn't read calls it, if anything
does.  One is left the window's if something the calls don't show may call it ([`CThreadModel::IsCallable`]): a
program's own, a virtual or an override, one whose address is taken, or one whose name another function's body has
where the index has no reference ([`CThreadModel::FindUnreadCalls`]).  That is for a commit's run over the IDE's and
LogiCim's solutions, which have no tests: of 21 fields it reported only for that, 4 are left (2026-12-25), reached
through a Start and a Get, names other bodies have too.

[`CThreadRoleInspection`] reports:

- for each start, the shortest path from it to a wait for its own thread ([`CThreadModel::FindPath`]), once.  It is
  reported at the first call leaving the thread's own code, or at the wait if the path never leaves it;
- a mark in a body, or before no declaration;
- a [`THREAD_ON`] function running on a thread its mark leaves out, with the path.

[`CSharedPool`] reports a pool waited for from two threads, each wait waiting for the other's jobs too.  It is
reported at the pool's [`THREAD_ROLE`] declaration, with a path to a wait from each.

[`CLockConsistency`] follows each function's references in order.  A lock field's Lock or LockShared holds it, and
its Unlock lets it go, unless another Unlock of it comes before the next Lock (one leaving early in a branch).  A
typedef of a lock class is one too ([`CLockConsistency::AddLockTypedefs`]): [`gcObjectsLock`] is a CRecursiveSpinLock.
Three more things hold one:

- a class's own Lock or Unlock that calls its lock field's ([`CLockConsistency::FindWrappers`]: CSoundMixer's), which
  is the field's;
- a guard, an object whose destructor lets a lock go, itself or through a function named for it
  ([`CLockConsistency::FindGuards`]: CObjectsGuard), from where it is declared to the end of its block.  One that
  lets go of the lock a member points to holds the one it is handed ([`CLockConsistency::FindHandedLock`]:
  `CUnknownsGuard cGuard(&mcLock)`);
- every caller: a function is entered with the locks held at every call of it, worked out over the calls
  ([`CLockConsistency::FindEntries`]).  The tests' calls don't count, nor do an Init's or a Kill's, and what only an
  Init or a Kill calls is taken as part of it.

The guards are read from the functions' bodies, not the references ([`CLockConsistency::FindGuardPlaces`]).  A name
in a macro's text is a reference where the macro is defined, but a body has its statements expanded, so
`#!text OBJECTS_WRITE()` is seen as the CObjectsGuard it declares.  A macro named ..._LOCK that comes to nothing in the
configuration read leaves only its `;` there, and is a lock of its own to the end of the block
([`CLockConsistency::FindMacroLines`]): Libc65's [`LIBC65_LOCK`], as Libc65 is read without threads.  A macro named
..._INSIDE that complains if the thread hasn't a lock, `OBJECTS_INSIDE()`, says that its function is called with it,
so the lock is held from there ([`CLockConsistency::FindLockStated`]); the Debug build it's in checks that it's true.

It reports:

- a field used on two threads, written on at least one, with no lock held at both (RacerD's rule).  Written is
  assigned, or the object of a `.` call not named as a getter's.  It is reported at the field's declaration, naming
  both places.  This is only for a field of a class that has a lock field, or a base with one, or whose field is used
  under a lock (RacerD's too);
- a field used on one thread, if it is under a lock in three places or more and without it in a third as many or
  fewer (Engler's N of M).

A call of an object isn't a write of it if its class has a lock field of its own, or is a condition variable
([`CLockConsistency::LocksItself`]): it locks itself, and its fields are looked at as its own.  Its Init and Kill are
writes, as they make and end the lock too.

A use in Init, Kill, Class, a constructor or a destructor doesn't count, nor a use of a lock, a thread object or a pointer
to a pool.

Order: [`CThreadModel::Order`] works out, at each place in a function and for each thread it runs on, the threads that
are quiet there, not started or waited for and not given work since.  A function's starts, waits and calls are taken
in order of place ([`SThreadModelEvent`]); a start, a [`THREAD_RUNS`] call or a [`THREAD_RESUMES`] call makes its
thread running, a wait or a [`THREAD_WAITS`] call quiet, and a call does what its function's last start or wait does,
worked out over the calls ([`CThreadModel::FindEffects`]).  A thread is quiet at a function's entry if it is quiet at
every call of it on the same thread; at a function nothing on that thread calls, or one started, none is, but at the
program's entry (main, WinMain) none is started ([`CThreadModel::FindEntries`]). Window is never quiet: the runner's
[`THREAD_WAITS`] for it waits for a signal from the window, not for it to stop. [`CLockConsistency::IsOrdered`] leaves
out a pair one of whose accesses is made where the other's thread is quiet.

A wait under a lock: each call [`CLockConsistency`] sees made under a lock is kept, with each Lock of a lock field.  A
call that waits for a thread (a Wait, Join or [`THREAD_WAITS`] call at its place, or one in a function it calls,
[`CLockConsistency::FindReachWaits`]) under a lock that a function on that thread takes is reported at the call, with
the path to the wait and where the thread takes the lock ([`CLockConsistency::InspectHeldCalls`]).  A wait for the
only thread the function runs on is ThreadRole's.  A condition variable's Wait releases its lock and isn't a wait for
a thread.

Measured 2026-12-08 (Release): ThreadRole and SharedPool find nothing at HEAD in the IDE, the emulator, Sculpt or
LogiCim.  daddfae~1 reports the job waiting for its own thread, CIDEExpressionTyper::Job waiting for Edits through
SetHeaderText and WaitForEditedFiles.

LockConsistency found 290 in the IDE and 199 in the emulator at first.  Then:

- the template calls left 63 and 81 (the dialogs had been put on Edits through the allocators' joined Init calls);
- the classes without a lock 6 and 24;
- the early Unlock 21;
- a call through a pointer not being a write 19;
- and the tests 15.

987f092~1 reports the field filled on one thread and read on another (mcProjectFiles and mbProjectFiles).  Of the 21
left at HEAD:

- 18 are kept safe by order, the reader's thread waited for or not yet started (the shape of that field's fix, where
  the writer waits for the reader's thread first; suppressed saying why): the IDE's edited files and edits jobs, the
  emulator's runner settings and the video board, changed by the window only in a reset with the runner paused;
- 2 are real: the emulator's sound mixer reading the audio board's rate while it is reset, and its screen reading
  the video board's frame count without the frame lock.  Both are fixed since (HCP65 cc57361);
- 1 is wrong: a query's own field read before the index's lock is taken.

Review.

Measured again 2026-12-08 with order and the wait under a lock (Release), every LockConsistency suppression taken out
for the run.  6 of the 18 kept safe by order are found ordered, and their suppressions are gone: the runner's three
settings, set before it starts; the IDE's edited files, edits job and edits delay, written after a wait for the edits
thread or before it is given work.  The IDE's two of a record handed to the edits thread stay suppressed, as does the
wrong one.

A device's [`CHCP65Device::mpcHCP65`] came out once an object allocator's call of Init was read
([`CThreadModel::AddInitCalls`]: the call is made from the allocator's place to the Init of the class in its `<>`).
An allocator is known by its name ([`CThreadModel::IsObjectMalloc`]): O, then P, T or L, then N or nothing, then
Malloc and anything after it, but not a name ending NoI, which calls no Init.  So the
app's Init is seen to run before the runner starts; nothing else changed.

The video board's nine stay suppressed, for another reason.  The processor writes the board's registers through
[`CHCP65Device::Write`], which has more overrides than are followed, so [`CHCP65Registers::Write`] reads as the
window's (left so).  A race planted in the emulator (a key press writing the board's line) was found, after a fix: a
wait for Window had read as Window quiet.

987f092~1 still reports that field.  The wait under a lock finds nothing in the four programs; one planted in the IDE
(the index's lock held over a wait for the edits thread) was found.  Sculpt and LogiCim report nothing.

## Fixes

IntelliJ's quick fix in its inspection results. A check whose message names a refactoring gives its finding the fix
too ([`CAnalysis::AddFinding`]): which refactoring ([`EInspectionFix`]), the index's key of the symbol, and for
UnusedParameter the parameter's place. A finding of several symbols has their keys, a line each. InspectionLib knows
nothing of the refactorings; it only says which.

The IDE keeps the findings that have one when a run ends ([`CIDEFindingFixes::Keep`]), since the run itself is
freed once it is printed. Each fix has its finding's number in the run, which is how the Inspection Results tab finds
its row's ([`CIDEFindingFixes::FindFixOf`]). Alt+Enter there is Show Context Actions' key: [`CIDEContextActions::Show`]
asks first whether the tab's tree has the keys ([`CIDEInspectionResults::HasKeys`]), and then never shows the editor's
actions, even on a finding with no fix.

[`CIDEFindingFixes::Apply`] opens the symbol where the index has it now, its definition or else its declaration,
and runs the refactoring there as if the caret had been put on it. The line the finding printed is not used: the
fixes before this one moved it. That was the cost when the findings of a run over CppCompilerLib were applied: a
script outside worked carets out from line numbers and had to go bottom-up through each file.

- Safe Delete is [`CIDESafeDelete::ShowSafeDelete`], its dialog and all. Several symbols are deleted one a tick,
  each once the index has the last one's edit ([`CIDEFindingFixes::Continue`]), because the next one's place is
  only right then.  The dialogs after the first are posted: one can't be shown from a tick.
- Taking a parameter out and returning void are [`CIDEChangeSignature::ParseChange`]'s list made for the one change,
  then its conflicts and [`CIDEChangeSignature::Change`]; the dialog isn't shown, as IntelliJ's "Remove parameter"
  fix doesn't show it. A function's key is its name and its parameters' types, so it has another once a parameter
  is gone: the fixes kept for the old key are moved to the new one, and those for a later parameter down one
  ([`CIDEFindingFixes::RemoveKeyParameter`]). Without that, the second unused parameter of a function would find
  nothing.
- DuplicatedCode's fix for whole bodies is [`CIDEMergeDuplicates`]' ([Merging duplicates](refactoring.md#merging-duplicates)),
  of the functions the finding has ([`CIDEFindingFixes::MergeDuplicates`]).  Every copy has a finding, and one merge
  fixes several, so the merge says what it did, from a finding or from the caret, and
  [`CIDEFindingFixes::ForgetMerged`] works out which are resolved: those of the copies merged, and one of a copy with no
  other left.  One left with others has only them in its fix.  Its button names the function and the other one, or how
  many (`Merge Sum() and Total()`), not which is kept: that takes finding every use of each, too slow for each finding
  selected.
- Its fix for a run of statements is Extract Method's ([`CIDEFindingFixes::ExtractRuns`]).  A finding has each run's
  first statement in its body, how many there are and a hash of their tokens.  An edit above a run in its function
  moves it, so it is looked for by the hash, the nearest to where it was ([`CDuplicatedCode::FindFixRuns`]); a run that
  has been edited isn't found, and is left out.  A copy that couldn't be a call of the new function keeps its finding
  though no other is left in it: it is still written again, in the new function, as the next run says.  Fix All leaves
  a run its fix, since nothing here can choose the function's name.
- A fix whose symbol the index no longer has says so and does nothing.
- A fix is forgotten once it is applied, and that is how the Inspection Results tab knows its finding is resolved:
  [`CIDEInspectionResults`] keeps every finding of the run, and one that was given to [`CIDEFindingFixes`] with a fix
  is resolved when it has none there ([`CIDEInspectionResults::FindResolved`], when
  [`CIDEFindingFixes::NumChanges`] has changed).  So a fix that goes some other way, as Remove Unused Variable run in
  the editor takes its finding's, resolves it too.  The tree can't have a row taken out, so it is made again, once
  after a Fix All.  Which findings are excluded is the results pane's to keep, as it is for the other tool windows; it
  tells the tab when that changes ([`CIDEResultsSource::ExcludedResultsChanged`]), so the counts are made again, and Fix
  All asks the tab before it makes a fix ([`CIDEInspectionResults::IsFindingExcluded`]).
- A fix undone brings its finding back.  The tab is told of each fix as it is made ([`CIDEInspectionResults::FixMade`])
  and keeps the undo groups it was made in, the first and the last as several symbols are deleted an edit each; the
  edits' undo and redo tell it their group ([`CIDEInspectionResults::GroupUndone`],
  [`CIDEInspectionResults::GroupRedone`]).  The fix was forgotten when it was made and what it was for may be another
  thing now, so the finding has none until the next run.  Suppress's comment is kept the same way, but undoing it leaves
  the finding with its fix and unmarked.
- A finding keeps its line as the run read it ([`CIDEInspectionResults::KeepLines`]), without the white space around it.
  An edit that touches the line has it compared again when the tree is next made
  ([`CIDEInspectionResults::UpdateEdited`]), and one that isn't the same is marked: its row is dim but open
  ([`CIDEResultsSource::IsResultChanged`]).  Comparing, not only marking what was touched, is why Enter at a line's
  start marks nothing and an edit typed back clears the mark.
- An edit that deletes a finding's line moves it to where the line was, and the undo putting the text back can't tell
  which of its lines the finding was on.  So the place it had before the first edit that touched it is kept, with the
  undo id the text had then, and an undo or a redo that passes that id puts it back
  ([`CIDEInspectionResults::EditorUndoChanged`]).  The id is taken from the undo event after the edit: while an undo is
  being made the editor's own is already the one it is going to.
- A file changed outside the IDE marks all its findings, open or not
  ([`CIDEInspectionResults::FileChangedOutside`]): what became of each line isn't known.
- The tree's levels are [`EIDEInspectionLevel`]'s, and Group by Severity's and Group by Directory's are passed over
  when they are off ([`CIDEInspectionResults::GetNextLevel`]).  The findings are sorted by the levels there are, and a
  row is made for each run of findings alike down to its level, so one function makes every grouping's tree
  ([`CIDEInspectionResults::AddRows`]).
- The right side is [`CIDEInspectionDetail`]'s: it takes the pane's own preview into a grid under a strip of buttons and
  the message ([`CIDEResultsPane::SetPreviewHolder`]), so Preview off hides them together.  The pane says when the row
  selected changes ([`CIDEResultsSource::ShowResultDetail`]), and the tab shows it again when what can be done to the
  finding has changed with no other row selected: a run started, or another configuration chosen
  ([`CIDEInspectionResults::Poll`]).
- A check's report is its [`CInspection::GetFinds`] and [`CInspection::GetDo`], parsed as a page and shown by the code
  that shows a Markdown page's preview ([`CIDEMarkdownPreview::MakeRichDocument`]), so its references and links work
  as a page's do ([`CIDEMarkdownPreviews::FollowLink`]).  They are read as `Docs/ide/analysis.md`'s, whose words they
  are: links to other pages are found from that page's folder.  A link that can't be followed is made plain text
  before it is shown, not an error, as a reference often names a class of a library the open solution doesn't have.
  A link's menu is the view's ([`CRichView::SetLinkMenu`]).  Open on Website makes the page's address from its path under
  the IDE's `Docs` folder, which is laid out as the site is ([`CIDEInspectionReport::AppendAddress`]), and gives it to
  the system's program for a web address ([`OpenFileWithSystemProgram`]).
- The tab keeps a [`CAnalysis`] of its own that is never run, for what each check says of itself.
- Suppress is [`CIDESuppression`]'s.  A comment covers the outermost declaration or statement whose first token follows
  it, so it parses the finding's file and looks from the finding's line up for the nearest line whose first token starts
  one that holds the finding, by the index's own rule ([`CCPPIndex::FindAppliedTo`]).  A comment already above that line
  gets the name after its others and before its reason, where [`CCPPIndex::ReadSuppressedNames`] stopped reading.  The
  file isn't parsed each time a row is selected, so the command is dim only where the text alone shows that no comment
  can reach the finding: on a preprocessor line.
- MemberPrefix's and ParameterPrefix's fix is Rename to the message's name ([`CIDERename::RenameAtCaret`]), without
  the dialog. A parameter isn't renamed to a name its function's code already has: another parameter's, a local's, or
  a member or global the body uses, which it would hide ([`CIDERename::IsNameInScope`]); the fix is kept and says
  so. A parameter's name in comments is looked for in its own function's text only, as IntelliJ searches a
  local's use scope ([`CIDERename::SearchScopeComments`]): the comment lines above each declaration and definition,
  and the body, whose code an `#if` leaves out is renamed too (a Windows branch the Linux index doesn't see).  All
  but a few of ParameterPrefix's findings over the solutions were renamed by it.
- Fix All of This Check ([`CIDEFindingFixes::ApplyAll`]) applies a check's fixes one a tick, each once the index has
  the last one's edit, from the last finding back. A parameter's key is its place (`@file:line:column:name`), and
  renaming one moves only what comes after it on its own function's lines, so the keys of the findings before it
  still hold. One that can't be made keeps its fix; why is kept for the status line and the script's
  `printnotfixed`.

Two refusals. While the index is behind the editors, a key's place can be wrong, so the fix isn't made. And a run's
findings are its configuration's: [`CIDEFindingFixes::Apply`] compares the configuration the run read with the
one chosen now. `hcp65index`'s findings never reach this code, so a run made outside in another configuration
can't be applied by mistake; its summary names the configuration it read.

The IDE's checks cover the fixes: `inspections-resolved` (from the tab: the menu, the toolbar, Alt+Enter, Fix All, what
is resolved and the filter), `analyse-fix` (each kind of fix, by the script's `fixfinding:` step, which applies
without dialogs), `analyse-fix-all` (Fix All of ParameterPrefix: a declaration's and a definition's parameters renamed
with their comments, a comment outside left), `analyse-fix-all-members` (Fix All of MemberPrefix: another class's
field of the same name left) and `analyse-fix-menu` (Apply Fix, which the Build tab's menu hasn't, and another
configuration).

## NotForNewCode

A collection that costs more than its use needs (InspectionLib took CMapStringInt once and used it 52 times): a class
Collection Choice marks "not for new code" used where a change is, CMapStringInt and the other sorted maps of
texts where [`CHashMapString`] does it, CSetString where [`CHashSetString`] does. The page lets code that has one keep
it until it is changed for a reason, so [`CNotForNewCode`] reports only in a run with changed lines
([`CAnalysis::GetChanged`]), and only the uses on them: each reference to a class of its table
(`gasNotForNewCodeClasses`, the page's rows), from the symbol's places in the index, in an analysed file outside
BaseLib. A run without changed lines, the IDE's Analyse Solution among them, counts 0. Review.

## UndescribedMethod

The website's class pages warn of an important method left undescribed: a method is important to a reader of its
class's page when another class calls it ([`CountOtherCallerClasses`], IndexLib's `MethodCallers.h`).  Measured
against the pages' own references, 98% of the methods they name are called by another class.  [`CUndescribedMethod`]
reports the commit that makes a method so.

For each member function, it gathers the calls of it, and of every ancestor's function it overrides, from classes
other than its own.  [`GatherOverridden`] finds the functions it overrides (virtual, or below one that is), and
[`FindCallerClass`] the class of the member function a call is in.  The calls are findings when:

- there are some, and all are on changed lines;
- the function is a public method ([`FindMemberAccess`]) of a class with a description
  ([`CUndescribedMethod::FindDescription`]: `Name.md` beside the `Name.h` that defines it, a reference to the class
  on a `` ## [` `` line);
- the description has no `` ### [` `` line naming it ([`CUndescribedMethod::HasHeading`]).

Each of those calls in an analysed file is a finding.  The house's methods ([`IsHouseMethod`]) are left out.  Like
NotForNewCode, a run without changed lines counts 0.  Review.  The site's `class_pages.py -left` lists what the
descriptions leave out in the same order: by class, the methods most other classes call first.

## FacilityCopy

[`CFacilityCopy`] finds a body that is a facility written again, by likeness rather than shape.  The facilities are
what the Existing Facilities page and Collection Choice name, read from the index.  A symbol with a place of usage
[`CPPUT_Documentation`] in one of the two pages ([`CFacilityCopy::IsFacilityPage`]) is named.  But a class's place
that is only the first name of a member's reference ([`CShape::Init`] makes one for CShape) isn't: the place after it
on its line, past the `::`, says so.  A function named is a facility; a class named makes all its members facilities.

[`CNearDuplicates::SetAgainst`] marks their bodies.  [`CNearDuplicates`] then compares every other body with them
only, never two others.  It keeps a copy the same but for its locals, which NearDuplicate leaves to DuplicatedCode.
A family's pair is kept too: a copy calling its own helpers where the facility calls its own differs only in names.

A body in the facility's folder (its library) or class ([`CFacilityCopy::IsSibling`]) is the library's own sibling
(FindFirstClearBit beside FindFirstSetBit, CUTF16's beside CUTF8's), not a copy: two bodies alike in one library are
NearDuplicate's.  That took 30 of the 53 findings left after the first commits, all inside BaseLib.  Each body
reports the facility's body most like it, and how many others are near.

Names are compared as written. The plan first made every field name any field and every type any type, so a copy over
other fields would still be found; over both solutions that gave 494 findings, nearly all a loop searching an array
beside [`CArrayChars::GetIndex`], because a facility is such a loop and the types were what said it could be called
instead. As written it gave 66, the true ones first. Review.

## BaseKnowsDerived

From a read of the HCP65 emulator's code (2026-12-17), which found problems no check found:
[`CHCP65Device::AsCoprocessorBoard`] returns NULL in the base and the board itself in [`CHCP65CoprocessorBoard`], so
each caller asks the base what an object is. [`CBaseKnowsDerived`] reads each virtual member function's declared type
from its line ([`CSourceLines::ReadTypeBefore`], which UnusedResult shares; a template's type isn't read) and reports
it when it is a pointer or reference to a class below the function's own, at any depth
([`CAnalysis::FindDerivedClass`]). The count of calls takes in the overrides' ([`CCPPIndex::FindOverrides`]).

Measured 2026-12-17 (Release x64, HCP65IDE.sln and HCP65Emulator.sln with `-root` above the checkouts): 3, the three
the plan's script found. [`CHCP65Device::AsCoprocessorBoard`] (9 calls), [`CBaseMap::GetBlockMap`] (4) and
[`CEmbeddedObject::Dehollow`] (6). Review.

## LookupDowncast

From the same read of the emulator: its `#!text (CHCP65Audio*)FindBoard(HCP65_AUDIO_NAME)`, each cast unchecked.
[`CLookupDowncast`] takes each function that returns a pointer to a class with derived classes, read from its
declaration's line, and reads each of its calls' lines back from the call's name over what it is called on (names,
`.`, `->`, `::`, and bracketed groups) to a `(T*)`, `static_cast<T*>(` or `reinterpret_cast<T*>(`
([`CLookupDowncast::MatchCast`]). A function cast to a class below its own three times or more
([`LOOKUP_DOWNCAST_FEWEST_CASTS`]), to two classes or more ([`LOOKUP_DOWNCAST_FEWEST_CLASSES`]), is reported. The
casts are counted where the code is analysed, so a library's collection used by the analysed code is reported at the
first cast.

Measured 2026-12-17 (as BaseKnowsDerived): 13.  Reading each cast's line:

- 4 were real: [`CIDERefactorUnit::FindAncestor`], 33 casts to 11 classes; [`CHCP65Mainboard::FindBoard`] and
  [`CHCP65Mainboard::GetBoard`]; the kernal tests' [`TestKernalBoard`], 88 casts;
- 9 were a collection's own business: an array's object at a position, a pointer's object, a tree's node of the
  tree's kind, a token after its kind is tested.

So the function must take a key ([`CLookupDowncast::IsKeyedLookup`]): not nothing, and not one integer.  That leaves
5, the 4 real and [`CMapUnknownUnknown`]'s Get (weak: a map of objects).

It was narrowed again to leave the map out.  A lookup whose own class is the class it returns, or derives from it, is
a collection of its own kind ([`CLookupDowncast::IsOwnKind`]; StandardLib's maps and arrays are `#!text CUnknown`s
holding them).  Its users' casts are its business.  With the tests left out too (`#!text TestKernalBoard` is a
test's), 3, all real: [`CIDERefactorUnit::FindAncestor`], [`CHCP65Mainboard::FindBoard`] and
[`CHCP65Mainboard::GetBoard`].  Review.

## PlanReference

From the same read of the emulator: comments citing a plan's step (`#!text MultiprocessingPlan.txt B8`), 27 of them in
its code. A plan is the record of how the code came to be, read by whoever was building it; a reader of the code later
hasn't read it, and once the plan is finished it is deleted or kept only as a record. [`CPlanReference`] reads each
analysed file's comments through [`CCommentInspection`] (StaleCommentName's walk, moved there for it: the `//`
comments and each line of a block comment, not a string's text) and reports a comment line's first word ending `Plan`,
then digits or none, then `.txt` ([`CPlanReference::FindPlanName`]). Every one is reported, with a step or not. Not a
page's ([`CWorkspaceIndex::IsPageFile`]): a design page cites its plans as its record, and a page's text isn't
comments.

Two more are reported:

- a plan named without `.txt` (`#!text CleanupPlan3 G9`).  Only a plan the projects have as an item counts
  ([`CPlanReference::FindPlans`], from [`CAnalysis::GetItem`], the workspace's project files).  It also needs a
  step, question or item after it ([`CPlanReference::IsItemAfter`]: the word, or a label such as `#!text T4` or
  `#!text E1a`), so a plan's name used as a word isn't one;
- a test's comments, which were left out before.

The comment walk then had to know that a string whose line ends in `\` goes on (C++ translation phase 2).  A test's
input text, spliced onto lines of its own, had read as comments.

Measured 2026-12-17 over the two solutions: from 1 finding to 353, 61 of them in tests, 255 without `.txt` (228
`#!text CleanupPlan3`); 20 sampled were all citations.  All 353 were reworded by hand 2026-12-18: a label alone
dropped where the comment said what and why, a reason kept as what was so before, a ruling as the user's.  31 more
were reworded in the same comments or files with them: a plan's name ending a line, its label on the next; HCP65's own
plans, which aren't items of these solutions.  Then 0.

Measured 2026-12-17 (as BaseKnowsDerived): 445, HCP65-IDE 208, CommonLibraries 129, HCP65 108 (the plan's script, over
every tracked file rather than the two solutions', counted 472); its first run found the new checks' own headers
citing the plan, which were reworded. 385 of the 390 left by then were reworded, a repository at a time.  A Warning
since 2026-12-18, once the code cited none.

## ClassFieldsMissing

From the same read of the emulator, a house rule (StandardLib's objects): `Class()` declares an object's pointers, so
the object system records a heap from on what each [`Ptr`] points at, walks it and saves it, and knows where each
[`Weak`] is. [`CClassFieldsMissing`] takes each field whose declaration starts `#!text Ptr<` or `#!text Weak<`
([`CClassFieldsMissing::ReadManagedType`]), of a class whose `Class()` the index has defined, and reports one with no
place in `Class()`'s body: a place's container ([`SCPPIndexLocation`]'s `iContainer`) is the function it is in, and a
field named as a macro's argument (`#!text M_Pointer(mpX)`) is in it too. Managed fields only: an unmanaged field left
out of `Class()` ([`U_Pointer`], [`U_Data`]) isn't reported.

Measured 2026-12-17 (as BaseKnowsDerived): 0. It looked at 1,176 managed fields, 1,171 of them in classes with a
`Class()`, and every one is named. It stays as a guard, to catch one as it is written. Review.

## RepeatedBranch

From the same read of the emulator: [`CHCP65Mainboard::CreateBoard`]'s eleven ifs, each comparing the type's name,
making one board, starting it and returning it, where a table of names and makers would do. [`CRepeatedBranch`] reads
each analysed body's statements over [`CStatementTokens`] (braces kept), as StringDispatch does. In each block a run
of if statements one after another gives its branches: each if-else chain's if and else-if bodies (an else's own body
isn't a branch), an else-if's own statement skipped as its chain's first if has it ([`CRepeatedBranch::IsAfterElse`]).
Each switch gives its case bodies, split at its top level's `case` and `default` labels, a label falling through
adding none ([`CRepeatedBranch::InspectSwitch`]). Two bodies are the same when they are token for token, a name or a
local any name and a literal any of its kind, keywords and punctuation as written ([`CRepeatedBranch::GetShape`]).

The narrowed rule: [`REPEATED_BRANCH_FEWEST_BODIES`] (4) the same one after another, each calling something (a table
that sets values is right as it is), of [`REPEATED_BRANCH_FEWEST_IF`] (3) statements or more for an if's (two are
mostly a guard's) or [`REPEATED_BRANCH_FEWEST_CASE`] (2) for a case's, not counting a jump out: a break, a continue,
or a return of nothing or of a constant ([`CRepeatedBranch::IsJump`]), so a dispatch whose cases each call one
function and return true is left alone. A statement is reported once, at its longest run.

Nor is a run whose bodies differ only in literals and in what a call standing as a statement calls, its function or
the object it is called on ([`CRepeatedBranch::DifferInActionsOnly`]): each branch does its own thing, as fields
printed one by one, a label and a getter each. A call whose value is used (assigned, returned, tested or passed on)
still differs as a name, and the run is reported: one job given what differs. Each body's tokens are copied as it is
added ([`CRepeatedBranch::AddBodyTokens`]): a run of ifs is gathered a statement at a time, and before this rule its
bodies were read out of the last statement gathered.

Measured 2026-12-17 (as BaseKnowsDerived): 15 at first, 7 of them dispatch switches (`#!text case X: Call(X);
return true;`) that counted the return as a statement, and a switch with two runs reported twice; with the jumps left
out and one finding a statement, 8. Read: 4 real ([`CHCP65Mainboard::CreateBoard`]; [`CHCP65Build`]'s four
configurations, each getting its size and writing; the disassembler's address modes, a table of digits and suffixes;
[`CCalcOperator`]'s seven comparisons each setting one or zero) and 4 weak: [`CArrayBlock`]'s stride cases (constant
sizes, for speed), the debug server's motion cases (two lines each), and [`CW65C816Meta`]'s two runs that differ only
in the function each calls (as NearDuplicate's families). Review.

With that rule, 4 (measured 2026-12-17): [`CW65C816Meta`]'s two runs are left out, and with them [`CCalcOperator`]'s,
which is its seven arithmetic cases (`#!text pcAnswer->Init(pcNumberLeft); pcAnswer->Add(pcNumberRight);`), not the
comparisons as read above, and the debug server's motion cases, each calling its own function. Left: 3 real and
[`CArrayBlock`]'s stride cases.

## OptionalCollaborator

From the same read of the emulator: [`CHCP65EmulatorRunner`] tests `#!text mpcMachine` in six places, calling the
machine when there is one and the single processor (`#!text mpcHCP65`) the same way when there isn't.
[`COptionalCollaborator`] walks each analysed body's tokens for `#!text p ? p->M(...) : q->M(...)` and for
`#!text if (p)` or `#!text if (!p)` with both branches braced, the branch where `#!text p` is set calling
`#!text p->M(` and the other `#!text M` of another object ([`COptionalCollaborator::MatchCalls`],
[`COptionalCollaborator::CallsOnOther`]). The pointer's class is its field's declared type: the field is looked up in
the body's class and its type read from its declaration's line ([`CSourceLines::ReadTypeBefore`]); a pointer that
isn't a field is counted by its name. A class with [`OPTIONAL_COLLABORATOR_FEWEST`] (3) such branches or more, a
function's branches over one pointer and member counted once, is reported at its first, naming up to
[`OPTIONAL_COLLABORATOR_NAMED`] members.

Measured 2026-12-17 (as BaseKnowsDerived): 1, the one the read found: `#!text CHCP65Machine`, optional in 6 branches
of [`CHCP65EmulatorRunner`] and [`CHCP65DebugTarget`] (Reset, IsStopped, Run). Review.

## LongFunction

Long and complex functions (SlopCodeBench's erosion), which the same read of the emulator found: an agent adds to a
function rather than splitting it. [`CLongFunction`] counts a body's lines between its braces as its last statement's
last line less its definition's ([`CAnalysis::GetLastStatementLine`], which IsConditional shares), and reports one
over [`LONG_FUNCTION_MOST_LINES`] (150) unless it is a table: fewer branches (`if`, `for`, `while`, `case`, `&&` and
`||` tokens) than one for each [`LONG_FUNCTION_LINES_A_BRANCH`] (10) lines, mostly rows of data, read one at a time.

Measured 2026-12-17 (as BaseKnowsDerived): 115, CommonLibraries 57, HCP65-IDE 46 and HCP65 12 (the plan's script,
over every tracked file and before tables were left out, counted 136 over 150 lines). The longest are
[`CBC7Encoder::CompressCell`] (368 lines), [`FatFormat`] (359), [`CRaster65Mesh::Make`] (323) and
[`CIDEIncludes::Optimise`] (317); the emulator's is [`CHCP65EmulatorApp::Setup`] (187). Review.

## LargeClass and ClassCohesion

From the same read of the emulator: [`CHCP65`] is a class of many jobs (the processor, the memory map, the sockets,
breakpoints, watches, profiling, fill mode, contention, the clock). Both checks read a class's member functions
through [`CClassBodies`]: the analysed bodies grouped by their class, a body's class being its name less its own, kept
when the index has a class of that name.

[`CLargeClass`] reports a class of [`LARGE_CLASS_FEWEST_MEMBERS`] (80) bodies or more at its declaration. Its
forwarding line was ForwardingCluster, made a line of this finding rather than a check: the members whose whole body
is `#!text field->Member(...);`, with or without a return ([`CLargeClass::FindForwardedField`]), counted by field, and
the field most forward to named when [`LARGE_CLASS_FEWEST_FORWARDS`] (5) or more do. A field is a name written as one
in the house style ([`CAnalysis::IsFieldName`], which HiddenArgumentMember shares).

[`CClassCohesion`] is LCOM4 (Hitz and Montazeri): a class of [`CLASS_COHESION_FEWEST_MEMBERS`] (40) bodies or more,
its functions by name (overloads are one) joined when they use a field in common or one calls the other (a name and a
`(`, not after `.` or `->`), with union-find ([`SCohesionGraph`]). Left out first: a field more than
[`CLASS_COHESION_HUB_PERCENT`] (15%) of the functions use (the object's core, `#!text mcMPU`), and the functions
starting and ending the object (a name starting `#!text Init`, `#!text Kill`, `#!text Reset`, `#!text Class`,
`#!text Free`, `#!text Save`, `#!text Load`, `#!text Clear`, `#!text Dump` or `#!text Validate`), which use every
field and join every group. A class with [`CLASS_COHESION_FEWEST_GROUPS`] (3) groups or more of
[`CLASS_COHESION_FEWEST_IN_GROUP`] (3) or more, the second largest [`CLASS_COHESION_FEWEST_IN_SECOND`] (5) or more, is
reported, its largest groups named: one job with small trios beside it isn't jobs to split.

Measured 2026-12-17 (as BaseKnowsDerived).  LargeClass: 49, from [`CIDEScript`] (407) down.  [`CHCP65`] has 89, and
its line counts the 8 members forwarding to `#!text mpcMain`, the plan's own count, naming the first
[`LARGE_CLASS_NAMED_FORWARDS`] (6) of them.  Others forward a job whole too: [`CCPP65Builder`] 20 to
`#!text mcProgram`, [`CImage`] 27 to `#!text mcChannels`.

ClassCohesion: 21 (the plan's script 7, with its own reading of the code).  Read by their groups' names, as the
script's were:

- 8 plausible splits: [`CIDEScript`]'s 39 groups, [`CIDECodeModel`]'s edits thread and its queries,
  [`CIDEDebugging`], [`CIDESolutions`], [`CDockManager`]'s theme, [`CCodabase`]'s locks, [`CIRModule`]'s spaces,
  [`CCommand`]'s contexts and keys;
- 7 weak;
- 6 false: one job and a few accessor trios (`#!text AddX`, `#!text NumX`, `#!text GetX` over one collection), as
  [`CKicadSchemFile`] and [`CCPPUnit`] are.

Leaving out a class whose second group has under five takes out those 6 and [`CDockManager`], 14 left.  It does not
find [`CHCP65`], as the plan's script didn't: its jobs share the mode's state.  Review.

## MemberPrefix

The house rules (CommonLibraries' CLAUDE.md: a member's prefix follows its type), with a table read from the code. The
index keeps no types, so [`CMemberPrefix`] reads a field's declaration from its line, as OptionalCollaborator does
([`CMemberPrefix::ReadDeclaration`]): its type's words (less `#!text const`, `#!text static` and the others that don't
change a prefix), the pointers before the name, and the `[]` and a bit-field's width after it. A function pointer, a
reference and fields declared together aren't read.  The prefix is the lower case letters between the `#!text m` and
the first capital ([`CMemberPrefix::ReadPrefix`]).

The letters come first from the integer and float names, built-in and BaseLib's (`#!text uint32` is
`#!text ui`; a one-bit bit-field may be `#!text b`) ([`CMemberPrefix::GetPrimitiveLetters`]), then from the index:
the type's symbol looked for in the field's scope and out from it, an enum `#!text e`, a class by the word it is
defined with ([`CMemberPrefix::GetClassKey`]: `#!text s` a struct, `#!text u` a union, `#!text c` a class). A
typedef's type isn't followed (its name says nothing the index keeps), nor a template's parameter. A class named for a
collection, or deriving from one (Array, List, Set, Map, Queue, Stack, Index, Tree, Pool or Cache a word of its name,
[`CMemberPrefix::IsCollectionName`]), is left out: its prefix says what it holds (`#!text mapc`, `#!text mas`,
`#!text mlc`). A text class ([`CChars`], [`CLargeChars`]) is `#!text sz` or `#!text c`.
[`CMemberPrefix::MakeForms`] makes every prefix the declaration allows, the house's first, which the finding gives.

The first run (2026-12-17) found 238: 138 in `#!text ThirdParty` (Vulkan's `#!text maxImageCount` read as prefix
`#!text ax`) and timsort's `#!text minGallop`, both left out now, by the folder and by the field's class's name (a
`#!text C` or an `#!text S` and a capital, [`CMemberPrefix::IsHouseClassName`]); and others the table didn't cover,
taken in: text classes, unions, an `#!text a` for each dimension, `#!text pa`, UTF-8's and UTF-16's text as
`#!text sz`, and the old `#!text CPointer` as `#!text p`. Measured then over the IDE's and the emulator's solutions:
71, each a prefix the table doesn't allow: `#!text uint32` and `#!text uint16` as `#!text i` (19), small integers as
`#!text c` (a char's letter; 7, as [`CDate`]'s month was), a size as `#!text t` (6), the constant classes'
`#!text mcValue` (7, [`CCTInt`] and its like), a struct pointer as `#!text pc` (3).

The 51 fields the full run then found were renamed (2026-12-18), each to the prefix the finding gives (renames only,
so no layout changes): CommonLibraries' 47 and HCP65's 4, with the IDE's Fix All, solution by solution, then a
whole-word search for what a solution doesn't compile (the Windows and 65C64 [`CDiskFile`]s).  One of them,
[`CImageCelMask`]'s mask, is a field its `Class()` declares, whose name only [`CClass::GetField`] looks up; nothing
writes a field's name. Fix All renamed the old names in every comment and string of the workspace at first: a
finding's fix searched comments whatever Rename's settings said, meant for a parameter, whose search is its own
function's.  Only a parameter's fix does now ([`CIDERename::RenameSymbol`]). MemberPrefix became a Warning after the
renames, as ParameterPrefix did, so a new field's prefix is answered at its commit. A Warning.

## HouseCalls and SupersededCall

The calls the house rules name (CommonLibraries' CLAUDE.md), and those the code itself says are superseded.
[`CHouseCalls`] reads each analysed body's tokens for the table's calls (`gasHouseCalls`)
([`CHouseCalls::MatchCall`]):

- a C function's name followed by `(`, not after `.` or `->`;
- `#!text new` not followed by `(` (a placement new: [`NewMalloc`] runs a constructor where it allocated);
- `#!text delete`.

Neither `#!text new` nor `#!text delete` counts after `#!text operator`.  The house's own functions for them
([`StringCompare`], [`NewMalloc`], [`SafeKill`]) are left out, and so is a file that reaches none of BaseLib's
headers ([`CHouseCalls::ReachesHouse`]): it has nothing else to call.  There is one finding a body and call, at its
first statement, with the count.

Measured 2026-12-17 over the IDE's and the emulator's solutions: 174 functions, every one calling `#!text strcmp`;
there is no `#!text new`, `#!text delete`, `#!text stricmp` or `#!text strcasecmp`.  A sample of eleven read, all
real.  The calls were changed first, then the check made a Warning.  The 351 calls in 84 files call [`StringCompare`]
now, but for one that orders text, kept with a `//noinspection`.  StringCompare compares signed chars, so a byte over
127 sorts before `#!text a`, where `#!text strcmp`'s unsigned order is UTF-8's.  A Warning.

Measured 2026-12-24 over every solution: 22 more functions, 19 of them the HCP65 kernal's, shell's and board test
programs', which the first run didn't read.  Those build BaseLib and reach its headers, so they are checked as any
other code is, and call [`StringCompare`] now: on the W65C816 each program is 370 to 550 bytes bigger for it (the
shell 433), and the kernal's image is the same size.  HCP65's `User/UserDevices.cpp` keeps `#!text strcmp` under a
`//noinspection`: programs that build only Libc65 link it too (the coprocessor template's host, TestHCP65Lib's
programs).

[`CSupersededCall`] looks for the marks a function's own declaration carries ([`CSupersededCall::FindMark`]):

- `#!text [[deprecated]]` before its name;
- or a comment on its line, just above it, or above the declarations grouped with it, saying "use X instead", "do
  not use this" (or "don't", "shouldn't" or "should not"; "this" or "these"), "not for new code" or "superseded by"
  ([`CSupersededCall::IsMark`]);
- else its definition's comment.

It then reports each function calling a marked one, from the index's call places, once.  The caller must be outside
the function's class, and not of the same name: a file class's own `#!text Write` forwards to the file it wraps,
implementing what the comment speaks of.  A mention of `#!text [[deprecated]]` in a comment doesn't count: the
attribute's own warnings, [`CCPPAttributes::WarnDeprecated`], were the first run's false ones.

There is no table of superseded functions mined from the history: mined by name, its 86 candidates were mostly a name
changed in one class while still current in another.  The marks are written by hand instead, one added by the commit
that replaces a function.  Measured: 43, from two comments only:

- [`CMarkupTag::GetAttribute`]'s "Do not use this method.  I can't remember why." (26 calls).  It had a reason after
  all: it gave any attribute's data as text, unchecked, a JSON number's too.  It is gone, its 53 calls in InputLib and
  the IDE calling [`CMarkupTag::GetStringAttribute`];
- [`CFileBasic`]'s Write and Read, "Generally you shouldn't use these.  Use WriteData instead." (17).  Their
  comment now names ReadData for Read.

Review.

## ObjectRules

The object rules (StandardLib's objects): a class holding a `#!text Ptr`, a `#!text Weak` or an object must be an
object.  [`CObjectRules`] reads each field's declaration with MemberPrefix's reader
([`CMemberPrefix::ReadDeclaration`]).  The field holds what only an object may when it is:

- a `#!text Ptr<>` or `#!text Weak<>` by value;
- or a class deriving from [`CEmbeddedObject`] (a [`CObject`], a collection), by value or in an array.  The class is
  found from the field's scope out, as MemberPrefix finds a field's type ([`CSymbolInspection::FindType`]), but
  through typedefs and usings to what they name too ([`CSymbolInspection::FindDeclaredClass`]).

A pointer to an object is a plain pointer and isn't one.  The field's class must derive from [`CEmbeddedObject`] too
([`CSymbolInspection::DerivesFrom`], over [`CCPPIndex::AnyBase`]).  The other half of the rule, an object's
`#!text Ptr` missing from its `#!text Class()`, is ClassFieldsMissing's.

Measured 2026-12-17: five, each the rule broken: [`SFocusTabStops`]'s four (a struct on the stack of
[`CFocus::FindTabStops`]'s caller, holding the components Tab moves between) and [`CKeyGiver`]'s owner (a
`#!text CWindow` held by a class embedded in [`CKeymapPage`]; a plain pointer since 2026-12-23).  The plan
asked for an Error; there are two tiers, so it is a Warning, read first.

## TransientMark

StandardLib's transient objects: the UI is built by code each run and never saved, so each top class of a UI project
calls `#!text Transient()` first in its `#!text Class()`. The classes deriving from it call their base's
`#!text Class()`, so they inherit the mark.

[`CTransientMark`] reads every body, analysed or not, as a chain goes into the libraries ([`CTransientMark::ReadBody`]).
For each `#!text X::Class` body it records whether its tokens hold `#!text Transient (`, and the classes whose
`#!text Class()` it calls (`#!text Base :: Class ( )`, [`CTransientMark::ReadClass`]). A class is transient if it has
the mark or one class of its chain has it, the answer memoised ([`CTransientMark::IsTransient`]). A class with no
`#!text Class()` defined has none.

A UI project is one of the names `gaszTransientMarkProjects` lists; the workspace finds a body's project from its file
([`CWorkspaceIndex::FindProjectOfFile`]). A new program's application project has to be added to the list by
hand. The files looked
at are those under the root ([`CAnalysis::IsAnalysed`]), tests' files included, as no test is an item of a UI project.

An unmarked class is reported at its `#!text Class()` only when no class of a UI project is above it in its chain
([`CTransientMark::HasUIAbove`]): marking the top one marks the rest.

The second half goes with [`CBaseObject::SaveManaged`] and [`CBaseObject::LoadManaged`] refusing a transient object.
A `#!text Save` or `#!text Load` is reported if its class is transient, its body is `#!text { return false; }` and it
takes a `#!text CObjectWriter*` or `#!text CObjectReader*` ([`CTransientMark::IsOverride`]). Its symbol is found by
the body's name, as StubBody finds it. An overloaded name finds no symbol, so a class with a `#!text Save(const char*)`
beside its `#!text Save(CObjectWriter*)` isn't looked at.

Measured 2026-12-20 over HCP65IDE.sln and LogiCim.sln, after the 292 overrides were removed and every top class
marked: no findings.  A Warning.

## InitKillMembers and MemberNotInitialised

The checks of the house's `#!text Init` and `#!text Kill`. [`CLifecycleInspection`] walks the classes with an
`#!text Init` defined in the analysed code ([`CClassBodies`]): their `#!text Init` and `#!text Kill` bodies, every
overload, and the class's own member functions those call, at any depth, by name
([`CLifecycleInspection::FindReached`]); a field is named in a body if a token is its name and the class has a field
of that name.

[`CInitKillMembers`] reads each `#!text Init`'s `#!text mcField.Init(`, in a class with a `#!text Kill`.  It reports:

- a field leaked: one whose type's `#!text Kill` releases something, which nothing `#!text Kill` reaches names.  A
  `#!text Kill` releases something if its body calls a function or deletes ([`CInitKillMembers::IsReleasing`]), or
  if the analysed code has no body for it.  An empty one (`#!text CRectangle`'s) or one only setting fields
  (`#!text CSpinLock`'s) needs no call.  The field type's own `#!text Kill` decides; failing that, the first a base
  declares;
- a field inited twice in `#!text Init`'s own block (block 0, every time it runs), which leaks the first;
- `#!text Kill` killing a field before another whose `#!text Init` was given its address (`#!text mcB.Init(&mcA)`),
  which may still use it.

The plan asked for `#!text Kill` in the reverse of `#!text Init`'s order.  Measured 2026-12-17, that was 98
findings, nearly all independent collections whose order doesn't matter.  So it is narrowed to the order that does
matter, the last rule above.  Measured then: 8.  They are:

- [`CKeyboardKeyList::Init`], which inits `#!text masKeys` while its `#!text Kill` kills `#!text maszKeys` (a leak);
- `#!text COrderedInputChordCriteria`, whose `#!text Kill` only calls its base's;
- two of `#!text CWinRefWindow`'s fields;
- four killed before the field given their address ([`CDurableFile::Kill`], [`CCPPUnit::Kill`]).

Review.

[`CMemberNotInitialised`] lists each class's fields once (the index keeps no list of a class's members): the first
by the class's key, the rest linked by symbol index.  It reports each `#!text Init` whose reach never names one.
[`NewMalloc`] zeroes a heap object's memory, so such a field is zero there.  It holds garbage in an object on the
stack, embedded in one that isn't, or inited again after `#!text Kill`.  Left out
([`CMemberNotInitialised::IsSettable`]):

- a static, a `#!text constexpr`, a constant, a reference, or a field with its own initialiser;
- an array (a buffer its counts guard, as the UART's FIFOs are);
- a `#!text Ptr` or `#!text Weak` (their constructors set them);
- every field of an `#!text Init` that clears the object with `#!text memset`, `#!text memset_fast` or
  `#!text memcpy` given `#!text this`;
- an object another function of the class inits later ([`CMemberNotInitialised::IsInitedLater`]), unless the class's
  `#!text Kill` kills it in its own block, which runs whether that function did or not.

Measured then: 216 at first, 101 with arrays and `#!text Ptr`s left out.  Among them is [`CBaseParser`]'s
`#!text Init`, which is given a logger and doesn't keep it, while `#!text mpcLogger` is used later.  Many were objects
another function inits later (`#!text CDockState`'s `#!text mcTree`), which are left out now.  Review.

## ByValueParameter

Copies where a reference does (Tran: 1.39 times as common in AI code).  [`CByValueParameter`] reads each analysed
definition's parameter list from its text ([`CByValueParameter::InspectBody`]), from the function's name's `(` to its
`)`, over eight lines at most.  A parameter whose type is one word (no pointer, reference, array or template,
`#!text const` dropped) is a copy worth saying if it is a [`CChars`], or a struct (an `#!text S` name) of more than
four fields ([`CClassFields`] counts them).

A `#!text CChars` has no copy constructor, so its copy shares its caller's buffer.  One the body changes is worse
than this check says, and isn't reported.  Changed is assigned, incremented, its address taken, a field of it
assigned, or a member called that doesn't only read ([`CByValueParameter::IsChanged`]).

The structs passed by value here are small (`#!text SIRReference`, one `#!text uint32`; `#!text SInt32Vec2`), so none
has more than four fields.  Measured 2026-12-17: 15, every one a `#!text CChars`: [`CString`]'s nine,
[`CArrayChars`]'s `#!text Add`, [`CDiskFile`]'s `#!text Init` and the rest.  Review.

## NamingConvention and ParameterPrefix

Names beyond members (Naturalize). The table is the code's own usage, read from it group by group, as MemberPrefix's
is. [`CNamingConvention`] derives from [`CMemberPrefix`]: a class's name starts C, a struct's S and an enum's E, by
the keyword its definition is written with ([`CNamingConvention::GetTypeLetter`]), then a capital or a digit
(`#!text S65C64Operand`). A value class may be named S though declared `#!text class`
([`CMemberPrefix::IsValueClass`]: it, every class it derives from and every class derived from it named S, as
BaseLib's `#!text SFloat32Vec3` from `#!text SVec3<float32, float64>`), and its prefix is then `#!text s`. A type is
reported where it is defined, so a `//noinspection` goes there. A Warning.

[`CParameterPrefix`] is the parameters' half, a check of its own as the two have different tiers.  A parameter's
prefix must be one of the forms MemberPrefix gives its type, without the `#!text m`.  The prefix is its lower case
letters before a capital, a digit or `_` ([`CMemberPrefix::ReadLowerPrefix`]).  Its declaration is read from the
`(` or `,` before it, a reference read as the type it refers to.  A parameter with no prefix (`#!text x`,
`#!text index`) isn't looked at.

An axis, `#!text x`, `#!text y` or `#!text z`, read as the prefix stays in the name, capitalised.  `#!text x1` a
float's is `#!text fX1`, and `#!text xStart` an int's `#!text iXStart`, as the house writes `#!text iX1` and
`#!text fX` (25 and 107 of them).  Without it `#!text x1` and `#!text y1` would both be `#!text f1`.

So does any letter with only digits after it, a label ([`CMemberPrefix::IsDigits`]).  Fix All made BaseLib's
`#!text det3x3`'s third row `#!text c1`..`#!text c3` into `#!text f1`..`#!text f3`, and refused its first two, which
would have clashed with it.  They are `#!text fA1`..`#!text fC3` now.

A `#!text char*` may be `#!text pc` as well as `#!text sz` ([`CParameterPrefix::AddOneCharForm`]): one char read or
written through it.  TextParser's opening quote, a Markdown fence's char and the assembler's index register are such;
the renames of ParameterPrefix's findings had made five of them `#!text sz`, and they are `#!text pc` again.  A
finding still names `#!text sz`.  A Warning since 2026-12-17, once its findings were renamed.

Measured 2026-12-17 over the IDE's and the emulator's solutions.  Types: 71 of 2,133 classes, 9 of 1,087 structs and
7 of 420 enums differed; after digits were allowed, 41 findings:

- 33 were BaseLib's value types, which are allowed;
- [`Ptr`], `#!text Weak` and `#!text Void`, the object system's names, are kept with a `//noinspection` saying why;
- `#!text TRISTATE`;
- `#!text timsort` and `#!text timsort_run` were renamed `#!text STimSort` and `#!text STimSortRun` in an anonymous
  namespace.  The file is compiled twice with different fields, which broke the one definition rule (GCC's `-Wodr`
  warning);
- `#!text CCornerEdgesMap` and `#!text TCoprocPointer` were renamed [`SCornerEdgesMap`] and [`CCoprocPointer`].

Parameters: 2,825 of 82,126 with a prefix differ (3.4%), each group as the table has it:

- `#!text p` for a pointer to a value class is `#!text ps` (894, BaseLib's vector maths' `#!text pV`);
- `#!text i` for an unsigned type is `#!text ui` (346);
- `#!text pv` for a byte pointer is `#!text pui` (322);
- `#!text sz` for a [`CChars`] pointer is `#!text psz` (167);
- `#!text arg` for a `#!text void*` is `#!text pv` (98).

All were renamed, most by the IDE's Fix All of the check ([`CIDEFindingFixes::ApplyAll`], the `analyse-fix-all`
check), solution by solution: BaseLib and TestLib 2,284, CommonLibraries' other libraries 485, LogiCim's 76,
ProceduralLib's 6.  The few it refused, as their new names clashed with another name of their function, were renamed
by hand.

## CoChange

The same knowledge written in other text, found from the history rather than the code (ROSE, Zimmermann et al., ICSE
2004: association rules over version history find coupling program analysis can't; Gall et al.'s threshold of five).
[`CChangeHistory`] reads `#!text git log -p -U0` over each repository's last 1,000 commits
([`CChangeHistory::AddLogArguments`]): git's hunk headers name the function each hunk is in, so no history needs
indexing. A hunk that starts, after comments, with a function of its own is that function's, not the header's (a
function added below another, [`CChangeHistory::AddHunk`]); only scoped names count (a file's static functions' names
say nothing of where they are); a commit changing more than 30 functions (a rename, a sweep) pairs none of them.

[`CAnalysis::SetHistory`] takes the repositories and the git runner (GitLib's [`RunGit`]: InspectionLib doesn't link
GitLib); the history is read on the analysis's thread when [`CCoChange`] first asks ([`CAnalysis::GetHistory`]).
`hcp65index` gives the repositories its analysed files are in, the IDE those of its solution's files.
[`CCoChange::IsCoupled`] keeps a pair changed together 5 times or more, in half or more of the commits that changed
the one changed less, both with analysed bodies, neither starting or ending an object ([`CClassCohesion`]'s
lifecycle names), and neither naming the other (a call, or its address taken). The pairs are joined into groups,
each reported once at the function in most of its pairs.

Measured 2026-12-17 over the IDE's and the emulator's solutions (about 1 s of git in a 220 s run): 7 findings. Read:
the debug port's event queues each written into in [`CHCP65DebugPort::Tell`] and reset by hand in
[`CHCP65DebugPort::Watch`]; the emulator's boards in [`CHCP65EmulatorApp::Setup`], `#!text ChangeBoards`, `#!text Run`
and the tick; a build option in [`CBuildPlain::MakeConfiguration`], [`CBuildCommandLine::WriteUsage`] and the build
configurations dialog; the index's tables gathered and printed ([`CCPPIndex::Gather`], [`CCPPIndex::Print`]); Safe
Delete's deletion and its printing. One is the script runner's step table changed with the feature a step drives
(`#!text CIDEScript::RunEditStep` and `#!text CIDEUsages::ShowUsagesPopup`), which is expected. The measure in
Python on the whole of each history first found the same kinds (a command's name in its menu, its script step and its
editor items, since moved to one table). Review.

## FeatureEnvy

The half of a class's shape that [`CClassCohesion`] doesn't judge: Lanza and Marinescu's Feature Envy (2006), a
function that uses more of another class's data than its own. [`CFeatureEnvy::FindUses`] counts a member function's
distinct fields: its own (named alone, through `#!text this`, or one of its class's through another object of it) and
each other object's, by the name before the `->` or `.` (a local, a parameter or a field). Fields are the house's
(`#!text mszName`, [`CAnalysis::IsFieldName`]), so a struct's plain members (`#!text psBody->iLine`) aren't counted:
the house reads structs as data. Marinescu's thresholds, "few" taken as 5 and 3: 5 or more fields of one object
(ATFD), under a third of the fields used its own (LAA), and no more than 3 objects (FDP). It walks the classes through
[`CClassInspection`], as LargeClass and ClassCohesion now do.

Measured 2026-12-17 over the IDE's and the emulator's solutions: 129 findings, 80 of them in CommonLibraries (the
compiler's parser and binder reading a function's or a class's record). Read: [`CBuildConfiguration::SetOwnOption`]
sets six of [`CCPPCompileOptions`]'s fields and none of its own class's; `#!text CIR65Selector::Operand` reads its back
end's places and deferred operand. Both are Feature Envy by the definition, though the second is a part of its back
end by design. Review.

## Slips and unsafe buffers

The slips and the unsafe buffer calls the analysers of others find (clang-tidy's `#!text bugprone-*`, PVS-Studio's
V501 and V512, the MS linter's C6281 and C6386, IntelliJ's "constant conditions"), which the emulator's review found
by hand.  Each is a [`CBodyPattern`]: the analysed bodies' tokens walked one at a time
([`CBodyPattern::InspectToken`], or [`CBodyPattern::InspectBody`] for the whole body), with no tree.

An operand is found in the tokens: back from its last token over brackets, members and prefix operators to the first
([`CBodyPattern::FindOperandStart`]), and forward again ([`CBodyPattern::FindOperandEnd`]).  An operator is binary
only after an operand's end ([`CBodyPattern::GetRank`] gives C++'s precedence).  A `)` ends an operand only if it
doesn't end a C cast ([`CBodyPattern::IsCastClose`]: its `(` isn't a call's, it holds only a type's words, and an
operand follows).  So `#!text (T*)&x == p` takes `&` as an address, not as a bitwise and.

Operands are compared token for token ([`CBodyPattern::IsSame`]).  A finding is made once a statement, at the
innermost statement holding the token, and not in code an `#if` may change.

The slips: SelfAssignment, RedundantExpression, IdenticalBranches, AssignmentInCondition, BitwiseLogicalMix,
SimplifyBooleanReturn, NoEffectStatement and SuspiciousMemset. The unsafe buffers: UnboundedFormat (a copy of a
string literal, or a literal format with no `%s`, is bounded by what it is given and isn't reported), TerminatorRoom,
AllocationSizeArithmetic (a factor counts as a constant when it is a literal, a `sizeof` or a capitals name; a factor
in an if's, a while's or an assert's condition anywhere in the function counts as tested) and SizeofPointer (a pointer
known by the house's prefix, as the index's tokens don't carry types).

Measured 2026-12-17 over the IDE's and the emulator's solutions:

- SelfAssignment 1: [`SVec4`]'s constructor from a three part vector and a `#!text w`, setting `#!text w = w`, the
  member left unset;
- RedundantExpression 1: `#!text bInSpecifier || bInSpecifier` in RedirectPrintf (`#!text bInUnformatted` was
  meant);
- IdenticalBranches 1: TextParser's integer suffix (the `#!text mbOutsideText` branch and its else read the same);
- BitwiseLogicalMix, AssignmentInCondition, NoEffectStatement, SuspiciousMemset, TerminatorRoom and SizeofPointer:
  none;
- SimplifyBooleanReturn 121, all real, of the `#!text if (...) { return false; } return true;` form;
- UnboundedFormat 27, all real: `#!text strcpy` of a parameter into a fixed field, `#!text sprintf` with `%s`;
- AllocationSizeArithmetic 10: the image readers' and the oscilloscope's width times height.  Those are real by the
  definition, though the image readers bound the size where they read the header, in another function (PNGReader's
  `#!text PNG_MAX_PIXELS`), which the check doesn't follow.

Earlier forms gave more.  Before the casts were known, BitwiseLogicalMix gave 9, and every one was
`#!text (T*)&x`.  Before NaN tests were allowed, RedundantExpression gave 10, 8 of them `#!text f != f`.  Before
declarations were known, NoEffectStatement gave 215, all `#!text T** pp;`.  Review.

The other slips: StubBody, ShadowedName, CheckAfterUse, IntegerDivisionToFloat, UnnecessaryCast, RedundantCondition
and SwappedArguments, and over the tests' files TautologicalAssert and TestWithoutAssert.  The index knows more than
the tokens for some:

- StubBody and TestWithoutAssert find a body's function by its name ([`CAnalysis::FindBodyFunctions`]: virtual,
  overridden, its address taken, its parameters);
- ShadowedName and SwappedArguments read the functions' parameters' names from the index's parameters (only a
  definition's have their function).

A body's tokens are the preprocessor's, so the checks read the macros' expansions:

- TestLib's Assert macros are calls of `#!text PrivateAssert...` there: `#!text AssertTrue(a)` is
  `#!text Validate(PrivateAssertBool(true, a, ...))`;
- `#!text BeginTests` is `#!text PrivateBeginTests`;
- `#!text SafeKill(p)` is `#!text if (p) { p->Kill(); free(p); p = __null; }`.

A test is what a suite's runner calls between BeginTests and TestStatistics, taking no parameters; a function named
`#!text Test...` that only a test calls is a helper.  IntegerDivisionToFloat reads types from the house's prefixes,
as the tokens carry none.

Measured 2026-12-17 over the two solutions:

- StubBody 30.  About 12 are placeholders: WinHCP65Screen's six empty drawing functions on Windows, [`CXMLFile`]'s
  `#!text Write` returning false, [`CTextRun`]'s `#!text Load`, FatDebug's `#!text PrintBiosParameterBlock`.  The
  rest are hooks left empty on purpose (StandardLib's `#!text LogObjectAllocation`, LeakDetector's) and constant
  answers (`#!text IsNative`);
- RedundantCondition 1, a real bug: [`CImage`]'s colour order tests one condition for `#!text CCO_GBR`,
  `#!text CCO_RBG` and `#!text CCO_GRB`, so the last two were never returned.  It was fixed, with the three slips, in
  CommonLibraries' a33eebcb0;
- TestWithoutAssert 1, a timing helper the runner calls;
- CheckAfterUse, ShadowedName, IntegerDivisionToFloat, UnnecessaryCast, SwappedArguments and TautologicalAssert:
  none.  The house declares its locals at a body's top, and its names say their types.

CheckAfterUse reads an if's test, not a while's: a loop moves its pointer, and the test guards its later turns (its
last three findings were such).

Earlier forms gave more:

- before the macros' expansions were known, TautologicalAssert gave 74 (a test's own `#!text AssertTemplate`, which
  computes its actual) and TestWithoutAssert 832;
- before a declaration had to start a statement, ShadowedName gave 168 (`#!text x * fInv;` read as `#!text T* p;`);
- before SafeKill's `#!text p = __null` was read, CheckAfterUse gave 104;
- before arguments had to be one object's and house-named, SwappedArguments gave 17 (MD5's rotated
  `#!text a, b, c, d`).

Review.

## IntegerWidth

The compiler warns of what is right where an int is 32 bits and wrong with the W65C816's 16 bit one
([`CCPPWarnings`]):

- a constant that doesn't fit;
- arithmetic widened after it may have wrapped;
- a shift by the width or more;
- a loop counter narrower than its bound;
- a comparison always true or false.

A build gave them all.  The IDE's check, as you type, and the Analyse command gave only the comparison.  The others
were the front end's, which writes the IR, and the check never writes IR.

They are the type checker's now ([`CCPP65TypeChecker`], and [`CCPPCheck::WarnInitialiser`] for an initialiser or a
return), so the build and the check give the same.  They are given only for a target other than the host's
([`CCPPWarnings::IsChecked`]): an HCP65 one, whose int is 16 bits.  The command checks the chosen configuration only,
so that is an HCP65 configuration (the compiler's [diagnostics](../../compiler/reference/diagnostics.md) page has the
test).  A product made narrow and converted wide (NarrowMultiply) stays the build's: it needs the optimiser's value
ranges.

The index keeps no unit's check, so the warnings are taken as each unit is gathered ([`CIntegerWidth::CheckUnit`], one
of [`CUnitInspections`]) and kept as its findings; [`CIntegerWidth`] reports them, with the compiler's wording, as
Review.  One made in a macro's body is placed where the macro was used, as the compiler's "at" says, so a header's
macro is reported in each unit that uses it, not skipped with the header the first unit indexed.

Measured 2026-12-18, `hcp65index -analyse -config "Release|HCP65C816"` over HCP65ModPlay.sln (Release x64): 53, the
same places as the 54 warnings `hcp65build` prints for that build but one, a macro's body in VirtualTexture.h the
build names both there and where it was used.  43 are loop counters (an `int` counted up to a 32 bit [`size`], as
`#!text NumElements` returns), 10 products widened (MOD_NOTE_SIZE times a count).  Each is true of 16 bit
code; whether a count ever passes 32,767 is the reader's to say, so it stays Review.  The IDE's and the emulator's
solutions in their host configurations: none.

## Checks within a function

These checks read a control-flow graph over the typed syntax tree, rather than over the IR's blocks, which host code
never has (it is only checked), and whose places are the lowered code's.  [`CFlowGraph`] makes a body's blocks: block
0 the entry, 1 the exit; an element a whole expression statement, a declarator, a condition, a for's increment, a
return; edges for if, the loops, switch and its cases, break, continue, return, goto and its label, and a try's
handlers, reached from where the try starts and ends.  `&&`, `||` and `?:` aren't split.  A block ending in an if's or
a loop's condition names it and its true and false successors.  A body with a statement the parser skipped isn't
checked.

[`CFlowAnalysis`] is Møller and Schwartzbach's lattice of sets, its own words of bits for each block, since BaseLib's
[`CArrayBit`] has no union or intersection.  Solve runs a worklist to the fixed point.  Report runs each reached block
once more, for the check to report from; a block nothing reaches is never run.  A derived check gives the entry's
state, what an element does, the end of the body, and what a condition's way out says (`Edge`).  A backward one
(liveness) starts at the exit and goes against the edges, each block's elements last first, and reports only from
blocks the entry reaches.

[`CLocalFlow`] gives its bits to a function's locals: the declarators of the body (not a lambda's) whose symbol is a
variable, not static, extern or thread_local, and the parameters, for a flow that keeps them.  What a local is (a
scalar, a class, an array, a reference) is read from its declaration, typedefs followed.  The index's check isn't
kept, so no expression's type is there by the time the unit is gathered.

The flows run on each unit as it is gathered ([`CUnitInspections::CheckFunction`]), over each function the unit
defines in a file not indexed before.  Their findings are kept in the index, as IntegerWidth's are.

UninitialisedLocal (Review): a scalar local declared with no initialiser and read on a path that never set it, found
once at its first such read.  Assigning it, taking its address, or passing it to a reference that isn't const (in
the declaration the call resolved to; one not resolved is taken to set it) sets it.  A read in the right of `&&` or
`||`, or in an arm of `?:`, isn't reported: what decides whether it runs often sets the local first (`i == 0 || f <
fMin`).

A local set under a condition and read under it again is set where it is read.  GCC's `-Wmaybe-uninitialized` weighs a
use's guard against its definitions' guards.  This is the simpler form of that, ESP's property simulation (Das, Lerner
and Seigle, PLDI 2002): the facts kept apart for each value of a few conditions.

[`CFlowConditions`] splits a function's conditions at `!`, `&&` and `||` into atoms ([`SFlowAtom`]).  An atom is a
local tested for not 0 (`if (b)`, `p != NULL`), or compared with a literal or an enumerator (`x == 0`,
`e != T_True`, `f > 64`).  `!=`, `>=` and `<=` are `==`, `<` and `>` negated, so `if (x == 0)` and `if (x != 0)` are
one atom.  Its local must be a scalar no address, reference or lambda reaches ([`CLocalFlow::FindConditionLocals`]),
and not a counter (stepped with `++` or `+=`).

It keeps the atoms that two conditions or more make, or whose local a literal is assigned to (a flag:
`bFound = false; ... bFound = true;`), at most [`LOCAL_FLOW_CONDITIONS`] of them (3), the first in the body first.
The state is then 2^K worlds for K atoms, each the check's bits and a bit for whether a path is in it, so
[`CFlowAnalysis`]'s union and Solve are unchanged:

- a condition's way out drops the worlds it contradicts;
- a write to an atom's local forgets the atom, joining each pair of worlds that differ only in it;
- a literal written works the atom out (`b = true`, `x = 0` for `x == 0`), moving every world to the atom's value.

[`CLocalFlow`] gives the check each world a path is in as though it were the state (`Walk`, `EntryWorld`,
`EdgeWorld`, `EndWorld`), so a check doesn't change for it.  Only a may flow forward has worlds: an empty one, all 0,
is nothing on every path, which union wants and intersection doesn't.

Measured 2026-12-18 over the IDE's and the emulator's solutions (Release x64): 41 to 22.  The 19 gone are a condition
repeated (SNESControllerDraw's `fUnit > 64`, HCP65KernalBuilder's and IDETemplateInterface's `bResult`,
FontReader's `tResult == TRITRUE`) or a flag (FatDebug's `bFirst`).  Many are a flag the code sets with a literal
before a call that may set it (`psBreakpoint = NULL`, `tReturn = TRIERROR`, `psRecord = NULL`, then `if (... !=
NULL)`); each one read was so.  The 22 left:

- MeshUnwrap's 14: a loop that must run once, inside one whose test already said so, and a first pass a sentinel marks
  (`fBestArea < 0`).  They need values, and are left;
- two conditions one implies, worked out from values: ModPlayer's 2 (`bLeft = (iLeft != 0) || !bRight`, so one of
  the two holds) and MeshBoxEditor's 2 (set under `bLeftRight`, read under `bFrontBack`, both from
  `miZSegments > 1`);
- TextParser's, CPPGlobals' and ChangeHistory's: a field's, a call's and a loop's value;
- `TestLib/Assert.cpp`'s, which is so.

It costs a fifth more in the checks within a function (callgrind, over TestBaseLib.sln: 1.405 G instructions to
1.681 G), a tenth of a second of that solution's 95 s run.  Four conditions found no more than three.

KillPaths (Review) follows a local object the house's way: a class with a member Kill, its own or a base's.  It
reports a local:

- Init on a path to a return or the end of the function, and not Killed;
- Killed twice on a path;
- used after its Kill.

A local passed, bound, assigned, returned or whose address is taken is handed on, and isn't followed further.  A
member function whose name ends in Kill (`CreateAndKill`, `DumpKill`) Kills it, but not a question (`CanKill`).  A call through what its Init returns
(`sz.Init()->...`) is its call.  A Read or Load of one that isn't Init Inits it (`ReadString`).  An Init whose result
is tested (`if (!o.Init()) return false;`, `ReturnOnFalse(o.Init())`) or asserted (`AssertFalse(o.Init())`) leaves
nothing to Kill on the way it failed, nor does a Read that was to Init it.  `Fake` and `_Init` make a Killed one ready
and leave nothing to Kill.

A member function written in its class, or one of the class's it calls, may Init or Kill the object's members
([`CKillPathsFlow::Readies`]): a test's store has an `Open` that makes a Killed one ready, and a `Close` or a `Crash` that
ends it.  The local isn't followed after either.

A class with a destructor, its own or a base's (a CObject on the stack), cleans itself up, so one left Init isn't
reported ([`CKillPathsFlow::CleansItself`]).  What a test asserts of a local after its Kill is what the Kill leaves,
not a use, and a member set after it fills the local again by hand.

A class whose Kill is `{}` (a rectangle's) isn't followed.  Its Kill is found in the class, or outside it in the
unit's tokens (a header's template's body isn't parsed), once a unit.

It follows the same conditions as UninitialisedLocal: a local Init under `#!text if (iUses > 0)` and Killed under it
again, or with a flag set beside its Init, isn't left Init.  That took it from 75 to 71 over the IDE's and the
emulator's solutions.  The 4 gone were two flags, a name tested before a return and a path that couldn't be taken.

DeadStore (a Warning) reports a value stored to a scalar local, by `=` or an initialiser, that no path from it reads:
each path sets the local again or leaves first (liveness, backward).  An assignment nested in an expression
(`if ((e = F()) != 0)`) isn't reported, nor is a literal or an enumerator stored (a reset: 0, NULL, false), nor a
local whose address is taken, that is passed to a reference a call may set, or that a lambda names.

Measured 2026-12-18 over the IDE's and the emulator's solutions (4,767 files, Release x64): UninitialisedLocal 41,
KillPaths 75 (64 leaving at a return, 4 at the end, 5 used after a Kill, 2 Killed twice).  There was no cost to be
seen: 840 s of processor time against 825 s without them, back to back.

KillPaths was 164 before a Kill in a name, a tested Init, a Read and empty Kills were followed: 58 were
[`CInt32Rect`]'s, whose Kill is `{}`.  Of what is left:

- most is a leak on an error path (FatDebug's [`RETURN_ON_FAT_FAILURE`], a [`CTextParser`]'s positions, a
  [`CXMLFile`]);
- one is a use after a Kill: `InputDevicesReader.cpp`'s log line reads the string it just killed;
- [`CHuffmanDecoder`]'s 11 lose nothing (its Kill zeroes a count);
- the rest, and most of UninitialisedLocal's, are two conditions alike: a local set under `bFirst` and read under
  `!bFirst`, or Init under `uiUses == 0` and used under `uiUses > 0`.  MeshUnwrap's 14 are these.

UninitialisedLocal's real ones are few: `TestLib/Assert.cpp`'s `bResult` is unset if neither text has a line.  Both
stay Review.

DeadStore: 25, and each of a sample of 7 is so: a result never tested (`GuidClass.cpp`'s and `NamedIndexedData.cpp`'s
`bResult`, `CalculatorParser.cpp`'s `tResult`), a pointer got twice, a value worked out and never used
(`IDECodeModel.cpp`'s `uiLength`, which g++ warns of too).  It is a Warning since 2026-12-18, the 25 answered first:

- 4 results are now tested: [`CGuidClass::Init(char8*)`]'s, [`CIndexTreeFile::InitRoot`]'s `Write`, and
  [`CNamedIndexedData`]'s two second `Get`s;
- 18 stores were taken out;
- 3 are kept with a reason: `BC7.cpp`'s best error so far, in two modes, as each mode before them keeps it;
  `IROptimiserCounters.cpp`'s phi got again after `AddPhi`, so it never points at freed memory.

Then 0.

SwallowedError and IgnoredResult (Review) are rules mined from the callers (Engler's deviant behaviour: a belief held
in N of M places, the few breaking it reported), not flows.  [`CCallOutcomes`] reads every body of the index once,
as [`CUnusedResult`] does.  It sorts each call statement, and each if whose condition is a call or its `!`, as:

- ignored;
- failed and returning false (`if (!F(...)) return false;`, or a block ending so);
- failed and returning true;
- failed and doing something else;
- or tested that it worked.

They are counted by the function each call resolved to.  The bodies keep tokens, not what a name resolved to, but the
index keeps each call's name as a [`CPPUT_Call`] usage.  So [`CCallOutcomes::Resolve`] joins a call to the usages of
its name inside its statement's span (the index's calls sorted by place, [`CCallOutcomes::AddPlaces`]).  When the
statement calls two functions of the name (`#!text if (a.Read()) b.Read();`), it takes the one in its order.  The
parser's `Accept(token)` and a visitor's `Accept(this)` are two rules now.

A call the index didn't resolve is counted by its name and argument count (`#!text F/1`), with the others of its
name.  Those are:

- a call in a macro's body (indexed at the `#define`, not the use: [`M_Pointer`]'s, [`SafeFree`]'s);
- one in a template no instance resolved;
- one of the C library;
- one in code the configuration doesn't compile (Windows');
- the statements calling two functions of the name that can't be told apart.

[`CCallOutcomeInspection`] reports each site breaking its function's rule in the code analysed.  SwallowedError's rule
needs three failures returning false at least, at most one in four returning true, and as few ifs testing that the
call worked.  A question (`Contains`, `Exists`, `ClipToCanvas`) is tested both ways or its failures return true, and
its false isn't an error.  Done first within a function alone (a bool function whose failed calls return false but
one), it found 24, nearly all questions; mined, 1.  IgnoredResult's rule needs ten tests at least (raised from five)
and at most one ignored in nine (Amann: mined rules need high support).

Measured 2026-12-18 over the IDE's and the emulator's solutions (Release x64):

- SwallowedError 1: `RLEBitmapDecoder`'s pad byte, whose failed read returns true;
- IgnoredResult 10, about four of them real: `FileWriter::WriteString` ignores `WriteSize` and returns true, two
  `ReadData` calls are unchecked, [`CWinRefCanvas::CopyCanvas`] calls `IsLent()` for nothing.  The rest are names
  shared (the data orderer's `Get` and `HasKey`, a visitor's `Accept`).

Both are Review: a mined rule is shown to the user before it is enforced, since the majority it is mined from is the
agents' habit.  With ten tests, not five: 9, the four real ones kept and the data orderer's `HasKey` gone.  The names
shared stayed, as a shared name has many callers (the parser's `Accept`, 63 tests of 65): only what a call resolved to
tells them apart, which the bodies don't keep.  The four real ones were fixed the same day, which left 5.

Counted by the function each call resolved to (2026-12-18, Release x64, the IDE's and the emulator's solutions): of
the analysed code's 92,166 call sites, 86,964 resolve to one function, 84 to more than one and 5,118 to none.  Most of
those are field declarations' [`M_Pointer`] and the like, and the C library's.  IgnoredResult went from 5 to 4: the
data orderer's `Get` and a visitor's `Accept(this)` are gone, both names shared, and `WinRefScreen`'s frame hash
written unchecked is found (12 of [`CFileBasic::WriteData`]'s 13 calls test it). SwallowedError 1.  The join costs
3.8 MB (236,810 calls' places) and 161 million instructions over TestBaseLib.sln for the two checks (359 to 520 million,
callgrind).

A virtual function's calls are counted with its whole family's, the base's and every override's, under the family's
lowest symbol ([`CCallOutcomes::FindFamily`], through [`CCPPIndex::FindOverrides`]).  A caller through the base can't
tell which body runs, so the rule is the family's.  Over the IDE's and the emulator's solutions the findings are the
same counted either way: IgnoredResult 3, as `WinRefScreen`'s hash had been fixed since, and SwallowedError 1.  The
two checks cost 4.7% more over TestBaseLib.sln (1,034 to 1,082 million
instructions, callgrind, Release x64).

UnguardedParameter (Review) is Infer Pulse's manifest rule: a use with no test first is latent, and reported only
where a caller passes the value that breaks it.

- [`CUnguardedParameterFlow`] follows a function's pointer and integer parameters (not a float's) in a may flow:
  untested at the entry, until a condition naming one, an assignment or `&` ends it.  It keeps each one's first
  dereference (`*p`, `p->m`, `p[i]`) or division by it (`/`, `%`) as a latent finding of the unit.
- [`CUnguardedParameterFlow::FindPasses`] keeps each call passing NULL or 0 to a function the pass resolved it to.

Both are keyed by the function's first declaration's place and its parameter count
([`CUnguardedParameterFlow::FunctionKey`]), which every unit sees alike.  They are kept as findings whose text is the
key and what was found.  [`CUnguardedParameter`] matches them in the index: its [`CInspection::AddUnitFinding`],
which [`CUnitInspections::ReportFindings`] gives each unit finding to, reports a use some call passes NULL (a
pointer's) or 0 (an integer's).

Keyed by the called name and argument count, as [`CCallOutcomes`] keys calls, it found 465 over the IDE's and the
emulator's solutions, nearly all an `Init(NULL)` of one class matched to another's `Init`.  Keyed by declaration, it
found 17.  Most of those were used inside a condition on another parameter (`if (bTextured)` round `psUVs[i]`,
`if (ppcBegin)` round `*ppcEnd`, a loop to `uiLength` round `puiBytes[i]`), which the calls passing NULL pass false
or 0.  A flow that merges paths can't tell them apart, so a use another parameter's condition controls (an if's
branches, a loop's body, the right of `&&` and `||`, a `?:`'s arms) isn't kept.

A name assigned from parameters stands for them in a condition: `if (mpcImage)` after `mpcImage = pcImage` tests
`pcImage`.  Measured 2026-12-18 (Release x64): 0.  The code here was written against its callers; the check is for
code that wasn't.

UnboundedIndex (Review) needs no flow for the loop form, the one Nogueira's 60% counts first: a for loop's head is the
bound ([`SUnboundedLoop`]: the counter, what bounds it, whether that takes something off, the start and the step).
[`CUnboundedIndex`] reports, in a loop counting up:

- `i - k` where the start is below k, which is before any array's start;
- `i + k` only where the condition counts the array itself (`i < a.NumElements()` round `a[i + 1]` or
  `a.Get(i + 1)`, a member function whose name starts Get), the bound takes nothing off, and the step is k or less.

An array one longer than its loop's bound is the house's way (`aiOffsets[i + 1]`, a sentinel's;
`aszArguments[i + 1]`, a copy shifted by one; a string's terminator).  A condition naming the counter round the
access, or before it in the body (`if (i == 0) return true;`), tests it, and `&a[i + 1]` reads nothing.

Reported first for any array, it found 51 over the IDE's and the emulator's solutions, nearly all of those.  Once
the condition had to count the array, it found 27, most of them pairs and triples (`i += 2` reading `i + 1`, within
the record).  With the step, and only Get calls (`InsertAt(x, i + 1)` writes at the end, which is allowed), it found
2.  Neither is a fault: [`CModSong::GetSample`] counts from 1, and `IDESymbolInfo.cpp`'s `i - 1` is under a condition
that implies `i > 0`.

## On a change's lines

The findings a change must answer, a handful, not the thousands a whole run lists.
`hcp65index -analyse -changed <commit>` takes the diff of the working tree against the commit, in the repository the
first solution is in.  It runs `git diff -U0` with `--ignore-space-change` (`-b`), and
`git ls-files --others --exclude-standard` for the files git doesn't track, which are changed whole.

[`CChangedLines`] reads the diff: each file's `+++ b/` path and its hunks' new lines.  A hunk that only removes
touches the line above it, and a deleted file touches none.  Paths are made absolute with the platform's separators
and compared with letters' case aside on Windows, so a finding's file, relative or absolute, finds its lines.

[`CAnalysis::SetChanged`] gives them to the run.  Every check still runs over every file: the unused checks and the
duplicates need the whole solution to judge one line.  [`CAnalysis::Print`] shows only the findings on changed lines,
then says how many.

The diff ignores changes in the amount of white space (`-b`).  House style aligns a block's declarations in one tab
column, so a longer type added to a block realigns every line of it.  Without `-b` the first background run showed an
old CMapStringInt in such a block as new code.

Measured 2026-12-14 (Release x64): `-changed HEAD` over HCP65IDE.sln and LogiCim.sln, with this work uncommitted, took
6 min 7 s and 7.7 GB, as a whole run does, and gave 20 findings on the changed lines, which the commits answered (a
third copy of [`CAnalysis::FindInnermostStatement`], messages built twice, a FindStringInList test written out 22
times that became [`IsStringInList`]). One wasn't the change's: DuplicatedCode counts a usage text's printf lines as
copies, and a line added inside such a run is shown.

The git hook (CommonLibraries' `analysis_hook.py`) runs it on each commit in the background, so a commit doesn't wait
six minutes.  It runs `-changed <commit>~1..<commit>` (a range: the commit's lines, no untracked files), with
`-repository` the committing repository and `-root` the folder above the checkouts.

The hook chooses the solutions (`choose_solutions`) from the C++ files the commits change and the files each solution's
projects list:

- The usual solutions are the IDE's and LogiCim's, and SFT65's own for SFT65.  They are read, all of them, if they have
  any of the files, since what one doesn't use another may.
- While files are left, the solution with the most of them is added, up to four; of those with as many, the smallest,
  which for a library is its own test suite.
- A commit whose files the usual solutions don't have is read in the others alone, so a driver's run is short.

A file in none of the solutions read, and one that didn't parse, are listed at the end of the run's file as not
analysed, and the count `status` prints says so: "0 findings" on them would mislead.  A run in which 50 units or more
didn't parse is given a warning too (a Linux configuration always has 8, Windows' own).

`analysis_hook.py all` is the whole run, by hand: every solution git tracks but test data and templates, with no
`-changed`.  Its counts, and those of a run over other than the usual solutions, are kept apart from the usual ones',
so each `last run` compares runs over the same code.

Runs take a lock in `../CodeAnalysis` and run a copy of `hcp65index` there, so the next build of it isn't blocked.
A run that gets the lock takes every commit of its repository waiting with it, from the earliest's parent to the
latest, and the others' files point to its.  The files read are the working tree's, not the commit's: a line another
session has changed since is a few out, which a reader sees at once.

The findings are in `.git/analysis`, the last 20 kept.  The next commit prints the count of each run finished since
the last (once each, `reported.list`), which is how the committing session hears of them.

## Threads

The run is made on Analyse Solution's own thread ([`CIDECodeModel::StartAnalysis`]), with the index held shared, so
the window goes on working beside it ([While it runs](../analysis.md#while-it-runs)); Analyse Solution waits first for
the index to be made and for the open files' edits to be in it, and [`CIDECodeModel::CancelAnalysis`] stops it.

## What isn't done

- IncludeHygiene's other half (a thing reached through another header's #include, IWYU's "include what you use") isn't
  reported, as Optimise #includes doesn't add those #includes.
- IncludeHygiene reads the code as one configuration compiles it, so on Linux it reports an #include that only
  Windows' code uses, and Optimise #includes removes it.  Such an #include needs a `noinspection` comment above it.
- Suppress in the Inspection Results tab doesn't write the comment above an #include: it is dim there, and the comment
  is typed.
- UninitialisedLocal follows a few conditions over locals, not a field's, a call's or a value worked out (a
  loop that must run once, a sentinel's first pass: `fBestArea < 0`), nor more than [`LOCAL_FLOW_CONDITIONS`] of them
  in a function.  A callee isn't summarised: what a call does to a local passed to it is read from its parameter's
  declaration only.  UnboundedIndex sees for loops counting up only, not while loops or ones counting down, and not an
  index worked out before its use (`#!text j = i + 1; a[j]`).  UnguardedParameter matches a call to an overload by its
  parameter count, so two overloads of one name with as many parameters share their callers; a use under an early
  return on another parameter (`#!text if (!bTextured) return;`) is still kept, as only branches and loop bodies are
  seen as controlled.  SwallowedError's and IgnoredResult's rules are by the function a call resolved to, so an
  override and the function it overrides are two rules (their keys differ), and a call the index didn't resolve (about
  6 in 100) is counted by its name.
- The thread checks: a lock held by a caller isn't seen in its callee (the locks are a function's own); order is taken
  in order of line, so a loop isn't seen (a write above a start in a loop reads as before it), and a thread is its
  name, not its object; a record handed to a thread isn't followed; a virtual's call reaches every override it has
  (four or fewer), so a path may go through one the object never is, and one with more reaches none, which then read
  as the window's; a function given away by its address (a callback) is the window's; of the calls a template makes
  that the index joins for every class, only the object allocators' Init are read.  Locks are fields, so two
  objects of a class are one lock.
- DuplicatedCode's groups ranked in the Duplicates tool window: the Inspection Results tab lists them.
- A check has no options, such as how long a function may be.
- The checks run only when the command is, not as you type or on each uncommitted change.  That is meant: a run finds
  them all, and many of the checks need the whole solution to judge one line.
- The tab keeps one run: Analyse Scope's or Run Check by Name's findings take the place of the last.  A scope makes no
  run shorter ([`CIDEBuilding::KeepScopeFindings`] takes the others' findings out at its end), and the suppressed counts
  are the whole solution's.
- Export writes the tree as text, not as XML, SARIF or HTML: nothing reads those here.
- A finding fixed by hand is marked as changed, not resolved, until the next run: nothing is checked again as a file is
  edited.  A file changed outside the IDE leaves its findings' places as the run had them.
- Suppress works on one finding at a time, not on a file's or a folder's row: a comment is a claim that somebody looked
  at that finding.  It doesn't ask for a reason, which is typed after the name.  It can't reach a finding that is in no
  declaration or statement, as a comment has nothing there to apply to, and the status line says so.
- Settings' Inspections page changes the root's `.inspections` file only, and only names the others.

## Checks

TestInspectionLib tests the run and each check on indexed text.  Every check names places alike
([`CAnalysis::AppendPlace`], [`CAnalysis::AppendOtherPlaces`], [`CAnalysis::ComparePlaces`]): DuplicatedCode found the
second check's copy of the first's.  The IDE's checks `analyse`, `analyse-last-run`, `analyse-duplicated` and
`analyse-edited` (building) run the command on a copy of `Checks/Input/Analysis`: its findings, a suppression, a last
run's counts read from the file, a copied body and an edit that makes it differ, and a comment typed and not yet
saved.  `analyse-fix`, `analyse-fix-all`, `analyse-fix-all-members` and `analyse-fix-menu` apply findings' fixes, one
at a time, all of one check, and from the tab's menu; the tab's own checks are `inspections-tree`, `inspections-none`,
`inspections-step`, `inspections-resolved`, `inspections-edited`, `inspections-fix-undone`, `inspections-outside`,
`inspections-exclude`, `inspections-group`, `inspections-finding`,
`inspections-suppress` with its two others, `inspections-report` with its three, `inspections-profile`,
`inspections-disable` and `inspections-settings`.  `analyse-unlisted-header` reads the includes of a header no project
lists; `analyse-running`, `analyse-cancel`, `analyse-edit-waits`, `analyse-edit-cancel`, `analyse-extend-selection`
and `analyse-reindex-cancels` check the run on its thread: the IDE going on beside it, Cancel, an edit waiting for it
or cancelling it, and indexing everything again cancelling it.
