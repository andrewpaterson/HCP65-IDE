#The IDE checks of the Inspection Results tab: what Build > Analyse Solution found, in the Problems tool window.  The run
#itself, its progress and its summary in the Build tab are building.py's analyse checks.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
from IDEChecks import *
from .building import MakeAnalysisCopy, UNUSED_ROW
from .refactoring import MakeIncludesCopy, MakeMergeCopiesCopy, MakeMergeRunsCopy, MakeMergeRunsLiteralsCopy, MakeMergeTotalCopy


def MakeStaleCommentCopy():
	#MakeAnalysisCopy's with a comment, at the end of Copied.cpp, naming an enumerator that isn't there.
	asCopy = MakeAnalysisCopy(bClean=True)
	open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Copied.cpp'), 'a', newline='\n').write('enum EHue\n{\n\tHU_Red,\n};\n\n\n//What EHue::HU_Gone was.\n')
	return asCopy


def MakeOpenedCopy():
	#MakeAnalysisCopy's with the checks' stand-in for the system's program (Input/Docs), which writes what it was given in
	#Opened.txt beside itself.
	asCopy = MakeAnalysisCopy()
	szProgram = 'Open.cmd' if os.name == 'nt' else 'Open.sh'
	asCopy['SYSTEM_OPEN'] = os.path.join(os.path.dirname(asCopy['SOLUTION']), szProgram)
	shutil.copy(os.path.join(HERE, 'Input', 'Docs', szProgram), asCopy['SYSTEM_OPEN'])
	return asCopy


def MakePtrCopy(bPtr):
	#MakeAnalysisCopy's with a struct whose fields nothing reads, for UnusedField's report, which names Ptr; with bPtr the
	#solution has a class of that name.
	asCopy = MakeAnalysisCopy(bClean=True)
	open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Copied.cpp'), 'a', newline='\n').write(('template<class M>\nclass Ptr\n{\npublic:\n\tM*\tmpObject;\n};\n\n\n' if bPtr else '') + 'struct SHolder\n{\n\tint\tiNever;\n};\nSHolder gsHolder;\n')
	return asCopy


CHECKS = [
	('inspections-tree', dict(MakeAnalysisCopy('UnusedStaticFunction\t5\n'), **{
		#What a run found is a tree: the solution and the configuration read, each check in alphabetical order, its files
		#and each file's findings, the rows that group others with their findings counted by tier and a check's with how
		#many the last run found.  It is shown with the root open and the checks closed, the root selected, in its own tab
		#of Problems, which there wasn't before.  Its cross closes it and forgets the run, and the next run brings it back.
		#A run that is cancelled leaves it as it was.
		'WAIT_INDEX': '1',
		'DEBUG': 'edit:problems:inspections,resultsempty:inspections,command:Build.Analyse,analysed,printshownresults:inspections,edit:problems:inspections,'
		         'edit:analysisdelay:60000,command:Build.Analyse,command:Build.Cancel,analysed,printbuild,printshownresults:inspections,'
		         'edit:inspectionsclose,edit:problems:inspections,resultsempty:inspections,command:Build.Analyse,analysed,printshownresults:inspections'}),
		[r'^Problems tab: none$', r'^Results empty: Build > Analyse Solution shows what it finds here$',
		 r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^  DuplicatedCode  2 warnings$', r'^  StubBody  4 for review$',
		 r'^  UnusedFunction  2 for review$', r'^  UnusedStaticFunction  2 warnings, last run 5$', r'^Results selected: Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$',
		 r'^Problems tab: Inspection Results$', r'^  DuplicatedCode  2 warnings$', r'^    Copied\.cpp  2 warnings$', r"^      2  Sum's body is the same as Total ", r"^      16  Total's body is the same as Sum ",
		 r'^  UnusedStaticFunction  2 warnings, last run 5$', r'^    Analysed\.cpp  2 warnings$', r'^      ' + UNUSED_ROW % (2, 'Unused'), r'^      ' + UNUSED_ROW % (15, 'Dead'),
		 r'^Analyse Solution cancelled\.$', r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^  UnusedStaticFunction  2 warnings, last run 5$',
		 r'^Problems tab: none$', r'^Results empty: Build > Analyse Solution shows what it finds here$', r'^  UnusedStaticFunction  2 warnings, last run 2$'],
		[r'ERROR', r'Kept\(\)']),
	('inspections-none', dict(MakeAnalysisCopy(bClean=True), **{
		#A run that finds nothing doesn't open the tab, and the status line says so.
		'WAIT_INDEX': '1', 'DEBUG': 'command:Build.Analyse,analysed,printstatus,edit:problems:inspections,resultsempty:inspections,printbuild'}),
		[r'^Status line: Analyse Solution found nothing$', r'^Problems tab: none$', r'^Results empty: Analyse Solution found nothing$', r'^Analysed 1 files: 0 warnings, 0 for review, '], [r'ERROR']),
	('inspections-step', dict(MakeAnalysisCopy(), **{
		#Next Occurrence goes from the root into a closed check, which opens, and from an editor to the next, the tab being
		#the tool window's one shown; Previous goes back.  Enter and Jump to Source (F4) open the selected finding.
		#Another run finds it again and keeps it selected, its check open.  An edit above a finding moves it, and its row's
		#line once the edits have stopped.  Closing the solution empties the tab.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'command:Build.Analyse,analysed,resultsselect:inspections:0,command:Navigate.NextOccurrence,printshownresults:inspections,edit:print,'
		         'edit:focus:editor,command:Navigate.NextOccurrence,edit:print,command:Navigate.PreviousOccurrence,edit:print,'
		         'resultsselect:inspections:3,edit:key:enter,edit:print,resultsselect:inspections:4,edit:key:f4,edit:print,'
		         'command:Build.Analyse,analysed,printshownresults:inspections,'
		         'edit:caret:1:1,edit:key:enter,placesshown,printshownresults:inspections,resultsselect:inspections:4,edit:key:enter,edit:print,edit:keys:Control+Z,edit:keys:Control+Z,placesshown,printshownresults:inspections,'
		         'command:File.CloseSolution,resultsempty:inspections'}),
		[r'^  DuplicatedCode  2 warnings$', r'^    Copied\.cpp  2 warnings$', r'^  StubBody  4 for review$', r"^Results selected: 2  Sum's body ", r'Copied\.cpp line 2: ',
		 r'Copied\.cpp \(focus\) line 16: ', r'Copied\.cpp \(focus\) line 2: ', r'Copied\.cpp \(focus\) line 2: ', r'Copied\.cpp \(focus\) line 16: ',
		 r'^  DuplicatedCode  2 warnings, last run 2$', r"^      16  Total's body ", r'^  StubBody  4 for review, last run 4$', r"^Results selected: 16  Total's body ",
		 r"^      3  Sum's body ", r"^      17  Total's body ", r"^Results selected: 17  Total's body ", r'Copied\.cpp \* \(focus\) line 17: ', r"^Results selected: 16  Total's body ",
		 r'^Results empty: Build > Analyse Solution shows what it finds here$'], [r'ERROR', r'Script step']),
	('inspections-exclude', dict(MakeAnalysisCopy(), **{
		#Delete excludes the selected finding, or every one under the row selected: with the filter off they are struck
		#through (their mark in Export's text), leave the counts, and Next Occurrence passes over them.  Fix All of This
		#Check doesn't fix one.  Insert includes them again.  With the filter on they are hidden.  There is no Remove, and
		#the next run has them all again.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,resultstool:inspections:Filter Resolved Items,'
		         'resultsselect:inspections:17,resultsmenu:inspections,resultsmenuclick:inspections:Exclude,resultsselect:inspections:5,edit:focus:inspections,edit:tap:Delete,printshownresults:inspections,'
		         'resultsselect:inspections:4,command:Navigate.NextOccurrence,printshownresults:inspections,'
		         'resultsselect:inspections:15,resultsmenu:inspections,resultsmenuclick:inspections:Fix All of This Check,fixed,placesshown,printstatus,'
		         'resultsselect:inspections:5,edit:focus:inspections,edit:tap:Insert,printshownresults:inspections,'
		         'resultstool:inspections:Filter Resolved Items,printshownresults:inspections,'
		         'command:Build.Analyse,analysed,printshownresults:inspections'}),
		[r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Exclude \[Delete\], Include \[Insert\]\(disabled\), Expand All, ',
		 r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 2 for review$', r'^  DuplicatedCode  2 warnings$', r'^  \(excluded\) StubBody$', r'^    \(excluded\) Analysed\.cpp$', r'^      \(excluded\) 21  This function only returns 4',
		 r'^  UnusedStaticFunction  1 warning$', r'^    Analysed\.cpp  1 warning$', r'^      \(excluded\) ' + UNUSED_ROW % (2, 'Unused'), r'^      ' + UNUSED_ROW % (15, 'Dead'), r'^Results selected: StubBody$',
		 r'^Results selected: 2  Sum\(int\*, int\) is never called\.', r'^Status line: Fixed 1 finding of UnusedStaticFunction\.$',
		 r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 6 for review$', r'^  StubBody  4 for review$', r'^      2  This function only returns 1', r'^  UnusedStaticFunction$',
		 r'^      \(excluded\) ' + UNUSED_ROW % (2, 'Unused'), r'^      \(resolved\) ' + UNUSED_ROW % (15, 'Dead'), r'^Results selected: StubBody  4 for review$',
		 r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 6 for review$', r'^  UnusedFunction  2 for review$', r'^Results selected: StubBody  4 for review$',
		 r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 5 for review$', r'^  UnusedStaticFunction  1 warning, last run 2$', r'^      ' + UNUSED_ROW % (2, 'Unused')], [r'ERROR', r'Script step', r', Remove \[']),
	('inspections-resolved', dict(MakeAnalysisCopy(bFixes=True), **{
		#A fix applied from the tab (its menu's and toolbar's Apply Fix, and Alt+Enter) resolves its finding: with Filter
		#Resolved Items, on to start, its row goes, its check's row with its last one, the counts are lower and the next
		#row is selected.  With the filter off its row is dim (its mark in Export's text), and Next Occurrence passes over
		#it.  A finding with no fix has Apply Fix dim, its check Fix All, and Alt+Enter on it is no action of the editor's.
		#Fix All of a check is offered on its row and on a finding of it.  Another configuration chosen, they are dim and
		#Alt+Enter says why.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstoolbar:inspections,resultstool:inspections:Expand All,'
		         'resultsselect:inspections:3,resultsmenu:inspections,edit:key:escape,edit:focus:inspections,command:Refactor.ContextActions,printstatus,'
		         'resultsselect:inspections:36,resultsmenu:inspections,resultsmenuclick:inspections:Apply Fix,answered:1,printstatus,fixed,placesshown,printshownresults:inspections,'
		         'edit:focus:inspections,command:Refactor.ContextActions,answered:2,printstatus,fixed,placesshown,printshownresults:inspections,'
		         'resultsselect:inspections:20,resultstool:inspections:Apply Fix,answered:3,fixed,placesshown,resultstool:inspections:Filter Resolved Items,printshownresults:inspections,'
		         'resultsselect:inspections:15,command:Navigate.NextOccurrence,command:Navigate.NextOccurrence,command:Navigate.NextOccurrence,printshownresults:inspections,'
		         'resultsselect:inspections:27,resultsmenu:inspections,resultsmenuclick:inspections:Fix All of This Check,fixed,placesshown,printstatus,printshownresults:inspections,'
		         'resultstool:inspections:Filter Resolved Items,printshownresults:inspections,'
		         'configuration:Release|Win32,resultsselect:inspections:22,resultsmenu:inspections,edit:key:escape,edit:focus:inspections,command:Refactor.ContextActions,printstatus'}),
		[r'^Toolbar: Rerun, Previous Occurrence\(disabled\), Next Occurrence, Expand All, Collapse All, Apply Fix\(disabled\), .*Filter Resolved Items\(on\), ',
		 r'^Menu Results: .*, Apply Fix \[Alt\+Enter\]\(disabled\), Fix All of This Check\(disabled\), Suppress, Disable Inspection, Set Severity>, Edit Settings$', r'^Status line: There is no fix for this row\.$',
		 r'^Menu Results: .*, Apply Fix \[Alt\+Enter\], Fix All of This Check, Suppress, Disable Inspection, Set Severity>, Edit Settings$', r'^Status line: Deleted Unused: 1 declaration in 1 file\.$',
		 r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 14 for review$', r'^  UnusedStaticFunction  1 warning$', r'^    Analysed\.cpp  1 warning$', r'^      ' + UNUSED_ROW % (8, 'Dead'),
		 r'^Results selected: ' + UNUSED_ROW % (8, 'Dead'), r'^Status line: Deleted Dead: 1 declaration in 1 file\.$', r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 14 for review$',
		 r'^Results selected: 37  No call of Count\(int\)', r'^Status: Deleted EShade::SH_Green: ', r'^Status: Deleted EShade::SH_Blue: ',
		 r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 13 for review$', r'^  \(resolved\) UnusedEnumerator$', r'^    \(resolved\) Analysed\.cpp$', r"^      \(resolved\) 23  2 of EShade's 3 enumerators",
		 r'^  \(resolved\) UnusedStaticFunction$', r'^      \(resolved\) ' + UNUSED_ROW % (8, 'Dead'), r'^Results selected: 41  Run\(\) is never called\.',
		 r'^Menu Results: .*, Apply Fix \[Alt\+Enter\]\(disabled\), Fix All of This Check, Suppress\(disabled\), Disable Inspection, Set Severity>, Edit Settings$', r'^Status line: Fixed 2 findings of UnusedParameter\.$',
		 r'^      35  Count\(int\) is called only by functions that are never run', r'^      41  Run\(\) is never called\.', r'^  \(resolved\) UnusedParameter$', r'^Results selected: UnusedParameter$',
		 r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 11 for review$', r'^  UnusedFunction  3 for review$', r'^  UnusedResult  1 for review$', r'^Results selected: UnusedResult  1 for review$',
		 r'^Menu Results: .*, Apply Fix \[Alt\+Enter\]\(disabled\), Fix All of This Check\(disabled\), Suppress, Disable Inspection, Set Severity>, Edit Settings$', r'^Status line: Analyse Solution read Debug\|Win32 and the configuration is now Release\|Win32: '],
		[r'ERROR']),
	('inspections-group', dict(MakeAnalysisCopy(bFolder=True), **{
		#Group by Severity puts the checks under Warnings and For review, and Group by Directory a check's files under
		#their folders; alone, together and neither.  The finding selected stays selected, and the settings keep the
		#options.  Rerun runs it again with them, and is dim while a run is going.
		'WAIT_INDEX': '1', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'command:Build.Analyse,analysed,resultstoolbar:inspections,resultstool:inspections:Expand All,resultsselect:inspections:3,'
		         'resultstool:inspections:Group by Severity,printshownresults:inspections,resultstool:inspections:Group by Directory,printshownresults:inspections,'
		         'resultstool:inspections:Group by Severity,printshownresults:inspections,printsettings,'
		         'edit:analysisdelay:60000,resultstool:inspections:Rerun,resultstoolbar:inspections,command:Build.Cancel,analysed,resultstool:inspections:Rerun,analysed,resultstoolbar:inspections,printshownresults:inspections'}),
		[r'^Toolbar: Rerun, Previous Occurrence\(disabled\), Next Occurrence, Expand All, Collapse All, Apply Fix\(disabled\), Edit Settings, Group by Severity, Group by Directory, Filter Resolved Items\(on\), Preview\(on\), Navigate with Single Click, Autoscroll from Source, Export',
		 r'^Analysis\.vcxproj in Debug\|Win32  5 warnings 6 for review$', r'^  Warnings  5 warnings$', r'^    DuplicatedCode  2 warnings$', r'^      Copied\.cpp  2 warnings$', r"^        2  Sum's body ", r'^    UnusedStaticFunction  3 warnings$', r'^      Nested\.cpp  1 warning$',
		 r'^  For review  6 for review$', r'^    StubBody  4 for review$', r"^Results selected: 2  Sum's body ",
		 r'^  Warnings  5 warnings$', r'^    UnusedStaticFunction  3 warnings$', r'^      .*Analysis  2 warnings$', r'^        Analysed\.cpp  2 warnings$', r'^          ' + UNUSED_ROW % (2, 'Unused'), r'^      Tools  1 warning$', r'^        Nested\.cpp  1 warning$', r'^          ' + UNUSED_ROW % (1, 'Nested'),
		 r'^  For review  6 for review$', r"^Results selected: 2  Sum's body ",
		 r'^Analysis\.vcxproj in Debug\|Win32  5 warnings 6 for review$', r'^  DuplicatedCode  2 warnings$', r'^    .*Analysis  2 warnings$', r'^  UnusedStaticFunction  3 warnings$', r'^    Tools  1 warning$', r'^      Nested\.cpp  1 warning$', r"^Results selected: 2  Sum's body ",
		 r'^  <InspectionResults GroupBySeverity="false" GroupByDirectory="true" FilterResolved="true" NavigateWithSingleClick="false" Preview="true" ',
		 r'^Toolbar: Rerun\(disabled\), ', r'^Toolbar: Rerun, .*, Group by Severity, Group by Directory\(on\), Filter Resolved Items\(on\), ', r'^  UnusedStaticFunction  3 warnings, last run 3$', r'^    Tools  1 warning$', r"^Results selected: 2  Sum's body "],
		[r'ERROR', r'Script step']),
	('inspections-finding', dict(MakeAnalysisCopy(bFixes=True), **{
		#The right side for the selected finding: its fix's button, named for what it does, its whole message, and its code
		#under them; only the message and the code for one with no fix.  A row that groups others has none of it.  The
		#button makes the fix, as Apply Fix does.  Another configuration chosen, it is dim.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:printinspectiondetail,resultstool:inspections:Expand All,'
		         'resultsselect:inspections:36,edit:printinspectiondetail,resultsselect:inspections:7,edit:printinspectiondetail,resultsselect:inspections:14,edit:printinspectiondetail,resultsselect:inspections:20,edit:printinspectiondetail,'
		         'resultsselect:inspections:36,edit:inspectionfix,answered:1,fixed,placesshown,printstatus,edit:printinspectiondetail,'
		         'configuration:Release|Win32,edit:printinspectiondetail'}),
		[r'^Buttons:$',
		 r'^Buttons: \[Safe Delete Unused\(\)\] \[Suppress\]$', r'^Message: Unused\(\) is static and nothing in its file calls it, so nothing can\.  Delete it \(Safe Delete\)\.$',
		 r'^Buttons: \[Merge Sum\(\) and Total\(\)\] \[Suppress\]$', r"^Message: Sum's body is the same as Total \(Copied\.cpp:16\)\.  Keep one and call it from the others\.$",
		 r'^Buttons: \[Suppress\]$', r'^Message: This function only returns ',
		 r'^Buttons: \[Safe Delete EShade::SH_Green, EShade::SH_Blue\] \[Suppress\]$', r"^Message: 2 of EShade's 3 enumerators are never used: ",
		 r'^Status: Deleted Unused: 1 declaration in 1 file\.$', r'^Buttons: \[Safe Delete Dead\(\)\] \[Suppress\]$', r'^Message: Dead\(\) is static ',
		 r'^Buttons: \[Safe Delete Dead\(\)\]\(disabled\) \[Suppress\]$', r'^Message: Dead\(\) is static '],
		[r'ERROR', r'Script step']),
	('inspections-merge', dict(MakeAnalysisCopy(), **{
		#DuplicatedCode's fix is Merge Duplicates, with its dialog: Total goes, and the findings of both are resolved
		#together.  Undone, both come back; redone, both are resolved again.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:printfixes,resultstool:inspections:Expand All,resultsselect:inspections:3,editsdone,edit:inspectionfix,answered:1,fixed,placesshown,printstatus,'
		         'printshownresults:inspections,edit:undo,placesshown,printshownresults:inspections,edit:redo,placesshown,printshownresults:inspections,edit:saveall,printdisklines:Copied.cpp'}),
		[r'^  Merge Sum\(\) and Total\(\)$', r'^  Merge Total\(\) and Sum\(\)$', r'^Dialog \[Merge Duplicates\] answered OK$', r'^Status line: Merged Total into Sum: deleted, nothing called it\.$',
		 r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 6 for review$', r'^  DuplicatedCode  2 warnings$', r"^      2  Sum's body ", r"^      16  Total's body ", r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 6 for review$',
		 r'^13\|\}$', r'^1[34] lines$'],
		[r'ERROR', r'Script step', r'^\d+\|int Total']),
	('inspections-merge-all', dict(MakeMergeCopiesCopy(), **{
		#Fix All: Total and AddUp are made one with Sum, and theirs are the findings fixed.  SumShorts can't be, so its
		#finding and Sum's keep their fix, which has only each other in it now.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,edit:fixall:DuplicatedCode,fixed,placesshown,printstatus,edit:printnotfixed,edit:printfixes,printshownresults:inspections'}),
		[r"^Status line: Fixed 2 findings of DuplicatedCode; 2 weren't \(they keep their fix\)\.$", r"^  Merge SumShorts\(\) and 3 others: Can't merge SumShorts: asValues is short\*, and int\* in Sum\.$",
		 r"^  Merge Sum\(\) and SumShorts\(\): Can't merge the duplicates of Sum: ", r'^  Merge Sum\(\) and SumShorts\(\)$', r'^  Merge SumShorts\(\) and Sum\(\)$', r'^  DuplicatedCode  2 warnings$'],
		[r'ERROR', r'Script step', r'^Dialog']),
	('inspections-extract', dict(MakeMergeRunsCopy(), **{
		#DuplicatedCode's fix for a run of statements is Extract Method, from any of its findings: CMixer's three are calls
		#of the new function, the one in its other file too, and the findings of the three are resolved.  CShaker's is
		#another class's: it is left, and its finding, which says so when its fix is asked for again.  Then the functions
		#of no class, found though lines above them have moved.
		'WAIT_INDEX': '1', 'OPEN': 'Mixer.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Mingle|type:Bend', 'DIALOG_ANSWER': 'OK|OK',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,resultsselect:inspections:9,edit:printinspectiondetail,editsdone,edit:inspectionfix,answered:1,fixed,placesshown,printstatus,'
		         'edit:printfixes,printshownresults:inspections,resultsselect:inspections:6,edit:printinspectiondetail,editsdone,edit:inspectionfix,printstatus,'
		         'resultsselect:inspections:3,editsdone,edit:inspectionfix,answered:2,fixed,placesshown,printstatus,edit:printfixes,edit:saveall,printdisklines:Mixer.h,printdisklines:Mixer.cpp,printdisklines:MixerMore.cpp'}),
		[r'^Buttons: \[Extract Method from 4 places\] \[Suppress\]$', r'^Dialog \[Extract Method\] answered OK$', r'^Status line: Extracted int CMixer::Mingle\(int iFirst, int iSecond\)\.  2 other places it was written are calls of it too\.$',
		 r'^Fixes: 3$', r'^  DuplicatedCode  3 warnings$', r'^Buttons: \[Extract Method\] \[Suppress\]$', r'^Message: These 6 statements of CShaker::Shake ',
		 r"^Status line: Can't extract a method: the statements aren't in two places any more: run Analyse Solution again",
		 r'^Status line: Extracted int Bend\(int iBase, int iTimes\)\.  1 other place it was written is a call of it too\.$', r'^Fixes: 1$',
		 r'^20\|\tint\t\tMingle\(int iFirst, int iSecond\);$', r'^8\|int Bend\(int iBase, int iTimes\)$', r'^26\|\tiWide = Bend\(iBase, iTimes\);$', r'^36\|\tiThin = Bend\(iFrom, iBy\);$',
		 r'^52\|\tiMix = Mingle\(iFirst, iSecond\);$', r'^61\|int CMixer::Mingle\(int iFirst, int iSecond\)$', r'^79\|\tiFold = Mingle\(iOne, iTwo\);$', r'^9\|\tiLate = Mingle\(iLeft, iRight\);$'],
		[r'ERROR', r'Script step']),
	('inspections-extract-all', dict(MakeMergeRunsCopy(), **{
		#Fix All can't name a function: the runs keep their fix, and it says why.
		'WAIT_INDEX': '1', 'OPEN': 'Mixer.cpp', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:fixall:DuplicatedCode,fixed,printstatus,edit:printnotfixed'}),
		[r"^Status line: Fixed 0 findings of DuplicatedCode; 6 weren't \(they keep their fix\)\.$", r'^  Extract Method from 4 places: Extract Method needs a name for the function: apply its fix from the finding\.$'],
		[r'ERROR', r'Script step', r'^Dialog']),
	('inspections-merge-all-literals', dict(MakeMergeTotalCopy(), **{
		#Fix All can't name a parameter: Total, whose literal differs, keeps its fix, and AddUp is still made one with Sum.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,edit:fixall:DuplicatedCode,fixed,placesshown,printstatus,edit:printnotfixed,edit:printfixes'}),
		[r"^Status line: Fixed 1 finding of DuplicatedCode; 3 weren't \(they keep their fix\)\.$",
		 r"^  Merge Total\(\) and 2 others: Can't merge the duplicates of Total: its literals differ: 2, and 5 in Total; a parameter for them needs a name, which its fix from the finding asks for\.$",
		 r'^  Merge Total\(\) and 2 others$'],
		[r'ERROR', r'Script step', r'^Dialog']),
	('inspections-extract-literals', dict(MakeMergeRunsLiteralsCopy(), **{
		#Runs whose literals differ: the function is given a parameter for each, named in the dialog, and each place's call
		#its values.
		'WAIT_INDEX': '1', 'OPEN': 'Mixer.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Mingle,tab,type:iMask,enter,down,type:iFactor,enter', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,resultsselect:inspections:5,edit:printinspectiondetail,editsdone,edit:inspectionfix,answered:1,fixed,placesshown,printstatus,'
		         'edit:printfixes,edit:saveall,printdisklines:Mixer.h,printdisklines:Mixer.cpp,printdisklines:MixerMore.cpp'}),
		[r'^Buttons: \[Extract Method from 4 places\] \[Suppress\]$', r'^Status line: Extracted int CMixer::Mingle\(int iFirst, int iSecond, int iMask, int iFactor\)\.  2 other places it was written are calls of it too\.$', r'^Fixes: 3$',
		 r'^20\|\tint\t\tMingle\(int iFirst, int iSecond, int iMask, int iFactor\);$', r'^44\|\tiMix = Mingle\(iFirst, iSecond, 15, 3\);$', r'^61\|\tmiLow = iMix & iMask;$', r'^62\|\tiMix = iMix \* iFactor \+ iSecond;$',
		 r'^71\|\tiFold = Mingle\(iOne, iTwo, 7, 3\);$', r'^9\|\tiLate = Mingle\(iLeft, iRight, 15, 4\);$'],
		[r'ERROR', r'Script step']),
	('inspections-edited', dict(MakeAnalysisCopy(), **{
		#A finding whose line is edited says so, dim and still counted; a line put in above it, and an edit undone, leave it
		#as it was.  Its line deleted with its function, it is where that was, and back in its place when that is undone.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,'
		         'edit:replace:2|Unused|Unwanted,placesshown,printstatus,printshownresults:inspections,edit:undo,placesshown,printshownresults:inspections,'
		         'edit:caret:2:1,edit:key:enter,placesshown,printshownresults:inspections,edit:undo,placesshown,'
		         'edit:selecttext:15:1-19:1,edit:keys:Delete,placesshown,printshownresults:inspections,edit:undo,placesshown,printshownresults:inspections'}),
		#edited: marked, and counted; undone: not
		[r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^      2  This function only returns 1: .*its calls\.  changed since the run$',
		 r'^      9  This function only returns 2: .*its calls\.$', r'^      2  Unused\(\) is static .*\(Safe Delete\)\.  changed since the run$',
		 r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^      2  This function only returns 1: .*its calls\.$', r'^      2  Unused\(\) is static .*\(Safe Delete\)\.$',
		 #a line put in above
		 r'^Analysis\.vcxproj in Debug', r'^      3  This function only returns 1: .*its calls\.$', r'^      3  Unused\(\) is static .*\(Safe Delete\)\.$',
		 #deleted, and undone
		 r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^      15  This function only returns 3: .*its calls\.  changed since the run$',
		 r'^      17  This function only returns 4: .*its calls\.$', r'^      15  Dead\(\) is static .*\(Safe Delete\)\.  changed since the run$',
		 r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^      15  This function only returns 3: .*its calls\.$', r'^      21  This function only returns 4: .*its calls\.$',
		 r'^      15  Dead\(\) is static .*\(Safe Delete\)\.$'],
		[r'ERROR', r'Script step', r'(returns [24]:|Total|Sum).*changed since']),
	('inspections-fix-undone', dict(MakeAnalysisCopy(bFixes=True), **{
		#A fix undone brings its finding back, which says it has changed and has no fix until the next run; redone, it is
		#resolved again.  A fix of two symbols is undone with the first of them.  A suppression undone leaves the finding as
		#it was, with its fix.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,'
		         'resultsselect:inspections:36,editsdone,edit:inspectionfix,answered:1,fixed,placesshown,printshownresults:inspections,'
		         'edit:undo,placesshown,resultsselect:inspections:36,edit:printinspectiondetail,printshownresults:inspections,edit:redo,placesshown,printshownresults:inspections,'
		         'resultsselect:inspections:36,edit:inspectionsuppress,placesshown,printshownresults:inspections,edit:undo,placesshown,resultsselect:inspections:36,edit:printinspectiondetail,printshownresults:inspections,'
		         'resultsselect:inspections:20,editsdone,edit:inspectionfix,answered:3,fixed,placesshown,printshownresults:inspections,edit:undo,placesshown,printshownresults:inspections'}),
		#fixed, undone, redone
		[r'^Status: Deleted Unused: 1 declaration in 1 file\.$', r'^  UnusedStaticFunction  1 warning$',
		 r'^Buttons: \[Suppress\]$', r'^Message: Unused\(\) .*  \(changed since the run\)$', r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 14 for review$',
		 r'^      2  Unused\(\) is static .*  changed since the run$', r'^      15  Dead\(\) is static .*\(Safe Delete\)\.$', r'^Results selected: 2  Unused\(\) .*  changed since the run$',
		 r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 14 for review$', r'^  UnusedStaticFunction  1 warning$', r'^      8  Dead\(\) is static .*\(Safe Delete\)\.$',
		 #suppressed, and undone
		 r'^Status: Suppressed UnusedStaticFunction\.$', r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 14 for review$',
		 r'^Buttons: \[Safe Delete Dead\(\)\] \[Suppress\]$', r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 14 for review$', r'^      8  Dead\(\) is static .*\(Safe Delete\)\.$',
		 #two symbols' fix, and the second undone
		 r'^Status: Deleted EShade::SH_Green: ', r'^Status: Deleted EShade::SH_Blue: ', r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 13 for review$',
		 r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 14 for review$', r"^      30  2 of EShade's 3 enumerators .*  changed since the run$"],
		[r'ERROR', r'Script step', r'Dead\(\).*changed since', r'being brought up to date']),
	('inspections-undo-places', dict(MakeAnalysisCopy(), **{
		#An edit of several places, a Replace All, is undone and redone in each of them: the findings on the lines between
		#them, which it doesn't touch, keep their lines.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,edit:focus:editor,command:Edit.Replace,'
		         'edit:findbar:text:return,edit:findbar:replace:return\\n\\t\\t,edit:findbar:regex,edit:findbar:replaceall,placesshown,printstatus,printshownresults:inspections,edit:undo,placesshown,printshownresults:inspections,'
		         'edit:redo,placesshown,printshownresults:inspections'}),
		#replaced
		[r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^      2  Unused\(\) is static .*\(Safe Delete\)\.$', r'^      17  Dead\(\) is static .*\(Safe Delete\)\.$',
		 #undone
		 r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^      2  This function only returns 1: .*its calls\.$', r'^      9  This function only returns 2: .*its calls\.$',
		 r'^      15  This function only returns 3: .*its calls\.$', r'^      21  This function only returns 4: .*its calls\.$', r'^      15  Dead\(\) is static .*\(Safe Delete\)\.$',
		 #redone
		 r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^      17  Dead\(\) is static .*\(Safe Delete\)\.$'],
		[r'ERROR', r'Script step', r'changed since']),
	('inspections-merge-all-undone', dict(MakeMergeCopiesCopy(), **{
		#A fix of several edits in one file, undone: AddUp's body and an #include above it are put back each in its own
		#place, so its finding is on its line again.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,edit:fixall:DuplicatedCode,fixed,placesshown,edit:undo,placesshown,printshownresults:inspections,'
		         'edit:redo,placesshown,printshownresults:inspections'}),
		[r'^  DuplicatedCode  4 warnings$', r"^      6  AddUp's body ", r"^      5  Sum's body ", r"^      20  Total's body ", r"^      34  SumShorts's body ",
		 r'^  DuplicatedCode  2 warnings$', r"^      5  Sum's body ", r"^      19  SumShorts's body "],
		[r'ERROR', r'Script step']),
	('inspections-outside', dict(MakeAnalysisCopy(), **{
		#A file changed outside the IDE, not open and then open: each of its findings says it has changed, and no other
		#file's.  Another run finds what is there now.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'command:Build.Analyse,analysed,resultstool:inspections:Expand All,diskreplace:Copied.cpp|int Total|\\nint Total,waitexternal,placesshown,printshownresults:inspections,'
		         'diskreplace:Analysed.cpp|return 4|return 5,waitexternal,placesshown,printshownresults:inspections,command:Build.Analyse,analysed,printshownresults:inspections'}),
		[r'^Status: Changed outside the IDE: Copied\.cpp\.$', r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r"^      2  Sum's body .*  changed since the run$",
		 r"^      16  Total's body .*  changed since the run$", r'^      2  This function only returns 1: .*its calls\.$', r'^      2  Sum\(int\*, int\) .*  changed since the run$', r'^      15  Dead\(\) is static .*\(Safe Delete\)\.$',
		 r'^Status: Changed outside the IDE: Analysed\.cpp \(read again\)\.$', r'^Analysis\.vcxproj in Debug\|Win32  4 warnings 6 for review$', r'^      2  This function only returns 1: .*  changed since the run$',
		 r'^      15  Dead\(\) is static .*  changed since the run$',
		 r'^  DuplicatedCode  2 warnings, last run 2$', r"^      17  Total's body is the same as Sum \(Copied\.cpp:2\)\..*others\.$", r'^      21  This function only returns 5: .*its calls\.$', r'^      15  Dead\(\) is static .*\(Safe Delete\)\.$'],
		[r'ERROR', r'Script step', r'nothing noticed', r'not watching']),
	('inspections-suppress', dict(MakeAnalysisCopy(), **{
		#Suppress writes a //noinspection comment on a line of its own above the declaration the finding is in, indented as
		#it is, and resolves the finding; a second check's on the same declaration is added to the comment there.  One undo
		#takes a comment out.  The next run finds neither.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,'
		         'resultsselect:inspections:18,resultsmenu:inspections,resultsmenuclick:inspections:Suppress,printstatus,placesshown,edit:printline:14,edit:printline:15,edit:printline:16,printshownresults:inspections,'
		         'resultsselect:inspections:9,edit:inspectionsuppress,printstatus,placesshown,edit:printline:15,edit:undo,edit:printline:15,edit:undo,edit:printline:15,edit:redo,edit:redo,edit:printline:15,'
		         'command:Build.Analyse,analysed,printshownresults:inspections,printbuild'}),
		[r'^Menu Results: .*, Apply Fix \[Alt\+Enter\], Fix All of This Check, Suppress, Disable Inspection, Set Severity>, Edit Settings$', r'^Status: Suppressed UnusedStaticFunction\.$',
		 r'^Line 14: \[\]$', r'^Line 15: \[//noinspection UnusedStaticFunction\]$', r'^Line 16: \[static int Dead\(void\)\]$',
		 r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 6 for review$', r'^      16  This function only returns 3', r'^  UnusedStaticFunction  1 warning$',
		 r'^Status: Suppressed StubBody\.$', r'^Line 15: \[//noinspection UnusedStaticFunction, StubBody\]$', r'^Line 15: \[//noinspection UnusedStaticFunction\]$',
		 r'^Line 15: \[static int Dead\(void\)\]$', r'^Line 15: \[//noinspection UnusedStaticFunction, StubBody\]$',
		 r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 5 for review$', r'^  StubBody  3 for review, last run 4$', r'^  UnusedStaticFunction  1 warning, last run 2$',
		 r'^Analysed 2 files: 3 warnings, 5 for review, 3 suppressed\.$', r'^  UnusedStaticFunction \(warning\): 1, last run 2, 2 suppressed$'],
		[r'ERROR', r'Script step']),
	('inspections-suppress-dim', dict(MakeIncludesCopy(), **{
		#On an #include's finding Suppress is dim, on the menu and at the right: no comment reaches one.
		'WAIT_INDEX': '1', 'OPEN': 'Sink.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,'
		         'resultsselect:inspections:8,resultsmenu:inspections,edit:printinspectiondetail,edit:inspectionsuppress,printstatus,printshownresults:inspections'}),
		[r'^Menu Results: .*, Suppress\(disabled\), Disable Inspection, Set Severity>, Edit Settings$', r'^Buttons: \[Optimise #includes of Main\.cpp\] \[Suppress\]\(disabled\)$', r'^Status line: $', r'^Includes\.vcxproj in Debug\|Win32  16 for review$'],
		[r'ERROR', r'Script step', r'^Status: Suppressed']),
	('inspections-suppress-comment', dict(MakeStaleCommentCopy(), **{
		#A finding in a comment that is in no declaration: Suppress says why it writes nothing, and the finding stays.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultstool:inspections:Expand All,'
		         'resultsselect:inspections:3,edit:printinspectiondetail,edit:inspectionsuppress,printstatus,printshownresults:inspections'}),
		[r'^Buttons: \[Suppress\]$', r'^Message: The comment names EHue::HU_Gone', r"^Status: The finding can't be suppressed: it is in no declaration or statement a comment can go above\.$",
		 r'^  StaleCommentName  1 for review$'],
		[r'ERROR', r'Script step', r'^Status: Suppressed', r'^Unsaved at exit']),
	('inspections-report', dict(MakeAnalysisCopy(bFixes=True), **{
		#The right side for the selected check: its name and tier, what it finds and what to do, over it Fix All of This
		#Check, dim or not, where its findings have fixes.  A link to another page opens it.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,'
		         'resultsselect:inspections:1,edit:printinspectiondetail,resultsselect:inspections:2,edit:printinspectiondetail,resultsselect:inspections:9,edit:printinspectiondetail,resultsselect:inspections:0,edit:printinspectiondetail,'
		         'resultsselect:inspections:2,edit:inspectionlink:Extract Method,wait:100,edit:print'}),
		[r'^Buttons: \[Disable Inspection\]$', r'^Heading 0-0 level 1 "DeadCluster"$', r'^Paragraph 2-2 "For review"i$', r'^Paragraph 4-4 "A program.s function that only functions never run call', r'^Paragraph 6-6 "What to do:"b " Delete them ',
		 r'^Buttons: \[Fix All of This Check\] \[Disable Inspection\]$', r'^Heading 0-0 level 1 "DuplicatedCode"$', r'^Paragraph 2-2 "Warning"i$', r'^Paragraph 6-6 "What to do:"b .* "Merge Duplicates"@0 .* "Extract Method"@1 ',
		 r'^Buttons: \[Fix All of This Check\] \[Disable Inspection\]$', r'^Heading 0-0 level 1 "UnusedStaticFunction"$', r'^Paragraph 4-4 "A function declared " "static"c ', r'"Safe Delete"@0 ',
		 r'^Buttons:$', r'extract\.md \(focus\) line \d+: \[## Extract Method\]$'],
		[r'ERROR', r'Script step', r'has no link']),
	('inspections-report-website', dict(MakeOpenedCopy(), **{
		#The right button on a page's link in a check's report offers Open on Website, which gives the page's address to the
		#system's program (Open.sh here).
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,resultsselect:inspections:1,edit:inspectionlinkmenu:Extract Method,edit:inspectionlinkclick:Open on Website,printstatus,'
		         'diskfile:Opened.txt,printdisklines:Opened.txt,edit:print'}),
		[r'^Menu Link: Open on Website$', r'^Status: Opened https://hcp65\.co\.za/ide/refactoring/extract/#extract-method in the browser\.$', r'https://hcp65\.co\.za/ide/refactoring/extract/#extract-method$'],
		[r'ERROR', r'Script step', r'has no link', r'to click$', r'\.md']),
	('inspections-report-reference', dict(MakePtrCopy(True), **{
		#A class a report names is a link to it when the solution has it.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,printresults:inspections,resultsselect:inspections:1,edit:printinspectiondetail,edit:inspectionlink:Ptr,wait:100,edit:print'}),
		[r'^  NamingConvention  1 warning$', r'^Heading 0-0 level 1 "NamingConvention"$', r'"Ptr"c@\d+ ', r'Copied\.cpp \(focus\) line 3: \[class Ptr\]$'],
		[r'ERROR', r'Script step', r'has no link']),
	('inspections-report-no-reference', dict(MakePtrCopy(False), **{
		#And plain text, not an error, when it hasn't.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,printresults:inspections,resultsselect:inspections:1,edit:printinspectiondetail,edit:inspectionlink:Ptr,wait:100,edit:print'}),
		[r'^  UnusedField  1 for review$', r'^Heading 0-0 level 1 "UnusedField"$', r' "Ptr"c " reported with no fix', r'^The report has no link Ptr$'],
		[r'ERROR', r'Script step', r'"Ptr"c@']),
	('inspections-profile', dict(MakeAnalysisCopy(szProfile='# Not wanted here.\nStubBody off\nDuplicatedCode off\nNoSuchCheck off\n'), **{
		#A .inspections file beside the solution turns checks off: their findings aren't in the tab, they have no count, and
		#the summary names them and a name that is no check.  Open in an editor and changed, it is read as the editor has it.
		'WAIT_INDEX': '1', 'OPEN': '.inspections',
		'DEBUG': 'command:Build.Analyse,analysed,printshownresults:inspections,printbuild,edit:replace:2|StubBody off|UnusedFunction off,edit:print,command:Build.Analyse,analysed,printshownresults:inspections,printbuild'}),
		[r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 2 for review$', r'^  UnusedFunction  2 for review$', r'^  UnusedStaticFunction  2 warnings$',
		 r'^Results selected: ', r'^Analysed 2 files: 2 warnings, 2 for review, 1 suppressed\.$', r'^Turned off by \S*\.inspections: StubBody, DuplicatedCode$',
		 r'^\S*\.inspections:4:1: warning: NoSuchCheck is no check of Analyse\'s\.$',
		 r'^Analysis\.vcxproj in Debug\|Win32  2 warnings 4 for review$', r'^  StubBody  4 for review$', r'^  UnusedStaticFunction  2 warnings, last run 2$',
		 r'^Results selected: ', r'^  StubBody \(review\): 4$', r'^Turned off by \S*\.inspections: UnusedFunction, DuplicatedCode$'],
		[r'ERROR', r'Script step', r'^  DuplicatedCode \(']),
	('inspections-disable', dict(MakeAnalysisCopy(bFolder=True, szProfile='# Ours.\n'), **{
		#Disable Inspection writes the selected finding's check to the .inspections file beside the solution, and resolves
		#its findings, but for one in a folder whose own file turns it on; from a check's report too.  The next run leaves
		#them out.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp',
		'DEBUG': 'command:Build.Analyse,analysed,resultstool:inspections:Expand All,resultsselect:inspections:17,resultsmenu:inspections,resultsmenuclick:inspections:Disable Inspection,printstatus,printdisklines:.inspections,printshownresults:inspections,'
		         'resultsselect:inspections:1,edit:printinspectiondetail,command:Build.Analyse,analysed,printshownresults:inspections,printbuild'}),
		[r', Suppress, Disable Inspection, Set Severity>, Edit Settings$', r'^Status: UnusedStaticFunction is turned off in \S*[/\\]Analysis[/\\]\.inspections\.$', r'^Status line: UnusedStaticFunction is turned off',
		 r'^1\|# Ours\.$', r'^2\|UnusedStaticFunction off$', r'^2 lines$', r'^Analysis\.vcxproj in Debug\|Win32  3 warnings 6 for review$',
		 r'^  UnusedStaticFunction  1 warning$', r'^    Nested\.cpp  1 warning$', r'^Buttons: \[Fix All of This Check\] \[Disable Inspection\]$', r'^Heading 0-0 level 1 "DuplicatedCode"$',
		 r'^  UnusedStaticFunction  1 warning, last run 3$', r'^Analysed 3 files: 3 warnings, 6 for review, 0 suppressed\.$',
		 r'^Turned off by \S*\.inspections: UnusedStaticFunction$'],
		[r'ERROR', r'Script step', r'Changed outside the IDE', r'is static and nothing in its file calls it.*\n.*is static and nothing']),
	('inspections-severity', dict(MakeAnalysisCopy(bFolder=True, szProfile='# Ours.\n'), **{
		#Set Severity writes the selected check's severity to the .inspections file beside the solution and moves its
		#findings under it at once, but for one in a folder whose own file names the check, so the check is under both; its
		#report says the severity it is built with.  The next run has the same.  Default takes the line out, and so does
		#choosing the check's own severity.  A check whose findings all move stays selected.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp',
		'DEBUG': 'command:Build.Analyse,analysed,resultstool:inspections:Group by Severity,resultsselect:inspections:3,resultsmenu:inspections,resultsmenuclick:inspections:Set Severity/For Review,printstatus,printdisklines:.inspections,printresults:inspections,edit:printinspectiondetail,'
		         'command:Build.Analyse,analysed,printresults:inspections,printbuild,'
		         'resultsselect:inspections:7,resultsmenu:inspections,resultsmenuclick:inspections:Set Severity/Default,printstatus,printdisklines:.inspections,printresults:inspections,'
		         'resultsselect:inspections:5,resultsmenu:inspections,resultsmenuclick:inspections:Set Severity/Warning,printstatus,printshownresults:inspections,edit:printinspectiondetail,'
		         'resultsmenu:inspections,resultsmenuclick:inspections:Set Severity/For Review,printstatus,printdisklines:.inspections'}),
		[r'^Menu Results/Set Severity: Warning, For Review, Default$', r'^Status: UnusedStaticFunction is set for review in \S*[/\\]Analysis[/\\]\.inspections\.$', r'^1\|# Ours\.$', r'^2\|UnusedStaticFunction review$', r'^2 lines$',
		 r'^  Warnings  3 warnings$', r'^    UnusedStaticFunction  1 warning$', r'^      Nested\.cpp  1 warning$', r'^  For review  8 for review$', r'^    UnusedStaticFunction  2 for review$', r'^      Analysed\.cpp  2 for review$',
		 r'^Heading 0-0 level 1 "UnusedStaticFunction"$', r'^Paragraph 2-2 "For review \(built in: Warning\)"i$',
		 r'^    UnusedStaticFunction  1 warning$', r'^    UnusedStaticFunction  2 for review$', r'^  UnusedStaticFunction: 1 warning, 2 for review, last run 3, 1 suppressed$', r'^Severities set by \S*\.inspections: UnusedStaticFunction review$',
		 r'^Status: UnusedStaticFunction has its own severity again, a warning\.$', r'^1\|# Ours\.$', r'^1 lines$', r'^    UnusedStaticFunction  3 warnings, last run 3$', r'^  For review  6 for review$',
		 r'^Status: StubBody is made a warning in \S*[/\\]Analysis[/\\]\.inspections\.$', r'^  Warnings  9 warnings$', r'^    StubBody  4 warnings, last run 4$', r'^Results selected: StubBody  4 warnings, last run 4$', r'^Paragraph 2-2 "Warning \(built in: For review\)"i$',
		 r'^Status: StubBody has its own severity again, for review\.$', r'^1 lines$'],
		[r'ERROR', r'Script step', r'Changed outside the IDE', r'StubBody (warning|review)$']),
	('inspections-settings', dict(MakeAnalysisCopy(szProfile='# Ours.\nStubBody off  # placeholders are wanted\n'), **{
		#Settings' Inspections page: every check, ticked unless the .inspections file turns it off, its severity, and the
		#selected one's report.  Edit Settings in the tab shows it with the selected check.  OK writes the ticks changed,
		#keeping the file's comments, and leaves the tab as it is.
		'WAIT_INDEX': '1', 'OPEN': '.inspections', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK', 'INSPECTIONS_EDITS': 'print;tick:StubBody;tick:UnusedLocal;select:ThreadRole;print',
		'DEBUG': 'command:Build.Analyse,analysed,resultsselect:inspections:1,resultsmenu:inspections,resultsmenuclick:inspections:Edit Settings,answered:1,printdisklines:.inspections,edit:print,printshownresults:inspections'}),
		[r'^Inspections page: 101 checks, off: StubBody$', r'^Ticks can be changed$', r'^Selected: DuplicatedCode, Warning$', r'^Heading 0-0 level 1 "DuplicatedCode"$',
		 r'^Inspections page: 101 checks, off: UnusedLocal$', r'^Selected: ThreadRole, For review$', r'^Heading 0-0 level 1 "ThreadRole"$', r'^Dialog \[Settings\] answered OK$',
		 r'^1\|# Ours\.$', r'^2\|UnusedLocal off$', r'^2 lines$', r'\.inspections line 3: \[\]$', r'^  DuplicatedCode  2 warnings$'],
		[r'ERROR', r'Script step', r'Changed outside the IDE', r'\|StubBody']),
	('inspections-settings-severity', dict(MakeAnalysisCopy(bFolder=True, szProfile='# Ours.\nStubBody warning  # ours to write\nUnusedLocal off\nDuplicatedCode warning\n'), **{
		#The page's severities: chosen from the column's two, written by OK, and the check's own takes its line out.  A
		#check turned off stays off whatever its severity, a line that says a check's own is left, and the folders with a
		#file of their own are named.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK', 'SETTINGS_PAGE': 'Inspections',
		'INSPECTIONS_EDITS': 'select:StubBody;print;severity:StubBody;severity:ThreadRole;severity:UnusedLocal;select:ThreadRole;print',
		'DEBUG': 'command:File.Settings,answered:1,printdisklines:.inspections'}),
		[r'^Inspections page: 101 checks, off: UnusedLocal$', r'^Severities changed: StubBody$', r'^Folders with a file of their own, which can say otherwise: Tools$', r'^Selected: StubBody, Warning$', r'^Paragraph 2-2 "Warning \(built in: For review\)"i$',
		 r'^Severities changed: ThreadRole UnusedLocal$', r'^Selected: ThreadRole, Warning$', r'^Paragraph 2-2 "Warning \(built in: For review\)"i$', r'^Dialog \[Settings\] answered OK$',
		 r'^1\|# Ours\.$', r'^2\|UnusedLocal off$', r'^3\|DuplicatedCode warning$', r'^4\|ThreadRole warning$', r'^4 lines$'],
		[r'ERROR', r'Script step', r'\|StubBody']),
	('inspections-settings-none', dict(MakeAnalysisCopy(szProfile='# Ours.\n'), **{
		#With no solution open there is no file: the ticks can't be changed, and OK writes nothing.
		'WAIT_INDEX': '1', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK', 'SETTINGS_PAGE': 'Inspections', 'INSPECTIONS_EDITS': 'tick:StubBody;severity:StubBody;print',
		'DEBUG': 'printdisklines:.inspections,command:File.CloseSolution,command:File.Settings,answered:1'}),
		[r'^1\|# Ours\.$', r'^Inspections page: 101 checks, off:$', r'^Severities changed:$', r"^Ticks can't be changed$", r'^Dialog \[Settings\] answered OK$'],
		[r'ERROR', r'Script step', r'is turned off']),
]
