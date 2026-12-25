#The IDE checks of the rest: the Claude tab, tool windows, menus, the explorer, indexing, the script itself.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, os, re, shutil, tempfile
from IDEChecks import *


def MakeHideAllKeptCopy():
	#A copy of Input/Navigation whose layout was saved by a run that floated Structure, auto hid Build and then hid
	#every tool window with Hide All Tool Windows.
	asCopy = MakeNavigationCopy()
	def Prepare():
		import IDEChecks
		IDEChecks.Run(IDEChecks.REFERENCE_EXECUTABLE, 'tool-windows-hide-all-kept-first', dict(asCopy, **{
			'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'SAVE_LAYOUT': '1', 'DOCK': 'float:Structure,autohide:Build',
			'DEBUG': 'command:View.HideAllToolWindows'}))
	return dict(asCopy, PREPARE=Prepare)


def MakeIndexTarget(szSolution):
	#Input/Debugging's solution for a processor opened and indexed, not built, and Go to asked for the functions it
	#has one of for each compiler.  What opening it leaves beside it goes at the end.
	atexit.register(CleanDebugging)
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	return {'SOLUTION': os.path.join(DEBUGGING, szSolution), 'RECENT': os.path.join(szRoot, 'Recent.xml'), 'WAIT_INDEX': '1', 'GOTO': '2:OnlyOn', 'DEBUG': 'printindexing'}


def MakeIndexingProblemsKernel():
	#A copy of the test solution whose kernel's indexing has problems: Kernel.cpp includes Defs.h, which defines V again
	#differently on its line 2, and Gone.h, which isn't there, on its line 2.  Its recent solutions are apart from the
	#user's.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szKernel = os.path.join(CopyWorkspace(), 'Kernel')
	open(os.path.join(szKernel, 'Kernel.cpp'), 'w', newline='').write('#include "Defs.h"\n#include "Gone.h"\nint main(void) { return V; }\n')
	open(os.path.join(szKernel, 'Defs.h'), 'w', newline='').write('#define V 1\n#define V 2\n')
	return {'SOLUTION': os.path.join(szKernel, 'Kernel.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeExternalCopy():
	#A copy of TestVisualStudioLib's Input/Configurations/Before for files changed outside the IDE
	#(ExternalChangesPlan.txt): a program and a library, their .cpp files, and the sheet they share, in one folder.
	#Its recent solutions are apart from the user's.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	shutil.copytree(os.path.join(ROOT, 'HCP65-IDE', 'Tests', 'TestVisualStudioLib', 'TestVisualStudioLib', 'Input', 'Configurations', 'Before'), os.path.join(szRoot, 'Program'))
	return {'SOLUTION': os.path.join(szRoot, 'Program', 'Program.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeExternalHeaderCopy():
	#MakeExternalCopy with a header in the library, Counter.h, which Library.cpp includes.
	asCopy = MakeExternalCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	for szName, szText in (('Counter.h', 'int Counter(void);\n'), ('Library.cpp', '#include "Counter.h"\nint Library(void) { return Counter(); }\n')):
		with open(os.path.join(szFolder, szName), 'w', newline='') as cFile:
			cFile.write(szText)
	szProject = os.path.join(szFolder, 'Library.vcxproj')
	with open(szProject, newline='') as cFile:
		szText = cFile.read()
	szItem = '<ClCompile Include="Library.cpp">'
	if szItem not in szText:
		raise Exception(szProject + ' has no ' + szItem)
	with open(szProject, 'w', newline='') as cFile:
		cFile.write(szText.replace(szItem, '<ClInclude Include="Counter.h" />\n    ' + szItem))
	return asCopy


#The environment variables the IDE reads that aren't its own: the user's name and folders.
SYSTEM_VARIABLES = ('APPDATA', 'HOME', 'ProgramFiles(x86)', 'USER', 'USERNAME')


def ListVariables():
	#The HCP65_IDE_ variables the IDE's sources name, against Docs/ide/design/checks.md's Variables: a line for each that
	#is in only one of them, for each the page says wrongly scripts a run or doesn't, and for each variable read that is
	#neither the IDE's nor the system's.
	asRead = {}
	asScripts = {}
	aszLines = []
	for szTop in (IDE_DIR, os.path.join(ROOT, 'HCP65-IDE', 'Libraries')):
		for szFolder, aszFolders, aszFiles in os.walk(szTop):
			for szFile in sorted(aszFiles):
				if not szFile.endswith(('.cpp', '.h')):
					continue
				with open(os.path.join(szFolder, szFile), encoding='utf-8', errors='replace') as cFile:
					szText = cFile.read()
				for szName in re.findall(r'"HCP65_IDE_(\w+)"', szText):
					asRead.setdefault(szName, szFile)
				asScripts.update(re.findall(r'\{ "HCP65_IDE_(\w+)", (true|false) \}', szText))
				for szName in re.findall(r'getenv\("([^"]+)"\)', szText):
					if not szName.startswith('HCP65_IDE_') and szName not in SYSTEM_VARIABLES:
						aszLines.append('Variable %s, read in %s, isn\'t named HCP65_IDE_' % (szName, szFile))
	with open(os.path.join(IDE_DIR, 'Docs', 'ide', 'design', 'checks.md'), encoding='utf-8') as cFile:
		szPage = cFile.read().split('\n### Variables\n')[1].split('\n### ')[0]
	asListed = dict(re.findall(r'^\| `#!text (\w+)` \| (yes|no) \|', szPage, re.MULTILINE))
	for szName in sorted(set(asRead) - set(asListed)):
		aszLines.append('Variable HCP65_IDE_%s, read in %s, isn\'t in checks.md\'s Variables' % (szName, asRead[szName]))
	for szName in sorted(set(asListed) - set(asRead)):
		aszLines.append('Variable HCP65_IDE_%s is in checks.md\'s Variables, and nothing reads it' % szName)
	for szName in sorted(set(asListed) & set(asRead)):
		if (asListed[szName] == 'yes') != (asScripts.get(szName) == 'true'):
			aszLines.append('Variable HCP65_IDE_%s: checks.md is wrong about whether it scripts a run' % szName)
	return aszLines + ['Variables: %d read, %d listed' % (len(asRead), len(asListed))]


CHECKS = [
	('variables-listed', {
		#Every variable the IDE reads is in checks.md's table, and the table has no other.
		'SOURCES': ListVariables},
		[r'^Variables: [1-9]\d* read, [1-9]\d* listed$'], [r'^Variable ']),
	('indexing-text-menu', dict(MakeIndexingProblemsKernel(), **{
		#The Indexing tab has the menu the Build tab has; the editor keeps its own menu.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'indexshown,edit:outputmenu:indexing:Defs.h,edit:outputmenuclick:Copy All,edit:printclipboard'}),
		[r'^Menu Output: Copy \[Ctrl\+C\], Copy All, Select All \[Ctrl\+A\], Jump to Source \[F4\], Clear All$', r'^Clipboard:$', r'Defs\.h'], [r'Menu Output: none']),
	('indexing-full-paths', dict(MakeIndexingProblemsKernel(), **{
		#The Indexing tab's problems name the files they are in by their full paths (a header's name can be in more than
		#one include directory), in the failure colour.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'indexshown,printindexing,edit:printoutputcolours:indexing'}),
		[r'^Indexing: \d+ ms, 1 units with problems$', r'^(/|[A-Za-z]:\\)\S*[/\\]Kernel[/\\]Defs\.h \(2, 9\): The macro is defined again differently',
		 r'^(/|[A-Za-z]:\\)\S*[/\\]Kernel[/\\]Kernel\.cpp \(2, 10\): Could not include file "Gone\.h"$', r'^Output colour: error \[(/|[A-Za-z]:\\)\S*[/\\]Defs\.h ',
		 r'^Output colour: error \[(/|[A-Za-z]:\\)\S*[/\\]Kernel\.cpp ', r'^Output colours: 2$'], []),
	('indexing-step-in-pane', dict(MakeIndexingProblemsKernel(), **{
		#In the Indexing tab, Next Occurrence steps through its problems, the tab keeping the keys, to the last.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'edit:focus:indexing,command:Navigate.NextOccurrence,edit:print,command:Navigate.NextOccurrence,edit:print,'
		         'command:Navigate.NextOccurrence,printstatus'}),
		[r'Defs\.h line 2: \[#define V 2\]', r'Kernel\.cpp line 2: \[#include "Gone\.h"\]',
		 r'^Status line: No indexing problems after this one\.$'], [r'not enabled', r'\(focus\)']),
	('indexing-double-click', dict(MakeIndexingProblemsKernel(), **{
		#A double click on a problem in the Indexing tab opens the header it is in, and the editor has the keys.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'indexshown,edit:outputdoubleclick:indexing:Defs.h,edit:print'}),
		[r'Defs\.h \(focus\) line 2: \[#define V 2\]'], [r'not enabled']),
	('index-template-itself', dict(MakeTemplatesCopy(), **{
		#The index checks a template in its own words: what the body of a template nothing instantiates names is a
		#usage (CRack<M>::Level calls CGauge::Read).
		'WAIT_INDEX': '1', 'OPEN': 'Mix.h', 'CARET': '15:8', 'EDIT': 'usages'}),
		[r'^Usages of Read  11 usages$', r'^      Rack\.h  1$', r'^        CRack  1$', r'^          14: int  Level\(void\) \{ return mcGauge\.Read\(\); \}$'],
		[]),
	('index-parent-includes', {
		#Units reaching Engine.h with "../Engine.h" (Sub/User.cpp in its project's directory, Tool/Tool.cpp from outside
		#every include directory of its project) and "..\\Engine.h" (Sub/Indented.cpp) include it, as MSVC does: the
		#index has no problems, and has CEngine at its 4 places (the 5th is in code LINUX_GNU leaves out).
		'SOLUTION': RENAME_FILE, 'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '5:8',
		'DEBUG': 'printindexing,edit:renamable,edit:usagegroups:,edit:usages'},
		[r'^Indexing: \d+ ms, 0 units with problems$', r'^Rename: CEngine \[CEngine\] at 4 places, 0 overrides$', r'^Usages of CEngine  3 usages$'],
		[r'Could not include']),
	('index-windows-headers', {
		#<windows.h> is read whole: on Linux MinGW's headers stand in for the Windows SDK's, and know the target by GCC's
		#name for it (__i386__), which winnt.h stopped with an #error without.
		'SOLUTION': WINDOWS_HEADERS, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'DEBUG': 'indexshown,printindexing'},
		[r'^Indexing: \d+ ms, 0 units with problems$', r'^Indexing 1 files? \(Debug\|Win32\)$'], [r'#error', r'Could not include']),
	('index-windows-headers-x64', {
		#The same for x64 (__x86_64__).
		'SOLUTION': WINDOWS_HEADERS, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CONFIGURATION': 'Debug|x64', 'DEBUG': 'indexshown,printindexing'},
		[r'^Indexing: \d+ ms, 0 units with problems$', r'^Indexing 1 files? \(Debug\|x64\)$'], [r'#error', r'Could not include']),
	('close-cancel-and-navigate', {
		'OPEN': 'CalculatorParser.cpp', 'CARET': '35:2', 'TYPE': 'X', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'closetab,answered:1,printtabs,edit:caret:25:12,gotosource,printtabs,switchfile,printtabs'},
		[r'^Tabs: .*>CalculatorParser\.cpp\*$', r'^Tabs: .*CalculatorParser\.cpp\* >CalculatorParser\.h$',
		 r'^Tabs: .*>CalculatorParser\.cpp\* CalculatorParser\.h$'], []),
	('exit-dont-save', {
		'OPEN': 'CalculatorParser.cpp', 'CARET': '35:2', 'EDIT': 'type:X,open:CalculatorSymbols.cpp,type:Y',
		'DIALOG_ANSWER': "Don't Save", 'DEBUG': 'exit', 'SNAPSHOT': None},
		[], []),
	('explorer', {
		'OPEN': 'CalculatorParser.cpp', 'EDIT': 'explorer', 'DEBUG': 'printexplorer'},
		[r'^Explorer: \[.*[/\\]BaseLib[/\\]CalculatorParser\.cpp\]$'], []),
	('index-target', MakeIndexTarget('Debugging.sln'),
		#A solution read with an HCP65 configuration is indexed as hcp65build compiles it: the W65C816's defines and
		#none of MSVC's, so the function in #ifdef __W65C816__ is found and the ones in #ifdef _WIN32 and __65C64__
		#aren't; and Libc65's headers, so nothing is missing.
		[r'^Go to \[OnlyOn\]: 1 result', r'^  OnlyOnW65C816'], [r'OnlyOnWindows', r'OnlyOn65C64']),
	('index-target-65c64', MakeIndexTarget(os.path.join('..', 'Debugging65C64', 'Debugging65C64.sln')),
		[r'^Go to \[OnlyOn\]: 1 result', r'^  OnlyOn65C64'], [r'OnlyOnWindows', r'OnlyOnW65C816']),
	('script-step-problems', {
		#A step no table has, in either script, or whose place isn't <line>:<column>, says so: "Script step <step>: <what
		#is wrong>" (CleanupPlan2 question 17: they did nothing, and the debugger's waited for a stop, for ever outside
		#debugging).  Every other check fails on that line.
		'RECENT': CALCULATOR_RECENT, 'OPEN': 'CalculatorParser.cpp', 'EDIT': 'caret:12,nosuchstep',
		'DEBUG': 'nosuchdebugstep,edit:selectto:x:1,edit:caret:2:1,printstatus'},
		[r"^Script step caret:12: its argument isn't <line>:<column>$", r'^Script step nosuchstep: no step has that name$',
		 r'^Script step nosuchdebugstep: no step has that name$', r"^Script step selectto:x:1: its argument isn't <line>:<column>$",
		 r'^Status line: '], []),
	('menus', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'CARET': '37:4', 'DEBUG': 'printmenus,clickmenu:View/Nope'},
		[r'^Menu File: New>, Save File as Template\.\.\., Open Project/Solution\.\.\., Add Solution\.\.\., Close Solution, Recent Solutions>, Clear Recent Solutions, Save \[Ctrl\+S\], Save All \[Ctrl\+Shift\+S\], Reload All from Disk \[Ctrl\+Alt\+Y\], Compare with File\.\.\., Settings\.\.\. \[Ctrl\+Alt\+S\], Exit$',
		 r'^Menu File/New: Project\.\.\., C\+\+ Class\.\.\., C\+\+ Header\.\.\., C\+\+ Source\.\.\.$',
		 r'^Menu File/Recent Solutions: 1 ',
		 r'^Menu Edit: Undo \[Ctrl\+Z\](\(disabled\))?, Redo \[Ctrl\+Shift\+Z\](\(disabled\))?, Cut \[Ctrl\+X\], Copy \[Ctrl\+C\], Paste \[Ctrl\+V\], Paste from History\.\.\. \[Ctrl\+Shift\+V\], Select All \[Ctrl\+A\], Extend Selection \[Ctrl\+W\], Shrink Selection \[Ctrl\+Shift\+W\], Comment Selection \[Ctrl\+K, C\], Uncomment Selection \[Ctrl\+K, U\], Comment with Block Comment \[Ctrl\+Shift\+/\], Move Line Up \[Ctrl\+Shift\+Up\], Move Line Down \[Ctrl\+Shift\+Down\], Reformat Code \[Ctrl\+Alt\+L\], Reformat File\.\.\. \[Ctrl\+Alt\+Shift\+L\], Find\.\.\. \[Ctrl\+F\], Replace\.\.\. \[Ctrl\+R\], Find Next \[F3\], Find Previous \[Shift\+F3\], Find Word at Caret \[Ctrl\+F3\], Find in Files\.\.\. \[Ctrl\+Shift\+F\], Replace in Files\.\.\. \[Ctrl\+Shift\+R\], Find Duplicates\.\.\. \[Ctrl\+Alt\+Shift\+D\], Complete Code \[Ctrl\+Space\], Complete Code by Type \[Ctrl\+Shift\+Space\]$',
		 r'^Menu Navigate: Back \[Ctrl\+Alt\+Left\](\(disabled\))?, Forward \[Ctrl\+Alt\+Right\](\(disabled\))?, Class\.\.\. \[Ctrl\+N\], File\.\.\. \[Ctrl\+Shift\+N\], Symbol\.\.\. \[Ctrl\+Alt\+Shift\+N\], Action\.\.\. \[Ctrl\+Shift\+A\], Line:Column\.\.\. \[Ctrl\+G\], Go to Source \[Ctrl\+B\], Go to Definition \[F12\], Go to Implementation\(s\) \[Ctrl\+Alt\+B\], Go to Type Declaration \[Ctrl\+Shift\+B\], Go to Super Method \[Ctrl\+U\], Go to Related Symbol \[Ctrl\+Alt\+Home\], Switch Header/Source \[Alt\+O\], File Structure \[Ctrl\+F12\], Next Method \[Alt\+Down\], Previous Method \[Alt\+Up\], Next Highlighted Error \[F2\], Previous Highlighted Error \[Shift\+F2\], Toggle Bookmark \[Ctrl\+F11\], Toggle Bookmark with Mnemonic\.\.\. \[Ctrl\+Shift\+F11\], Next Bookmark \[Alt\+F2\], Previous Bookmark \[Alt\+Shift\+F2\], Next Change \[Ctrl\+Alt\+Shift\+Down\], Previous Change \[Ctrl\+Alt\+Shift\+Up\], Highlight Usages in File \[Ctrl\+Shift\+F7\], Recent Files \[Ctrl\+E\], Recent Locations \[Ctrl\+Shift\+E\], Last Edit Location \[Ctrl\+Shift\+Backspace\], Next Edit Location, Select In\.\.\. \[Alt\+F1\], Type Hierarchy \[Ctrl\+H\], Method Hierarchy \[Ctrl\+Shift\+H\], Call Hierarchy \[Ctrl\+Alt\+H\], Show Class Uses Diagram \[Ctrl\+Alt\+Shift\+U\], Show Class Users Diagram \[Ctrl\+Alt\+Shift\+I\], Find Usages \[Alt\+F7\], Show Usages \[Ctrl\+Alt\+F7\], Find All References \[Shift\+F12\], Find Usages Settings\.\.\. \[Ctrl\+Alt\+Shift\+F7\], Next Occurrence \[Ctrl\+Alt\+Down\], Previous Occurrence \[Ctrl\+Alt\+Up\]$',
		 r'^Menu View: Solution Explorer \[Alt\+1\], Structure \[Alt\+7\], Commit, Find Usages \[Alt\+3\], Find \[Alt\+9\], Duplicates, Bookmarks \[Alt\+2\], Breakpoints, Hierarchy \[Alt\+8\], Build \[Alt\+6\], Indexing, Problems, TODO, Run \[Alt\+4\], Debug \[Alt\+5\], Locals, Call Stack, Processors, Threads, Autos, Watch 1, Watch 2, Watch 3, Watch 4, Profiler, Claude \[Alt\+0\], Git, Hide All Tool Windows \[Ctrl\+Shift\+F12\], Jump to Last Tool Window(\(disabled\))?, Quick Definition \[Ctrl\+Shift\+I\], Parameter Info \[Ctrl\+P\], Type Info \[Ctrl\+Shift\+P\], Quick Documentation \[Ctrl\+Q\], Editor Only\(disabled\), Editor and Preview\(disabled\), Preview Only\(disabled\), Increase Font Size \[Ctrl\+=\], Decrease Font Size \[Ctrl\+-\], Reset Font Size \[Ctrl\+0\]$',
		 r'^Menu Git: Commit\.\.\. \[Ctrl\+Alt\+Shift\+K\], Rollback\.\.\. \[Ctrl\+Alt\+Z\](\(disabled\))?, Branches\.\.\., Push\.\.\. \[Ctrl\+Shift\+K\](\(disabled\))?, Update Project\.\.\. \[Ctrl\+T\](\(disabled\))?, Pull\.\.\.(\(disabled\))?, Fetch(\(disabled\))?, Resolve Conflicts\.\.\.\(disabled\), Mark Resolved\(disabled\), Continue\(disabled\), Abort\.\.\.\(disabled\), Compare with HEAD, Compare with Branch\.\.\., Compare with Revision\.\.\., Annotate with Git Blame(\(disabled\))?, Show History(\(disabled\))?, Show Log, Cancel Git Command\(disabled\)$',
		 r'^Menu Build: Build \[Ctrl\+F9\], Rebuild All, Analyse Solution, Analyse Scope\.\.\., Run Check by Name\.\.\., Cancel \[Ctrl\+Pause/Break\]\(disabled\), Edit Build Configurations\.\.\.$',
		 r'^Menu Debug: Start Debugging \[F5\], Start Without Debugging \[Ctrl\+F5\], Profile, Show Profile, Clear Profile, Stop Debugging \[Shift\+F5\], Stop Running(\(disabled\))?, Restart \[Ctrl\+Shift\+F5\], Break All \[Ctrl\+Alt\+Pause/Break\], Attach to Emulator\.\.\., Step Into \[F11\], Step Over \[F10\], Step Out \[Shift\+F11\], Toggle Breakpoint \[F9\], New Breakpoint at Address\.\.\., New Data Breakpoint\.\.\.(\(disabled\))?, Delete All Breakpoints, Edit Configurations\.\.\., Windows>, QuickWatch\.\.\. \[Shift\+F9\](\(disabled\))?$',
		 r'^Menu Window: Reset Window Layout, Close All Documents, Switcher \[Ctrl\+Tab\], Select Next Tab \[Alt\+Right\], Select Previous Tab \[Alt\+Left\], Reopen Closed Tab(\(disabled\))?$',
		 r'^Menu Editor: Go to Source \[Ctrl\+B\], Find Usages \[Alt\+F7\], Find Usages Settings\.\.\. \[Ctrl\+Alt\+Shift\+F7\], Show Class Uses Diagram \[Ctrl\+Alt\+Shift\+U\], Show Class Users Diagram \[Ctrl\+Alt\+Shift\+I\], Show Context Actions \[Alt\+Enter\], Rename\.\.\. \[Shift\+F6\], Refactor>, Toggle Bookmark \[Ctrl\+F11\], Toggle Breakpoint \[F9\], Add Watch, QuickWatch\.\.\. \[Shift\+F9\](\(disabled\))?, Cut \[Ctrl\+X\], Copy \[Ctrl\+C\], Paste \[Ctrl\+V\], Paste from History\.\.\. \[Ctrl\+Shift\+V\], Compare with Clipboard, Ask Claude\.\.\.$',
		 r"^Menu Editor/Refactor: Rename File\.\.\., Safe Delete\.\.\. \[Alt\+Delete\], Introduce Variable\.\.\. \[Ctrl\+Alt\+V\], Introduce Field\.\.\. \[Ctrl\+Alt\+F\], Introduce Constant\.\.\. \[Ctrl\+Alt\+C\], Introduce Parameter\.\.\. \[Ctrl\+Alt\+P\], Introduce Typedef\.\.\. \[Ctrl\+Alt\+K\](\(disabled\))?, Inline\.\.\. \[Ctrl\+Alt\+N\], Change Signature\.\.\. \[Ctrl\+F6\], Unify Parameter Names, Generate Definition \[Ctrl\+Shift\+D\], Generate Declaration, Move Definition out of Class, Move Definition into Class, Pull Members Up\.\.\., Push Members Down\.\.\., Move\.\.\. \[F6\], Copy Class\.\.\., Move to Namespace\.\.\., Extract Method\.\.\. \[Ctrl\+Alt\+M\](\(disabled\))?, Merge Duplicates\.\.\., Extract Superclass\.\.\., Extract Interface\.\.\., Extract Class\.\.\., Encapsulate Field\.\.\., Optimise \#includes \[Ctrl\+Alt\+O\], Convert Macro\.\.\., Convert Pointer to Reference, Convert Reference to Pointer, Convert Enum to Enum Class\.\.\., Write Template's Interface\.\.\., Make Member Function const, Make Member Function static, Convert Function to Member Function, Convert Member Function to Function, Extract Template Parameter\.\.\., Remove Template Parameter$",
		 r'^Menu Explorer: Rename\.\.\., Open with System Program, Reformat Code, Optimise #includes, Copy Name, Copy Full Path, Copy Relative Path, Git>, Always Select Opened File, Open Files with Single Click$',
		 r'^Menu New: C\+\+ Class\.\.\., C\+\+ Header\.\.\., C\+\+ Source\.\.\., Copy Class\.\.\.$',
		 r'^Menu item \[View/Nope\] not found$'], []),
	('menu-clicks', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'CARET': '37:4', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'clickmenu:Editor/Rename...,answered:1,clickmenu:Navigate/File...,answered:2,clickmenu:Editor/Find Usages,'
			'clickmenu:Editor/Go to Source,printtabs,clickmenu:Edit/Select All,clickmenu:View/Build,'
			'clickmenu:Window/Reset Window Layout,clickmenu:Explorer/Always Select Opened File,clickmenu:File/Save All,printtabs'},
		[r'^Dialog \[Rename\] answered Cancel$', r'^Dialog \[Go To\] answered Cancel$',
		 r'^Tabs: .*>CalculatorParser\.h$', r'^Tabs: .*>CalculatorParser\.h$'], [r'not found', r'disabled']),
	('user-file-not-kept', dict(MakeNavigationCopy('  <RecentFile File="{folder}/Shapes.h" Line="6" Column="2"/>\n  <Bookmark File="{folder}/Shapes.cpp" Line="12"/>\n'), **{
		#A run that keeps no settings writes nothing of the user's file: a bookmark toggled doesn't rewrite it, and the
		#recent files in it stay (CleanupPlan3 P7 and G2, question 7: bookmarks, breakpoints and watches wrote it anyway,
		#without the recent files, whose parts wrote nothing then).
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h',
		'DEBUG': 'edit:caret:5:1,command:Bookmarks.Toggle,waitdelay:userfile,printuserfile'}),
		[r'^User file:$', r'<RecentFile File="\S*Shapes\.h" Line="6" Column="2"/>', r'<Bookmark File="\S*Shapes\.cpp" Line="12"/>'], [r'Shapes\.h" Line="5"']),
	('explorer-menus', {
		#Solution Explorer's menu, opened by the right button, has the items for what was pressed on: the startup solution
		#can't be made it, a folder, a project and a C++ file can be reformatted, a file git has commits of has Git, Show
		#History, and below the rows it is for no node, though one is still selected.  Made the startup solution, the
		#other one hasn't the item and the first has.
		'SOLUTION': os.path.join(HERE, 'Input', 'Pictures', 'Pictures.hcp65workspace'), 'OPEN': 'Shapes.cpp',
		'DEBUG': "edit:explorerselect:Solution 'Shapes',edit:explorermenu,edit:explorerselect:Solution 'Drawing',edit:explorermenu,"
		         'edit:explorerselect:Namespaces,edit:explorermenu,edit:explorerselect:Shapes.cpp,edit:explorermenu,edit:explorerspacemenu,edit:explorermenu,'
		         "edit:explorerselect:Solution 'Drawing',clickmenu:Explorer/Set as Startup Solution,edit:explorermenu,edit:explorerselect:Solution 'Shapes',edit:explorermenu"},
		[r'^Menu Explorer: Remove Solution, Reformat Code, Optimise #includes, Copy Name, Copy Full Path, Copy Relative Path, Always Select Opened File, Open Files with Single Click$',
		 r'^Menu Explorer: Set as Startup Solution, Remove Solution, Reformat Code, Optimise #includes, Copy Name, Copy Full Path, Copy Relative Path, Always Select Opened File, Open Files with Single Click$',
		 r'^Menu Explorer: Reformat Code, Optimise #includes, Copy Name, Copy Full Path, Copy Relative Path, Properties\.\.\., Always Select Opened File, Open Files with Single Click$',
		 r'^Menu Explorer: Rename\.\.\., Open with System Program, Reformat Code, Optimise #includes, Copy Name, Copy Full Path, Copy Relative Path, Git>, Always Select Opened File, Open Files with Single Click$',
		 r'^Menu Explorer/Git: Show History$',
		 r'^Menu Explorer space: Always Select Opened File, Open Files with Single Click$',
		 r'^Menu Explorer: Rename\.\.\., Open with System Program, Reformat Code, ',
		 r'^Menu Explorer: Remove Solution, ', r'^Menu Explorer: Set as Startup Solution, Remove Solution, '], [r'^Menu Explorer.*disabled', r'not found']),
	('explorer-menus-assembly', {
		#An assembly file, which Reformat Code and Optimise #includes do nothing to, hasn't them; its filter has, but no path.
		'SOLUTION': os.path.join(ROOT, 'HCP65', 'Libraries', 'Raster65Lib', 'Programs', 'Raster65Geometry', 'Raster65Geometry.sln'), 'OPEN': 'Raster65Bin.asm', 'EDIT': 'explorer',
		'DEBUG': 'edit:explorermenu,edit:explorerselect:Raster65Lib,edit:explorermenu'},
		[r'^Menu Explorer: Rename\.\.\., Open with System Program, Copy Name, Copy Full Path, Copy Relative Path, Git>, Always Select Opened File, Open Files with Single Click$',
		 r'^Menu Explorer: Reformat Code, Optimise #includes, Copy Name, Always Select Opened File, Open Files with Single Click$'], [r'^Menu Explorer.*disabled']),
	('explorer-copy', {
		#Copy Name, Copy Full Path and Copy Relative Path, of a file, a project and a solution: its name without what the
		#tree adds, its file's full path, and that from the folder above its git repository.  A filter has only its name.
		'SOLUTION': os.path.join(ROOT, 'HCP65', 'Libraries', 'Raster65Lib', 'Programs', 'Raster65Geometry', 'Raster65Geometry.sln'), 'OPEN': 'Raster65Bin.asm', 'EDIT': 'explorer',
		'DEBUG': 'clickmenu:Explorer/Copy Name,edit:printclipboard,clickmenu:Explorer/Copy Full Path,edit:printclipboard,clickmenu:Explorer/Copy Relative Path,edit:printclipboard,'
		         'edit:explorerselect:Raster65Geometry,clickmenu:Explorer/Copy Name,edit:printclipboard,clickmenu:Explorer/Copy Full Path,edit:printclipboard,clickmenu:Explorer/Copy Relative Path,edit:printclipboard,'
		         "edit:explorerselect:Solution 'Raster65Geometry',clickmenu:Explorer/Copy Name,edit:printclipboard,clickmenu:Explorer/Copy Full Path,edit:printclipboard,clickmenu:Explorer/Copy Relative Path,edit:printclipboard,"
		         'edit:explorerselect:Raster65Lib,clickmenu:Explorer/Copy Name,edit:printclipboard,clickmenu:Explorer/Copy Full Path'},
		[r'^Raster65Bin\.asm$', r'^(/|[A-Z]:).*[/\\]HCP65[/\\]Libraries[/\\]Raster65Lib[/\\]Raster65Bin\.asm$', r'^HCP65[/\\]Libraries[/\\]Raster65Lib[/\\]Raster65Bin\.asm$',
		 r'^Raster65Geometry$', r'^(/|[A-Z]:).*[/\\]Raster65Geometry[/\\]Raster65Geometry\.vcxproj$', r'^HCP65[/\\]Libraries[/\\].*[/\\]Raster65Geometry\.vcxproj$',
		 r'^Raster65Geometry$', r'^(/|[A-Z]:).*[/\\]Raster65Geometry[/\\]Raster65Geometry\.sln$', r'^HCP65[/\\]Libraries[/\\].*[/\\]Raster65Geometry\.sln$',
		 r'^Raster65Lib$', r'^Menu item \[Explorer/Copy Full Path\] not found$'], []),
	('explorer-options', {
		#Solution Explorer's menu's Always Select Opened File selects the file of the editor shown in the tree as tabs
		#are chosen (the checks' own opening of a file selects it there anyway), and Open Files with Single Click has
		#one click open a file; both are written with the settings, and neither once both are off.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'edit:open:Shapes.h,edit:open:Main.cpp,command:Window.PreviousTab,printtabs,printexplorer,command:Explorer.AlwaysSelectOpenedFile,printexplorer,command:Window.PreviousTab,printexplorer,'
		         'command:Explorer.OpenFilesWithSingleClick,printexplorer,edit:print,printsettings,command:Explorer.AlwaysSelectOpenedFile,command:Explorer.OpenFilesWithSingleClick,command:Window.NextTab,printtabs,printexplorer,printsettings'},
		[r'^Tabs: Shapes\.cpp >Shapes\.h Main\.cpp$', r'^Explorer: \[.*Navigation[/\\]Main\.cpp\]$', r'^Explorer: \[.*Navigation[/\\]Shapes\.h\]$', r'^Explorer options: always select$',
		 r'^Explorer: \[.*Navigation[/\\]Shapes\.cpp\]$', r'^Explorer options: always select$', r'^Explorer: \[.*Navigation[/\\]Shapes\.cpp\]$', r'^Explorer options: always select single click$',
		 r'Shapes\.cpp \(focus\) line 12: ', r'<Explorer AlwaysSelect="true" SingleClick="true"/>', r'^Tabs: Shapes\.cpp >Shapes\.h Main\.cpp$',
		 r'^Explorer: \[.*Navigation[/\\]Shapes\.cpp\]$', r'^Settings file:$', r'^</Settings>$'], [r'ERROR', r'not found, not enabled']),
	('explorer-options-read', {
		#The settings as they were written: the tree follows the editor shown and opens with one click.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Explorer AlwaysSelect="true" SingleClick="true"/>\n</Settings>\n'),
		'DEBUG': 'edit:open:Shapes.h,edit:open:Main.cpp,command:Window.PreviousTab,printexplorer'},
		[r'^Explorer: \[.*Navigation[/\\]Shapes\.h\]$', r'^Explorer options: always select single click$'], [r'ERROR']),
	('tool-window-keys', {
		#A tool window's key (Alt+2 Bookmarks ... Alt+9 Find, and Structure's and Hierarchy's): the window is shown, in
		#front of its group's tabs, and has the keys; run again while it has them, it is hidden and the editor has the
		#keys.  A window shown that hasn't the keys is given them, not hidden.  Jump to Last Tool Window shows the one
		#that last had the keys, hidden since or not.  View has each window's keys beside its name.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '6:10',
		'DEBUG': 'edit:printtoolwindows,command:View.Bookmarks,edit:printtoolwindows,command:View.Bookmarks,edit:printtoolwindows,edit:print,'
		         'command:View.Build,command:View.FindUsages,edit:printtoolwindows,command:View.Build,edit:printtoolwindows,'
		         'command:View.Structure,edit:printtoolwindows,command:View.Structure,edit:printtoolwindows,edit:print,command:View.JumpToLastToolWindow,edit:printtoolwindows,'
		         'command:Navigate.TypeHierarchy,edit:printtoolwindows,command:View.Hierarchy,edit:printtoolwindows,command:View.Hierarchy,edit:printtoolwindows,'
		         'command:View.Run,command:View.Debug,command:View.Find,edit:printtoolwindows,printmenus'},
		[r'^Tool windows: Solution Explorer 1 \(front\), Structure 2, Commit \(hidden\), Find Usages 1 \(front\), Find 2, Duplicates 3, Bookmarks 4, Breakpoints \(hidden\), Hierarchy 5, Build 6, Indexing 7, Problems 8, TODO 9, Run 10, Debug 11, Locals \(hidden\), Call Stack \(hidden\), Processors \(hidden\), Threads \(hidden\), Autos \(hidden\), Watch 1 \(hidden\), Watch 2 \(hidden\), Watch 3 \(hidden\), Watch 4 \(hidden\), Profiler 12, Claude 13, Git \(hidden\)$', r'^Last tool window: none$',
		 r'^Tool windows: .*Find Usages 1, .*Bookmarks 4 \(front, keys\), ', r'^Last tool window: Bookmarks$',
		 r'^Tool windows: .*Bookmarks \(hidden\), Breakpoints \(hidden\), Hierarchy 4 \(front\), ', r'^Last tool window: Bookmarks$', r'Main\.cpp \(focus\) line 6: ',
		 r'^Tool windows: .*Find Usages 1 \(front, keys\), .*Build 5, ', r'^Tool windows: .*Find Usages 1, .*Build 5 \(front, keys\), ', r'^Last tool window: Build$',
		 r'^Tool windows: Solution Explorer 1, Structure 2 \(front, keys\), ', r'^Tool windows: Solution Explorer \(front\), Structure \(hidden\), ', r'^Last tool window: Structure$', r'Main\.cpp \(focus\) line 6: ',
		 r'^Tool windows: Solution Explorer 1, Structure 2 \(front, keys\), ',
		 r'^Tool windows: .*Hierarchy 4 \(front, keys\), ', r'^Tool windows: .*Hierarchy \(hidden\), ', r'^Tool windows: .*Hierarchy 4 \(front, keys\), ',
		 r'^Tool windows: .*Find 2 \(front, keys\), ', r'^Last tool window: Find$',
		 r'^Menu View: Solution Explorer \[Alt\+1\], Structure \[Alt\+7\], Commit, Find Usages \[Alt\+3\], Find \[Alt\+9\], Duplicates, Bookmarks \[Alt\+2\], Breakpoints, Hierarchy \[Alt\+8\], Build \[Alt\+6\], Indexing, Problems, TODO, Run \[Alt\+4\], Debug \[Alt\+5\], Locals, Call Stack, Processors, Threads, Autos, Watch 1, Watch 2, Watch 3, Watch 4, Profiler, Claude \[Alt\+0\], Git, '
		 r'Hide All Tool Windows \[Ctrl\+Shift\+F12\], Jump to Last Tool Window, Quick Definition'], [r'ERROR']),
	('tool-window-real-keys', {
		#The tool windows' keys as a keyboard's presses: Alt+2 from the editor shows Bookmarks with the keys, and Alt+2
		#again, pressed in Bookmarks, hides it; Alt+7 the same for Structure, from its tree; Control+Shift+F12 hides
		#every tool window and, again, puts them back.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '6:10',
		'DEBUG': 'edit:printcrumbs,edit:press:Left Alt,edit:tap:2,edit:release:Left Alt,edit:printtoolwindows,edit:press:Left Alt,edit:tap:2,edit:release:Left Alt,edit:printtoolwindows,edit:print,'
		         'edit:press:Left Alt,edit:tap:7,edit:release:Left Alt,edit:printtoolwindows,edit:press:Left Alt,edit:tap:7,edit:release:Left Alt,edit:printtoolwindows,'
		         'edit:press:Left Control,edit:press:Left Shift,edit:tap:F12,edit:release:Left Shift,edit:release:Left Control,edit:printtoolwindows,'
		         'edit:press:Left Control,edit:press:Left Shift,edit:tap:F12,edit:release:Left Shift,edit:release:Left Control,edit:printtoolwindows,edit:print'},
		[r'^Tool windows: .*Bookmarks 4 \(front, keys\), ', r'^Tool windows: .*Bookmarks \(hidden\), ', r'Main\.cpp \(focus\) line 6: ',
		 r'^Tool windows: Solution Explorer 1, Structure 2 \(front, keys\), ', r'^Tool windows: Solution Explorer \(front\), Structure \(hidden\), ',
		 r'^Tool windows: Solution Explorer \(hidden\), Structure \(hidden\), Commit \(hidden\), Find Usages \(hidden\), .*Claude \(hidden\), Git \(hidden\)$',
		 r'^Hidden by Hide All: Solution Explorer, Claude, Profiler, Debug, Run, TODO, Problems, Indexing, Build, Hierarchy, Duplicates, Find, Find Usages$',
		 r'^Tool windows: Solution Explorer \(front\), Structure \(hidden\), Commit \(hidden\), Find Usages 1, Find 2, Duplicates 3, Bookmarks \(hidden\), Breakpoints \(hidden\), Hierarchy 4 \(front\), Build 5, Indexing 6, Problems 7, TODO 8, Run 9, Debug 10, Locals \(hidden\), Call Stack \(hidden\), Processors \(hidden\), Threads \(hidden\), Autos \(hidden\), Watch 1 \(hidden\), Watch 2 \(hidden\), Watch 3 \(hidden\), Watch 4 \(hidden\), Profiler 11, Claude 12, Git \(hidden\)$',
		 r'^Hidden by Hide All: none$', r'Main\.cpp \(focus\) line 6: '], [r'ERROR']),
	('context-submenu', dict(MakeNamespacesCopy(), **{
		#contextsubmenu: (the Refactor menu's picture) opens the editor's right-click menu and its Refactor menu, which
		#is the popup open last; a submenu it hasn't is said.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '24:19', 'DEBUG': 'contextsubmenu:Refactor,edit:printpopup,contextsubmenu:Nothing'}),
		[r'^Popup: Rename File\.\.\. \| Safe Delete\.\.\. \| Introduce Variable\.\.\.', r'^No submenu \[Nothing\]\.$'], []),
	('dock-size', {
		#HCP65_IDE_DOCK's size:<pane>:<pixels> makes the pane's group that tall, as its sash dragged would: the
		#pictures' tool windows (IDEImages.py) are taller than the bottom's 180.  A pane that isn't there is said, first.  The
		#step dock:<move> makes one later, as the script runs (the debugger's windows are placed when debugging starts).
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'DOCK': 'size:Build:300,size:NoSuchPane:300',
		'DEBUG': 'command:View.Build,edit:printtoolwindows,dock:size:Build:250,edit:printtoolwindows'},
		[r'^No docked pane \[NoSuchPane\]\.$', r'^Tool window areas: Solution Explorer 5,72 320x699, Build 330,471 945x300$',
		 r'^Tool window areas: Solution Explorer 5,72 320x699, Build 330,521 945x250$'], []),
	('tool-windows-hide-all', {
		#Hide All Tool Windows: every docked tool window is hidden and the editor has the keys; again, they are back
		#where they were, each group as large, its tabs in their order and the same tab in front.  Windows shown by
		#themselves in between (and hidden by their keys or by the command) don't take the others' place: what was
		#hidden is kept until it is put back, and a window goes back to where it was the first time.  With nothing
		#docked and nothing hidden by it, the status line says so.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '6:10',
		'DEBUG': 'command:View.Structure,command:View.Build,edit:printtoolwindows,command:View.HideAllToolWindows,edit:printtoolwindows,edit:print,'
		         'command:View.HideAllToolWindows,edit:printtoolwindows,command:View.HideAllToolWindows,command:View.Find,edit:printtoolwindows,command:View.Find,'
		         'command:View.Run,command:View.Bookmarks,edit:printtoolwindows,command:View.HideAllToolWindows,edit:printtoolwindows,command:View.HideAllToolWindows,edit:printtoolwindows'},
		[r'^Tool windows: Solution Explorer 1, Structure 2 \(front\), Commit \(hidden\), Find Usages 1, Find 2, Duplicates 3, Bookmarks 4, Breakpoints \(hidden\), Hierarchy 5, Build 6 \(front, keys\), Indexing 7, Problems 8, TODO 9, Run 10, Debug 11, Locals \(hidden\), Call Stack \(hidden\), Processors \(hidden\), Threads \(hidden\), Autos \(hidden\), Watch 1 \(hidden\), Watch 2 \(hidden\), Watch 3 \(hidden\), Watch 4 \(hidden\), Profiler 12, Claude 13, Git \(hidden\)$',
		 r'^Tool window areas: Structure 5,72 320x699, Build 330,591 945x180$', r'^Hidden by Hide All: none$',
		 r'^Tool windows: Solution Explorer \(hidden\), Structure \(hidden\), Commit \(hidden\), Find Usages \(hidden\), Find \(hidden\), Duplicates \(hidden\), Bookmarks \(hidden\), Breakpoints \(hidden\), Hierarchy \(hidden\), Build \(hidden\), Indexing \(hidden\), Problems \(hidden\), TODO \(hidden\), Run \(hidden\), Debug \(hidden\), Locals \(hidden\), Call Stack \(hidden\), Processors \(hidden\), Threads \(hidden\), Autos \(hidden\), Watch 1 \(hidden\), Watch 2 \(hidden\), Watch 3 \(hidden\), Watch 4 \(hidden\), Profiler \(hidden\), Claude \(hidden\), Git \(hidden\)$',
		 r'^Tool window areas: none$', r'^Last tool window: Build$', r'^Hidden by Hide All: Structure, Solution Explorer, Claude, Profiler, Debug, Run, TODO, Problems, Indexing, Build, Hierarchy, Bookmarks, Duplicates, Find, Find Usages$',
		 r'Main\.cpp \(focus\) line 6: ',
		 r'^Tool windows: Solution Explorer 1, Structure 2 \(front\), Commit \(hidden\), Find Usages 1, Find 2, Duplicates 3, Bookmarks 4, Breakpoints \(hidden\), Hierarchy 5, Build 6 \(front\), Indexing 7, Problems 8, TODO 9, Run 10, Debug 11, Locals \(hidden\), Call Stack \(hidden\), Processors \(hidden\), Threads \(hidden\), Autos \(hidden\), Watch 1 \(hidden\), Watch 2 \(hidden\), Watch 3 \(hidden\), Watch 4 \(hidden\), Profiler 12, Claude 13, Git \(hidden\)$',
		 r'^Tool window areas: Structure 5,72 320x699, Build 330,591 945x180$', r'^Hidden by Hide All: none$',
		 r'^Tool windows: Solution Explorer \(hidden\), .*Find \(front, keys\), Duplicates \(hidden\), ', r'^Tool window areas: Find 5,591 1270x180$',
		 r'^Tool windows: .*Find \(hidden\), Duplicates \(hidden\), Bookmarks 2 \(front, keys\), Breakpoints \(hidden\), Hierarchy \(hidden\), Build \(hidden\), Indexing \(hidden\), Problems \(hidden\), TODO \(hidden\), Run 1, ',
		 r'^Hidden by Hide All: Structure, Solution Explorer, Claude, Profiler, Debug, Run, TODO, Problems, Indexing, Build, Hierarchy, Bookmarks, Duplicates, Find, Find Usages$',
		 r'^Tool window areas: none$', r'^Hidden by Hide All: Structure, Solution Explorer, Claude, Profiler, Debug, Run, TODO, Problems, Indexing, Build, Hierarchy, Bookmarks, Duplicates, Find, Find Usages$',
		 r'^Tool windows: Solution Explorer 1, Structure 2 \(front\), Commit \(hidden\), Find Usages 1, Find 2, Duplicates 3, Bookmarks 4, Breakpoints \(hidden\), Hierarchy 5, Build 6 \(front\), Indexing 7, Problems 8, TODO 9, Run 10, Debug 11, Locals \(hidden\), Call Stack \(hidden\), Processors \(hidden\), Threads \(hidden\), Autos \(hidden\), Watch 1 \(hidden\), Watch 2 \(hidden\), Watch 3 \(hidden\), Watch 4 \(hidden\), Profiler 12, Claude 13, Git \(hidden\)$',
		 r'^Tool window areas: Structure 5,72 320x699, Build 330,591 945x180$', r'^Last tool window: Bookmarks$', r'^Hidden by Hide All: none$'], [r'ERROR']),
	('tool-windows-hide-all-kept', dict(MakeHideAllKeptCopy(), **{
		#Hide All Tool Windows hides floating and auto hidden windows too, and what it hid is kept in the workspace's
		#layout: opened again, the IDE has them still hidden, and the command puts them back as they were, Structure
		#floating and Build on its edge.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp',
		'DEBUG': 'edit:printtoolwindows,command:View.HideAllToolWindows,edit:printtoolwindows'}),
		[r'^Tool windows: Solution Explorer \(hidden\), Structure \(hidden\), .*Build \(hidden\), .*Claude \(hidden\), Git \(hidden\)$',
		 r'^Hidden by Hide All: Solution Explorer, Structure, Claude, Profiler, Debug, Run, TODO, Problems, Indexing, Hierarchy, Bookmarks, Duplicates, Find, Find Usages, Build$',
		 r'^Tool windows: Solution Explorer \(front\), Structure \(floating\), Commit \(hidden\), Find Usages 1 \(front\), .*Build \(edge\), .*Profiler 11, Claude 12, Git \(hidden\)$', r'^Hidden by Hide All: none$'], [r'ERROR']),
	('tool-windows-jump-to-last', {
		#Jump to Last Tool Window does nothing until a tool window has had the keys.  Then it shows the last that had
		#them and gives them back: one hidden by its own key, and one hidden with the rest by Hide All Tool Windows,
		#which comes back by itself.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '6:10',
		'DEBUG': 'command:View.JumpToLastToolWindow,edit:printtoolwindows,command:View.Bookmarks,command:View.Build,command:View.Build,edit:printtoolwindows,edit:print,'
		         'command:View.JumpToLastToolWindow,edit:printtoolwindows,command:View.HideAllToolWindows,edit:printtoolwindows,command:View.JumpToLastToolWindow,edit:printtoolwindows'},
		[r'^Command \[View\.JumpToLastToolWindow\] not found, not enabled or did nothing\.$', r'^Last tool window: none$',
		 r'^Tool windows: .*Bookmarks 4, Breakpoints \(hidden\), Hierarchy 5, Build \(hidden\), Indexing 6 \(front\), Problems 7, TODO 8, ', r'^Last tool window: Build$', r'Main\.cpp \(focus\) line 6: ',
		 r'^Tool windows: .*Bookmarks 4, Breakpoints \(hidden\), Hierarchy 5, Build 6 \(front, keys\), ', r'^Tool windows: .*Build \(hidden\), ', r'^Last tool window: Build$',
		 r'^Tool windows: .*Hierarchy \(hidden\), Build \(front, keys\), Indexing \(hidden\), Problems \(hidden\), TODO \(hidden\), ', r'^Tool window areas: Build 5,591 1270x180$'], [r'ERROR']),
	('external-changes', dict(MakeExternalCopy(), **{
		#Files changed outside the IDE are noticed (ExternalChangesPlan.txt step 2): the watcher watches the folder of
		#every file the solution holds.  A file held written by another program is noticed, and the status line says
		#so, once, though the watcher may tell of the write twice; a project deleted is too, and its solution is read
		#again without it (step 5), though the project's file is still watched; a file the IDE saved itself isn't
		#noticed, nor a file in the folder that isn't held.  Comparing every file held again (as activating the window
		#does) finds nothing more.
		'OPEN': 'Library.cpp',
		'DEBUG': 'edit:caret:1:1,edit:key:enter,command:File.Save,printdisklines:Library.cpp,diskwrite:Notes.txt|Not held,'
		         'diskwrite:Program.cpp|int main(void) { return 1; }\\n,waitexternal,printexternal,'
		         'diskdelete:Library.vcxproj,waitexternal,compareexternal,printexternal'}),
		[r'^1\|$', r'^Status: Changed outside the IDE: Program\.cpp\.$', r'^External: noticed$',
		 r'^External: watching 8 files in 1 folders, 1 noticed$',
		 r'^Status: Changed outside the IDE: Library\.vcxproj\.$',
		 r'^Status: Read again from disk: Program\.sln \(indexed again: the projects or their settings changed\)\.$',
		 r'^External: watching 8 files in 1 folders, 2 noticed$'],
		[r'External noticed: (Library\.cpp|Notes\.txt)', r'Changed outside the IDE: .*(Library\.cpp|Notes\.txt)', r'nothing noticed',
		 r"wasn't made", r'not watching', r'^disk(write|delete): ']),
	('external-open-files', dict(MakeExternalCopy(), **{
		#An open file changed outside the IDE is read again if its tab has no edits of its own; if it has, which to keep is
		#asked (Keep My Changes here).  One deleted keeps its tab, unsaved and named "(deleted)", and put back it is read
		#again (ExternalChangesPlan.txt steps 3 and 4).
		'OPEN': 'Library.cpp', 'DIALOG_ANSWER': 'Keep My Changes',
		'DEBUG': 'diskwrite:Library.cpp|int Library(void) { return 2; }\\n,waitexternal,edit:printline:1,printtabs,'
		         'edit:caret:1:1,edit:key:enter,diskwrite:Library.cpp|int Library(void) { return 3; }\\n,waitexternal,answered:1,edit:printline:2,printtabs,'
		         'edit:open:Program.cpp,diskdelete:Program.cpp,waitexternal,printtabs,'
		         'diskwrite:Program.cpp|int main(void) { return 4; }\\n,waitexternal,edit:printline:1,printtabs'}),
		[r'^Status: Changed outside the IDE: Library\.cpp \(read again\)\.$', r'^Line 1: \[int Library\(void\) \{ return 2; \}\]$',
		 r'^Tabs: >Library\.cpp$',
		 r'^Status: Changed outside the IDE: Library\.cpp \(its tab has unsaved changes: which to keep is asked\)\.$',
		 r'^Dialog \[File Changed on Disk\] answered Keep My Changes$',
		 r'^Status: Library\.cpp keeps your changes: Save writes them over the file on disk\.$',
		 r'^Line 2: \[int Library\(void\) \{ return 2; \}\]$', r'^Tabs: >Library\.cpp\*$',
		 r'^Status: Changed outside the IDE: Program\.cpp \(deleted: its tab keeps its text\)\.$',
		 r'^Tabs: Library\.cpp\* >Program\.cpp \(deleted\)\*$',
		 r'^Status: Changed outside the IDE: Program\.cpp \(read again\)\.$', r'^Line 1: \[int main\(void\) \{ return 4; \}\]$',
		 r'^Tabs: Library\.cpp\* >Program\.cpp$'],
		[r'nothing noticed', r'not watching', r'^disk(write|delete): ']),
	('external-conflict', dict(MakeExternalCopy(), **{
		#An open file changed outside the IDE whose tab has edits of its own: Show Difference shows the disk's text
		#against the tab's and asks again, and Load Disk Changes reads the file over the edits, which Undo puts back
		#(ExternalChangesPlan.txt step 4).
		'OPEN': 'Library.cpp', 'DIALOG_ANSWER': 'Show Difference|Load Disk Changes',
		'DEBUG': 'edit:caret:1:1,edit:key:enter,diskwrite:Library.cpp|int Library(void) { return 5; }\\n,waitexternal,answered:2,printdiffs,'
		         'edit:open:Library.cpp,edit:printline:1,printtabs,command:Edit.Undo,edit:printline:2,printtabs'}),
		[r'^Status: Changed outside the IDE: Library\.cpp \(its tab has unsaved changes: which to keep is asked\)\.$',
		 r'^Dialog \[File Changed on Disk\] answered Show Difference$', r'^Dialog \[File Changed on Disk\] answered Load Disk Changes$',
		 r'^Status: Library\.cpp was read again from disk: Undo puts your changes back\.$', r'^Diffs: \[>?Library\.cpp on disk',
		 r'^Line 1: \[int Library\(void\) \{ return 5; \}\]$', r'^Tabs: >Library\.cpp$',
		 r'^Line 2: \[int Library\(void\) \{ return 0; \}\]$', r'^Tabs: >Library\.cpp\*$'],
		[r'nothing noticed', r'not watching', r'^disk(write|delete): ']),
	('external-reload', dict(MakeExternalCopy(), **{
		#File | Reload All from Disk (Ctrl+Alt+Y) compares every file held again at once, as activating the window does,
		#and says so when nothing had changed (ExternalChangesPlan.txt step 7).  It is on the File menu after Save All.
		'OPEN': 'Program.cpp',
		'DEBUG': 'diskwrite:Notes.txt|Not held,edit:keys:Control+Alt+Y,waitcompare,printmenus'}),
		[r'^Status: Reload All from Disk: no file had changed outside the IDE\.$', r'^Menu File: .*Save All \[Ctrl\+Shift\+S\], Reload All from Disk \[Ctrl\+Alt\+Y\], '],
		[r"wasn't made", r'Changed outside the IDE', r'not watching', r'^disk(write|delete|replace): ']),
	('external-projects', dict(MakeExternalCopy(), **{
		#A project changed outside the IDE is read again with its solution (ExternalChangesPlan.txt step 5): a file put
		#in it is indexed, without indexing the workspace again, and Solution Explorer keeps what was selected and
		#expanded; one taken out is forgotten.  A file of a project changed outside, not open, is indexed again (step 6).
		'OPEN': 'Program.cpp', 'WAIT_INDEX': '1', 'EDIT': 'explorer',
		'DEBUG': 'printexplorer,diskwrite:New.cpp|int NewFunction(void) { return 7; }\\n,'
		         'diskreplace:Library.vcxproj|<ClCompile Include="Library.cpp">|<ClCompile Include="New.cpp" />\\n    <ClCompile Include="Library.cpp">,'
		         'waitexternal,printexternal,printexplorer,printindexing,edit:gotolist:2:NewFunction,closetab,'
		         'diskwrite:New.cpp|int RenamedFunction(void) { return 8; }\\n,waitexternal,edit:gotolist:2:RenamedFunction,closetab,edit:gotolist:2:NewFunction,'
		         'diskreplace:Library.vcxproj|<ClCompile Include="New.cpp" />|,waitexternal,printexternal,edit:gotolist:2:RenamedFunction'}),
		[r'^Explorer: \[.*Program\.cpp\]$', r'^Status: Changed outside the IDE: Library\.vcxproj\.$',
		 r'^Status: Read again from disk: Program\.sln \(1 added, 0 taken out\)\.$', r'^External: watching 9 files in 1 folders, ',
		 r'^Explorer: \[.*Program\.cpp\]$', r'^Go to \[NewFunction\]: 1 result',
		 r'^Status: Changed outside the IDE: New\.cpp\.$', r'^Go to \[RenamedFunction\]: 1 result', r'^Go to \[NewFunction\]: 0 results',
		 r'^Status: Read again from disk: Program\.sln \(0 added, 1 taken out\)\.$', r'^External: watching 8 files in 1 folders, ',
		 r'^Go to \[RenamedFunction\]: 0 results'],
		[r'nothing noticed', r'not watching', r'^disk(write|delete|replace): ', r'indexed again']),
	('external-projects-header', dict(MakeExternalHeaderCopy(), **{
		#A header open while its project is read again: it is still parsed in the unit that included it (a header no unit
		#includes isn't indexed as it is edited), so what is typed in it then is indexed.  With that unit taken out of the
		#project too the header stays open, on its own.  The IDE crashed at the next tick, as which unit included a header
		#was freed with the projects.
		'OPEN': 'Counter.h', 'WAIT_INDEX': '1',
		'DEBUG': 'diskwrite:New.cpp|int NewFunction(void) { return 7; }\\n,'
		         'diskreplace:Library.vcxproj|<ClInclude Include="Counter.h" />|<ClInclude Include="Counter.h" />\\n    <ClCompile Include="New.cpp" />,'
		         'waitexternal,wait:300,edit:caret:1:1,edit:type:int Typed(void); ,wait:1500,edit:gotolist:2:Typed,edit:gotolist:2:NewFunction,edit:open:Counter.h,'
		         'diskreplace:Library.vcxproj|<ClCompile Include="Library.cpp">|<ClCompile Include="Gone.cpp">,waitexternal,wait:1000,printtabs'}),
		[r'^Status: Read again from disk: Program\.sln \(1 added, 0 taken out\)\.$', r'^Go to \[Typed\]: 1 result', r'^Go to \[NewFunction\]: 1 result',
		 r'^Status: Read again from disk: Program\.sln \(1 added, 1 taken out\)\.$', r'^Tabs: >Counter\.h\* New\.cpp$'],
		[r'nothing noticed', r'not watching', r'^disk(write|delete|replace): ', r'indexed again']),
]

if os.name != 'nt':
	#The stand-in for Claude Code is a shell script, which Windows can't start as a program.
	CHECKS.append(('claude-menu', {
		#The Claude tab's conversation has a menu of its own: Copy, Copy All and Select All, Stop (dim while Claude
		#isn't working) and New Conversation.  Copy All copies the conversation; New Conversation empties it, as the
		#tab's button does.
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'claude'),
		'DEBUG': 'clickmenu:View/Claude,edit:claudeclick:request,edit:claudetype:Hello there,edit:claudeclick:send,claudedone,'
		         'edit:claudemenu,edit:outputmenuclick:Copy All,edit:printclipboard,edit:claudemenu,edit:outputmenuclick:New Conversation,edit:printclaude'},
		[r'^Menu Claude: Copy \[Ctrl\+C\], Copy All, Select All \[Ctrl\+A\], Stop\(disabled\), New Conversation$', r'^Clipboard:$', r'^> Hello there$',
		 r'^Menu Claude: Copy', r'^Claude status: \[New conversation\.\]$', r'^Claude conversation: \[\]$'], [r'ERROR', r'Menu Claude: none']))
	CHECKS.append(('claude-request', {
		#The Claude tab used as it is by hand, with a stand-in for Claude Code (Input/Claude/claude) that reads Engine.h
		#and answers with what it was asked.  A press in the request's empty box gives it the keys (sized by its text it
		#was no pixels wide, the press missed it and nothing could be typed), what is typed goes in it, and a press on
		#Send sends it: the request, the tool's line (the file named from Claude's folder) and the answer are in the
		#conversation, the box is empty and has the keys again, so the next request is typed without another press.
		#Shift+Enter, pressed on the script's keyboard, starts a line in the request and Enter sends it, both lines.
		#Claude Code is started with CLAUDE_CODE_ADDITIONAL_DIRECTORIES_CLAUDE_MD=1, so the CLAUDE.md files of the
		#folders it is also given are read.  It isn't given the index, which this run doesn't serve (claude-index is).
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'claude'),
		'DEBUG': 'clickmenu:View/Claude,edit:claudeclick:request,edit:printclaude,edit:claudetype:Hello there,edit:printclaude,'
		         'edit:claudeclick:send,claudedone,edit:printclaude,edit:claudetype:Second,edit:press:Left Shift,edit:tap:Enter,'
		         'edit:release:Left Shift,edit:claudetype:line,edit:printclaude,edit:tap:Enter,claudedone,edit:printclaude'},
		[r'^Claude: .* keys request$', r'^Claude request: \[\]$', r'^Claude request: \[Hello there\]$',
		 r'^Claude: .* keys request$', r'^Claude status: \[Done, \$0\.01\.\]$', r'^Claude request: \[\]$',
		 r'^Claude conversation: \[> Hello there$', r'^  Read Engine\.h$', r'^Started in RenameFile \(new\), also given: HCP65-IDE$',
		 r'^Their CLAUDE\.md files: read$', r'^Servers: none, allowed: nothing, index file: none$', r'^Asked: Hello there\]$', r'^Claude request: \[Second$', r'^line\]$',
		 r'^Claude: .* keys request$', r'^Claude request: \[\]$', r'^> Second$', r'^> line$',
		 r'^Started in RenameFile \(carried on\), also given: HCP65-IDE$', r'^Asked: Second\]$'],
		[r'^Claude: .* keys nothing$']))
	CHECKS.append(('claude-index', {
		#The Claude tab's Claude Code is given the IDE's index: the hcp65mcp beside the IDE, its tools allowed, and the
		#file that says how this IDE is asked, for as long as the index is served.
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'claude'), 'SETTINGS': MakeSettingsFile(),
		'CLAUDE_EDITS': 'serve:false', 'DIALOG_ANSWER': 'OK', 'BESIDE': lambda cRun, aszLines, aszSecrets: None,
		'DEBUG': 'wait:300,clickmenu:View/Claude,edit:claudeclick:request,edit:claudetype:First,edit:tap:Enter,claudedone,'
		         'clickmenu:File/Settings...,answered:1,wait:300,edit:claudeclick:request,edit:claudetype:Second,edit:tap:Enter,claudedone,edit:printclaude'},
		[r'^Servers: hcp65 hcp65mcp, allowed: mcp__hcp65, index file: there$', r'^Asked: First', r'^Servers: none, allowed: nothing, index file: none$', r'^Asked: Second'], [r'ERROR']))
	CHECKS.append(('claude-register', {
		#Settings' Claude page's Register with Claude Code: Claude Code's own commands take the last entry out and put
		#this IDE's hcp65mcp in (the stand-in takes nothing else), and the dialog that says it is done, over the
		#settings, gives the rule that allows its tools.
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'claude'),
		'CLAUDE_EDITS': 'register', 'DIALOG_ANSWER': 'OK|Cancel', 'DEBUG': 'clickmenu:File/Settings...,answered:2,printregistration'},
		[r'^Dialog \[Register with Claude Code\] answered OK$', r'^Dialog \[Settings\] answered Cancel$',
		 r'^Registered: \[Claude Code sessions started from now on can ask this IDE'], [r'ERROR', r"wasn't registered"]))
	CHECKS.append(('claude-register-closed', {
		#The settings closed before registering has ended (the step starts it with none open): the IDE's window goes on
		#with it, and the dialog is over that.
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'claude'),
		'DIALOG_ANSWER': 'OK', 'DEBUG': 'registerindex,answered:1,printregistration'},
		[r'^Dialog \[Register with Claude Code\] answered OK$', r'^Registered: \[Claude Code sessions started from now on can ask this IDE'], [r'ERROR', r"wasn't registered"]))
	CHECKS.append(('claude-register-missing', {
		#Claude Code can't be started: the dialog says so, and nothing is registered.
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'nowhere'),
		'CLAUDE_EDITS': 'register', 'DIALOG_ANSWER': 'OK|Cancel', 'DEBUG': 'clickmenu:File/Settings...,answered:2,printregistration'},
		[r'^Dialog \[Register with Claude Code\] answered OK$', r"^Registered: \[The index wasn't registered", r'Is claude on the path\?'], []))
	CHECKS.append(('claude-directory-repository', {
		#Settings' Claude page's "The startup solution's repository": Claude is started in the repository the startup
		#solution's folder is in, which every project of this solution is in too, so it is given no other folder.
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'claude'),
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Claude Directory="Repository" Folder=""/>\n</Settings>\n'),
		'DEBUG': 'clickmenu:View/Claude,edit:claudeclick:request,edit:claudetype:Where,edit:tap:Enter,claudedone,edit:printclaude'},
		[r'^Claude status: \[Done, \$0\.01\.\]$', r'^Claude conversation: \[> Where$', r'^Started in HCP65-IDE \(new\), also given:$', r'^Asked: Where\]$'],
		[]))
	CHECKS.append(('claude-directory-setting', {
		#Settings' Claude page: a request is sent from the startup solution's folder, the page's "The folder below" is
		#chosen with Sub typed (a folder of the solution's, as it isn't a full path) and kept by OK, and the next request
		#is started in Sub as a new conversation, which the conversation says: Claude Code keeps a conversation with the
		#folder it was started in.  The setting is written with the settings.
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'claude'),
		'SETTINGS': MakeSettingsFile(), 'CLAUDE_EDITS': 'directory:Folder;folder:Sub', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:View/Claude,edit:claudeclick:request,edit:claudetype:One,edit:tap:Enter,claudedone,'
		         'clickmenu:File/Settings...,answered:1,printsettings,edit:claudeclick:request,edit:claudetype:Two,edit:tap:Enter,claudedone,edit:printclaude'},
		[r'^Dialog \[Settings\] answered OK$', r'<Claude Directory="Folder" Folder="Sub"/>', r'^Claude conversation: \[> One$',
		 r'^Started in RenameFile \(new\), also given: HCP65-IDE$', r"^Claude's folder changed: a new conversation\.$", r'^> Two$',
		 r'^Started in Sub \(new\), also given: HCP65-IDE$', r'^Asked: Two\]$'],
		[]))
	CHECKS.append(('claude-directory-missing', {
		#A folder of the settings' that isn't there: Claude isn't asked, and the status says where the folder is set.
		'SOLUTION': RENAME_FILE, 'OPEN': 'Engine.h', 'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Claude', 'claude'),
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Claude Directory="Folder" Folder="Nowhere"/>\n</Settings>\n'),
		'DEBUG': 'clickmenu:View/Claude,edit:claudeclick:request,edit:claudetype:Where,edit:tap:Enter,claudedone,edit:printclaude'},
		[r"^Claude status: \[Claude wasn't asked: its folder \[.*RenameFile/Nowhere\] isn't there\.  It is set in File, Settings, Claude\.\]$",
		 r'^Claude request: \[Where\]$', r'^Claude conversation: \[\]$'],
		[]))
