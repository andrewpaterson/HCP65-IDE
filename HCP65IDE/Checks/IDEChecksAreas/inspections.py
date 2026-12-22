#The IDE checks of the Inspection Results tab: what Build > Analyse Solution found, in the Problems tool window.  The run
#itself, its progress and its summary in the Build tab are building.py's analyse checks.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
from IDEChecks import *
from .building import MakeAnalysisCopy


#An UnusedStaticFunction finding's row, at a line, of a function.
UNUSED_ROW = r'%d  %s\(\) is static and nothing in its file calls it, so nothing can\.  Delete it \(Safe Delete\)\.$'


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
]
