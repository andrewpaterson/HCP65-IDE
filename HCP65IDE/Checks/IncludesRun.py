#!/usr/bin/env python3
#Optimise #includes over all the repositories, and the checks that it changed nothing but the #includes
#(IncludesPlan.txt G1; the run of 2026-12-08 that found the faults the plan puts right).
#
#  IncludesRun.py snapshot <dir>               each repository's HEAD in <dir>/src (to be optimised) and <dir>/base
#  IncludesRun.py solution <dir>               <dir>/src/All.hcp65workspace: the solutions, opened together in
#                                              Release|GCC-x64, each with its own folder and .hcp65solution
#  IncludesRun.py files <dir>                  <dir>/files.txt, the files IncludeHygiene says have an #include to
#                                              go, and <dir>/symbols.txt, the symbol table (hcp65index)
#  IncludesRun.py optimise <dir> [-timeout S]  a scripted run of HCP65IDERef over the workspace: each of files.txt
#                                              opened and its #includes optimised, a header's change checked in all
#                                              its units, what it did in <dir>/optimise.txt
#  IncludesRun.py build <dir> <tree> [proj]    every native CMake project of the tree (src or base), or those named
#                                              (CommonLibraries/Tests/TestBaseLib), built Release x64 into
#                                              <dir>/build-<tree>; each one's errors counted
#  IncludesRun.py syntax <dir> <tree>          every file of build-<tree>'s compile_commands.json compiled syntax
#                                              only, its errors in <dir>/syntax-<tree>.txt (diff the two)
#  IncludesRun.py mingw <dir> <tree>           CommonLibraries' libraries compiled for Windows with MinGW, syntax
#                                              only, as its CLAUDE.md says, in <dir>/mingw-<tree>.txt (diff the two)
#  IncludesRun.py code <dir>                   each file compiled (-O0) in src and in base and its code compared:
#                                              taking an #include nothing uses away changes no code; those that
#                                              differ in <dir>/code.txt
#  IncludesRun.py why <dir> <file>...          for files code.txt lists: the functions whose code differs
#  IncludesRun.py repair <dir> <errors>        for each error naming something undeclared, the #include Optimise
#                                              took away that reached its header put back (syntax-src.txt's)
#  IncludesRun.py test <dir> <tree>            ctest in each of build-<tree>'s suites (not the 65 suites)
#  IncludesRun.py merge <dir> <from>           the files an earlier run (<from>) optimised, 3-way merged into a
#                                              fresh snapshot's src (<dir>, after snapshot): those merged in
#                                              <dir>/merged.txt, those left out and why in <dir>/left.txt
#  IncludesRun.py merge <dir> <from> -checkouts  the same files (merged.txt's, less -skip's) merged into the
#                                              checkouts, but one with uncommitted changes there (IncludesPlan H10)
#
#In that order (merge in place of files and optimise, to bring an earlier run's work up to HEAD).  <dir> is a private
#build folder (../build/includesRun, say: a snapshot's builds take about 9 GB).  The IDE is HCP65IDERef and hcp65index from ../build/HCP65IDERelease, or -exe and -index.  Then the changed files go back
#into the checkouts with a 3-way merge, a commit per repository.
import argparse, collections, concurrent.futures, glob, html, json, os, re, shlex, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
REPOSITORIES = ['CommonLibraries', 'HCP65', 'HCP65-IDE', 'LogiCim', 'HCP65-Sculpt', 'SFT65']
JOBS = 12
#The solutions the workspace opens, from a tree's folder: the IDE's first, the startup solution.
SOLUTIONS = ['HCP65-IDE/HCP65IDE/HCP65IDE.sln', 'CommonLibraries/Tests/*/*.sln', 'CommonLibraries/Tools/*/*.sln',
			 'HCP65/HCP65-Emulator/HCP65Emulator.sln', 'HCP65/HCP65-Tester/HCP65Tester.sln',
			 'HCP65/X65C64-Emulator/X65C64Emulator.sln', 'HCP65/Tests/TestAssembler65Lib/TestAssembler65Lib.sln',
			 'HCP65/Tests/TestLibc65/TestLibc65.sln', 'HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib.sln',
			 'HCP65/Tests/TestEmulatorDebugLib/TestEmulatorDebugLib.sln', 'LogiCim/LogiCim/LogiCim.sln', 'LogiCim/Tests/*/*.sln',
			 'HCP65-Sculpt/HCP65Sculpt/HCP65Sculpt.sln', 'HCP65-Sculpt/Tests/TestSculptLib/TestSculptLib.sln',
			 'SFT65/SFT-Emulator/SFTEmulator.sln']
#The native CMake projects built, from a tree's folder (the 65 suites build their native parts only).
PROJECTS = ['CommonLibraries/Tests/TestBaseLib', 'CommonLibraries/Tests/TestCppCompilerLib',
			'CommonLibraries/Tests/TestEmulatorLib',
			'CommonLibraries/Tests/TestGerberLib',
			'CommonLibraries/Tests/TestInputLib', 'CommonLibraries/Tests/TestJavaParserLib',
			'CommonLibraries/Tests/TestMicroprocessorLib', 'CommonLibraries/Tests/TestOldDragonLib',
			'CommonLibraries/Tests/TestProceduralLib', 'CommonLibraries/Tests/TestRasterLib',
			'CommonLibraries/Tests/TestSceneViewLib', 'CommonLibraries/Tests/TestStandardLib',
			'CommonLibraries/Tests/TestSupportLib', 'CommonLibraries/Tests/TestThreadLib',
			'CommonLibraries/Tests/TestVulkanLib', 'CommonLibraries/Tests/TestVulkanWindowLib',
			'CommonLibraries/Tests/TestWindowLib', 'CommonLibraries/Tools/PNGToSFT', 'HCP65/Tests/TestBaseLib65',
			'HCP65/Tests/TestStandardLib65', 'HCP65/Tests/TestSupportLib65', 'HCP65/Tests/TestEmulatorDebugLib',
			'HCP65/Tests/TestCppCompiler65Lib', 'HCP65-IDE/HCP65IDE',
			'HCP65-IDE/Tests/TestBuildLib', 'HCP65-IDE/Tests/TestClaudeLib', 'HCP65-IDE/Tests/TestGitLib',
			'HCP65-IDE/Tests/TestIndexLib', 'HCP65-IDE/Tests/TestInspectionLib', 'HCP65-IDE/Tests/TestTemplateLib',
			'HCP65-IDE/Tests/TestVisualStudioLib', 'HCP65-Sculpt/HCP65Sculpt', 'HCP65-Sculpt/Tests/TestSculptLib',
			'HCP65/HCP65-Emulator/HCP65Emulator', 'HCP65/HCP65-Emulator/TestHCP65Lib', 'HCP65/HCP65-Tester',
			'HCP65/Tests/TestAssembler65Lib', 'HCP65/Tests/TestLibc65', 'HCP65/X65C64-Emulator/X65C64Emulator',
			'LogiCim/LogiCim', 'LogiCim/Tests/TestKicadImporterLib', 'LogiCim/Tests/TestLogicimLib',
			'SFT65/SFT-Emulator/SFTEmulator', 'SFT65/SFT-Emulator/TestSFTLib']
INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"')


def Tree(szDir, szTree):
	if szTree not in ('src', 'base'):
		sys.exit('The tree is src or base, not ' + szTree)
	return os.path.join(os.path.abspath(szDir), szTree)


#Each repository's HEAD, twice: src is optimised, base is kept to compare with.
def Snapshot(cArgs):
	for szTree in ('src', 'base'):
		szTreeDir = Tree(cArgs.dir, szTree)
		if os.path.exists(szTreeDir):
			sys.exit(szTreeDir + ' is there already')
		for szRepository in REPOSITORIES:
			szTo = os.path.join(szTreeDir, szRepository)
			os.makedirs(szTo)
			cArchive = subprocess.Popen(['git', '-C', os.path.join(ROOT, szRepository), 'archive', 'HEAD'], stdout=subprocess.PIPE)
			subprocess.run(['tar', '-x', '-C', szTo], stdin=cArchive.stdout, check=True)
			cArchive.wait()
	print('src and base from', ', '.join(REPOSITORIES))


#The solutions, as SOLUTIONS names them, found in src.
def FindSolutions(szSrc):
	aszSolutions = []
	for szPattern in SOLUTIONS:
		aszSolutions += sorted(glob.glob(os.path.join(szSrc, szPattern)))
	return aszSolutions


#A workspace of the solutions (IncludesPlan.txt H6): each project's $(SolutionDir) is its own solution's folder, as
#its build has it, and each solution's .hcp65solution (test data, exported headers) is its own.
def Solution(cArgs):
	szSrc = Tree(cArgs.dir, 'src')
	aszSolutions = FindSolutions(szSrc)
	aszLines = ['<?xml version="1.0" encoding="UTF-8"?>', '<Workspace Configuration="Release|GCC-x64">']
	for i, szSolution in enumerate(aszSolutions):
		aszLines.append('  <Solution File="%s"%s/>' % (html.escape(os.path.relpath(szSolution, szSrc)), ' Startup="true"' if i == 0 else ''))
	aszLines += ['</Workspace>', '']
	open(os.path.join(szSrc, 'All.hcp65workspace'), 'w', newline='\n').write('\n'.join(aszLines))
	print(len(aszSolutions), 'solutions in All.hcp65workspace')


#A path hcp65index printed (relative to a repository, or to src) made whole, or None.
def FindPrinted(szSrc, szPrinted):
	for szFolder in [szSrc] + [os.path.join(szSrc, szRepository) for szRepository in REPOSITORIES]:
		szPath = os.path.normpath(os.path.join(szFolder, szPrinted))
		if os.path.isfile(szPath):
			return szPath
	return None


#The files IncludeHygiene says have an #include nothing uses, and the symbol table repair reads.
def Files(cArgs):
	szSrc = Tree(cArgs.dir, 'src')
	aszSolutions = FindSolutions(szSrc)
	szAnalysis = subprocess.run([cArgs.index, '-analyse', '-root', szSrc, '-threads', str(JOBS), '-config', 'Release|GCC-x64'] + aszSolutions, cwd=szSrc, capture_output=True, text=True, errors='replace', env=dict(os.environ, BASELIB_BREAK='0')).stdout
	aszFiles = []
	for szLine in szAnalysis.split('\n'):
		cMatch = re.match(r'^(.+?):\d+:\d+: note: \[IncludeHygiene\] Nothing this file names', szLine)
		szPath = FindPrinted(szSrc, cMatch.group(1)) if cMatch else None
		if szPath and szPath not in aszFiles:
			aszFiles.append(szPath)
	open(os.path.join(cArgs.dir, 'files.txt'), 'w').write(''.join(szPath + '\n' for szPath in aszFiles))
	subprocess.run([cArgs.index, '-root', szSrc, '-out', os.path.join(cArgs.dir, 'symbols.txt'), '-config', 'Release|GCC-x64'] + aszSolutions, cwd=szSrc, capture_output=True, env=dict(os.environ, BASELIB_BREAK='0'))
	print(len(aszFiles), 'files in files.txt')


#A scripted run of the IDE over the workspace, a scratch HOME so the user's recent files are untouched, and settings
#that check a header's change in all its units (IncludesPlan.txt H8; the IDE's own default is 20).
def Optimise(cArgs):
	szDir = os.path.abspath(cArgs.dir)
	szSrc = Tree(szDir, 'src')
	aszFiles = [szLine.strip() for szLine in open(os.path.join(szDir, 'files.txt')) if szLine.strip()]
	#A file opened by the end of its path (as Solution Explorer finds it), from the snapshot's folder.
	szSteps = 'edit:renamesearch:---s' + ''.join(',edit:open:%s,edit:optimiseincludes' % os.path.relpath(szFile, szSrc) for szFile in aszFiles)
	szHome = os.path.join(szDir, 'home')
	os.makedirs(szHome, exist_ok=True)
	szSettings = os.path.join(szHome, 'IncludesRunSettings.xml')
	open(szSettings, 'w').write('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <OptimiseIncludes UnitsChecked="0"/>\n</Settings>\n')
	asEnvironment = dict(os.environ, HOME=szHome, HCP65_IDE_SETTINGS=szSettings, HCP65_IDE_SNAPSHOT=os.path.join(szDir, 'optimise.png'), HCP65_IDE_SNAPSHOT_TICKS='3',
						 HCP65_IDE_WAIT_INDEX='1', HCP65_IDE_DEBUG=szSteps, BASELIB_BREAK='0')
	with open(os.path.join(szDir, 'optimise.txt'), 'w') as cOut:
		try:
			iCode = subprocess.run([cArgs.exe, os.path.join(szSrc, 'All.hcp65workspace')], cwd=os.path.join(szSrc, 'HCP65-IDE', 'HCP65IDE', 'HCP65IDE'),
								   stdout=cOut, stderr=subprocess.STDOUT, env=asEnvironment, timeout=cArgs.timeout).returncode
		except subprocess.TimeoutExpired:
			iCode = 'timed out'
	mcStatuses = collections.Counter()
	for szLine in open(os.path.join(szDir, 'optimise.txt'), errors='replace'):
		if szLine.startswith('Status: '):
			mcStatuses['optimised' if szLine.startswith('Status: Optimised') else 'left as they were'] += 1
		elif szLine.startswith('Optimise #includes: no file'):
			mcStatuses['not opened'] += 1
	print(len(aszFiles), 'files, exit', iCode, ':', ', '.join('%d %s' % (iCount, szWhat) for szWhat, iCount in sorted(mcStatuses.items())))


def Build(cArgs):
	szTree = Tree(cArgs.dir, cArgs.tree)
	szBuilds = os.path.join(os.path.abspath(cArgs.dir), 'build-' + cArgs.tree)
	os.makedirs(szBuilds, exist_ok=True)
	for szProject in (cArgs.projects or PROJECTS):
		szBuild = os.path.join(szBuilds, szProject.replace('/', '_'))
		with open(szBuild + '.cmake.log', 'w') as cLog:
			if subprocess.run(['cmake', '-S', os.path.join(szTree, szProject), '-B', szBuild, '-DCMAKE_BUILD_TYPE=Release', '-DBASELIB_64=ON',
							   '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON'], stdout=cLog, stderr=subprocess.STDOUT).returncode:
				print(szProject + ': configure failed')
				continue
		with open(szBuild + '.log', 'w') as cLog:
			iCode = subprocess.run(['cmake', '--build', szBuild, '-j', str(JOBS), '--', '-k'], stdout=cLog, stderr=subprocess.STDOUT).returncode
		iErrors = sum(1 for szLine in open(szBuild + '.log', errors='replace') if re.search(r' error|ld returned|Error [0-9]', szLine))
		print('%s: exit %d, %d errors' % (szProject, iCode, iErrors))


#Each file's compile command from build-<tree>, with no output, optimisation, LTO, warnings or debug information.
def FindCommands(szBuilds, asWanted=None):
	mcCommands = {}
	for szFile in sorted(glob.glob(os.path.join(szBuilds, '*', 'compile_commands.json'))):
		for mcEntry in json.load(open(szFile)):
			szSource = mcEntry['file']
			if szSource in mcCommands or not szSource.endswith('.cpp') or '/ThirdParty/' in szSource or (asWanted is not None and szSource not in asWanted):
				continue
			aszArguments = shlex.split(mcEntry['command'])
			aszKept = [aszArguments[0]]
			i = 1
			while i < len(aszArguments):
				szArgument = aszArguments[i]
				if szArgument == '-o':
					i += 2
					continue
				if not (szArgument == '-c' or szArgument == szSource or szArgument.startswith(('-O', '-flto', '-fno-fat', '-W', '-g'))):
					aszKept.append(szArgument)
				i += 1
			mcCommands[szSource] = (mcEntry['directory'], aszKept)
	return mcCommands


def Syntax(cArgs):
	mcCommands = FindCommands(os.path.join(os.path.abspath(cArgs.dir), 'build-' + cArgs.tree))
	def One(cItem):
		szSource, (szDirectory, aszCommand) = cItem
		cRun = subprocess.run(aszCommand + ['-fsyntax-only', '-w', szSource], cwd=szDirectory, capture_output=True, text=True, errors='replace')
		return [szLine for szLine in cRun.stderr.split('\n') if ' error: ' in szLine]
	asErrors = set()
	with concurrent.futures.ThreadPoolExecutor(JOBS) as cPool:
		for aszErrors in cPool.map(One, mcCommands.items()):
			asErrors.update(re.sub(r':(\d+):(\d+):', r':\1:', szError) for szError in aszErrors)
	open(os.path.join(cArgs.dir, 'syntax-' + cArgs.tree + '.txt'), 'w').write(''.join(szError + '\n' for szError in sorted(asErrors)))
	print(len(mcCommands), 'files,', len(asErrors), 'error lines')


def Mingw(cArgs):
	szLibraries = os.path.join(Tree(cArgs.dir, cArgs.tree), 'CommonLibraries', 'Libraries')
	aszFiles = []
	for szLibrary in sorted(os.listdir(szLibraries)):
		szProject = os.path.join(szLibraries, szLibrary, szLibrary + '.vcxproj')
		if os.path.exists(szProject):
			for cMatch in re.finditer(r'<ClCompile Include="([^"]+\.cpp)"', open(szProject, encoding='utf-8-sig', errors='replace').read()):
				aszFiles.append(os.path.join(szLibrary, cMatch.group(1).replace('\\', '/')))
	def One(szFile):
		cRun = subprocess.run(['x86_64-w64-mingw32-g++', '-std=c++17', '-fsyntax-only', '-w', '-DWIN_GNU_32', '-D_DEBUG', '-I.', '-I' + os.path.dirname(szFile), szFile],
							  cwd=szLibraries, capture_output=True, text=True, errors='replace')
		return set(re.sub(r':\d+:\d+:', ':', szLine) for szLine in cRun.stderr.split('\n') if ' error: ' in szLine)
	asErrors = set()
	with concurrent.futures.ThreadPoolExecutor(JOBS) as cPool:
		for asOne in cPool.map(One, aszFiles):
			asErrors |= asOne
	open(os.path.join(cArgs.dir, 'mingw-' + cArgs.tree + '.txt'), 'w').write(''.join(szError + '\n' for szError in sorted(asErrors)))
	print(len(aszFiles), 'files,', len(asErrors), 'error lines')


#A file's object code at -O0 from one tree, __LINE__ and the tree's path made the same in both.
def Compile(szSrc, szRoot, szSource, szDirectory, aszCommand, szObject):
	aszCommand = [szArgument.replace(szSrc, szRoot) for szArgument in aszCommand]
	cRun = subprocess.run(aszCommand + ['-O0', '-g0', '-w', '-U__LINE__', '-D__LINE__=0', '-fmacro-prefix-map=' + szRoot + '=/R', '-c', szSource.replace(szSrc, szRoot), '-o', szObject],
						  cwd=szDirectory.replace(szSrc, szRoot), capture_output=True, text=True, errors='replace')
	return cRun.returncode == 0


def Disassemble(szObject, bDemangled):
	return subprocess.run(['objdump', '-d', '--no-show-raw-insn', '-r'] + (['-C'] if bDemangled else []) + [szObject], capture_output=True, text=True, errors='replace').stdout


def Code(cArgs):
	szDir = os.path.abspath(cArgs.dir)
	szSrc, szBase = Tree(szDir, 'src'), Tree(szDir, 'base')
	mcCommands = FindCommands(os.path.join(szDir, 'build-src'))
	szTemporary = tempfile.mkdtemp(prefix='includes', dir=szDir)
	def Text(szRoot, szSource, szDirectory, aszCommand, szObject):
		if not Compile(szSrc, szRoot, szSource, szDirectory, aszCommand, szObject):
			return None
		szCode = '\n'.join(Disassemble(szObject, False).split('\n')[2:])
		szCode = re.sub(r'(\.rodata[\w.]*|\.LC\d+|\.data[\w.]*|\.bss[\w.]*)[+-]0x[0-9a-f]+', r'\1', szCode)
		szCode = re.sub(r'^\s*[0-9a-f]+:', '', szCode, flags=re.M)
		szCode = re.sub(r'^Disassembly of section .*\n', '', szCode, flags=re.M)
		aszFunctions = sorted(re.sub(r'^[0-9a-f]+ ', '', szFunction) for szFunction in re.split(r'\n(?=[0-9a-f]+ <)', szCode))
		szSymbols = subprocess.run(['nm', szObject], capture_output=True, text=True).stdout
		szStrings = subprocess.run(['strings', '-a', szObject], capture_output=True, text=True, errors='replace').stdout
		os.remove(szObject)
		return '\n'.join(aszFunctions) + '\n' + szSymbols + '\n' + '\n'.join(sorted(set(szStrings.split('\n'))))
	def One(cItem):
		szSource, (szDirectory, aszCommand) = cItem
		szObject = os.path.join(szTemporary, '%x' % abs(hash(szSource)))
		szNew = Text(szSrc, szSource, szDirectory, aszCommand, szObject + 'n.o')
		szOld = Text(szBase, szSource, szDirectory, aszCommand, szObject + 'b.o')
		if szNew is None or szOld is None:
			return 'not compiled ' + szSource
		return None if szNew == szOld else szSource
	aszDiffer = []
	with concurrent.futures.ThreadPoolExecutor(JOBS) as cPool:
		aszDiffer = sorted(szSource for szSource in cPool.map(One, mcCommands.items()) if szSource)
	shutil.rmtree(szTemporary, ignore_errors=True)
	open(os.path.join(szDir, 'code.txt'), 'w').write(''.join(szSource + '\n' for szSource in aszDiffer))
	print(len(mcCommands), 'files,', len(aszDiffer), 'differ')


#The functions of each file whose code differs between src and base (an inline copy no longer used is one), the symbols
#only one has, and whether the data differs.
def Why(cArgs):
	szDir = os.path.abspath(cArgs.dir)
	szSrc, szBase = Tree(szDir, 'src'), Tree(szDir, 'base')
	mcCommands = FindCommands(os.path.join(szDir, 'build-src'), set(os.path.abspath(szFile) for szFile in cArgs.files))
	def Functions(szRoot, szSource, szDirectory, aszCommand):
		szObject = tempfile.mktemp(suffix='.o', dir=szDir)
		Compile(szSrc, szRoot, szSource, szDirectory, aszCommand, szObject)
		szCode = Disassemble(szObject, True)
		aszData = subprocess.run(['objdump', '-s', '-j', '.rodata', '-j', '.data', szObject], capture_output=True, text=True, errors='replace').stdout.split('\n')[3:]
		os.remove(szObject)
		mcFunctions = {}
		szCurrent = None
		for szLine in szCode.split('\n'):
			cMatch = re.match(r'^[0-9a-f]+ <(.*)>:$', szLine)
			if cMatch:
				szCurrent = cMatch.group(1)
				mcFunctions[szCurrent] = []
			elif szCurrent and szLine.strip():
				mcFunctions[szCurrent].append(re.sub(r'^\s*[0-9a-f]+:\s*', '', re.sub(r'[0-9a-f]+ <', '<', szLine)))
		return mcFunctions, aszData
	for szSource, (szDirectory, aszCommand) in mcCommands.items():
		mcNew, aszNewData = Functions(szSrc, szSource, szDirectory, aszCommand)
		mcOld, aszOldData = Functions(szBase, szSource, szDirectory, aszCommand)
		aszChanged = sorted(szName for szName in set(mcNew) & set(mcOld) if mcNew[szName] != mcOld[szName])
		print(os.path.relpath(szSource, szSrc), '| src only:', sorted(set(mcNew) - set(mcOld))[:4], '| base only:', sorted(set(mcOld) - set(mcNew))[:4],
			  '| changed:', aszChanged[:4], '| data differs' if aszNewData != aszOldData else '')


#For each error naming something undeclared or incomplete, the #include Optimise took away that reached the header
#declaring it put back, in the failing file or the nearest file it #includes (as base has them), and a forward
#declaration of the class there that replaced it taken out.
def Repair(cArgs):
	szDir = os.path.abspath(cArgs.dir)
	szSrc, szBase = Tree(szDir, 'src'), Tree(szDir, 'base')
	aszRoots = [os.path.join(szSrc, szRepository, 'Libraries') for szRepository in REPOSITORIES]
	mcBase = {}
	def BaseText(szPath):
		if szPath not in mcBase:
			szOld = szPath.replace(szSrc, szBase, 1)
			mcBase[szPath] = open(szOld, encoding='latin-1').read() if os.path.isfile(szOld) else None
		return mcBase[szPath]
	def Resolve(szName, szFrom):
		for szFolder in [os.path.dirname(szFrom)] + aszRoots:
			szPath = os.path.normpath(os.path.join(szFolder, szName))
			if os.path.exists(szPath):
				return szPath
		return None
	def BaseIncludes(szPath):
		szText = BaseText(szPath)
		return [(szLine, Resolve(INCLUDE.match(szLine).group(1), szPath)) for szLine in (szText or '').split('\n') if INCLUDE.match(szLine)]
	mcReaches = {}
	def Reaches(szPath):
		if szPath not in mcReaches:
			asSeen = set()
			aszToDo = [szPath]
			while aszToDo:
				for szLine, szTarget in BaseIncludes(aszToDo.pop()):
					if szTarget and szTarget not in asSeen:
						asSeen.add(szTarget)
						aszToDo.append(szTarget)
			mcReaches[szPath] = asSeen
		return mcReaches[szPath]
	def Nearest(szPath):
		aszOrder = [szPath]
		asSeen = {szPath}
		i = 0
		while i < len(aszOrder):
			for szLine, szTarget in BaseIncludes(aszOrder[i]):
				if szTarget and szTarget not in asSeen:
					asSeen.add(szTarget)
					aszOrder.append(szTarget)
			i += 1
		return aszOrder
	def Current(szPath):
		return open(szPath, encoding='latin-1').read()
	def Removed(szPath):
		if BaseText(szPath) is None:
			return []
		asNow = set(Current(szPath).split('\n'))
		return [(szLine, szTarget) for szLine, szTarget in BaseIncludes(szPath) if szLine not in asNow]
	mcDeclared = collections.defaultdict(set)
	for szLine in open(os.path.join(szDir, 'symbols.txt'), encoding='latin-1'):
		aszParts = szLine.rstrip('\n').split('\t')
		if len(aszParts) >= 3:
			szName = re.sub(r'\(.*', '', aszParts[0].lstrip('#')).split('::')[-1]
			mcDeclared[szName].add(os.path.join(szSrc, aszParts[2]))
	mcRestored = collections.defaultdict(list)
	aszUnplaced = []
	for szError in open(cArgs.errors, encoding='utf-8', errors='replace'):
		cMatch = re.match(r'^(/[^:]+):\d+: (?:fatal )?error: (.*)$', szError.strip())
		if not cMatch:
			continue
		szFile, szMessage = cMatch.groups()
		asTargets = set()
		for szQuoted in re.findall(r'‘([^’]+)’', szMessage):
			for szName in re.findall(r'[A-Za-z_]\w*', szQuoted):
				if szName not in ('class', 'struct', 'const', 'int', 'char', 'void', 'unsigned', 'enum'):
					asTargets |= {szPath for szPath in mcDeclared.get(szName, ()) if szPath.startswith(szSrc)}
		bDone = False
		for szCandidate in (Nearest(szFile) if asTargets else []):
			for szLine, szTarget in Removed(szCandidate):
				if szTarget and (szTarget in asTargets or (Reaches(szTarget) & asTargets)):
					if szLine not in mcRestored[szCandidate]:
						mcRestored[szCandidate].append(szLine)
					bDone = True
					break
			if bDone:
				break
		if not bDone:
			aszUnplaced.append(szError.strip())
	for szPath, aszLines in mcRestored.items():
		aszNow = Current(szPath).split('\n')
		aszOld = BaseText(szPath).split('\n')
		for szLine in aszLines:
			if szLine in aszNow:
				continue
			iAt = 0
			for j in range(aszOld.index(szLine) - 1, -1, -1):
				if aszOld[j] in aszNow and aszOld[j].strip():
					iAt = aszNow.index(aszOld[j]) + 1
					break
			aszNow.insert(iAt, szLine)
			szTarget = Resolve(INCLUDE.match(szLine).group(1), szPath)
			asReach = (Reaches(szTarget) | {szTarget}) if szTarget else set()
			for k in range(len(aszNow) - 1, -1, -1):
				cForward = re.match(r'^(class|struct) (\w+);\s*$', aszNow[k])
				if cForward and aszNow[k] not in aszOld and (mcDeclared.get(cForward.group(2), set()) & asReach):
					del aszNow[k]
		open(szPath, 'w', encoding='latin-1').write('\n'.join(aszNow))
		print('Restored', os.path.relpath(szPath, szSrc), aszLines)
	open(cArgs.errors + '.unplaced', 'w').write(''.join(szError + '\n' for szError in aszUnplaced))
	print(len(mcRestored), 'files restored;', len(aszUnplaced), 'errors not placed (in', cArgs.errors + '.unplaced)')


def Test(cArgs):
	szDir = os.path.abspath(cArgs.dir)
	for szBuild in sorted(glob.glob(os.path.join(szDir, 'build-' + cArgs.tree, '*', ''))):
		szName = os.path.basename(os.path.dirname(szBuild))
		szTests = os.path.join(szBuild, 'CTestTestfile.cmake')
		if szName.endswith('65') or not os.path.exists(szTests) or 'add_test' not in open(szTests).read():
			continue
		szLog = os.path.join(szDir, 'test-%s-%s.txt' % (cArgs.tree, szName))
		with open(szLog, 'w') as cLog:
			subprocess.run(['ctest', '--test-dir', szBuild, '-V'], stdout=cLog, stderr=subprocess.STDOUT, env=dict(os.environ, BASELIB_BREAK='0'), timeout=3600)
		aszTotals = [szLine.strip() for szLine in open(szLog, errors='replace') if 'Total Failed' in szLine or 'tests passed' in szLine]
		print(szName + ':', ' '.join(aszTotals[-2:]))


#The files a run changed: each path, relative to the tree, whose src differs from its base (not one only src has).
def FindChanged(szFrom):
	szSrc, szBase = Tree(szFrom, 'src'), Tree(szFrom, 'base')
	aszChanged = []
	for szRoot, aszDirs, aszNames in os.walk(szSrc):
		for szName in aszNames:
			szPath = os.path.join(szRoot, szName)
			szRelative = os.path.relpath(szPath, szSrc)
			szOld = os.path.join(szBase, szRelative)
			#Sources only: not what the run made (the workspace, what the tests wrote, their Output folders and logs).
			if not os.path.exists(szOld) or ('/Output/' in '/' + szRelative.replace(os.sep, '/')) or not szName.lower().endswith(('.h', '.cpp', '.c', '.inl', '.hpp')):
				continue
			if open(szPath, 'rb').read() != open(szOld, 'rb').read():
				aszChanged.append(szRelative)
	return sorted(aszChanged)


#Each file a run changed, 3-way merged into this run's src (or the checkouts): the run's base is the common ancestor.
def Merge(cArgs):
	szFrom = os.path.abspath(cArgs.fromdir)
	szDir = os.path.abspath(cArgs.dir)
	if cArgs.checkouts:
		aszFiles = [szLine.strip() for szLine in open(os.path.join(szDir, 'merged.txt')) if szLine.strip() and szLine.strip() not in cArgs.skip]
		szInto = ROOT
	else:
		aszFiles = FindChanged(szFrom)
		szInto = Tree(szDir, 'src')
	aszMerged, aszLeft = [], []
	for szRelative in aszFiles:
		szTarget = os.path.join(szInto, szRelative)
		szBase = os.path.join(Tree(szFrom, 'base'), szRelative)
		if not os.path.exists(szTarget):
			aszLeft.append(szRelative + ': not there now (moved or deleted)')
			continue
		if cArgs.checkouts:
			szRepository = szRelative.split('/')[0]
			szStatus = subprocess.run(['git', '-C', os.path.join(ROOT, szRepository), 'status', '--porcelain', '--', os.path.relpath(szTarget, os.path.join(ROOT, szRepository))], capture_output=True, text=True).stdout
			if szStatus.strip():
				aszLeft.append(szRelative + ': uncommitted changes in the checkout')
				continue
		cMerge = subprocess.run(['git', 'merge-file', '-p', szTarget, szBase, os.path.join(Tree(szFrom, 'src'), szRelative)], capture_output=True)
		if cMerge.returncode != 0:
			aszLeft.append(szRelative + ': conflicts')
			continue
		open(szTarget, 'wb').write(cMerge.stdout)
		aszMerged.append(szRelative)
	szSuffix = '-checkouts' if cArgs.checkouts else ''
	open(os.path.join(szDir, 'merged%s.txt' % szSuffix), 'w').write(''.join(szFile + '\n' for szFile in aszMerged))
	open(os.path.join(szDir, 'left%s.txt' % szSuffix), 'w').write(''.join(szFile + '\n' for szFile in aszLeft))
	print(len(aszMerged), 'merged,', len(aszLeft), 'left out (left%s.txt)' % szSuffix)


def Main():
	cParser = argparse.ArgumentParser(description='Optimise #includes over all the repositories, and the checks that it changed nothing but the #includes.')
	cParser.add_argument('-exe', default=os.path.join(ROOT, 'build', 'HCP65IDERelease', 'HCP65IDERef'))
	cParser.add_argument('-index', default=os.path.join(ROOT, 'build', 'HCP65IDERelease', 'hcp65index'))
	cCommands = cParser.add_subparsers(dest='command', required=True)
	for szName, fFunction, aszTree in (('snapshot', Snapshot, False), ('solution', Solution, False), ('files', Files, False), ('optimise', Optimise, False),
									   ('build', Build, True), ('syntax', Syntax, True), ('mingw', Mingw, True), ('code', Code, False), ('why', Why, False),
									   ('repair', Repair, False), ('test', Test, True), ('merge', Merge, False)):
		cCommand = cCommands.add_parser(szName)
		cCommand.add_argument('dir')
		if aszTree:
			cCommand.add_argument('tree', choices=['src', 'base'])
		if szName == 'build':
			cCommand.add_argument('projects', nargs='*')
		cCommand.set_defaults(function=fFunction)
		if szName == 'optimise':
			cCommand.add_argument('-timeout', type=int, default=4 * 3600)
		elif szName == 'why':
			cCommand.add_argument('files', nargs='+')
		elif szName == 'repair':
			cCommand.add_argument('errors')
		elif szName == 'merge':
			cCommand.add_argument('fromdir')
			cCommand.add_argument('-checkouts', action='store_true')
			cCommand.add_argument('-skip', nargs='*', default=[])
	cArgs = cParser.parse_args()
	cArgs.function(cArgs)


if __name__ == '__main__':
	Main()
