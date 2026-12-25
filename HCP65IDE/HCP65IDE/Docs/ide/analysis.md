# Analysing a Solution

**Build > Analyse Solution** looks over the whole solution for code that needs fixing or cleaning up, and shows what it
finds in the [Inspection Results tab](#inspection-results-tab) of the Problems tool window.  The Build tab shows
how the run is getting on, and its summary once it has ended:

```text
Analysed 214 files: 1 warnings, 0 for review, 0 suppressed.
  UnusedStaticFunction (warning): 1, last run 3
```

Each finding says what is wrong and what to do.  A **warning** comes from a check known to be right on this code.  A
finding **for review** comes from a newer check, and some of what it finds may be fine.

![The Inspection Results tab: the findings by check and file, and at the right the selected one's buttons, Safe Delete Unused() and Suppress, its message and its code](images/inspection-results.png)

The summary gives the number of files analysed and the findings of each check.  From the second run on, it also gives
each check's count from the last run, so you can see the list shrink as you work through it.  The counts are kept
beside the first solution, in a file named as it is with `.analysis` for its extension (`Project.analysis` beside
`Project.sln`), whether the IDE or `hcp65index` made the run.  The repositories' git settings ignore it.  The summary
also lists any files that didn't parse: the checks can't see code the parser couldn't read, so fix those first.  Until
you do, the unused checks say nothing of a function, field, enumerator or parameter whose name is in one of those
files, since it may be used there; the summary counts how many were left out (`Left out of the unused checks, named in
those units: 3`).

Code the configuration leaves out is treated the same way.  A function whose only calls are inside
`#ifdef _WIN32` has none when the solution is read in a GCC configuration, so the unused checks leave out a symbol
whose name is in `#if` code the index has nothing for, and the summary counts them
(`Left out of the unused checks, named in code this configuration leaves out: 3`).  `hcp65index -analyse` ends by
saying which configuration it read each solution in (`Read Project.sln in Debug|GCC-x64`).

A documentation page that names a symbol doesn't make it used: the unused checks still report it, and the finding
ends `It is named only in front-end.md:124: change the page with it.`  Safe Delete counts the page's reference as
a usage and refuses, so change the page first, or keep the symbol if the page is right to name it.

## What is analysed

The open solutions' C++ files under the git repository the first solution is in, as the chosen build configuration
compiles them.  Other repositories' files and the compiler's own headers are left out, and no check reports a
finding in a `#!text ThirdParty` folder: code the project didn't write and doesn't change (it is still read, for what
it declares).  If the files are still being indexed, or an edit hasn't been indexed yet, the Build tab says so and the
analysis runs when the index is up to date.  Most checks leave out tests' code: a file in a folder whose name starts
Test (a `#!text Tests` folder, `#!text TestHCP65Lib`), as [`CAnalysis::IsTestFile`] decides.  A Test folder in a
`#!text Libraries` folder is a library's (`#!text TestLib`, the tests' framework) and is analysed.

## One check, or some of the files

- **Build > Analyse Scope...** shows and counts only the findings in a scope: the current file, its project, the open
  files, the class the caret is in, a directory, or the uncommitted files (those git has changes of).
- **Build > Run Check by Name...** runs one check, in a scope as well.  The field completes the checks' names.  It runs
  where an `.inspections` file turns the check off too.

Neither is much quicker over a smaller scope: a check reads the whole solution whatever the scope is, as it often needs
all of it to judge one line.  One check is quicker than all of them.  The counts kept for the next run are left as they
were, and the results' **Rerun** runs the same check and scope again.  The number suppressed is still the whole solution's.

## While it runs

The analysis runs on its own thread, and the IDE goes on working beside it: you can type, move about, find usages
and go to declarations.  The Build tab's bar shows how many of the checks have finished, and the findings are shown
once they all have.  An open file is analysed as its editor had it when the analysis started.

**Build > Cancel** (Ctrl+Pause) stops it within a moment, and the Build tab says
`Analyse Solution cancelled.`  A cancelled run's findings aren't shown, and the counts the next run compares with are
left as they were.  Analyse Solution isn't offered again until the run has ended.

The index doesn't change while the analysis reads it, so your edits are highlighted as you type but indexed only
once it has ended.  A command that needs the index to have your latest edits (Rename, a refactoring, or Go to
Declaration in a file you have just changed) waits for the analysis, in a dialog that says so; its Cancel stops the
analysis and goes on.  Extend Selection and File Structure don't wait.  Saving a header that sends the whole solution
to be indexed again, changing the configuration or closing the solution stops the analysis first.

## Checks

<!-- checks: from hcp65index -checks, by HCP65/Website/tools/inspection_table.py -->

| Check | Finds | Do |
|---|---|---|
| AllocationSizeArithmetic (review) | An allocation (`#!text malloc`, `#!text realloc`, BaseLib's) whose size multiplies two values or more that aren't constants (a literal, a `sizeof`, a capitals name), none of them in an if's, while's or assert's condition in the function: a large count wraps to a small buffer.  A count times a `sizeof` isn't reported. | Test the product against the largest size first. |
| AssignmentInCondition (review) | An if's or while's condition that assigns at its top (`#!text if (a = b)`).  Not an assignment inside the condition's own parentheses (`#!text while ((c = Next()) != 0)`), the idiom. | Write `==`, or assign before the if. |
| BaseKnowsDerived (review) | A virtual member function returning a pointer or reference to a class derived from its own, at any depth: the base knows one of the classes below it, and its callers ask it what an object is (a function returning NULL but in the one class that returns itself).  The finding counts its calls, its overrides' included.  Not a test's. | Make what the callers do with the result a virtual of the base, or keep the derived class where its type is known. |
| BitwiseLogicalMix (review) | A bitwise `&`, `\|` or `^` beside a `==` or `!=` with no parentheses between: `#!text a & b == c` is `#!text a & (b == c)`.  Not an address taken after a cast (`#!text (T*)&x == p`). | Put the bitwise operation in parentheses. |
| ByValueParameter (review) | A [`CChars`], or a struct of more than four fields, passed by value and never changed: a `#!text CChars`'s copy shares its caller's buffer, a struct's is made on every call.  Changed is assigned, incremented, its address taken, a field of it assigned or a member called that doesn't only read. | Pass it as a `#!text const` reference. |
| CharacterTest (review) | A letter test written out as character ranges joined by `\|\|`: both letters' ranges and `== '_'` on one subject in one condition, the digits' range too or not.  Further terms (`$`, `.`, bytes from 0x80) don't matter.  Not a test's, nor the helpers' own. | Call [`IsAsciiNameStart`] (a letter or `_`) or [`IsAsciiNameCharacter`] (and a digit), and keep the further terms beside it. |
| CheckAfterUse (review) | A local pointer tested for NULL by an if after a statement before it in its block used it (`->`) unconditionally: the test is too late, or isn't needed.  Straight-line code only: nothing between assigning it, stepping it, taking its address or passing it to a `#!text Safe` call or a macro, and no `case` between.  Not a test whose branch sets it to NULL (SafeKill's expansion), nor a while's. | Test it before its first use, or drop the test. |
| ClassCohesion (review) | A class of 40 member functions or more that fall into three groups or more of three or more using no field in common and not calling each other (LCOM4), the second largest of five or more.  A field more than 15% of them use, and the functions starting and ending the object (`#!text Init`, `#!text Kill`, `#!text Reset` and their like), are left out first.  The finding names the largest groups. | Each group may be a class of its own (Extract Class). |
| ClassFieldsMissing (review) | A [`Ptr`] or [`Weak`] field (its declaration starts `#!text Ptr<` or `#!text Weak<`) of a class with a `Class()` defined that `Class()` doesn't name: the object system doesn't know where that pointer is. | Declare it in `Class()` with [`M_Pointer`] (a [`Ptr`]) or [`W_Pointer`] (a [`Weak`]). |
| CloneInconsistency (review) | In two bodies nearly the same (NearDuplicate's pairs, families' too), a type, field or constant one renames in two places or more but has as it was in one, and nowhere else: the statement holding it.  Not a local (one left as it was is the copy's own, in another role), a function called, nor two names swapped (a mirror: Up and Across, red and blue). | Check what the name should be: a rename missed when copying. |
| CoChange (review) | Functions the last 1,000 commits of their repository changed together, 5 times or more and in half or more of the commits that changed the one changed less, when neither names the other: what they share (a list of options, of boards, of fields) is written in each.  Functions that start or end an object, or load or save it, are left out.  Each group is reported once.  It reads git's history, so it finds nothing outside a repository. | Keep what they share in one place they all use: a table, or a function. |
| ConstantParameter (review) | A parameter of a program's function, or of a static or private one, that every call (three or more) passes the same constant or leaves to its default.  Not a test's helper, one whose files have an `#if`, nor one a sibling in its file or its partner (`iLow`, `iHigh`) varies. | Remove it, with [Change Signature](refactoring/change-signature.md), and use the constant in the body. |
| ConstantResult (review) | A function that does some work and returns `true` (or [`TRITRUE`]) on every path: its callers' tests of it are dead.  Not a callback, nor an error helper a caller returns. | Make it return nothing, and take out its callers' tests. |
| DataClump (review) | Three parameters or more, the same types and names, passed together to three functions or more; a function is in its largest clump only, a virtual family and a name's overloads count once.  Not a buffer's pointer and size; a value's components (x, y, z; psA, psB); an output (`pszDest`); a test's; a family whose names begin with one word ([`LoadBMP`], [`LoadPNG`]); nor fewer than five passed between fewer than six functions of one class or one file. | Group them into a struct and pass that (Introduce Parameter Object); use the struct that already holds them, if there is one. |
| DeadCluster (review) | A program's function that only functions never run call: the helpers of an unused function, or functions that only call each other. | Delete them together with the unused function. |
| DeadOption (review) | A `bool` or enum field that is read, but that every assignment and its initialiser set to the same constant, one of them where the object starts (its initialiser, a constructor, or an `Init`, `Clear`, `Reset` or `Zero` member).  Not one whose address is taken. | Set it where it should change, or make it a constant and delete the code that tests it. |
| DeadStore (warning) | A value stored to a local number or pointer that nothing reads: every path from the store sets it again or leaves the function first.  Not a reset to a literal (0, NULL, false), nor a local whose address is taken or that is passed to a reference. | Remove the store, or use what it holds: often a result that was meant to be tested. |
| DuplicatedCode (warning) | A function's body, or a run of six or more statements, written again elsewhere: the same but for the names of its parameters and local variables and its literals (another number for a number, another string for a string).  In a test's file the literals must be the same too, and its tests, the functions whose names start Test, and `main` aren't checked.  Declarations that set nothing (`CChars sz;`), calls like `sz.Init();` and the statements inside a macro don't count towards the six: a macro's use is one statement.  An overload isn't a copy of the function it overloads: two functions of one name whose parameters differ.  Where copies overlap, the biggest is listed; the rest show once it is fixed. | Keep one and call it from the others ([Merge Duplicates](refactoring/merge-duplicates.md)), or [Extract Method](refactoring/extract.md#extract-method) from one copy and call that. |
| EnumFactScatter (review) | An enum whose values' facts are written in four or more functions outside its own files (those of its file's name): `switch`es on it whose cases return or set something that calls nothing (a size, a name, another value), or `\|\|` chains of its values.  Not an enum that is mostly a result, one that more functions return than fields, locals, parameters, globals and aliases declare together ([`ETristate`]).  It is listed once, at the enum. | Keep the facts beside the enum, in a table or functions of it, and use them there. |
| FacilityCopy (review) | A function body 70% or more the same as a body of a facility the Existing Facilities page or Collection Choice names (a function named, or a member of a class named), token for token in order, a local any local, its other names as written.  A body in the facility's own library (its folder) or class is its sibling and isn't reported; NearDuplicate reports those. | Call the facility, or use the class it is part of; if it can't be used (a library below it), move it down to where both can. |
| FeatureEnvy (review) | A member function that uses 5 or more fields of one other object, under a third of its fields its own class's, and no more than 3 other objects' (Lanza and Marinescu's Feature Envy).  Only the house's fields (`#!text mszName`) count: a struct's plain members are data. | Move the function, or the part using the other object's fields, to that object's class (Move Method, Extract Method). |
| FieldNeverWrittenAfterInit (review) | A field that is read, but only ever set where its object starts (its initialiser, a constructor, an `Init`, `Clear`, `Reset` or `Zero` member), always to the same constant.  A `bool` or enum is DeadOption's. | Make it a constant (`static const` or `#define`) and delete the field. |
| ForwardingFunction (review) | A function whose body only passes its parameters on to another function (`return Other(a, b);`), that only one call calls.  Not a callback (its address is taken); a member called from outside its class; a virtual function or an override; an overload; nor one inside an `#if` or with one in its body (it may do more under another configuration). | Inline it, with [Inline](refactoring/inline.md#inline-a-function), so its caller calls the other function. |
| HandLoop (review) | A for or while loop shaped as a BaseLib helper's: skipping spaces and tabs (SkipBlanks), stepping back over them (SkipBlanksBack), reading decimal digits (ReadDecimal), finding a string's end (StrLen).  Not a test's, nor the helper's own. | Call the helper. |
| HeaderIncludeCycle (review) | Headers that #include each other, through any others, or a header that #includes itself: their include guards make them compile, but which comes first decides what each sees.  Once a cycle, at its first header's #include.  Every #include counts, whatever #if it is in; a <> one isn't followed. | Break the cycle with a forward declaration, or move what the headers share into a header of its own; remove a header's #include of itself. |
| HelperBypassed (review) | An expression written out that a short function already returns: a function whose body is `return expression;`, its parameters filled by any operand.  Its class's members count only in that class, one derived from it, or after an object of it.  A static function another file writes out is to be moved; two such functions returning the same are duplicates. | Call the function the finding names (for the object it names); move a static one where both can call it; keep one of two duplicates. |
| HiddenArgumentMember (review) | A function setting one of its class's members round the calls it makes and putting it back after (saving it to a local, or setting a flag and resetting it): the code those calls run reads it as an argument it isn't given.  Not a member only ifs' conditions read (a guard); one set so in three functions of its class or more (its context); one no other function reads or more than two do; nor a function saving three members or more. | Pass the member's value to the code that reads it as a parameter. |
| HouseCalls (warning) | A call the house writes another way: `#!text strcmp` (and `#!text stricmp`, `#!text strcasecmp`), where it calls [`StringCompare`] (or [`StringInsensitiveCompare`]); `#!text new` and `#!text delete`, where it calls [`NewMalloc`] and [`SafeKill`].  Once a function and call, at the first, counted.  Not a member of the same name, nor `#!text new` given a place, nor in a file that reaches none of BaseLib's headers. | Call the house's function. |
| IdenticalBranches (review) | An if whose branch and else are the same, token for token.  Not an `#!text else if` (RepeatedBranch's). | Keep one without the if, or make the branch that was meant to differ do so. |
| IgnoredResult (review) | A call's result ignored (the call a statement of its own) where nearly all its other calls in the solution test it: ten tested at least, and at most one in nine ignoring it.  Mined from the callers as SwallowedError is, so two functions sharing a name and an argument count share a rule. | Test the result, or say in a comment why this call can't fail. |
| IncludeHygiene (review) | An #include that nothing the file names comes from, nor any macro of it, as Optimise #includes decides it (each thing the file names is credited to the #include that brings it first); not a <> one; one inside an #if; a source file's of its own header; one in a header that is only #includes, or in an exported header; nor one in the solution's test data ([Settings' Solution page](settings.md#solution)).  Also a function defined in a header without inline (or a word ending in it, as [`FORCE_INLINE`]), static or a template, nor in its class, that two or more source files #include: each defines it. | Remove the #include: Optimise #includes (Ctrl+Alt+O) does, and gives the files that needed it through a header their own.  Make the function inline, or move its body to a source file. |
| InconsistentDeclarationParameterName (review) | A function's declaration that names a parameter otherwise than its definition does, by position.  Not a parameter one of them leaves unnamed, nor names differing only in their prefix or case (iLen and uiLen). | Rename the parameter where it is wrong, usually in the header. |
| InitKillMembers (review) | A field an `#!text Init` inits (`#!text mcList.Init()`) whose type's `#!text Kill` releases something, which nothing the class's `#!text Kill` runs names; a field inited twice in `#!text Init`'s own block; `#!text Kill` killing a field before another whose `#!text Init` was given its address (`#!text mcB.Init(&mcA)`). | Kill it in `#!text Kill`; init it once; kill the field given the address first. |
| IntegerDivisionToFloat (review) | Two integers divided where the result goes into a float, or is cast to one after (`#!text fRatio = iA / iB`, `#!text (float)(iA / iB)`): the fraction is dropped first.  The types are read from the house's prefixes (`#!text i`, `#!text ui`, `#!text i`, `#!text j` or `#!text k` alone; `#!text f`, `#!text d`). | Cast an operand to the float's type. |
| IntegerWidth (review) | In an HCP65 configuration only, the compiler's 16 bit warnings, as it words them: a constant that doesn't fit what it is converted to, arithmetic widened after it may have wrapped, a shift by the width or more, a loop counter narrower than its bound, a comparison always true or false.  A host configuration's int is 32 bits, so it has none. | Widen the operand or the counter first, or convert the bound if it always fits. |
| KillPaths (review) | A local object with an Init and a Kill that a path leaves Init at a return or the end of the function, Killed twice on a path, or used after its Kill.  One passed on or returned whole isn't followed; one whose Kill is empty isn't either.  A class with a destructor cleans itself up, so one left Init isn't reported, nor is a test's assert of what a Kill leaves.  One Init under a condition on a local and Killed under the same condition again isn't reported, as UninitialisedLocal's aren't.  A member function written in its class that Inits or Kills the object's members (Open, Close) readies it or ends it. | Kill it on every way out, once, and use it before its Kill. |
| LargeClass (review) | A class with 80 member functions or more defined in the analysed code: a class of many jobs.  The finding says too how many of them only forward to one field (their whole body calls a member of it), when five or more do: a job the class could hand out whole. | Split it by its jobs, each a class it holds (Extract Class). |
| LayerViolation (review) | Projects whose files #include each other's headers, through any others: neither is below the other.  Each cycle is reported where it has the fewest #includes (the one project's #includes of the other's), at the first of them, with the way back round. | Move what those #includes need into the project that has them, or into a project below both. |
| ListByHand (review) | A for or while loop stepping a pointer along a field of what it points at (`#!text p = p->psNext`), the field's name saying it is the next or previous element (Next or Prev in it; a parent's, an owner's or an outer scope's is a tree's): once a field name, at its first walk in the files' order, with how many loops walk it.  Not a test's, nor BaseLib's own collections. | A [`CArrayTemplatePtr`] if the list is only added to, a [`CLinkedListTemplate`] if elements leave its middle; keep the finding out if it is a chain hanging off a map's entry (the next of the same key), saying so. |
| LockConsistency (review) | A field used on two threads, written on at least one, with no lock (a [`CMutex`], [`CSharedMutex`], [`CSpinLock`] or [`CRecursiveLock`] field, between its Lock and Unlock) held at both, naming both places; only a field of a class that has a lock field, or that is used under a lock somewhere.  A lock is held too by a class's own Lock that takes its lock field, by a guard whose destructor lets a lock go (to the end of its block, a guard a macro writes too), by a macro named ..._LOCK that comes to nothing, by a macro named ..._INSIDE that says the thread has it, and in a function every caller of which holds it.  Calling an object that has a lock field of its own isn't writing it, as it locks itself.  Not when one of the two is made where the other thread is quiet: before it is started, or after it is waited for and before it is given work again, as in a pause.  A field used on one thread, under a lock in three places or more and without it in a third as many or fewer, is reported too.  Not in Init, Kill, Class, constructors or destructors.  Also a wait for a thread made while holding a lock a job on that thread takes, with the path to the wait: if the job is waiting for the lock, neither ever ends. | Hold one lock over both, or release the lock before the wait.  If an order the check doesn't see keeps them apart, keep the finding out, saying why. |
| LongFunction (review) | A function of more than 150 lines between its braces: a reader holds all of it at once, and a change to it is a change to every job it does.  Not a table: a body with fewer branches (`if`, `for`, `while`, `case`, `&&`, `\|\|`) than one for each ten lines is mostly rows of data. | Split it into functions named for its steps (Extract Method). |
| LongParameterList (review) | A function taking eight parameters or more; a virtual one once, at its base.  Not one whose parameters are all of one type, each named with a final digit (a matrix's elements). | Group the parameters that go together into a struct, or split the function. |
| LookupDowncast (review) | A function returning a pointer to a class with derived classes whose result is cast to a derived class (a C cast, `static_cast` or `reinterpret_cast`; `dynamic_cast` checks) at three of its calls or more, to two derived classes or more, and that takes a key: not one taking nothing (a pointer's object, a node's parent) or one integer (a collection's position), nor one of a class that is what it returns or derives from it (a collection of its own kind, as a map that is a `#!text CUnknown` of them).  Reported at the function, or at the first cast if the function isn't the analysed code's.  A cast written over two lines isn't seen. | Give it a lookup that returns the class it finds, checking the type once (a function for each class, or a template), and call that. |
| MallocObject (review) | One object allocated with a cast and its size: `#!text (T*)malloc(sizeof(T))` or `#!text (T*)calloc(1, sizeof(T))`.  Not a test's, nor NewMalloc's own. | Call [`NewMalloc`]`<T>()`, which zeroes it and runs its constructor too. |
| MemberNotInitialised (review) | A field an `#!text Init` never names, nor any member function it calls.  [`NewMalloc`] zeroes a heap object, but one on the stack, embedded in one that isn't, or inited again after `#!text Kill` keeps what its memory held.  Not a static, a constant, a reference, a field with its own initialiser, an array or a `#!text Ptr`, nor an `#!text Init` that clears the object with `#!text memset(this, ...)`; nor an object another function of the class inits later (`#!text mcClient.Init()` in Connect), unless `#!text Kill` kills it whether that ran or not. | Set it in `#!text Init`. |
| MemberPrefix (warning) | A member whose prefix doesn't follow its type: an `#!text m`, then `#!text a` for each of an array's `[]`, `#!text p` for each pointer (or `#!text a`, or `#!text pa`: a pointer to the first of many), then the type's letters: `#!text c` a class, `#!text s` a struct, `#!text u` a union, `#!text e` an enum, `#!text b` bool, `#!text i` a signed integer, `#!text ui` an unsigned one, `#!text f` a float, `#!text sz` text (a [`CChars`], a `#!text char*`), `#!text v` void, `#!text p` a [`Ptr`], `#!text i` a [`CAtomicInt`].  A `#!text size` as `#!text i` and a class as `#!text s` are accepted; a value class (NamingConvention's) is `#!text s` only.  Not a typedef's type, a collection's (its prefix says what it holds), nor a field of a class not named in the house's way. | Rename it with the prefix the finding gives. |
| NameVariantPair (review) | A function nothing calls whose name, in the same scope, is a used one's with `Old`, `#!text New`, `Orig`, `Original`, `Backup`, `Legacy`, `V1` or `V2` taken off, put on or changed (`ParseOld` beside `Parse`). | Delete it with Safe Delete, or call it instead and delete the other. |
| NamingConvention (warning) | A class not named C, a struct not named S or an enum not named E, then a capital or a digit.  A value class may be named S though declared `#!text class`: it, its bases and the classes derived from it all named S (BaseLib's `#!text SFloat32Vec3`, from `#!text SVec3`). | Rename it, or keep it with a `//noinspection` saying why (the object system's [`Ptr`]). |
| NearDuplicate (review) | A function whose body is 70% the same as another's or more, token for token in order (a local any local, a literal any of its kind), each of 30 tokens and six statements or more; the finding names the body most like it and how many more there are.  Not two the same but for their locals and literals (DuplicatedCode's), a test's, nor one of a family: bodies of one shape that differ mostly in the names they use (wrappers each calling another function, lists of fields).  Nor a pair alike only in shape: two that are each one switch, or tests and a return, calling nothing and sharing no constant (two tables of different things), or two in different folders, under 90% the same, naming nothing in common but their own locals. | Keep one, and pass it what differs. |
| NeverOverriddenVirtual (review) | A virtual function, not a destructor, that overrides nothing and nothing overrides; a library's says "in this solution", as another solution may override it. | Make it an ordinary function. |
| NoEffectStatement (review) | An expression statement that does nothing: a comparison (`#!text a == b;` where `=` was meant), arithmetic or a local alone.  Not one that calls, assigns, steps, shifts (a stream's `<<`) or declares. | Assign, call or delete it. |
| NotForNewCode (review) | A class Collection Choice marks "not for new code" (CMapStringInt and the other sorted maps of texts, CSetString) used on a line a change touches.  Only in a run with changed lines (`hcp65index -analyse -changed`): code that has one keeps it until it is changed for a reason.  Not BaseLib's own. | Use the class the finding names: a [`CHashMapString`] or a [`CHashSetString`]. |
| ObjectRules (warning) | A field holding a `#!text Ptr`, a `#!text Weak` or an object (a [`CObject`], a collection, anything deriving from [`CEmbeddedObject`]) by value, in a class or struct that isn't an object itself.  The object system sees a `#!text Ptr` only in an object's `#!text Class()`, and an object only in its heap or embedded in another. | Make the class an object (allocated with `#!text OPMalloc` or `#!text OTMalloc`, its `#!text Ptr`s in `#!text Class()`), or hold a plain pointer. |
| OptionalCollaborator (review) | A pointer tested for NULL where the branch it is set in calls one of its members and the other the same member of another object (`#!text p ? p->M() : q->M()`, or an if-else on `#!text p` or `#!text !p`), three times or more over pointers to one class (a field's type read from its declaration).  Reported once a class, at its first, naming the members. | Choose the object once and call the one chosen: an interface both implement, or a stand-in for the missing one. |
| ParameterPrefix (warning) | A parameter whose prefix doesn't follow its type as a member's does (MemberPrefix's forms without the `#!text m`): `#!text pc` a pointer to a class, `#!text ps` to a struct or a value class, `#!text psz` to a [`CChars`], `#!text sz` text (or `#!text pc` for a `#!text char*` one char is read or written through), `#!text i` an int, `#!text ui` an unsigned one, `#!text pv` a `#!text void*`, `#!text pui` a byte pointer.  A parameter with no prefix (`#!text x`, `#!text index`) isn't looked at; an axis read as one stays in the name (`#!text x1` a float's is `#!text fX1`, `#!text xStart` an int's `#!text iXStart`), and so does a letter with only digits after it, a row's or a corner's label (`#!text c1` is `#!text fC1`). | Rename it with the prefix the finding gives. |
| PlanReference (warning) | A comment citing a plan, any `#!text <Name>Plan.txt` or `#!text <Name>Plan<digits>.txt`, with a step or not, or a plan of the projects named without `.txt` with a step, question or item after it (`#!text ThreadsPlan T4`): a reader without the plan can't follow it, nor one who comes after it is finished.  Once a comment line, at the first.  A test's too; not a documentation page's. | Say what it means in the comment's own words, or name the design page. |
| RedundantCondition (review) | An `#!text else if` testing what an if before it in its chain tested (never true there), or an if straight inside an if of the same condition (always true there).  The condition has no call and no assignment. | Test what was meant, or drop the test. |
| RedundantDeclaration (review) | A function declared in two files or more: each declaration a copy to keep in step.  Listed once, at the first.  Not one defined in two files: two programs' functions of one name. | Declare it once, in a header the others include. |
| RedundantExpression (review) | A binary operator with the same operand each side (`#!text a \|\| a`, `#!text a - a`, `#!text a < a`): always one value.  Not an operand that calls, a literal alone, one a tighter operator beside it takes, nor `#!text x != x` or `#!text x == x`, the test for a NaN. | Write the other operand meant, or the value. |
| RepeatedBranch (review) | Four branches or more one after another the same but for names and literals, each calling something: the bodies of an if-else chain and the ifs straight after it, of three statements or more each, or a switch's case bodies of two or more besides a break or a return of a constant.  Reported once a statement, its longest run.  Not a table (cases setting values, calling nothing), a dispatch (each case one call and a return), guards of two statements, nor branches that differ only in labels and in the function (or object) a call standing as a statement calls, each doing its own thing. | Write the shared part once, a function taking what differs, or a table of what differs, and call it from each. |
| RepeatedExpression (review) | A statement with none inside it, or two one after the other, of 15 tokens or more, written the same (but for its locals' names) in three to seven places, in two functions or more: one finding, at the first place, naming the next.  Not a test's, a macro's use, a declaration that sets nothing, a local's call with no arguments, a place beside one already reported (the same block seen through another of its statements), nor one written in eight places or more (how the house writes it), nor one call alone whose arguments are all variables (`#!text AddPlaceFinding(this, psPlace, szMessage.Text())`: nothing is left to write once). | Write it once, as a function or a named value, and call it. |
| RepeatedPattern (review) | Four calls one after another, in one block and within three statements, calling three functions or more, two of them not common (not called in more than 1% of the functions), in five functions or more: one finding, at the first place, naming the next.  Not a test's, a builtin's, nor a call whose name ends ToString (a value written into a message). | Write a helper that makes the four calls, and call it. |
| RepeatedValueSet (warning) | The same three or more values (enumerators, macros, strings or characters) tested together in several places: a `switch`'s case labels that return or set `true` or `false`, or a chain `e == A \|\| e == B \|\| e == C` (or `!=` joined by `&&`).  Two places, or three when all are in one file.  Sets of characters are compared only within one folder. | Call the function that tests that set, which the finding names; if there is none, write one beside the values and call it in each place. |
| ScratchArray (review) | An array allocated by hand and freed in the same function: a name (a local or a field) given `#!text (T*)malloc(n * sizeof(T))` or `#!text (T*)calloc(n, sizeof(T))` and freed with `#!text free` or [`SafeFree`] after it, and neither returned nor copied into anything else.  Not a test's. | Use a [`CArrayTemplate`] local: Init, Resize to the count, Kill. |
| SelfAssignment (review) | A variable assigned to itself, alone in its statement (`#!text w = w;`).  Not one whose side calls. | Assign what was meant, or delete the statement. |
| ShadowedName (review) | A local declared again inside the scope of another of its name, or named as one of its function's parameters (GCC's `-Wshadow`).  Two loops' `#!text i` in sibling scopes aren't. | Rename one. |
| SharedPool (review) | A thread object waited for from two threads, each wait waiting for the other's jobs too, with a path to a wait from each.  Not one only the window waits for. | Give each thread its own thread object, or wait from one. |
| SimplifyBooleanReturn (review) | An if returning `true` and then (its else or the next statement) `false`, or the reverse. | Return the condition, or its negation. |
| SingleImplementation (review) | An abstract class that only one class derives from; a library's says "in this solution".  Not a pure interface (no base, no field, every member pure), nor one a test derives from. | Push its members down into the derived class, with [Push Members Down](refactoring/members.md#push-members-down), until a second one comes. |
| SizeofPointer (review) | `#!text memset`, `#!text memcpy`, `#!text memmove` or `#!text memcmp` given its destination's `sizeof` where the destination is a pointer by the house's prefix (`#!text p...`): the pointer's size, not what it points at.  An array's `sizeof` isn't reported. | Write `#!text sizeof(*p)`, or the count's size. |
| StaleCommentName (review) | A name in a comment that nothing in the solution is called: Class::Member where the class (or struct, enum or namespace) is the solution's and neither it nor a base has the member, or a class's, struct's or enum's name (CFoo) starting with the same four letters as five or more of the solution's.  Once a name a file.  Not std's, a template parameter's, a name quoted in the comment, a plural of a name the solution has, nor a name with an _ in it. | Write the name it has now, or what the comment means, if it was renamed or moved; leave an example's name (CShape::Area) or suppress it. |
| StringDispatch (review) | An if-else ladder comparing one value with four strings or more ([`StringCompare`], `#!text strcmp`, `Equals`), every branch, its `else`'s too, setting one target to a constant or returning one.  Not separate ifs, a ladder any branch of which does more or sets something else, nor one over a program's arguments. | Put the strings and their values in a table (an array of pairs, looked up with [`FindStringInTable`], or a [`CHashMapString`]) and look the value up. |
| StubBody (review) | A function whose body is empty, or only returns a constant: a placeholder.  Not a virtual function or an override (an interface's default), a constructor, a destructor, an operator, an `#!text Init` or a `#!text Kill` (the house writes them for every class), a function whose address is taken (a callback), `#!text main`, an overloaded name, nor one returning a string (a name). | Write it, or delete it and its calls. |
| SupersededCall (review) | A call of a function the code says not to call: its declaration's or definition's comment says "use X instead", "do not use this" (or these), "not for new code" or "superseded by", or it is marked `#!text [[deprecated]]`.  Once a calling function, at its first call.  Not from the function's own class, nor from a function of the same name (a wrapper's own `#!text Write` forwarding to it). | Call what the comment names; or, if the comment is wrong, change it. |
| SuspiciousMemset (review) | A `#!text memset` whose size is 0 (and value isn't), or whose value is a `sizeof`: its value and size swapped. | Write `#!text memset(destination, value, size)`. |
| SwallowedError (review) | A failed call (`#!text if (!F(...))`) whose branch returns true, where most of F's other failures in the solution return false: the caller is told it worked.  A rule mined from F's callers: three failures returning false at least, and at most one in four returning true or testing that F worked (a question's false, `#!text Contains` or `#!text Exists`, isn't a failure).  Calls are told apart by their name and how many arguments they are given. | Return false, or say in a comment why this failure doesn't matter. |
| SwappedArguments (review) | A call passing two arguments each named as the other's parameter (`#!text Copy(mszSource, szDest)` to `#!text Copy(szDest, szSource)`).  Only a callee whose name no other function has, defined in the solution; a field's `#!text m` is taken off; both names the house's (`#!text a`, `#!text c` say nothing), both one object's members. | Swap them, or rename what was named for the other. |
| TautologicalAssert (review) | A test's TestLib assert that can't fail: its expected and actual the same tokens (`#!text AssertInt(i, i)`, `#!text AssertTrue(true)`).  Not `#!text AssertTrue(false)`, a test's "not reached".  The tests' files only. | Assert what the test computed. |
| TemplateOneInstantiation (review) | A program's class template only ever used with one set of arguments. | Make it a class of those arguments. |
| TerminatorRoom (review) | No room for a text's terminator (CWE-170, CWE-131): `#!text malloc(strlen(s))`, `#!text new char[strlen(s)]`, and `#!text strncpy(d, s, sizeof(d))`, which leaves `#!text d` unterminated when `#!text s` is as long. | Allocate `#!text strlen(s) + 1`; use `#!text StrCpySafe`. |
| TestWithoutAssert (review) | A test (what a suite's runner calls between `#!text BeginTests` and `#!text TestStatistics`, named `#!text Test...`, with no parameters) that asserts nothing, itself or through anything of the tests' it calls, at any depth: it passes whatever the code does. | Assert what it should find. |
| ThreadRole (review) | A job that waits for its own thread's jobs, itself among them, so never finishes: a path from where a thread's job starts to a wait for that thread, written out call by call.  Also a mark in a function's body or before no declaration, and a function marked [`THREAD_ON`] for threads it doesn't only run on.  The threads are found from the [marks](#marking-threads). | Wait for the thread only from other threads: give the job what it waits for. |
| TransientMark (warning) | A class whose `#!text Class()` is in a UI project (WindowLib and the other window libraries, and each program's application project), where neither it nor a `#!text Class()` it calls, up to [`CObject`]'s, calls `#!text Transient()`: the UI is built by code each run and never saved, so its classes are transient.  Once a chain, at the highest such class of a UI project.  Also a `#!text Save` or `#!text Load` of a transient class whose body is only `#!text return false;`: a transient object is never saved or loaded, [`CBaseObject::SaveManaged`] refusing one.  Not an overloaded `#!text Save` or `#!text Load`. | Call `#!text Transient()` first in the top class's `#!text Class()`; keep a database object's class out with `#!text //noinspection TransientMark` and the reason.  Remove the `#!text Save` or `#!text Load`, its declaration and its definition. |
| UnboundedFormat (review) | A call writing into a buffer with no bound on its size: `#!text sprintf`, `#!text vsprintf`, `#!text strcpy`, `#!text strcat`, `#!text gets` (and `#!text wcscpy`, `#!text wcscat`).  Not a copy of a string literal, nor a literal format with no `%s`. | Use the bounded call the finding names, or a [`CChars`]. |
| UnboundedIndex (review) | In a for loop counting up (`#!text i < n`), an index `#!text i - k` where the loop starts below k (before any array's start), or `#!text a[i + k]` or `#!text a.Get(i + k)` where the condition counts a itself (`#!text i < a.NumElements()`), doesn't stop k sooner (`#!text n - 1`) and the loop steps by k or less: on the last pass it reads past the end.  An array the condition doesn't count isn't reported (a sentinel's, a copy shifted by one, a string's terminator), nor `#!text &a[i + 1]`, nor an access a condition on the counter tests, round it or before it in the body. | Stop the loop sooner (or start it later), or test the index first. |
| UndescribedMethod (review) | A call that gives a public method of a described class (one with a description, `Name.md` beside its `Name.h`, that the website makes the class's page from) its first caller from another class, while the description has no `### [`Class::Method`]` section for it: the methods other classes call are the ones a reader of the class's page looks for.  An override counts the calls of what it overrides; Init, Kill, Free, Class, Save, Load and constructors are left out.  Only in a run with changed lines, and only when every other class's call is on them. | Describe the method in the class's description, under its own `###` heading. |
| UnguardedParameter (review) | A pointer parameter dereferenced (`#!text *p`, `#!text p->m`, `#!text p[i]`), or a number parameter divided by, where on some path nothing tested it first, and a call in the solution passes it NULL (or 0).  A condition naming the parameter, or a name copied from it, tests it; a use inside another parameter's condition (`#!text if (bTextured) psUVs[i]`) isn't reported, as the calls passing NULL pass that condition false.  The message names the call. | Test the parameter first, or make the caller pass something it can use. |
| UninitialisedLocal (review) | A local number or pointer declared with no value and read on a path from its declaration that never sets it.  Setting it, taking its address or passing it to a function that sets it (a reference that isn't const) sets it.  One set under a condition on a local and read under the same condition again isn't reported (`#!text if (bFound) ... if (bFound)`, a flag set with `#!text true` beside it), for up to three such conditions in a function. | Initialise it where it is declared, or set it on every path. |
| UnnecessaryCast (review) | A cast to the type a cast straight after it gives (`#!text (int)(int)l`), or to `bool` of a comparison or a logical expression. | Drop the cast. |
| UnreachableCode (review) | A statement after a `return`, `break`, `continue`, `goto` or `throw` in the same block.  Not one a `case`, `default` or label starts, nor one after a jump inside an `#if`. | Delete it, or move it before the jump. |
| UnusedEnumerator (review) | The enumerators nothing names, an enum's in one finding that names them; a library's says "in this solution".  Not an enum's first, a bound (Num, Max, Count, First, Last, End), nor any of an enum something casts to.  It names the arrays the enum's count sizes. | Delete what isn't wanted: Safe Delete takes an enumerator's row out of those arrays too. |
| UnusedField (review) | A public or protected field nothing reads, written or not; a library's says "in this solution".  Not a static one, a layout's (padding, `#pragma pack`, a hash's key), nor one of a class whose member functions aren't all defined in the solution.  Nor one whose writes do something though nothing reads it, a [`Ptr`] reported with no fix, as UnusedPrivateMember. | Delete it: one never used with Safe Delete, one written with [Remove field](refactoring/safe-delete.md#remove-field-and-remove-variable), which takes its assignments out too, keeping any calls in them. |
| UnusedFunction (review) | A function in one of a program's files (a project that isn't a library) that nothing in the solution calls but itself, and whose name no other function's body has.  Not a static or private one (the checks above); a virtual function or an override; a constructor, destructor or operator; an `extern "C"` one; one a macro writes; or `main`. | Delete it, with [Safe Delete](refactoring/safe-delete.md). |
| UnusedLibraryFunction (review) | The same, in a library's files: nothing in the open solution calls it, but another solution may.  A family's (one class's functions whose names differ only in type words and digits, as `PutKeyShort` and `PutKeyLong`, or overloads) are one finding naming them. | If no other solution calls it, delete it. |
| UnusedLocal (warning) | A local variable that is never used again, or only assigned (`i++` in a test such as `if (i++ > 3)` reads it).  Not one whose writes do something though nothing reads it: one of a class with a destructor, its own or a base's (a guard or a holder, [`Ptr`], does its work as it is made and destroyed), a reference that is written, or a volatile one. | Delete it and its assignments, keeping any calls they make: [Remove variable](refactoring/safe-delete.md#remove-field-and-remove-variable). |
| UnusedParameter (review) | A parameter of a function's definition that the body never names.  Not a virtual function's or an override's; one whose address is taken; `main`'s; one of an overload with as many parameters (its type chooses the overload); or one of a member whose name and parameters another class has too, whose definition uses that parameter (a template or macro calls them all alike, as `Load(CFileReader*)`). | Remove it, with [Change Signature](refactoring/change-signature.md). |
| UnusedPrivateMember (warning) | A class's private member function that nothing calls but itself, or private field that nothing reads (never used, or only assigned).  Not a constructor, destructor, operator or virtual function: those are made private to forbid them or to be overridden.  Nor a field whose writes do something though nothing reads it: see UnusedLocal, and a union's field, which another of its fields reads; but a [`Ptr`] is reported, with no fix, as it may be there to keep its object alive. | Delete it, with [Safe Delete](refactoring/safe-delete.md); a field that is only assigned, with [Remove field](refactoring/safe-delete.md#remove-field-and-remove-variable), which takes its assignments out too, keeping any calls in them. |
| UnusedResult (review) | A function returning a value that every call discards (`F(...);`), judged by name; a library's says "in this solution".  Not one returning void, its own class or a parameter's type; a builder's pointer when its family's results are read; nor one whose address is taken. | Make it return void, or use the result where it is called. |
| UnusedStaticFunction (warning) | A function declared `static` (or in an unnamed namespace) in a `.cpp` or `.c` file that nothing in its file, or in a header or `.inl` file it includes, calls.  Nothing else can call it. | Delete it, with [Safe Delete](refactoring/safe-delete.md). |
| VirtualNearMiss (review) | A member function that overrides nothing, a letter from a virtual of a base class with the same parameters (a letter added, dropped, changed or two swapped) or the same but for its letters' case, where the class doesn't override that virtual.  Names of five letters or more. | Rename it to the virtual's name if it was meant to override it (add `override`), else further from it. |
| WordInList (review) | A for loop looking for a text in a list of texts: its body one if comparing the list's text at the loop's index (`aszList[i]`, or a field of `asRows[i]`) with something that doesn't use the index, for equality ([`StringCompare`], `#!text strcmp`, or one ignoring letters' case), and returning or breaking.  Not a test's, nor the helper's own. | Call [`FindStringInList`], [`FindStringInListIgnoreCase`] or [`FindStringInTable`] (the finding names which). |

<!-- checks end -->

## Inspection Results tab

When a run ends the Problems tool window comes up on its **Inspection Results** tab, as IntelliJ IDEA shows what
Inspect Code found.  The findings are in a tree: the solution and the configuration that was analysed, each check in
alphabetical order, the files it found something in, and each file's findings, by line.  The checks are closed at
first.  A row that groups others counts the findings under it, warnings and those for review apart, and a check's row
says how many it found in the last run:

```text
Project.sln in Debug|x64  2 warnings 4 for review
  StubBody  4 for review
  UnusedStaticFunction  2 warnings, last run 5
    Shapes.cpp  2 warnings
      41  Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).
      86  Dead() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).
```

A finding's icon says which it is: a triangle for a warning, a ring with a question mark for one to review.
Double-click a finding, or press Enter or F4 on it, to go to its place; Ctrl+Alt+Down and Ctrl+Alt+Up [step through
them](navigation.md#next-and-previous-occurrence), opening the checks as they come to them.  The findings follow your
edits: change a file and they stay on the same code.

A finding whose line you have edited or deleted says **changed since the run** after its message, in the tree and at
the right, and is dim.  It is still counted and stepped to, as it may not be fixed: run Analyse again to know.  Undo
the edit and it is as it was; a line only indented again hasn't changed.  When a file is changed outside the IDE all
its findings are marked, and they are where the run had them.

The selected finding is shown at the right: a button for its fix, named for what it does ("Safe Delete Dead()"), its
whole message, and its code.  The toolbar's **Preview** hides all three.

On a check's row the right side is the check's report: what it finds and what to do about it, as in [the table
above](#checks), with **Disable Inspection** as a button, and **Fix All of This Check** if its findings have
fixes.  Click a class or a function it names to go to its code, and a link to open its page.
Right-click a link and choose **Open on Website** to open the page on [hcp65.co.za](https://hcp65.co.za/) in your
browser instead.

![A check selected in the Inspection Results tab: at the right its name, its tier, what it finds and what to do, under Fix All of This Check and Disable Inspection](images/inspection-report.png)

A finding with a fix can be [fixed from the tab](#applying-a-findings-fix).  It is then **resolved**: it leaves the
counts, and **Filter Resolved Items** on the toolbar, on to start, takes its row out, with its file's and its check's
when nothing is left in them, and selects the next finding.  Turn the filter off to see the resolved findings, dim.
Stepping passes over them.  Undo the fix and its finding is back, marked as changed since the run and with no fix until
you run Analyse again; redo it and it is resolved again.

To set a finding aside without changing the code, select it and press **Delete** (**Exclude** on its menu); on a check's
or a file's row that excludes every finding under it.  An excluded finding is out of the counts and is hidden by the
filter; with the filter off it is struck through, and **Insert** (**Include**) brings it back.  Stepping and Fix All of
This Check pass over excluded findings.  They are excluded in this run only: the next one has them again.

The toolbar's **Group by Severity** puts the checks under Warnings and For review, and **Group by Directory** puts a
check's files under their folders; both are off to start.  **Preview**, **Navigate with Single Click**, **Autoscroll
from Source** and **Export** are as in [Find Usages](navigation.md#find-usages), but the preview is on to start.  These
and the filter are remembered between sessions.

**Rerun** on the toolbar analyses the solution again.  The next run takes the last one's place in the same tab, with
the checks you had open still open.  A run that finds nothing doesn't open the tab, and the status line says so; a
cancelled one leaves the tab as it was.  The tab's cross closes it and forgets the run.

## Applying a finding's fix

Where a finding's message names a refactoring, the IDE can run it from the finding.  Select the finding in the
Inspection Results tab and press **Alt+Enter**, or choose **Apply Fix** on the tab's toolbar or the finding's menu:

| Check | Fix |
| --- | --- |
| UnusedStaticFunction, UnusedFunction, UnusedLibraryFunction, UnusedPrivateMember, UnusedField, UnusedEnumerator | [Safe Delete](refactoring/safe-delete.md), with its dialog.  A finding that names several things (a library's family, an enum's unused enumerators) deletes them one after another. |
| UnusedField, UnusedPrivateMember (written but never read), UnusedLocal | [Remove field or Remove variable](refactoring/safe-delete.md#remove-field-and-remove-variable): the field or local goes with every write of it, and you are asked whether what the writes do besides is kept or deleted. |
| UnusedParameter | [Change Signature](refactoring/change-signature.md) with that parameter taken out, made at once. |
| UnusedResult | Change Signature with `void` returned, made at once. |
| InconsistentDeclarationParameterName | [Unify Parameter Names](refactoring/change-signature.md). |
| IncludeHygiene (an `#include` to remove) | [Optimise #includes](refactoring/includes.md) of the file: all of its `#include`s, not that one alone. |
| DuplicatedCode (a function's whole body) | [Merge Duplicates](refactoring/merge-duplicates.md), with its dialog: one of the copies is kept, and the others are deleted or made calls of it.  The findings of all the copies merged are resolved together.  Up to two literals that differ become parameters, whose names the dialog asks for, so Fix All leaves such a copy.  A finding whose every other copy differs in more has no fix. |
| DuplicatedCode (a run of statements) | [Extract Method](refactoring/extract.md#extract-method) from every place the finding has, in whatever files.  Its dialog asks for the function's name and has a tick for each place, and says which can't be a call of it and why.  Up to two literals that differ become parameters. |
| MemberPrefix, ParameterPrefix | [Rename](refactoring/rename.md) to the name the message gives, made at once.  A parameter's name in the comments above its function and in its body, and in its body's code an `#if` leaves out, is renamed too; a name the function's code already has is refused. |

A change that something stands in the way of shows Problems Detected first, as the refactoring does.  The other
checks' findings take a person, and Apply Fix is dim on them.

The fix is made where the function or field is now, not at the line the finding printed, so you can apply one after
another without running Analyse again: an earlier fix that moved the lines, or took a parameter out of the same
function, doesn't matter.  A finding whose fix has been applied has none left.  If what it named is gone or
changed, the status line says so.

To apply every fix of one check, right-click the check or one of its findings and choose **Fix All of This Check**
(IntelliJ's "Fix all problems" of an inspection).  The fixes are made one after another, each once the index has the
last one's edit; the status line then says how many were made, and a finding whose fix couldn't be made (a name
something else already has) keeps it.  Nothing is asked: Remove field keeps what the writes do besides, and leaves a
field whose class's size is taken, or whose class is given its values in order, which would ask; Safe Delete does too.  Merge
Duplicates keeps the function its dialog would suggest, and a copy that can't be made one with it keeps its finding.
A run of statements keeps its fix too: the function needs a name from you.

The findings belong to the configuration Analyse ran in.  After you choose another configuration their fixes are
refused, and the status line asks you to run Analyse again: what nothing uses in one configuration may be used in
another.  Fixes also wait for the index: while it is being brought up to date the status line says to try again.

## Keeping a finding out

When a finding is right as the code stands, a comment naming its check keeps it out of later runs.  It applies to
the declaration or statement that starts after it, all of it, so put it on its own line above (or at the end of the
line before).  One just before a closing `}` applies to the `}`, where a function's end is reported:

```{.cpp .no-check}
//noinspection UnusedStaticFunction
static int KeptForTheDebugger(void)
{
	return 0;
}
```

Name several checks with commas: `//noinspection UnusedLocal, UnusedStaticFunction`.  The summary counts the
findings kept out.  A copy that names only one other (DuplicatedCode, NearDuplicate) is kept out at both places by a
comment at either.

The Inspection Results tab writes the comment for you: **Suppress** on a finding's menu, or its button at the right.
The comment goes above the declaration or statement the finding is in, as one edit that Ctrl+Z takes back, or the
check's name is added to a `noinspection` comment already there.  Add your reason after a colon.  The finding is
resolved at once, and the next run counts it as suppressed.

A comment on the line above an `#include` keeps out IncludeHygiene's finding on it, and
[Optimise #includes](refactoring/includes.md#left-alone) then leaves that `#include` as it is.  It applies to that one
`#include`, with no blank line between, and you type it yourself, as Suppress is dim on a line that starts with `#`:

```{.cpp .no-check}
//noinspection IncludeHygiene: the Windows code's FindFirstFile comes from it.
#include "BaseLib/WindowsHeaders.h"
```

A comment can't keep out any other finding that is in no declaration or statement: one on a `#define`, or in a comment
above a function.  Suppress says why it can't.  Exclude such a finding instead.

## Turning a check off

A file named `.inspections` turns checks off for the folder it is in and every folder under it.  Each line is a
check's name and `off`; a `#` starts a comment:

```text
# The tests' stand-ins are meant to return a constant.
StubBody off
TodoComment off
```

A folder further down can have its own file, whose `StubBody on` turns the check on again there.  The nearest file over
a source file that names a check decides for it, up to the root of the run: the git repository, or `-root`'s folder.  A
check no file names is on.

The checks turned off have no line in the summary, which says instead what each file turns off
(`Turned off by .inspections: StubBody, TodoComment`), and warns of a line it can't read or a name that is no check's.
The IDE, `hcp65index -analyse` and the run on each commit all read these files.  A file open in the IDE is read as its
editor has it.

A run over a change's lines (`-changed`) says when the change itself turns a check off: `This change turns off:
UnusedLocal (.inspections).`

The IDE writes the root's file for you.  **Disable Inspection**, on a finding's or a check's menu and in the check's
report, turns the check off, makes the file if there is none, and resolves the check's findings that it now turns off.
**Edit Settings**, on the menu and the toolbar, opens [Settings' Inspections page](settings.md#inspections) on the
check.

## Changing a check's severity

`warning` or `review` in place of `off` makes a check's findings warnings or for review, whichever they are otherwise:

```text
LockConsistency warning  # matters here, though the check isn't always right
RepeatedValueSet review
```

The nearest file that names the check decides this too, so the same check can be a warning in one folder and for review
in another.  `on` means on, with the check's own severity, the one in the table above.

The summary names what each file sets (`Severities set by .inspections: LockConsistency warning, RepeatedValueSet
review`), and a run over a change's lines says when the change itself sets a check for review: `This change sets for
review: DeadStore (.inspections).`  A check with findings of both shows how many of each: `LongFunction: 2 warnings, 5
for review`.

**Set Severity**, on a finding's or a check's menu, writes the root's file: **Warning**, **For Review**, or
**Default**, the check's own.  Choosing the check's own takes its line out of the file.  The check's findings in the tab
have the new severity at once, but for those in a folder whose own file names the check, so Group by Severity can show a
check under both.  Its report says the one it is built with too: *Warning (built in: For review)*.

There are only the two.  A warning doesn't fail a build, and `hcp65index -analyse` exits with 0 whatever it finds.

## Marking threads

ThreadRole, SharedPool and LockConsistency know which thread each function runs on from marks in the code, macros
from [`BaseLib/ThreadRole.h`] that compile to nothing:

- [`THREAD_NAME`] beside a thread object declares its thread's name, which the other marks take as their argument:
  a misspelt name fails the build.  The window's thread is `Window`, which the header declares.
- [`THREAD_ROLE`] on the line above a thread object (a [`CWorkerThreadJobs`] or [`CNativeThread`] field or
  global) says the functions given to its Run or Start run on that thread, and its Wait and Join wait for it.
- [`THREAD_RUNS`] above a function that hands a job, a function pointer, on to the thread.
- [`THREAD_WAITS`] above a function that waits for the thread by other means, such as a condition variable.
- [`THREAD_RESUMES`] above a function that lets a thread it waited for go on again, the end of a pause: between
  the two, LockConsistency takes the thread as quiet.
- [`THREAD_ON`] above a function says which threads it runs on: ThreadRole reports it if it runs on another.

The functions a thread's jobs call run on it too; a function no job reaches runs on the window's thread, unless only
tests call it, or it is a library's and nothing in the solutions read calls it.  An
unmarked thread object starts nothing the checks can see, so its jobs read as the window's.  A field written before
the thread that reads it is started, or after it has been waited for, isn't reported.  One kept safe in a way the
check doesn't see, such as a record handed to the thread once it is filled in, is kept out with a comment saying so,
as `#!text //noinspection LockConsistency: set before the file is given to the edits thread.`

## On the command line

`hcp65index -analyse` runs the same checks after indexing the solutions, and prints the same lines with files
relative to the root.  This is the form Claude Code in a terminal works through.

```text
hcp65index -analyse [-root <folder>] [-config <name>] [-hostconfig <name>] [-libc65 <directory>] [-threads <n>] [-progress] [-changed <commit>] [-repository <folder>] <solution.sln>...
```

`-root` is the folder whose files are analysed; by default it is the git repository the first solution is in.  The
last run's counts are read from, and written to, the same file the IDE uses.  The exit code is 0 whatever is found,
and 1 only if a solution couldn't be read.

Each solution is read in the build configuration `-config` names, or its first if it hasn't one of that name.
`-hostconfig` names another for those solutions, but the ones whose first is the W65C816's or the 65C64's are still
read in that.  So one run reads the 65s' programs as the 65s' and the rest as `Debug|MSVC-x64`, say.

`-changed <commit>` prints only the findings on the lines a change touches: those the working tree's diff against
`<commit>` adds or changes (`git diff -U0 -b`, in the git repository the first solution is in; a hunk that only
removes lines touches the line above it), and every line of a file git doesn't track.  A line whose only change is
how much white space it has, such as a declaration realigned with its block, isn't changed: its findings were there
before.  After the summary's first line it says how many those are (`On the changed lines: 3 findings, shown
above.`); the counts per check are still the whole run's.
Every check still runs over every file, as some (the unused checks, the duplicates) need the whole solution to judge
one line, so the run takes as long as one without it.  The exit code is 1 if git can't give the diff.

```text
hcp65index -analyse -changed HEAD HCP65IDE.sln
```

`-changed <a>..<b>` takes the lines touched by the commits after `<a>`, up to and including `<b>`, and no untracked
files: `-changed abc123~1..abc123` is one commit's.  `-repository <folder>` reads the diff in the git repository
`<folder>` is in rather than the first solution's, for a repository with no solution of its own, its code analysed
through another's (with a `-root` above both):

```text
hcp65index -analyse -root D:/gameengine -repository D:/gameengine/CommonLibraries -changed HEAD~1..HEAD HCP65-IDE/HCP65IDE/HCP65IDE.sln
```

### On each commit

CommonLibraries' `analysis_hook.py install` puts a git hook in each repository that starts this run on every commit,
in the background: the commit returns at once, saying where the findings will be (`.git/analysis/<commit>.txt` in the
repository) and what each run finished since the last commit found.  `analysis_hook.py status` lists each repository's
runs and what they found; `analysis_hook.py show [<commit>]` prints a run's findings.  `ANALYSIS_HOOK=0` in the
environment skips the run, and a commit that changes no C++ has none.

The run reads the solutions that have the files the commit changed: the IDE's and LogiCim's, if they have any of them
(SFT65's own for SFT65), and the smallest others that have the rest, so a change to the emulator is analysed in the
emulator's solution.  Over the IDE's and LogiCim's it takes about eight minutes, so runs go one at a time on the
machine, and a run takes the other commits of its repository waiting for it with it, as one range.

A changed file can still go unread: no solution has it, the commit touches too many solutions, or the file didn't
parse.  The run then says `Changed files not analysed: 1 of 6.` and lists them, and warns if many units didn't parse.
`status` and the next commit repeat that beside the count, since "0 findings" says nothing of a file that wasn't read.

### Everything at once

`analysis_hook.py all` runs the checks over every solution of every repository and keeps every finding, not only those
on changed lines.  It is run by hand, now and then: it is the way to see what a check finds in old code, and which
library functions no solution at all uses.  On Windows it reads the PC's solutions in `Debug|MSVC-x64`, so the code
only Windows compiles is analysed and what only Linux compiles isn't; on Linux it is the other way round.
`analysis_hook.py all Emulator Tester` takes only the solutions with one of those texts in their paths.
`analysis_hook.py show all` prints the latest, and `status` lists the last five.

## Finding a class that already exists

Before a new class or struct is declared that holds other things or hands out memory, `hcp65index -classes` lists
the classes the solutions already have that might be it ([`CClassQuery`]):

```text
hcp65index -classes <words> [-holds <shapes>] [-root <folder>] [-config <name>] [-libc65 <directory>] <solution.sln>...
```

A class is listed if one of the words (separated by commas, letters' case aside; `-` for no words, so that only the
shapes count) is in its name, its header comment, or one of its fields' names or types, and if its fields have each
of `-holds`' shapes: `pointer` (a pointer, a [`Ptr`] or a [`CPointer`]), `count` (an integer) and `self` (a pointer
to its own class, a list or a tree written by hand).  Only the classes defined in the solutions' files are asked, not
the system headers', and a template is asked but not its instances.  Each is a line, `<file>:<line>: <key> (what
matched)`, the file relative to the root as `-analyse`'s are, then its header comment, which is what decides whether
it will do, or `(no comment)`:

```text
hcp65index -classes pool,chunk,reuse Tests/TestBaseLib/TestBaseLib.sln
Libraries\BaseLib\ReuseAllocator.h:37: CReuseAllocator (name "reuse")
    ...
hcp65index -classes - -holds pointer,count,self Tests/TestBaseLib/TestBaseLib.sln
Libraries\BaseLib\RedBlackTree.h:34: SRedBlackNode (holds a pointer psParent, a count iColour, a self psParent)
```

The [Existing Facilities](../libraries/facilities.md) page is the other thing to read first: it is an index by what
a facility does, where the query finds what the classes say of themselves.

## Finding what a member's description depends on

Before a member's description is written (its section in the class's page), `hcp65index -usages` lists the
uses of the members it will name, each with the function it is in, so the code that gives the member's effect its
meaning is what gets read ([`FindMemberSymbols`], [`FindMemberUsages`]):

```text
hcp65index -usages <members> [-root <folder>] [-config <name>] [-libc65 <directory>] [-threads <n>] [-progress] <solution.sln>...
```

The members are separated by commas and named as a page's references name them: [`CBaseMap::Activate`],
`CShape::Init(int)`.  A function named without its parameters is all its overloads, and the uses of the functions it
overrides, or that override it, are listed with its own, as Find Usages lists them.  Each member is a line,
`<name>: <n> uses`, then each use a line, `<file>:<line>: <function it is in> <how> <symbol>`, the file relative to the
root, the function `-` for a use in none, and how one of `call`, `read`, `write`, `documentation` (a page naming it) or
`use` (nothing more is known).  Declarations aren't uses.  A name that names nothing under the root is an error, and
the exit code is 1.  The solutions are indexed once for all the names, about half a minute for TestSupportLib's:

```text
hcp65index -usages CBaseMap::mbActive,CBaseMap::IsActive Tests/TestSupportLib/TestSupportLib.sln
CBaseMap::mbActive: 6 uses
Libraries/SupportLib/BaseMap.cpp:32: CBaseMap::Init() write CBaseMap::mbActive
Libraries/SupportLib/BaseMap.cpp:86: CBaseMap::Activate() write CBaseMap::mbActive
Libraries/SupportLib/BaseMap.cpp:108: CBaseMap::IsActive() const read CBaseMap::mbActive
    ...
CBaseMap::IsActive: 5 uses
Libraries/SupportLib/Maps.cpp:260: CMaps::Blit(bool, CInt32Rect*) call CBaseMap::IsActive() const
    ...
```

That is the chain a description of [`CBaseMap::Activate`] needs: the flag it sets is read only by IsActive, and
IsActive is called by [`CMaps::Blit`], which draws only the active maps.  So Activate marks the map to be drawn; it
shows nothing itself.
