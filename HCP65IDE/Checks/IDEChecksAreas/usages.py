#The IDE checks of Find Usages, Find in Files, Replace, the results windows and Find Duplicates.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, os, shutil, tempfile
from IDEChecks import *


def MakeFindDuplicatesCopy():
	#A copy of Input/FindDuplicates (CLedger, in Ledger.cpp, and CBook, in Book.cpp, whose functions are written again
	#in each other with other names: a whole body, a run of statements, an expression and one with other literals), to
	#find duplicates in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'FindDuplicates')
	shutil.copytree(os.path.join(HERE, 'Input', 'FindDuplicates'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'FindDuplicates.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeQuickInfoSeparatorCopy():
	#A copy of Input/QuickInfo whose Paint.cpp ends with a number with a digit separator and a comment on its line
	#(CleanupPlan3 A16).
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'QuickInfo')
	shutil.copytree(os.path.join(HERE, 'Input', 'QuickInfo'), szFolder)
	with open(os.path.join(szFolder, 'Paint.cpp'), 'a', newline='') as cFile:
		cFile.write("\n\nint giPaintThousand = 1'000;  //Paint\n")
	return {'SOLUTION': os.path.join(szFolder, 'QuickInfo.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


THIS_CLASS_KERNEL = ('class CShape\n'
                     '{\n'
                     'public:\n'
                     '\tvoid Draw(void);\n'
                     '\tvoid Move(void);\n'
                     '};\n'
                     'void CShape::Draw(void) { }\n'
                     'void CShape::Move(void) { Draw(); }\n'
                     'class COther\n'
                     '{\n'
                     'public:\n'
                     '\tvoid Paint(CShape* p);\n'
                     '};\n'
                     'void COther::Paint(CShape* p) { p->Draw(); }\n'
                     'int main(void) { CShape c; c.Draw(); return 0; }\n')


CHECKS = [
	('usages-rename', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usages,references,renamable'},
		[r'^Usages of IsParentheses and 1 override  3 usages$',
		 r'^  Call  3 usages$', r'^    BaseLib  3 usages$', r'^      Calculator\.cpp  3$', r'^        CCalculator  3$', r'^          391: ',
		 r'^          415: ', r'^          445: ',
		 r'^References to IsParentheses and 1 override  7 references$',
		 r'^  Definition  2 references$', r'^  Declaration  2 references$', r'^      CalcParentheses\.h  1$', r'^          42: ',
		 r'^  Call  3 references$',
		 r'^Rename: IsParentheses \[CCalcParentheses::IsParentheses\(\) const\] at 7 places, 1 overrides$'], [r'\[declaration\]']),
	('usages-files-only', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,references,usagegroups:c,usages'},
		[r'^References to IsParentheses and 1 override  7 references$',
		 r'^  CalcExpression\.cpp  1$', r'^    60: .*\[definition\]$', r'^  CalcExpression\.h  1$', r'^    37: .*\[declaration\]$',
		 r'^  CalcParentheses\.cpp  1$', r'^  CalcParentheses\.h  1$', r'^  Calculator\.cpp  3$', r'^    391: ', r'^    415: ', r'^    445: ',
		 r'^Usages of IsParentheses and 1 override  3 usages$', r'^  Calculator\.cpp  3$', r'^    CCalculator  3$', r'^      391: '],
		[r'BaseLib  ', r'Call  ']),
	('usages-enter', {
		#Enter in the Find Usages tree goes to the selected usage, as double clicking it does: the second of Calculator.cpp's.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages,focus:usages,select:3,key:enter'},
		[r'^  Calculator\.cpp  3$', r'^    415: ', r'Calculator\.cpp \(focus\) line 415: '], []),
	('usages-jump-to-declaration', {
		#F4 in the Find Usages tree goes to the symbol's definition, as IntelliJ's goes to the declaration, whichever usage
		#is selected.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages,focus:usages,select:3,key:f4'},
		[r'^    415: ', r'CalcParentheses\.cpp \(focus\) line 72: '], [r'Calculator\.cpp \(focus\)']),
	('usages-first-selected', {
		#Find Usages selects the first usage and gives the tree the keys, for enter to go to it; grouped again, the usage
		#selected stays selected.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14',
		'EDIT': 'usagegroups:,usages,printselected,select:3,usagegroups:c,printselected,usagegroups:,usages,key:enter'},
		[r'^Selected: 391: ', r'^Selected: 415: ', r'Calculator\.cpp \(focus\) line 391: '], [r'^Selected: none']),
	('usages-next-occurrence', {
		#Control+Alt+Down and Up in the Find Usages tree go to the next and previous usage, each opened in its editor with
		#the tree keeping the keys; past the last nothing moves.  (The editor opened has the keys by the time the script
		#runs, so the tree is given them again.)
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:usages,command:Navigate.NextOccurrence,edit:printselected,edit:printselection,command:Navigate.NextOccurrence,edit:printselected,'
		         'command:Navigate.NextOccurrence,printstatus,edit:printselected,command:Navigate.PreviousOccurrence,edit:printselected,edit:print'},
		[r'^Selected: 415: ', r'^Selection: \[IsParentheses\] on line 415, caret line 415$', r'^Selected: 445: ',
		 r'^Status line: No usages after this one\.$', r'^Selected: 445: ', r'^Selected: 415: ', r'Calculator\.cpp line 415: '],
		[r'not enabled', r'Calculator\.cpp \(focus\)']),
	('usages-step-from-editor', {
		#From a source editor, Control+Alt+Down steps through Find Usages, the one tool window seen with something to step
		#to, from the usage selected; the editor opened has the keys, so it goes on from there.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:editor,command:Navigate.NextOccurrence,edit:printselected,command:Navigate.NextOccurrence,'
		         'edit:printselected,edit:printselection,command:Navigate.PreviousOccurrence,edit:printselected,edit:print'},
		[r'^Selected: 415: ', r'^Selected: 445: ', r'^Selection: \[IsParentheses\] on line 445, caret line 445$', r'^Selected: 415: ',
		 r'Calculator\.cpp \(focus\) line 415: '],
		[r'not enabled', r'Nothing to step through']),
	('usages-step-behind-build', {
		#Find Usages behind the Build tab can't be seen, and Build has nothing: from the editor nothing steps.  In the IDE's
		#own layout, where they are tabbed together, whatever the user's is.  The first usage, a page's, stays selected.
		'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'command:Window.ResetLayout,edit:focus:build,edit:focus:editor,command:Navigate.NextOccurrence,printstatus,edit:printselected,edit:print'},
		[r'^Status line: Nothing to step through: ', r'^Selected: \d+: ### \[`CCalcExpression::IsParentheses`\]$', r'CalcParentheses\.h \(focus\) line 42: '],
		[r'Calculator\.cpp.* line \d+: \[']),
	('usages-step-tree-order', dict(MakeUsagesKernel(), **{
		#A class's lines are together under its node, so the tree's order isn't the file's: Control+Alt+Down steps down
		#the tree, from line 2 to CA's other line, 4, before lines 3 and 5.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usagegroups:c,usages',
		'DEBUG': 'edit:focus:usages,command:Navigate.NextOccurrence,edit:printselected,command:Navigate.NextOccurrence,edit:printselected,'
		         'command:Navigate.NextOccurrence,edit:printselected'}),
		[r'^Usages of F  4 usages$', r'^  Kernel\.cpp  4$', r'^    CA  2$', r'^      2: class CA ', r'^      4: int CA::N', r'^    3: int G', r'^    5: int main',
		 r'^Selected: 4: ', r'^Selected: 3: ', r'^Selected: 5: '], [r'not enabled']),
	('usages-regroup-after-reindex', dict(MakeUsagesKernel(), **{
		#A usage keeps the class it was found in: grouped by class while the index is being built again, CA's are still
		#under CA.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usagegroups:,usages,reindexall,usagegroups:c,printusages'}),
		[r'^Usages of F  4 usages$', r'^  Kernel\.cpp  4$', r'^    2: ', r'^Usages of F  4 usages$', r'^  Kernel\.cpp  4$', r'^    CA  2$', r'^      2: ', r'^      4: '], []),
	('usages-same-file-names', dict(MakeUsagesKernel(USAGES_KERNEL,
		{'A/Same.cpp': 'int F(void);\nint SA(void) { return F(); }\n', 'B/Same.cpp': 'int F(void);\nint SB(void) { return F(); }\n'}), **{
		#Files are in the order of their names, and two of one name are told apart by their folders, after their counts.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usagegroups:,usages'}),
		[r'^Usages of F  6 usages$', r'^  Kernel\.cpp  4$', r'^  Same\.cpp  1  .*[/\\]A$', r'^    2: int SA', r'^  Same\.cpp  1  .*[/\\]B$', r'^    2: int SB'],
		[r'Kernel\.cpp  4  ']),
	('usages-follow-edits', dict(MakeUsagesKernel(), **{
		#A usage follows its file's edits: two lines put in at the top, and "x = " before the F on what was line 3, the
		#step to it selects F on line 5, and the tree, once the edits have stopped, says 5.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:focus:editor,edit:caret:1:1,edit:key:enter,edit:key:enter,edit:caret:5:15,edit:type:int x = ,placesshown,edit:printusages,'
		         'command:Navigate.NextOccurrence,edit:printselection,edit:printselected'}),
		[r'^Usages of F  4 usages$', r'^    2: class CA', r'^    3: int G', r'^Usages of F  4 usages$', r'^    4: class CA',
		 r'^    5: int G\(void\) \{ int x = return F\(\); \}$', r'^    6: int CA::N', r'^    7: int main',
		 r'^Selection: \[F\] on line 5, caret line 5$', r'^Selected: 5: int G'], [r'not enabled']),
	('usages-include-in-folder', dict(MakeUsagesKernel(
		'int F(void);\n#include "A/Inner.h"\nint F(void) { return SA(); }\n', {'A/Inner.h': 'inline int SA(void) { return F(); }\n'}), **{
		#A header included by a path with a folder, from beside the file that includes it, is indexed: F's usage in it is
		#found, and Control+B on SA goes to it there.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usagegroups:,usages',
		'DEBUG': 'edit:caret:3:22,command:Navigate.GoToSource,edit:print,printindexing'}),
		[r'^Usages of F  1 usage$', r'^  Inner\.h  1$', r'^    1: inline int SA', r'Inner\.h \(focus\) line 1: ', r'^Indexing: \d+ ms, 0 units with problems$'],
		[r'not enabled', r'No definition found']),
	('usages-groups-kept', dict(MakeUsagesKernel(), **{
		#Find Usages' groups are kept when they change, for the next time the IDE is run.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'SETTINGS': MakeSettingsFile(), 'EDIT': 'usagegroups:c,usages',
		'DEBUG': 'printsettings'}),
		[r'^  Kernel\.cpp  4$', r'^    CA  2$', r'^Settings file:$', r'<FindUsages GroupByType="false" GroupByProject="false" GroupByClass="true"'], []),
	('results-settings-kept', dict(MakeUsagesKernel(), **{
		#The Hierarchy's, Bookmarks' and Problems' panes keep their settings, as the other results windows do
		#(CleanupPlan3 G1, question 10: their toggles wrote the settings file with nothing of theirs).
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'resultstool:hierarchy:Navigate with Single Click,resultstool:bookmarks:Navigate with Single Click,resultstool:problems:Navigate with Single Click,printsettings'}),
		[r'^Settings file:$', r'<Hierarchy CallScope="Solution" NavigateWithSingleClick="true"', r'<Bookmarks NavigateWithSingleClick="true"', r'<Problems NavigateWithSingleClick="true"'], []),
	('results-settings-read', dict(MakeUsagesKernel(), **{
		#Those kept come back as the IDE starts.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Hierarchy NavigateWithSingleClick="true"/>\n  <Bookmarks NavigateWithSingleClick="true"/>\n  <Problems NavigateWithSingleClick="true"/>\n</Settings>\n'),
		'DEBUG': 'resultstoolbar:hierarchy,resultstoolbar:bookmarks,resultstoolbar:problems'}),
		[r'Navigate with Single Click\(on\)', r'Navigate with Single Click\(on\)', r'Navigate with Single Click\(on\)'], [r'Navigate with Single Click\(off\)']),
	('usages-groups-read', dict(MakeUsagesKernel(), **{
		#Those kept come back as the IDE starts: by usage type alone here, and the one the file doesn't say stays on.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usages',
		'SETTINGS': MakeSettingsFile('<Settings>\n  <FindUsages GroupByProject="false" GroupByClass="false"/>\n</Settings>\n')}),
		[r'^Usages of F  4 usages$', r'^  Call  4 usages$', r'^    Kernel\.cpp  4$', r'^      2: class CA'], [r'^\s+Kernel  4 usages$', r'^\s+CA  2$']),
	('usages-many-files-open', dict(MakeUsagesKernel(USAGES_KERNEL, {'Aaa.cpp': ManyUsages('A', 600), 'Bbb.cpp': ManyUsages('B', 600)}), **{
		#However many usages there are (1204 here) the tree's files start open: the top, the three files and every line
		#can be seen (the tree only has components for the rows in view).  A step from Aaa.cpp's last line goes to
		#Bbb.cpp's first.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usagegroups:,usages,printrows,printselected,select:601',
		'DEBUG': 'edit:focus:usages,command:Navigate.NextOccurrence,edit:printselected,edit:printrows'}),
		[r'^Usages of F  1204 usages$', r'^  Aaa\.cpp  600$', r'^  Bbb\.cpp  600$', r'^  Kernel\.cpp  4$', r'^Rows: 1208$',
		 r'^Selected: 2: int A0\(void\)', r'^Selected: 2: int B0\(void\)', r'^Rows: 1208$'], [r'not enabled']),
	('usages-thousands-open', dict(MakeUsagesKernel(USAGES_KERNEL, {'Big.cpp': ManyUsages('A', 20000)}), **{
		#20,004 usages, 20,000 of them in one file: closed and opened again, laid out, painted and scrolled to the
		#end, each in under a second (timeusagetree).  Before the tree only had components for the rows in view,
		#opening them took 4.8 seconds.  Closing them left the top node selected, the open node the selected line was in.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:5', 'EDIT': 'usagegroups:,usages,printrows,timeusagetree,printselected'}),
		[r'^Usages of F  20004 usages$', r'^  Big\.cpp  20000$', r'^Rows: 20007$',
		 r'^Usage tree: 20007 rows, open \d{1,3} ms, layout \d{1,3} ms, paint \d{1,3} ms, scroll \d{1,3} ms$', r'^Selected: Usages of F  20004 usages$'], []),
	('usages-keys', {
		#Find Usages' keys, and Jump to Source's, are bound: F4, Alt+F7 and Control+Alt+Down and Up.
		'DEBUG': 'printkeys'},
		[r'^Keys: Window\.JumpToSource F4 bound$', r'^Keys: Navigate\.FindUsages Alt\+F7 bound$',
		 r'^Keys: Navigate\.NextOccurrence Control\+Alt\+Cursor Down bound$', r'^Keys: Navigate\.PreviousOccurrence Control\+Alt\+Cursor Up bound$',
		 r'^Keys: Navigate\.Back Control\+Alt\+Cursor Left bound$', r'^Keys: Navigate\.Forward Control\+Alt\+Cursor Right bound$'],
		[r'NOT BOUND']),
	('usages-typing', {
		#Space in the Find Usages tree does nothing: it doesn't go to the usage as enter does (the user, 2026-11-12).
		#A character typed finds a row of the tree (nav-type-to-find-usages); neither is given to the editor, whose file
		#they were once typed into: the editor doesn't get the keys and its line is as it was.
		'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages,focus:usages,select:3,key:space,key:type:ab'},
		[r'^    415: ', r'CalcParentheses\.h line 42: \[\tbool\t\tIsParentheses\(void\) const override;\]$'],
		[r'Calculator\.cpp.* line \d+: \[', r'CalcParentheses\.h.*\(focus\)', r'CalcParentheses\.h \*', r' ab\]']),
	('usages-single-click', {
		#With Navigate with Single Click a usage is opened as it is selected, and the tree keeps the keys; without, selecting
		#one opens nothing.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14',
		'EDIT': 'usagegroups:,usages,focus:usages,select:3,print,usagesingleclick:on,select:4,print'},
		[r'CalcParentheses\.h line 42: ', r'Calculator\.cpp line 445: '], [r'line 415: \[', r'Calculator\.cpp \(focus\)']),
	('find-jump-to-source', {
		#The Find tool window's results are of nothing declared: F4 opens the selected one, as enter does.
		'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Open in Find Window', 'DEBUG': 'find:0:calculatorparser,answered:1,edit:key:f4,edit:print'},
		[r'CalculatorParser\.h \(focus\) line 41: '], [r'ERROR']),
	('usages-escape', {
		#Escape in the Find Usages tree gives the keys back to the editor, where they were.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usages,focus:usages,select:3,key:escape'},
		[r'^    415: ', r'CalcParentheses\.h \(focus\) line 42: '], [r'Calculator\.cpp.* line \d+: \[']),
	('find-duplicates-function', dict(MakeFindDuplicatesCopy(), **{
		#With nothing selected, the function the caret is in (CLedger::Add): the places its whole body is written, its
		#variables and parameters with other names (CBook::Merge).
		'WAIT_INDEX': '1', 'OPEN': 'Ledger.cpp',
		'DEBUG': 'edit:caret:15:2,edit:duplicates'}),
		[r'^Status: Find Duplicates: 1 place found\.$', r'^Duplicates of CLedger::Add in the solution  1 place, 1 part$',
		 r'^  The whole body, 5 statements, 22 tokens  1 place$', r'^    Book\.cpp  1 place$', r'^      6: int iJoined;$'],
		[r'Ledger\.cpp  ']),
	('find-duplicates-runs', dict(MakeFindDuplicatesCopy(), **{
		#A function whose body isn't written whole anywhere (CLedger::Tally): the run of its first three statements is
		#(CBook::Recount's, which does more after them), listed once, not again for the loop's block inside it.  With
		#a minimum it is bigger than, nothing.
		'WAIT_INDEX': '1', 'OPEN': 'Ledger.cpp',
		'DEBUG': 'edit:caret:27:2,edit:duplicates,edit:duplicatesize:30:200,edit:duplicates'}),
		[r'^Status: Find Duplicates: 1 place found\.$', r'^Duplicates of CLedger::Tally in the solution  1 place, 1 part$',
		 r'^  Lines 24 to 33, 7 statements, 42 tokens  1 place$', r'^    Book\.cpp  1 place$', r'^      17: int j;$',
		 r'^Status: Find Duplicates: no duplicates found\.$', r'^Duplicates of CLedger::Tally in the solution  0 places, 0 parts$'],
		[r'iEvery \+= psItem', r'The whole body']),
	('find-duplicates-selected', dict(MakeFindDuplicatesCopy(), **{
		#Selected statements (Add's first two) are found as a run of statements; a selected expression (Distance's) is
		#found inside another statement (Scaled's assignment).  In the current file only, neither is.
		'WAIT_INDEX': '1', 'OPEN': 'Ledger.cpp',
		'DEBUG': 'edit:selecttext:15:2-16:23,edit:duplicates,edit:selecttext:40:9-40:26,edit:duplicates,edit:duplicatescope:4,edit:duplicates'}),
		[r'^Duplicates of the statements at line 15 to 16 in the solution  1 place$', r'^  Book\.cpp  1 place$', r'^    8: iJoined = iP \+ iQ;$',
		 r"^Duplicates of 'iX \* iX \+ iY \* iY' in the solution  1 place$", r'^    36: iLength = iX \* iX \+ iY \* iY;$',
		 r"^Duplicates of 'iX \* iX \+ iY \* iY' in Ledger\.cpp  0 places$"],
		[]),
	('find-duplicates-literals', dict(MakeFindDuplicatesCopy(), **{
		#Literals must be the same (Offset's iA * 4 + 16 isn't Shift's iZ * 8 + 32), unless they may differ, when a
		#number is any number; a name is never a literal (Kept's iA * 4 + miRate isn't found either way).
		'WAIT_INDEX': '1', 'OPEN': 'Ledger.cpp',
		'DEBUG': 'edit:selecttext:46:9-46:20,edit:duplicates,edit:duplicatescope:0:l,edit:duplicates'}),
		[r'^Status: Find Duplicates: no duplicates found\.$', r"^Duplicates of 'iA \* 4 \+ 16' in the solution  0 places$",
		 r"^Duplicates of 'iA \* 4 \+ 16' in the solution  1 place$", r'^    43: return iZ \* 8 \+ 32;$'],
		[r'miRate;$']),
	('find-duplicates-settings', dict(MakeFindDuplicatesCopy(), **{
		#Settings' Find Duplicates page: the minimums and the tick, kept by OK and written with the settings.
		'SETTINGS': MakeSettingsFile(), 'DUPLICATES_EDITS': 'statements:4;tokens:12;literals:on', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:printduplicatesettings,clickmenu:File/Settings...,answered:1,edit:printduplicatesettings'}),
		[r'^Duplicates settings: Solution, literals the same, at least 3 statements and 20 tokens$', r'^Dialog \[Settings\] answered OK$',
		 r'^Duplicates settings: Solution, literals may differ, at least 4 statements and 12 tokens$'],
		[]),
	('refactoring-settings', dict(MakeFindDuplicatesCopy(), **{
		#Settings' Refactoring page: the units Optimise #includes checks a header's change in, kept by OK and written
		#with the settings; one that isn't a number keeps what there was (IncludesPlan.txt E1).
		'SETTINGS': MakeSettingsFile(), 'REFACTORING_EDITS': 'units:5', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:printincludesettings,clickmenu:File/Settings...,answered:1,edit:printincludesettings'}),
		[r'^Optimise #includes settings: 20 units checked$', r'^Dialog \[Settings\] answered OK$', r'^Optimise #includes settings: 5 units checked$'],
		[]),
	('refactoring-settings-not-number', dict(MakeFindDuplicatesCopy(), **{
		'SETTINGS': MakeSettingsFile(), 'REFACTORING_EDITS': 'units:many', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/Settings...,answered:1,edit:printincludesettings'}),
		[r'^Dialog \[Settings\] answered OK$', r'^Optimise #includes settings: 20 units checked$'],
		[]),
	('indexing-settings', dict(MakeFindDuplicatesCopy(), **{
		#Settings' Indexing page: the threads to index on, kept by OK and written with the settings, for the next indexing;
		#to begin with, as many as the memory holds.
		'WAIT_INDEX': '1', 'SETTINGS': MakeSettingsFile(), 'INDEXING_EDITS': 'threads:3', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'printindexingthreads,clickmenu:File/Settings...,answered:1,printindexingthreads'}),
		[r'^Indexing threads: 0 set, ([1-9]|1[0-2]) used$', r'^Dialog \[Settings\] answered OK$', r'^Indexing threads: 3 set, ([1-9]|1[0-2]) used$'],
		[]),
	('indexing-settings-too-many', dict(MakeFindDuplicatesCopy(), **{
		#More threads than the page takes keeps what there was.
		'SETTINGS': MakeSettingsFile(), 'INDEXING_EDITS': 'threads:65', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/Settings...,answered:1,printindexingthreads'}),
		[r'^Dialog \[Settings\] answered OK$', r'^Indexing threads: 0 set, '],
		[]),
	('indexing-settings-read', dict(MakeFindDuplicatesCopy(), **{
		#The settings are read before the solution is indexed, so its first indexing runs the threads they say.
		'WAIT_INDEX': '1', 'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Indexing Threads="2"/>\n</Settings>\n'),
		'DEBUG': 'printindexingthreads'}),
		[r'^Indexing threads: 2 set, 2 used$'],
		[]),
	('find-duplicates-dialog', dict(MakeFindDuplicatesCopy(), **{
		#Control+Alt+Shift+D on the Edit menu: the dialog says what it looks for, and Find lists what it found in the
		#Duplicates tool window; its first place opens with a click.  searched waits for the search to end (CleanupPlan2 K3).
		'WAIT_INDEX': '1', 'OPEN': 'Ledger.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:caret:15:2,command:Edit.FindDuplicates,answered:1,searched,edit:printduplicates,edit:duplicateopen,printtabs'}),
		[r'^Dialog \[Find Duplicates\] answered OK$', r'^Duplicates of CLedger::Add in the solution  1 place, 1 part$', r'^      6: int iJoined;$',
		 r'^Tabs: Ledger\.cpp >Book\.cpp$'],
		[]),
	('find-duplicates-cancel-rerun', dict(MakeFindDuplicatesCopy(), **{
		#The dialog cancelled for another selection: Rerun looks for what the last search did (CleanupPlan3 W8: the
		#cancelled selection was kept, and Rerun looked for it).
		'WAIT_INDEX': '1', 'OPEN': 'Ledger.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|Cancel',
		'DEBUG': 'edit:caret:15:2,command:Edit.FindDuplicates,answered:1,searched,edit:selecttext:40:9-40:26,command:Edit.FindDuplicates,answered:2,'
		         'resultstool:duplicates:Rerun,searched,edit:printduplicates'}),
		[r'^Dialog \[Find Duplicates\] answered OK$', r'^Dialog \[Find Duplicates\] answered Cancel$', r'^Duplicates of CLedger::Add in the solution  1 place, 1 part$'],
		[r"^Duplicates of 'iX"]),
	('usages-row-parts', {
		#A usage's row has its line number dim, the usage's own text in the match font and the rest of its line's
		#keywords coloured; a group's count is dim, a file has its icon, and what is noted of a usage is dim.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,references,usageparts'},
		[r'^  CalcParentheses\.h\{d:  1\} \(icon\)$', r'^    \{d:42: \}\{k:bool\}  \{m:IsParentheses\}\(\{k:void\}\) \{k:const\} \{k:override\};\{d:  \[declaration\]\}$',
		 r'^  Calculator\.cpp\{d:  3\} \(icon\)$', r'^    \{d:415: \}\{k:if\} \(pcExpression->\{m:IsParentheses\}\(\)\)$'], [r'\{\?:', r'ERROR']),
	('usages-preview', {
		#Beside the tree the selected usage's file is shown at its line, coloured as an editor is; stepping to another
		#usage shows that; with the preview off nothing is shown.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14',
		'EDIT': 'usagegroups:,usages,usagepreview,focus:usages', 'DEBUG': 'command:Navigate.NextOccurrence,edit:usagepreview,edit:usagepreview:off,edit:usagepreview,edit:usagepreview:on,edit:usagepreview'},
		[r'^Preview: Calculator\.cpp line 391 of \d+ \[if \(\(\*ppcExpression\)->IsParentheses\(\)\)\] coloured$',
		 r'^Preview: Calculator\.cpp line 415 of \d+ \[if \(pcExpression->IsParentheses\(\)\)\] coloured$', r'^Preview: hidden$',
		 r'^Preview: Calculator\.cpp line 415 of '], [r'Preview: none', r'ERROR']),
	('find-preview', {
		#The Find tool window has the same preview.
		'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Open in Find Window', 'DEBUG': 'find:0:calculatorparser,answered:1,printfindpreview'},
		[r'^Preview: CalculatorParser\.h line 41 of \d+ \[class CCalculatorParser\] coloured$'], [r'ERROR']),
	('usages-toolbar', {
		#The tool window's toolbar: Previous Occurrence is dim on the first usage; Next Occurrence steps and the tree keeps
		#the keys; a grouping's button turns the group on, and is on while it is; Preview and Navigate with Single Click
		#turn on and off; Rerun finds the usages again.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14',
		'EDIT': 'usagegroups:,usages,usagetoolbar,usagetool:Next Occurrence,printselected,usagetoolbar,usagetool:Group by Project,usagetoolbar,printusages,'
		        'usagetool:Preview,usagetool:Navigate with Single Click,usagetoolbar,usagetool:Collapse All,printrows,usagetool:Expand All,printrows,usagetool:Rerun,printusages'},
		[r'^Toolbar: Rerun, Previous Occurrence\(disabled\), Next Occurrence, Expand All, Collapse All, Group by Usage Type, Group by Project, Group by Class, Show Read Access\(on\), Show Write Access\(on\), Preview\(on\), Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab, Scope$',
		 r'^Selected: 415: ', r'^Toolbar: Rerun, Previous Occurrence, Next Occurrence, ', r'Group by Project\(on\), Group by Class, Show Read Access\(on\), Show Write Access\(on\), Preview\(on\)',
		 r'^  BaseLib  3 usages$', r'Preview, Navigate with Single Click\(on\), Autoscroll from Source, Export\.\.\., Pin Tab, Scope$', r'^Rows: 1$', r'^Rows: 6$',
		 r'^Usages of IsParentheses and 1 override  3 usages$', r'^  BaseLib  3 usages$', r'^      415: '], [r'No tool button', r'ERROR']),
	('usages-tabs', {
		#Find Usages shows what it finds in the tab chosen unless it is pinned: then in a new tab, the pinned one kept.  A
		#tab that isn't pinned is used again, in its place.  A tab chosen shows its own usages; its cross closes it, pinned
		#or not.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14',
		'EDIT': 'usagegroups:,usages,usagetabs,usagetool:Pin Tab,usagetoolbar,usagetabs,focus:editor,caret:41:14,usages,usagetabs,usagetoolbar,'
		        'focus:editor,caret:40:14,usages,usagetabs,usagetab:* IsParentheses,usagetabs,printusages,usageclosetab:* IsParentheses,usagetabs,printusages'},
		[r'^Usage tabs: >IsParentheses$', r'Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab\(on\), Scope$', r'^Usage tabs: >\* IsParentheses$',
		 r'^Usages of SetExpression', r'^Usage tabs: \* IsParentheses, >SetExpression$', r'Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab, Scope$',
		 r'^Usages of Evaluate', r'^Usage tabs: \* IsParentheses, >Evaluate$',
		 r'^Usage tabs: >\* IsParentheses, Evaluate$',
		 r'^Usages of IsParentheses and 1 override  3 usages$', r'^Usage tabs: >Evaluate$', r'^Usages of Evaluate'], [r'ERROR', r'SetExpression, .*Evaluate|Evaluate, .*SetExpression']),
	('usages-scope-current-file', {
		#Find Usages' scope: with Current File the usages in other files aren't in the tree, whose first row says the scope.
		#The symbol is declared in CalcParentheses.h and only used in Calculator.cpp.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usagescope:4,usages,usagescope:4,references'},
		[r'^No usages of IsParentheses and 1 override in CalcParentheses\.h$',
		 r'^References to IsParentheses and 1 override in CalcParentheses\.h  1 reference$', r'^    42: bool  IsParentheses\(void\) const override;'],
		[r'Calculator\.cpp', r'hidden', r'ERROR']),
	('usages-scope-project', {
		#The Project scope is the active file's project; Find All References uses the scope too.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usagescope:1,references'},
		[r'^References to IsParentheses and 1 override in BaseLib  7 references$', r'^  Calculator\.cpp  3$'], [r'ERROR']),
	('usages-scope-directory', {
		#A directory's scope: nothing of the symbol's is in a directory it isn't used in.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'FIND_DIRECTORY': os.path.join(ROOT, 'CommonLibraries', 'Libraries', 'WindowLib'),
		'EDIT': 'usagegroups:,usagescope:2,usages'},
		[r'^No usages of IsParentheses and 1 override in .*WindowLib$'], [r'Calculator\.cpp', r'ERROR']),
	('usages-settings-declarations', {
		#Find Usages (Alt+F7) has the declarations with the usages when its settings say so.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'EDIT': 'usagegroups:,usagescope:0:d,usagesonly,printusages'},
		[r'^References to IsParentheses and 1 override  7 references$'], [r'ERROR']),
	('usages-settings-dialog', {
		#Find Usages Settings: its dialog, answered Find, finds the usages of the symbol at the caret.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14', 'DIALOG_ANSWER': 'OK',
		'EDIT': 'usagegroups:', 'DEBUG': 'command:Navigate.FindUsagesSettings,answered:1,edit:printusages'},
		[r'^Dialog \[Find Usages Settings\] answered OK$', r'^Usages of IsParentheses and 1 override  3 usages$'], [r'ERROR']),
	('usages-scope-menu', {
		#The toolbar's Scope: a menu of the scopes (the startup solution's too: with one solution open it is that one), the tab's saying so; one chosen shows the usages already found that are
		#in it, as the IDE was when they were found, and choosing the solution's shows them all again.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:14',
		'EDIT': 'usagegroups:,references,usagetool:Scope,usagescopemenu,usagescopemenu:3,printusages,usagetool:Scope,usagescopemenu,usagescopemenu:0,printusages'},
		[r'^References to IsParentheses and 1 override  7 references$', r'^Scope menu \(open\): Solution  \(shown\), Startup Solution, Project, Current File, Open Files, Directory, This Class$',
		 r'^References to IsParentheses and 1 override in CalcParentheses\.h  1 reference$',
		 r'^Scope menu \(open\): Solution, Startup Solution, Project, Current File  \(shown\), Open Files, Directory, This Class$',
		 r'^References to IsParentheses and 1 override  7 references$'], [r'ERROR']),
	('usages-template-arguments', dict(MakeUsagesKernel(
		'class CFoo { public: int miX; };\n'
		'template<class M> class CHolder { public: M* mp; };\n'
		'template<class M> M* New(void) { return 0; }\n'
		'template<class M = CFoo> class CDefault { };\n'
		'CHolder<CFoo> gcHolder;\n'
		'CHolder<CHolder<CFoo> > gcNested;\n'
		'class CDerived : public CHolder<CFoo> { };\n'
		'typedef CHolder<CFoo> HFoo;\n'
		'int main(void) { CFoo* p = New<CFoo>(); CHolder<CFoo*> c; return (int)sizeof(CHolder<CFoo>); }\n'), **{
		#Grouped by usage type, a class used in templates' arguments (a variable's type, nested, a base class's, a
		#typedef's, a function template's call, sizeof) and as a type parameter's default is in Usage in template
		#argument; the local it is the type of isn't.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '1:8', 'EDIT': 'usagegroups:t,usages,printusages'}),
		[r'^Usages of CFoo  9 usages$', r'^  Usage in local variable declaration  1 usage$', r'^  Usage in template argument  8 usages$',
		 r'^      4: template<class M = CFoo> class CDefault', r'^      5: CHolder<CFoo> gcHolder;$'], [r'Unclassified usage']),
	('usages-access-filters', {
		#Show Read Access and Show Write Access, both on to start with: off, a field's usages that read it, or write it, are
		#left out of the tree, whose first row says how many are hidden.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.h', 'CARET': '44:17',
		'EDIT': 'usagegroups:t,usages,usagetoolbar,usagetool:Show Read Access,printusages,usagetoolbar,usagetool:Show Read Access,usagetool:Show Write Access,printusages'},
		[r'^Usages of mpcCalculator  %d usages$' % PARSER_CALCULATORS, r'^  Value read  %d usages$' % (PARSER_CALCULATORS - 2), r'^  Value write  2 usages$', r'Show Read Access\(on\), Show Write Access\(on\), Preview',
		 r'^Usages of mpcCalculator  %d usages  \(%d hidden\)$' % (PARSER_CALCULATORS, PARSER_CALCULATORS - 2), r'^  Value write  2 usages$', r'^      37: mpcCalculator = pcCalculator;$',
		 r'Show Read Access, Show Write Access\(on\), Preview', r'^Usages of mpcCalculator  %d usages  \(2 hidden\)$' % PARSER_CALCULATORS, r'^  Value read  %d usages$' % (PARSER_CALCULATORS - 2)],
		[r'No tool button', r'ERROR']),
	('find-toolbar', {
		#The Find tool window's toolbar has no groupings, and its Replace buttons are for Replace in Files' results; Rerun
		#finds the text again.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Open in Find Window', 'DEBUG': 'find:0:calculatorparser,answered:1,printfindtoolbar,findtool:Rerun,printfind'},
		[r'^Toolbar: Rerun, Previous Occurrence\(disabled\), Next Occurrence, Expand All, Collapse All, Replace All\(disabled\), Replace Selected\(disabled\), Preview\(on\), Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab$',
		 r"^Occurrences of 'calculatorparser' in the solution  %d matches in 2 files$" % (PARSER_PLACES + 1)], [r'No tool button', r'ERROR']),
	('find-row-parts', {
		#The Find tool window's rows: the text found is in the match font whatever its case, and the rest of the line
		#is coloured as code where its own text says how: a directive, a string, keywords, a number.
		'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Open in Find Window', 'DEBUG': 'find:0:calculatorparser,answered:1,printfindparts'},
		[r'^  CalculatorParser\.h\{d:  1 match\} \(icon\)$', r'^    \{d:41: \}\{k:class\} C\{m:CalculatorParser\}$',
		 r'^    \{d:25: \}\{p:#include\} \{s:"\}\{m:CalculatorParser\}\{s:\.h"\}$',
		 r'^    \{d:36: \}memset\(\{k:this\}, \{n:0\}, \{k:sizeof\}\(C\{m:CalculatorParser\}\)\);$'], [r'\{\?:', r'ERROR']),
	('find-in-solution', {
		#Find in Files, whatever the case: the first results with where the text is in each, the first previewed and
		#opened with the text selected, and all of them in the Find tool window.  The pages have it too, however many.
		'WAIT_INDEX': '1', 'FIND': '0:-:calculatorparser'},
		[r'^Find \[calculatorparser\]: \d+ matches in \d+ files', r'^  class CCalculatorParser  \[CalculatorParser\.h 41\]  match 7\+16$',
		 r'^  #include "CalculatorParser\.h"  \[CalculatorParser\.cpp 25\]  match 10\+16$', r'^Preview: CalculatorParser\.h line 41 of ',
		 r'^Opened CalculatorParser\.h 41:24$', r'^Find window: \d+ results', r"^Occurrences of 'calculatorparser' in the solution  \d+ matches in \d+ files$",
		 r'^  CalculatorParser\.h  1 match$', r'^    41: class CCalculatorParser$', r'^  CalculatorParser\.cpp  %d matches$' % PARSER_PLACES], [r'ERROR']),
	('find-match-case', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'FIND': '0:c:calculatorparser'},
		[r'^Find \[calculatorparser\]: Nothing found', r'^Find window: 0 results'], [r'^Opened ', r'ERROR']),
	('find-in-project-words', {
		#In the active file's project, whole words with their case: not CCalculatorParser's.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'FIND': '1:cw:Parse'},
		[r'^Find \[Parse\]: \d+\+? matches in \d+\+? files', r'^  CCalcObject\* CCalculatorParser::Parse\(const char\* szText\)  \[CalculatorParser\.cpp 58\]  match 32\+5$',
		 r"^Occurrences of 'Parse' in BaseLib  \d+ matches in \d+ files"], [r'\[CalculatorParser\.cpp 34\]', r'ERROR']),
	('find-in-directory', {
		#In a directory and under it, whatever is in a project; the preview's header shows its path from the folder above its
		#repository (NextIDEWork.txt item 18).
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'FIND': '2:-:class CCalculatorParser', 'FIND_DIRECTORY': os.path.join(ROOT, 'CommonLibraries', 'Libraries')},
		[r'^Find \[class CCalculatorParser\]: 1 match in 1 file', r'^  class CCalculatorParser  \[CalculatorParser\.h 41\]  match 0\+23$',
		 r'^Preview header: CommonLibraries[/\\]Libraries[/\\]BaseLib[/\\]CalculatorParser\.h$',
		 r"^Occurrences of 'class CCalculatorParser' in .*Libraries  1 match in 1 file$", r'^  CalculatorParser\.h  1 match$'], [r'ERROR']),
	('find-in-current-file', {
		#The Current File scope: only the active file is searched, though others have the text.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'FIND': '4:-:IsParentheses'},
		[r'^Find \[IsParentheses\]: 1 match in 1 file', r'^  bool  IsParentheses\(void\) const override;  \[CalcParentheses\.h 42\]  match 6\+13$',
		 r"^Occurrences of 'IsParentheses' in CalcParentheses\.h  1 match in 1 file$"], [r'Calculator\.cpp', r'ERROR']),
	('usages-macro', dict(MakeMacroSymbolsCopy(), **{
		#A macro is a symbol of the index: Find Usages on a use of one lists its uses (in another macro's body once,
		#however often that is expanded) and its #undef, each in its group, as CLion's.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '13:22', 'EDIT': 'usagegroups:t,usages,printusages'}),
		[r'^Usages of MAX_ITEMS  5 usages$', r'^  Macro uses  4 usages$', r'^    Limits\.h  2$', r'^      6: #define HALF_ITEMS \(MAX_ITEMS / 2\)$',
		 r'^      9: #define LIST_SIZE MAX_ITEMS$', r'^    List\.cpp  1$', r'^      14: return MAX_ITEMS;$', r'^    Main\.cpp  1$',
		 r'^      13: return aiHalf\[0\] \+ MAX_ITEMS;$', r'^  #undef  1 usage$', r'^      16: #undef MAX_ITEMS$'], [r'Unclassified usage', r'ERROR']),
	('usages-macro-tests', dict(MakeMacroSymbolsCopy(), **{
		#A macro tested by defined() and by #ifdef: Tested by #ifdef and defined.
		'WAIT_INDEX': '1', 'OPEN': 'List.cpp', 'CARET': '13:9', 'EDIT': 'usagegroups:t,usages,printusages'}),
		[r'^Usages of USE_CHECKS  2 usages$', r'^  Tested by #ifdef and defined  2 usages$', r'^      8: #if defined\(USE_CHECKS\)$',
		 r'^      13: #ifdef USE_CHECKS$'], [r'Unclassified usage', r'ERROR']),
	('nav-macro', dict(MakeMacroSymbolsCopy(), **{
		#On a macro's use: Highlight Usages in File has its usages in the file (the #undef too), Show Usages lists them
		#all, and Go to Declaration (Control+B) goes to its #define, at its name.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '13:22',
		'DEBUG': 'command:Navigate.HighlightUsages,printstatus,edit:key:escape,command:Navigate.ShowUsages,edit:printchooser,edit:key:escape,'
		         'command:Navigate.GoToSource,edit:print'}),
		[r'^Status line: 2 usages highlighted', r'^Chooser: Usages of MAX_ITEMS  5 usages$', r'^   return aiHalf\[0\] \+ MAX_ITEMS; \| Main\.cpp:13$',
		 r'Limits\.h \(focus\) line 5: \[#define MAX_ITEMS\t16'], [r'ERROR']),
	('nav-macro-go-to-symbol', dict(MakeMacroSymbolsCopy(), **{
		#Go to Symbol lists a macro, by its name, and opens its #define.
		'WAIT_INDEX': '1', 'GOTO': '2:max_it'}),
		[r'^Go to \[max_it\]: 1 results', r'^  MAX_ITEMS ', r'^Opened .*[/\\]Limits\.h$'], [r'ERROR']),
	('info-macro', dict(MakeMacroSymbolsCopy(), **{
		#On a macro's use: Quick Documentation shows its #define and the comment after it, Control held over it its
		##define and where it is, Type Info its value as it is written.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '13:22',
		'DEBUG': 'command:View.QuickDocumentation,edit:printinfo,edit:key:escape,edit:linkhover:13:22,edit:printinfo,edit:linkhover:off,command:View.TypeInfo,edit:printinfo'}),
		[r'^Documentation: \[MAX_ITEMS\]$', r'^  #define MAX_ITEMS 16$', r'^  \[Limits\.h:5\]$', r'^  The most a list holds\.$',
		 r'^Link: \[MAX_ITEMS\] #define MAX_ITEMS 16 \| Limits\.h:5$', r'^Pointer: hand$', r'^Info: type$', r'^  #define MAX_ITEMS 16$'], [r'ERROR']),
	('usages-scope-this-class', dict(MakeUsagesKernel(THIS_CLASS_KERNEL), **{
		#This Class: the usages in the class the caret is in, its definition and its member functions' (Move's call),
		#not those in another class's function or in a free one.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '4:8', 'EDIT': 'usagegroups:,usagescope:6,usages'}),
		[r'^Usages of Draw in CShape  1 usage$', r'^    8: void CShape::Move\(void\) \{ Draw\(\); \}'], [r'    14: ', r'    15: ', r'ERROR']),
	('find-in-this-class', dict(MakeUsagesKernel(THIS_CLASS_KERNEL), **{
		#Find in Files' This Class: the matches in the class's definition and its member functions' definitions, with
		#the caret in one of them; not those outside.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '8:30', 'FIND': '6:c:Draw'}),
		[r'^Find \[Draw\]: 3 matches in 1 file', r'\[Kernel\.cpp 4\]', r'\[Kernel\.cpp 7\]', r'\[Kernel\.cpp 8\]',
		 r"^Occurrences of 'Draw' in CShape  3 matches in 1 file$"], [r'\[Kernel\.cpp 1[45]\]', r'ERROR']),
	('find-in-open-files', {
		#The Open Files scope: the files with an editor's tab.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'FIND': '5:-:IsParentheses'},
		[r'^Find \[IsParentheses\]: \d+ match(es)? in \d+ files?', r'\[CalcParentheses\.h 42\]', r"^Occurrences of 'IsParentheses' in the open files  "],
		[r'\[Calculator\.cpp ', r'ERROR']),
	('find-dialog-open-in-find-window', {
		#The dialog shown, and Open in Find Window clicked.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Open in Find Window', 'DEBUG': 'find:0:calculatorparser,answered:1,printfind'},
		[r'^Dialog \[Find in Files\] answered Open in Find Window$', r"^Occurrences of 'calculatorparser' in the solution  %d matches in 2 files$" % (PARSER_PLACES + 1),
		 r'^    41: class CCalculatorParser$'], [r'ERROR']),
	('find-bar', {
		#Find (Control+F): a bar over the code, its field the word at the caret.  Every match is counted and marked on
		#the scroll bar (a mark for each line with one), the first from the caret selected.  Enter goes to the next and
		#Shift+Enter to the previous, round the ends.  What is typed is searched for as it is typed; Match Case, Words
		#and Regex change what matches, and are written with the settings; what isn't a regular expression is said to
		#be wrong.  Escape closes the bar and leaves the match selected, the editor with the keys.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '10:16', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:printfindbar,command:Edit.Find,edit:printfindbar,edit:printselection,edit:key:enter,edit:printfindbar,edit:printselection,'
		         'edit:keys:Shift+Enter,edit:keys:Shift+Enter,edit:printfindbar,edit:findbar:text:draw,edit:printfindbar,edit:findbar:case,edit:printfindbar,'
		         'edit:findbar:case,edit:findbar:words,edit:findbar:text:Squ,edit:printfindbar,edit:findbar:words,edit:printfindbar,'
		         'edit:findbar:regex,edit:findbar:text:C\\w+::A,edit:printfindbar,edit:printselection,edit:findbar:text:a(,edit:printfindbar,printsettings,'
		         'edit:key:escape,edit:printfindbar,edit:print'},
		[r'^Find bar: closed, 0 marks$', r'^Find bar: \[Area\] 1 of 2, 2 marks$', r'^Selection: \[Area\] on line 10, caret line 10$',
		 r'^Find bar: \[Area\] 2 of 2, 2 marks$', r'^Selection: \[Area\] on line 21, caret line 21$', r'^Find bar: \[Area\] 2 of 2, 2 marks$',
		 r'^Find bar: \[draw\] 3 of 4, 4 marks$', r'^Find bar: \[draw\] 0 results case, 0 marks$', r'^Find bar: \[Squ\] 0 results words, 0 marks$',
		 r'^Find bar: \[Squ\] 3 of 4, 4 marks$', r'^Find bar: \[C\\w\+::A\] 1 of 2 regex, 2 marks$', r'^Selection: \[CCircle::A\] on line 10, caret line 10$',
		 r'^Find bar: \[a\(\] Not a regular expression: A \( has no \) after it\. regex, 0 marks$', r'<Find MatchCase="false" Words="false" Regex="true"/>',
		 r'^Find bar: closed, 0 marks$', r'Shapes\.cpp \(focus\) line 10: \[int CCircle::Area\(void\)\]'], []),
	('find-bar-replace', {
		#Replace (Control+R): the bar with a second row.  Replace changes the current match and goes on to the next;
		#Replace All changes every match as one edit, which one undo puts back (and a redo again), and the status line
		#says how many.
		#With Regex the replacement's $1 and $2 are the match's groups, and a group the expression hasn't replaces
		#nothing.  Opened with more than a line selected, In Selection is ticked and only what was selected is
		#searched: the field keeps what it had.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '1:1',
		'DEBUG': 'command:Edit.Replace,edit:findbar:text:miSide,edit:findbar:replace:miEdge,edit:printfindbar,edit:findbar:replaceone,edit:printfindbar,edit:printline:23,'
		         'edit:findbar:replaceall,edit:printfindbar,edit:printline:23,printstatus,edit:undo,edit:printline:23,edit:undo,edit:printline:23,edit:redo,edit:printline:23,edit:undo,'
		         'edit:findbar:regex,edit:findbar:text:C(\\w+)::(\\w+),edit:findbar:replace:$2_$1,edit:findbar:replaceall,edit:printline:4,edit:printline:27,printstatus,'
		         'edit:findbar:text:D(r)aw,edit:findbar:replace:$3,edit:findbar:replaceall,printstatus,'
		         'edit:caret:6:1,edit:selectto:13:1,command:Edit.Replace,edit:printfindbar,edit:findbar:regex,edit:findbar:text:mi,edit:findbar:replace:m_,edit:printfindbar,edit:findbar:replaceall,edit:printline:12,edit:printline:23'},
		[r'^Find bar: \[miSide\] 1 of 2 replace \[miEdge\], 1 marks$', r'^Find bar: \[miSide\] 1 of 1 replace \[miEdge\], 1 marks$', r'^Line 23: \[\treturn miEdge \* miSide;\]$',
		 r'^Find bar: \[miSide\] 0 results replace \[miEdge\], 0 marks$', r'^Line 23: \[\treturn miEdge \* miEdge;\]$', r'^Status line: Replaced 1 occurrence\.$',
		 r'^Line 23: \[\treturn miEdge \* miSide;\]$', r'^Line 23: \[\treturn miSide \* miSide;\]$', r'^Line 23: \[\treturn miEdge \* miSide;\]$',
		 r'^Line 4: \[void Draw_Circle\(void\)\]$', r'^Line 27: \[void Draw_RoundedSquare\(void\)\]$', r'^Status line: Replaced 6 occurrences\.$',
		 r"^Status line: Nothing was replaced: The replacement names group \$3, which the pattern doesn't have\.$",
		 r'^Find bar: \[D\(r\)aw\] 0 results regex selection replace \[\$3\], 0 marks$', r'^Find bar: \[mi\] 1 of 2 selection replace \[m_\], 1 marks$',
		 r'^Line 12: \[\treturn 3 \* m_Radius \* m_Radius;\]$', r'^Line 23: \[\treturn miSide \* miSide;\]$'], []),
	('find-bar-selection-follows', {
		#In Selection's text follows an edit before it: " //mi" typed at the end of the line above what was selected
		#isn't searched, and Replace All changes only what was selected (CleanupPlan3 W7: only its end moved, so its
		#start took in what was typed).
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '1:1',
		'DEBUG': 'edit:caret:6:1,edit:selectto:13:1,command:Edit.Replace,edit:findbar:regex,edit:findbar:text:mi,edit:findbar:replace:m_,'
		         'edit:focus:editor,edit:caret:5:2,edit:type: //mi,edit:findbar:replaceall,edit:printline:5,edit:printline:12,edit:printline:23,printstatus'},
		[r'^Line 5: \[\{ //mi\]$', r'^Line 12: \[\treturn 3 \* m_Radius \* m_Radius;\]$', r'^Line 23: \[\treturn miSide \* miSide;\]$', r'^Status line: Replaced 2 occurrences\.$'],
		[r'^Line 5: \[\{ //m_\]$']),
	('find-bar-replace-boundary', {
		#A pattern that looks past its match (mi\B) replaces: its match is found again in the text it was searched in
		#(CleanupPlan3 W7: the match's end was taken for the text's, so nothing was replaced).
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '1:1',
		'DEBUG': 'command:Edit.Replace,edit:findbar:regex,edit:findbar:text:mi\\B,edit:findbar:replace:m_,edit:printfindbar,edit:findbar:replaceall,edit:printline:12,edit:printline:23,printstatus'},
		[r'^Line 12: \[\treturn 3 \* m_Radius \* m_Radius;\]$', r'^Line 23: \[\treturn m_Side \* m_Side;\]$', r'^Status line: Replaced \d+ occurrences\.$'],
		[r'Nothing was replaced']),
	('find-next', {
		#Find Next (F3) with nothing searched for says so.  Find Word at Caret (Control+F3) selects the word's next
		#place, and F3 and Shift+F3 go on from there, round the ends, with no bar.  With the bar open they step its
		#matches.  The bar searches again after the file is edited: a match typed into the file is counted.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '4:8',
		'DEBUG': 'command:Edit.FindNext,printstatus,command:Edit.FindWordAtCaret,edit:printselection,command:Edit.FindNext,edit:printselection,command:Edit.FindNext,edit:printselection,'
		         'command:Edit.FindPrevious,edit:printselection,command:Edit.FindPrevious,edit:printselection,'
		         'command:Edit.Find,edit:printfindbar,command:Edit.FindNext,edit:printfindbar,command:Edit.FindPrevious,edit:printfindbar,edit:key:escape,'
		         'edit:focus:editor,edit:caret:6:3,edit:type:x,edit:printline:6,command:Edit.Find,edit:findbar:text:Move,edit:printfindbar,edit:focus:editor,edit:caret:1:1,edit:type:Move ,edit:printfindbar'},
		[r'^Status line: There is nothing to find again: Find \(Control\+F\) or Find Word at Caret \(Control\+F3\) first\.$',
		 r'^Selection: \[CCircle\] on line 10, caret line 10$', r'^Selection: \[CCircle\] on line 4, caret line 4$', r'^Selection: \[CCircle\] on line 10, caret line 10$',
		 r'^Selection: \[CCircle\] on line 4, caret line 4$', r'^Selection: \[CCircle\] on line 10, caret line 10$',
		 r'^Find bar: \[CCircle\] 2 of 2, 2 marks$', r'^Find bar: \[CCircle\] 1 of 2, 2 marks$', r'^Find bar: \[CCircle\] 2 of 2, 2 marks$',
		 r'^Line 6: \[\tMxove\(0, 0\);\]$', r'^Find bar: \[Move\] 0 results, 0 marks$', r'^Find bar: \[Move\] 1 of 1, 1 marks$'], []),
	('find-regex-mask', {
		#Find in Files with Regex and a file mask: the expression's matches, each as long as what it matched, in the
		#source files but for Shape.cpp, which has a CShape::Draw too.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'FIND': '0:r:C\\w+::Draw', 'FIND_MASK': '*.cpp, !Shape.cpp'},
		[r'^Find \[C\\w\+::Draw\]: 4 matches in 1 file', r'^  void CCircle::Draw\(void\)  \[Shapes\.cpp 4\]  match 5\+13$',
		 r'^  void CRoundedSquare::Draw\(void\)  \[Shapes\.cpp 27\]  match 5\+20$', r'^Opened Shapes\.cpp 4:19$',
		 r"^Occurrences of 'C\\w\+::Draw' in the solution  4 matches in 1 file$", r'^    29: CSquare::Draw\(\);$'], [r'Shape\.cpp', r'Shapes\.h', r'ERROR']),
	('find-regex-problem', {
		#What isn't a regular expression finds nothing, and the dialog says what is wrong with it.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'FIND': '0:r:a('},
		[r'^Find \[a\(\]: Not a regular expression: A \( has no \) after it\. in ', r'^Find window: 0 results'], [r'^Opened ', r'ERROR']),
	('replace-in-files', {
		#Replace in Files, listed in the Find tool window: each result shows what it becomes.  Replace Selected on a
		#file's row replaces that file's, as one undo; Replace All the rest; what is left is found again each time,
		#and the files are open and changed, not saved.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'FIND': '0:cw:Area', 'FIND_REPLACE': 'Size', 'FIND_MASK': '*.h',
		'DEBUG': 'printfindtoolbar,findselect:3,findtool:Replace Selected,printstatus,printfind,printtabs,findtool:Replace All,printstatus,printfind,printtabs,edit:printline:13,edit:undo,edit:printline:13'},
		[r'^Find \[Area\]: 3 matches in 2 files', r"^Replace 'Area' with 'Size' in the solution  3 matches in 2 files$", r'^  Shape\.h  1 match$',
		 r'^    15: virtual int  Area\(void\) = 0;  ->  Size$', r'^  Shapes\.h  2 matches$', r'^    24: int  Area\(void\) override;  ->  Size$',
		 r'^Toolbar: Rerun, .*Collapse All, Replace All, Replace Selected, Preview\(on\), Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab$',
		 r'^Status line: Replaced 2 occurrences in 1 file\.  Save All keeps them\.$', r"^Replace 'Area' with 'Size' in the solution  1 match in 1 file$",
		 r'^    15: virtual int  Area\(void\) = 0;  ->  Size$', r'^Tabs: Shape\.h >Shapes\.h\*$',
		 r'^Status line: Replaced 1 occurrence in 1 file\.  Save All keeps them\.$', r"^Replace 'Area' with 'Size' in the solution  0 matches in 0 files$",
		 r'^Tabs: Shape\.h\* >Shapes\.h\*$', r'^Line 13: \[\tint\t\tSize\(void\) override;\]$', r'^Line 13: \[\tint\t\tArea\(void\) override;\]$',
		 r'^Unsaved at exit: 1 file: .*Shape\.h$'], [r'ERROR']),
	('replace-in-files-dialog', {
		#Replace in Files (Control+Shift+R)'s dialog, and its Replace All: it asks, then every match is replaced, a
		#regular expression's group in each, in three files that are opened for it.  Regex is written with the settings.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'FIND_REPLACE': 'Paint_$1', 'DIALOG_ANSWER': 'Replace All|OK', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'findoptions:cr,replace:0:Draw(\\(\\)),answered:2,printstatus,printfind,printtabs,edit:printline:29,printsettings'},
		[r'^Dialog \[Replace in Files\] answered Replace All$', r'^Dialog \[Replace in Files\] answered OK$',
		 r'^Status line: Replaced 4 occurrences in 3 files\.  Save All keeps them\.$', r"^Replace 'Draw\(\\\(\\\)\)' with 'Paint_\$1' in the solution  0 matches in 0 files$",
		 r'^Tabs: Main\.cpp\* Shape\.cpp\* >Shapes\.cpp\*$', r'^Line 29: \[\tCSquare::Paint_\(\);\]$', r'<FindInFiles Scope="Solution" .*MatchCase="true" Words="false" Regex="true" FileMask=""'],
		[r'ERROR']),
	('find-tabs', {
		#The Find tool window's tabs, as Find Usages': a find is shown in the chosen tab, named for its text, unless
		#that tab is pinned (Pin Tab: a pin before its name), when a new tab is made.  A tab keeps its own results, and
		#Rerun looks again for its own text, not what was typed last.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Open in Find Window',
		'DEBUG': 'find:0:Draw,answered:1,edit:findtabs,findtool:Pin Tab,edit:findtabs,printfindtoolbar,find:0:Area,answered:2,edit:findtabs,printfind,'
		         'edit:findtab:* Draw,edit:findtabs,printfind,findtool:Rerun,printfind,edit:findtab:Area,find:0:miSide,answered:3,edit:findtabs'},
		[r'^Find tabs: >Draw$', r'^Find tabs: >\* Draw$', r'^Toolbar: Rerun, .*Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab\(on\)$', r'^Find tabs: \* Draw, >Area$',
		 r"^Occurrences of 'Area' in the solution  9 matches in 4 files$", r'^Find tabs: >\* Draw, Area$', r"^Occurrences of 'Draw' in the solution  15 matches in 5 files$",
		 r"^Occurrences of 'Draw' in the solution  15 matches in 5 files$", r'^Find tabs: \* Draw, >miSide$'], [r'No tool button', r'ERROR']),
	('find-rerun-dialog-open', {
		#The Find tool window's Rerun works while Find in Files' dialog is open: the tab looks again
		#for its own text, and finds the match typed since (CleanupPlan3 G7d: it was dim while the dialog was shown).
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Open in Find Window',
		'DEBUG': 'find:0:Draw,answered:1,printfind,edit:open:Main.cpp,edit:caret:1:1,edit:type:Draw,'
		         'finddialogopen:0:Area,findtool:Rerun,printfind,finddialogclose'},
		[r"^Occurrences of 'Draw' in the solution  15 matches in 5 files$", r'^Find dialog: \[Area\] ', r"^Occurrences of 'Draw' in the solution  16 matches in 5 files$",
		 r'^Opened \S+ \d+:\d+$'], [r'No tool button', r'ERROR']),
	('replace-question-dialog-open', {
		#Replace All in the Find tool window works while Find in Files' dialog is open, and its question names the
		#tab's text, not what was typed in the dialog since (CleanupPlan3 G7d).
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'FIND': '0:cw:Area', 'FIND_REPLACE': 'Size', 'FIND_MASK': '*.h',
		'DEBUG': 'edit:caret:1:1,finddialogopen:0:miSide,printreplacequestion,findtool:Replace All,printstatus,printfind,finddialogclose'},
		[r'^Find dialog: \[miSide\] ', r"^Replace question: Replace 3 occurrences of 'Area' with 'Size' in 2 files\?$",
		 r'^Status line: Replaced 3 occurrences in 2 files\.  Save All keeps them\.$', r"^Replace 'Area' with 'Size' in the solution  0 matches in 0 files$",
		 r'^Opened \S+ \d+:\d+$'], [r'No tool button', r'miSide.*with', r'ERROR']),
	('results-menu', dict(MakeNavigationCopy(), **{
		#The context menu of a results tree (here the Bookmarks window's), opened as the Menu key opens it: Jump to
		#Source, Copy, Exclude, Include, Remove, Expand All and Collapse All, then its window's own: Remove Bookmark, dim
		#on a file's row; Exclude and Include have no keys there.  Copy
		#(Control+C in the tree too) puts the selected row's text on the clipboard; Remove Bookmark (Delete too) takes
		#the selected bookmark away; Jump to Source opens it.  With nothing listed every item is dim.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'command:Bookmarks.Toggle,edit:caret:23:3,command:Bookmarks.Toggle,edit:printbookmarks,resultsselect:bookmarks:1,resultsmenu:bookmarks,resultsmenuclick:bookmarks:Copy,edit:printclipboard,'
		         'resultsselect:bookmarks:2,resultsmenu:bookmarks,resultsmenuclick:bookmarks:Copy,edit:printclipboard,'
		         'resultsmenu:bookmarks,resultsmenuclick:bookmarks:Remove Bookmark,edit:printbookmarks,'
		         'resultsselect:bookmarks:2,edit:press:Left Control,edit:tap:C,edit:release:Left Control,edit:printclipboard,resultsmenu:bookmarks,resultsmenuclick:bookmarks:Jump to Source,edit:print,'
		         'resultsselect:bookmarks:2,edit:tap:Delete,edit:printbookmarks,resultsmenu:bookmarks'}),
		[r'^Bookmarks: 2$', r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Exclude, Include\(disabled\), Remove \[Ctrl\+X\], Expand All, Collapse All, Remove Bookmark \[Delete\]\(disabled\)$', r'^Shapes\.cpp  2$',
		 r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Exclude, Include\(disabled\), Remove \[Ctrl\+X\], Expand All, Collapse All, Remove Bookmark \[Delete\]$', r'^12: return 3 \* miRadius \* miRadius;$', r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Exclude, Include\(disabled\), Remove \[Ctrl\+X\], Expand All, Collapse All, Remove Bookmark \[Delete\]$',
		 r'^Bookmarks: 1$', r'^  Shapes\.cpp:23$', r'^23: return miSide \* miSide;$', r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Exclude, Include\(disabled\), Remove \[Ctrl\+X\], Expand All, Collapse All, Remove Bookmark \[Delete\]$',
		 r'Shapes\.cpp \(focus\) line 23: ', r'^Bookmarks: 0$', r'^Menu Results: Jump to Source \[F4\]\(disabled\), Copy \[Ctrl\+C\]\(disabled\), Exclude\(disabled\), Include\(disabled\), Remove \[Ctrl\+X\]\(disabled\), Expand All\(disabled\), Collapse All\(disabled\), Remove Bookmark \[Delete\]\(disabled\)$'], [r'ERROR']),
	('results-menu-replace', {
		#The Find window's results menu has Replace All and Replace Selected after the items every results tree has,
		#while it lists Replace in Files' results; Replace Selected there does what its toolbar's button does.  The
		#Find Usages, Hierarchy and Duplicates windows have the menu too, dim with nothing listed, and Problems; the
		#Hierarchy's and Problems' have no Exclude, Include or Remove.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'FIND': '0:cw:Area', 'FIND_REPLACE': 'Size', 'FIND_MASK': '*.h',
		'DEBUG': 'findselect:3,resultsmenu:find,resultsmenuclick:find:Replace Selected,printstatus,printfind,resultsmenu:usages,resultsmenu:hierarchy,resultsmenu:duplicates,resultsmenu:problems'},
		[r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Exclude \[Delete\], Include \[Insert\]\(disabled\), Remove \[Ctrl\+X\], Expand All, Collapse All, Replace All, Replace Selected$', r'^Status line: Replaced 2 occurrences in 1 file\.  Save All keeps them\.$',
		 r"^Replace 'Area' with 'Size' in the solution  1 match in 1 file$", r'^Menu Results: Jump to Source \[F4\]\(disabled\), Copy \[Ctrl\+C\]\(disabled\), Exclude \[Delete\]\(disabled\), Include \[Insert\]\(disabled\), Remove \[Ctrl\+X\]\(disabled\), Expand All\(disabled\), Collapse All\(disabled\)$', r'^Menu Results: Jump to Source \[F4\]\(disabled\), Copy \[Ctrl\+C\]\(disabled\), Expand All\(disabled\), Collapse All\(disabled\)$', r'^Menu Results: Jump to Source \[F4\]\(disabled\), Copy \[Ctrl\+C\]\(disabled\), Exclude \[Delete\]\(disabled\), Include \[Insert\]\(disabled\), Remove \[Ctrl\+X\]\(disabled\), Expand All\(disabled\), Collapse All\(disabled\)$', r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Expand All, Collapse All$'], [r'ERROR']),
	('results-exclude-find', dict(MakeNavigationCopy(), **{
		#Exclude (Delete) strikes a result through, and a file's row with all of its; Next Occurrence steps over an
		#excluded result; Include (Insert, or the menu's) takes them back; Remove (Control+X) takes a file's row and its
		#results out of the list, and the counts drop them, an excluded one still counted; Export marks the excluded;
		#Rerun is a new search, with nothing excluded or removed (NextIDEWork.txt item 16).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '1:1', 'DIALOG_ANSWER': 'Open in Find Window|Copy to Clipboard',
		'DEBUG': 'find:0:Area,answered:1,resultsselect:find:7,edit:tap:Delete,printresults:find,resultsmenu:find,resultsselect:find:5,command:Navigate.NextOccurrence,edit:printfindselected,'
		         'resultsselect:find:1,edit:tap:Delete,printresults:find,edit:tap:Insert,printresults:find,resultsselect:find:9,edit:press:Left Control,edit:tap:X,edit:release:Left Control,printresults:find,edit:printfindselected,'
		         'findtool:Export...,answered:2,edit:printclipboard,resultsselect:find:7,resultsmenu:find,resultsmenuclick:find:Include,printresults:find,'
		         'resultsselect:find:1,edit:tap:Delete,findtool:Rerun,printresults:find'}),
		[r'^Occurrences of \'Area\' in the solution  9 matches in 4 files$', r'^    \(excluded\) 10: int CCircle::Area\(void\)$', r'^    21: int CSquare::Area\(void\)$',
		 r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Exclude \[Delete\]\(disabled\), Include \[Insert\], Remove \[Ctrl\+X\], Expand All, Collapse All, Replace All\(disabled\), Replace Selected\(disabled\)$',
		 r'^Find selected: 21: int CSquare::Area\(void\)$',
		 r'^  \(excluded\) Main\.cpp  4 matches$', r'^    \(excluded\) 4: int TotalArea', r'^    \(excluded\) 25: return TotalArea', r'^  Shapes\.cpp  2 matches$',
		 r'^  Main\.cpp  4 matches$', r'^    4: int TotalArea', r'^    \(excluded\) 10: int CCircle::Area\(void\)$',
		 r'^Occurrences of \'Area\' in the solution  8 matches in 3 files$', r'^  Shapes\.cpp  2 matches$', r'^    \(excluded\) 10: int CCircle::Area\(void\)$', r'^  Shapes\.h  2 matches$',
		 r'^Find selected: 13: int  Area\(void\) override;$',
		 r'^Status: Copied 12 rows to the clipboard\.$', r'^Occurrences of \'Area\' in the solution  8 matches in 3 files$', r'^    \(excluded\) 10: int CCircle::Area\(void\)$',
		 r'^Occurrences of \'Area\' in the solution  8 matches in 3 files$', r'^    10: int CCircle::Area\(void\)$',
		 r'^Occurrences of \'Area\' in the solution  9 matches in 4 files$', r'^  Main\.cpp  4 matches$', r'^    4: int TotalArea', r'^  Shape\.h  1 match$'],
		[r'ERROR']),
	('results-exclude-replace', {
		#Replace All and Replace Selected leave excluded results; what is left, found again, is still excluded where it
		#was.  Replace Selected on an excluded result, or a file with only excluded results, replaces nothing and says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'FIND': '0:cw:Area', 'FIND_REPLACE': 'Size', 'FIND_MASK': '*.h',
		'DEBUG': 'resultsselect:find:4,edit:tap:Delete,printresults:find,printreplacequestion,findtool:Replace All,printstatus,printresults:find,'
		         'resultsselect:find:2,findtool:Replace Selected,printstatus,resultsselect:find:1,findtool:Replace Selected,printstatus,'
		         'edit:tap:Insert,findtool:Replace Selected,printstatus,printresults:find'},
		[r"^Replace 'Area' with 'Size' in the solution  3 matches in 2 files$", r'^    \(excluded\) 13: int  Area\(void\) override;  ->  Size$',
		 r"^Replace question: Replace 2 occurrences of 'Area' with 'Size' in 2 files\?$", r'^Status line: Replaced 2 occurrences in 2 files\.  Save All keeps them\.$',
		 r"^\(excluded\) Replace 'Area' with 'Size' in the solution  1 match in 1 file$", r'^  \(excluded\) Shapes\.h  1 match$', r'^    \(excluded\) 13: int  Area\(void\) override;  ->  Size$',
		 r'^Status line: Nothing was replaced: the selected result is excluded\.  Include \(Insert\) it to replace it\.$',
		 r'^Status line: Nothing was replaced: every result under the selected row is excluded\.$',
		 r'^Status line: Replaced 1 occurrence in 1 file\.  Save All keeps them\.$', r"^Replace 'Area' with 'Size' in the solution  0 matches in 0 files$"],
		[r'ERROR']),
	('results-exclude-usages', dict(MakeNavigationCopy(), **{
		#Find Usages' groups are struck through once every usage under them is excluded (here by excluding its file's
		#row), and not while only some are; a change of grouping keeps the marks; a usage removed leaves the counts;
		#Rerun starts again with none.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:14',
		'DEBUG': 'edit:usages,resultsselect:usages:6,edit:tap:Delete,printresults:usages,resultsselect:usages:3,edit:tap:Delete,printresults:usages,'
		         'edit:usagegroups:,printresults:usages,resultsselect:usages:2,edit:press:Left Control,edit:tap:X,edit:release:Left Control,printresults:usages,resultstool:usages:Rerun,printresults:usages'}),
		[r'^Usages of miRadius  2 usages$', r'^Usages of miRadius  2 usages$', r'^  Value read  2 usages$', r'^        CCircle  2$', r'^          12: return', r'^          \(excluded\) 12: return',
		 r'^\(excluded\) Usages of miRadius  2 usages$', r'^  \(excluded\) Value read  2 usages$', r'^      \(excluded\) Shapes\.cpp  2$', r'^          \(excluded\) 12: return', r'^          \(excluded\) 12: return',
		 r'^\(excluded\) Usages of miRadius  2 usages$', r'^  \(excluded\) Shapes\.cpp  2$', r'^    \(excluded\) 12: return', r'^    \(excluded\) 12: return',
		 r'^\(excluded\) Usages of miRadius  1 usage$', r'^  \(excluded\) Shapes\.cpp  1$', r'^    \(excluded\) 12: return',
		 r'^Usages of miRadius  2 usages$', r'^  Shapes\.cpp  2$', r'^    12: return', r'^    12: return'],
		[r'ERROR']),
	('results-exclude-duplicates', dict(MakeFindDuplicatesCopy(), **{
		#Duplicates' places: a part excluded strikes its file and places; Include takes them back; Remove takes the
		#place out, and the part it was the last of; Rerun finds it again.
		'WAIT_INDEX': '1', 'OPEN': 'Ledger.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:caret:15:2,command:Edit.FindDuplicates,answered:1,searched,resultsselect:duplicates:1,edit:tap:Delete,printresults:duplicates,edit:tap:Insert,printresults:duplicates,'
		         'resultsselect:duplicates:3,edit:press:Left Control,edit:tap:X,edit:release:Left Control,printresults:duplicates,resultsmenu:duplicates,resultstool:duplicates:Rerun,searched,printresults:duplicates'}),
		[r'^\(excluded\) Duplicates of CLedger::Add in the solution  1 place, 1 part$', r'^  \(excluded\) The whole body, 5 statements, 22 tokens  1 place$', r'^    \(excluded\) Book\.cpp  1 place$', r'^      \(excluded\) 6: int iJoined;$',
		 r'^Duplicates of CLedger::Add in the solution  1 place, 1 part$', r'^      6: int iJoined;$',
		 r'^Duplicates of CLedger::Add in the solution  0 places, 0 parts$',
		 r'^Menu Results: Jump to Source \[F4\]\(disabled\), Copy \[Ctrl\+C\]\(disabled\), Exclude \[Delete\]\(disabled\), Include \[Insert\]\(disabled\), Remove \[Ctrl\+X\]\(disabled\), Expand All\(disabled\), Collapse All\(disabled\)$',
		 r'^Duplicates of CLedger::Add in the solution  1 place, 1 part$', r'^      6: int iJoined;$'],
		[r'ERROR']),
	('results-exclude-bookmarks', dict(MakeNavigationCopy(), **{
		#Bookmarks: Remove (Control+X) takes a row out of the list, the bookmark kept; Exclude, from the menu, strikes a row
		#through and Insert does nothing there; Delete is still Remove Bookmark, and the list made again with a bookmark
		#gone has the removed row back.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'command:Bookmarks.Toggle,edit:caret:23:3,command:Bookmarks.Toggle,resultsselect:bookmarks:2,edit:press:Left Control,edit:tap:X,edit:release:Left Control,edit:printbookmarks,printresults:bookmarks,'
		         'resultsselect:bookmarks:2,resultsmenu:bookmarks,resultsmenuclick:bookmarks:Exclude,edit:tap:Insert,printresults:bookmarks,edit:tap:Delete,edit:printbookmarks,printresults:bookmarks'}),
		[r'^Bookmarks: 2$', r'^Bookmarks  1$', r'^  Shapes\.cpp  1$', r'^    23: return miSide \* miSide;$',
		 r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], Exclude, Include\(disabled\), Remove \[Ctrl\+X\], Expand All, Collapse All, Remove Bookmark \[Delete\]$',
		 r'^\(excluded\) Bookmarks  1$', r'^    \(excluded\) 23: return miSide \* miSide;$',
		 r'^Bookmarks: 1$', r'^  Shapes\.cpp:12$', r'^Bookmarks  1$', r'^    12: return 3 \* miRadius \* miRadius;$'],
		[r'ERROR']),
	('results-rerun-hidden', dict(MakeNavigationCopy(), **{
		#Bookmarks and Problems never look again: their toolbars have no Rerun, which was always dim (CleanupPlan3 G1,
		#question 10); the Hierarchy's, which can, keeps it.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'resultstoolbar:bookmarks,resultstoolbar:problems,resultstoolbar:hierarchy'}),
		[r'^Toolbar: Previous Occurrence', r'^Toolbar: Previous Occurrence', r'^Toolbar: Rerun'], []),
	('results-coloured-separator', dict(MakeQuickInfoSeparatorCopy(), **{
		#A number's digit separator (1'000) is the number's, not a character's quote, and the comment after it is one
		#(CleanupPlan3 A16: the line was a character from the ' to its end).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '1:1', 'DIALOG_ANSWER': 'Open in Find Window',
		'DEBUG': 'find:0:Thousand,answered:1,printfindparts'}),
		[r"^    \{d:\d+: \}\{k:int\} giPaint\{m:Thousand\} = \{n:1'000\};  \{c://Paint\}$"], [r'ERROR', r'\{\?:']),
	('results-coloured-rows', {
		#A result's line is coloured as code where its own text says how: keywords, numbers, strings, comments and a
		#directive, round the text found, which keeps the match font; the line's number is dim.  A row in view also has
		#its names coloured by what the index says they are, as the editor colours them; the rows not yet seen don't.
		'SOLUTION': QUICK_INFO, 'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '1:1', 'DIALOG_ANSWER': 'Open in Find Window',
		'DEBUG': 'find:0:Paint,answered:1,printfindparts'},
		[r'^    \{d:1: \}\{p:#include\} \{s:"\}\{m:Paint\}\{s:\.h"\}$', r'^    \{d:4: \}\{k:static\} C\{m:Paint\}er \{v:gcDefaultPainter\};$',
		 r'^    \{d:4: \}\{k:static\} \{t:CPainter\} gcDefault\{m:Paint\}er;$', r'^    \{d:7: \}\{k:void\} C\{m:Paint\}er::\{f:Init\}\(\{t:PaintColour\} \{a:uiColour\}\)$',
		 r'^    \{d:27: \}\{k:return\} \{m:PAINT\}_MAXIMUM;$', r'^    \{d:43: \}\{k:int\} \{m:Paint\}All\(CPainter\* pcPainter, \{k:int\} iCount\)$',
		 r'^    \{d:51: \}pc\{m:Paint\}er->Rect\(i, Blend\(i, iCount, \{n:0\.5f\}\), \{n:2\}, \{n:2\}, PM_Outline\);$',
		 r'^    \{d:5: \}\{p:#define\} \{m:PAINT\}_MAXIMUM \{n:8\}$', r'^    \{d:15: \}\{k:typedef\} \{k:unsigned\} \{k:int\} \{m:Paint\}Colour;$', r'^    \{d:18: \}\{c://\}\{m:Paint\}\{c:s rectangles\.\}$'], [r'ERROR', r'\{\?:']),
	('results-coloured-rows-scrolled', {
		#A row scrolled into view has its names coloured then.
		'SOLUTION': QUICK_INFO, 'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '1:1', 'DIALOG_ANSWER': 'Open in Find Window',
		'DEBUG': 'find:0:Paint,answered:1,resultsselect:find:20,resultsselect:find:33,printfindparts'},
		[r'^    \{d:54: \}pc\{m:Paint\}er->\{f:Rect\}\(\{v:iTotal\}, \{n:0\}\);$', r'^    \{d:28: \}\{k:void\} \{f:Rect\}\(\{k:int\} \{a:iX\}, '], [r'ERROR', r'\{\?:']),
	('results-coloured-rows-edited', {
		#A row of a file edited since it was indexed keeps the colours of its own text: the index's places are out of
		#date.  The edits thread is held back so the edit isn't given to the index before the rows show (on a loaded
		#machine it was, and the rows were rightly the index's).
		'SOLUTION': QUICK_INFO, 'WAIT_INDEX': '1', 'OPEN': 'Paint.h', 'CARET': '1:1', 'DIALOG_ANSWER': 'Open in Find Window', 'EDITS_DELAY': '10000',
		'DEBUG': 'edit:caret:40:1,edit:type:\\n,find:0:Paint,answered:1,resultsselect:find:33,printfindparts'},
		[r'^    \{d:28: \}\{k:void\} Rect\(\{k:int\} iX, '], [r'ERROR', r'\{\?:']),
	('results-export-autoscroll', {
		#A results pane's Export copies its rows as they are shown to the clipboard (or saves them to a file).  With
		#Autoscroll from Source the result nearest the active editor's caret in its file is selected as the caret moves
		#(the last at or before its line, else the first after), the editor keeping the keys; the setting is kept.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '1:1', 'DIALOG_ANSWER': 'Open in Find Window|Copy to Clipboard', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'find:0:Area,answered:1,printfindtoolbar,findtool:Export...,answered:2,printstatus,edit:printclipboard,edit:printfindselected,findtool:Autoscroll from Source,printfindtoolbar,edit:printfindselected,'
		         'edit:focus:editor,edit:caret:22:1,edit:printfindselected,edit:caret:2:1,edit:printfindselected,edit:open:Main.cpp,edit:caret:26:1,edit:printfindselected,edit:print,printsettings'},
		[r'^Toolbar: Rerun, .*Preview\(on\), Navigate with Single Click, Autoscroll from Source, Export\.\.\., Pin Tab$', r'^Dialog \[Export Results\] answered Copy to Clipboard$',
		 r'^Status line: Copied 14 rows to the clipboard\.$', r'^Clipboard:$', r"^Occurrences of 'Area' in the solution  9 matches in 4 files$", r'^  Main\.cpp  4 matches$',
		 r'^    4: int TotalArea\(CShape\* pcFirst, CShape\* pcSecond\)$', r'^  Shapes\.h  2 matches$', r'^    24: int  Area\(void\) override;$',
		 r'^Find selected: 4: int TotalArea', r'^Toolbar: Rerun, .*Autoscroll from Source\(on\), Export\.\.\., Pin Tab$', r'^Find selected: 10: int CCircle::Area\(void\)$',
		 r'^Find selected: 21: int CSquare::Area\(void\)$', r'^Find selected: 10: int CCircle::Area\(void\)$', r'^Find selected: 25: return TotalArea\(&cCircle, &cSquare\);$',
		 r'Main\.cpp \(focus\) line 26: ', r'<FindInFiles .*AutoscrollFromSource="true"'], [r'ERROR']),
]
