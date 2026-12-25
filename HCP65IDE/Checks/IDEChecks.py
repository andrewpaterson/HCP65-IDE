#!/usr/bin/env python3
#The HCP65 IDE's checks: the IDE is run scripted (HCP65_IDE_* variables, see CIDEApp::Setup and CIDEScript) on the
#ModPlay and Kernal solutions together, and what it prints is checked.  The files it is pointed at (in CommonLibraries)
#must be as committed, and none of them, nor the user's layout, workspace or recent solutions, may change.
#
#  IDEChecks.py [ide executable] [-native] [-outputs <directory>] [-open <file>...] [-jobs N] [check name...]
#
#The checks run on the IDE drawn on the reference screen (HCP65IDERef, see HCP65IDERef.cpp), in memory: no display is
#needed and nothing typed or clicked reaches it.  Then, unless checks are named, the native smoke checks (NATIVE_SMOKE)
#run on the IDE in a real window, on X11 or Windows, so its backend is run too.  -native runs every check on the native
#IDE instead.  The executables default to the Release builds (REFERENCE_EXECUTABLE and NATIVE_EXECUTABLE); one given
#runs every check.  Exits non-zero if a check fails.  Each check's line says how long it took.  -outputs <directory>
#writes what each check printed to <directory>/<check>.txt (<check>.native.txt for a smoke check), to compare runs,
#and <directory>/times.txt: a line a check, its name, its seconds and how many of them were fixed waits (wait:<ms>).
#
#-jobs N runs N checks at once (1 unless given: one after another), each its own IDE (CommonLibraries
#Tests/TestSpeedPlan.txt step 2b and 2c).  The checks are apart already: each has its own copies, recent solutions,
#keys and settings, and none may write the files they share (WATCHED).  Those that build and debug the run's one copy
#of Input/Debugging run one after another in a lane for each processor's folder, and others that make something
#first (PREPARE) in a lane for that function (Lane); the lanes start first, beside the others.  A check starts only
#with FREE_TO_START memory free.  The report is in the checks' order, whatever order they
#end in.  A WATCHED file a check changed is still found, but it may be blamed on a check beside it as well.
#
#The checks are in IDEChecksAreas, a module for each area of the IDE (moving.py, renaming.py, introducing.py,
#refactoring.py, navigation.py, usages.py, editor.py, building.py, inspections.py, debugger.py, git.py, claude_index.py, other.py), and run area by
#area: a new check goes in its area's CHECKS.  This file is the runner, its options, the constants and the fixtures several areas
#use.
#
#With HCP65_IDE_VERIFY_REDRAW set, every partial paint is checked too, and one that differed fails its check.
#With HCP65_IDE_VERIFY_LAYOUT set, the window is laid out every paint, and a component that had moved without the
#layout being invalidated fails its check.
#With HCP65_IDE_VERIFY_PRESENT set, on the reference screen every present is checked: what a window shows after it must
#be what it drew, and one that isn't fails its check.
#
#What the checks open doesn't depend on what the user opened last, and doesn't change it: each run is given recent
#solutions of its own (HCP65_IDE_RECENT, a file made for the checks) that say what was open.  By default that is the
#user's ModPlay workspace (HCP65/ModPlay/HCP65ModPlay.hcp65workspace: ModPlay, the startup solution, and the kernal it
#runs on), as it is now.  -open <file> opens something else: a workspace, a solution, or several solutions (-open for
#each: they are opened together, the first the startup one, as a workspace made for the checks); -open user opens
#whatever the user had open last, as the IDE itself would.  The user's own recent solutions, and the workspace's file
#and layout, are put back as they were when the checks end if anything changed them.
import atexit, hashlib, os, re, shutil, subprocess, sys, tempfile, threading, time, traceback

HERE = os.path.dirname(os.path.abspath(__file__))
IDE_DIR = os.path.join(HERE, '..', 'HCP65IDE')
#Rename's searches are checked on a project of their own (Input/RenameSearch), whose counts don't move as other code does.
RENAME_SEARCH = os.path.join(HERE, 'Input', 'RenameSearch', 'RenameSearch.vcxproj')
#Rename File is checked on a solution of its own (Input/RenameFile): Engine.h, the #includes that find it and some that don't.
RENAME_FILE = os.path.join(HERE, 'Input', 'RenameFile', 'RenameFile.sln')
#The navigation commands are checked on a project of their own (Input/Navigation): CShape, with virtual Draw and Area,
#the CCircle and CSquare derived from it, CRoundedSquare from CSquare, and a Main.cpp that uses them.  Nothing is
#changed in it.
NAVIGATION = os.path.join(HERE, 'Input', 'Navigation', 'Navigation.vcxproj')
QUICK_INFO = os.path.join(HERE, 'Input', 'QuickInfo', 'QuickInfo.vcxproj')
#CVehicle and CTruck with members of every access, a namespace, an enum, a typedef and a template that holds, and a
#header in a folder (Input/Completion): what code completion lists.
COMPLETION = os.path.join(HERE, 'Input', 'Completion', 'Completion.vcxproj')
#CGauge with comments of every kind over and beside what it declares, and two pages that name it (Input/Documentation).
DOCUMENTATION = os.path.join(HERE, 'Input', 'Documentation', 'Documentation.vcxproj')
BASES = os.path.join(HERE, 'Input', 'Bases', 'Bases.vcxproj')
#A unit including <windows.h> (Input/WindowsHeaders), with Win32 and x64 configurations.
WINDOWS_HEADERS = os.path.join(HERE, 'Input', 'WindowsHeaders', 'WindowsHeaders.vcxproj')
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
BASELIB = os.path.join(ROOT, 'CommonLibraries', 'Libraries', 'BaseLib')
KERNAL = os.path.join(ROOT, 'HCP65', 'Kernal')
MODPLAY = os.path.join(ROOT, 'HCP65', 'ModPlay')
USER_RECENT = os.path.expanduser('~/.config/HCP65IDE/RecentSolutions.xml')
if os.name == 'nt':
	#The Visual Studio builds: Release|x64 and Reference|x64 (HCP65IDERef.cpp in place of the WinMain).
	REFERENCE_EXECUTABLE = os.path.join(HERE, '..', 'x64', 'Reference', 'HCP65IDERef.exe')
	NATIVE_EXECUTABLE = os.path.join(HERE, '..', 'x64', 'Release', 'HCP65IDE.exe')
else:
	REFERENCE_EXECUTABLE = os.path.join(ROOT, 'build', 'HCP65IDERelease', 'HCP65IDERef')
	NATIVE_EXECUTABLE = os.path.join(ROOT, 'build', 'HCP65IDERelease', 'HCP65IDE')
#The checks also run on the native IDE, in a real window, by default: as few as show its backend works.
NATIVE_SMOKE = ['explorer']

#Files the checks edit in the IDE (never saving them) and the user's files a scripted run mustn't write.
WATCHED = [os.path.join(BASELIB, f) for f in ['CalculatorParser.cpp', 'CalculatorParser.h', 'CalculatorSymbols.cpp', 'CalcParentheses.h', 'CalcExpression.h']] + \
          [os.path.join(KERNAL, 'HCP65Kernal.layout.user'), os.path.join(KERNAL, 'HCP65Kernal.hcp65workspace'),
           os.path.join(MODPLAY, 'HCP65ModPlay.layout.user'), os.path.join(MODPLAY, 'HCP65ModPlay.hcp65workspace'),
           USER_RECENT, os.path.expanduser('~/.config/HCP65IDE/Keymap.xml')]
#The user's files that are put back as they were when the checks end, if anything changed them.
RESTORED = [USER_RECENT] + [f for f in WATCHED if f.endswith('.layout.user') or f.endswith('.hcp65workspace')]
#The recent solutions each run is given, unless its check has its own: made by OpenForChecks, None for the user's.
CHECKS_RECENT = None
BREAKPOINTS = os.path.join(KERNAL, 'HCP65Kernal.hcp65user')
#Where what each check printed is written (-outputs), None for nowhere.
OUTPUTS = None
#How long a check's IDE may run, in seconds: one still running then is stopped and the check fails (CleanupPlan2 K1).
RUN_LIMIT = 300
#With -jobs, a check starts only with this much memory free (an IDE with ModPlay indexed is about 2.3 GB).
FREE_TO_START = 3 << 30
#times.txt's lines, written by checks running side by side.
OUTPUTS_LOCK = threading.Lock()


def MakeRecentSolutions(aszFiles):
	#A recent solutions file, made for the checks, that says aszFiles was open last: a workspace or a solution, or
	#several solutions as a workspace made for the checks (the first the startup one).
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	aszFiles = [os.path.abspath(szFile) for szFile in aszFiles]
	for szFile in aszFiles:
		if not os.path.isfile(szFile):
			sys.exit('IDEChecks: %s: no such file to open.' % szFile)
	szOpen = aszFiles[0]
	if len(aszFiles) > 1:
		szOpen = os.path.join(szRoot, 'Checks.hcp65workspace')
		szText = '<?xml version="1.0" encoding="UTF-8"?>\n<Workspace>\n'
		for i, szFile in enumerate(aszFiles):
			szText += '  <Solution File="%s"%s/>\n' % (szFile, ' Startup="true"' if i == 0 else '')
		open(szOpen, 'w', newline='').write(szText + '</Workspace>\n')
	szRecent = os.path.join(szRoot, 'RecentSolutions.xml')
	szText = '<?xml version="1.0" encoding="UTF-8"?>\n<RecentFiles Open="%s">\n  <File Path="%s"/>\n</RecentFiles>\n' % (szOpen, szOpen)
	open(szRecent, 'w', newline='').write(szText)
	return szRecent


def OpenForChecks(aszFiles):
	#What every check that hasn't its own opens: aszFiles (see MakeRecentSolutions), or with ['user'] whatever the user
	#had open last.
	global CHECKS_RECENT
	CHECKS_RECENT = None if (aszFiles == ['user']) else MakeRecentSolutions(aszFiles)


def OpenedForCheck(aszFiles):
	#For one check: recent solutions of its own that say aszFiles was open last, as OpenForChecks makes for them all.
	szRecent = MakeRecentSolutions(aszFiles)
	return {'RECENT': szRecent}


#The checks that wait for BaseLib's index and look at its Calc files open a small solution of just those files
#(Checks/Input/Calculator: a project named BaseLib with the real files by relative path), not ModPlay: indexing
#all of BaseLib was 90% of each one's time (CommonLibraries Tests/TestSpeedPlan.txt step 2).  Those about indexing at
#ModPlay's scale (rename-while-reindexing, recolour-off-ui-thread, usages-typing, usages-step-behind-build), and those
#whose results are ModPlay's (gotosource-popup-scrolls, find-jump-to-source, find-preview, find-row-parts,
#find-in-solution), still open what the run opens.
CALCULATOR = os.path.join(HERE, 'Input', 'Calculator', 'Calculator.sln')
CALCULATOR_RECENT = MakeRecentSolutions([CALCULATOR])


def CountParserPlaces(szName):
	#How many times CalculatorParser.cpp has szName, in any case: counted, so a member added to the class doesn't fail
	#the checks that say it.
	with open(os.path.join(BASELIB, 'CalculatorParser.cpp'), encoding='latin-1') as cFile:
		return cFile.read().lower().count(szName.lower())


#The class's name, which the header has once more, and all but the #include are the class's; and its field, declared in
#the header.
PARSER_PLACES = CountParserPlaces('CalculatorParser')
PARSER_CALCULATORS = CountParserPlaces('mpcCalculator')


def FindClassLine(szFileName, szClass):
	#The line, from 1, of a class' definition in a BaseLib header, which moves as the header is edited.
	with open(os.path.join(BASELIB, szFileName), encoding='latin-1') as cFile:
		return next(i for i, szLine in enumerate(cFile, 1) if szLine.split()[:2] == ['class', szClass])


def RestoreUserFiles(asContents):
	#The user's recent solutions, workspaces and layouts as they were when the checks started (asContents: each file's
	#bytes, None if it wasn't there), put back if they aren't.
	for szFile, sContents in asContents.items():
		sNow = open(szFile, 'rb').read() if os.path.exists(szFile) else None
		if sNow != sContents:
			if sContents is None:
				os.remove(szFile)
			else:
				open(szFile, 'wb').write(sContents)
			print('Put back %s' % szFile)


def MakeSystemRoot(aszVersions, bLibrary=True):
	#A folder laid out as a machine with these MinGW GCC folders (and their C library's headers) is, for HCP65_IDE_SYSTEM_ROOT.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	for szVersion in aszVersions:
		os.makedirs(os.path.join(szRoot, 'usr/lib/gcc/x86_64-w64-mingw32', szVersion, 'include/c++/x86_64-w64-mingw32'))
	if bLibrary:
		os.makedirs(os.path.join(szRoot, 'usr/share/mingw-w64/include'))
	return szRoot


def CopyWorkspace():
	#A copy of TestBuildLib's test solutions (Input/Workspace), which goes when the checks end; its folder.  It is in
	#the test's Output folder, as deep as the solutions are, so their paths to Libc65, which their HCP65 configurations
	#build, hold.
	szTest = os.path.join(ROOT, 'HCP65-IDE', 'Tests', 'TestBuildLib', 'TestBuildLib')
	os.makedirs(os.path.join(szTest, 'Output'), exist_ok=True)
	szWorkspace = tempfile.mkdtemp(prefix='IDEChecks-', dir=os.path.join(szTest, 'Output'))
	atexit.register(shutil.rmtree, szWorkspace, True)
	shutil.copytree(os.path.join(szTest, 'Input', 'Workspace'), szWorkspace, dirs_exist_ok=True)
	return szWorkspace


#What Build Configurations says of a name with a character a project file can't hold (CleanupPlan3 P2).
BUILD_NAME_CHARACTERS_REFUSED = r"^Build dialog: refused \[A build configuration's name can't have & < > \" or ' in it: a project file can't hold them\.\]$"


#The debugger's windows are checked on a program of their own (Input/Debugging: a class, a recursive Sum, an array, a
#char*, an enum and a float), on both processors.  The W65C816's (Debugging.sln) is built and run on the HCP65 in the
#emulator drawn on the reference screen (HCP65EmulatorRef, built beside HCP65Emulator), as the start up program of a copy
#of TestHCP65Lib's boot card: TestHCP65Lib must have been run, as the card, the boot loader and OS.SYS are its.  The
#65C64's (Input/Debugging65C64, the same Debugging.cpp with Libc65's Start65C64.asm; a folder of its own, as the W65C816's
#shared run configurations, Input/Debugging/.run, are every solution's in their folder) is an image run from reset in the X65C64
#Emulator, a console program (build/X65C64Emulator).  Each run builds and debugs a copy of its own (CopyDebugging).
#Input/DebuggingThreads (main and two threads, Threads.cpp) is the Threads window's, built and run as Debugging.sln is.
#Input/DebuggingSFT is a ROM for the SFT board (SFT65C816, SFT65/SFTBoard) run from reset in the SFT emulator its
#platform starts, the Reference build drawing in memory (SFT65's build/SFTEmulator/SFTEmulatorRef).
def CopyDebugging():
	#Input/Debugging, Input/Debugging65C64, Input/DebuggingDriver and Input/DebuggingThreads copied for this run into Checks/IDEChecks-<random>, which
	#goes when the run ends: two runs side by side each build, debug and clean their own (CleanupPlan2 K5, question 22).
	#It is beside Input, so the projects' paths up to HCP65 and CommonLibraries (..\..\..\..\..\) hold.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-', dir=HERE)
	atexit.register(shutil.rmtree, szRoot, True)
	for szName in ['Debugging', 'Debugging65C64', 'DebuggingDriver', 'DebuggingThreads', 'DebuggingSFT']:
		shutil.copytree(os.path.join(HERE, 'Input', szName), os.path.join(szRoot, szName),
						ignore=shutil.ignore_patterns('Output', 'Listing', '*.hcp65user', '*.layout.user'))
	return szRoot


DEBUGGING_COPY = CopyDebugging()
DEBUGGING = os.path.join(DEBUGGING_COPY, 'Debugging')
DEBUGGING_65C64_FOLDER = os.path.join(DEBUGGING_COPY, 'Debugging65C64')
DEBUGGING_DRIVER = os.path.join(DEBUGGING_COPY, 'DebuggingDriver')
DEBUGGING_THREADS = os.path.join(DEBUGGING_COPY, 'DebuggingThreads')
DEBUGGING_SFT = os.path.join(DEBUGGING_COPY, 'DebuggingSFT')
DEBUGGING_CARD = os.path.join(ROOT, 'HCP65', 'HCP65-Emulator', 'TestHCP65Lib', 'TestHCP65Lib', 'Output', 'BootCard.img')
if os.name == 'nt':
	REFERENCE_EMULATOR = os.path.join(ROOT, 'HCP65', 'HCP65-Emulator', 'x64', 'Reference', 'HCP65EmulatorRef.exe')
	X65C64_EMULATOR = os.path.join(ROOT, 'HCP65', 'X65C64-Emulator', 'x64', 'Release', 'X65C64Emulator.exe')
	SFT_EMULATOR = os.path.join(ROOT, 'SFT65', 'SFT-Emulator', 'x64', 'Reference', 'SFTEmulatorRef.exe')
else:
	REFERENCE_EMULATOR = os.path.join(ROOT, 'build', 'HCP65EmulatorRelease', 'HCP65EmulatorRef')
	X65C64_EMULATOR = os.path.join(ROOT, 'build', 'X65C64Emulator', 'X65C64Emulator')
	SFT_EMULATOR = os.path.join(ROOT, 'build', 'SFTEmulator', 'SFTEmulatorRef')


def MakeNewProjectRoot(bRepository=False):
	#A scratch folder New Project makes its projects in (NewProjectPlan.txt step 6), removed at the end; a git working
	#tree of its own if bRepository.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	if bRepository:
		subprocess.run(['git', 'init', '-q', szRoot], check=True)
	return szRoot


def MakeNewProject(szTemplate, szName, szDebug):
	#File, New, Project... with Input/Enums open: szTemplate made as szName in a scratch folder (git ticked), then the
	#script szDebug in the project it opens.
	szRoot = MakeNewProjectRoot()
	return {'SOLUTION': os.path.join(HERE, 'Input', 'Enums', 'Enums.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml'), 'DIALOG_ANSWER': 'OK',
	        'NEW_PROJECT_EDITS': 'template:' + szTemplate + ';name:' + szName + ';location:' + szRoot + ';git:1;print;check',
	        'DEBUG': 'command:File.NewProject,' + szDebug}


def CleanDebugging(aszFolders=None):
	#What building and debugging the run's copy of Input/Debugging leaves: its build, the card, the breakpoints and
	#watches it saved, and the profile its Profile runs wrote; in aszFolders only (both processors' folders unless given), so one processor's checks can start
	#from nothing while the other's run beside them (-jobs).
	for szFolder in (aszFolders or [DEBUGGING, DEBUGGING_65C64_FOLDER, DEBUGGING_DRIVER, DEBUGGING_THREADS, DEBUGGING_SFT]):
		for szName in ['Output', 'Listing']:
			shutil.rmtree(os.path.join(szFolder, szName), True)
		for szName in os.listdir(szFolder):
			if szName.endswith('.hcp65user') or szName.endswith('.layout.user') or szName.endswith('.profile'):
				os.remove(os.path.join(szFolder, szName))


def MakeBrokenKernel():
	#A copy of the test solution whose kernel doesn't compile: two errors in Kernel.cpp, on lines 2 and 5, and a usage of
	#F on line 5.  Its recent solutions are apart from the user's.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szKernel = os.path.join(CopyWorkspace(), 'Kernel')
	open(os.path.join(szKernel, 'Kernel.cpp'), 'w', newline='').write('int main(void) { return 0; }\nint F(void) { return giMissing; }\nint G(void)\n{\n\treturn F() + giAlsoMissing;\n}\n')
	return {'SOLUTION': os.path.join(szKernel, 'Kernel.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


USAGES_KERNEL = ('int F(void) { return 0; }\n'
                 'class CA { public: int M(void) { return F(); } int N(void); };\n'
                 'int G(void) { return F(); }\n'
                 'int CA::N(void) { return F(); }\n'
                 'int main(void) { return F() + G(); }\n')


def ManyUsages(szPrefix, iCount):
	#A file of iCount functions, <prefix>0 on line 2 to <prefix><iCount - 1>, each using F once.
	return 'int F(void);\n' + ''.join('int %s%d(void) { return F(); }\n' % (szPrefix, i) for i in range(iCount))


def MakeUsagesKernel(szKernel=USAGES_KERNEL, asFiles={}):
	#A copy of the test solution whose kernel is szKernel: as it is given, F is defined on line 1 and used on lines 2 and
	#4, in CA, and on lines 3 and 5, in no class.  asFiles are more of the kernel project's files, by name.  Its recent
	#solutions are apart from the user's.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(CopyWorkspace(), 'Kernel')
	open(os.path.join(szFolder, 'Kernel.cpp'), 'w', newline='').write(szKernel)
	szItems = ''
	for szName, szText in asFiles.items():
		os.makedirs(os.path.dirname(os.path.join(szFolder, szName)), exist_ok=True)
		open(os.path.join(szFolder, szName), 'w', newline='').write(szText)
		szItems += '\r\n    <%s Include="%s" />' % ('ClCompile' if szName.endswith('.cpp') else 'ClInclude', szName.replace('/', '\\'))
	szProject = os.path.join(szFolder, 'Kernel.vcxproj')
	szText = open(szProject, newline='', encoding='utf-8-sig').read().replace('<ClCompile Include="Kernel.cpp" />', '<ClCompile Include="Kernel.cpp" />' + szItems, 1)
	open(szProject, 'w', newline='', encoding='utf-8-sig').write(szText)
	return {'SOLUTION': os.path.join(szFolder, 'Kernel.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


#The Problems tool window's checks' kernel: line 3's override isn't declared override (a warning), line 4 uses a name
#not declared and line 5 is missing an expression (errors); Problems.h, which it includes, uses a name not declared too.
PROBLEMS_KERNEL = ('#include "Problems.h"\n'
                   'class CBase { public: virtual int Get(void) { return 1; } };\n'
                   'class CDerived : public CBase { public: int Get(void) { return 2; } };\n'
                   'int F(void) { return giMissing; }\n'
                   'int G(void) { return 1 +; }\n'
                   'int main(void) { return F() + G() + H(); }\n')
PROBLEMS_HEADER = 'int H(void) { return giMissingInHeader; }\n'


def MakeNavigationCopy(szUser=None):
	#A copy of the navigation checks' project (Input/Navigation), for checks that write beside the solution: its
	#user's file (bookmarks, recent files).  Its recent solutions are apart from the user's.  szUser is what its user's
	#file has to begin with, between its root's tags, with {folder} for the copy's folder.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Navigation')
	shutil.copytree(os.path.join(HERE, 'Input', 'Navigation'), szFolder)
	if szUser is not None:
		open(os.path.join(szFolder, 'Navigation.hcp65user'), 'w').write('<?xml version="1.0" encoding="UTF-8"?>\n<UserSettings>\n' + szUser.replace('{folder}', szFolder) + '</UserSettings>\n')
	return {'SOLUTION': os.path.join(szFolder, 'Navigation.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeRenameFileCopy():
	#A copy of Rename File's solution (Input/RenameFile), which a check can rename files in.  Its recent solutions are
	#apart from the user's.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'RenameFile')
	shutil.copytree(os.path.join(HERE, 'Input', 'RenameFile'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'RenameFile.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeNamespacesCopy():
	#A copy of Input/Namespaces (Geometry's CPoint, TLength, Area, giCount and Detail::Twice; Drawing::Plot; Main.cpp
	#names them through a using-directive, a using-declaration and qualified names), to move things between namespaces.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Namespaces')
	shutil.copytree(os.path.join(HERE, 'Input', 'Namespaces'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Namespaces.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeMoveAssemblyCopy():
	#A copy of Input/MoveAssembly (CTun, which derives from CVat, and W65C816 assembly that names CTun's members by
	#the compiler's labels), to move members in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'MoveAssembly')
	shutil.copytree(os.path.join(HERE, 'Input', 'MoveAssembly'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'MoveAssembly.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeRenameTemplateCopy():
	#A copy of Input/RenameTemplate (CHolder<M>, whose body calls mp->Init() and reads mp->miCount, instantiated with CFoo
	#and with CBar; CLone has the same members and is in no instance), to refactor in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'RenameTemplate')
	shutil.copytree(os.path.join(HERE, 'Input', 'RenameTemplate'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'RenameTemplate.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeChangeSignatureCopy():
	#A copy of Input/ChangeSignature (CBrush, whose functions have default values, an override in CSpray and other
	#names for their parameters where they are defined; overloads of Blend; Next, which is also pointed to), to
	#change signatures in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'ChangeSignature')
	shutil.copytree(os.path.join(HERE, 'Input', 'ChangeSignature'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'ChangeSignature.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeRecursiveSignatureCopy():
	#A copy of Input/ChangeSignature with Fact, which calls itself with its parameter: declared with iN in Paint.h
	#(line 27) and defined with n in Paint.cpp, so a rename of n is inside the call's arguments (CleanupPlan3 R1); Sum
	#(line 28), which Sum3 calls in a call of itself (Paint.cpp:114); and Scale (line 30), whose body uses its parameter
	#outside i * 3 and in it (Paint.cpp:124, 128), called by UseScale (CleanupPlan3 R2).
	asCopy = MakeChangeSignatureCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szHeader = os.path.join(szFolder, 'Paint.h')
	with open(szHeader, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('int\t\tNext(void);\n', 'int\t\tNext(void);\nint\t\tFact(int iN);\nint\t\tSum(int iA, int iB);\nint\t\tSum3(int iA, int iB, int iC);\n'
		'int\t\tScale(int iValue);\nint\t\tUseScale(void);\n')
	with open(szHeader, 'w', newline='') as cFile:
		cFile.write(szText)
	with open(os.path.join(szFolder, 'Paint.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n'
			'//////////////////////////////////////////////////////////////////////////\nint Fact(int n)\n{\n\treturn (n <= 1) ? 1 : n * Fact(n - 1);\n}\n')
		szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
		cFile.write(szBanner + 'int Sum(int iA, int iB)\n{\n\treturn iA + iB;\n}\n' + szBanner + 'int Sum3(int iA, int iB, int iC)\n{\n\treturn Sum(Sum(iA, iB), iC);\n}\n' +
			szBanner + 'int Scale(int i)\n{\n\tif (i < 0)\n\t{\n\t\treturn 0;\n\t}\n\treturn i * 3;\n}\n' + szBanner + 'int UseScale(void)\n{\n\treturn Scale(2);\n}\n')
	return asCopy


def MakeReturnsVoidCopy():
	#A copy of Input/ChangeSignature with functions that return a bool nothing reads (RefactoringGapsPlan.txt B1, B8):
	#Settle (Paint.h:27), whose body (Paint.cpp:93) returns a literal part of the way through, a call on an if's line,
	#a call that is all an if runs, "a && F()", "a || F()" and at its end a variable nothing else reads, under a comment
	#that says what it returns; Flush (:28); and Pour (:29), which UseSettle calls with its arguments on lines of their
	#own (Paint.cpp:145).  And Tip (:32), with a default value a macro makes (NOTHING, :31), which returns the macro and
	#is called with it by UseTip (Paint.cpp:167; B4, B5).
	asCopy = MakeChangeSignatureCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szHeader = os.path.join(szFolder, 'Paint.h')
	with open(szHeader, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('int\t\tNext(void);\n', 'int\t\tNext(void);\nbool\tSettle(int iLevel);\nbool\tFlush(void);\nbool\tPour(int iAmount, int iTimes);\nvoid\tUseSettle(void);\n'
		'#define NOTHING 0\nint\t\tTip(int iAngle, const char* szName = NOTHING);\nvoid\tUseTip(void);\n')
	with open(szHeader, 'w', newline='') as cFile:
		cFile.write(szText)
	szBar = '//////////////////////////////////////////////////////////////////////////\n'
	szBanner = '\n\n' + szBar + '//\n//\n' + szBar
	with open(os.path.join(szFolder, 'Paint.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\n' + szBar + '//\n// Lets the paint settle.  False if the level is\n// below the tin.\n//\n' + szBar +
			'bool Settle(int iLevel)\n{\n\tbool\tbResult;\n\n\tbResult = true;\n\tif (iLevel < 0)\n\t{\n\t\treturn false;\n\t}\n'
			'\tif (iLevel == 1) return Flush();\n\tif (iLevel == 2)\n\t\treturn Flush();\n\tif (iLevel == 3)\n\t{\n\t\treturn (iLevel > 0) && Flush();\n\t}\n'
			'\tif (iLevel == 4)\n\t{\n\t\treturn (iLevel > 9) || Flush();\n\t}\n\tbResult = iLevel > 7;\n\n\treturn bResult;\n}\n' +
			szBanner + 'bool Flush(void)\n{\n\treturn true;\n}\n' +
			szBanner + 'bool Pour(int iAmount, int iTimes)\n{\n\treturn Flush();\n}\n' +
			szBanner + 'void UseSettle(void)\n{\n\tSettle(1);\n\tPour(\n\t\t1,\n\t\t2);\n\tPour(3, Next());\n}\n' +
			szBanner + 'int Tip(int iAngle, const char* szName)\n{\n\treturn NOTHING;\n}\n' +
			szBanner + 'void UseTip(void)\n{\n\tTip(2, NOTHING);\n\tTip(NOTHING);\n}\n')
	return asCopy


def MakeSafeDeleteCopy():
	#A copy of Input/SafeDelete (CShape and what uses some of it, CLonely which nothing uses, an enum, a typedef, functions
	#and a global, and assembly that calls CShape::Kill), to delete in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'SafeDelete')
	shutil.copytree(os.path.join(HERE, 'Input', 'SafeDelete'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'SafeDelete.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeSafeDeleteUnparsedCopy():
	#MakeSafeDeleteCopy's with Broken.cpp, a unit that doesn't parse (a call's bracket isn't closed), which calls
	#CShape::Unused (:6) and names it in a comment and a string: the index has no place in it
	#(RefactoringGapsPlan.txt A1).
	asCopy = MakeSafeDeleteCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	with open(os.path.join(szFolder, 'Broken.cpp'), 'w', newline='') as cFile:
		cFile.write('#include "Shape.h"\n\n\n//Unused is called here.\nint Broken(CShape* pcShape)\n{\n\tLog("Unused");\n\treturn pcShape->Unused(3;\n}\n')
	with open(asCopy['SOLUTION'], newline='') as cFile:
		szText = cFile.read()
	assert '<ClCompile Include="Extra.cpp" />' in szText
	szText = szText.replace('<ClCompile Include="Extra.cpp" />', '<ClCompile Include="Broken.cpp" />\r\n    <ClCompile Include="Extra.cpp" />')
	with open(asCopy['SOLUTION'], 'w', newline='') as cFile:
		cFile.write(szText)
	return asCopy


def MakeSafeDeleteRowsCopy():
	#MakeSafeDeleteCopy's with EShapeKind given a count, SK_NumKinds, and Shape.cpp three arrays that have it for
	#their bound (RefactoringGapsPlan.txt A2): gaszKindNames with a row for each kind on a line of its own,
	#gaiKindSides with them on one line, and gaiKindFew with one row only.
	asCopy = MakeSafeDeleteCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szHeader = os.path.join(szFolder, 'Shape.h')
	with open(szHeader, newline='') as cFile:
		szText = cFile.read()
	assert '\tSK_Spare,\n' in szText
	with open(szHeader, 'w', newline='') as cFile:
		cFile.write(szText.replace('\tSK_Spare,\n', '\tSK_Spare,\n\tSK_NumKinds,\n'))
	with open(os.path.join(szFolder, 'Shape.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\nconst char*\tgaszKindNames[SK_NumKinds] =\n{\n\t"circle",\n\t"square",\n\t"spare",\n};\n'
			'int\t\t\tgaiKindSides[SK_NumKinds] = { 0, 4, 9 };\nint\t\t\tgaiKindFew[SK_NumKinds] = { 1 };\n')
	return asCopy


def WriteSchemeTemplates(szFolder, asTemplates):
	#A Workspace scheme of file and code templates beside a solution: asTemplates are (tab, name, text), or for a Files
	#template (tab, name, text, extension, file name), each a .ft in szFolder's fileTemplates and listed in its
	#Templates.xml.  With none there is no scheme.
	if not asTemplates:
		return
	szTemplates = os.path.join(szFolder, 'fileTemplates')
	szIndex = '<?xml version="1.0" encoding="utf-8"?>\n<FileTemplates>\n'
	for asTemplate in asTemplates:
		szTab, szName, szText = asTemplate[0], asTemplate[1], asTemplate[2]
		szExtension = asTemplate[3] if len(asTemplate) > 3 else ''
		os.makedirs(os.path.join(szTemplates, szTab), exist_ok=True)
		open(os.path.join(szTemplates, szTab, szName + ('.' + szExtension if szExtension else '') + '.ft'), 'w', newline='').write(szText)
		if len(asTemplate) > 3:
			szIndex += '\t<Template Tab="%s" Name="%s" Extension="%s" FileName="%s"/>\n' % (szTab, szName, szExtension, asTemplate[4])
		else:
			szIndex += '\t<Template Tab="%s" Name="%s"/>\n' % (szTab, szName)
	open(os.path.join(szTemplates, 'Templates.xml'), 'w', newline='').write(szIndex + '</FileTemplates>\n')


def MakeDefinitionsCopy(asTemplates=[]):
	#A copy of Input/Definitions (CTank, with functions declared and not defined, defined in the class, and defined
	#outside it; CStore, a class template; functions outside any class), to make declarations and definitions in.
	#asTemplates are its Workspace scheme's templates (WriteSchemeTemplates).
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Definitions')
	shutil.copytree(os.path.join(HERE, 'Input', 'Definitions'), szFolder)
	WriteSchemeTemplates(szFolder, asTemplates)
	return {'SOLUTION': os.path.join(szFolder, 'Definitions.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeMoveMembersOneLineCopy():
	#A copy of Input/MoveMembers where Drum.h has CTiny, a class on one line (class CTiny : public CVessel {};), and
	#CDrum::Init is on one line (CleanupPlan3 R14).
	asCopy = MakeMoveMembersCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	def Edit(szName, szOld, szNew):
		szPath = os.path.join(szFolder, szName)
		with open(szPath, newline='') as cFile:
			szText = cFile.read()
		assert szOld in szText
		with open(szPath, 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew, 1))
	Edit('Drum.h', '\n\n\n#endif', '\n\n\nclass CTiny : public CVessel {};\n\n\n#endif')
	Edit('Drum.cpp', 'void CDrum::Init(int iVolume)\n{\n\tCVessel::Init(iVolume);\n\tmiLevel = 0;\n}', 'void CDrum::Init(int iVolume) { CVessel::Init(iVolume); miLevel = 0; }')
	return asCopy


def MakeIncludeChainCopy():
	#A copy of Input/IncludeChain: Mid.h #includes Base.h and names nothing of it; Top.h #includes Mid.h and has an
	#SBase in a struct, so it gets Base.h through Mid.h; Use.cpp #includes only Top.h.  Table.cpp, which #includes
	#nothing, has globals whose start up the compiler writes a routine for: structs holding addresses.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'IncludeChain')
	shutil.copytree(os.path.join(HERE, 'Input', 'IncludeChain'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'IncludeChain.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeMoveMembersCopy(szLicence=None, asTemplates=[]):
	#A copy of Input/MoveMembers (CVessel and the CDrum and CKeg that derive from it, with functions defined in and
	#outside their classes, fields, and what uses what; CBox and CCrate, class templates), to move members in.  Its
	#licence is None (MoveMembers.hcp65project), so the files made in it have no File Header, or szLicence.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'MoveMembers')
	shutil.copytree(os.path.join(HERE, 'Input', 'MoveMembers'), szFolder)
	if szLicence:
		open(os.path.join(szFolder, 'MoveMembers.hcp65project'), 'w', newline='').write('<?xml version="1.0" encoding="utf-8"?>\n<HCP65Project Licence="%s"/>\n' % szLicence)
	WriteSchemeTemplates(szFolder, asTemplates)
	return {'SOLUTION': os.path.join(szFolder, 'MoveMembers.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeInputCopy(szName):
	#A copy of Input/<szName>, whose project is <szName>.vcxproj, for a check to change.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, szName)
	shutil.copytree(os.path.join(HERE, 'Input', szName), szFolder)
	return {'SOLUTION': os.path.join(szFolder, szName + '.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeExtractMethodMoreCopy():
	#A copy of Input/ExtractMethod where Mix.cpp has Pair, whose int iX, iY; are set by the statements at Mix.cpp:173-174;
	#Guard, whose iA = iA + 1; iA = iA * 3; has a statement after another on its line (:185); and Count, whose iCount is
	#named in a comment and a string in the statements at :198-199 (CleanupPlan3 R13).
	asCopy = MakeExtractMethodCopy()
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Mix.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'int Pair(int iA)\n{\n\tint\tiX, iY;\n\n\tiX = iA;\n\tiY = iA * 2;\n\treturn iX + iY;\n}\n' +
			szBanner + 'int Guard(int iA)\n{\n\tiA = iA + 1; iA = iA * 3;\n\treturn iA;\n}\n' +
			szBanner + 'int Count(int iCount)\n{\n\tconst char*\tszName;\n\n\tiCount = iCount + 1;\t//iCount steps\n\tszName = "iCount";\n\treturn iCount + szName[0];\n}\n')
	return asCopy


def MakeExtractMethodResultsCopy():
	#A copy of Input/ExtractMethod where Mix.cpp has CMix::Init, whose iWide and iHigh are declared and set by the
	#statements at :171-174 and used after them; Pairs, whose iLow and iMost are at :185-186, and whose bFull is set at
	#:189; and Kept, which declares an SPoint, a const int and an int at :204-206.
	asCopy = MakeExtractMethodCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(szFolder, 'Mix.cpp'), 'a', newline='') as cFile:
		cFile.write(szBanner + 'void CMix::Init(int iBase, int iTop)\n{\n\tint\tiWide = iBase * 2;\n\tint\tiHigh;\n\n\tiHigh = iTop + iBase;\n\tmiCount = iWide * iHigh;\n}\n' +
			szBanner + 'int Pairs(int iA)\n{\n\tint\t\tiLow = iA - 1;\n\tint\t\tiMost = iA + 1;\n\tbool\tbFull;\n\n\tbFull = iLow > iMost;\n\tif (bFull)\n\t{\n\t\treturn iLow;\n\t}\n\treturn iMost;\n}\n' +
			szBanner + 'int Kept(CMix* pcMix)\n{\n\tSPoint\t\tsPoint;\n\tconst int\tiFixed = 3;\n\tint\t\t\tiMore = 4;\n\n\tsPoint.iX = 1;\n\tsPoint.iY = iFixed;\n\tpcMix->Move(&sPoint);\n\treturn sPoint.iX + iMore + iFixed;\n}\n')
	szHeader = open(os.path.join(szFolder, 'Mix.h'), newline='').read()
	iAt = szHeader.index('\n', szHeader.index('Init(int iBase);')) + 1
	open(os.path.join(szFolder, 'Mix.h'), 'w', newline='').write(szHeader[:iAt] + '\tvoid\tInit(int iBase, int iTop);\n' + szHeader[iAt:])
	return asCopy


def MakeExtractMethodCopy():
	#A copy of Input/ExtractMethod (CMix, whose functions have statements that read, change and return variables in
	#every way; CPile, a class template; Larger, a function template), to extract methods in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'ExtractMethod')
	shutil.copytree(os.path.join(HERE, 'Input', 'ExtractMethod'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'ExtractMethod.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeExtractMethodLiteralsCopy():
	#A copy of Input/ExtractMethod where Mix.cpp has Near, whose two statements at :173-174 are written again in Same, and
	#with one literal another in each of Tenth, Double and Seven, which would take three parameters between them; and Row,
	#six statements at :244-249 that are the same but for a number, so that pairs of them overlap.
	asCopy = MakeExtractMethodCopy()
	szBanner = '\n\n//////////////////////////////////////////////////////////////////////////\n//\n//\n//////////////////////////////////////////////////////////////////////////\n'
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Mix.cpp'), 'a', newline='') as cFile:
		for szName, iTimes, iPlus, iOver in (('Near', 2, 1, 10), ('Same', 2, 1, 10), ('Tenth', 2, 1, 20), ('Double', 4, 1, 10), ('Seven', 2, 7, 10)):
			cFile.write(szBanner + 'int %s(int iValue)\n{\n\tint\tiAll;\n\n\tiAll = iValue * %d + %d;\n\tiAll += iValue / %d;\n\treturn iAll;\n}\n' % (szName, iTimes, iPlus, iOver))
		cFile.write('\n\nvoid Put(int iAt, int iValue);\n' + szBanner + 'void Row(int iFrom)\n{\n' + ''.join('\tPut(%d, iFrom);\n' % i for i in range(6)) + '}\n')
	return asCopy


def MakeTemplatesCopy():
	#A copy of Input/Templates, to extract template parameters in: functions that take a CGauge by pointer (one a
	#header declares, one a class's, one virtual, one of its file alone), one that has a CGauge only in its body,
	#one that names a type of CGauge's own, and one of ints.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Templates')
	shutil.copytree(os.path.join(HERE, 'Input', 'Templates'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'Templates.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeKeymapFile(szText=None):
	#Where a scripted run keeps its keys, with szText in it if it's given.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFile = os.path.join(szRoot, 'Keymap.xml')
	if szText is not None:
		open(szFile, 'w').write(szText)
	return szFile


def MakeMacroSymbolsCopy():
	#A copy of Input/MacroSymbols, whose macros are the index's symbols (the usages and renaming checks'): Limits.h
	##defines MAX_ITEMS, HALF_ITEMS (whose body uses MAX_ITEMS), USE_CHECKS (tested by defined() there and by #ifdef
	#in List.cpp, whose #else uses HALF_ITEMS) and LIST_SIZE (MAX_ITEMS under #if, 4 in its #else); List.cpp and
	#Main.cpp use them, and Main.cpp #undefs MAX_ITEMS, uses SIZE_A only as JOIN's ## pasting makes it, and tests
	#LIST_CHECKED, which the project's configuration defines.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'MacroSymbols')
	shutil.copytree(os.path.join(HERE, 'Input', 'MacroSymbols'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'MacroSymbols.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeGCCOptionsCopy():
	#A copy of the solution g++'s options are checked on (TestBuildLib's Input/OptionsGCC): a program, the startup
	#project, and a library, which share a sheet, built as Debug and Release for GCC-x64 and for x64.  The sheet says
	#the platform's defines, options and libraries and adds -g for Debug; the library has a define of its own for Debug
	#and the program a library it is linked with.  The run saves to the copy.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	shutil.copytree(os.path.join(ROOT, 'HCP65-IDE', 'Tests', 'TestBuildLib', 'TestBuildLib', 'Input', 'OptionsGCC'), os.path.join(szRoot, 'Program'))
	return {'SOLUTION': os.path.join(szRoot, 'Program', 'Program.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml'), 'SAVE_LAYOUT': '1'}


def MakeInlineFilesCopy():
	#A copy of Input/InlineFiles: Gauge.cpp's functions, called in files that #include none of what their bodies name
	#(Lacks.cpp, and Panel.h's own functions), have it (Has.cpp), or reach it through another header (Reaches.cpp).
	#Its main prints what they give, so that what is inlined can be built and compared by hand.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'InlineFiles')
	shutil.copytree(os.path.join(HERE, 'Input', 'InlineFiles'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'InlineFiles.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def WrittenLines(iFirst, szText):
	#What printdisklines prints of a file that has szText from line iFirst on.
	return [r'^%d\|%s$' % (iFirst + i, re.escape(szLine)) for i, szLine in enumerate(szText.split('\n'))]


def MakeSettingsFile(szText=None):
	#Where a scripted run keeps how the IDE was left, with szText in it if it's given.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFile = os.path.join(szRoot, 'Settings.xml')
	if szText is not None:
		open(szFile, 'w').write(szText)
	return szFile


#Each check: its name, its HCP65_IDE_* variables, the lines (regular expressions) its output must have, in order, and
#lines it mustn't have.  The checks are in IDEChecksAreas, a module for each area of the IDE, with the fixtures only
#that area uses; they import the constants and fixtures above from IDEChecks.  Run as a program, this module names
#itself IDEChecks first, so they are given it, not a second copy (CleanupPlan2 K4).
if __name__ == '__main__':
	sys.modules['IDEChecks'] = sys.modules['__main__']
from IDEChecksAreas import CHECKS


def Hashes():
	asHashes = {}
	for szFile in WATCHED:
		if os.path.exists(szFile):
			asHashes[szFile] = hashlib.md5(open(szFile, 'rb').read()).hexdigest()
	return asHashes


def RecentForRun(szRecent):
	#The recent solutions a run is given, and the folder to delete after it (None for none): a copy of its own of
	#szRecent if that is there (the run's CHECKS_RECENT and CALCULATOR_RECENT are many checks'), else szRecent as it is
	#(a check's own, for the IDE to make).  The IDE writes its recent solutions as it opens and closes them, and with
	#-jobs one run read the file another was writing, opened nothing and wrote that back, and every check after it on
	#the default workspace opened nothing (2026-12-06).
	if not os.path.isfile(szRecent):
		return szRecent, None
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	szCopy = os.path.join(szRoot, os.path.basename(szRecent))
	shutil.copyfile(szRecent, szCopy)
	return szCopy, szRoot


#Seconds to wait for an IDE's output once it and all it started are stopped.
STOPPED_PIPES_LIMIT = 10
#Seconds to wait for the program beside an IDE that has ended (BESIDE).
BESIDE_LIMIT = 20


if os.name == 'nt':
	import ctypes
	from ctypes import wintypes

	class JOBOBJECT_BASIC_LIMIT_INFORMATION(ctypes.Structure):
		_fields_ = [('PerProcessUserTimeLimit', ctypes.c_int64), ('PerJobUserTimeLimit', ctypes.c_int64), ('LimitFlags', wintypes.DWORD),
		            ('MinimumWorkingSetSize', ctypes.c_size_t), ('MaximumWorkingSetSize', ctypes.c_size_t), ('ActiveProcessLimit', wintypes.DWORD),
		            ('Affinity', ctypes.c_size_t), ('PriorityClass', wintypes.DWORD), ('SchedulingClass', wintypes.DWORD)]

	class JOBOBJECT_EXTENDED_LIMIT_INFORMATION(ctypes.Structure):
		_fields_ = [('BasicLimitInformation', JOBOBJECT_BASIC_LIMIT_INFORMATION), ('IoInfo', ctypes.c_uint64 * 6),
		            ('ProcessMemoryLimit', ctypes.c_size_t), ('JobMemoryLimit', ctypes.c_size_t), ('PeakProcessMemoryUsed', ctypes.c_size_t),
		            ('PeakJobMemoryUsed', ctypes.c_size_t)]

	KERNEL32 = ctypes.WinDLL('kernel32', use_last_error=True)
	KERNEL32.CreateJobObjectW.restype = wintypes.HANDLE
	KERNEL32.CreateJobObjectW.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR]
	KERNEL32.SetInformationJobObject.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD]
	KERNEL32.AssignProcessToJobObject.argtypes = [wintypes.HANDLE, wintypes.HANDLE]
	KERNEL32.CloseHandle.argtypes = [wintypes.HANDLE]


def StartGroup(aszCommand, szDirectory, asEnv):
	#The IDE started with whatever it starts kept with it, so that StopGroup can stop the lot even once the IDE has
	#gone and what it started has no parent: a job object that stops what it holds when closed on Windows (the IDE is
	#put in it as it starts, before it can start anything), a process group of its own on Linux.  The job, or None.
	cProcess = subprocess.Popen(aszCommand, cwd=szDirectory, env=asEnv, stdout=subprocess.PIPE, stderr=subprocess.PIPE, start_new_session=(os.name != 'nt'))
	hJob = None
	if os.name == 'nt':
		hJob = KERNEL32.CreateJobObjectW(None, None)
		if hJob:
			sLimits = JOBOBJECT_EXTENDED_LIMIT_INFORMATION()
			sLimits.BasicLimitInformation.LimitFlags = 0x2000  #JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
			if not (KERNEL32.SetInformationJobObject(hJob, 9, ctypes.byref(sLimits), ctypes.sizeof(sLimits)) and KERNEL32.AssignProcessToJobObject(hJob, int(cProcess._handle))):
				KERNEL32.CloseHandle(hJob)
				hJob = None
	return cProcess, hJob


def StopGroup(cProcess, hJob):
	#The IDE, if it is still running, and everything it started, whether or not the IDE is still there.
	if os.name == 'nt':
		if hJob:
			KERNEL32.CloseHandle(hJob)
		else:
			subprocess.run(['taskkill', '/T', '/F', '/PID', str(cProcess.pid)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
	else:
		try:
			os.killpg(cProcess.pid, 9)
		except OSError:
			pass
	cProcess.kill()


class BesideRun:
	#A run of the IDE as the program run beside it (a check's BESIDE) sees it: the IDE's executable, the run's
	#environment, and what the IDE has printed so far.
	def __init__(self, szExecutable, asEnv, cProcess, abOut):
		self.szExecutable = szExecutable
		self.asEnv = asEnv
		self.cProcess = cProcess
		self.abOut = abOut

	def WaitFor(self, fWhat):
		#Until fWhat() gives something, which is returned, or the IDE has ended (None).
		while True:
			bEnded = self.cProcess.poll() is not None
			cFound = fWhat()
			if cFound or bEnded:
				return cFound or None
			time.sleep(0.02)

	def WaitForLine(self, szPattern):
		#Until the IDE has printed a line that matches: a step of its script has been reached.
		return self.WaitFor(lambda: re.search(szPattern, b''.join(self.abOut).decode('latin-1'), re.MULTILINE))


def RunLimited(aszCommand, szDirectory, asEnv, fBeside=None):
	#The IDE's code and output, or None for its code and what it printed so far when it is still running after RUN_LIMIT
	#seconds.  Either way what it started is stopped when it ends, and its output waited for STOPPED_PIPES_LIMIT seconds
	#at most.  subprocess.run's time limit killed the IDE alone and then waited without one for its output pipes, which
	#an emulator the IDE started had, inherited, and kept open; and an IDE that ended by itself left that emulator
	#running.  fBeside is called on a thread of its own once the IDE is started, given its BesideRun.
	cProcess, hJob = StartGroup(aszCommand, szDirectory, asEnv)
	aabOut = [[], []]

	def Read(cPipe, abDest):
		for abChunk in iter(lambda: cPipe.read1(65536), b''):
			abDest.append(abChunk)

	acReaders = [threading.Thread(target=Read, args=(cPipe, abDest), daemon=True) for cPipe, abDest in zip((cProcess.stdout, cProcess.stderr), aabOut)]
	for cReader in acReaders:
		cReader.start()

	def RunBeside():
		#One that fails ends the IDE, which would wait for what it was to do.
		try:
			fBeside(BesideRun(aszCommand[0], asEnv, cProcess, aabOut[0]))
		except Exception:
			aabOut[1].append(('\n' + traceback.format_exc()).encode())
			cProcess.kill()

	cBeside = threading.Thread(target=RunBeside, daemon=True) if fBeside else None
	if cBeside:
		cBeside.start()
	try:
		iCode = cProcess.wait(timeout=RUN_LIMIT)
	except subprocess.TimeoutExpired:
		iCode = None
	StopGroup(cProcess, hJob)
	cProcess.wait()
	if cBeside:
		cBeside.join(BESIDE_LIMIT)
	fUntil = time.time() + STOPPED_PIPES_LIMIT
	for cReader in acReaders:
		cReader.join(max(0, fUntil - time.time()))
	return iCode, b''.join(aabOut[0]), b''.join(aabOut[1])


def Run(szExecutable, szName, asVariables):
	if 'SOURCES' in asVariables:
		#A check of the IDE's sources, not of a run: what the function finds is matched as what the IDE prints is.
		return 0, asVariables['SOURCES']()
	asEnv = dict(os.environ)
	#The IDE sets these for Claude Code itself (claude-request, claude-index); one inherited from here would hide that it
	#didn't.
	asEnv.pop('CLAUDE_CODE_ADDITIONAL_DIRECTORIES_CLAUDE_MD', None)
	asEnv.pop('HCP65_IDE_INDEX', None)
	#A snapshot of its own for each run, as runs go side by side with -jobs.
	iSnapshot, szSnapshot = tempfile.mkstemp(prefix='IDEChecks-', suffix='.png')
	os.close(iSnapshot)
	os.remove(szSnapshot)
	asEnv['HCP65_IDE_SNAPSHOT'] = szSnapshot
	asEnv['HCP65_IDE_SNAPSHOT_TICKS'] = '3'
	szRecentCopy = None
	fBeside = None
	if CHECKS_RECENT and ('RECENT' not in asVariables):
		asEnv['HCP65_IDE_RECENT'], szRecentCopy = RecentForRun(CHECKS_RECENT)
	aszArguments = []
	for szKey, szValue in asVariables.items():
		if szKey == 'RECENT':
			asEnv['HCP65_IDE_RECENT'], szRecentCopy = RecentForRun(szValue)
		elif szKey == 'PREPARE':
			#What the run needs made first, not a variable.
			szValue()
		elif szKey == 'BESIDE':
			#A program run beside the IDE, not a variable.  The IDE serves its index in this run, its file in a folder of
			#the run's own.
			fBeside = szValue
			szIndexFolder = asEnv['HCP65_IDE_INDEX_FOLDER'] = tempfile.mkdtemp(prefix='IDEChecks-index-')
		elif szKey == 'SOLUTION':
			aszArguments = [szValue]
		elif szValue is None:
			asEnv.pop('HCP65_IDE_' + szKey, None)
		else:
			asEnv['HCP65_IDE_' + szKey] = szValue
	#An IDE still running after RUN_LIMIT seconds is stopped with what it started and what it printed so far kept; its
	#code is None.
	aszBeside = []
	aszSecrets = []
	iCode, abOut, abErr = RunLimited([szExecutable] + aszArguments, IDE_DIR, asEnv, (lambda cRun: fBeside(cRun, aszBeside, aszSecrets)) if fBeside else None)
	if os.path.exists(szSnapshot):
		os.remove(szSnapshot)
	if szRecentCopy:
		shutil.rmtree(szRecentCopy, True)
	szOut = (abOut or b'').decode('latin-1') + (abErr or b'').decode('latin-1')
	#On Windows the IDE's lines end in CR LF, and a CR LF file it prints adds another CR: the patterns are matched against
	#lines without them.
	szOut = re.sub(r'\r+\n', '\n', szOut)
	#The indexer's threads print each file they process (CProject::DumpProcessedCPPFileName), which can land in the
	#middle of a line the script prints: taking it out wherever it is joins that line up again.
	szOut = re.sub(r'Process \([^)\n]*\)\n', '', szOut)
	if fBeside:
		#What the program beside it printed comes after what the IDE did, whichever was first.
		szOut += '\n' + '\n'.join(aszBeside) + '\nIndex files left: %d' % len(os.listdir(szIndexFolder))
		shutil.rmtree(szIndexFolder, True)
		for szSecret in aszSecrets:
			if szSecret in szOut:
				szOut = szOut.replace(szSecret, '<secret>') + '\nA secret of the run was printed'
	return iCode, szOut.split('\n')


def FixedWaits(asVariables):
	#The milliseconds a check's scripts spend in wait:<ms> steps, whatever the IDE is doing (CleanupPlan2 K2).
	iWaits = 0
	for szValue in asVariables.values():
		if isinstance(szValue, str):
			iWaits += sum(int(szWait) for szWait in re.findall(r'(?:^|,)wait:(\d+)', szValue))
	return iWaits


def Check(szExecutable, szName, asVariables, aszExpected, aszForbidden, szOutputSuffix='', bRemoveBreakpoints=True):
	#Runs one check and prints its report.  Returns whether it passed.
	bPassed, szReport = CheckReport(szExecutable, szName, asVariables, aszExpected, aszForbidden, szOutputSuffix, bRemoveBreakpoints)
	print(szReport, flush=True)
	return bPassed


def CheckReport(szExecutable, szName, asVariables, aszExpected, aszForbidden, szOutputSuffix='', bRemoveBreakpoints=True):
	#Runs one check: whether it passed, and its report (its line and, if it failed, why).  bRemoveBreakpoints takes away
	#the kernal's breakpoints file if the check made it; checks side by side leave that to the end of the run.
	asBefore = Hashes()
	bBreakpoints = os.path.exists(BREAKPOINTS)
	fStart = time.time()
	iCode, aszLines = Run(szExecutable, szName, asVariables)
	fSeconds = time.time() - fStart
	if OUTPUTS:
		open(os.path.join(OUTPUTS, szName + szOutputSuffix + '.txt'), 'w').write('\n'.join(aszLines))
		with OUTPUTS_LOCK, open(os.path.join(OUTPUTS, 'times.txt'), 'a') as cTimes:
			cTimes.write('%s\t%.1f\t%.1f\n' % (szName + szOutputSuffix, fSeconds, FixedWaits(asVariables) / 1000.0))
	aszProblems = []
	if iCode is None:
		aszProblems.append('timed out after %d s' % RUN_LIMIT)
	elif iCode != 0:
		aszProblems.append('exited with %d' % iCode)
	iLine = 0
	for szExpected in aszExpected:
		while (iLine < len(aszLines)) and not re.search(szExpected, aszLines[iLine]):
			iLine += 1
		if iLine == len(aszLines):
			aszProblems.append('no line (in order) matching: ' + szExpected)
			break
		iLine += 1
	#A dialog shown while the window is handling input (a key, a click, a menu item) or ticking, rather than from a
	#posted call, is logged by CWindow::ShowModal: every check fails on one.
	aszForbidden = aszForbidden + [r'was shown from input to \[', r'was shown from a tick of \[']
	#A step the script can't do as written says so (CIDEScript::SayScriptStepProblem, CleanupPlan2 question 17): every
	#check fails on one, but a check of that.
	if not any('Script step' in szExpected for szExpected in aszExpected):
		aszForbidden = aszForbidden + [r'^Script step ']
	#Objects are built attached to the root: HCP65IDERef prints the heap pointers removed inside unattached ones, if any
	#(CommonLibraries' WindowLib RootedBuildPlan.txt step 6).
	aszForbidden = aszForbidden + [r'^Unrooted removals: ']
	#What a program beside the IDE says mustn't be shown (the index's port and token).
	aszForbidden = aszForbidden + [r'^A secret of the run was printed$']
	if os.environ.get('HCP65_IDE_VERIFY_REDRAW'):
		#Every partial paint is checked against drawing all of the window; one that differed is logged.
		aszForbidden = aszForbidden + [r'A partial paint of']
	if os.environ.get('HCP65_IDE_VERIFY_PRESENT'):
		#What a window shows after each present is checked against what it drew; one that differed is logged.
		aszForbidden = aszForbidden + [r'A present of']
	if os.environ.get('HCP65_IDE_VERIFY_LAYOUT'):
		#The window is laid out every paint though nothing asked for it; a component that moved is logged.
		aszForbidden = aszForbidden + [r"but the layout wasn't invalidated"]
	for szForbidden in aszForbidden:
		for szLine in aszLines:
			if re.search(szForbidden, szLine):
				aszProblems.append('line matching %s: %s' % (szForbidden, szLine))
	asAfter = Hashes()
	for szFile in WATCHED:
		if asBefore.get(szFile) != asAfter.get(szFile):
			aszProblems.append('changed: ' + szFile)
	if bRemoveBreakpoints and not bBreakpoints and os.path.exists(BREAKPOINTS):
		os.remove(BREAKPOINTS)
	if aszProblems:
		aszReport = ['FAIL %s  %.1f s' % (szName, fSeconds)]
		aszReport += ['    ' + szProblem for szProblem in aszProblems]
		aszReport.append('    output:')
		aszReport += ['    | ' + szLine for szLine in aszLines[-40:]]
		return False, '\n'.join(aszReport)
	return True, 'pass %s  %.1f s' % (szName, fSeconds)


def TakeOption(aszArgs, szOption, bValue):
	#Whether szOption is in aszArgs, or with bValue the argument after it (None if it isn't there); both taken out.
	if szOption not in aszArgs:
		return None if bValue else False
	i = aszArgs.index(szOption)
	if not bValue:
		del aszArgs[i]
		return True
	if i + 1 >= len(aszArgs):
		sys.exit('IDEChecks: %s needs an argument.' % szOption)
	szValue = aszArgs[i + 1]
	del aszArgs[i:i + 2]
	return szValue


def FreeMemory():
	#Bytes of memory free (MemAvailable), or None where /proc/meminfo isn't.
	try:
		for szLine in open('/proc/meminfo'):
			if szLine.startswith('MemAvailable:'):
				return int(szLine.split()[1]) * 1024
	except OSError:
		pass
	return None


def Lane(asVariables):
	#The lane a check runs in with -jobs, one after another with the others in it, or None for none: a check on the
	#run's copy of Input/Debugging is in its processor's folder's lane (the folder it builds, debugs and cleans), and
	#another that makes something first (PREPARE) in that function's.
	for szValue in asVariables.values():
		if isinstance(szValue, str) and szValue.startswith(DEBUGGING_COPY + os.sep):
			return os.path.relpath(os.path.normpath(szValue), DEBUGGING_COPY).split(os.sep)[0]
	if 'PREPARE' in asVariables:
		return asVariables['PREPARE'].__name__
	return None


def RunChecks(szExecutable, aszNames, szOutputSuffix='', iJobs=1):
	#The checks named (all of them if none are) on szExecutable, iJobs at once.  Returns how many failed.
	aChecks = [sCheck for sCheck in CHECKS if not aszNames or sCheck[0] in aszNames]
	if iJobs <= 1:
		iFailed = 0
		for szName, asVariables, aszExpected, aszForbidden in aChecks:
			if not Check(szExecutable, szName, asVariables, aszExpected, aszForbidden, szOutputSuffix):
				iFailed += 1
		return iFailed

	bBreakpoints = os.path.exists(BREAKPOINTS)
	cSlots = threading.Semaphore(iJobs)			#A slot for each check running.
	cStart = threading.Lock()					#One start at a time, so two don't both see the same memory free.
	acResults = [None] * len(aChecks)			#Each check's (passed, report).
	acEnded = [threading.Event() for sCheck in aChecks]

	def RunOne(i):
		#Check i, in a slot taken for it, when there is memory for it; the slot is given back when it ends.
		with cStart:
			while (FreeMemory() is not None) and (FreeMemory() < FREE_TO_START):
				time.sleep(1)
		try:
			acResults[i] = CheckReport(szExecutable, aChecks[i][0], aChecks[i][1], aChecks[i][2], aChecks[i][3], szOutputSuffix, False)
		except Exception as cException:
			acResults[i] = (False, 'FAIL %s\n    the runner: %r' % (aChecks[i][0], cException))
		cSlots.release()
		acEnded[i].set()

	def RunLane(aiLane):
		#A lane's checks, one after another.
		for i in aiLane:
			cSlots.acquire()
			RunOne(i)

	#The lanes first, the longest first, as they are the longest part of the run; then the other checks.
	aszLanes = {}
	for i, sCheck in enumerate(aChecks):
		szLane = Lane(sCheck[1])
		if szLane:
			aszLanes.setdefault(szLane, []).append(i)
	acThreads = [threading.Thread(target=RunLane, args=(aiLane,)) for aiLane in sorted(aszLanes.values(), key=len, reverse=True)]
	for cThread in acThreads:
		cThread.start()
		time.sleep(0.1)
	for i, sCheck in enumerate(aChecks):
		if not Lane(sCheck[1]):
			cSlots.acquire()
			cThread = threading.Thread(target=RunOne, args=(i,))
			cThread.start()
			acThreads.append(cThread)

	#The report in the checks' order: each as soon as it and those before it have ended.
	iFailed = 0
	for i in range(len(aChecks)):
		acEnded[i].wait()
		print(acResults[i][1], flush=True)
		if not acResults[i][0]:
			iFailed += 1
	for cThread in acThreads:
		cThread.join()
	if not bBreakpoints and os.path.exists(BREAKPOINTS):
		os.remove(BREAKPOINTS)
	return iFailed


def main():
	global OUTPUTS
	aszArgs = sys.argv[1:]
	szGiven = None
	if aszArgs and os.path.isfile(aszArgs[0]):
		szGiven = os.path.abspath(aszArgs.pop(0))
	bNative = TakeOption(aszArgs, '-native', False)
	szJobs = TakeOption(aszArgs, '-jobs', True)
	iJobs = int(szJobs) if szJobs else 1
	OUTPUTS = TakeOption(aszArgs, '-outputs', True)
	if OUTPUTS:
		os.makedirs(OUTPUTS, exist_ok=True)
		#Each check's line: its name, the seconds it took and the seconds of them its fixed waits are.
		open(os.path.join(OUTPUTS, 'times.txt'), 'w').close()
	aszOpen = []
	while '-open' in aszArgs:
		aszOpen.append(TakeOption(aszArgs, '-open', True))
	OpenForChecks(aszOpen if aszOpen else [os.path.join(MODPLAY, 'HCP65ModPlay.hcp65workspace')])
	atexit.register(RestoreUserFiles, {szFile: (open(szFile, 'rb').read() if os.path.exists(szFile) else None) for szFile in RESTORED})

	if szGiven:
		iFailed = RunChecks(szGiven, aszArgs, iJobs=iJobs)
	elif bNative:
		iFailed = RunChecks(NATIVE_EXECUTABLE, aszArgs, iJobs=iJobs)
	else:
		iFailed = RunChecks(REFERENCE_EXECUTABLE, aszArgs, iJobs=iJobs)
		if not aszArgs:
			print('Native smoke checks on %s' % NATIVE_EXECUTABLE)
			iFailed += RunChecks(NATIVE_EXECUTABLE, NATIVE_SMOKE, '.native')
	print('%d failed' % iFailed)
	return 1 if iFailed else 0


if __name__ == '__main__':
	sys.exit(main())
