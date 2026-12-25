# HCP65-IDE

A C++ IDE: Visual Studio's project model (`.sln` and `.vcxproj` are the projects), IntelliJ IDEA's behaviour.
Its end goal is refactoring C++; it also builds HCP65 programs and debugs them in the emulators.  It needs
CommonLibraries and HCP65 checked out beside it (`../CommonLibraries`, `../HCP65`).

## Layout

- `HCP65IDE/HCP65IDE`: the IDE, one class per feature (`IDE*.cpp`) reached through `CIDEContent`'s getters.
  Commands are named strings (`"Refactor.Rename"`, `"Navigate.FindUsages"`).
- `HCP65IDE/Checks`: the IDE checks: `IDEChecks.py` (the runner and shared fixtures), `IDEChecksAreas/` (the checks,
  a module for each area) and their solutions (`Input/`).  `IDEImages.py` draws the pictures in the IDE's pages
  with `HCP65IDERef`, each a scripted run listed in its `IMAGES`; the website's build (`../HCP65/web.py`) draws the
  missing ones, and `web.py --ide-images` (or `IDEImages.py --all`) all of them.
- `HCP65Build`: `hcp65build`, the command-line builder for HCP65 programs.
- `HCP65MCP`: `hcp65mcp`, the server Claude Code starts to be given the running IDE's index as tools; what it and the
  IDE say to each other is ClaudeLib's (`IndexMessage.h`).
- `HCP65Index`: `hcp65index`, which indexes solutions with IndexLib and writes the symbol table the website's
  references to code resolve against (`../HCP65/Website/DocsPlan.txt` D).
- `Libraries/`: VisualStudioLib (reads `.sln`/`.vcxproj`), BuildLib, IndexLib, GitLib (the git command line),
  ClaudeLib (the Claude tab), TemplateLib; `Tests/Test<Lib>` for each.
- The C++ front end and the symbol index are CommonLibraries' CppCompilerLib (`CCPPIndex`).  IndexLib's
  `CWorkspaceIndex` indexes a workspace with them as its build configuration compiles it (configuration,
  include folders, defines, the system headers: MinGW's on Linux, Linux's own for a GCC configuration); the IDE's
  code model (`CIDECodeModel`) derives from it and adds the edits thread and the queries its features make, and a
  program without a window can index a workspace the same way.  It also reads the projects' Markdown pages:
  their references to code ([`Name`]) are
  resolved by `CReferenceResolver`, the same code the website's build uses through `hcp65index -resolve`, and
  become index places of usage `CPPUT_Documentation` (`../HCP65/Website/DocsPlan.txt` E; the IDE's
  `Docs/ide/documentation.md`).

## Documentation

- User documentation: `HCP65IDE/HCP65IDE/Docs/ide`, items of `HCP65IDE.vcxproj`; the website gathers it
  (`../HCP65/Website/mkdocs.yml`, `extra.sources`).  `hcp65build`'s page is `HCP65Build/Docs/compiler/building.md`.
- Name code in a page with a reference: [`CTextArea`], [`CTextArea::ReplaceRanges`], [`CShape::Init(int)`] or
  [`BaseLib/Chars.h`].  The site build links it to its line on GitHub and fails on one that names nothing; a plain
  `CTextArea` naming a real class is a warning.  A span that isn't C++ but looks it is written `#!text abs`.  A macro
  is a reference by its name, [`MESH_UNWRAP_PAGE`], linking to its `#define`; one only the configuration or the
  compiler defines has no `#define`, so is written plain.
- A page names a file of its own folder, the one its `Docs` folder is in, by its path in that folder: on
  ProceduralLib's pages [`SolidFlat.h`] and `TexturePlan.txt`, never [`ProceduralLib/SolidFlat.h`].  The site build
  fails on a reference that names a file of the page's own folder with more than that, and a name that files in
  several folders end with is the page's own folder's.
- A ```` ```cpp ```` block in a page compiles (the site build checks it, `hcp65index -examples`, as the project the
  page is an item of compiles): a hidden comment under the page's title, `<!-- cpp`, then the `#include`s and the
  declarations its examples use without declaring, then `-->`, goes before each block; a block of statements is
  compiled in a function.  ```` ```{.cpp .no-check} ```` is for one that shows an edit, not an API.
- Design pages (how it is built and why, its decisions and what isn't done): `HCP65IDE/HCP65IDE/Docs/ide/design`
  (architecture, the code model, refactoring, navigation, editing, the debugger, git, files changed outside the IDE,
  the checks).  Read the page
  before changing what it covers.
- A design page's main classes name it in their headers, one line above the class, `//Design page: Docs/...`
  (`DocsPlan.txt` G1); a new design page adds it to its own.
- A class's description, `Name.md` beside `Name.h` (a `##` section a class, a `###` section a member), is made into
  its class page on the website; `../HCP65/Website/DocsPlan.txt` J8 is their standard, and only the classes the user
  names as stable are described.  Before writing or changing a member's description, read its body, then ask the index
  for the uses of what it touches, the fields it writes and the members it calls or is called by (`hcp65index -usages
  <members> <solution.sln>`; `HCP65IDE/HCP65IDE/Docs/ide/analysis.md`, "Finding what a member's description depends
  on"), and read those bodies too, as far as the effect the text will describe.  Each verb says what the member's own
  body does (sets, adds, returns, frees); an effect elsewhere is named as the code that has it ("CMaps::Blit draws
  it").  A claim the code doesn't settle is marked as unsettled, not written as fact.  Write each section as sentences
  a reader new to the class can follow: a function's starts with a verb saying what its body does ("Initialises the
  map and marks it active", never "The map, active"), though one that only answers a question may start with what it
  returns ("Whether ...", "How many ..."), and no section leaves its reader to work out what a word stands for from
  another section (J9).
- A design page is written as a class's description is (J9): plain sentences a reader new to its subject can follow,
  each verb saying what the code it names does, and a claim the code doesn't settle marked as unsettled.  Its
  paragraphs are short, one idea each and at most about eight lines; things alike (modifiers, checks, cases) go in a
  list, and a subject with several ideas gets a heading of its own.
  It has no Decisions section: a decision is said where its subject is, as what the code does and why (the user:
  "it reads really strangely", 2026-12-20).  Nor does it say who chose what or when ("I asked for", "my ruling",
  "the user's choice", "(decided 2026-12-04)"); something chosen but not yet confirmed is listed in Not done.
- Plans beside the code in `HCP65IDE/HCP65IDE`, still being built from: `Navigation.txt` (the IntelliJ navigation
  gap list), `GettersNotConst.txt` (questions for the user), `ClaudeIndexPlan.txt` (the running
  IDE's index as MCP tools for Claude) and `IndexingSpeedPlan.txt` (the index parsing headers lazily, as the
  compiler's builds do); only the first is started.  Finished and kept only as the record the code cites (a note at the end names the
  page; don't add to them): `IncludesPlan.txt`, `NextIDEWork.txt`, `IDEDocsPlan.txt`, `Refactorings.txt`, `ExternalChangesPlan.txt`,
  `IndexLockPlan.txt`, `NavigationPlan.txt`, `CodeTemplates.txt`, `RenameFile.txt`, `RefactoringQuestions.txt`,
  `EndOfPlanTasks.txt`, `DebuggerPlan.txt`, `Debugger65C64Plan.txt`, `DebuggerFPlan.txt`, `DebuggerFixesPlan.txt`,
  `DebuggerGapsPlan.txt`, `NewProjectPlan.txt`, `ClassExplorerPlan.txt`,
  `InspectionResultsPlan.txt`, `InlineReturnsPlan.txt`, `MergeDuplicatesPlan.txt`, `GitPlan.txt`, `MergeToolPlan.txt`.

## Building and testing

- `cmake -S HCP65IDE -B ../build/HCP65IDERelease -DCMAKE_BUILD_TYPE=Release`, then `cmake --build`.  Targets:
  `HCP65IDE` (a window), `HCP65IDERef` (draws into memory; the checks use it), `hcp65build`, `hcp65index` and
  `hcp65mcp`.
- Run it from `HCP65IDE/HCP65IDE`: with no argument it reopens the last solution; a `.sln` or `.vcxproj`
  argument opens that.  The `HCP65_IDE_*` environment variables `gasIDEScriptVariables` (`IDEScript.cpp`) marks as
  scripting a run make it scripted (no native input); the others it lists name a file or a program, change what a
  script step does, or check drawing, and don't.
- Checks: `cd HCP65IDE/Checks && python3 IDEChecks.py -outputs <folder> [-jobs N] [check names]`, the folder a
  scratch one of the session's, deleted after.  They run `HCP65IDERef` and restore the user's recent-files and layout
  files.  `-outputs` keeps each check's output there, and the emulator's watch log debug-data-breakpoint writes
  (`debug-data-breakpoint.watch.log`): read it if that check fails, as without `-outputs` it is lost.  `-jobs 12`
  runs them side by side (about 3 minutes, not 10-12); a check that shares a folder with others goes in a lane
  (`Lane`).  A new check goes in its area's module in `IDEChecksAreas`.  Delete `Checks/__pycache__` and
  `Checks/IDEChecksAreas/__pycache__` if a run leaves them.
- The debugger checks run `../build/HCP65EmulatorRelease/HCP65EmulatorRef` and `../build/X65C64Emulator` on
  TestHCP65Lib's `Output/BootCard.img`: build both and run TestHCP65Lib first, and rebuild both after a change to the
  debug protocol or records, or the checks wait for an emulator that doesn't answer.
- A scripted run by hand exits only when `HCP65_IDE_SNAPSHOT` is set; `HCP65_IDE_SNAPSHOT_TICKS` (40000 for the
  git status) lets work done on the tick show in it.  The script steps are the tables in `IDEScript.cpp`
  (`CIDEScript::FindCommandStep`, `FindEditStep`), their functions in `IDEScriptCommands.cpp`, `IDEScriptEdit.cpp`,
  `IDEScriptUsages.cpp`, `IDEScriptOutput.cpp` and `IDEScriptView.cpp`; editor steps start `edit:`.  A new name
  gets a row and a function of its own, given the step's argument (never the whole step; names that share work call a
  worker, as `EditPullup` and `EditPushdown` call `MoveMembersStep`).  Results shown
  from the index in its order differ between runs: sort them (`SortIDELocations`) before printing.
- A test run from a private copy of its folder needs its siblings linked beside it (TestBuildLib reads
  `../../TestVisualStudioLib`) and an `Output` folder.
- Library tests build with CMake as in CommonLibraries (`cmake -S Tests/TestBuildLib -B
  ../build/TestBuildLib64Release -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON`).

## Rules and recipes

- Before searching the text for where a C++ symbol is defined, what uses, calls or overrides it, a class's bases and
  derived classes, or the pages that name it, ask the running IDE's index with the `hcp65` tools (`find_symbol`,
  `find_definition`, `find_usages`, `find_pages`, `find_hierarchy`, `find_callers`;
  `HCP65IDE/HCP65IDE/Docs/ide/claude-tab.md`, "Asking the index").  It has unsaved edits, and tells one class's `Init`
  from another's.  A search is still right for what isn't a name: comments, strings, build files, assembly, code an
  `#if` leaves out.  With no IDE open on the code, or no such tools in the session, run `hcp65index -usages` or
  search.
- Before declaring a class or struct that holds other things (a list, a pool, a cache, a buffer kept) or hands out
  memory, look for one that exists: read the facilities page
  (`../CommonLibraries/Libraries/BaseLib/Docs/libraries/facilities.md`) and Collection Choice
  (`baselib/choosing.md` beside it), and run `hcp65index -classes <words> [-holds pointer,count,self] <solution.sln>`
  (this repository's `hcp65index`; `HCP65IDE/HCP65IDE/Docs/ide/analysis.md`, "Finding a class that already exists").
  If a new one is written all the same, its commit message says what was looked for and why what was found wouldn't do
  (CommonLibraries' `ExistingFacilitiesPlan.txt` step 3).
- Each commit starts the Analyse command's run over its lines in the background (a post-commit hook, put in with
  `python3 ../CommonLibraries/analysis_hook.py install`; CommonLibraries' `ExistingFacilitiesPlan.txt` step 5).  The
  next commit prints what each run finished since found; `../CommonLibraries/analysis_hook.py status` lists the runs
  and `show [<commit>]` prints one.  Answer a run's findings before committing again: change the code, or keep a
  finding out with `//noinspection <Check>: <reason>` on the line above it.  `ANALYSIS_HOOK=0` skips the run (a
  rebase, a series of mechanical commits).
- Copy IntelliJ IDEA's behaviour; ask before inventing semantics.  `Navigation.txt` is a gap list: build only what
  the user picks from it.
- Commit IDE changes before trialling a refactoring on real code.
- A scripted check whose input intermittently "does nothing": another window took the focus (scripted runs keep the
  window active with `CWindow::SetKeepsActive`); log `GetFocus()->IsActive()` first.
- Screenshots of a real window: `xwd -id` on the IDE's own window only, never the root window (it shows the user's
  other programs), and with nothing over it (an overlapping window's pixels are captured too); delete it at once if
  it caught anything else.
- Real input: run the IDE unscripted in `Xephyr :5 -screen 1600x1000 -ac` (ask the user first; close it after) and
  drive it with XTest from Python ctypes (libXtst has no header here; refuse displays `:0` and `:1` in the script).
  There is no window manager in it: give the focus with `XSetInputFocus`; screenshots with `XGetImage`; open files by
  double-clicking Solution Explorer's rows.  Set `HOME` to a scratch folder so the user's recent files are
  untouched.  Often a scripted run's keyboard steps (`edit:press:`, `edit:tap:`, `edit:printview`) are enough: they
  go through the components as real keys do, where `keys:` runs the bound command and then lays the window out.
- Claude tab checks use a stand-in for Claude Code (`HCP65IDE/Checks/Input/Claude/claude`), so they cost nothing.

## Working in these repositories

<!-- This section is the same in every Codaphela repository's CLAUDE.md: change them together. -->

- Several Claude sessions work in these checkouts at once, on the main branch (no private branches or worktrees).
  Run `git status` before touching a file and leave other sessions' uncommitted work alone.  Stage and commit only
  your own files, by path: `git add <paths>` and `git commit -m "..." -- <paths>`; never `git add -u`/`-A` or
  `commit -a`, and not `repos.py commit` (it stages everything).  Check `git show --stat HEAD` after.
- Commit messages have no Co-Authored-By line.  Make commits logical: one change each, its tests with it.
- Bring work from a copy into the main checkout with a 3-way merge (`git merge-file`, or `diff -u base mine |
  patch`), never by copying files over it: another session may have changed the target since.
- Before building a step of a shared plan, `git fetch` and read `git log HEAD..origin/<branch>` for the plan's
  files: a session on another machine may have done it.
- Every plan starts with its status lines, before its title: `Status: <state> <date> — <what is done, or why>`, the
  state one of in progress, not started, parked, finished, won't do or reference (a record or rulings), then
  `Next:` and `Waiting on the user:` lines when there are any.  A new plan is written with them, and the commit that
  builds a step of a plan, or parks or ends it, updates them (a finished plan kept as a record has the Status line
  only).  `python3 ../CommonLibraries/plans.py` lists every repository's plans from them (the plan of plans; `-all` adds the finished
  ones).
- The shared build folders (`../build/*`) can hold binaries linked from another session's half-finished edits.  A
  failure seen only there: build the same sources in a private build folder; if that passes, rebuild the shared one
  clean.  Tests rewrite `Output/` in their project folder: run from a copy of that folder when another session may
  be running the same suite.
- Build, run and measure in Release x64 by default; Debug for full test sweeps or chasing a problem.  Say which build
  a number came from.  A speed claim that feeds a decision needs a like-for-like A/B (same commit but the change, in
  the whole test program) judged by instruction counts (callgrind) with the clock beside them.
- Never add or change a `.inspections` file, which turns the Analyse command's checks off, or sets their severity, for
  a folder, unless told to.  Keep one finding out with a `//noinspection <Check>: <reason>` comment, and say if a check
  looks wrong for the code.
- A decision the user states while planning settles that question only: plan with them, and wait to be told to
  build.
- Put decisions to the user one at a time, each explained plainly (what changes, what it costs), with the
  recommended option first, especially outside their speciality.
- Show images as full `file://` paths to the real files; don't make enlarged copies.
- Every tracked file says what it is (`HCP65/Website/tools/check_files.py`, in the website's build): an item of its
  project (plans and notes too), test data, or a row of the `README.md` of a folder above it, whose table
  (`| Files | Are | From |`) says source, generated (with the command and its inputs) or third-party (with where from
  and which version).
- Code files are LF.  `.sln`, `.vcxproj` and `.filters` keep their own line endings and BOM: most are CRLF with a BOM,
  but some are LF (WindowLib's, the IDE's, LogiCim's, many of HCP65's) and some `.sln` have no BOM.  Edit them as
  bytes, matching the file (`git ls-files --eol` says which), and check `git diff --stat` shows only your lines.
  Test `Input` files are kept byte for byte.
- A thread object (a `CWorkerThreadJobs` or `CNativeThread` field or global) is marked for the Analyse command's
  ThreadRole check (`BaseLib/ThreadRole.h`; CommonLibraries' `ThreadSafetyPlan.txt` step 26): `THREAD_NAME(Name);`
  beside it declares its thread and `THREAD_ROLE(Name);` goes on the line above it; a function handing a job on to it
  through a function pointer has `THREAD_RUNS(Name);` above its declaration, and one waiting for a thread by other
  means (a condition variable) `THREAD_WAITS(Name);`, and one letting a thread it waited for go on again (the end of a
  pause) `THREAD_RESUMES(Name);`.  A mark goes before a declaration, never in a function's body.
