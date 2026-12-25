#The IDE checks of the index served to Claude Code: hcp65mcp, the program Claude Code starts, is run beside the IDE as
#Claude Code runs it and asked for the index's tools (Docs/ide/design/code-model.md).
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs.
import json, os, subprocess, sys
from IDEChecks import *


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
	#"Call <n> <tool>" (or "Refused <n> <tool>") and the text.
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
		for i, (szTool, asArguments) in enumerate(aCalls):
			szText, bError = cServer.Call(szTool, asArguments)
			aszLines.append('%s %d %s' % ('Refused' if bError else 'Call', i + 1, szTool))
			aszLines += Shown(szText, szFolder).split('\n')
		cServer.Close()
	return Beside


def IndexCheck(szSolution, aCalls, asMore={}, bTools=False):
	#The IDE with szSolution open and indexed, and the calls made of it.
	return dict({'SOLUTION': szSolution, 'WAIT_INDEX': '1', 'DEBUG': 'printtabs,indexcalls:%d' % len(aCalls), 'BESIDE': Calls(szSolution, aCalls, bTools)}, **asMore)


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
