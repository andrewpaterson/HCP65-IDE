#The IDE checks of building and running: builds, run configurations, Problems, the system headers, settings, startup.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, os, re, shutil, tempfile
from IDEChecks import *


#The run configurations' tools: Linux's, and on Windows what does the same there (cmd.exe for sh and pwd, ping.exe's
#waits for sleep, a .cmd file for a shell script).
if os.name == 'nt':
	RUN_SHELL = os.path.join(os.environ['SystemRoot'], 'System32', 'cmd.exe')
	RUN_SHELL_ARGUMENTS = '/c cd'
	RUN_FOLDER = os.environ['SystemRoot']
	RUN_WAIT = os.path.join(os.environ['SystemRoot'], 'System32', 'ping.exe')
	RUN_WAIT_LONG = '-n 31 127.0.0.1'		#About 30 seconds.
	RUN_WAIT_SHORT = '-n 2 127.0.0.1'		#About a second.
	RUN_MISSING = 'C:\\no\\such\\tool.exe'
	RUN_SCRIPT, RUN_SCRIPT_TEXT = 'tool.cmd', '@echo tool ran\r\n'
else:
	RUN_SHELL = '/bin/sh'
	RUN_SHELL_ARGUMENTS = '-c pwd'
	RUN_FOLDER = '/tmp'
	RUN_WAIT = '/bin/sleep'
	RUN_WAIT_LONG = '30'
	RUN_WAIT_SHORT = '1'
	RUN_MISSING = '/no/such/tool'
	RUN_SCRIPT, RUN_SCRIPT_TEXT = 'tool.sh', '#!/bin/sh\necho tool ran\n'
#What Start says it runs, and the folder the shell prints.
RUNNING_SHELL = r'(?i)^Running: ' + re.escape(RUN_SHELL + ' ' + RUN_SHELL_ARGUMENTS) + '$'
RUN_FOLDER_LINE = r'(?i)^' + re.escape(RUN_FOLDER) + '$'


#The Inspection Results tab's rows for Input/Analysis: an UnusedStaticFunction finding of Analysed.cpp, at a line, of a
#function; and a DuplicatedCode finding of Copied.cpp, at a line, a function's body the same as another's at a line.
COPIED_ROW = r'^      %d  %s\'s body is the same as %s \(Copied\.cpp:%d\)\.  Keep one and call it from the others\.$'
UNUSED_ROW = r'%d  %s\(\) is static and nothing in its file calls it, so nothing can\.  Delete it \(Safe Delete\)\.$'
#A finding as the Build tab would list it, which it doesn't: it has the run's progress and summary only.
BUILD_FINDING = r': (warning|note): \[[A-Z]'


#Parameters whose prefixes don't follow their types, declared and defined (ParameterPrefix's Rename fix), the
#comments above them and in the body naming them, and one outside naming the same name that is left.
ANALYSIS_PREFIXES = '''

//pValue is where the values are; iCount how many.
int Total(int* pValue, unsigned int iCount);

//The sum of the iCount values at pValue.
int Total(int* pValue, unsigned int iCount)
{
	int				iTotal;  //pValue's sum.
	unsigned int	i;

	iTotal = 0;
	for (i = 0; i < iCount; i++)
	{
		iTotal += pValue[i];
	}
#if 0
	iTotal = pValue[iCount - 1];
#endif
	return iTotal;
}

//iCount here is another's.
int Sum(void) { int aiValues[2] = {1, 2}; return Total(aiValues, 2); }

//pSide renamed would be a second iSide.
int Pair(int pSide, int iSide) { return pSide + iSide; }
'''


#A field whose prefix doesn't follow its type (MemberPrefix's Rename fix), a comment naming it, and another class's
#field of the same name, named in a comment and a string, which are left.
ANALYSIS_MEMBERS = '''

//CCounter keeps how many: miTotal is unsigned.
class CCounter
{
public:
	unsigned int	miTotal;  //miTotal counts up.
	void	Add(void) { miTotal++; }
};

//CTally's miTotal is its own, and so is this "miTotal".
class CTally
{
public:
	int			miTotal;
	const char*	Name(void) { return "miTotal"; }
};
'''


ANALYSIS_FIXES = '''

enum EShade
{
	SH_Red,
	SH_Green,
	SH_Blue,
};


int Scale(int iValue, int iSpare, int iFactor, int iOther);


int Scale(int iValue, int iUnused, int iFactor, int iLeft)
{
	return iValue * iFactor;
}


static int Count(int iShade)
{
	return iShade + 1;
}


int Run(void)
{
	Count(SH_Red);
	return Scale(1, 2, 3, 4);
}
'''


def MakeAnalysisChangedCopy():
	#MakeAnalysisCopy's in a git repository, everything committed and then a line added at Copied.cpp's end.
	asCopy = MakeAnalysisCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	for aszCommand in (['init', '-q'], ['add', '-A'], ['-c', 'user.name=Checks', '-c', 'user.email=checks@localhost', 'commit', '-q', '-m', 'First']):
		subprocess.run(['git'] + aszCommand, cwd=szFolder, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
	open(os.path.join(szFolder, 'Copied.cpp'), 'a', newline='').write('//Changed.\n')
	return asCopy


def MakeAnalysisCopy(szCounts=None, bUnlistedHeader=False, bFixes=False, bPrefixes=False, bMembers=False, bClean=False, bFolder=False, szProfile=None):
	#A copy of Input/Analysis, so the counts a run keeps beside its solution (Analysis.analysis) are its own; szCounts
	#is a last run's, written there first.  With bUnlistedHeader Analysed.cpp #includes, at its end, a header that isn't
	#an item of the project (Unlisted.h, which #includes another, Deeper.h).  With bClean there is nothing to find.  With
	#bFolder the project has a file in a folder, Tools/Nested.cpp, with an unused static function.  szProfile is
	#its .inspections file, an item of the project; with bFolder, Tools has one that turns UnusedStaticFunction on.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Analysis')
	shutil.copytree(os.path.join(HERE, 'Input', 'Analysis'), szFolder)
	if szCounts is not None:
		open(os.path.join(szFolder, 'Analysis.analysis'), 'w').write(szCounts)
	if bClean:
		open(os.path.join(szFolder, 'Analysed.cpp'), 'w', newline='\n').write('int main(void)\n{\n\treturn 0;\n}\n')
		open(os.path.join(szFolder, 'Copied.cpp'), 'w', newline='\n').write('//Nothing.\n')
	if bFolder:
		os.mkdir(os.path.join(szFolder, 'Tools'))
		open(os.path.join(szFolder, 'Tools', 'Nested.cpp'), 'w', newline='\n').write('static int Nested(void)\n{\n\tint\tiValue;\n\n\tiValue = 4;\n\treturn iValue * iValue;\n}\n')
		szProject = open(os.path.join(szFolder, 'Analysis.vcxproj'), newline='').read()
		open(os.path.join(szFolder, 'Analysis.vcxproj'), 'w', newline='').write(szProject.replace('<ClCompile Include="Copied.cpp" />', '<ClCompile Include="Copied.cpp" /><ClCompile Include="Tools\\Nested.cpp" />'))
	if szProfile is not None:
		open(os.path.join(szFolder, '.inspections'), 'w', newline='\n').write(szProfile)
		szProject = open(os.path.join(szFolder, 'Analysis.vcxproj'), newline='').read()
		open(os.path.join(szFolder, 'Analysis.vcxproj'), 'w', newline='').write(szProject.replace('<ClCompile Include="Copied.cpp" />', '<ClCompile Include="Copied.cpp" /><None Include=".inspections" />'))
		if bFolder:
			open(os.path.join(szFolder, 'Tools', '.inspections'), 'w', newline='\n').write('UnusedStaticFunction on\n')
	if bUnlistedHeader:
		open(os.path.join(szFolder, 'Unlisted.h'), 'w', newline='\n').write('#ifndef UNLISTED_H\n#define UNLISTED_H\n#include "Deeper.h"\n#endif\n')
		open(os.path.join(szFolder, 'Deeper.h'), 'w', newline='\n').write('#ifndef DEEPER_H\n#define DEEPER_H\n#endif\n')
		open(os.path.join(szFolder, 'Analysed.cpp'), 'a', newline='\n').write('#include "Unlisted.h"\n')
	if bPrefixes:
		open(os.path.join(szFolder, 'Analysed.cpp'), 'a', newline='\n').write(ANALYSIS_PREFIXES)
	if bMembers:
		open(os.path.join(szFolder, 'Analysed.cpp'), 'a', newline='\n').write(ANALYSIS_MEMBERS)
	if bFixes:
		#Code whose findings have fixes (RefactoringGapsPlan.txt D3): two unused enumerators, two unused parameters of one
		#function and its declaration's other names, and a result no call reads.
		open(os.path.join(szFolder, 'Analysed.cpp'), 'a', newline='\n').write(ANALYSIS_FIXES)
		#And a second configuration, Release|Win32, to choose after the run.
		szProject = open(os.path.join(szFolder, 'Analysis.vcxproj'), encoding='utf-8-sig').read()
		iStart = szProject.index('    <ProjectConfiguration Include')
		iEnd = szProject.index('  </ItemGroup>')
		szProject = szProject[:iEnd] + szProject[iStart:iEnd].replace('Debug', 'Release') + szProject[iEnd:]
		iStart = szProject.index('  <PropertyGroup Condition')
		iEnd = szProject.index('  <Import Project')
		szProject = szProject[:iEnd] + szProject[iStart:iEnd].replace('Debug', 'Release') + szProject[iEnd:]
		open(os.path.join(szFolder, 'Analysis.vcxproj'), 'w', encoding='utf-8-sig', newline='\n').write(szProject)
	return {'SOLUTION': os.path.join(szFolder, 'Analysis.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeSolutionCopy():
	#A copy of the test solutions (CopyWorkspace), opened on Kernel: a scripted run told to keep its settings with
	#SAVE_LAYOUT, and its recent solutions apart, writes only beside the copy.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	return {'SOLUTION': os.path.join(CopyWorkspace(), 'Kernel', 'Kernel.sln'), 'SAVE_LAYOUT': '1', 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeOptionsCopy(bSave=True, bUnbuilt=False):
	#A copy of the solution Edit Build Configurations is checked on (TestVisualStudioLib's Input/Configurations/Before):
	#a program, the startup project, and a library, which share a sheet, built as Debug and Release for the HCP65C816 and
	#for Win32.  The program has an option of its own for the platform (NoFloats, over the sheet's), one for Release
	#alone (PreferSize) and what it is linked into; the sheet says Debug's Debug and WarnStringToPointer.  The run
	#saves to the copy (bSave) as MakeSolutionCopy's does.  With bUnbuilt the program has a configuration no row of the
	#solution names, Fast, as removing a build configuration leaves one.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szConfigurations = os.path.join(ROOT, 'HCP65-IDE', 'Tests', 'TestVisualStudioLib', 'TestVisualStudioLib', 'Input', 'Configurations')
	shutil.copytree(os.path.join(szConfigurations, 'Before'), os.path.join(szRoot, 'Program'))
	if bUnbuilt:
		shutil.copy(os.path.join(szConfigurations, 'Expected', 'Program.vcxproj'), os.path.join(szRoot, 'Program', 'Program.vcxproj'))
	asCopy = {'SOLUTION': os.path.join(szRoot, 'Program', 'Program.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}
	if bSave:
		asCopy['SAVE_LAYOUT'] = '1'
	return asCopy


def MakeCardCopy():
	#MakeSolutionCopy's Program solution with a card file beside the solutions (Workspace/Cards/Test.hcp65card), to make
	#a shared run configuration for in the dialog.
	asCopy = MakeSolutionCopy()
	szWorkspace = os.path.dirname(os.path.dirname(asCopy['SOLUTION']))
	os.makedirs(os.path.join(szWorkspace, 'Cards'))
	open(os.path.join(szWorkspace, 'Cards', 'Test.hcp65card'), 'w').write(
		'<Card Image="..\\Card.img">\n  <Program File="..\\Program\\Output\\$(Platform)\\$(Configuration)\\p.exe" Path="\\run.exe"/>\n</Card>\n')
	asCopy['SOLUTION'] = os.path.join(szWorkspace, 'Program', 'Program.sln')
	return asCopy


def MakeDeepWorkspaceCopy():
	#MakeCardCopy's Program solution opened by a workspace file two folders down from the solutions (Deep/Er), so a
	#private run configuration's paths (relative to the workspace file) and a shared one's (relative to its solution)
	#differ; Program/tool.sh (tool.cmd on Windows), a tool that says it ran; and Kernel/k.rom, a file to load, as Start
	#Without Debugging loads a run configuration's Load first files as debugging does.
	asCopy = MakeCardCopy()
	szProgram = os.path.dirname(asCopy['SOLUTION'])
	szDeep = os.path.join(os.path.dirname(szProgram), 'Deep', 'Er')
	os.makedirs(szDeep)
	os.makedirs(os.path.join(os.path.dirname(szProgram), 'Kernel'), exist_ok=True)
	open(os.path.join(os.path.dirname(szProgram), 'Kernel', 'k.rom'), 'wb').write(b'\xEA' * 16)
	szWorkspace = os.path.join(szDeep, 'Checks.hcp65workspace')
	open(szWorkspace, 'w', newline='').write('<?xml version="1.0" encoding="UTF-8"?>\n<Workspace>\n  <Solution File="%s" Startup="true"/>\n</Workspace>\n' % asCopy['SOLUTION'])
	szTool = os.path.join(szProgram, RUN_SCRIPT)
	open(szTool, 'w', newline='').write(RUN_SCRIPT_TEXT)
	if os.name != 'nt':
		os.chmod(szTool, 0o755)
	asCopy['SOLUTION'] = szWorkspace
	return asCopy


def MakeNoBuildRunCopy():
	#MakeCardCopy's Program solution with a shared run configuration that names no build configuration.
	asCopy = MakeCardCopy()
	szRun = os.path.join(os.path.dirname(asCopy['SOLUTION']), '.run')
	os.makedirs(szRun, exist_ok=True)
	open(os.path.join(szRun, 'Empty.hcp65run'), 'w', newline='').write('<?xml version="1.0" encoding="UTF-8"?>\n<RunConfiguration Name="Empty" Tool="/bin/true"/>\n')
	return asCopy


def MakeToolsCopy():
	#A copy of the test solutions opened on Tools, which has two applications (First and Second) and a library (Shared).
	asCopy = MakeSolutionCopy()
	asCopy['SOLUTION'] = os.path.join(os.path.dirname(os.path.dirname(asCopy['SOLUTION'])), 'Tools', 'Tools.sln')
	return asCopy


def MakeProblemsKernel():
	return MakeUsagesKernel(PROBLEMS_KERNEL, {'Problems.h': PROBLEMS_HEADER})


CHECKS = [
	('build-step-from-editor', dict(MakeBrokenKernel(), **{
		#Built, the kernel's errors are stepped through from its editor: Build is the one tool window seen with something
		#to step to.  Its messages name files by their names; the kernel's is found.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:focus:editor,command:Navigate.NextOccurrence,edit:printselection,edit:print,command:Navigate.NextOccurrence,'
		         'edit:printselection,edit:print,command:Navigate.NextOccurrence,printstatus,command:Navigate.PreviousOccurrence,edit:print'}),
		[r'^Selection: \[giMissing\] on line 2, caret line 2$', r'Kernel\.cpp \(focus\) line 2: ',
		 r'^Selection: \[giAlsoMissing\] on line 5, caret line 5$', r'Kernel\.cpp \(focus\) line 5: ',
		 r'^Status line: No build messages after this one\.$', r'Kernel\.cpp \(focus\) line 2: '], [r'not enabled', r'Nothing to step through']),
	('build-step-in-pane', dict(MakeBrokenKernel(), **{
		#In the Build tab, Control+Alt+Down goes to its first message, the tab keeping the keys.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:focus:build,command:Navigate.NextOccurrence,edit:print'}),
		[r'Kernel\.cpp line 2: '], [r'not enabled', r'\(focus\)']),
	('build-message-double-click', dict(MakeBrokenKernel(), **{
		#Built, a double click on a message in the Build tab opens its place, its word selected, and the editor has the
		#keys, as IntelliJ IDEA's Build window does.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:outputdoubleclick:build:giAlsoMissing,edit:printselection,edit:print'}),
		[r'^Selection: \[giAlsoMissing\] on line 5, caret line 5$', r'Kernel\.cpp \(focus\) line 5: '], [r'not enabled']),
	('build-message-enter', dict(MakeBrokenKernel(), **{
		#Enter on a message in the Build tab opens it, and so does Jump to Source (F4).
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:outputcaret:build:giMissing],edit:key:enter,edit:print,edit:outputcaret:build:giAlsoMissing,edit:key:f4,edit:print'}),
		[r'Kernel\.cpp \(focus\) line 2: ', r'Kernel\.cpp \(focus\) line 5: '], [r'not enabled']),
	('build-message-not-a-message', dict(MakeBrokenKernel(), **{
		#A double click on a line that isn't a message (the kernel's unit's, before its messages) opens nothing: the Build
		#tab keeps the keys.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:outputdoubleclick:build:Kernel.cpp (,edit:print'}),
		[r'Kernel\.cpp line 1: '], [r'\(focus\)']),
	('build-message-step-after-open', dict(MakeBrokenKernel(), **{
		#A message opened is the current one: Next Occurrence in the Build tab goes on from it.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:outputdoubleclick:build:giMissing],edit:focus:build,command:Navigate.NextOccurrence,edit:print'}),
		[r'Kernel\.cpp line 5: '], [r'not enabled', r'\(focus\)']),
	('build-message-colours', dict(MakeBrokenKernel(), **{
		#Built, the Build tab's errors' lines are in the theme's failure colour; units' and the rest aren't coloured.  (The
		#units compile in parallel, so only the kernel's two errors, under its unit, are in a known order.)  They are the
		#only errors: the runtime, Libc65, is compiled with its own project's include directories, where it once failed to
		#include BaseLib's allocator from this solution, a third error.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:printoutputcolours:build'}),
		[r'^Output colour: error \[Kernel\.cpp \(2, 22\): .*giMissing\]\]$', r'^Output colour: error \[Kernel\.cpp \(5, 15\): .*giAlsoMissing\]\]$',
		 r'^Output colours: 2$'], [r'Output colour: .*\(\d+/13\)']),
	('build-message-formats', dict(MakeBrokenKernel(), **{
		#The compilers' messages: GCC's ("file:line:column: warning:"), MSVC's ("file(line,column): error C2065:", and
		#"file(line): warning C4100:") and the HCP65 compiler's ("file (line, column): Warning:").  Warnings are in the
		#warning colour, errors in the failure colour; GCC's notes aren't coloured but can be gone to, and its other
		#lines aren't messages.  A double click on one goes to it.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'edit:outputappend:build:Kernel.cpp:5:9: warning: unused value,'
		         'edit:outputappend:build:Kernel.cpp(2;22): error C2065: giMissing: undeclared identifier,'
		         'edit:outputappend:build:Kernel.cpp(5): warning C4100: unreferenced parameter,'
		         'edit:outputappend:build:Kernel.cpp (5; 15): Warning: Only variables are supported,'
		         'edit:outputappend:build:Kernel.cpp:2:1: note: declared here,'
		         'edit:outputappend:build:In file included from Kernel.cpp:3:,'
		         'edit:outputappend:build:Kernel.cpp: In function int F(),'
		         'edit:printoutputcolours:build,edit:outputdoubleclick:build:unused value,edit:print,edit:outputdoubleclick:build:C2065,edit:print,'
		         'edit:outputdoubleclick:build:declared here,edit:printselection'}),
		[r'^Output colour: warning \[Kernel\.cpp:5:9: warning: unused value\]$', r'^Output colour: error \[Kernel\.cpp\(2,22\): error C2065: ',
		 r'^Output colour: warning \[Kernel\.cpp\(5\): warning C4100: ', r'^Output colour: warning \[Kernel\.cpp \(5, 15\): Warning: ',
		 r'^Output colours: 4$', r'Kernel\.cpp \(focus\) line 5: ', r'Kernel\.cpp \(focus\) line 2: ', r'^Selection: \[int\] on line 2, caret line 2$'],
		[r'not enabled']),
	('build-text-menu', dict(MakeBrokenKernel(), **{
		#The right button in the Build tab opens the tab's own menu: Copy, Copy All, Select All, Jump to Source (dim on
		#a line that isn't a message) and Clear All.  Select All then Copy (the right button in the selection, on its
		#last line, which is in view) puts its text on the clipboard, and the tab keeps the keys.  Jump to Source on a
		#message's line opens its place, as F4 does.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:outputmenu:build:giMissing],edit:outputmenuclick:Select All,edit:outputmenu:build:build failed,'
		         'edit:outputmenuclick:Copy,edit:printclipboard,edit:print,edit:tap:Cursor Up,edit:outputmenu:build:giMissing],edit:outputmenuclick:Jump to Source,edit:print'}),
		[r'^Tab window: main$', r'^Menu Output: Copy \[Ctrl\+C\], Copy All, Select All \[Ctrl\+A\], Jump to Source \[F4\], Clear All$', r'^Menu Output: Copy \[Ctrl\+C\], Copy All, Select All \[Ctrl\+A\], Jump to Source \[F4\]\(disabled\), Clear All$',
		 r'^Clipboard:$', r'^Kernel: ', r'^Kernel\.cpp \(2, 22\): .*giMissing', r'Kernel\.cpp line 1: ', r'^Menu Output: Copy \[Ctrl\+C\], Copy All, Select All \[Ctrl\+A\], Jump to Source \[F4\], Clear All$', r'Kernel\.cpp \(focus\) line 2: '], [r'Menu Output: none']),
	('build-text-menu-floated', dict(MakeBrokenKernel(), **{
		#Floated in a tool window of its own, the Build tab has its menu too, and its Copy copies there.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1', 'DOCK': 'float:Build',
		'DEBUG': 'built,edit:outputmenu:build:build failed,edit:outputmenuclick:Select All,edit:outputmenu:build:build failed,'
		         'edit:outputmenuclick:Copy,edit:printclipboard'}),
		[r'^Tab window: floated$', r'^Menu Output: Copy \[Ctrl\+C\], Copy All, Select All \[Ctrl\+A\], Jump to Source \[F4\]\(disabled\), Clear All$', r'^Menu Output: Copy \[Ctrl\+C\], Copy All, Select All \[Ctrl\+A\], Jump to Source \[F4\]\(disabled\), Clear All$', r'^Clipboard:$', r'^Kernel: '], [r'Menu Output: none', r'Tab window: main']),
	('build-menu-copy-clear', dict(MakeBrokenKernel(), **{
		#Copy All in the Build tab's menu copies the whole output with nothing selected, and Clear All empties the
		#tab.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1',
		'DEBUG': 'built,edit:outputmenu:build:build failed,edit:outputmenuclick:Copy All,edit:printclipboard,printbuild,edit:outputmenu:build:build failed,edit:outputmenuclick:Clear All,printbuild'}),
		[r'^Menu Output: Copy \[Ctrl\+C\], Copy All, Select All', r'^Clipboard:$', r'^Kernel: ', r'^Kernel\.cpp \(2, 22\): .*giMissing', r'^Build tab:$', r'^Kernel: ',
		 r'^Menu Output: Copy', r'^Build tab:$'], [r'ERROR', r'Menu Output: none', r'(?s)Build tab:.*Build tab:.*Kernel: ']),
	('problems-current-file', dict(MakeProblemsKernel(), **{
		#The Problems tool window's Current File: what the code model's check of the active editor's file found, errors
		#then warnings, each in its line's order with its place; its header's problem isn't the file's.  The editor
		#underlines each and marks its line beside the scroll bar, errors red and warnings amber.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'checked,edit:problems:file,edit:printproblemmarks'}),
		[r'^Problems tab: Current File$', r'^Kernel\.cpp  2 errors, 1 warning$', r'^  The name has not been declared \[giMissing\]  4:22$',
		 r'^  Expected an expression\. \[;\]  5:25$', r"^  The function overrides a virtual function of a base class but isn't declared override \[Get\]  3:45$",
		 r'^Problem marks: 2 error, 1 warning scroll marks$', r'^Underlined errors: \[giMissing\] \[;\]$', r'^Underlined warnings: \[Get\]$'],
		[r'giMissingInHeader', r'Problems\.h  ']),
	('problems-next-highlighted-error', dict(MakeProblemsKernel(), **{
		#Next and Previous Highlighted Error (F2, Shift+F2, IntelliJ IDEA's) step the caret through the file's errors
		#from where it is, round the ends, the status line saying what each is; the file has errors, so its warning is
		#passed over.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'checked,edit:keys:F2,edit:print,printstatus,command:Navigate.NextHighlightedError,edit:print,command:Navigate.NextHighlightedError,edit:print,'
				 'edit:keys:Shift+F2,edit:print,printstatus,command:Navigate.PreviousHighlightedError,edit:print'}),
		[r'Kernel\.cpp \(focus\) line 4: ', r'^Status line: Error: .*$', r'Kernel\.cpp \(focus\) line 5: ', r'Kernel\.cpp \(focus\) line 4: ',
		 r'Kernel\.cpp \(focus\) line 5: ', r'^Status line: Error: .*$', r'Kernel\.cpp \(focus\) line 4: '], [r'line 3: ', r'Warning: ']),
	('problems-next-highlighted-warning', dict(MakeUsagesKernel('class CBase { public: virtual int Get(void) { return 1; } };\n'
																'class CDerived : public CBase { public: int Get(void) { return 2; } };\n'
																'int main(void) { return 0; }\n'), **{
		#A file with warnings and no errors: Next Highlighted Error goes to its warnings.  One with neither says so.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'checked,command:Navigate.NextHighlightedError,edit:print,printstatus,edit:replace:2|int Get(void) {|int Get(void) override {,'
				 'wait:700,checked,command:Navigate.NextHighlightedError,printstatus'}),
		[r'Kernel\.cpp \(focus\) line 2: ', r"^Status line: Warning: The function overrides a virtual function .*$",
		 r'^Status line: This file has no errors or warnings\.$'], [r'Error: ']),
	('problems-open-step', dict(MakeProblemsKernel(), **{
		#A problem opened goes to its place with the editor having the keys; Next Occurrence goes on from it, from the
		#editor, Problems being the tool window seen with something to step to.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'checked,edit:problems:file,edit:problemsopen:file:2,edit:print,command:Navigate.NextOccurrence,edit:print'}),
		[r'Kernel\.cpp \(focus\) line 5: \[int G\(void\) \{ return 1 \+; \}\]', r'Kernel\.cpp \(focus\) line 3: \[class CDerived'], [r'Nothing to step through']),
	('problems-fixed', dict(MakeProblemsKernel(), **{
		#Fixed in the editor, a problem goes once its edit has been checked, after a pause.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'checked,edit:problems:file,edit:replace:4|giMissing|0,checked,edit:problems:file,edit:printproblemmarks'}),
		[r'^Kernel\.cpp  2 errors, 1 warning$', r'^Kernel\.cpp  1 error, 1 warning$', r'^Underlined errors: \[;\]$'], []),
	('problems-header', dict(MakeProblemsKernel(), **{
		#Another file made active, the tab shows its problems: the header's, checked in the unit that includes it.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'edit:open:Problems.h,checked,edit:problems:file'}),
		[r'^Problems tab: Current File$', r'^Problems\.h  1 error$', r'^  The name has not been declared \[giMissingInHeader\]  1:22$'],
		[r'^Kernel\.cpp  ']),
	('problems-project', dict(MakeProblemsKernel(), **{
		#The Project tab: nothing until something is built; then the last build's errors and warnings by file (the
		#W65C816's, which can be more than the check's), and one opened goes to its place.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'edit:problems:project,command:Build.Build,built,edit:problems:project,edit:problemsopen:project:1,edit:print'}),
		[r'^Problems tab: Project$', r'^Nothing has been built yet$', r'^Problems tab: Project$', r'^Kernel\.cpp  \d+ errors, 1 warning$',
		 r"isn't declared override \[Get\]  3:45$", r'^Problems\.h  1 error$', r'Kernel\.cpp \(focus\) line \d+: '], [r'^Nothing has been built yet$.*\n.*Kernel']),
	('problems-follow-edits', dict(MakeProblemsKernel(), **{
		#The last build's problems move with their file's text as it is edited, and the Project tab shows them where they
		#are once the edits stop (CleanupPlan3 G1, question 10: they stayed on their old lines).
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'command:Build.Build,built,edit:problems:project,edit:focus:editor,edit:caret:1:1,edit:tap:Enter,edit:tap:Enter,placesshown,edit:problems:project'}),
		[r"isn't declared override \[Get\]  3:45$", r'^Problems tab: Project$', r"isn't declared override \[Get\]  5:45$"], []),
	('problems-autoscroll', dict(MakeProblemsKernel(), **{
		#Autoscroll from Source on, the Project tab selects the problem on the caret's line as the caret moves to it
		#(CleanupPlan3 G1: Problems wasn't among the windows told, so its toggle did nothing).
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'command:Build.Build,built,edit:problems:project,resultstool:problems:Autoscroll from Source,edit:focus:editor,edit:caret:3:1,edit:problems:project'}),
		[r'^Problems tab: Project$', r"^Problems selected: .*isn't declared override \[Get\]  3:45$"], []),
	('problems-cleared-on-close', dict(MakeProblemsKernel(), **{
		#Closing the solution clears the Project tab, as it clears the other results windows (CleanupPlan3 G1: Problems
		#was left out of the list that clears them, and kept the closed solution's build).
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp',
		'DEBUG': 'command:Build.Build,built,edit:problems:project,command:File.CloseSolution,edit:problems:project'}),
		[r'^Problems tab: Project$', r'^Kernel\.cpp  \d+ errors', r'^Problems tab: Project$', r'^Nothing has been built yet$'], []),
	('startup-project-default', dict(MakeToolsCopy(), **{
		#A solution with two applications: its first is its startup project, bold in Solution Explorer.
		'DEBUG': 'printstartup'}),
		[r'^Startup project of Tools: \[First\] of 2 applications$', r'^Bold project: First$'], [r'chosen', r'Bold project: Second', r'ERROR']),
	('startup-project-one-application', dict(MakeSolutionCopy(), **{
		#A solution with one application: it is the startup project, bold as Visual Studio shows it; the libraries aren't.
		'DEBUG': 'printstartup'}),
		[r'^Startup project of Kernel: \[Kernel\] of 1 applications$', r'^Bold project: Kernel$'], [r'Bold project: Shared', r'Bold project: Libc65', r'ERROR']),
	('startup-project-set', dict(MakeToolsCopy(), **{
		#Set as Startup Project: kept in the workspace file, and what GCC links of it is what Start runs, in its folder.
		'STARTUP_PROJECT': '0:Second', 'CONFIGURATION': 'Release|GCC-x64', 'DEBUG': 'printstartup,printworkspace'}),
		[r'^Set startup project 0:Second: done$', r'^Startup project of Tools: \[Second\] of 2 applications \(chosen\)$', r'^Bold project: Second$',
		 r'^Start runs: .*Output[/\\]GCC-x64[/\\]Release[/\\]Second(\.exe)? in .*Tools$', r'Tools\.sln" Startup="true" StartupProject="Second"/>'],
		[r'Bold project: First', r'ERROR']),
	('startup-project-msvc', dict(MakeToolsCopy(), **{
		#What MSVC builds of the startup project is what Start runs too, from where Visual Studio puts it, in its folder.
		'STARTUP_PROJECT': '0:Second', 'CONFIGURATION': 'Release|Win32', 'DEBUG': 'printstartup'}),
		[r'^Startup project of Tools: \[Second\] of 2 applications \(chosen\)$', r'^Start runs: .*Tools[/\\]Release[/\\]Second\.exe in .*Tools$'],
		[r'No tool is set', r'ERROR']),
	('startup-project-library', dict(MakeToolsCopy(), **{
		#A library can't be a startup project.
		'STARTUP_PROJECT': '0:Shared', 'DEBUG': 'printstartup'}),
		[r'^Set startup project 0:Shared: refused$', r'^Startup project of Tools: \[First\] of 2 applications$'], [r'chosen', r'ERROR']),
	('startup-project-build', dict(MakeToolsCopy(), **{
		#An HCP65 build builds the startup project and the library, not the other application.
		'STARTUP_PROJECT': '0:Second', 'CONFIGURATION': 'Release|HCP65C816', 'DEBUG': 'command:Build.Build,built,printbuild'}),
		[r'Second: Release\|Win32', r'Shared: Release\|Win32', r'build succeeded'], [r'First: Release\|Win32', r'ERROR']),
	('build-cancel', dict(MakeToolsCopy(), **{
		#Build > Cancel stops an HCP65 build at once (IndexLockPlan.txt question 3): the units compiling finish, no more
		#start, nothing is linked, and the Build tab ends "build cancelled."; Analyse Solution isn't offered while it
		#runs.  The build waits a minute before it compiles (BUILD_DELAY), which Cancel ends, so no unit compiles.
		#(TestBuildLib's TestBuildHCP65Cancel builds again to the same bytes.)
		'STARTUP_PROJECT': '0:Second', 'CONFIGURATION': 'Release|HCP65C816', 'BUILD_DELAY': '60000',
		'DEBUG': 'command:Build.Build,printanalysis,command:Build.Cancel,built,printbuild,printanalysis'}),
		[r'^Analysis: idle, Analyse off, Cancel on$', r'^Release\|HCP65C816 build cancelled\.$', r'^Analysis: idle, Analyse on, Cancel off$'],
		[r'ERROR', r'Command \[Build\.Cancel\] not found', r'Second\.cpp \(', r'build succeeded']),
	('configuration', {
		'CONFIGURATION': 'Debug|HCP65C816', 'DEBUG': 'printconfig'},
		#The toolbar's two boxes, as Visual Studio's: the configurations and the platforms of ModPlay's solution (then those
		#of whatever other solutions the user's ModPlay workspace has), each ending in Edit Build Configurations.  The pair
		#asked for is chosen, and the run configuration that builds it (ModPlay's shared one, HCP65/ModPlay/.run).
		[r'^Configuration: \[Debug\|HCP65C816\] \[ModPlay Debug\] \[Debug\|HCP65C816\]: Debug, Release, .*Edit Build Configurations\.\.\., \| HCP65C816, .*Edit Build Configurations\.\.\.,$'], []),
	('system-directories-newest', {
		#The newest MinGW GCC by its number, not its name, and not a folder that isn't a version.
		'SYSTEM_ROOT': MakeSystemRoot(['9-win32', '13-win32', 'notes']), 'DEBUG': 'printsystem'},
		[r'^System directories: \S*/13-win32/include/c\+\+, \S*/13-win32/include/c\+\+/x86_64-w64-mingw32, \S*/usr/share/mingw-w64/include, \S*/13-win32/include,$'], [r'/9-win32', r'/notes']),
	('system-directories-threads', {
		#Of one version win32 threads, as the MSVC headers these stand in for have, but a newer version over them.
		'SYSTEM_ROOT': MakeSystemRoot(['13-posix', '13-win32']), 'DEBUG': 'printsystem'},
		[r'^System directories: \S*/13-win32/include/c\+\+,'], [r'/13-posix']),
	('system-directories-newer-threads', {
		'SYSTEM_ROOT': MakeSystemRoot(['13-win32', '14-posix']), 'DEBUG': 'printsystem'},
		[r'^System directories: \S*/14-posix/include/c\+\+,'], [r'/13-win32']),
	('system-directories-found', {
		#Nothing is said when they are all there.
		'SYSTEM_ROOT': MakeSystemRoot(['13-win32']), 'DEBUG': 'wait:100'},
		[], [r"MinGW's headers weren't found"]),
	('system-directories-none', {
		#The status line says why code navigation finds nothing.
		'SYSTEM_ROOT': MakeSystemRoot([], False), 'DEBUG': 'printsystem'},
		[r"^Status: MinGW's headers weren't found, so code navigation won't work: ", r'^System directories:$'], []),
	('system-directories-no-library', {
		#The compiler's without the C library's are just as bad.
		'SYSTEM_ROOT': MakeSystemRoot(['13-win32'], False), 'DEBUG': 'printsystem'},
		[r"^Status: MinGW's headers weren't found", r'^System directories: \S*/13-win32/include/c\+\+,'], []),
	('build-configuration-rules', dict(MakeOptionsCopy(bSave=False), **{
		#OK is refused for what the files couldn't have: no name, a name with a | in it, another's name, and linking a
		#build couldn't read (two files named to link).  Put right it is allowed, and a scripted run writes nothing.
		'DIALOG_ANSWER': 'OK',
		'BUILD_EDITS': 'select:2;name:;check;name:a|b;check;name:Debug;check;name:Fine;set:Module=p.drv;check;set:Module=;check',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printconfig,printdiskfile:Program.sln'}),
		[r'^Build dialog: refused \[A build configuration needs a name\.\]$',
		 r"^Build dialog: refused \[A build configuration's name can't have \| or = in it, or start with ~\.\]$",
		 r'^Build dialog: refused \[Another build configuration has this name\.\]$',
		 r'^Build dialog: refused \[HCP65Link names more than one of Executable, Module, Coprocessor and Image\.\]$',
		 r'^Build dialog: OK \[\]$', r'^Dialog \[Build Configurations: Program\] answered OK$',
		 r"^Status: A scripted run doesn't save build configurations\.$",
		 r'^Configuration: \[.*\] \[.*\] \[.*\]: Debug, Release, Edit Build Configurations\.\.\., \| HCP65C816, Win32, Edit Build Configurations\.\.\.,$',
		 r'^\t\tRelease\|HCP65C816 = Release\|HCP65C816'], [r'Fine']),
	('build-configuration-name-characters', dict(MakeOptionsCopy(bSave=False), **{
		#A name with a character a project file can't hold as it is (CleanupPlan3 P2): & < > and " are XML's, and a '
		#ends the string of every Condition naming the configuration.  Each is refused, saying why; a plain name is fine.
		'DIALOG_ANSWER': 'OK',
		'BUILD_EDITS': "select:2;name:Q&A;check;name:A<B;check;name:Say\"so;check;name:It's;check;name:Fine;check",
		'DEBUG': 'command:Build.EditConfigurations,answered:1'}),
		[BUILD_NAME_CHARACTERS_REFUSED, BUILD_NAME_CHARACTERS_REFUSED, BUILD_NAME_CHARACTERS_REFUSED, BUILD_NAME_CHARACTERS_REFUSED, r'^Build dialog: OK \[\]$'], []),
	('build-options-shown', dict(MakeOptionsCopy(), **{
		#Each option with where its value comes from (ConfigurationsPlan question 30): the whole program's are the startup
		#project's, from its own line for the platform or for the one configuration, the sheet's or the default; a
		#library's own code has the sheet's, or else what the program has.  An MSVC configuration has MSVC's settings, in
		#sections, and none of the HCP65 compiler's.
		'DIALOG_ANSWER': 'Cancel', 'BUILD_EDITS': 'select:2;print;project:Library;print;select:3;print',
		'DEBUG': 'command:Build.EditConfigurations,answered:1'}),
		[r'^Build dialog: Release\|HCP65C816, project Program$',
		 r'^Build option: NoFloats \[true\] from \[This project, every HCP65C816\]$',
		 r'^Build option: MathTables \[true\] from \[Default\]$',
		 r'^Build option: PreferSize \[true\] from \[This project, Release only\]$',
		 r'^Build option: WarnStringToPointer \[true\] from \[Shared\.props, 2 projects, every HCP65C816\]$',
		 r'^Build option: WarnNarrowing \[false\] from \[Default\]$',
		 r'^Build option: MultiWordCasts \[false\] from \[Default\]$', r'^Build option: CConversions \[false\] from \[Default\]$',
		 r'^Build option: Executable \[program\.exe\] from \[This project, every HCP65C816\]$',
		 r'^Build note: \[\]$',
		 r'^Build dialog: Release\|HCP65C816, project Library$',
		 r'^Build option: NoFloats \[true\] from \[This project, every HCP65C816\]$',
		 r"^Build option: WarnMissingOverride \[true\] from \[The program's \(Program\)\]$",
		 r'^Build option: WarnStringToPointer \[true\] from \[Shared\.props, 2 projects, every HCP65C816\]$',
		 r'^Build dialog: Release\|Win32, project Library$',
		 r'^Build option: ClCompile\.Optimization \[\] from \[Default\]$',
		 r'^Build section: \[\+  Linker: General\] folded, page \d+ high$', r'^Build note: \[\]$'], [r'ERROR']),
	('build-options-save', dict(MakeOptionsCopy(), **{
		#An option's value is written where it comes from, and its place is what the drop-down is made (questions 33 and
		#34): the program's line for the platform changed; one configuration's own made the platform's; a default made
		#Release's own; the sheet's changed from the library, which is the program's too; and the program's made the
		#library's own; the library's two C switches and its narrowing warning (which no file had) made its own.  Each file has only those lines
		#changed, and the solution none.
		'DIALOG_ANSWER': 'OK',
		'BUILD_EDITS': 'select:2;set:NoFloats=false;place:PreferSize=platform;place:MathTables=configuration;set:MathTables=false;'
		               'project:Library;set:WarnStringToPointer=false;set:WarnMissingOverride=false;set:MultiWordCasts=true;'
		               'set:CConversions=true;set:WarnNarrowing=true;print',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printstatus,printdiskfile:Program.vcxproj,printdiskfile:Library.vcxproj,printdiskfile:Shared.props'}),
		[r'^Build option: PreferSize \[true\] from \[This project, every HCP65C816\]$',
		 r'^Build option: WarnMissingOverride \[false\] from \[This project, every HCP65C816\]$',
		 r'^Build option: WarnStringToPointer \[false\] from \[Shared\.props, 2 projects, every HCP65C816\]$',
		 r'^Build option: WarnNarrowing \[true\] from \[This project, every HCP65C816\]$',
		 r'^Build option: MultiWordCasts \[true\] from \[This project, every HCP65C816\]$',
		 r'^Build option: CConversions \[true\] from \[This project, every HCP65C816\]$',
		 r'^Build note: \[\]$', r'^Status line: Saved the build configurations\.$',
		 r"^  <ItemDefinitionGroup Condition=\"'\$\(Platform\)'=='HCP65C816'\">", r'^      <NoFloats>false</NoFloats>', r'^      <PreferSize>true</PreferSize>',
		 r"^  <ItemDefinitionGroup Condition=\"'\$\(Configuration\)\|\$\(Platform\)'=='Release\|HCP65C816'\">", r'^      <MathTables>false</MathTables>',
		 r"^  <ItemDefinitionGroup Condition=\"'\$\(Platform\)'=='HCP65C816'\">", r'^      <WarnMissingOverride>false</WarnMissingOverride>',
		 r'^      <WarnNarrowing>true</WarnNarrowing>',
		 r'^      <MultiWordCasts>true</MultiWordCasts>', r'^      <CConversions>true</CConversions>',
		 r'^      <WarnStringToPointer>false</WarnStringToPointer>'], [r'ERROR', r'<NoFloats>true<']),
	('build-options-cancel', dict(MakeOptionsCopy(), **{
		#Cancel changes nothing.
		'DIALOG_ANSWER': 'Cancel', 'BUILD_EDITS': 'select:2;set:NoFloats=false;name:Gone;add',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printconfig,printdiskfile:Program.vcxproj,printdiskfile:Program.sln'}),
		[r'^Configuration: \[.*\] \[.*\] \[.*\]: Debug, Release, Edit Build Configurations\.\.\., \| HCP65C816, Win32, Edit Build Configurations\.\.\.,$',
		 r'^      <NoFloats>true</NoFloats>', r'^\t\tRelease\|HCP65C816 = Release\|HCP65C816'], [r'Gone', r'<NoFloats>false<']),
	('build-configuration-add', dict(MakeOptionsCopy(), **{
		#Add copies the configuration selected, on its toolchain: only the solution's rows are new, each project built as
		#it was (question 35).  An option made the new configuration's own gives that one project a configuration of its
		#name, a copy of the one it was built as, and the solution's row then names it: the note says so before OK, and
		#the status line after.  The library, which nothing was changed in, is built as its Release still.  The new one
		#gets a run configuration, so it can be chosen.
		'DIALOG_ANSWER': 'OK', 'BUILD_EDITS': 'select:2;add;name:Fast;print;set:PreferSize=false;print',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printstatus,printconfig,printrunconfigurations,printdiskfile:Program.sln,printdiskfile:Program.vcxproj,printdiskfile:Library.vcxproj'}),
		[r'^Build dialog: Fast\|HCP65C816, project Program$', r'^Build option: PreferSize \[true\] from \[This project, Release only, which Fast is built as\]$', r'^Build note: \[\]$',
		 r'^Build option: PreferSize \[false\] from \[This project, Fast only\]$',
		 r"^Build note: \[OK gives Program a Fast configuration of its own, a copy of its Release, and the solution's Fast\|HCP65C816 builds it as that\.\]$",
		 r'^Status line: Saved the build configurations\.  Program has a Fast configuration of its own now, a copy of its Release, which Fast\|HCP65C816 builds it as\.$',
		 r'^Configuration: \[.*\] \[.*\] \[.*\]: Debug, Fast, Release, Edit Build Configurations\.\.\., \| HCP65C816, Win32, Edit Build Configurations\.\.\.,$',
		 r'^Run configuration: Fast\|HCP65C816 builds Fast\|HCP65C816$',
		 r'^\t\tFast\|HCP65C816 = Fast\|HCP65C816', r'^\t\t\{AAAAAAAA-.*\}\.Fast\|HCP65C816\.ActiveCfg = Release\|Win32',
		 r'^\t\t\{11111111-.*\}\.Fast\|HCP65C816\.ActiveCfg = Fast\|Win32', r'^\t\t\{11111111-.*\}\.Fast\|HCP65C816\.Build\.0 = Fast\|Win32',
		 r'^    <ProjectConfiguration Include="Fast\|Win32">',
		 r"^  <ItemDefinitionGroup Condition=\"'\$\(Configuration\)\|\$\(Platform\)'=='Release\|HCP65C816'\">", r'^      <PreferSize>true</PreferSize>',
		 r"^  <ItemDefinitionGroup Condition=\"'\$\(Configuration\)\|\$\(Platform\)'=='Fast\|HCP65C816'\">", r'^      <PreferSize>false</PreferSize>',
		 r'^    <ProjectConfiguration Include="Release\|Win32">'], [r'ERROR']),
	('build-configuration-swap', dict(MakeOptionsCopy(), **{
		#Swapping two names: each keeps the rows it had (the program is built as its Release by what is now called
		#Debug), and each run configuration follows what it built, not the name another has just been given.
		'DIALOG_ANSWER': 'OK', 'BUILD_EDITS': 'select:0;name:Zed;select:2;name:Debug;select:0;name:Release',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printstatus,printrunconfigurations,printdiskfile:Program.sln,printdiskfile:Program.vcxproj'}),
		[r'^Status line: Saved the build configurations\.$',
		 r'^Run configuration: Debug\|HCP65C816 builds Release\|HCP65C816$',
		 r'^Run configuration: Release\|HCP65C816 builds Debug\|HCP65C816$',
		 r'^\t\t\{11111111-.*\}\.Debug\|HCP65C816\.ActiveCfg = Release\|Win32', r'^\t\t\{11111111-.*\}\.Release\|HCP65C816\.ActiveCfg = Debug\|Win32',
		 r"^  <ItemDefinitionGroup Condition=\"'\$\(Configuration\)\|\$\(Platform\)'=='Release\|HCP65C816'\">"], [r'ERROR', r'Zed']),
	('build-configuration-remove', dict(MakeOptionsCopy(), **{
		#Remove takes the solution's rows away, and the run configuration that was only for it; the project keeps its
		#configuration, which the solution's Release|Win32 still builds.
		'DIALOG_ANSWER': 'OK', 'BUILD_EDITS': 'select:2;remove',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printstatus,printconfig,printrunconfigurations,printdiskfile:Program.sln,printdiskfile:Program.vcxproj'}),
		[r'^Status line: Saved the build configurations\.$',
		 r'^Configuration: \[.*\] \[.*\] \[.*\]: Debug, Release, Edit Build Configurations\.\.\., \| HCP65C816, Win32, Edit Build Configurations\.\.\.,$',
		 r'^Run configuration: Release\|Win32 builds Release\|Win32$',
		 r"^  <ItemDefinitionGroup Condition=\"'\$\(Configuration\)\|\$\(Platform\)'=='Release\|HCP65C816'\">"],
		[r'ERROR', r'Release\|HCP65C816 = ', r'^Run configuration: Release\|HCP65C816']),
	('build-configuration-remove-kept', dict(MakeOptionsCopy(), **{
		#A run configuration with a tool of the user's is kept when what it builds is removed, as the status line says.
		'DIALOG_ANSWER': 'OK', 'RUN_EDITS': 'add;name:Emu;build:Release|HCP65C816;tool:/bin/sh;arguments:-c true', 'BUILD_EDITS': 'select:2;remove',
		'DEBUG': 'command:Run.EditConfigurations,answered:1,command:Build.EditConfigurations,answered:2,printstatus,printrunconfigurations'}),
		[r'^Status line: Saved, but run configuration Emu builds a build configuration you removed: choose another for it in Edit Configurations\.$',
		 r'^Run configuration: Emu builds Release\|HCP65C816$'], [r'ERROR']),
	('build-configuration-clean-up', dict(MakeOptionsCopy(bUnbuilt=True), **{
		#Clean Up saves what the dialog has and then offers the projects' configurations that no open solution builds
		#(the program's Fast, which no row names), none ticked; ticked and removed, the project is as it was before it had it.
		'DIALOG_ANSWER': 'Clean Up|OK', 'BUILD_EDITS': 'select:2;set:NoFloats=false', 'CLEANUP': 'all',
		'DEBUG': 'command:Build.EditConfigurations,answered:2,printstatus,printdiskfile:Program.vcxproj'}),
		[r'^Dialog \[Build Configurations: Program\] answered Clean Up$', r'^Clean up: Program\.vcxproj: Fast$',
		 r'^Dialog \[Clean Up Configurations\] answered OK$', r'^Status line: Removed 1 configuration from its project\.$',
		 r'^      <NoFloats>false</NoFloats>'], [r'ERROR', r'Fast\|']),
	('build-configuration-clean-up-kept', dict(MakeOptionsCopy(bUnbuilt=True), **{
		#None is ticked unless the user ticks it: another solution may build one.
		'DIALOG_ANSWER': 'Clean Up|OK', 'BUILD_EDITS': 'select:2', 'CLEANUP': 'none',
		'DEBUG': 'command:Build.EditConfigurations,answered:2,printstatus,printdiskfile:Program.vcxproj'}),
		[r'^Clean up: Program\.vcxproj: Fast$', r'^Status line: Removed 0 configurations from their projects\.$',
		 r'^    <ProjectConfiguration Include="Fast\|Win32">'], [r'ERROR']),
	('build-options-built', dict(MakeSolutionCopy(), **{
		#What the dialog writes is what the next build builds, with nothing opened again by hand (ConfigurationsPlan C9):
		#the program's image given another name and twice the size, and the build writes that file, that long.
		'DIALOG_ANSWER': 'OK', 'CONFIGURATION': 'Release|HCP65C816',
		'BUILD_EDITS': 'select:0;set:Image=edited.rom;set:Size=0x200;set:Regions=0x0-0x200@0x0;print',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printstatus,command:Build.Build,built,printbuild,printdiskfile:Kernel.vcxproj'}),
		[r'^Build dialog: Release\|HCP65C816, project Kernel$',
		 r'^Build option: Image \[edited\.rom\] from \[This project, every HCP65C816\]$',
		 r'^Status line: Saved the build configurations\.$',
		 r'^Wrote 512 bytes to .*[/\\]Kernel[/\\]Output[/\\]HCP65C816[/\\]Release[/\\]edited\.rom\.$',
		 r'^Release\|HCP65C816 build succeeded\.$',
		 r'^      <Image>edited\.rom</Image>', r'^      <Size>0x200</Size>'], [r'ERROR', r'k\.rom', r'^Wrote 256 bytes']),
	('build-options-gcc', dict(MakeGCCOptionsCopy(), **{
		#A GCC configuration has g++'s options (ConfigurationsPlan C9, stage 1), which add up: the line shown is one
		#place's, the project's own to begin with, and "In all" what every place's comes to.  Choosing another place shows
		#its line and moves nothing; a line typed for the project is written so that it adds, after the sheet's.
		'DIALOG_ANSWER': 'OK',
		'BUILD_EDITS': 'select:0;print;project:Library;print;place:ClCompile.AdditionalOptions=sheet2;print;'
		               'place:ClCompile.AdditionalOptions=platform;set:ClCompile.AdditionalOptions=-Wshadow;print',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printstatus,printdiskfile:Library.vcxproj,printdiskfile:Shared.props'}),
		[r'^Build dialog: Debug\|GCC-x64, project Program$',
		 r'^Build option: Link\.AdditionalDependencies \[m;%\(AdditionalDependencies\)\] from \[This project, every GCC-x64\]$',
		 r'^Build option: Link\.AdditionalDependencies In all: m;pthread;dl$',
		 r'^Build option: Link\.AdditionalOptions In all: -m64$',
		 r'^Build option: ClCompile\.PreprocessorDefinitions In all: LINUX_GNU;_DEBUG$',
		 r'^Build option: IncludePath \[\] from \[This project, every x64 \(GCC-x64 reads it\)\]$',
		 r'^Build option: IncludePath In all: Shared$',
		 r'^Build option: ClCompile\.AdditionalOptions \[\] from \[This project, every GCC-x64\]$',
		 r'^Build option: ClCompile\.AdditionalOptions In all: -m64 -fno-exceptions -g$',
		 r'^Build dialog: Debug\|GCC-x64, project Library$',
		 r'^Build option: ClCompile\.PreprocessorDefinitions \[LIB_DEBUG;%\(PreprocessorDefinitions\)\] from \[This project, Debug only\]$',
		 r'^Build option: ClCompile\.PreprocessorDefinitions In all: LIB_DEBUG;LINUX_GNU;_DEBUG$',
		 r'^Build option: ClCompile\.AdditionalOptions \[-m64 -fno-exceptions %\(AdditionalOptions\)\] from \[Shared\.props, 2 projects, every GCC-x64\]$',
		 r'^Build option: ClCompile\.AdditionalOptions In all: -m64 -fno-exceptions -g$',
		 r'^Build option: ClCompile\.AdditionalOptions \[-Wshadow\] from \[This project, every GCC-x64\]$',
		 r'^Build option: ClCompile\.AdditionalOptions In all: -m64 -fno-exceptions -g -Wshadow$',
		 r'^Status line: Saved the build configurations\.$',
		 r"^  <ItemDefinitionGroup Condition=\"'\$\(Platform\)'=='GCC-x64'\">", r'^      <AdditionalOptions>%\(AdditionalOptions\) -Wshadow</AdditionalOptions>',
		 r'^      <AdditionalOptions>-m64 -fno-exceptions %\(AdditionalOptions\)</AdditionalOptions>'], [r'ERROR', r'NoFloats']),
	('build-options-gcc-built', dict(MakeGCCOptionsCopy(), **{
		#What the dialog writes of g++'s is what the next GCC build compiles with: the program given a define, under
		#which its source says so with an error.
		'DIALOG_ANSWER': 'OK', 'CONFIGURATION': 'Debug|GCC-x64',
		'BUILD_EDITS': 'select:0;set:ClCompile.PreprocessorDefinitions=FAIL_ON_PURPOSE;print',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,command:Build.Build,built,printbuild,printdiskfile:Program.vcxproj'}),
		[r'^Build option: ClCompile\.PreprocessorDefinitions In all: FAIL_ON_PURPOSE;LINUX_GNU;_DEBUG$',
		 r'error: #error The define reached the compiler', r'^Debug\|GCC-x64 build failed',
		 r'^      <PreprocessorDefinitions>FAIL_ON_PURPOSE;%\(PreprocessorDefinitions\)</PreprocessorDefinitions>'], [r'build succeeded']),
	('build-options-msvc', dict(MakeGCCOptionsCopy(), **{
		#An MSVC configuration has the settings of Visual Studio's pages (ConfigurationsPlan C9, stages 2 and 3), in the
		#pages' sections, which start folded, each heading saying how many of its settings something says.  One with
		#values to choose from has one value, from the most particular place that says it: made the project's own for
		#Release it is written there, one nothing said becomes the project's for the platform, and one given no value
		#has its line taken away.  An open section's rows are on the page, which is longer for it.  The project's properties
		#are among them: one of a configuration's own goes in its group, any other in the project's plain one.
		'DIALOG_ANSWER': 'OK',
		'BUILD_EDITS': 'select:3;print;place:ClCompile.Optimization=configuration;set:ClCompile.Optimization=Full;'
		               'set:ClCompile.RuntimeLibrary=MultiThreadedDLL;set:Link.SubSystem=;set:LinkIncremental=false;set:CharacterSet=Unicode;fold:C/C++: Code Generation;print;'
		               'fold:C/C++: Code Generation;print',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printstatus,printdiskfile:Program.vcxproj'}),
		[r'^Build dialog: Release\|x64, project Program$',
		 r'^Build option: ConfigurationType \[Application\] from \[This project, Release only\]$',
		 r'^Build option: IncludePath \[\.\.\\Own;\$\(IncludePath\)\] from \[This project, Release only\]$',
		 r'^Build option: IncludePath In all: \.\.\\Own;Shared$',
		 r'^Build option: ClCompile\.WarningLevel \[Level3\] from \[Shared\.props, 2 projects, every configuration\]$',
		 r'^Build option: ClCompile\.Optimization \[MaxSpeed\] from \[Shared\.props, 2 projects, every configuration but Debug\]$',
		 r'^Build option: ClCompile\.PreprocessorDefinitions \[PROGRAM;%\(PreprocessorDefinitions\)\] from \[This project, Release only\]$',
		 r'^Build option: ClCompile\.PreprocessorDefinitions In all: PROGRAM$',
		 r'^Build option: Link\.SubSystem \[Console\] from \[This project, Release only\]$',
		 r'^Build option: PreBuildEvent\.Command \[\] from \[Default\]$',
		 r'^Build section: \[\+  Linker: System  \(1 set\)\] folded, page \d+ high$',
		 r'^Build section: \[\+  Directories  \(1 set\)\] folded, page \d+ high$',
		 r'^Build section: \[\+  C/C\+\+: Optimization  \(1 set\)\] folded, page \d+ high$',
		 r'^Build section: \[\+  C/C\+\+: Preprocessor  \(1 set\)\] folded, page \d+ high$',
		 r'^Build option: CharacterSet \[Unicode\] from \[This project, Release only\]$',
		 r'^Build option: ClCompile\.Optimization \[Full\] from \[This project, Release only\]$',
		 r'^Build option: ClCompile\.RuntimeLibrary \[MultiThreadedDLL\] from \[This project, every x64\]$',
		 r'^Build option: LinkIncremental \[false\] from \[This project, every x64\]$',
		 r'^Build option: Link\.SubSystem \[\] from \[This project, Release only\]$',
		 r'^Build section: \[\+  Linker: System\] folded, page \d+ high$',
		 r'^Build section: \[-  C/C\+\+: Code Generation  \(1 set\)\] open, page \d+ high$',
		 r'^Build section: \[\+  C/C\+\+: Code Generation  \(1 set\)\] folded, page \d+ high$',
		 r'^Status line: Saved the build configurations\.$',
		 r'^    <CharacterSet>Unicode</CharacterSet>', r"^    <LinkIncremental Condition=\"'\$\(Platform\)'=='x64'\">false</LinkIncremental>",
		 r'^      <PreprocessorDefinitions>PROGRAM;%\(PreprocessorDefinitions\)</PreprocessorDefinitions>', r'^      <Optimization>Full</Optimization>',
		 r'^      <RuntimeLibrary>MultiThreadedDLL</RuntimeLibrary>'], [r'ERROR', r'<SubSystem>', r'NoFloats']),
	('build-configuration-clean-up-nothing', dict(MakeOptionsCopy(), **{
		#With nothing left over there is nothing to offer.
		'DIALOG_ANSWER': 'Clean Up', 'BUILD_EDITS': 'select:2',
		'DEBUG': 'command:Build.EditConfigurations,answered:1,printstatus'}),
		[r'^Status line: Nothing to clean up: every configuration of the open solutions. projects is built by one of them\.$'], [r'ERROR', r'^Clean up:']),
	('configuration-box', {
		#configurationbox opens the toolbar's configuration box, as a click on it does: its list of the configurations,
		#then Edit Build Configurations... (the pictures' building.md).
		'DEBUG': 'printconfig,configurationbox,printconfig'},
		[r'^Configuration: .*Edit Build Configurations\.\.\.,$', r'^Configuration: .*Edit Build Configurations\.\.\., \(open\)$'], []),
	('build-nothing-to-build', {
		#However it came to be, a run configuration whose build configuration isn't there says so when built.
		'DIALOG_ANSWER': 'OK', 'RUN_EDITS': 'add;name:Nothing;build:No|Such',
		'DEBUG': 'command:Run.EditConfigurations,answered:1,command:Build.Build,built,printbuild'},
		[r'^Nothing builds No\|Such, which no open solution has: choose another build configuration in Edit Configurations\.$'], []),
	('run-configuration-tool', {
		#A run configuration made in the dialog is chosen with its build configuration, and Start runs its tool with its
		#arguments and working directory, without the debugger, and says how it exited.
		'DIALOG_ANSWER': 'OK',
		'RUN_EDITS': 'add;name:Echo;build:Release|HCP65C816;tool:%s;directory:%s;arguments:%s' % (RUN_SHELL, RUN_FOLDER, RUN_SHELL_ARGUMENTS),
		'DEBUG': 'command:Run.EditConfigurations,answered:1,printconfig,command:Run.Start,ran,printrun'},
		[r'^Dialog \[Run Configurations\] answered OK$',
		 r'^Configuration: \[Release\|HCP65C816\] \[Echo\] \[Release\|HCP65C816\]: Debug, Release, .*Edit Build Configurations\.\.\., \| HCP65C816, .*Edit Build Configurations\.\.\.,$',
		 r'^Run: not running \[Run\]$', RUNNING_SHELL, RUN_FOLDER_LINE, r'^Exited with code 0\.$'], []),
	('run-menu', {
		#The Run tab's menu: Copy, Copy All and Select All, Clear All, and Start Without Debugging and Stop Running
		#(dim while nothing runs).  Copy All copies what the tool wrote; Clear All empties the tab.
		'DIALOG_ANSWER': 'OK',
		'RUN_EDITS': 'add;name:Echo;build:Release|HCP65C816;tool:%s;directory:%s;arguments:%s' % (RUN_SHELL, RUN_FOLDER, RUN_SHELL_ARGUMENTS),
		'DEBUG': 'command:Run.EditConfigurations,answered:1,command:Run.Start,ran,edit:outputmenu:run:Exited,edit:outputmenuclick:Copy All,edit:printclipboard,'
		         'edit:outputmenu:run:Exited,edit:outputmenuclick:Clear All,printrun'},
		[r'^Menu Output: Copy \[Ctrl\+C\], Copy All, Select All \[Ctrl\+A\], Clear All, Start Without Debugging \[Ctrl\+F5\], Stop Running\(disabled\)$',
		 r'^Clipboard:$', RUNNING_SHELL, RUN_FOLDER_LINE, r'^Exited with code 0\.$', r'^Run: not running \[Run\]$'], [r'ERROR', r'(?s)Run: not running.*Exited with code']),
	('run-configuration-stop', {
		#Start again while it runs stops it, and the button says Stop until then.
		'DIALOG_ANSWER': 'OK', 'RUN_EDITS': 'add;name:Sleep;tool:%s;arguments:%s' % (RUN_WAIT, RUN_WAIT_LONG),
		'DEBUG': 'command:Run.EditConfigurations,answered:1,command:Run.Start,printrun,command:Run.Stop,ran,printrun'},
		[r'^Run: running \[Stop\]$', r'(?i)^Running: ' + re.escape(RUN_WAIT + ' ' + RUN_WAIT_LONG) + '$', r'^Run: not running \[Run\]$', r'^Exited with code '], []),
	('run-configuration-default-tool', {
		#Without a tool a W65C816 one starts the default emulator, with its own folder and arguments.
		'EMULATOR': RUN_SHELL, 'DIALOG_ANSWER': 'OK', 'RUN_EDITS': 'add;name:Default;directory:%s;arguments:%s' % (RUN_FOLDER, RUN_SHELL_ARGUMENTS),
		'DEBUG': 'command:Run.EditConfigurations,answered:1,command:Run.Start,ran,printrun'},
		[RUNNING_SHELL, RUN_FOLDER_LINE, r'^Exited with code 0\.$'], []),
	('run-configuration-nothing-to-start', {
		#Without a tool, and no build configuration to say it is a W65C816 one, it says what to do.
		'DIALOG_ANSWER': 'OK', 'RUN_EDITS': 'add;name:Nothing;build:No|Such',
		'DEBUG': 'command:Run.EditConfigurations,answered:1,command:Run.Start,ran,printrun'},
		[r'^Run: not running \[Run\]$', r'^No tool is set for Nothing: give it one in Edit Configurations\.$'], []),
	('run-configuration-rules', {
		#OK is refused for a name used twice or none; Cancel changes nothing.  Which of ModPlay's is chosen is whatever
		#the user's ModPlay workspace last chose, so either is.
		'DIALOG_ANSWER': 'Cancel',
		'RUN_EDITS': 'add;name:ModPlay Debug;check;name:;check;name:Fine;check;remove;remove;remove;check',
		'DEBUG': 'command:Run.EditConfigurations,answered:1,printconfig'},
		[r'^Run dialog: refused \[Another run configuration has this name\.\]$',
		 r'^Run dialog: refused \[A run configuration needs a name\.\]$',
		 r'^Run dialog: OK \[\]$', r'^Run dialog: OK \[\]$',
		 r'^Configuration: \[(Debug|Release)\|HCP65C816\] \[ModPlay \1\] \[\1\|HCP65C816\]: Debug, Release, .*Edit Build Configurations\.\.\., \| HCP65C816, .*Edit Build Configurations\.\.\.,$'], []),
	('configuration-boxes', dict(MakeCardCopy(), **{
		#The toolbar's boxes choose the configuration and the platform as Visual Studio's do; how the pair runs is the run
		#configuration that builds it.  With Release|Win32's removed in Edit Configurations, choosing Win32 (there is no
		#Debug|Win32: the box changed is kept) chooses Release|Win32 and gives it a default run configuration, named
		#after it; Debug then keeps Debug, so HCP65C816, and its run configuration is chosen.
		'DIALOG_ANSWER': 'OK', 'RUN_EDITS': 'select:2;remove',
		'DEBUG': 'command:Run.EditConfigurations,answered:1,printrunconfigurations,toolbarchoose:platform:Win32,printconfig,'
		         'printrunconfigurations,toolbarchoose:configuration:Debug,printconfig'}),
		[r'^Run configuration: Release\|HCP65C816 builds Release\|HCP65C816$',
		 r'^Configuration: \[Release\|Win32\] \[Release\|Win32\] \[Release\|Win32\]: Debug, Release, Edit Build Configurations\.\.\., \| HCP65C816, Win32, ',
		 r'^Run configuration: Release\|Win32 builds Release\|Win32$',
		 r'^Configuration: \[Debug\|HCP65C816\] \[Debug\|HCP65C816\] \[Debug\|HCP65C816\]: '],
		[r'no item', r'(?s)Release\|HCP65C816 builds Release\|HCP65C816\nRun configuration: Release\|Win32.*Configuration: \[Release\|Win32']),
	('run-configuration-shared', dict(MakeCardCopy(), **{
		#The form's debugging rows (ConfigurationsPlan.txt question 29): the file loaded first and its address, which
		#must be a number; the card chosen by name from those found beside the solutions, with its image and its one
		#program shown under it; and Stored in, which makes it a file of its own beside the solution, its card written
		#relative to there.  It is the one chosen when OK closes the dialog.
		'DIALOG_ANSWER': 'OK',
		'RUN_EDITS': 'add;name:On Card;build:Release|HCP65C816;load:..\\Kernel\\k.rom;at:zz;check;at:0x8000;card:Test;stored:1;print;check',
		'DEBUG': 'command:Run.EditConfigurations,answered:1,printconfig,printdisklines:.run/On Card.hcp65run'}),
		[r"^Run dialog: refused \[The address the file is loaded at isn't a number\.\]$",
		 r'^Run form: \[On Card\] load \[\.\.\\Kernel\\k\.rom\] at \[0x8000\] card \[Test\] stored in \[Program\] cards: Card Test; on it: 3 lines$',
		 r'^Run dialog: OK \[\]$', r'^Dialog \[Run Configurations\] answered OK$',
		 r'^Configuration: \[Release\|HCP65C816\] \[On Card\] \[Release\|HCP65C816\]: .*Edit Build Configurations\.\.\.,$',
		 r'<RunConfiguration Name="On Card" Configuration="Release\|HCP65C816" Card="\.\.\\Cards\\Test\.hcp65card">$',
		 r'<Load File="\.\.\\Kernel\\k\.rom" Address="0x8000"/>$'], []),
	('run-configuration-stored-elsewhere', dict(MakeDeepWorkspaceCopy(), **{
		#Made private (its paths typed from the workspace file's folder, Deep/Er) and stored beside the solution on OK:
		#its tool and the file it loads are written relative to the solution's folder, once (CleanupPlan3 P4: OK kept the
		#form twice, the second time adding the load as typed again: check keeps it once before OK, as Show's OK did; the
		#tool wasn't rebased), and Start finds the tool
		#from there, as a shared one's paths are its solution's (question 6).  The tool is given the debug channel the
		#file it loads would go in by (CIDERunLoader); it isn't an emulator, so it makes none and just runs.
		'DIALOG_ANSWER': 'OK',
		'RUN_EDITS': 'add;name:Tool;build:Release|HCP65C816;tool:..\\..\\Program\\%s;load:..\\..\\Kernel\\k.rom;at:0x8000;stored:1;check' % RUN_SCRIPT,
		'DEBUG': 'command:Run.EditConfigurations,answered:1,printdisklines:.run/Tool.hcp65run,command:Run.Start,ran,printrun'}),
		[r'<RunConfiguration Name="Tool" .*Tool="' + re.escape(RUN_SCRIPT) + '"', r'<Load File="\.\.\\Kernel\\k\.rom" Address="0x8000"/>$',
		 r'^Running: \S*[/\\]Program[/\\]' + re.escape(RUN_SCRIPT) + r' --debug-shm \S+ --debug-wait$', r'^tool ran$'], [r'Tool="\.\.', r'File="\.\.\\\.\.', r'^Running: \S*[/\\]Deep[/\\]']),
	('run-configuration-address-kept', dict(MakeCardCopy(), **{
		#An address that isn't a number keeps its row selected, saying why, rather than becoming 0 when another row is
		#chosen (CleanupPlan3 P4); put right, the other row is chosen.
		'DIALOG_ANSWER': 'Cancel',
		#Adding another is refused the same way.  (Rows 0 and 1 are the copy's private ones, which load nothing.)
		'RUN_EDITS': 'select:0;load:k.rom;at:$C000;select:1;print;check;add;print;at:0xC000;select:1;print',
		'DEBUG': 'command:Run.EditConfigurations,answered:1'}),
		[r'^Run form: \[[^]]*\] load \[k\.rom\] at \[\$C000\]', r"^Run dialog: refused \[The address the file is loaded at isn't a number\.\]$",
		 r'^Run form: \[[^]]*\] load \[k\.rom\] at \[\$C000\]', r'^Run form: \[[^]]*\] load \[\] at \[\]'], []),
	('run-configuration-no-build', dict(MakeNoBuildRunCopy(), **{
		#A shared one with no build configuration (Program's .run/Empty.hcp65run, row 0) shown after one that has one
		#keeps none, rather than taking the row before's (CleanupPlan3 P4's 2, likely: the old dialog kept none too).
		'DIALOG_ANSWER': 'OK',
		'RUN_EDITS': 'add;name:A;build:Release|HCP65C816;select:0;print',
		'DEBUG': 'command:Run.EditConfigurations,answered:1,printdisklines:.run/Empty.hcp65run'}),
		[r'^Run form: \[Empty\]', r'<RunConfiguration Name="Empty"'], [r'Name="Empty" Configuration="Release']),
	('run-configuration-ran', {
		#ran waits until the run configuration's tool has exited, whatever it takes: here a second (CleanupPlan2 K3: the
		#checks waited half a second, and would have printed it still running).
		'DIALOG_ANSWER': 'OK', 'RUN_EDITS': 'add;name:Second;tool:%s;arguments:%s' % (RUN_WAIT, RUN_WAIT_SHORT),
		'DEBUG': 'command:Run.EditConfigurations,answered:1,command:Run.Start,ran,printrun'},
		[r'^Run: not running \[Run\]$', r'(?i)^Running: ' + re.escape(RUN_WAIT + ' ' + RUN_WAIT_SHORT) + '$', r'^Exited with code 0\.$'], [r'^Run: running']),
	('run-configuration-no-tool', {
		#A tool that isn't there says so when it starts.
		'DIALOG_ANSWER': 'OK', 'RUN_EDITS': 'add;name:Missing;tool:%s' % RUN_MISSING,
		'DEBUG': 'command:Run.EditConfigurations,answered:1,command:Run.Start,ran,printrun'},
		[r'^Run: not running \[Run\]$', r'^Running: ' + re.escape(RUN_MISSING) + '$'], []),
	('settings-templates', dict(MakeDefinitionsCopy(), **{
		#Settings' File and Code Templates: the Workspace scheme (a solution is open) and its Files templates, C++ Class
		#first with its child under it; the Code tab's; a template changed (marked) with an error shown under it, then reset; an added one
		#renamed and removed; a built-in one can't be removed.  Cancel keeps nothing.
		'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Cancel',
		'TEMPLATE_EDITS': 'show;tab:Code;show;select:New Function Body;text:#if ($BODY)\nx\n;show;reset;show;add;name:Mine;show;remove;show;select:Getter Body;remove;show',
		'DEBUG': 'clickmenu:File/Settings...,answered:1'}),
		[r'^Templates row: C\+\+ Class$', r'^Templates row:   C\+\+ Class Source$', r'^Templates row: C\+\+ Header$', r'^Templates row: C\+\+ Source$',
		 r'^Templates selected: C\+\+ Class, error \[\], status \[\]$',
		 r'^Templates row: Definition Banner$', r'^Templates row: New Function Body \[changed\]$',
		 r'^Templates selected: New Function Body, error \[Line 1, column 1: #if has no #end\], status \[\]$',
		 r'^Templates selected: New Function Body, error \[\], status \[\]$', r'^Templates row: Mine \[changed\]$', r'^Templates selected: Mine, error \[\], status \[\]$',
		 r'^Templates selected: Getter Body, error \[\], status \[A built-in template can.t be removed: Reset gives it back as it was\.\]$',
		 r'^Dialog \[Settings\] answered Cancel$'],
		[r'^Templates: kept']),
	('settings-templates-colours', dict(MakeDefinitionsCopy(), **{
		#The template's text is coloured as TemplateLib reads it: its directives' words, references (one in a directive's
		#brackets too) and comments; C++'s #ifndef and #include "x.h" are text (CleanupPlan3 W5: the page matched
		#directives by their first letters).
		'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'Cancel',
		'TEMPLATE_EDITS': 'tab:Code;select:New Function Body;text:#ifndef X\n#if ($BODY)\nx ${NAME.toUpperCase()}\n#else\n## note\n#end\n#include "x.h"\n;colours',
		'DEBUG': 'clickmenu:File/Settings...,answered:1'}),
		[r'^Templates colour: \[#if\] directive$', r'^Templates colour: \[\$BODY\] reference$', r'^Templates colour: \[\$\{NAME\.toUpperCase\(\)\}\] reference$',
		 r'^Templates colour: \[#else\] directive$', r'^Templates colour: \[## note\] comment$', r'^Templates colour: \[#end\] directive$'],
		[r'^Templates colour: \[#ifndef', r'^Templates colour: \[#include']),
	('settings-templates-keep', dict(MakeDefinitionsCopy(), **{
		#OK keeps the Workspace scheme's change: its fileTemplates beside the solution have it, and Generate Definition
		#writes it.
		'WAIT_INDEX': '1', 'DIALOG_ANSWER': 'OK', 'OPEN': 'Tank.h', 'CARET': '14:8',
		'TEMPLATE_EDITS': 'tab:Code;select:New Function Body;text:\t//Kept.\n',
		'DEBUG': 'clickmenu:File/Settings...,answered:1,edit:renamesearch:---s,edit:generatedefinition,printdisklines:Tank.cpp,printdisklines:fileTemplates/Templates.xml'}),
		[r'^Dialog \[Settings\] answered OK$', r'^Templates: kept$', r'^Status: Defined CTank::Fill in Tank\.cpp\.$', r'^29\|\{$', r'^30\|\t//Kept\.$', r'^31\|\}$',
		 r'^\d+\|\s*<Template Tab="Code" Name="New Function Body"/>$'],
		[]),
	('settings-list', {
		#Every command, grouped and filtered; the keys are as they were and nothing is kept.
		'DIALOG_ANSWER': 'Cancel', 'KEYMAP_EDITS': 'select:Edit.Copy;show;filter:delete;show',
		'DEBUG': 'clickmenu:File/Settings...,answered:1,printkeys,printkeymap'},
		[r'^Keymap row: File\.OpenSolution \[\]$', r'^Keymap row: File\.Exit \[\]$', r'^Keymap row: Edit\.Copy \[Ctrl\+C, Ctrl\+Insert\]$',
		 r'^Keymap row: Git\.CompareWithHead \[\]$', r'^Keymap row: Debug\.StepOver \[F10\]$', r'^Keymap row: Window\.CloseDocument \[Ctrl\+F4\]$',
		 r'^Keymap row: Explorer\.RemoveSolution \[\]$', r'^Keymap row: Editor\.Up \[Up\]$', r'^Keymap row: Editor\.ToggleOverwrite \[Insert\]$',
		 r'^Keymap row: Edit\.Cut \[Ctrl\+X, Shift\+Delete\]$', r'^Keymap row: Editor\.DeleteLine \[Ctrl\+Y\]$',
		 r'^Dialog \[Settings\] answered Cancel$', r'^Keys: Edit\.Copy Control\+C bound$', r'^Keys: Edit\.Copy Control\+Insert bound$',
		 r'^Keys: Editor\.Up Cursor Up bound$', r'^Keys: Window\.CloseDocument Control\+F4 bound$', r'^Keymap file:$', r'^\(none\)$'],
		[r'NOT BOUND', r'ERROR']),
	('analyse', dict(MakeAnalysisCopy(), **{
		#Analyse Solution: UnusedStaticFunction's findings in the Inspection Results tab, the one a //noinspection comment
		#names taken out, and in the Build tab the summary and none of the findings.  No run before it, so no last run.
		#Copied.cpp's functions are a program's (the project is an application), so UnusedFunction's, not
		#UnusedLibraryFunction's.  Analysed.cpp's four functions each only return a constant: StubBody's.
		'WAIT_INDEX': '1', 'DEBUG': 'command:Build.Analyse,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild'}),
		[r'^      2  Sum\(int\*, int\) is never called\.  Delete it \(Safe Delete\)\.$', r'^      ' + UNUSED_ROW % (2, 'Unused'), r'^      ' + UNUSED_ROW % (15, 'Dead'),
		 r'^Analysed 2 files: 4 warnings, 6 for review, 1 suppressed\.$',
		 r'^  UnusedStaticFunction \(warning\): 2, 1 suppressed$', r'^  UnusedFunction \(review\): 2$', r'^  UnusedLibraryFunction \(review\): 0$',
		 r'^  StubBody \(review\): 4$'],
		[r'Kept\(\)', r'Used\(\)', r'last run', r'ERROR', BUILD_FINDING]),
	('analyse-scope', dict(MakeAnalysisCopy('UnusedStaticFunction 9\n'), **{
		#Analyse Scope: the current file's findings only, the tab titled with it, and the last run's counts neither
		#shown nor written over.  Rerun keeps the scope though another file is the active one.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Build.AnalyseScope,answered:1,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild,edit:open:Analysed.cpp,'
				 'resultstool:inspections:Rerun,analysed,printshownresults:inspections,printdisklines:Analysis.analysis'}),
		[r'^Dialog \[Analyse Scope\] answered OK$', r'^      2  Sum\(int\*, int\) is never called', r'^  UnusedStaticFunction \(warning\): 0', r'^  UnusedFunction \(review\): 2$', r'^Only the findings in Copied\.cpp are shown and counted\.$',
		 r'Sum\(int\*, int\) is never called', r'^1\|UnusedStaticFunction 9$'],
		[UNUSED_ROW % (2, 'Unused'), r'last run', r'ERROR']),
	('analyse-one-check', dict(MakeAnalysisCopy(), **{
		#Run Check by Name: only that check runs, in the scope chosen (the current file to begin with).
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:UnusedStaticFunction', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Build.RunCheck,answered:1,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild'}),
		[r'^Dialog \[Run Check by Name\] answered OK$', r'^      ' + UNUSED_ROW % (2, 'Unused'), r'^      ' + UNUSED_ROW % (15, 'Dead'), r'^  UnusedStaticFunction \(warning\): 2, 1 suppressed$'],
		[r'StubBody', r'UnusedFunction', r'ERROR']),
	('analyse-one-check-off', dict(MakeAnalysisCopy(szProfile='UnusedStaticFunction off\n'), **{
		#A check asked for by its name runs though .inspections turns it off.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:UnusedStaticFunction', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Build.RunCheck,answered:1,analysed,resultstool:inspections:Expand All,printshownresults:inspections'}),
		[r'^      ' + UNUSED_ROW % (2, 'Unused'), r'^      ' + UNUSED_ROW % (15, 'Dead')],
		[r'ERROR']),
	('analyse-uncommitted', dict(MakeAnalysisChangedCopy(), **{
		#The uncommitted files, the dialog's last scope: Copied.cpp has changed since the commit.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'down,down,down,down,down,down,down,down', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Build.AnalyseScope,answered:1,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild'}),
		[r'^      2  Sum\(int\*, int\) is never called'],
		[UNUSED_ROW % (2, 'Unused'), r'ERROR']),
	('analyse-fix', dict(MakeAnalysisCopy(bFixes=True), **{
		#A finding's own fix (RefactoringGapsPlan.txt D3), each applied from the last run's findings to its symbol where
		#it is now: the declaration's names unified; two parameters of one function taken out one after the other (the
		#function has another key after the first, and the second is then its third parameter); void returned; an
		#enum's two unused enumerators deleted, the second once the index has the first's edit; a function deleted.
		#A fix applied is no longer offered.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:printfixes,'
		         'edit:fixfinding:[Inconsistent,printstatus,fixed,'
		         'edit:fixfinding:Parameter iUnused,printstatus,fixed,edit:printfixes,'
		         'edit:fixfinding:Parameter iLeft,printstatus,fixed,'
		         'edit:fixfinding:[UnusedResult],printstatus,fixed,'
		         'edit:fixfinding:[UnusedEnumerator],printstatus,fixed,printstatus,'
		         'edit:fixfinding:[UnusedStaticFunction] Dead,printstatus,fixed,'
		         'edit:fixfinding:[UnusedStaticFunction] Dead,edit:printfixes,printdisklines:Analysed.cpp'}),
		[r'^Fixes: 12$', r'^  Safe Delete EShade::SH_Green, EShade::SH_Blue$', r'^  Remove parameter 4 of Scale\(int, int, int, int\)$',
		 r'^Fix: Unify Parameter Names of Scale\(int, int, int, int\)$',
		 r'^Fix: Remove parameter 2 of Scale\(int, int, int, int\)$', r"^Status line: Changed Scale's signature: 2 declarations and definitions, 1 call in 1 file\.$",
		 r'^Fixes: 10$', r'^Fix: Remove parameter 3 of Scale\(int, int, int\)$',
		 r'^Fix: Make Count\(int\) return void$', r"^Status line: Changed Count's signature: 1 declaration, 1 call in 1 file\.$",
		 r'^Status line: Deleted EShade::SH_Green: 1 declaration in 1 file\.$', r'^Status line: Deleted EShade::SH_Blue: 1 declaration in 1 file\.$',
		 r'^Status line: Deleted Dead: 1 declaration in 1 file\.$', r'^Fix: no finding with a fix has \[UnusedStaticFunction\] Dead$',
		 r'^Fixes: 6$', r'^\d+\|	SH_Red,$', r'^\d+\|int Scale\(int iValue, int iFactor\);$', r'^\d+\|int Scale\(int iValue, int iFactor\)$',
		 r'^\d+\|static void Count\(int iShade\)$', r'^\d+\|	return Scale\(1, 3\);$'],
		[r'Not fixed', r'SH_Green,$', r'SH_Blue,$', r'^\d+\|static int Dead', r'iSpare', r'iLeft\)$']),
	('analyse-fix-all', dict(MakeAnalysisCopy(bPrefixes=True), **{
		#Fix All of one check (IntelliJ's fix all problems of an inspection): ParameterPrefix's four findings (the
		#declaration's parameters and the definition's are each their own) renamed with Rename, each once the index has
		#the last one's edit, from the last back as a parameter's key is its place; the comments above each and in the
		#body renamed too, and the body's code an #if leaves out; the comment outside the function keeps its name.  Its
		#fixes are then gone.  Pair's pSide isn't renamed iSide, a name its function has: that one is kept and says why.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:printfixes,edit:fixall:ParameterPrefix,fixed,printstatus,'
		         'edit:printnotfixed,edit:printfixes,printdisklines:Analysed.cpp'}),
		[r'^  Rename @.*Analysed\.cpp:34:11:pValue to piValue$', r'^  Rename @.*Analysed\.cpp:34:24:iCount to uiCount$',
		 r"^Status line: Fixed 4 findings of ParameterPrefix; 1 wasn't \(it keeps its fix\)\.$", r'^Not fixed: 1$',
		 r"^  Rename @.*:pSide to iSide: Rename stopped: pSide's function already has iSide \(.*Analysed\.cpp:\d+\)\.$",
		 r'^\d+\|//piValue is where the values are; uiCount how many\.$', r'^\d+\|int Total\(int\* piValue, unsigned int uiCount\);$',
		 r'^\d+\|//The sum of the uiCount values at piValue\.$', r'^\d+\|int Total\(int\* piValue, unsigned int uiCount\)$',
		 r'^\d+\|\tint\t\t\t\tiTotal;  //piValue\'s sum\.$', r'^\d+\|\tfor \(i = 0; i < uiCount; i\+\+\)$', r'^\d+\|\t\tiTotal \+= piValue\[i\];$', r'^\d+\|\tiTotal = piValue\[uiCount - 1\];$',
		 r'^\d+\|//iCount here is another\'s\.$', r'^\d+\|int Pair\(int pSide, int iSide\) \{ return pSide \+ iSide; \}$'],
		[r'^\d+\|.*\bpValue\b', r'^\d+\|(?!//iCount here).*\biCount\b', r'Status line: .*weren\'t']),
	('analyse-fix-all-members', dict(MakeAnalysisCopy(bMembers=True), **{
		#Fix All of MemberPrefix: CCounter's unsigned miTotal renamed muiTotal, its declaration and its use.  A field's
		#fix searches comments and strings only as Rename's settings say (none here), as the whole workspace may name
		#another's field so: CTally's miTotal, its comment and its string are left.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:fixall:MemberPrefix,fixed,printstatus,'
		         'edit:printnotfixed,printdisklines:Analysed.cpp'}),
		[r'^Status line: Fixed 1 findings? of MemberPrefix\.$', r'^Not fixed: 0$',
		 r'^\d+\|//CCounter keeps how many: miTotal is unsigned\.$',
		 r'^\d+\|\tunsigned int\tmuiTotal;  //miTotal counts up\.$', r'^\d+\|\tvoid\tAdd\(void\) \{ muiTotal\+\+; \}$',
		 r'^\d+\|//CTally\'s miTotal is its own, and so is this "miTotal"\.$', r'^\d+\|\tint\t\t\tmiTotal;$',
		 r'^\d+\|\tconst char\*\tName\(void\) \{ return "miTotal"; \}$'],
		[r'^\d+\|.*CTally.*muiTotal', r'^\d+\|.*"muiTotal"', r'^\d+\|\tint\t\t\tmuiTotal;$']),
	('analyse-fix-menu', dict(MakeAnalysisCopy(bFixes=True), **{
		#Apply Fix is on the Inspection Results tab's menu and not on the Build tab's: Safe Delete's dialog for the
		#finding's function, wherever the caret in the editor was.  Once another configuration is chosen the findings are
		#refused (D4).  Alt+Enter, the toolbar and Fix All are inspections-resolved's.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:renamesearch:---s,command:Build.Analyse,analysed,edit:outputmenu:build:Analysed,edit:key:escape,'
		         'resultstool:inspections:Expand All,resultsselect:inspections:36,resultsmenu:inspections,resultsmenuclick:inspections:Apply Fix,answered:1,printstatus,fixed,'
		         'configuration:Release|Win32,edit:fixfinding:Run(),printstatus'}),
		[r'^Menu Output: ', r'^Menu Results: .*, Apply Fix \[Alt\+Enter\], Fix All of This Check, Suppress, Disable Inspection, Set Severity>, Edit Settings$', r'^Status line: Deleted Unused: 1 declaration in 1 file\.$',
		 r'^Fix: Safe Delete Run\(\)$', r'^Not fixed$',
		 r"^Status line: Analyse Solution read Debug\|Win32 and the configuration is now Release\|Win32: run it again for this configuration's findings\.$"],
		[r'^Menu Output: .*Fix', r'^Fixed$', r'Deleted Run']),
	('analyse-last-run', dict(MakeAnalysisCopy('UnusedStaticFunction\t5\n'), **{
		#The last run's counts are read from the file beside the solution, whichever program wrote them.
		'WAIT_INDEX': '1', 'DEBUG': 'command:Build.Analyse,analysed,printbuild'}),
		[r'^  UnusedStaticFunction \(warning\): 2, last run 5, 1 suppressed$'], [r'ERROR', BUILD_FINDING]),
	('analyse-duplicated', dict(MakeAnalysisCopy(), **{
		#DuplicatedCode: Sum and Total in Copied.cpp are one body, their locals renamed.  Once Total's literal is changed
		#and not saved, the edit is indexed and they aren't.
		'WAIT_INDEX': '1', 'OPEN': 'Copied.cpp',
		'DEBUG': 'command:Build.Analyse,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild,edit:replace:24||		iTotal += aiData[j] * 3;,'
		         'command:Build.Analyse,analysed,printshownresults:inspections,printbuild'}),
		[COPIED_ROW % (2, 'Sum', 'Total', 16), COPIED_ROW % (16, 'Total', 'Sum', 2), r'^  DuplicatedCode \(warning\): 2$',
		 r'^  StubBody  4 for review, last run 4$', r'^  DuplicatedCode \(warning\): 0, last run 2$'], [r'ERROR', BUILD_FINDING]),
	('analyse-edited', dict(MakeAnalysisCopy(), **{
		#Run again at once after a //noinspection comment is typed above Dead and not saved: it waits for the edit to be
		#indexed (the index keeps the comment), and the summary has the last run's count beside this one's.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp',
		'DEBUG': 'command:Build.Analyse,analysed,edit:replace:14||//noinspection UnusedStaticFunction,'
		         'command:Build.Analyse,analysed,printbuild,resultstool:inspections:Expand All,printshownresults:inspections'}),
		[r'^Analyse Solution runs when the index is up to date\.$',
		 r'^Analysed 2 files: 3 warnings, 6 for review, 2 suppressed\.$',
		 r'^  UnusedStaticFunction \(warning\): 1, last run 2, 2 suppressed$', r'^      ' + UNUSED_ROW % (2, 'Unused')], [r'Dead\(\) is static', r'ERROR', BUILD_FINDING]),
	('analyse-unlisted-header', dict(MakeAnalysisCopy(bUnlistedHeader=True), **{
		#The include checks read the #includes of a header no project has as an item, so look for them as the project
		#of the unit that included it: with the index's mutex the run already holds (FindIncludesInHeld).  Asking for
		#the mutex again waited on the IDE's own thread for ever (2026-12-08, LogiCim).
		'WAIT_INDEX': '1', 'DEBUG': 'command:Build.Analyse,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild'}),
		[r'^      ' + UNUSED_ROW % (2, 'Unused'), r'^Analysed \d+ files: '], [r'ERROR', BUILD_FINDING]),
	('analyse-running', dict(MakeAnalysisCopy(), **{
		#Analyse Solution runs on its own thread, holding the index (IndexLockPlan.txt part C): while its run waits
		#(ANALYSIS_DELAY) the IDE goes on, Analyse Solution isn't offered again, Build > Cancel is, and a query of the
		#index (Rename's) is answered at once, the run still going.  Its findings are shown once it has ended.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp', 'ANALYSIS_DELAY': '2000',
		'DEBUG': 'command:Build.Analyse,printanalysis,command:Build.Analyse,edit:caret:15:13,edit:renamable,printanalysis,'
		         'analysed,printanalysis,resultstool:inspections:Expand All,printshownresults:inspections,printbuild'}),
		[r'^Analysis: running, Analyse off, Cancel on$', r'^Command \[Build\.Analyse\] not found, not enabled or did nothing\.$',
		 r'^Rename: Dead ', r'^Analysis: idle, Analyse on, Cancel off$', r'^      ' + UNUSED_ROW % (15, 'Dead'),
		 r'^Analysed 2 files: 4 warnings, 6 for review, 1 suppressed\.$'], [r'ERROR', BUILD_FINDING]),
	('analyse-cancel', dict(MakeAnalysisCopy('UnusedStaticFunction\t5\n'), **{
		#Build > Cancel stops a run while it waits (a minute, were it not stopped): the Build tab says so, nothing it found
		#is shown and there is no Inspection Results tab, and the last run's counts are kept for the next (which doesn't
		#wait: the delay is the first run's).
		'WAIT_INDEX': '1', 'ANALYSIS_DELAY': '60000',
		'DEBUG': 'command:Build.Analyse,wait:200,command:Build.Cancel,printanalysis,printbuild,edit:problems:inspections,resultsempty:inspections,command:Build.Analyse,analysed,printbuild'}),
		[r'^Analysis: idle, Analyse on, Cancel off$', r'^Analyse Solution cancelled\.$', r'^Problems tab: none$', r'^Results empty: ',
		 r'^  UnusedStaticFunction \(warning\): 2, last run 5, 1 suppressed$'], [r'ERROR', r'Command \[Build\.Cancel\] not found', BUILD_FINDING]),
	('analyse-edit-waits', dict(MakeAnalysisCopy(), **{
		#An edit wanted in the index at once (Rename) while a run holds it waits for the run to end, in a dialog saying
		#so; the run read the editor's text as it was when it started.  The edit is indexed after: the next run has
		#the //noinspection comment typed above Dead.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp', 'ANALYSIS_DELAY': '1500', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Build.Analyse,edit:replace:14||//noinspection UnusedStaticFunction,edit:caret:15:13,edit:renamable,'
		         'analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild,command:Build.Analyse,analysed,printbuild'}),
		[r'^Dialog \[Analyse Solution\] answered OK$', r'^Rename: Dead ', r'^      ' + UNUSED_ROW % (15, 'Dead'),
		 r'^  UnusedStaticFunction \(warning\): 1, last run 2, 2 suppressed$'], [r'ERROR', BUILD_FINDING]),
	('analyse-edit-cancel', dict(MakeAnalysisCopy(), **{
		#The wait's Cancel cancels the run, and the edit is indexed at once.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp', 'ANALYSIS_DELAY': '60000', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'command:Build.Analyse,edit:replace:14||//noinspection UnusedStaticFunction,edit:caret:15:13,edit:renamable,'
		         'printanalysis,printbuild,command:Build.Analyse,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild'}),
		[r'^Dialog \[Analyse Solution\] answered Cancel$', r'^Rename: Dead ', r'^Analysis: idle, Analyse on, Cancel off$',
		 r'^Analyse Solution cancelled\.$', r'^      ' + UNUSED_ROW % (2, 'Unused'), r'^  UnusedStaticFunction \(warning\): 1, 2 suppressed$'], [r'ERROR', r'last run', BUILD_FINDING]),
	('analyse-extend-selection', dict(MakeAnalysisCopy(), **{
		#Extend Selection wants the edited text's syntax, not the index: it is parsed at once, nothing waiting for the
		#run (no dialog), and the edit is indexed once the run has ended.
		'WAIT_INDEX': '1', 'OPEN': 'Analysed.cpp', 'ANALYSIS_DELAY': '3000', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'command:Build.Analyse,edit:replace:14||//noinspection UnusedStaticFunction,edit:caret:17:3,edit:extend,'
		         'printanalysis,analysed,command:Build.Analyse,analysed,resultstool:inspections:Expand All,printshownresults:inspections,printbuild'}),
		[r'^Analysis: running, Analyse off, Cancel on$', r'^      ' + UNUSED_ROW % (2, 'Unused'), r'^  UnusedStaticFunction \(warning\): 1, last run 2, 2 suppressed$'],
		[r'^Dialog ', r'cancelled', r'ERROR', BUILD_FINDING]),
	('analyse-reindex-cancels', dict(MakeAnalysisCopy(), **{
		#Everything indexed again (a header saved) while a run holds the index cancels the run first: the indexing
		#writes into the index, and the projects the run reads are made again.  The run's minute's wait isn't waited out.
		#Its end is shown at the next tick: the indexing's wait ticks.
		'WAIT_INDEX': '1', 'ANALYSIS_DELAY': '60000',
		'DEBUG': 'command:Build.Analyse,wait:200,edit:reindexall,printanalysis,analysed,printbuild,edit:problems:inspections'}),
		[r'^Analysis: idle, Analyse on, Cancel off$', r'^Analyse Solution cancelled\.$', r'^Problems tab: none$'], [r'ERROR', r'^Analysed ', BUILD_FINDING]),
	('settings-tab', {
		#Tab goes round the dialog from the filter: the list, its buttons, OK and Cancel, its pages and back to the filter.
		'DIALOG_ANSWER': 'Cancel', 'DIALOG_KEYS': 'tab,tab,tab,tab,tab,tab,tab,tab,tab,backtab,backtab', 'DEBUG': 'command:File.Settings,answered:1'},
		[r'^Focus: CListContainer$', r'^Focus: CButton$', r'^Focus: CButton$', r'^Focus: CButton$', r'^Focus: CButton$', r'^Focus: CButton$', r'^Focus: CButton$',
		 r'^Focus: CListContainer$', r'^Focus: CTextField$', r'^Focus: CListContainer$', r'^Focus: CButton$'], [r'ERROR']),
]

if os.name == 'nt':
	#Linux's own: MinGW's headers found in Linux's folders, and a GCC-x64 build, which on Windows doesn't start
	#(ConfigurationsPlan.txt C3-4).
	CHECKS = [sCheck for sCheck in CHECKS if sCheck[0] not in ('system-directories-newest', 'system-directories-threads', 'system-directories-newer-threads',
																'system-directories-none', 'system-directories-no-library', 'build-options-gcc-built')]
