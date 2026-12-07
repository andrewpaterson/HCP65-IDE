# Analysis

Analyse Solution (Build > Analyse Solution, and `hcp65index -analyse` on the command line) runs checks over a whole
solution and lists what they find in the Build tab, as a build lists its warnings.  Its purpose is the code an agent
writes that needs fixing or cleaning up: what is dead, repeated, superseded or speculative.  What the user sees is on
[Analysing a Solution](../analysis.md).  This page is how it is built.  The plan it is built from, with its
measurements, its questions and the order the checks come in, is [`HCP65IDE/AnalysisPlan.txt`].

## The parts

| Part | Is |
|---|---|
| InspectionLib (`HCP65-IDE/Libraries/InspectionLib`) | The checks and their run.  It depends on CppCompilerLib's index and BaseLib only (AnalysisPlan.txt question 1), so the IDE, `hcp65index` and the inspections to come share it. |
| [`CInspection`] | A check: its name (the one a `//noinspection` comment gives), its tier, and [`CInspection::Inspect`], which adds its findings to the run. |
| [`CAnalysis`] | One run: every check over an index ([`CAnalysis::Run`]), its findings in the files under a root, those a comment suppresses taken out, printed with a summary ([`CAnalysis::Print`]). |
| [`CUnusedStaticFunction`] | The first check. |
| [`CIDECodeModel::Analyse`] | The run in the IDE, with the index locked and the units that didn't parse added. |
| [`CIDEBuilding::Analyse`] | The Build.Analyse command: it waits for the index to be up to date, then writes the run to the Build tab. |
| `hcp65index -analyse` | The same run from the command line, after indexing the solutions cold. |
| [`CWorkspaceIndex::GetUnparsedUnits`] | The units whose last parse had errors, for the summary. |

## The run

What is analysed is the open solutions' files under the repository the first solution is in, or under its folder if
it isn't in a repository (question 11, 2026-12-07).  On the command line `-root` can name another folder.  The index
is the code model's, in the chosen build configuration only (question 6).  A finding's file must be under the root,
so system headers and other repositories' code are left out.

Each check adds its findings.  They are sorted by file, line, column and check, because the index's order differs
from run to run, and then the suppressed ones are taken out.  The rest are printed Warnings first, then Review:

```text
<file>:<line>:<column>: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).
```

A Review finding's kind is `note`.  Both are kinds the Build tab already reads, so it opens their places as it opens
a compiler's.  The IDE prints full paths.  `hcp65index` prints them relative to the root, so a terminal's reader
sees short ones.

The summary follows.  It gives:

- the files analysed and the findings of each tier, with the suppressed ones counted;
- each check's count, against the last run's;
- the units whose parse had errors, since no check sees the code the parser skipped (CLion falls back to local
  checks for such a unit).

The last run's counts are a file beside the first solution, its extension replaced by `.analysis`
([`CAnalysis::GetCountsFile`]): a line a check, its name, a tab and its count ([`CAnalysis::ReadCounts`],
[`CAnalysis::WriteCounts`]).  The IDE and `hcp65index` both read it before printing and write it after, so a terminal
run and an IDE run compare with each other (step 1 question b, 2026-12-07).  Every repository's `.gitignore` has
`*.analysis`.

`hcp65index -analyse`'s exit code is 0 whatever it finds, and 1 only if the solutions couldn't be read (question
12): the findings are a list of work to do, not a failure.

## Tiers

A check is a Warning once its precision has been measured on this code, by reading a sample of its findings.  A new
check comes in as Review, and is promoted when its false positives are gone (AnalysisPlan.txt Step 0, S1).  A
library's public function the open solution doesn't call will be Review, not a Warning, because the other solutions
that use the library can't all be known (question 13).

## Suppression

A `//noinspection Name` comment keeps a finding out of the next run.  It applies to the declaration or statement
whose first token follows it: a finding anywhere in that span, from its first token to its last, is suppressed.  So
a comment on its own line covers what comes below it, other comments between them, and a comment at a line's end
covers the next line's declaration, not its own line's.  Several names are separated by commas (`//noinspection UnusedLocal, UnusedStaticFunction`).  This is
IntelliJ IDEA's comment (question 3, decided 2026-11-29).  The summary counts the suppressions, so a run shows how
many findings were silenced.

The comments come from the preprocessor's list of them ([`CSourceFile::GetComments`]).  The index keeps only those
that start `noinspection` ([`SCPPIndexSuppression`]: the file, the names, and the span of the outermost syntax node
whose first token is the first after the comment; [`CCPPIndex::GatherSuppressions`], CommonLibraries commit
48d041497), so they are merged, removed with their file and kept current by the IDE's edits thread like the rest of
the index: a comment just typed and not saved counts once it is indexed (step 1 question c, 2026-12-07).
[`CAnalysis::IsSuppressed`] matches a finding's file, check name and place against them.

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
- A use the configuration leaves out (`#if`) isn't in the index, so the function is reported.  That is the check's
  known false positive.

It found nothing in CommonLibraries' libraries or HCP65-IDE on 2026-12-07, and a search of the text agreed.  It is
a Warning because what it reports is exact.

## Threads

The run is made on the window's thread, under the index's lock ([`CIDECodeModel::Analyse`]), and Analyse Solution
waits first for the index to be made and for the open files' edits to be in it.  That is quick for one check over
the index.  The checks that compare every function's text (AnalysisPlan.txt step 2, R1) will need a worker thread
and the Build tab's progress bar, as a build has.

## What isn't done

- Every check after the first: the order of work is AnalysisPlan.txt's "Order of work".
- IntelliJ's Inspection Results window (findings grouped by check), a profile of the checks turned on, and the
  inspections as you type: AnalysisPlan.txt's later steps.

## Checks

TestInspectionLib tests the run and each check on indexed text.  The IDE checks `analyse`, `analyse-last-run` and
`analyse-edited` (building) run the command on a copy of `Checks/Input/Analysis`: its findings, a suppression, a last
run's counts read from the file, and a comment typed and not yet saved.
