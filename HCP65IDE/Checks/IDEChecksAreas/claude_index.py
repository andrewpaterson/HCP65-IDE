#The IDE checks of the index served to Claude Code: hcp65mcp, the program Claude Code starts, is run beside the IDE as
#Claude Code runs it and asked for the index's tools (Docs/ide/design/code-model.md).
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs.
import json, os, subprocess, sys, time
from IDEChecks import *
from .building import MakeAnalysisCopy


#What the script prints once the index is made, for the calls to wait for.
READY = r'^Tabs:'


class ToolServer:
	#hcp65mcp run in szFolder, spoken to in lines as Claude Code speaks to it.
	def __init__(self, cRun, szFolder, asEnv={}):
		szProgram = os.path.join(os.path.dirname(os.path.abspath(cRun.szExecutable)), 'hcp65mcp.exe' if os.name == 'nt' else 'hcp65mcp')
		self.cProcess = subprocess.Popen([szProgram], cwd=szFolder, env=dict(cRun.asEnv, **asEnv), stdin=subprocess.PIPE, stdout=subprocess.PIPE)
		self.iId = 0
		self.Ask('initialize', {'protocolVersion': '2025-11-25', 'capabilities': {}, 'clientInfo': {'name': 'IDEChecks', 'version': '1'}})
		self.Say({'method': 'notifications/initialized'})

	def Say(self, asMessage):
		self.cProcess.stdin.write((json.dumps(dict(asMessage, jsonrpc='2.0')) + '\n').encode())
		self.cProcess.stdin.flush()

	def Ask(self, szMethod, asParameters={}):
		self.iId += 1
		self.Say({'id': self.iId, 'method': szMethod, 'params': asParameters})
		asAnswer = json.loads(self.cProcess.stdout.readline())
		assert asAnswer['id'] == self.iId
		return asAnswer['result']

	def Call(self, szTool, asArguments):
		#The answer's text, and whether it is an error.
		asResult = self.Ask('tools/call', {'name': szTool, 'arguments': asArguments})
		return asResult['content'][0]['text'], asResult.get('isError', False)

	def Close(self):
		self.cProcess.stdin.close()
		self.cProcess.wait()


def ReadServerFiles(cRun):
	#What the files of the IDEs serving their index say.
	szFolder = cRun.asEnv['HCP65_IDE_INDEX_FOLDER']
	asFiles = []
	for szFile in os.listdir(szFolder):
		if szFile.endswith('.json'):
			with open(os.path.join(szFolder, szFile)) as cFile:
				asFiles.append(json.load(cFile))
	return asFiles


def Shown(szText, szFolder):
	#A text as the checks expect it: the solution's folder as <solution>, with '/' between folders.
	return szText.replace(os.path.realpath(szFolder), '<solution>').replace('\\', '/').rstrip('\n')


def Calls(szSolution, aCalls, bTools=False):
	#A BESIDE that makes the calls, each a tool and its arguments, once the index is made and prints their answers:
	#"Call <n> <tool>" (or "Refused <n> <tool>") and the text.  A function in place of a call is called with the
	#solution's folder.
	szFolder = os.path.dirname(szSolution)
	def Beside(cRun, aszLines, aszSecrets):
		if not cRun.WaitForLine(READY):
			return
		for asFile in ReadServerFiles(cRun):
			aszSecrets += [asFile['token']]
			aszLines.append('Index file: %s, %s' % (asFile['workspace'], ', '.join(os.path.basename(szRoot) for szRoot in asFile['roots'])))
			aszLines.append('Index file read by others: %s' % any(os.stat(os.path.join(cRun.asEnv['HCP65_IDE_INDEX_FOLDER'], szFile)).st_mode & 0o077
																  for szFile in os.listdir(cRun.asEnv['HCP65_IDE_INDEX_FOLDER'])))
		cServer = ToolServer(cRun, szFolder)
		if bTools:
			aszLines.append('Tools: ' + ', '.join(asTool['name'] for asTool in cServer.Ask('tools/list')['tools']))
		iCall = 0
		for cCall in aCalls:
			if callable(cCall):
				cCall(szFolder)
				continue
			iCall += 1
			szText, bError = cServer.Call(*cCall)
			aszLines.append('%s %d %s' % ('Refused' if bError else 'Call', iCall, cCall[0]))
			aszLines += Shown(szText, szFolder).split('\n')
		cServer.Close()
	return Beside


def IndexCheck(szSolution, aCalls, asMore={}, bTools=False):
	#The IDE with szSolution open and indexed, and the calls made of it.
	return dict({'SOLUTION': szSolution, 'WAIT_INDEX': '1', 'DEBUG': 'printtabs,indexcalls:%d' % sum(not callable(cCall) for cCall in aCalls), 'BESIDE': Calls(szSolution, aCalls, bTools)}, **asMore)


#Overloads (one calling the other), a macro, a local and the same name in two namespaces.
NAMES_KERNEL = ('#define LIMIT 4\n'
				'class CLamp { public: void Set(int i); void Set(char* sz); };\n'
				'void CLamp::Set(int i) { int iLevel = i; iLevel += LIMIT; }\n'
				'void CLamp::Set(char* sz) { Set(sz[0]); }\n'
				'namespace Red { int Shine(void) { return LIMIT; } }\n'
				'namespace Blue { int Shine(void) { return Red::Shine(); } }\n'
				'int main(void) { CLamp cLamp; cLamp.Set(Blue::Shine()); return 0; }\n')


def Rewrite(szName, szOld, szNew):
	#A step that changes a file of the solution's folder on the disk, as Claude's own edit does.
	def Write(szFolder):
		szFile = os.path.join(szFolder, szName)
		with open(szFile, newline='') as cFile:
			szText = cFile.read()
		assert szOld in szText
		with open(szFile, 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew, 1))
	return Write


def KernelCheck(asKernel, aCalls):
	#The calls made of a copy of the test solution (MakeUsagesKernel).
	return IndexCheck(asKernel['SOLUTION'], aCalls, asKernel)


def MakeDescribedCopy():
	#A copy of the documentation checks' project whose class has a description beside its header, which names its design page.
	asCopy = MakeInputCopy('Documentation')
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	with open(os.path.join(szFolder, 'Gauge.md'), 'w') as cFile:
		cFile.write('# CGauge\n\nShows one value.\n')
	with open(os.path.join(szFolder, 'Gauge.h')) as cFile:
		szText = cFile.read()
	assert '//Its machine reads it each tick.' in szText
	with open(os.path.join(szFolder, 'Gauge.h'), 'w') as cFile:
		cFile.write(szText.replace('//Its machine reads it each tick.', '//Design page: Docs/gauges.md'))
	return asCopy


#MakeDescribedCopy's, made once for the check that uses it.
DESCRIBED = MakeDescribedCopy()


CHECKS = [
	('index-definition-at', IndexCheck(NAVIGATION, [
		#hcp65mcp run as Claude Code runs it, in the solution's folder: it lists the six tools.  find_definition asked of
		#a line gives what the line declares (Draw, and what it overrides), a name on it, a local's too, everything named on
		#one that declares nothing, and a class.  The IDE's file says the solution and its repository, only its user can
		#read it, and it goes when the IDE ends.
		('find_definition', {'at': 'Shapes.cpp:4'}),
		('find_definition', {'at': 'Navigation/Main.cpp:23', 'symbol': 'cSquare'}),
		('find_definition', {'at': os.path.join(os.path.dirname(NAVIGATION), 'Main.cpp') + ':12'}),
		('find_definition', {'at': 'Shape.h:6'})], bTools=True),
		[r'^Index file: Navigation, HCP65-IDE$', r'^Index file read by others: False$',
		 r'^Tools: find_symbol, find_definition, find_usages, find_pages, find_hierarchy, find_callers$',
		 r'^Call 1 find_definition$', r'^Workspace Navigation\.$', r'^CCircle::Draw\(\), function$', r'^<solution>/Shapes\.cpp$',
		 r'^  4: definition: void CCircle::Draw\(void\)$', r'^<solution>/Shapes\.h$', r'^  12: declaration: void Draw\(void\) override;$', r'^It overrides:$',
		 r'^<solution>/Shape\.cpp$', r'^  11: CShape::Draw\(\): void CShape::Draw\(void\)$',
		 r'^Call 2 find_definition$', r'^cSquare, variable$', r'^  20: declaration: CRoundedSquare cSquare;$',
		 r'^Call 3 find_definition$', r'^pcShape, parameter$', r'^CShape::Draw\(\), function$', r'^  14: declaration: virtual void Draw\(void\);$',
		 r'^Call 4 find_definition$', r'^CShape, class$', r'^  6: definition: class CShape$',
		 r'^Index files left: 0$'],
		[r'^Refused']),
	('index-definition-refused', IndexCheck(NAVIGATION, [
		#What a call can't be answered for is said, the workspace's name still first: a name that isn't on the line, a line
		#with none, a file no solution has, something that isn't a file and a line, and nothing asked for.
		('find_definition', {'at': 'Shapes.h:25', 'symbol': 'CShape'}),
		('find_definition', {'at': 'Shapes.cpp:5'}),
		('find_definition', {'at': 'Nowhere.cpp:5'}),
		('find_definition', {'at': 'Shapes.cpp'}),
		('find_definition', {})]),
		[r'^Refused 1 find_definition$', r'^Workspace Navigation\.$', r"^CShape isn't named on the line Shapes\.h:25\.$",
		 r'^Refused 2 find_definition$', r'^The index has no symbol named on the line Shapes\.cpp:5\.$',
		 r'^Refused 3 find_definition$', r'^The open solutions have no file called Nowhere\.cpp\.$',
		 r'^Refused 4 find_definition$', r'^"at" is a file and a line, "BaseLib/Chars\.cpp:120", not Shapes\.cpp\.$',
		 r'^Refused 5 find_definition$', r'^Say which symbol: '],
		[r'^Call ']),
	('index-definition-named', KernelCheck(MakeUsagesKernel(NAMES_KERNEL), [
		#find_definition by name: each overload, the one with the parameters given, a macro, a name that is two things
		#(listed, to choose from) and one of them, and a name the index doesn't have.
		('find_definition', {'symbol': 'CLamp::Set'}),
		('find_definition', {'symbol': 'CLamp::Set(char *)'}),
		('find_definition', {'symbol': 'LIMIT'}),
		('find_definition', {'symbol': 'Shine'}),
		('find_definition', {'symbol': 'Blue::Shine'}),
		('find_definition', {'symbol': 'CLamp::Dim'})]),
		[r'^Call 1 find_definition$', r'^CLamp::Set\(int\), function$', r'^  3: definition: void CLamp::Set\(int i\)', r'^CLamp::Set\(char\*\), function$', r'^  4: definition: void CLamp::Set\(char\* sz\)',
		 r'^Call 2 find_definition$', r'^CLamp::Set\(char\*\), function$', r'^  4: definition: ',
		 r'^Call 3 find_definition$', r'^LIMIT, macro$', r'^  1: definition: #define LIMIT 4$',
		 r'^Call 4 find_definition$', r'^Shine is several things\. Ask for one by its name here, or with "at", its file and line:$',
		 r'^Red::Shine\(\), function: <solution>/Kernel\.cpp:5$', r'^Blue::Shine\(\), function: <solution>/Kernel\.cpp:6$',
		 r'^Call 5 find_definition$', r'^Blue::Shine\(\), function$', r'^  6: definition: namespace Blue',
		 r'^Refused 6 find_definition$', r'^The index has no symbol called CLamp::Dim\. find_symbol finds one by part of its name\.$'],
		[]),
	('index-usages', KernelCheck(MakeUsagesKernel(NAMES_KERNEL), [
		#find_usages: a function's overloads together, each use with the one it is of; a macro's; a local's by where it
		#is, and only those that write it; a folder with none of them, and a kind there isn't.
		('find_usages', {'symbol': 'CLamp::Set'}),
		('find_usages', {'symbol': 'LIMIT'}),
		('find_usages', {'at': 'Kernel.cpp:3', 'symbol': 'iLevel', 'kind': 'write'}),
		('find_usages', {'symbol': 'Red::Shine', 'folder': 'Kernel/Other'}),
		('find_usages', {'symbol': 'LIMIT', 'kind': 'write, calls'})]),
		[r'^Call 1 find_usages$', r'^CLamp::Set\(int\), function$', r'^CLamp::Set\(char\*\), function$', r'^2 uses\.$', r'^<solution>/Kernel\.cpp$',
		 r'^  4: CLamp::Set\(char\*\) call CLamp::Set\(int\): void CLamp::Set\(char\* sz\)', r'^  7: main\(\) call CLamp::Set\(int\): int main',
		 r'^Call 2 find_usages$', r'^LIMIT, macro$', r'^2 uses\.$', r'^  3: .*macro use: void CLamp', r'^  5: .*macro use: namespace Red',
		 r'^Call 3 find_usages$', r'^iLevel, variable$', r'^\d uses?, 1 of them of kind write\.$', r'^  3: CLamp::Set\(int\) write: ',
		 r'^Call 4 find_usages$', r'^Red::Shine\(\), function$', r'^1 use, 0 of them under Kernel/Other\.$',
		 r'^Refused 5 find_usages$', r'^There is no kind of use called calls\. The tool\'s "kind" lists them\.$'],
		[]),
	('index-usages-overrides', IndexCheck(NAVIGATION, [
		#A virtual function's uses are its overriders' and those of what it overrides too, and the answer says so.
		('find_usages', {'symbol': 'CSquare::Draw'})]),
		[r'^CSquare::Draw\(\), function$', r'^With what overrides it and what it overrides: .*CShape::Draw\(\)', r'^4 uses\.$',
		 r'^<solution>/Main\.cpp$', r'^  12: DrawAll\(CShape\*, ?CCircle\*\) call CShape::Draw\(\): pcShape->Draw\(\);$', r'^  13: DrawAll\(CShape\*, ?CCircle\*\) call CCircle::Draw\(\): ',
		 r'^<solution>/Shape\.cpp$', r'^  20: ', r'^<solution>/Shapes\.cpp$', r'^  29: CRoundedSquare::Draw\(\) call CSquare::Draw\(\): CSquare::Draw\(\);$'],
		[r'^Cut']),
	('index-usages-many', KernelCheck(MakeUsagesKernel('int F(void) { return 1; }\n', {'Many/A.cpp': ManyUsages('A', 150), 'Many/More/B.cpp': ManyUsages('B', 53)}), [
		#More than 200 uses: the first 200, how many there are and how many each folder has.  With a folder, its own.
		('find_usages', {'symbol': 'F'}),
		('find_usages', {'symbol': 'F', 'folder': 'Many/More'})]),
		[r'^Call 1 find_usages$', r'^203 uses\.$', r'^<solution>/Many/A\.cpp$', r'^  151: A149\(\) call: ', r'^<solution>/Many/More/B\.cpp$', r'^  51: B49\(\) call: ',
		 r'^Cut: 200 of 203 are listed\. Narrow it with "folder" or "kind"\.$', r'^How many are in each folder:$', r'^  150: <solution>/Many/$', r'^  53: <solution>/Many/More/$',
		 r'^Call 2 find_usages$', r'^203 uses, 53 of them under Many/More\.$', r'^  54: B52\(\) call: '],
		[]),
	('index-symbol', KernelCheck(MakeUsagesKernel('void AlphaBetaKept(void) { }\n' + ''.join('int AlphaBeta%d;\n' % i for i in range(52)) + 'class CLampHolder { public: int miLevel; void Take(void); };\n'), [
		#find_symbol: the names that match as Go to Symbol matches, the best first and no more than 50; a scope and a
		#name; and none.
		('find_symbol', {'pattern': 'alphabeta'}),
		('find_symbol', {'pattern': 'CLH::mil'}),
		('find_symbol', {'pattern': 'Nowhere'})]),
		[r'^Call 1 find_symbol$', r'^AlphaBeta\d, variable: <solution>/Kernel\.cpp:\d+$', r'^Cut: 50 of 53 are listed\. Give more of the name\.$',
		 r'^Call 2 find_symbol$', r'^CLampHolder::miLevel, field: <solution>/Kernel\.cpp:54$',
		 r'^Refused 3 find_symbol$', r"^No symbol in the open solutions' files has a name that matches Nowhere\.$"],
		[r'^CLampHolder::Take']),
	('index-pages', IndexCheck(DESCRIBED['SOLUTION'], [
		#find_pages: the places in the pages that name a class or a member, the description beside its header and the
		#design page the header names; and a function no page names.
		('find_pages', {'symbol': 'CGauge'}),
		('find_pages', {'symbol': 'CGauge::SetValue'}),
		('find_pages', {'symbol': 'ClampGauge'})], DESCRIBED),
		[r'^Call 1 find_pages$', r'^CGauge, class$', r'^Its description: <solution>/Gauge\.md$', r'^Its design page: <solution>/Docs/gauges\.md$', r'^3 places in the pages name it\.$',
		 r'^<solution>/Docs/dials\.md$', r"^  5: documentation: Its needle is the \[`CGauge`\]'s value\.$", r'^<solution>/Docs/gauges\.md$', r'^  3: documentation: ', r'^  5: documentation: ',
		 r'^Call 2 find_pages$', r'^CGauge::SetValue\(int\), function$', r'^Its description: <solution>/Gauge\.md$', r'^1 place in the pages names it\.$', r'^  3: documentation: ',
		 r'^Call 3 find_pages$', r'^0 places in the pages name it\.$'],
		[]),
	('index-hierarchy', IndexCheck(NAVIGATION, [
		#find_hierarchy: a class's bases and what derives from it, each under the class next to it; a virtual function's
		#overridden and overriders; and what has none.
		('find_hierarchy', {'symbol': 'CShape'}),
		('find_hierarchy', {'symbol': 'CRoundedSquare'}),
		('find_hierarchy', {'symbol': 'CSquare::Draw'}),
		('find_hierarchy', {'symbol': 'CShape::Move'}),
		('find_hierarchy', {'symbol': 'CShape::miX'})]),
		[r'^Call 1 find_hierarchy$', r'^CShape, class$', r'^Its bases: none\.$', r'^Derived from it:$', r'^  CCircle: <solution>/Shapes\.h:6$', r'^  CSquare: <solution>/Shapes\.h:17$', r'^    CRoundedSquare: <solution>/Shapes\.h:28$',
		 r'^Call 2 find_hierarchy$', r'^Its bases:$', r'^  CSquare: <solution>/Shapes\.h:17$', r'^    CShape: <solution>/Shape\.h:6$', r'^Derived from it: none\.$',
		 r'^Call 3 find_hierarchy$', r'^It overrides:$', r'^  11: CShape::Draw\(\): ', r'^Overridden by:$', r'^  27: CRoundedSquare::Draw\(\): void CRoundedSquare::Draw\(void\)$',
		 r'^Call 4 find_hierarchy$', r'^CShape::Move\(int, int\), function$', r'^Nothing overrides it\.$',
		 r'^Call 5 find_hierarchy$', r'^Only classes and member functions have a hierarchy\.$'],
		[]),
	('index-callers', IndexCheck(NAVIGATION, [
		#find_callers: a virtual function's callers and those of what it overrides, which may land in it, but not one that
		#names its class; what a function calls; and a symbol that isn't a function.
		('find_callers', {'symbol': 'CSquare::Draw'}),
		('find_callers', {'symbol': 'CShape::Init'}),
		('find_callers', {'symbol': 'main', 'callees': True}),
		('find_callers', {'symbol': 'CShape'})]),
		[r'^Call 1 find_callers$', r'^CSquare::Draw\(\), function$', r'^Functions that call it: 1\.$', r'^  CRoundedSquare::Draw\(\): <solution>/Shapes\.cpp:27, calls it on line 29$',
		 r'^Functions that call CShape::Draw\(\), which it overrides: 2\.$', r'^  .*: <solution>/', r'^  .*: <solution>/',
		 r'^Call 2 find_callers$', r'^Functions that call it: 1\.$', r'^  main\(\): <solution>/Main\.cpp:17, calls it on lines 22, 23$',
		 r'^Call 3 find_callers$', r'^Functions it calls: 3\.$', r'^  CShape::Init\(int, int\): <solution>/Shape\.cpp:4, called on lines 22, 23$',
		 r'^Refused 4 find_callers$', r'^Only a function is called: find_usages gives the uses of anything else\.$'],
		[]),
	('index-live-edit', dict(IndexCheck(NAVIGATION, [('find_usages', {'symbol': 'main'})]), **{
		#An edit in the editor that isn't saved, made just before the call, is in the answer, which says the lines are
		#the editor's.  The file on the disk has no use of it.
		'OPEN': 'Main.cpp', 'DEBUG': 'edit:caret:24:2,edit:type:main(); ,printtabs,indexcalls:1'}),
		[r'^Call 1 find_usages$', r'^1 use\.$', r'^  24: main\(\) call: main\(\); DrawAll',
		 r"^Not saved in the IDE, so the lines above are the editor's and not the file's: <solution>/Main\.cpp$"],
		[r'^Changed, and not in the index']),
	('index-live-disk', (lambda asCopy: dict(IndexCheck(asCopy['SOLUTION'], [
		#A file changed on the disk just before a call is indexed again before it is answered; a call after nothing
		#has changed says nothing of it.
		('find_usages', {'symbol': 'CShape::Move'}),
		Rewrite('Shapes.cpp', '\tMove(0, 0);', '\tMove(0, 0); Move(1, 1);\n\tMove(2, 2);'),
		('find_usages', {'symbol': 'CShape::Move'})], asCopy), **{'DEBUG': 'compareexternal,printtabs,indexcalls:2'}))(MakeNavigationCopy()),
		[r'^Call 1 find_usages$', r'^1 use\.$', r'^Call 2 find_usages$', r'^2 uses\.$', r'^  7: CCircle::Draw\(\) call: Move\(2, 2\);$'],
		[r'^Not saved', r'^Changed, and', r'^Files changed']),
	('index-live-late', dict(IndexCheck(NAVIGATION, [('find_usages', {'symbol': 'main'})]), **{
		#An edit that takes longer than a call waits to be indexed: the answer comes without it and says so.
		'OPEN': 'Main.cpp', 'EDITS_DELAY': '6000', 'DEBUG': 'edit:caret:24:2,edit:type:main(); ,printtabs,indexcalls:1'}),
		[r'^0 uses\.$', r'^Changed, and not in the index yet as they are now: <solution>/Main\.cpp$'],
		[r'^1 use']),
	('index-live-indexing', (lambda asCopy: dict(IndexCheck(asCopy['SOLUTION'], [
		#A call while the workspace is being indexed is answered with what there is and says how far it is.  A file
		#changed on the disk meanwhile, already read, is indexed again after.
		Rewrite('Shapes.cpp', '\tMove(0, 0);', '\tMove(0, 0);\n\tMove(2, 2);'),
		('find_symbol', {'pattern': 'CCircle'}),
		lambda szFolder: time.sleep(2.5),
		('find_usages', {'symbol': 'CShape::Move'})], asCopy),
		**{'WAIT_INDEX': None, 'INDEXING_DELAY': '5000', 'DEBUG': 'compareexternal,printtabs,indexcalls:2'}))(MakeNavigationCopy()),
		[r'^Refused 1 find_symbol$', r'^Changed, and not in the index yet as they are now: <solution>/Shapes\.cpp$', r"^Indexing: 0 of \d+ files\. This may not be everything, and edits since it began aren't in it\.$",
		 r'^Call 2 find_usages$', r'^2 uses\.$', r'^  7: CCircle::Draw\(\) call: Move\(2, 2\);$'],
		[]),
	('index-live-analysing', (lambda asCopy: dict(IndexCheck(asCopy['SOLUTION'], [
		#While Analyse Solution runs nothing is indexed: a file changed on the disk stops nothing (no dialog waits for the
		#run) and the answer says what it hasn't got.
		Rewrite('Copied.cpp', '\n', '\n\n'),
		('find_symbol', {'pattern': 'Unused'})], asCopy),
		**{'ANALYSIS_DELAY': '6000', 'DEBUG': 'compareexternal,command:Build.Analyse,printtabs,indexcalls:1,printanalysis,analysed'}))(MakeAnalysisCopy()),
		[r'^Analysis: running', r'^Call 1 find_symbol$', r'^Unused\(', r'^Changed, and not in the index yet as they are now: <solution>/Copied\.cpp$',
		 r'^Analyse Solution is running in the IDE: they are indexed once it ends\.$'],
		[r'^Dialog ', r'^Indexing: ']),
	('index-live-dialog', dict(IndexCheck(NAVIGATION, [
		#With a dialog open the IDE takes no calls: after ten seconds hcp65mcp says it is busy.  (The dialog is the one
		#that waits for Analyse Solution, whose run waits longer than that.)
		lambda szFolder: time.sleep(1),
		('find_symbol', {'pattern': 'CCircle'})]), **{
		'OPEN': 'Main.cpp', 'ANALYSIS_DELAY': '13000', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Build.Analyse,edit:caret:24:2,edit:type:main(); ,printtabs,edit:renamable,analysed'}),
		[r'^Dialog \[Analyse Solution\] answered OK$', r"^Refused 1 find_symbol$", r"^The IDE \(Navigation\) is open but didn't answer in 10 seconds: it is busy, or has a dialog open\. Ask again later\."],
		[]),
	('index-serve-setting', {
		#Settings' Claude page's "Serve the index to Claude Code" unticked: the IDE stops listening and its file goes, and
		#the settings keep it.  Ticked by default.
		'SOLUTION': NAVIGATION, 'SETTINGS': MakeSettingsFile(), 'CLAUDE_EDITS': 'serve:false', 'DIALOG_ANSWER': 'OK', 'BESIDE': lambda cRun, aszLines, aszSecrets: None,
		'DEBUG': 'wait:100,printindexserver,clickmenu:File/Settings...,answered:1,wait:100,printindexserver,printsettings'},
		[r'^Index served: yes, file: yes$', r'^Dialog \[Settings\] answered OK$', r'^Index served: no, file: no$', r'<ClaudeIndex Serve="false"/>', r'^Index files left: 0$'], []),
	('index-serve-scripted', {
		#A scripted run without a folder of its own for the file doesn't listen, and writes none: the checks run many
		#IDEs side by side as the user.
		'SOLUTION': NAVIGATION, 'INDEX_FOLDER': None, 'DEBUG': 'wait:100,printindexserver'},
		[r'^Index served: no, file: no$'], [r'^Index served: yes']),
]
