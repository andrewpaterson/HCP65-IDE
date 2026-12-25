#The IDE checks of the debugger: DebuggingChecks, written once and run for each processor, and the breakpoints.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, os, shutil, subprocess, tempfile
import IDEChecks
from IDEChecks import *


def PrepareDebugging():
	#Input/Debugging as from nothing, before each run: no build, no breakpoints or watches saved, its run
	#configurations as Input's (PrepareDebuggingWatchLog changes one), and its card a fresh copy of the boot card (a
	#sparse file: copied sparsely, it is small).  The 65C64's folder is left as it is.
	CleanDebugging([DEBUGGING])
	for szRun in os.listdir(os.path.join(HERE, 'Input', 'Debugging', '.run')):
		shutil.copyfile(os.path.join(HERE, 'Input', 'Debugging', '.run', szRun), os.path.join(DEBUGGING, '.run', szRun))
	os.makedirs(os.path.join(DEBUGGING, 'Output'))
	szCard = os.path.join(DEBUGGING, 'Output', 'Debugging.img')
	if os.name == 'nt':
		shutil.copyfile(DEBUGGING_CARD, szCard)
	else:
		subprocess.run(['cp', '--sparse=always', DEBUGGING_CARD, szCard], check=True)


def PrepareDebuggingWatchLog():
	#As PrepareDebugging, and the emulator given --debug-watch-log in the Debug run configuration: its data breakpoints,
	#the watched accesses and the stops it sent go to debug-data-breakpoint.watch.log in -outputs' folder (in the run's
	#Output, which goes, without it), so a stop missed shows whether the emulator saw the write.  The IDE splits the
	#Arguments at spaces: a folder with one in its path keeps the log in Output.
	PrepareDebugging()
	szLog = os.path.join(DEBUGGING, 'Output', 'debug-data-breakpoint.watch.log')
	if IDEChecks.OUTPUTS and (' ' not in os.path.abspath(IDEChecks.OUTPUTS)):
		szLog = os.path.join(os.path.abspath(IDEChecks.OUTPUTS), 'debug-data-breakpoint.watch.log')
	szRun = os.path.join(DEBUGGING, '.run', 'Debugging Debug.hcp65run')
	szText = open(szRun, newline='').read()
	if ' Card="' not in szText:
		raise Exception('PrepareDebuggingWatchLog: no Card attribute in ' + szRun)
	open(szRun, 'w', newline='').write(szText.replace(' Card="', ' Arguments="--debug-watch-log ' + szLog + '" Card="', 1))


def PrepareDebuggingDriver():
	#Input/DebuggingDriver as from nothing, its card a fresh copy of the boot card (the Sound driver's build is written
	#over the one there).
	CleanDebugging([DEBUGGING_DRIVER])
	os.makedirs(os.path.join(DEBUGGING_DRIVER, 'Output'))
	szCard = os.path.join(DEBUGGING_DRIVER, 'Output', 'DebuggingDriver.img')
	if os.name == 'nt':
		shutil.copyfile(DEBUGGING_CARD, szCard)
	else:
		subprocess.run(['cp', '--sparse=always', DEBUGGING_CARD, szCard], check=True)


def PrepareDebuggingThreads():
	#Input/DebuggingThreads as from nothing, its card a fresh copy of the boot card.
	CleanDebugging([DEBUGGING_THREADS])
	os.makedirs(os.path.join(DEBUGGING_THREADS, 'Output'))
	szCard = os.path.join(DEBUGGING_THREADS, 'Output', 'DebuggingThreads.img')
	if os.name == 'nt':
		shutil.copyfile(DEBUGGING_CARD, szCard)
	else:
		subprocess.run(['cp', '--sparse=always', DEBUGGING_CARD, szCard], check=True)


def PrepareDebugging65C64():
	#Input/Debugging65C64 as from nothing, before each run; the W65C816's folder is left as it is.
	CleanDebugging([DEBUGGING_65C64_FOLDER])


def PrepareDebuggingSFT():
	#Input/DebuggingSFT as from nothing, before each run.
	CleanDebugging([DEBUGGING_SFT])


def MakeDebuggingSFT(szDebug):
	#A run debugging Input/DebuggingSFT, Debug|SFT65C816 built first, with the debugger's script szDebug.  Its solution
	#has no run configuration with a tool: the IDE starts the SFT65C816 platform's emulator, here SFTEmulatorRef
	#(HCP65_IDE_SFT_EMULATOR), in SFT65's SFT-Emulator/SFTEmulator.
	atexit.register(CleanDebugging, [DEBUGGING_SFT])
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	return {'SOLUTION': os.path.join(DEBUGGING_SFT, 'DebuggingSFT.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml'), 'OPEN': 'DebuggingSFT.cpp', 'BUILD': '1',
			'SFT_EMULATOR': SFT_EMULATOR, 'DEBUG': 'built,' + szDebug, 'PREPARE': PrepareDebuggingSFT}


#What the debugging checks differ in on each processor: the check names' suffix, the solution, the emulator (the
#HCP65_IDE_ variable naming it) and what makes a run's start, then what is printed: the program's module, a pointer
#into its data and into its text, a stopped address, an int in hexadecimal, and its Release configuration.
DEBUGGING_W65C816 = {'SUFFIX': '', 'SOLUTION': 'Debugging.sln', 'EMULATOR_VARIABLE': 'EMULATOR', 'EMULATOR': REFERENCE_EMULATOR,
	'PREPARE': PrepareDebugging, 'MODULE': r'debugging\.exe', 'POINTER': r'0x00[0-9a-f]{4}', 'TEXT_POINTER': r'0x[0-9a-f]{6}',
	'ADDRESS': r'\$[0-9A-F]{2}:[0-9A-F]{4}', 'HEX_INT': '0x0000', 'RELEASE': 'Release|HCP65C816'}
DEBUGGING_65C64 = {'SUFFIX': '-65C64', 'SOLUTION': os.path.join('..', 'Debugging65C64', 'Debugging65C64.sln'), 'EMULATOR_VARIABLE': '65C64_EMULATOR', 'EMULATOR': X65C64_EMULATOR,
	'PREPARE': PrepareDebugging65C64, 'MODULE': r'debugging\.bin', 'POINTER': r'0x[0-9a-f]{8}', 'TEXT_POINTER': r'0x[0-9a-f]{8}',
	'ADDRESS': r'\$[0-9A-F]{8}', 'HEX_INT': '0x00000000', 'RELEASE': 'Release|HCP65C64'}


def MakeDebugging(asProcessor, szDebug, szConfiguration=None):
	#A run debugging Input/Debugging for asProcessor, built first, in its emulator, with the debugger's script szDebug
	#(after choosing szConfiguration, if given).  Each run starts from nothing (PREPARE), and what it leaves goes at the end.
	atexit.register(CleanDebugging)
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	if szConfiguration:
		#The build at the start is of the configuration chosen then: the one asked for is built after it.
		szDebug = 'configuration:' + szConfiguration + ',command:Build.Build,built,' + szDebug
	return {'SOLUTION': os.path.join(DEBUGGING, asProcessor['SOLUTION']), 'RECENT': os.path.join(szRoot, 'Recent.xml'), 'OPEN': 'Debugging.cpp', 'BUILD': '1',
			asProcessor['EMULATOR_VARIABLE']: asProcessor['EMULATOR'], 'DEBUG': 'built,' + szDebug, 'PREPARE': asProcessor['PREPARE']}


def DebugCallStack(asProcessor):
	#Sum's recursion stopped at its end (line 37, iDepth 0): each call with its parameters and line, main's, and the
	#start up's code, which has no debug records.
	szSum = '^   ' + asProcessor['MODULE'] + r'!Sum\(CCounter\* pcCounter = ' + asProcessor['POINTER']
	return [r'^Call Stack:$', '^=> ' + asProcessor['MODULE'] + r'!Sum\(CCounter\* pcCounter = ' + asProcessor['POINTER'] + r', int iDepth = 0\) Line 37$',
		szSum + r', int iDepth = 1\) Line 39$', szSum + r', int iDepth = 4\) Line 39$',
		'^   ' + asProcessor['MODULE'] + r'!main\(\) Line 53$', r'^   \[External Code\]$']



def DebuggingChecks(P):
	#The debugger's checks on Input/Debugging built for processor P (DEBUGGING_W65C816, DEBUGGING_65C64): written once,
	#run on each.
	return [
	('debug-breakpoints-toggle' + P['SUFFIX'], MakeDebugging(P, 'line:37,start,stopped,settled,edit:caret:39:5,toggle,printbreakpoints,stop'),
		#Toggle Breakpoint while stopped adds one on the caret's line; printbreakpoints lists each with the line it is
		#bound to and its address (CleanupPlan3 A10: the script's rows each have a check).
		[r'^Breakpoint: Debugging\.cpp:37 -> 37 at \$[0-9A-F]{6}$', r'^Breakpoint: Debugging\.cpp:39 -> 39 at \$[0-9A-F]{6}$'], [r'\?\?\?']),
	('debug-breakpoint-disabled' + P['SUFFIX'], dict(MakeDebugging(P, 'line:37,line:41,edit:caret:37:1,command:Debug.DisableBreakpoint,printbreakpoints,printuserfile,start,stopped,settled,'
		'printstopped,edit:caret:37:1,command:Debug.EnableBreakpoint,printbreakpoints,restart,stopped,settled,printstopped'), SAVE_LAYOUT='1'),
		#Disable Breakpoint (IntelliJ's Alt+Enter on the breakpoint's line) keeps it, drawn hollow and kept in the user
		#file as disabled, and the program runs past it to the next; Enable Breakpoint and a restart stop at it again
		#(CleanupPlan3 G15: nothing could disable one).
		[r'^Breakpoint: Debugging\.cpp:37 -> \d+ at.* \(disabled\)$', r'<Breakpoint File="\S*Debugging\.cpp" Line="37" Enabled="false"/>',
		 r'^Stopped: yes, .*Debugging\.cpp:41$', r'^Breakpoint: Debugging\.cpp:37 -> \d+ at( \$[0-9A-F]{6})+$', r'^Stopped: yes, .*Debugging\.cpp:37$'], [r'\?\?\?']),
	('debug-breakpoint-kinds' + P['SUFFIX'], MakeDebugging(P, 'line:37,line:39,line:72,edit:caret:39:1,command:Debug.DisableBreakpoint,edit:printglyphs,'
		'edit:caret:72:1,command:Debug.DisableBreakpoint,edit:printglyphs,start,stopped,settled,edit:printglyphs,stop'),
		#Breakpoints are drawn as Visual Studio's: a circle where one is bound, a diamond where one can't be (line 72, the
		#last #endif, has no code after it on either processor), filled while enabled and an outline while disabled; the
		#line stopped at has the arrow over its circle.
		[r'^Glyphs: 37\[circle\] 39\[circle outline\] 72\[diamond\]$', r'^Glyphs: 37\[circle\] 39\[circle outline\] 72\[diamond outline\]$',
		 r'^Glyphs: 37\[circle, arrow\] 39\[circle outline\] 72\[diamond outline\]$'], [r'\?\?\?']),
	('debug-data-breakpoint-disabled' + P['SUFFIX'], MakeDebugging(P, 'line:53,start,stopped,settled,open:Locals:cCounter,settled,databreak:Locals:cCounter/miCount,'
		'databreakenabled:Locals:cCounter/miCount,line:53,line:41,continue,stopped,settled,printstopped,frame:4,settled,open:Locals:cCounter,settled,'
		'databreakenabled:Locals:cCounter/miCount,continue,stopped,settled,printstopped'),
		#A data breakpoint disabled (its values window's Disable Data Breakpoint) isn't sent: the program runs past the
		#change to the line breakpoint after it; enabled again (from main's frame, whose local it is), the next change
		#stops it (CleanupPlan3 G15).
		[r'^Data breakpoint cCounter\.miCount: disabled$', r'^Stopped: yes, .*Debugging\.cpp:41$', r'^Data breakpoint cCounter\.miCount: enabled$',
		 r'^Stopped: yes, ' + P['ADDRESS'] + r', .*Debugging\.cpp:2[78]$'], [r'\?\?\?']),
	('debug-address-breakpoint' + P['SUFFIX'], MakeDebugging(P, 'bp:012345,printbreakpoints'),
		#A breakpoint by address (bp:, in hexadecimal) is the debugger's, apart from the source breakpoints.
		[r'^Address breakpoint: \$012345$'], [r'^Breakpoint: ']),
	('debug-restart' + P['SUFFIX'], MakeDebugging(P, 'line:37,start,stopped,settled,out,stopped,settled,printstopped,restart,stopped,settled,printstopped,stop'),
		#Restart from a stop after the breakpoint runs the program again from its start, to the breakpoint.
		[r'^Stopped: yes, .*Debugging\.cpp:39$', r'^Stopped: yes, .*Debugging\.cpp:37$', r'^Debug status: Stopped at a breakpoint'], [r'\?\?\?']),
	('debug-refused' + P['SUFFIX'], dict(MakeDebugging(P, 'start,ended,printstopped,printbuild'), DEBUG_VERSION='9999'),
		#An emulator that doesn't speak the debugger's protocol version refuses its hello: the session ends at once and
		#says why, in the status and the Build tab, and the emulator the IDE started is ended (they waited for each other
		#until the check timed out, the emulator left running).
		[r'^Debug status: The emulator refused the debugger: Protocol version not supported\.  The emulator and the IDE must be built from the same sources\.$',
		 r'^Debugger: The emulator refused the debugger: Protocol version not supported\.'], [r'ERROR']),
	('debug-call-stack' + P['SUFFIX'], MakeDebugging(P, 'line:37,start,stopped,settled,printstopped,printcallstack,print:Locals,stop'),
		#Stopped at a breakpoint: Call Stack's calls, Locals the innermost's parameters and locals.
		['^Stopped: yes, ' + P['ADDRESS'] + r', .*Debugging\.cpp:37$'] + DebugCallStack(P) +
		[r'^Locals:$', r'^pcCounter = ' + P['POINTER'] + r' \[CCounter\*\]$', r'^iDepth = 0 \[int\]$', r'^iBelow = 0 \[int\]$'], [r'\?\?\?', r' \*$']),
	('debug-tables-while-stopped' + P['SUFFIX'], MakeDebugging(P, 'line:37,start,stopped,settled,printlinetables,configuration:' + P['RELEASE'].replace('Release', 'Debug') +
		',printlinetables,printcallstack,stop,ended,printlinetables'),
		#The configuration chosen while stopped: its line tables are read once the session ends, not while the stop's
		#calls point into them (CleanupPlan3 H2).
		[r'^Line tables: read \d+, due no$', r'^Line tables: read \d+, due yes$'] + DebugCallStack(P) + [r'^Line tables: read \d+, due no$'], [r'\?\?\?']),
	('debug-build-while-stopped' + P['SUFFIX'], dict(MakeDebugging(P, 'line:37,start,stopped,settled,command:Build.Build,answered:1,printstopped,stop'), **{'DIALOG_ANSWER': 'Cancel'}),
		#Build while debugging asks whether to stop debugging first, as Visual Studio does; Cancel leaves it stopped
		#(CleanupPlan3 H2).
		[r'^Dialog \[Build\] answered Cancel$', '^Stopped: yes, ' + P['ADDRESS'] + r', .*Debugging\.cpp:37$'], [r'\?\?\?']),
	('debug-frames' + P['SUFFIX'], MakeDebugging(P, 'line:37,start,stopped,settled,frame:5,settled,printcallstack,print:Locals,open:Locals:cCounter,settled,print:Locals,'
		'frame:3,settled,print:Locals,print:Autos'),
		#A call chosen in Call Stack: its arrow, its locals, an object opened (an enum, a float); Autos of its line.
		[r'^Call Stack:$', r'^=> ' + P['MODULE'] + r'!Sum\(.*iDepth = 0\) Line 37$', r'^-> ' + P['MODULE'] + r'!main\(\) Line 53$',
		 r'^Locals:$', r'^cCounter = \{\.\.\.\} \[CCounter\]$', r'^iTotal = 0 \[int\]$',
		 r'^Locals:$', r'^cCounter = \{\.\.\.\} \[CCounter\]$', r'^  miCount = 0 \[int\]$', r'^  meColour = EC_Green \[EColour\]$', r'^  mfScale = 1\.5 \[float\]$',
		 r'^Locals:$', r'^pcCounter = ', r'^iDepth = 3 \[int\]$', r'^Autos:$', r'^iBelow = ', r'^pcCounter = ', r'^iDepth = 3 \[int\]$'], [r'\?\?\?']),
	('debug-watch' + P['SUFFIX'], dict(MakeDebugging(P, 'line:37,start,stopped,settled,watch:1:gaiValues,watch:1:gszName,watch:1:pcCounter->meColour,watch:1:gaiValues[iDepth + 2] + 1,'
		'watch:1:nope,watch:2:gfScale,settled,open:Watch1:gaiValues,settled,print:Watch1,print:Watch2,hex,settled,print:Locals,hex,'
		'set:Watch1:gaiValues/[3]:9,set:Watch1:gaiValues/[2]:x,settled,print:Watch1,printuserfile'), SAVE_LAYOUT='1'),
		#Watches typed in: values, an array opened, errors; Hexadecimal Display; a value written; kept in the .hcp65user.
		[r'^Watch1:$', r'^gaiValues = \{\.\.\.\} \[int\[4\]\]$', r'^  \[0\] = 3 \[int\]$', r'^  \[3\] = 1 \[int\]$', r'^gszName = ' + P['TEXT_POINTER'] + r' "Debugging" \[const char\*\]$',
		 r'^pcCounter->meColour = EC_Green \[EColour\]$', r'^gaiValues\[iDepth \+ 2\] \+ 1 = 5 \[int\]$', r'^nope = nope is undefined \[\]$', r'^ =  \[\]$',
		 r'^Watch2:$', r'^gfScale = 1\.5 \[float\]$', r'^Locals:$', r'^iDepth = ' + P['HEX_INT'] + r' \[int\]$', r'^Not written: gaiValues/\[2\] = x$',
		 r'^Watch1:$', r'^  \[3\] = 9 \[int\]$', r'<Watch Window="1" Expression="gaiValues"/>', r'<Watch Window="2" Expression="gfScale"/>'], [r'\?\?\?']),
	('debug-autos' + P['SUFFIX'], MakeDebugging(P, 'line:37,start,stopped,settled,out,stopped,settled,printstopped,printcallstack,print:Autos,over,stopped,settled,print:Locals'),
		#Stepped out: what Sum returned in Autos, with what its caller's line and the line before use; then a step over,
		#and the value it changed red.
		[r'^Stopped: yes, .*Debugging\.cpp:39$', r'^=> ' + P['MODULE'] + r'!Sum\(.*iDepth = 1\) Line 39$', r'^Autos:$', r'^Sum returned = 0 \[int\]$', r'^iBelow = 0 \[int\]$',
		 r'^pcCounter = ', r'^iDepth = 1 \[int\]$', r'^Locals:$', r'^iDepth = 1 \[int\]$'], [r'\?\?\?']),
	('debug-data-tip' + P['SUFFIX'], MakeDebugging(P, 'line:37,start,stopped,settled,datatip:40:18,settled,print:DataTip,open:DataTip:gaiValues,settled,print:DataTip,'
		'datatip:40:5,print:DataTip,datatip:31:1'),
		#The data tip of a name in the editor, opened; one of a member chain (pcCounter->Add's pcCounter); none on a keyword.
		[r'^DataTip:$', r'^gaiValues = \{\.\.\.\} \[int\[4\]\]$', r'^DataTip:$', r'^gaiValues = ', r'^  \[0\] = 3 \[int\]$', r'^  \[3\] = 1 \[int\]$',
		 r'^DataTip:$', r'^pcCounter = ' + P['POINTER'] + r' \[CCounter\*\]$', r'^No data tip at 31:1$'], []),
	('debug-data-tip-yields' + P['SUFFIX'], MakeDebugging(P, 'line:37,start,stopped,settled,edit:caret:40:18,command:View.QuickDocumentation,edit:printinfo,datatip:40:5,'
		'edit:key:escape,edit:printinfo,datatip:40:5,print:DataTip'),
		#The data tip yields to another popup, as a name's tool tip does: with Quick Documentation open the pointer
		#resting on a name shows none, and once it has gone, the tip (CleanupPlan3 G11, W12: it opened a second popup).
		[r'^Documentation: \[gaiValues\]$', r'^No data tip at 40:5$', r'^Documentation: none$', r'^DataTip:$', r'^pcCounter = '], []),
	('debug-quick-watch' + P['SUFFIX'], dict(MakeDebugging(P, 'line:37,start,stopped,settled,edit:caret:40:18,command:Debug.QuickWatch,answered:2,print:Watch1'), **{'DIALOG_ANSWER': 'Reevaluate|OK'}),
		#QuickWatch of the expression at the caret: Reevaluate shows it again; Add Watch (its OK) puts it in Watch 1.
		[r'^Dialog \[QuickWatch\] answered Reevaluate$', r'^Dialog \[QuickWatch\] answered OK$', r'^Watch1:$', r'^gaiValues = \{\.\.\.\} \[int\[4\]\]$'], []),
	('debug-data-breakpoint' + P['SUFFIX'], dict(MakeDebugging(P, 'line:53,start,stopped,settled,open:Locals:cCounter,settled,databreak:Locals:cCounter/miCount,databreak:Locals:iTotal,'
		'databreak:Locals:iTotal,line:53,continue,stopped,settled,printstopped,continue,stopped,settled,printstopped,databreak:Locals:nope'),
		**({'PREPARE': PrepareDebuggingWatchLog} if P is DEBUGGING_W65C816 else {})),
		#Break When Value Changes on a member (iTotal's put on and taken off again): it stops in CCounter::Add after the
		#store, saying what the value was and is, twice; a value that isn't shown can't be watched.
		#On the W65C816 the emulator writes its watch log (PrepareDebuggingWatchLog), for when a stop goes missing.
		[r'^Stopped: yes, ' + P['ADDRESS'] + r', .*Debugging\.cpp:2[78]$', r'^Debug status: Data breakpoint: cCounter\.miCount changed from 0 to 3 at ',
		 r'^Stopped: yes, ' + P['ADDRESS'] + r', .*Debugging\.cpp:2[78]$', r'^Debug status: Data breakpoint: cCounter\.miCount changed from 3 to 4 at ',
		 r'^No data breakpoint: nope$'], [r'iTotal changed', r'\?\?\?']),
	('debug-new-data-breakpoint' + P['SUFFIX'], dict(MakeDebugging(P, 'line:53,start,stopped,settled,command:Debug.NewDataBreakpoint,answered:1,line:53,continue,stopped,settled,printstopped'),
		**{'DIALOG_KEYS': 'type:cCounter.miCount', 'DIALOG_ANSWER': 'OK'}),
		#New Data Breakpoint on an expression's value, in the frame shown.
		[r'^Dialog \[New Data Breakpoint\] answered OK$', r'^Debug status: Data breakpoint: cCounter\.miCount changed from 0 to 3 at '], [r'\?\?\?']),
	('debug-inlined-step-out' + P['SUFFIX'], MakeDebugging(P, 'line:39,start,stopped,settled,printcallstack,line:39,out,stopped,settled,printstopped,printcallstack', P['RELEASE']),
		#Built optimised, stopped in Sum's first call, inlined into main (DebuggerFPlan.txt F2-5): Step Out leaves the
		#inlined call's code, its own call of Sum stepped over, back in main.
		[r'^Call Stack:$', r'^=> ' + P['MODULE'] + r'!Sum\(.*\) Line 39 \[inlined\]$', r'^   ' + P['MODULE'] + r'!main\(\) Line 53$',
		 r'^Stopped: yes, .*Debugging\.cpp:5[34]$', r'^Call Stack:$', r'^=> ' + P['MODULE'] + r'!main\(\) Line 5[34]$'], [r'\?\?\?']),
	('debug-inlined-step-over' + P['SUFFIX'], MakeDebugging(P, 'line:39,start,stopped,settled,line:39,over,stopped,settled,printstopped,over,stopped,settled,printstopped,printcallstack', P['RELEASE']),
		#Built optimised, stopped in Sum's first call, inlined into main: Step Over line 39, its call of Sum run to its end
		#(the recursion runs line 39 again: DebuggerFixesPlan.txt G2), then over line 40 with CCounter::Add inlined into
		#it (DebuggerFPlan.txt F2-5), to line 41 of the same inlined call: never in Add.
		[r'^Stopped: yes, .*Debugging\.cpp:40$', r'^Stopped: yes, .*Debugging\.cpp:41$', r'^Call Stack:$', r'^=> ' + P['MODULE'] + r'!Sum\(.*\) Line 41 \[inlined\]$',
		 r'^   ' + P['MODULE'] + r'!main\(\) Line 53$'],
		[r'\?\?\?', r'Debugging\.cpp:2[78]$']),
	('debug-inlined-at-call' + P['SUFFIX'], MakeDebugging(P, 'line:52,start,stopped,settled,line:52,over,stopped,settled,printstopped,printcallstack,over,stopped,settled,printstopped,printcallstack', P['RELEASE']),
		#Built optimised: line 53's only code is Sum's call, inlined.  Step Over from line 52 stops at the call, none of it
		#run, shown at line 53 in main (DebuggerFixesPlan.txt G5); Step Over again steps over the inlined call to line 54.
		[r'^Stopped: yes, .*Debugging\.cpp:53$', r'^Call Stack:$', r'^=> ' + P['MODULE'] + r'!main\(\) Line 53$',
		 r'^Stopped: yes, .*Debugging\.cpp:54$', r'^Call Stack:$', r'^=> ' + P['MODULE'] + r'!main\(\) Line 54$'], [r'\?\?\?', r'\[inlined\]']),
	('debug-inlined-step-into' + P['SUFFIX'], MakeDebugging(P, 'line:52,start,stopped,settled,line:52,over,stopped,settled,printstopped,into,stopped,settled,printstopped,printcallstack', P['RELEASE']),
		#Built optimised: stopped at Sum's inlined call (line 53), Step Into enters it without running anything (Visual
		#Studio's): Sum's row at its first line.
		[r'^Stopped: yes, ' + P['ADDRESS'] + r', .*Debugging\.cpp:53$', r'^Stopped: yes, ' + P['ADDRESS'] + r', .*Debugging\.cpp:3[5-9]$', r'^Call Stack:$',
		 r'^=> ' + P['MODULE'] + r'!Sum\(.*\) Line 3[5-9] \[inlined\]$', r'^   ' + P['MODULE'] + r'!main\(\) Line 53$'], [r'\?\?\?']),
	('debug-optimised' + P['SUFFIX'], MakeDebugging(P, 'line:39,start,stopped,settled,printcallstack,print:Locals,continue,stopped,settled,printcallstack,line:39,line:54,continue,stopped,settled,printstopped,print:Locals', P['RELEASE']),
		#Built optimised, Sum's first call inlined into main: it is a row of its own in the Call Stack (DebuggerFPlan.txt
		#F2), main's below it at the call, its parameters what the optimiser knows them to be (cCounter's address and 4,
		#DebuggerFixesPlan.txt G4).  The second stop is Sum(&cCounter, 3), called from the inlined Sum, its parameters
		#where their values are (F1).  Back in main, what stays in memory (the object whose address went to Sum) is shown,
		#and so is iTotal where the optimiser kept it: 3 + 1 + 4 + 1.
		[r'^Call Stack:$', r'^=> ' + P['MODULE'] + r'!Sum\(CCounter\* pcCounter = 0x[0-9a-f]+, int iDepth = 4\) Line 39 \[inlined\]$',
		 r'^   ' + P['MODULE'] + r'!main\(\) Line 53$', r'^   \[External Code\]$', r'^Locals:$', r'^pcCounter = 0x[0-9a-f]+ \[CCounter\*\]$', r'^iDepth = 4 \[int\]$',
		 r'^Call Stack:$', r'^=> ' + P['MODULE'] + r'!Sum\(CCounter\* pcCounter = 0x[0-9a-f]+, int iDepth = 3\) Line 39$',
		 r'^   ' + P['MODULE'] + r'!Sum\(CCounter\* pcCounter = 0x[0-9a-f]+, int iDepth = 4\) Line 39 \[inlined\]$', r'^   ' + P['MODULE'] + r'!main\(\) Line 53$',
		 r'^Stopped: yes, .*Debugging\.cpp:54$', r'^Locals:$', r'^cCounter = \{\.\.\.\} \[CCounter\]$', r'^iTotal = 9 \[int\]$'], [r'\?\?\?']),
	('profile' + P['SUFFIX'], MakeDebugging(P, 'line:37,printprofile:_main,command:Run.Profile,ended,printprofile:_main,printprofiler,profilersort:calls,printprofiler,'
	                                           'profilerjump:_main,edit:print,command:Run.Profile,ended,printprofile:_main,command:Run.ClearProfile,printprofile:_main,'
	                                           'printprofiler,printbuild'),
		#Profile runs the program in a profiled session, which takes no breakpoints (line 37's isn't stopped at) and ends
		#with the program, its counts added to the configuration's profile file beside the project: a second run adds to
		#it (main called twice), and Clear Profile deletes it (NextIDEWork.txt item 17, step 4).  Each Profile builds
		#first, so the Build tab has the build before the file it profiles into (question 16).  When a run ends the
		#Profiler shows the file: the functions most own cycles first (sorted by calls, Sum's 5 first), the call tree,
		#and the open file's lines' cycles in its gutter (line 39 calls Sum); a double click on main goes to its first
		#measured line (step 6: on the 65C64 its first statement's).  Cleared, the Profiler has nothing, and the gutter
		#no notes.
		[r'^Profile: none$', r'^Profile: \w+\.Debug-HCP65C(816|64)\.profile _main 1 calls, not recursive, some cycles$',
		 r'^Profiler: \w+\.Debug-HCP65C(816|64)\.profile \(shown\), sorted by Own Cycles$', r'^Function: main \d+ \d+ 1$',
		 r'^Call tree: +main \d+ \d+ 1$', r'^Call tree: +Sum \d+ \d+ \d+$', r'^Call tree: +CCounter::Add \d+ \d+ 4$', r'^Notes:.* 39=\d',
		 r'^Profiler: .*, sorted by Calls$', r'^Function: Sum \d+ \d+ 5$', r'^Function: CCounter::Add \d+ \d+ 4$', r'^Function: main \d+ \d+ 1$',
		 r'Debugging\.cpp.* line (4[5-9]|5[0-4]): ',
		 r'^Profile: \w+\.Debug-HCP65C(816|64)\.profile _main 2 calls, not recursive, some cycles$', r'^Status: Profile cleared: ', r'^Profile: none$',
		 r'^Profiler: none$', r'^Notes:$', r'build succeeded', r'Profiling into .*\.profile\.'], [r'^Stopped: yes', r'ERROR', r"can't profile"]),
	('profile-not-by-start' + P['SUFFIX'], MakeDebugging(P, ('command:Run.Start,ran,' if P['SUFFIX'] == '' else 'command:Run.Start,wait:3000,command:Run.Stop,ran,') +
	                                                        'printprofile:_main,line:37,start,stopped,settled,stop,ended,printprofile:_main'),
		#Start Without Debugging and Start Debugging write no profile.  The 65C64's emulator goes on after its program
		#stops, so its run is stopped.
		[r'^Profile: none$', r'^Profile: none$'], [r'^Profile: (?!none)']),
]


#TestBaseLib built for the W65C816 and run on the HCP65 (TestBaseLibOnHCP65Plan.txt T9): a copy of HCP65's
#TestBaseLibHCP65 beside it (HCP65/Tests/IDEChecks-<process>, so its paths up to CommonLibraries' TestBaseLib and
#libraries, HCP65's and the base card hold) with its own copy of TestBaseLib's main, which runs TestDate only, the
#smallest test; the other files are TestBaseLib's, where they are.  Its build, its card (TestHCP65Lib's SDCard.img, so
#TestHCP65Lib must have been run, with TESTBASE.EXE and the kernal put on it) and its shared run configuration,
#TestBaseLib HCP65 (INIT runs TESTBASE.EXE in place of the shell), are TestBaseLibHCP65's.
#
#The boot loader the run configuration loads is built for the check, as the kernal on the card is (the Kernal
#solution's): hcp65build builds a copy of Boot's solution beside it (HCP65/IDEChecks-Boot-<process>), and the run
#configuration loads that copy's Boot.rom.  Start Debugging and Start Without Debugging both load it over the
#emulator's own.  A Boot.rom left behind by a change to the kernal boots the newer kernal to a crash, and no program
#ever starts.  Boot's own solution's had been left behind that way when nothing built it, and so had TestHCP65Lib's
#Output/Boot.rom, which a run of its parts side by side (the sweep's) leaves as it was.  The copies are made just
#before a check that uses them, as they are folders in HCP65, and are gone when the run ends.
TESTBASELIB = os.path.join(ROOT, 'HCP65', 'Tests', 'TestBaseLibHCP65')
TESTBASELIB_MAIN = os.path.join(ROOT, 'CommonLibraries', 'Tests', 'TestBaseLib', 'TestBaseLib', 'TestBaseLib.cpp')
TESTBASELIB_COPY = os.path.join(os.path.dirname(TESTBASELIB), 'IDEChecks-%d' % os.getpid())
TESTBASELIB_RUN = os.path.join('.run', 'TestBaseLib HCP65.hcp65run')
TESTBASELIB_BOOT = '<Load File="..\\..\\Boot\\Output\\HCP65C816\\Release\\Boot.rom"'
TESTBASELIB_BOOT_COPY = os.path.join(ROOT, 'HCP65', 'IDEChecks-Boot-%d' % os.getpid())
TESTBASELIB_COPY_BOOT = '<Load File="..\\..\\%s\\Output\\HCP65C816\\Release\\Boot.rom"' % os.path.basename(TESTBASELIB_BOOT_COPY)
if os.name == 'nt':
	HCP65BUILD = os.path.join(HERE, '..', 'x64', 'Release', 'hcp65build.exe')
else:
	HCP65BUILD = os.path.join(ROOT, 'build', 'HCP65IDERelease', 'hcp65build')


def BuildTestBaseLibBoot():
	#The copy of Boot's solution built by hcp65build, as the kernal's is: its Boot.rom is the one the TestBaseLib copy's
	#run configuration loads.
	shutil.rmtree(TESTBASELIB_BOOT_COPY, True)
	atexit.register(shutil.rmtree, TESTBASELIB_BOOT_COPY, True)
	shutil.copytree(os.path.join(ROOT, 'HCP65', 'Boot'), TESTBASELIB_BOOT_COPY, ignore=shutil.ignore_patterns('Output', 'Listing'))
	cBuild = subprocess.run([HCP65BUILD, os.path.join(TESTBASELIB_BOOT_COPY, 'HCP65Boot.sln'), '-config', 'Release|HCP65C816'],
							stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True)
	if cBuild.returncode != 0:
		raise Exception('hcp65build could not build the copy of Boot\'s solution:\n' + cBuild.stdout)


def PrepareTestBaseLib():
	shutil.rmtree(TESTBASELIB_COPY, True)
	atexit.register(shutil.rmtree, TESTBASELIB_COPY, True)
	shutil.copytree(TESTBASELIB, TESTBASELIB_COPY, ignore=shutil.ignore_patterns('Output', 'Listing', '*.hcp65user', '*.layout.user', '*.hcp65workspace'))
	szText = open(TESTBASELIB_MAIN, newline='').read()
	szBegin = '\tTEST_PART_BEGIN("TestBaseLib");\n'
	iStart = szText.index(szBegin) + len(szBegin)
	iEnd = szText.index('\n}\n', iStart) + 1
	szProject = os.path.join(TESTBASELIB_COPY, 'TestBaseLibHCP65')
	open(os.path.join(szProject, 'TestBaseLib.cpp'), 'w', newline='').write(szText[:iStart] + '\tTEST_PART(TestDate());\n\tNumberInit();\n' + szText[iEnd:])
	szVcxproj = os.path.join(szProject, 'TestBaseLibHCP65.vcxproj')
	szText = open(szVcxproj, newline='', encoding='utf-8-sig').read()
	szItem = '<ClCompile Include="..\\..\\..\\..\\CommonLibraries\\Tests\\TestBaseLib\\TestBaseLib\\TestBaseLib.cpp" />'
	if szItem not in szText:
		raise Exception(szVcxproj + ' has no ' + szItem)
	open(szVcxproj, 'w', newline='', encoding='utf-8-sig').write(szText.replace(szItem, '<ClCompile Include="TestBaseLib.cpp" />'))
	szRun = os.path.join(TESTBASELIB_COPY, TESTBASELIB_RUN)
	szText = open(szRun, newline='', encoding='utf-8').read()
	if TESTBASELIB_BOOT not in szText:
		raise Exception(szRun + ' has no ' + TESTBASELIB_BOOT)
	open(szRun, 'w', newline='', encoding='utf-8').write(szText.replace(TESTBASELIB_BOOT, TESTBASELIB_COPY_BOOT))
	BuildTestBaseLibBoot()


def MakeTestBaseLib(szDebug):
	#A run of the TestDate copy with the IDE's script szDebug, after choosing TestBaseLib HCP65 and building it.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	return {'PREPARE': PrepareTestBaseLib, 'SOLUTION': os.path.join(TESTBASELIB_COPY, 'TestBaseLibHCP65.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml'),
			'OPEN': 'TestDate.cpp', 'EMULATOR': REFERENCE_EMULATOR, 'DEBUG': 'configuration:TestBaseLib HCP65,command:Build.Build,built,' + szDebug}


def KernalSeldomLine():
	#The line of KernalCallProgram's first test of the call: the kernal's seldom code (OS3.SYS), which every program
	#call runs (its first statement, the copy, is compiled with its failure's line).
	aszLines = open(os.path.join(KERNAL, 'KernalProcess.cpp'), newline='').read().split('\n')
	iStart = next(i for i, szLine in enumerate(aszLines) if szLine.startswith('extern "C" uint16 KernalCallProgram('))
	return next(i for i in range(iStart, len(aszLines)) if 'sCall.uiCall == KERNAL_PROGRAM_CALL_NEXT' in aszLines[i]) + 1


KERNAL_SELDOM_LINE = KernalSeldomLine()


CHECKS = [
	('debug-kernal-seldom', {
		#A breakpoint in the kernal's seldom code (HCP65's Kernal/HCP65CleanupPlan1.txt L11), in the ModPlay workspace:
		#ModPlay Release's card has the OS.SYS the kernal's solution builds, and the build writes OS3.SYS's line table
		#beside it.  It is a module's (AddSeldomLineTable, and the card's Lines on OS3.SYS, read once: three tables with
		#modplay.exe's and OS.SYS's, four with the boot loader's once running), its breakpoint at an offset in it until
		#the kernal says where it put OS3.SYS, before any program runs, and then there, in a high bank of main memory;
		#the first program call stops there.  OS2.SYS and OS3.SYS are put on the card with OS.SYS (AddImageCardFiles).
		#It runs in the user's ModPlay workspace, so it deletes the breakpoints the user's .hcp65user files gave it first
		#(one of theirs would stop the run before this one); a scripted run never writes those files back.
		'OPEN': 'KernalProcess.cpp', 'EMULATOR': REFERENCE_EMULATOR,
		'DEBUG': 'command:Debug.DeleteBreakpoints,configuration:Release|HCP65C816,command:Build.Build,built,printbuild,line:%d,printbreakpoints,start,stopped,settled,printstopped,printbreakpoints,printlinetables,stop,ended,printbuild' % KERNAL_SELDOM_LINE},
		[r"Wrote its seldom code's debug info to .*OS3\.SYS\.debug", r'build succeeded',
		 r'^Breakpoint: KernalProcess\.cpp:%d -> %d at \$00[0-9A-F]{4}$' % (KERNAL_SELDOM_LINE, KERNAL_SELDOM_LINE),
		 r'^Stopped: yes, \$[4-9A-F][0-9A-F]:[0-9A-F]{4}, .*KernalProcess\.cpp:%d$' % KERNAL_SELDOM_LINE,
		 r'^Breakpoint: KernalProcess\.cpp:%d -> %d at \$[4-9A-F][0-9A-F]{5}$' % (KERNAL_SELDOM_LINE, KERNAL_SELDOM_LINE), r'^Line tables: read 4, due no$',
		 r'^Copied .*OS\.SYS onto .* as \\OS\\OS\.SYS\.$', r'^Copied .*OS2\.SYS onto .* as \\OS\\OS2\.SYS\.$', r'^Copied .*OS3\.SYS onto .* as \\OS\\OS3\.SYS\.$'],
		[r'build failed', r'\?\?\?']),
	('debug-dialog', {
		'OPEN': 'Kernal.cpp', 'DIALOG_ANSWER': 'Cancel', 'DEBUG': 'clickmenu:Debug/New Breakpoint at Address...,answered:1,printtabs'},
		[r'^Tabs: .*>Kernal\.cpp'], [r'not found', r'disabled']),
	('breakpoint', dict(MakeNavigationCopy(), **{
		#On a copy of the navigation checks' project, as it writes the breakpoint beside the solution.
		'OPEN': 'Shapes.cpp', 'DEBUG': 'line:12,buildtab,printtabs'}),
		[r'^Tabs: .*>Shapes\.cpp'], []),
] + DebuggingChecks(DEBUGGING_W65C816) + DebuggingChecks(DEBUGGING_65C64) + [
	('debug-sft-default-emulator', MakeDebuggingSFT('line:11,start,stopped,settled,printstopped,printcallstack,print:Locals,printbuild,stop'),
		#A ROM for the SFT board, its configuration Debug|SFT65C816 and no run configuration naming a tool, is debugged
		#in the SFT emulator, the platform's own (SFT65/TargetPlan.txt step 3): it stops at the breakpoint in Square,
		#called from main, with its locals; the Build tab says which emulator was started, and where.
		[r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*DebuggingSFT\.cpp:11$', r'^=> debugging\.rom!Square\(int iValue = 1\) Line 11$',
		 r'^   debugging\.rom!main\(\) Line 23$', r'^iValue = 1 \[int\]$', r'^iSquare = 1 \[int\]$', r'^Debugging: .*SFTEmulatorRef(\.exe)? ',
		 r'^In: .*SFT-Emulator.SFTEmulator$', r'^Loaded 524288 bytes at \$000000 from .*debugging\.rom\.$'],
		[r'\?\?\?', r'HCP65Emulator', r'No tool is set']),
	('run-sft-image', MakeDebuggingSFT('command:Run.Start,wait:3000,printrun,command:Run.Stop,ran,printrun'),
		#Start Without Debugging gives the SFT emulator the built ROM as Start Debugging does: the emulator is started on
		#a debug channel, holding before its first instruction, the ROM loaded over it and the emulator reset running and
		#let go.  It runs on, the Run tab's, until Stop Running ends it.  Without the load it ran its own default ROM.
		[r'^Run: running ', r'^Running: .*SFTEmulatorRef(\.exe)? --debug-shm HCP65IDE\S+ --debug-wait$', r'^Loaded 524288 bytes at \$000000 from .*debugging\.rom\.$',
		 r'^Run: not running ', r'^Exited with code '],
		[r'\?\?\?', r'HCP65Emulator', r"couldn't be loaded", r'refused', r'closed the connection', r'was running before']),
	('debug-sft-new-project', dict(MakeNewProject('SFT board program', 'Waves', 'command:Build.Build,built,edit:open:Waves.cpp,line:54,start,stopped,settled,'
	                                          'printstopped,printcallstack,print:Locals,stop,printbuild'), **{'SFT_EMULATOR': SFT_EMULATOR}),
		#SFT65's Board template made as Waves by New Project (SFT65/TargetPlan.txt step 7): the paths to SFT65/SFTBoard, its
		#props, CommonLibraries and Libc65 written again from where it is made; it builds waves.rom in Debug|SFT65C816,
		#which F5 loads into the platform's emulator and stops in main, at the first frame's drawing.
		[r'^Dialog \[New Project\] answered OK$', r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*[/\\]Waves[/\\]Waves[/\\]Waves\.cpp:54$',
		 r'^=> waves\.rom!main\(\) Line 54$', r'^uiPage = 1 \[unsigned int\]$', r'^uiShift = 0 \[unsigned int\]$', r'^Debugging: .*SFTEmulatorRef(\.exe)? ',
		 r'^Loaded 524288 bytes at \$000000 from .*Waves[/\\]Waves[/\\]Output[/\\]SFT65C816[/\\]Debug[/\\]waves\.rom\.$'],
		[r'ERROR', r'build failed', r'\?\?\?', r'Stripes', r'stripes']),
	('debug-malformed-step', MakeDebugging(DEBUGGING_W65C816, 'frame:1:2,print:Locals:x,waitdelay:nope,printbreakpoints'),
		#A window's step with the wrong parts says so and is passed over (CleanupPlan3 A10, question 13: before debugging
		#it waited for a stop that never came), as a delay waitdelay: doesn't know does (CleanupPlan2 K3).
		[r"^Debug script: \[1:2\] isn't frame:<n>$", r"^Debug script: \[Locals:x\] isn't print:<window>$",
		 r"^Debug script: \[nope\] isn't waitdelay:<tip\|caretusages\|userfile\|recent\|navigation\|bookmarks\|doubleclick\|recolour\|edits>$"], []),
	('debug-settled', MakeDebugging(DEBUGGING_W65C816, 'line:37,start,stopped,settled,print:Locals,printcallstack,stop'),
		#settled waits, after a stop, until the windows have every value they read (the memory they asked for has come),
		#so Locals and the Call Stack are printed whole however long the emulator takes to answer (CleanupPlan2 K3: a
		#fixed wait:1500 did that, on a good day).
		[r'^Locals:$', r'^pcCounter = 0x00[0-9a-f]{4} \[CCounter\*\]$', r'^iDepth = 0 \[int\]$', r'^Call Stack:$',
		 r'^   debugging\.exe!main\(\) Line 53$'], [r'\?\?\?', r' \*$']),
	('profile-build-fails', dict(MakeBrokenKernel(), **{'DEBUG': 'command:Run.Profile,ended,printbuild'}),
		#Profile builds first, as IntelliJ IDEA's does, and runs nothing when the build fails (NextIDEWork.txt item 17
		#question 16): the Build tab has the errors and no profile.
		[r'giMissing', r'build failed'], [r'Profiling into', r'^Stopped: yes', r'Started']),
	('debug-coprocessor', dict(MakeNewProject('Coprocessor program', 'Cubes', 'command:Build.Build,built,edit:open:Cubes.cpp,line:29,start,stopped,settled,printstopped,printprocessors,'
	                                      'printcallstack,print:Locals,printmenus,over,stopped,settled,printstopped,printprocessors,processor:0,settled,printprocessors,'
	                                      'printstopped,processor:2,settled,printprocessors,printmenus,stop,ended,printbuild'), **{'EMULATOR': REFERENCE_EMULATOR}),
		#A coprocessor program debugged (HCP65's CoprocessorPlan.txt D5), on the emulator's Coprocessor machine, in a
		#project New Project makes of HCP65's Coprocessor template, as Cubes (NewProjectPlan.txt step 6): its card is
		#made from the template's base, with the kernal, COPROC.DRV, host.exe and cubes.cop put on it.  host.exe loads
		#cubes.cop on coprocessor 0 (COPROC.DRV tells the debugger, which binds Cubes.cpp's breakpoint in its space
		#before it runs).  The stop is coprocessor 0's, in its loop: its line, Processors (it chosen, coprocessor 1
		#idle), its Call Stack and Locals (the first value); Step Over steps its line, to the loop's increment; Main
		#chosen in Processors, the windows show the CPU where it is; idle coprocessor 1 chosen, the steps are greyed
		#(Q22).  Debug's optimiser moves line 29's address of aiValues out of the loop, marked with the loop's line
		#(NewProjectPlan.txt Q13), so the breakpoint stops only in the loop.
		[r'^Dialog \[New Project\] answered OK$', r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*[/\\]Cubes[/\\]Cubes[/\\]Cubes\.cpp:29$',
		 r'^Processors:$', r'^   Main: ', r'^=> Coprocessor 0: \\cubes\.cop, cubes\.cop!main Line 29$', r'^   Coprocessor 1: \(idle\)$',
		 r'^Call Stack:$', r'^=> cubes\.cop!main\(\) Line 29$', r'^Locals:$', r'^i = 0 \[unsigned int\]$',
		 r'^Menu Debug: .*Step Into \[F11\], Step Over \[F10\], Step Out \[Shift\+F11\], ',
		 r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*Cubes\.cpp:27$',
		 r'^=> Main: ', r'^   Coprocessor 0: \\cubes\.cop, cubes\.cop!main Line 27$',
		 r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*:\d+$', r'^=> Coprocessor 1: \(idle\)$',
		 r'^Menu Debug: .*Step Into \[F11\]\(disabled\), Step Over \[F10\]\(disabled\), Step Out \[Shift\+F11\]\(disabled\), ',
		 r'^Copied .*[/\\]cubes\.cop onto .*[/\\]Host\.img as \\cubes\.cop\.$', r'^Coprocessor 0 runs \\cubes\.cop\.$'],
		[r'ERROR', r'\?\?\?', r"can't be chosen", r'[Ss]quares']),
	('debug-coprocessors-two', dict(MakeNewProject('Coprocessor program', 'Cubes', 'edit:open:Host.cpp,edit:replacefile:'
	                                + os.path.join(HERE, 'Input', 'Coprocessors', 'TwoHost.cpp') + ','
	                                'command:File.SaveAll,command:Build.Build,built,line:81,edit:open:Cubes.cpp,line:31,start,stopped,settled,'
	                                'printstopped,printprocessors,print:Locals,continue,stopped,settled,printstopped,printprocessors,'
	                                'print:Locals,continue,stopped,settled,printstopped,print:Locals,stop,ended,printbuild'), **{'EMULATOR': REFERENCE_EMULATOR}),
		#A breakpoint in a coprocessor program that two coprocessors run at once (Input/Coprocessors/TwoHost.cpp: cubes.cop
		#on the first board's coprocessors 0 and 1, each given half the values, both started before either is waited
		#for).  Cubes.cpp's breakpoint is bound in each coprocessor's space as it is given the program, so it stops each
		#once, at its job's end: coprocessor 0 first (started first), then, continued, coprocessor 1, each chosen in
		#Processors with its own Locals (its loop done, i = 32, half the values).  Continued, the host stops at
		#its end (Host.cpp's line 81), its checks passed.
		#Coprocessor 1 is given the program coprocessor 0 already runs, so no table is loaded then: the breakpoints are
		#sent again all the same (CIDEDebugger::FindCoprocessorTables), else coprocessor 1 never stopped.
		[r'^Dialog \[New Project\] answered OK$',
		 r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*[/\\]Cubes[/\\]Cubes[/\\]Cubes\.cpp:31$',
		 r'^Processors:$', r'^=> Coprocessor 0: \\cubes\.cop, cubes\.cop!main Line 31$', r'^Locals:$', r'^i = 32 \[unsigned int\]$',
		 r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*[/\\]Cubes[/\\]Cubes[/\\]Cubes\.cpp:31$',
		 r'^Processors:$', r'^   Coprocessor 0: \\cubes\.cop, ', r'^=> Coprocessor 1: \\cubes\.cop, cubes\.cop!main Line 31$',
		 r'^Locals:$', r'^i = 32 \[unsigned int\]$',
		 r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*[/\\]Cubes[/\\]Host[/\\]Host\.cpp:81$', r'^iResult = 0 \[int\]$',
		 r'^Coprocessor 0 runs \\cubes\.cop\.$', r'^Coprocessor 1 runs \\cubes\.cop\.$'],
		[r'ERROR', r'\?\?\?', r'[Ss]quares', r'replacefile:']),
	('debug-coprocessor-data-breakpoint', dict(MakeNewProject('Coprocessor program', 'Cubes', 'command:Build.Build,built,edit:open:Cubes.cpp,line:29,start,stopped,settled,'
	                                      'command:Debug.NewDataBreakpoint,answered:2,line:29,continue,stopped,settled,printstopped,printprocessors,'
	                                      'continue,stopped,settled,printstopped,stop,ended'),
	                                      **{'EMULATOR': REFERENCE_EMULATOR, 'DIALOG_KEYS': '|type:CoprocJob.aiValues[0]'}),
		#A data breakpoint in a coprocessor's memory (HCP65's Kernal/CoprocessorDebugPlan.txt D4): stopped in Cubes'
		#loop on coprocessor 0, New Data Breakpoint on the job block's first value puts it in that coprocessor's space
		#(Q1); with the line's breakpoint gone the machine runs until coprocessor 0 writes it, the stop its.  The int32
		#is stored a half at a time: the low half's stop says it changed from -20 (read as the breakpoint was made,
		#though nothing showed it: the user, 2026-12-10) to -65136 (-20's high half and 400's low), the high half's to
		#400.
		[r'^Dialog \[New Project\] answered OK$', r'^Dialog \[New Data Breakpoint\] answered OK$',
		 r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*[/\\]Cubes\.cpp:29$',
		 r'^Debug status: Data breakpoint: CoprocJob\.aiValues\[0\] changed from -20 to -65136 on Coprocessor 0 at ', r'^=> Coprocessor 0: \\cubes\.cop, ',
		 r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*[/\\]Cubes\.cpp:(2[79]|30)$',
		 r'^Debug status: Data breakpoint: CoprocJob\.aiValues\[0\] changed from -65136 to 400 on Coprocessor 0 at '],
		[r'ERROR', r'\?\?\?', r'[Ss]quares']),
	('profile-coprocessor', dict(MakeNewProject('Coprocessor program', 'Cubes', 'command:Run.Profile,ended,printprofiler,profilerchoose:1,printprofiler,printbuild'),
	                             **{'EMULATOR': REFERENCE_EMULATOR}),
		#Profile counts the host and the coprocessor program it loads, each into its own project's profile file (HCP65's
		#Kernal/CoprocessorDebugPlan.txt P3, Q2): cubes.cop is counted on the coprocessor given it, from its stop, and
		#its counts asked for when the host's process ends.  The Profiler's box has both, the host's first and shown;
		#chosen, Cubes' has its job's functions (P4, Q3): one job finished.
		[r'^Dialog \[New Project\] answered OK$', r'^Profiler: Host\.Debug-HCP65C816\.profile \(shown\), sorted by Own Cycles$',
		 r'^Profiles: Host\.Debug-HCP65C816\.profile\(chosen\) Cubes\.Debug-HCP65C816\.profile$', r'^Function: main \d+ \d+ 1$',
		 r'^Profiler: Cubes\.Debug-HCP65C816\.profile \(shown\), sorted by Own Cycles$',
		 r'^Profiles: Host\.Debug-HCP65C816\.profile Cubes\.Debug-HCP65C816\.profile\(chosen\)$', r'^Function: CoprocFinishJob \d+ \d+ 1$',
		 r'Profiling into .*Host\.Debug-HCP65C816\.profile, .*Cubes\.Debug-HCP65C816\.profile\.$', r'^Profiling \\cubes\.cop on Coprocessor 0\.$',
		 r'^Profile written: .*Host\.Debug-HCP65C816\.profile, .*Cubes\.Debug-HCP65C816\.profile\.$'],
		[r'ERROR', r"can't profile", r"isn't profiled", r'[Ss]quares', r'nothing was written']),
	('profile-coprocessor-reloaded', dict(MakeNewProject('Coprocessor program', 'Cubes', 'edit:open:Host.cpp,edit:replace:61|cCoprocessor.Kill();|cCoprocessor.Kill(); },'
	                                      'edit:replace:24|uiCount = CUBES_COUNT;|for (int iRun = 0; iRun < 2; iRun++) { uiCount = CUBES_COUNT;,'
	                                      'command:File.SaveAll,command:Run.Profile,ended,profilerchoose:1,printprofiler,printbuild'),
	                                      **{'EMULATOR': REFERENCE_EMULATOR}),
		#The host made to run its job twice, closing cubes.cop between: the coprocessor's count ends when it is idle and
		#another starts when it is given the program again (protocol 15, the user's ruling 2026-12-10), under a free ID;
		#both are added to Cubes' profile, so its job's functions were called twice, and the host's checks pass.  The
		#host ends as its coprocessor goes idle, so which of the two is said first depends on the tick they are read in.
		[r'^Dialog \[New Project\] answered OK$', r'^Profiler: Cubes\.Debug-HCP65C816\.profile \(shown\), sorted by Own Cycles$',
		 r'^Function: CoprocFinishJob \d+ \d+ 2$', r'^Profiling \\cubes\.cop on Coprocessor 0\.$', r'^\\cubes\.cop on Coprocessor 0 is counted until here\.$',
		 r'^Profiling \\cubes\.cop on Coprocessor 0\.$', r'^\\cubes\.cop on Coprocessor 0 is counted until here\.$', r"^The profile's counts came\.$",
		 r'^Profile written: .*Host\.Debug-HCP65C816\.profile, .*Cubes\.Debug-HCP65C816\.profile\.$'],
		[r'ERROR', r"can't profile", r'Not profiling', r'nothing was written', r'no more programs', r'exit code (?!0\))']),
	('profile-coprocessors-two', dict(MakeNewProject('Coprocessor program', 'Cubes', 'edit:open:Host.cpp,edit:replacefile:'
	                                  + os.path.join(HERE, 'Input', 'Coprocessors', 'TwoHost.cpp') + ','
	                                  'command:File.SaveAll,command:Run.Profile,ended,profilerchoose:1,printprofiler,printbuild'),
	                                  **{'EMULATOR': REFERENCE_EMULATOR}),
		#The host made to use two coprocessors at once (Input/Coprocessors/TwoHost.cpp): cubes.cop on the first board's
		#coprocessors 0 and 1, each given half the values, both started before either is waited for.  Each is counted
		#under its own ID (protocol 14), both counts added to Cubes' profile, so its job's functions were called twice,
		#once on each; the host's checks pass.
		[r'^Dialog \[New Project\] answered OK$', r'^Profiler: Cubes\.Debug-HCP65C816\.profile \(shown\), sorted by Own Cycles$',
		 r'^Function: CoprocFinishJob \d+ \d+ 2$', r'^Coprocessor 0 runs \\cubes\.cop\.$', r'^Coprocessor 1 runs \\cubes\.cop\.$',
		 r'^Profiling \\cubes\.cop on Coprocessor 1\.$', r'exit code 0\)', r'^The counts of \\cubes\.cop on Coprocessor [01] came\.$',
		 r'^The counts of \\cubes\.cop on Coprocessor [01] came\.$',
		 r'^Profile written: .*Host\.Debug-HCP65C816\.profile, .*Cubes\.Debug-HCP65C816\.profile\.$'],
		[r'ERROR', r"can't profile", r'Not profiling', r'nothing was written', r'no more programs', r'replacefile:']),
	('profile-driver', {'SOLUTION': os.path.join(DEBUGGING_DRIVER, 'DebuggingDriver.sln'), 'RECENT': os.path.join(tempfile.mkdtemp(prefix='IDEChecks-'), 'Recent.xml'),
	                    'EMULATOR': REFERENCE_EMULATOR, 'PREPARE': PrepareDebuggingDriver,
	                    'DEBUG': 'command:Run.Profile,profiling,wait:1000,command:Debug.Stop,ended,printprofile:_KernalCreateDriver,printprofiler,printbuild'},
		#A driver is profiled where the kernal loaded it, in kernel mode, under whatever the run configuration runs (the
		#boot card's boottest.exe here), until Stop Debugging (NextIDEWork.txt item 17 question 18): the Sound board's,
		#built from HCP65's sources onto a copy of the boot card.  Its map is at its link's addresses and its line table
		#from its start; both are moved to where the kernal put it, so its entry is counted, called once.  Only its own
		#code is counted: the kernal's round it isn't its runtime.
		[r'^Profile: \w+\.Release-HCP65C816\.profile _KernalCreateDriver 1 calls, not recursive, some cycles$',
		 r'^Function: KernalCreateDriver \d+ \d+ 1$', r'build succeeded', r'Profiling into .*DebuggingDriver\.Release-HCP65C816\.profile\.',
		 r'^Module \\OS\\Drivers\\SOUND\.DRV at ', r'^Profiling \\OS\\Drivers\\SOUND\.DRV where it was loaded\.$', r'^Profile written: '],
		[r'^Stopped: yes', r'ERROR', r"can't profile", r'nothing to profile', r'Profiling from the start']),
	('debug-threads', {'SOLUTION': os.path.join(DEBUGGING_THREADS, 'DebuggingThreads.sln'), 'RECENT': os.path.join(tempfile.mkdtemp(prefix='IDEChecks-'), 'Recent.xml'),
	                   'OPEN': 'Threads.cpp', 'BUILD': '1', 'EMULATOR': REFERENCE_EMULATOR, 'PREPARE': PrepareDebuggingThreads,
	                   'DEBUG': 'built,line:40,start,stopped,settled,printstopped,printthreads,printcallstack,thread:0,settled,printthreads,printcallstack,'
	                            'print:Locals,thread:2,settled,printthreads,printcallstack,stop,ended'},
		#A program of three threads stopped at a breakpoint in main (HCP65's Kernal/ThreadsPlan.txt F1): Threads has a row
		#each, by ID (the counter, the sleeper, main: IDs are given from $FF down), main running and chosen, the sleeper
		#asleep or woken, the counter ready (preempted in its loop).  The counter chosen (row 0), Call Stack and Locals
		#are its, from the registers the kernal saved for it (its argument, &guiCount, read in its program's memory), and
		#its stack ends at its entry, as main's does (HCP65/User's UserThreadStart has no records past its call); main
		#chosen again (row 2), they are main's.
		[r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*Threads\.cpp:40$',
		 r'^Threads:$', r'^   \$F[0-9A-F] Ready: threads\.exe!Counter Line 2[3-5]$', r'^   \$F[0-9A-F] (Waiting|Ready): ',
		 r'^=> \$F[0-9A-F] Running: threads\.exe!main Line 40$', r'^=> threads\.exe!main\(\) Line 40$',
		 r'^=> \$F[0-9A-F] Ready: threads\.exe!Counter Line 2[3-5]$', r'^   \$F[0-9A-F] Running: threads\.exe!main Line 40$',
		 r'^=> threads\.exe!Counter\(void\* pvArgument = 0x01[0-9a-f]{4}\) Line 2[3-5]$', r'^   \[External Code\]$',
		 r'^Locals:$', r'^pvArgument = 0x01[0-9a-f]{4} \[void\*\]$',
		 r'^=> \$F[0-9A-F] Running: threads\.exe!main Line 40$', r'^=> threads\.exe!main\(\) Line 40$'],
		[r'ERROR', r'\?\?\?', r"can't be chosen", r'UserThreadStart']),
	('debug-no-session', MakeDebugging(DEBUGGING_W65C816, 'stopped,settled,line:37,start,stopped,stop,stopped'),
		#stopped and settled with no session, before one is started and after it is stopped, say so and end at once:
		#they waited for the checks' time limit (CleanupPlan2 K6, question 23).  Started, stopped waits for the
		#breakpoint.
		[r'^Script step stopped: no debugging session$', r'^Script step settled: no debugging session$',
		 r'^Script step stopped: no debugging session$'], [r'^Script step start']),
	('debug-break', MakeDebugging(DEBUGGING_W65C816, 'start,wait:2500,break,printstopped,stop'),
		#Break All while running stops where it is: after the program, in the kernal, which has no source (the W65C816's
		#only: the 65C64's session ends with its program, so there is nothing running to break) (CleanupPlan3 A10).
		[r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, :0$', r'^Debug status: Broke in at '], []),
	('breakpoint-enable-actions', {
		#A breakpoint is disabled and enabled without being removed, as IntelliJ's: Alt+Enter on its line offers
		#Disable Breakpoint (then Enable Breakpoint), and Alt+click on it in the gutter does the same; an Alt+click on
		#a line with none puts one there, as a click does (CleanupPlan3 G15).
		'SOLUTION': NAVIGATION, 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'command:Debug.ToggleBreakpoint,edit:contextactions,command:Debug.DisableBreakpoint,printbreakpoints,edit:contextactions,'
		         'edit:glyphclick:12:alt,printbreakpoints,edit:glyphclick:12:alt,printbreakpoints,edit:glyphclick:14:alt,printbreakpoints'},
		[r'^Context actions:.* Disable Breakpoint$', r'^Breakpoint: Shapes\.cpp:12 -> 0 at \(disabled\)$', r'^Context actions:.* Enable Breakpoint$',
		 r'^Breakpoint: Shapes\.cpp:12 -> 0 at$', r'^Breakpoint: Shapes\.cpp:12 -> 0 at \(disabled\)$', r'^Breakpoint: Shapes\.cpp:14 -> 0 at$'], [r'ERROR']),
	('breakpoints-window-hidden', {
		#While the Breakpoints window can't be seen its list isn't made, so the selected breakpoint's preview isn't given
		#to the edits thread (held back here, so it would still be busy with it), which the editors' edits wait for.
		#Shown, it has its list and its preview.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:5', 'EDITS_DELAY': '3000',
		'DEBUG': 'editsdone,command:Debug.ToggleBreakpoint,wait:300,printedits,clickmenu:Debug/Windows/Breakpoints,wait:300,printedits,printresults:breakpoints'},
		[r'^Edits thread: idle$', r'^Edits thread: busy$', r'^Breakpoints  1$', r'^    \[x\] 12: '], []),
	('breakpoints-window', {
		#Debug > Windows > Breakpoints lists the breakpoints as the Bookmarks tool window lists bookmarks: the source
		#ones by file with their lines (with no program built none has code yet, so each "will not be hit"), then those
		#at addresses.  A row's check box is ticked while its breakpoint is enabled: space disables it; Delete takes it
		#away; with none left the window says how to set one.
		'SOLUTION': NAVIGATION, 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'command:Debug.ToggleBreakpoint,edit:caret:16:1,command:Debug.ToggleBreakpoint,bp:1234,clickmenu:Debug/Windows/Breakpoints,printresults:breakpoints,'
		         'resultsselect:breakpoints:2,edit:tap:Space,printbreakpoints,printresults:breakpoints,resultsselect:breakpoints:5,edit:tap:Space,printbreakpoints,'
		         'resultsmenu:breakpoints,edit:tap:Escape,resultsselect:breakpoints:3,edit:tap:Delete,printbreakpoints,printresults:breakpoints,'
		         'resultsselect:breakpoints:2,edit:tap:Delete,resultsselect:breakpoints:2,edit:tap:Delete,printbreakpoints,resultsempty:breakpoints'},
		[r'^Breakpoints  3$', r'^  Shapes\.cpp  2$', r'^    \[x\] 12: return 3 \* miRadius \* miRadius;  will not be hit$',
		 r'^    \[x\] 16: void CSquare::Draw\(void\)  will not be hit$', r'^  Addresses  1$', r'^    \[x\] \$001234$',
		 r'^Breakpoint: Shapes\.cpp:12 -> 0 at \(disabled\)$', r'^Breakpoint: Shapes\.cpp:16 -> 0 at$', r'^Address breakpoint: \$001234$',
		 r'^    \[ \] 12: return 3 \* miRadius \* miRadius;  will not be hit$', r'^    \[x\] 16: void CSquare::Draw\(void\)  will not be hit$',
		 r'^Address breakpoint: \$001234 \(disabled\)$', r'^Menu Results: Jump to Source \[F4\], Copy \[Ctrl\+C\], .*Delete Breakpoint \[Delete\]$',
		 r'^Breakpoint: Shapes\.cpp:12 -> 0 at \(disabled\)$', r'^Address breakpoint: \$001234 \(disabled\)$', r'^Source breakpoints: 1$',
		 r'^Breakpoints  2$', r'^    \[ \] \$001234$', r'^Source breakpoints: 0$', r'^Results empty: Toggle a breakpoint with F9$'],
		[r'ERROR', r'Shapes\.cpp:16 -> 0 at \(disabled\)', r'Delete Breakpoint \[Delete\]\(disabled\)']),
	('breakpoints-follow-edits', {
		#A source breakpoint stays on its statement as the file is edited: lines put in above it move it down; its line
		#taken out takes it away, and undoing that puts it back; its line joined to the one above (Backspace at its
		#start) takes it up with it (CleanupPlan3 G16, question 16: it kept its line number).
		'SOLUTION': NAVIGATION, 'OPEN': 'Shapes.cpp', 'CARET': '12:5',
		'DEBUG': 'command:Debug.ToggleBreakpoint,printbreakpoints,edit:caret:3:1,edit:key:enter,edit:key:enter,printbreakpoints,'
		         'edit:caret:14:1,edit:selectto:15:1,edit:key:backspace,printbreakpoints,edit:undo,printbreakpoints,edit:caret:14:1,edit:key:backspace,printbreakpoints'},
		[r'^Breakpoint: Shapes\.cpp:12 -> 0 at$', r'^Source breakpoints: 1$', r'^Breakpoint: Shapes\.cpp:14 -> 0 at$', r'^Source breakpoints: 1$',
		 r'^Source breakpoints: 0$', r'^Breakpoint: Shapes\.cpp:14 -> 0 at$', r'^Source breakpoints: 1$', r'^Breakpoint: Shapes\.cpp:13 -> 0 at$',
		 r'^Source breakpoints: 1$'], [r'ERROR']),
	('testbaselib-run', MakeTestBaseLib('command:Run.Start,ran,printrun'),
		#Start Without Debugging runs it to its end in the emulator: the Run tab shows the test's results and the totals,
		#and INIT exits with TESTBASE.EXE's code, which ends the emulator (--exit-when-done).
		[r'^Run: not running \[Run\]$', r'TestDate\.cpp -+$', r'^Total Failed: 0$', r'^Exited with code 0\.$'], [r'ERROR', r'Total Failed: [1-9]']),
	('testbaselib-breakpoint', MakeTestBaseLib('line:198,start,stopped,settled,printstopped,printcallstack,stop'),
		#A breakpoint in a test stops TESTBASE.EXE there, though INIT started it, not the debugger: the call stack is the
		#test's and its callers', to TestBaseLibMain.  main has no row: its call of that, the last thing it does, is a jump.
		[r'^Stopped: yes, \$[0-9A-F]{2}:[0-9A-F]{4}, .*TestDate\.cpp:198$', r'^Call Stack:$', r'(?i)^=> testbase\.exe!TestDate\(\) Line 198$',
		 r'(?i)^   testbase\.exe!TestBaseLibCalls\(\) Line \d+$', r'(?i)^   testbase\.exe!TestBaseLibMain\(.*\) Line \d+$'], [r'\?\?\?']),
]
