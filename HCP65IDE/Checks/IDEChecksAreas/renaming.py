#The IDE checks of Rename, Rename File and Safe Delete.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, os, shutil, subprocess, tempfile
from IDEChecks import *


def MakeLockedFolder(szFolder):
	#szFolder's files can be written but none made, deleted or renamed in it (its own permissions), until the run ends.
	#On Windows a folder's permissions don't stop that: its files are held open instead, without the delete sharing
	#Python never asks for, so the IDE can read and write them but not rename or delete them.
	if os.name == 'nt':
		acFiles = [open(os.path.join(szFolder, szName), 'rb') for szName in os.listdir(szFolder) if os.path.isfile(os.path.join(szFolder, szName))]
		atexit.register(lambda: [cFile.close() for cFile in acFiles])
	else:
		os.chmod(szFolder, 0o555)
		atexit.register(os.chmod, szFolder, 0o755)


def MakeRenameFileLockedCopy():
	#MakeRenameFileCopy's, its top folder (Engine.h's) locked: a rename there fails on the disk.
	asCopy = MakeRenameFileCopy()
	MakeLockedFolder(os.path.dirname(asCopy['SOLUTION']))
	return asCopy


def MakeRenameFileGitLockedCopy():
	#MakeRenameFileCopy's, a git repository with its files committed and its index locked (a .git/index.lock left by a
	#git that stopped): git mv fails, saying why.
	asCopy = MakeRenameFileCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	for aszCommand in (['init', '-q'], ['add', '-A'], ['-c', 'user.name=Checks', '-c', 'user.email=checks@localhost', 'commit', '-q', '-m', 'First']):
		subprocess.run(['git'] + aszCommand, cwd=szFolder, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
	open(os.path.join(szFolder, '.git', 'index.lock'), 'w').close()
	return asCopy


def MakeRenameFileTextCopy():
	#MakeRenameFileCopy's, with a text file of Engine.vcxproj's, Notes.txt, that names Engine.h: what Rename File's
	#search for text occurrences finds.  Only this copy has it, so the other checks of Input/RenameFile don't see it.
	asCopy = MakeRenameFileCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	open(os.path.join(szFolder, 'Notes.txt'), 'w', newline='').write('The engine is declared in Engine.h.\n')
	szProject = os.path.join(szFolder, 'Engine.vcxproj')
	abProject = open(szProject, 'rb').read()
	abItem = b'    <ClInclude Include="EngineCache.h" />\r\n'
	if abProject.count(abItem) != 1:
		sys.exit('IDEChecks: no one EngineCache.h item in ' + szProject)
	open(szProject, 'wb').write(abProject.replace(abItem, abItem + b'    <None Include="Notes.txt" />\r\n'))
	return asCopy


def MakeRenameDigitCopy():
	#A copy of Input/RenameDigit (C65Core in 65Core.h and 65Core.cpp, C65CoreCycles in 65CoreCycles.h), to rename in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'RenameDigit')
	shutil.copytree(os.path.join(HERE, 'Input', 'RenameDigit'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'RenameDigit.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeRenameAssemblyCommentCopy():
	#A copy of Input/RenameAssembly whose EngineW65C816.asm has a comment that names Tune (CleanupPlan3 R18).
	asCopy = MakeRenameAssemblyCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'EngineW65C816.asm')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szText = szText.replace('_CTuner__Tune__Fi:', '; Tune tunes it.\n_CTuner__Tune__Fi:', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	return asCopy


def MakeRenameAssemblyCopy():
	#A copy of Input/RenameAssembly (CEngine, its W65C816 assembly naming it as the compiler labels it), to rename in.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'RenameAssembly')
	shutil.copytree(os.path.join(HERE, 'Input', 'RenameAssembly'), szFolder)
	return {'SOLUTION': os.path.join(szFolder, 'RenameAssembly.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeSafeDeleteLeftCopy():
	#MakeSafeDeleteCopy's with Lookup at the end of Shape.cpp, which nothing calls, and what it uses: a static table
	#and a static function only it names (gaiLookups, Scale), and a static function Other calls too (Shared)
	#(RefactoringGapsPlan.txt A3).
	asCopy = MakeSafeDeleteCopy()
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Shape.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\nstatic int\tgaiLookups[3] = { 1, 2, 3 };\nstatic int Scale(int i) { return i * 2; }\nstatic int Shared(int i) { return i; }\n'
			'int Lookup(int iKind) { return Scale(gaiLookups[iKind]) + Shared(1); }\nint Other(void) { return Shared(2); }\n')
	return asCopy


def MakeSafeDeleteChainCopy():
	#MakeSafeDeleteLeftCopy's with a link more: Scale, which only Lookup calls, calls Half, which only Scale calls
	#(RefactoringGapsPlan.txt question 8).
	asCopy = MakeSafeDeleteCopy()
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Shape.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\nstatic int\tgaiLookups[3] = { 1, 2, 3 };\nstatic int Half(int i) { return i / 2; }\nstatic int Scale(int i) { return Half(i) * 4; }\n'
			'static int Shared(int i) { return i; }\nint Lookup(int iKind) { return Scale(gaiLookups[iKind]) + Shared(1); }\nint Other(void) { return Shared(2); }\n')
	return asCopy


def MakeSafeDeleteLockedCopy():
	#MakeSafeDeleteCopy's, its folder locked: a file can't be deleted from it.
	asCopy = MakeSafeDeleteCopy()
	MakeLockedFolder(os.path.dirname(asCopy['SOLUTION']))
	return asCopy


def MakeMoveMembersAmpersandCopy():
	#A copy of Input/MoveMembers with Q&A.h, an item of the project written Q&amp;A.h, as Visual Studio would (CleanupPlan3
	#P1).
	asCopy = MakeMoveMembersCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	with open(os.path.join(szFolder, 'Q&A.h'), 'w', newline='') as cFile:
		cFile.write('int\tgiAnswer;\n')
	szProject = os.path.join(szFolder, 'MoveMembers.vcxproj')
	with open(szProject, 'rb') as cFile:
		abText = cFile.read()
	abText = abText.replace(b'<ClInclude Include="Rack.h" />', b'<ClInclude Include="Rack.h" />\r\n    <ClInclude Include="Q&amp;A.h" />')
	with open(szProject, 'wb') as cFile:
		cFile.write(abText)
	return asCopy


CHECKS = [
	('rename-macro', dict(MakeMacroSymbolsCopy(), **{
		#A macro renamed from a use: its #define, its uses (in other macros' bodies too) and its #undef.  The #else's
		##define of LIST_SIZE, which is inactive, is left.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '13:22', 'EDIT': 'renamesearch:--,rename:MAX_ENTRIES',
		'DEBUG': 'edit:open:Limits.h,edit:printline:5,edit:printline:6,edit:printline:9,edit:printline:11,edit:open:List.cpp,edit:printline:14,edit:open:Main.cpp,edit:printline:13,edit:printline:16'}),
		[r'^Status: Renamed MAX_ITEMS to MAX_ENTRIES: 6 places in 3 files\.$', r'^Line 5: \[#define MAX_ENTRIES\t16\t//The most a list holds\.\]$',
		 r'^Line 6: \[#define HALF_ITEMS\t\(MAX_ENTRIES / 2\)\]$', r'^Line 9: \[#define LIST_SIZE\tMAX_ENTRIES\]$', r'^Line 11: \[#define LIST_SIZE\t4\]$',
		 r'^Line 14: \[\treturn MAX_ENTRIES;\]$', r'^Line 13: \[\treturn aiHalf\[0\] \+ MAX_ENTRIES;\]$', r'^Line 16: \[#undef MAX_ENTRIES\]$'], [r'Rename stopped']),
	('rename-macro-inactive', dict(MakeMacroSymbolsCopy(), **{
		#Inactive code is left as it is (decision 2): List.cpp's #else keeps HALF_ITEMS.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '10:14', 'EDIT': 'renamesearch:--,rename:HALF_ENTRIES',
		'DEBUG': 'edit:open:Limits.h,edit:printline:6,edit:open:List.cpp,edit:printline:16'}),
		[r'^Status: Renamed HALF_ITEMS to HALF_ENTRIES: 2 places in 2 files\.$', r'^Line 6: \[#define HALF_ENTRIES\t\(MAX_ITEMS / 2\)\]$',
		 r'^Line 16: \[\treturn HALF_ITEMS;\]$'], [r'Rename stopped']),
	('rename-macro-refused', dict(MakeMacroSymbolsCopy(), **{
		#Rename refuses a macro a use of which ## pasting makes, one the configuration defines, and a name another
		#macro has.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '19:9', 'EDIT': 'renamable,caret:21:9,renamable,caret:13:22,rename:HALF_ITEMS'}),
		[r"^Rename: SIZE_A \[#SIZE_A\] can't be renamed: a use of it is made by ## pasting$",
		 r"^Rename: LIST_CHECKED \[#LIST_CHECKED\] can't be renamed: it is defined by the configuration or the compiler, not by a #define$",
		 r"^Rename: MAX_ITEMS \[#MAX_ITEMS\] can't be HALF_ITEMS: Another macro has that name\.$"], [r'^Status: Renamed']),
	('rename-after-edits', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'CARET': '37:2',
		'EDIT': 'type:int i; ,rename:mpcCalc2,rename:mpcCalc3,renamable'},
		[r'^Status: Renamed mpcCalculator to mpcCalc2: %d places in 2 files\.$' % (PARSER_CALCULATORS + 1),
		 r'^Status: Renamed mpcCalc2 to mpcCalc3: %d places in 2 files\.$' % (PARSER_CALCULATORS + 1),
		 r'^Rename: mpcCalc3 \[CCalculatorParser::mpcCalc3\] at %d places, 0 overrides$' % (PARSER_CALCULATORS + 1)], [r'Rename stopped']),
	('rename-class-twice', {
		#A class renamed (its header, its constructor and destructor, files opened as hidden tabs) and renamed again: the
		#second rename finds every place by the new name, as the renamed files are indexed again before it looks.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'CARET': '34:8',
		'EDIT': 'rename:CCalcParser2,rename:CCalcParser3,renamable'},
		[r'^Status: Renamed CCalculatorParser to CCalcParser2: %d places in 2 files\.$' % PARSER_PLACES,
		 r'^Status: Renamed CCalcParser2 to CCalcParser3: %d places in 2 files\.$' % PARSER_PLACES,
		 r'^Rename: CCalcParser3 \[CCalcParser3\] at %d places, 0 overrides$' % PARSER_PLACES], [r'Rename stopped']),
	('rename-header-open-then-usages', {
		#A class renamed in its header, whose tab is open, so the .cpp's is opened by it: its uses are all found once the
		#edits have been indexed in their own time.  The opened tab was indexed at once, and the header 400 ms later, so the
		#.cpp was read with the header's old text and its uses were lost.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.h',
		'CARET': '%d:8' % FindClassLine('CalculatorParser.h', 'CCalculatorParser'),
		'DEBUG': 'edit:rename:CCalcParser2,editsdone,edit:renamable,edit:open:CalculatorParser.cpp,editsdone,printproblems'},
		[r'^Status: Renamed CCalculatorParser to CCalcParser2: %d places in 2 files\.$' % PARSER_PLACES,
		 r'^Rename: CCalcParser2 \[CCalcParser2\] at %d places, 0 overrides$' % PARSER_PLACES,
		 r'^Problems: CalculatorParser\.cpp 0 errors'], [r'ERROR']),
	('rename-search-type', {
		#A class renamed with Rename's searches: in comments and strings (Shape.h's comment, Shape.cpp's comment twice and its
		#string), and as text the index doesn't have (Shape_Linux.cpp, which LINUX_GNU leaves out of Debug|Win32, and
		#Notes.txt, but not its CShapes).
		'SOLUTION': RENAME_SEARCH, 'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '13:8', 'EDIT': 'renamesearch:ct,rename:CFigure'},
		[r'^Status: Renamed CShape to CFigure: 4 places, 2 text occurrences, 4 in comments and strings in 4 files\.$'], [r'Rename stopped']),
	('rename-search-off', {
		#Without the searches only the places the index has are renamed.
		'SOLUTION': RENAME_SEARCH, 'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '13:8', 'EDIT': 'renamesearch:--,rename:CFigure'},
		[r'^Status: Renamed CShape to CFigure: 4 places in 2 files\.$'], [r'text occurrence', r'in comments']),
	('rename-search-member', {
		#A member's text search finds both Draws in the code LINUX_GNU leaves out, but not CPen::Draw's declaration,
		#definition or call in the code the index has.
		'SOLUTION': RENAME_SEARCH, 'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '19:8', 'EDIT': 'renamesearch:ct,rename:Paint'},
		[r'^Status: Renamed Draw to Paint: 3 places, 2 text occurrences in 3 files\.$'], [r'Rename stopped']),
	('rename-file-includes', {
		#The #includes that find Engine.h (Rename File step 2): relative, with a backslash, indented "# include", <> through
		#the include path, in code LINUX_GNU leaves out, and from the Tool project; not the ones in comments, not
		#EngineCache.h's, and not Other/OtherUser.cpp's, which finds Other/Engine.h.
		'SOLUTION': RENAME_FILE, 'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'EDIT': 'printincludes'},
		[r'^Includes of Engine\.h: 7$', r'^  Commented\.cpp 6:11 8$', r'^  Engine\.cpp 1:11 8$', r'^  Engine_Linux\.cpp 2:11 8$',
		 r'^  Sub[/\\]Angle\.cpp 1:11 8$', r'^  Sub[/\\]Indented\.cpp 1:16 8$', r'^  Sub[/\\]User\.cpp 1:14 8$', r'^  Tool[/\\]Tool\.cpp 1:14 8$'],
		[r'OtherUser', r'Commented\.cpp [13]:']),
	('rename-file-related', dict(MakeRenameFileCopy(), **{
		#Rename File (step 3) on Engine.h with its related files, Engine.cpp and Engine_Linux.cpp (not EngineCache.h): the
		#files and both projects' items renamed, the 7 #includes changed and saved, Engine.h's tab following it.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h',
		'DEBUG': 'edit:renamefilerelated:CPPEngine.h,edit:printincludes,printprojectfiles,printtabs,printdiskfile:Sub/User.cpp,'
		         'printdiskfile:Tool/Tool.vcxproj,printdiskfile:CPPEngine_Linux.cpp,printdiskfile:Commented.cpp'}),
		[r'^Status: Renamed Engine\.h to CPPEngine\.h and 2 more files: 7 #includes in 7 files, 2 projects\.$',
		 r'^Includes of CPPEngine\.h: 7$', r'^  Sub[/\\]Indented\.cpp 1:16 11$',
		 r'^Project files: Commented\.cpp CPPEngine\.cpp CPPEngine_Linux\.cpp Other[/\\]OtherUser\.cpp Sub[/\\]Angle\.cpp Sub[/\\]Indented\.cpp Sub[/\\]User\.cpp '
		 r'CPPEngine\.h EngineCache\.h Other[/\\]Engine\.h Tool[/\\]Tool\.cpp$',
		 r'^Tabs: >CPPEngine\.h ', r'^#include "\.\./CPPEngine\.h"', r'<ClInclude Include="\.\.\\CPPEngine\.h" />', r'^#include "CPPEngine\.h"',
		 r'^//#include "Engine\.h"$'],
		[r'Rename stopped', r"Can't rename", r'Project files:.* Engine\.h', r'Disk file .*:\n\(none\)']),
	('rename-file-open-follows', dict(MakeRenameFileCopy(), **{
		#An open file renamed with a bookmark in it: the bookmark is in it by its new name, and a line put in above it
		#moves it down, as before the rename (CleanupPlan3 H3: the anchor kept the old name, so the bookmark kept
		#Engine.h and its line, and the file's edits moved nothing).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '10:1',
		'DEBUG': 'command:Bookmarks.Toggle,edit:printbookmarks,edit:renamefile:Motor.h,edit:caret:1:1,edit:tap:Enter,edit:printbookmarks'}),
		[r'^Bookmarks: 1$', r'^  Engine\.h:10$', r'^Status: Renamed Engine\.h to Motor\.h', r'^Bookmarks: 1$', r'^  Motor\.h:11$'],
		[r'^  Engine\.h:1[01]$\n(.*\n)*.*Motor']),
	('rename-file-move-fails', dict(MakeRenameFileLockedCopy(), **{
		#The file can't be renamed on the disk (its folder is locked): nothing is changed, no #include names a file
		#that isn't there, and its tab keeps its name (CleanupPlan3 P6: the #includes were changed and saved first).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'DEBUG': 'edit:renamefile:Motor.h,printtabs,printdiskfile:Engine.cpp,printdiskfile:Sub/User.cpp'}),
		[r"^Status: Rename stopped: \S*Engine\.h couldn't be renamed on the disk\.$", r'^Tabs: >Engine\.h', r'^#include "Engine\.h"$', r'^#include "\.\./Engine\.h"'],
		[r'Motor\.h"', r'^Status: Renamed']),
	('rename-file-git-fails', dict(MakeRenameFileGitLockedCopy(), **{
		#git mv fails (the index is locked): Rename File says what git said (CleanupPlan3 P8: git's errors were kept but
		#never read, so it gave no reason), and nothing is changed.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'DEBUG': 'edit:renamefile:Motor.h,printdiskfile:Engine.cpp'}),
		[r"^Status: Rename stopped: \S*Engine\.h couldn't be renamed on the disk: .*index\.lock", r'^#include "Engine\.h"$'],
		[r'Motor\.h"', r'^Status: Renamed']),
	('rename-file-one', dict(MakeRenameFileCopy(), **{
		#Rename File on Engine.h alone: Engine.cpp keeps its name, and its #include is changed.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'DEBUG': 'edit:renamefile:Motor.h,printprojectfiles,printdiskfile:Engine.cpp'}),
		[r'^Status: Renamed Engine\.h to Motor\.h: 7 #includes in 7 files, 2 projects\.$',
		 r'^Project files: Commented\.cpp Engine\.cpp Engine_Linux\.cpp .* Motor\.h EngineCache\.h', r'^#include "Motor\.h"$'],
		[r'Rename stopped', r'more file']),
	('rename-file-search', dict(MakeRenameFileTextCopy(), **{
		#Rename File with both its searches on (renamefilesearch:ct): Engine.h in Commented.cpp's comment and in
		#Notes.txt, a text file of the project, become Motor.h.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'DEBUG': 'edit:renamefilesearch:ct,edit:renamefile:Motor.h,printstatus,printdiskfile:Notes.txt,printdiskfile:Commented.cpp'}),
		[r'^Status: Renamed Engine\.h to Motor\.h: 7 #includes, 1 in comments and strings, 1 text occurrence in 8 files, 2 projects\.$',
		 r'^Disk file Notes\.txt:$', r'^The engine is declared in Motor\.h\.$', r'^Disk file Commented\.cpp:$', r'^//#include "Motor\.h"$'],
		[r'Rename stopped', r'declared in Engine\.h']),
	('rename-file-case-only', dict(MakeRenameFileCopy(), **{
		#A rename of the case alone (CleanupPlan3 P6's 2): on Windows the file system finds the new name is the old, so
		#it moves by a name of its own first; the #includes, the projects and the tab take the new case.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h',
		'DEBUG': 'edit:renamefile:engine.h,printprojectfiles,printtabs,printdiskfile:Engine.cpp,printdiskfile:Sub/User.cpp'}),
		[r'^Status: Renamed Engine\.h to engine\.h', r'^Project files: .* engine\.h ', r'^Tabs: >?engine\.h', r'^#include "engine\.h"',
		 r'^#include "\.\./engine\.h"'], [r'Rename stopped', r'couldn.t be renamed', r'\.renaming']),
	('rename-file-undo', dict(MakeRenameFileCopy(), **{
		#Undo Across Files undoes all of Rename File (step 4): the files renamed back on the disk, in the projects and in
		#Engine.h's tab, the #includes as they were, saved.  The first press shows a file it changed; the second undoes.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h',
		'DEBUG': 'edit:renamefilerelated:CPPEngine.h,edit:undoall,edit:undoall,printprojectfiles,printtabs,printdiskfile:Sub/User.cpp,printdiskfile:Engine.cpp,'
		         'printdiskfile:Tool/Tool.vcxproj'}),
		[r'^Status: Renamed Engine\.h to CPPEngine\.h and 2 more files: 7 #includes in 7 files, 2 projects\.$',
		 r'^Status: Ctrl\+Z again to undo the change in Commented\.cpp at line 1\.$',
		 r'^Project files: Commented\.cpp Engine\.cpp Engine_Linux\.cpp Other[/\\]OtherUser\.cpp Sub[/\\]Angle\.cpp Sub[/\\]Indented\.cpp Sub[/\\]User\.cpp '
		 r'Engine\.h EngineCache\.h Other[/\\]Engine\.h Tool[/\\]Tool\.cpp$',
		 r'^Tabs: Engine\.h ', r'^#include "\.\./Engine\.h"', r'^#include "Engine\.h"', r'<ClInclude Include="\.\.\\Engine\.h" />'],
		[r"Couldn't rename", r'CPPEngine\.h"', r'Disk file .*:\n\(none\)']),
	('rename-file-redo', dict(MakeRenameFileCopy(), **{
		#Redo Across Files after the undo renames them all again (each pressed twice, the first showing a file changed if
		#it isn't the one active).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h',
		'DEBUG': 'edit:renamefilerelated:CPPEngine.h,edit:undoall,edit:undoall,printprojectfiles,edit:redoall,edit:redoall,printprojectfiles,printtabs,'
		         'printdiskfile:Sub/User.cpp,printdiskfile:CPPEngine.cpp'}),
		[r'^Project files: Commented\.cpp Engine\.cpp ', r'^Project files: Commented\.cpp CPPEngine\.cpp CPPEngine_Linux\.cpp .* CPPEngine\.h EngineCache\.h',
		 r'^Tabs: CPPEngine\.h ', r'^#include "\.\./CPPEngine\.h"', r'^#include "CPPEngine\.h"'],
		[r"Couldn't rename", r'Disk file .*:\n\(none\)']),
	('rename-file-undo-in-file', dict(MakeRenameFileCopy(), **{
		#Control+Z in one of the files Rename File edited undoes the whole of it, the renames too.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'DEBUG': 'edit:renamefilerelated:CPPEngine.h,edit:open:Sub/User.cpp,edit:undo,printprojectfiles,printdiskfile:Tool/Tool.cpp'}),
		[r'^Project files: Commented\.cpp Engine\.cpp Engine_Linux\.cpp .* Engine\.h EngineCache\.h', r'^#include "\.\./Engine\.h"'],
		[r"Couldn't rename", r'Project files:.*CPPEngine', r'CPPEngine\.h"']),
	('rename-file-dialog', dict(MakeRenameFileCopy(), **{
		#Rename File's dialog (step 5), from the editors' Refactor menu, with its ticks as they start: the stem typed over,
		#the related files renamed too, and Engine.h in Commented.cpp's comment, but not on #include lines that aren't
		#Engine.h's (Other/OtherUser.cpp's) or in a comment (Commented.cpp's /* */).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:CPPEngine', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'printmenus,command:Refactor.RenameFile,answered:1,printprojectfiles,printdiskfile:Commented.cpp,printdiskfile:Other/OtherUser.cpp'}),
		[r'^Menu Editor/Refactor: Rename File\.\.\., .*Extract Method', r'^Menu Explorer: Rename\.\.\., Open with System Program, Reformat Code, Optimise #includes, (Copy Name, Copy Full Path, )(Copy Relative Path, )?Always Select Opened File, Open Files with Single Click$',
		 r'^Dialog \[Rename File\] answered OK$',
		 r'^Status: Renamed Engine\.h to CPPEngine\.h and 2 more files: 7 #includes, 1 in comments and strings in 7 files, 2 projects\.$',
		 r'^Project files: Commented\.cpp CPPEngine\.cpp CPPEngine_Linux\.cpp ', r'^//#include "CPPEngine\.h"$', r'^#include "Engine\.h"$'],
		[r'Rename stopped', r"Can't rename"]),
	('rename-file-dialog-cancel', dict(MakeRenameFileCopy(), **{
		#Cancel renames nothing.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:CPPEngine', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'command:Refactor.RenameFile,answered:1,printprojectfiles'}),
		[r'^Dialog \[Rename File\] answered Cancel$', r'^Project files: Commented\.cpp Engine\.cpp Engine_Linux\.cpp '],
		[r'^Status: Renamed']),
	('rename-file-tab-menu', dict(MakeRenameFileCopy(), **{
		#The document tab menu's Rename File renames the file of the tab it was opened for.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Motor', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'tabmenu,command:Document.RenameFile,answered:1,printprojectfiles'}),
		[r'^Status: Renamed Engine\.h to Motor\.h and 2 more files: ', r'^Project files: Commented\.cpp Motor\.cpp Motor_Linux\.cpp '],
		[r'Rename stopped']),
	('rename-file-explorer', dict(MakeRenameFileCopy(), **{
		#Shift+F6 (Rename) with Solution Explorer's keys renames its selected file, as IntelliJ's Project view does.
		'WAIT_INDEX': '1', 'OPEN': 'Sub/User.cpp', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Customer', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:explorer,edit:focus:explorer,command:Refactor.Rename,answered:1,printprojectfiles'}),
		[r'^Dialog \[Rename File\] answered OK$', r'^Status: Renamed User\.cpp to Customer\.cpp: no file refers to it, 1 project\.$',
		 r'^Project files: .* Sub[/\\]Customer\.cpp '],
		[r'Rename stopped', r'Sub/User\.cpp']),
	('rename-file-dialog-taken', dict(MakeRenameFileCopy(), **{
		#A name that is taken, typed in the dialog: nothing is renamed, and the status line says why.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:EngineCache', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:Refactor.RenameFile,answered:1,printprojectfiles'}),
		[r"^Status: Can't rename: EngineCache\.h is already there\.$", r'^Project files: Commented\.cpp Engine\.cpp Engine_Linux\.cpp '],
		[r'^Status: Renamed']),
	('rename-class-files', dict(MakeRenameFileCopy(), **{
		#A class's Rename with its files (step 6): CEngine to CMotor, Engine.h, Engine.cpp and Engine_Linux.cpp to Motor.h,
		#Motor.cpp and Motor_Linux.cpp, the #includes and both projects with them, every file edited saved.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:ctf,edit:rename:CMotor,printprojectfiles,printtabs,printdiskfile:Motor.h,printdiskfile:Motor_Linux.cpp,printdiskfile:Tool/Tool.cpp'}),
		[r'^Status: Renamed CEngine to CMotor: .*  Renamed Engine\.h to Motor\.h and 2 more files: 7 #includes, ',
		 r'^Project files: Commented\.cpp Motor\.cpp Motor_Linux\.cpp Other[/\\]OtherUser\.cpp .* Motor\.h EngineCache\.h Other[/\\]Engine\.h Tool[/\\]Tool\.cpp$',
		 r'^Tabs: >Motor\.h ', r'^class CMotor$', r'^void CMotor::InitPlatform\(void\)$', r'^#include "\.\./Motor\.h"$', r'^\tCMotor\tcEngine;$'],
		[r'Rename stopped', r"Can't rename", r'Disk file .*:\n\(none\)']),
	('rename-class-files-undo', dict(MakeRenameFileCopy(), **{
		#Undo Across Files undoes all of it: the class's name and its files.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:ctf,edit:rename:CMotor,edit:undoall,printprojectfiles,printdiskfile:Engine.h,printdiskfile:Tool/Tool.cpp'}),
		[r'^Project files: Commented\.cpp Engine\.cpp Engine_Linux\.cpp .* Engine\.h EngineCache\.h', r'^class CEngine$', r'^#include "\.\./Engine\.h"$',
		 r'^\tCEngine\tcEngine;$'],
		[r"Couldn't rename", r'Disk file .*:\n\(none\)']),
	('rename-class-no-files', dict(MakeRenameFileCopy(), **{
		#Without the f the files keep their names; a new name without the prefix letter leaves them too.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '5:8', 'DEBUG': 'edit:renamesearch:ct,edit:rename:CMotor,printprojectfiles'}),
		[r'^Status: Renamed CEngine to CMotor: ', r'^Project files: Commented\.cpp Engine\.cpp Engine_Linux\.cpp '],
		[r'Renamed Engine\.h']),
	('rename-class-files-dialog', dict(MakeRenameFileCopy(), **{
		#The Rename dialog of a class with files has Rename files, ticked as it starts, listing them.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '5:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:CMotor', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'rename,answered:1,printprojectfiles'}),
		[r'^Dialog \[Rename\] answered OK$', r'^Status: Renamed CEngine to CMotor: .*  Renamed Engine\.h to Motor\.h and 2 more files: ',
		 r'^Project files: Commented\.cpp Motor\.cpp Motor_Linux\.cpp '],
		[r'Rename stopped', r"Can't rename"]),
	('rename-class-files-digit', dict(MakeRenameDigitCopy(), **{
		#A class whose stem starts with a digit (C65Core's is 65Core) has files too: C65Core to C65C64Core renames 65Core.h
		#and 65Core.cpp to 65C64Core.h and 65C64Core.cpp, not C65CoreCycles or its 65CoreCycles.h.
		'WAIT_INDEX': '1', 'OPEN': '65Core.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:ctf,edit:rename:C65C64Core,printprojectfiles,printdiskfile:65CoreCycles.h,printdiskfile:Main.cpp'}),
		[r'^Status: Renamed C65Core to C65C64Core: .*  Renamed 65Core\.h to 65C64Core\.h and 1 more file: ',
		 r'^Project files: 65C64Core\.cpp Main\.cpp 65C64Core\.h 65CoreCycles\.h$', r'^#include "65C64Core\.h"$', r'^\tC65C64Core\*\tmpcCore;$',
		 r'^\tC65C64Core\t\t\tcCore;$', r'^\tC65CoreCycles\tcCycles;$'],
		[r'Rename stopped', r"Can't rename", r'C65C64CoreCycles', r'65C64CoreCycles']),
	('rename-file-then-class', dict(MakeRenameDigitCopy(), **{
		#After C65Core's files are renamed the projects are made again, so the index finds 65C64Core.h (it couldn't
		#include it, its header directory's list having the old name), and C65CoreCycles, whose header includes it, is
		#renamed with its files straight after.
		'WAIT_INDEX': '1', 'OPEN': '65Core.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:ctf,edit:rename:C65C64Core,waitindex,indexshown,printindexing,edit:open:65CoreCycles.h,edit:caret:6:8,'
		         'edit:rename:C65C64CoreCycles,waitindex,indexshown,printindexing,printprojectfiles'}),
		[r'^Indexing: \d+ ms, 0 units with problems$', r'^Status: Renamed C65CoreCycles to C65C64CoreCycles: .*  Renamed 65CoreCycles\.h to 65C64CoreCycles\.h',
		 r'^Indexing: \d+ ms, 0 units with problems$', r'^Project files: 65C64Core\.cpp Main\.cpp 65C64Core\.h 65C64CoreCycles\.h$'],
		[r'Could not include', r"can't be renamed", r'Rename stopped']),
	('rename-file-then-class-workers', dict(MakeRenameDigitCopy(), **{
		#As rename-file-then-class, the edited files indexed again on worker threads and merged in order, as more than
		#IDE_EDITS_ON_WORKERS are (a refactoring's edit of many; ExistingFacilitiesPlan question 20): the second rename
		#needs the first's files indexed again.
		'WAIT_INDEX': '1', 'OPEN': '65Core.h', 'CARET': '5:8', 'EDITS_ON_WORKERS': '0',
		'DEBUG': 'edit:renamesearch:ctf,edit:rename:C65C64Core,waitindex,indexshown,printindexing,edit:open:65CoreCycles.h,edit:caret:6:8,'
		         'edit:rename:C65C64CoreCycles,waitindex,indexshown,printindexing,printprojectfiles'}),
		[r'^Indexing: \d+ ms, 0 units with problems$', r'^Status: Renamed C65CoreCycles to C65C64CoreCycles: .*  Renamed 65CoreCycles\.h to 65C64CoreCycles\.h',
		 r'^Indexing: \d+ ms, 0 units with problems$', r'^Project files: 65C64Core\.cpp Main\.cpp 65C64Core\.h 65C64CoreCycles\.h$'],
		[r'Could not include', r"can't be renamed", r'Rename stopped']),
	('rename-unsaved-warning', dict(MakeRenameDigitCopy(), **{
		#A scripted rename of a symbol alone leaves its edits unsaved, and the run says so as it ends.
		'WAIT_INDEX': '1', 'OPEN': '65Core.h', 'CARET': '5:8', 'DEBUG': 'edit:renamesearch:ct,edit:rename:C65Kernel,printdiskfile:Main.cpp'}),
		[r'^Status: Renamed C65Core to C65Kernel: ', r'^\tC65Core\t\t\tcCore;$', r'^Unsaved at exit: \d+ files?: .*65Core\.h'], []),
	('rename-saves', dict(MakeRenameDigitCopy(), **{
		#With renamesearch's s each rename: is saved: it is on the disk, and nothing is left unsaved.
		'WAIT_INDEX': '1', 'OPEN': '65Core.h', 'CARET': '5:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:C65Kernel,printdiskfile:Main.cpp'}),
		[r'^Status: Renamed C65Core to C65Kernel: ', r'^\tC65Kernel\t\t\tcCore;$'], [r'Unsaved at exit']),
	('rename-template-family', dict(MakeRenameTemplateCopy(), **{
		#A member a template's body names is renamed with its family (Refactorings.txt, T2): CHolder<M>'s mp->Init() is
		#CFoo::Init in CHolder<CFoo> and CBar::Init in CHolder<CBar>, so CFoo::Init to Begin renames CBar::Init, its
		#definition, its calls and its assembly label too, and the template's one call once.  CLone::Init, which no
		#instance names, keeps its name; so does the miCount the template reads.
		'WAIT_INDEX': '1', 'OPEN': 'Foo.h', 'CARET': '10:8',
		'DEBUG': 'edit:renamable,edit:renamesearch:ct-s,edit:rename:Begin,printdiskfile:Holder.h,printdiskfile:Foo.h,printdiskfile:Bar.h,printdiskfile:Bar.cpp,'
		         'printdiskfile:Lone.h,printdiskfile:Main.cpp,printdiskfile:HolderW65C816.asm'}),
		[r'^Rename: Init \[CFoo::Init\(\)\] at 8 places, 0 overrides$', r'^Rename family: CBar::Init in CHolder::Start$',
		 r'^Status: Renamed Init to Begin: 7 places, 4 in assembly in 7 files\.  CHolder::Start names it and CBar::Init by one name: renamed together\.$',
		 r'^\tvoid\tStart\(void\) \{ mp->Begin\(\); \}$', r'^\tint\t\tTotal\(void\) \{ return mp->miCount; \}$',
		 r'^Disk file Foo\.h:$', r'^\tvoid\tBegin\(void\);$', r'^Disk file Bar\.h:$', r'^\tvoid\tBegin\(void\);$', r'^void CBar::Begin\(void\)$',
		 r'^Disk file Lone\.h:$', r'^\tvoid\tInit\(void\);$',
		 r'^\tcFoo\.Begin\(\);$', r'^\tcBar\.Begin\(\);$', r'^\tcLone\.Init\(\);$',
		 r'^_CFoo__Begin:$', r'^_CBar__Begin:$', r'^_CLone__Init:$', r'^\t\tjsr _CFoo__Begin$', r'^\t\tjsr _CBar__Begin$', r'^\t\tjsr _CLone__Init$'],
		[r'Rename stopped', r"Can't rename", r'CLone::Begin', r'_CLone__Begin']),
	('rename-template-family-from-other', dict(MakeRenameTemplateCopy(), **{
		#From any of the family, and from the template's own call: the same members are renamed.
		'WAIT_INDEX': '1', 'OPEN': 'Bar.cpp', 'CARET': '4:12',
		'DEBUG': 'edit:renamable,edit:open:Holder.h,edit:caret:11:27,edit:renamable,edit:renamesearch:ct-s,edit:rename:Begin,printdiskfile:Foo.h,printdiskfile:Bar.h'}),
		[r'^Rename: Init \[CBar::Init\(\)\] at 8 places, 0 overrides$', r'^Rename family: CFoo::Init in CHolder::Start$',
		 r'^Rename: Init \[C(Foo|Bar)::Init\(\)\] at 8 places, 0 overrides$', r'^Rename family: C(Foo|Bar)::Init in CHolder::Start$',
		 r'^Status: Renamed Init to Begin: 7 places, ', r'^Disk file Foo\.h:$', r'^\tvoid\tBegin\(void\);$', r'^Disk file Bar\.h:$', r'^\tvoid\tBegin\(void\);$'],
		[r'Rename stopped', r"Can't rename"]),
	('rename-template-family-field', dict(MakeRenameTemplateCopy(), **{
		#A field a template's body reads is renamed with the other instances' fields of its name, not CLone's.
		'WAIT_INDEX': '1', 'OPEN': 'Foo.h', 'CARET': '8:8',
		'DEBUG': 'edit:renamable,edit:renamesearch:ct-s,edit:rename:miTotal,printdiskfile:Holder.h,printdiskfile:Bar.cpp,printdiskfile:Lone.cpp'}),
		[r'^Rename family: CBar::miCount in CHolder::Total$', r'^Status: Renamed miCount to miTotal: .*CHolder::Total names it and CBar::miCount by one name: renamed together\.$',
		 r'^\tint\t\tTotal\(void\) \{ return mp->miTotal; \}$', r'^\tmiTotal = 1;$', r'^\tmiCount = 2;$'],
		[r'Rename stopped', r"Can't rename"]),
	('rename-template-family-dialog', dict(MakeRenameTemplateCopy(), **{
		#The Rename dialog says what is renamed with it and why.
		'WAIT_INDEX': '1', 'OPEN': 'Foo.h', 'CARET': '10:8', 'SETTINGS': MakeSettingsFile(), 'DIALOG_KEYS': 'type:Begin', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'rename,answered:1,edit:open:Bar.h,edit:caret:10:8,edit:print'}),
		[r'^Dialog \[Rename\] answered OK$', r'^Status: Renamed Init to Begin: .*CHolder::Start names it and CBar::Init by one name: renamed together\.$',
		 r'Bar\.h \* \(focus\) line 10: \[\tvoid\tBegin\(void\);\]$'],
		[r'Rename stopped', r"Can't rename"]),
	('rename-no-family', dict(MakeRenameTemplateCopy(), **{
		#A member no template names (CLone::Init) is renamed alone, and nothing is said of a family.
		'WAIT_INDEX': '1', 'OPEN': 'Lone.h', 'CARET': '10:8', 'DEBUG': 'edit:renamable,edit:renamesearch:ct-s,edit:rename:Begin,printdiskfile:Foo.h,printdiskfile:Holder.h'}),
		[r'^Rename: Init \[CLone::Init\(\)\] at 3 places, 0 overrides$', r'^Status: Renamed Init to Begin: 3 places, 2 in assembly in 4 files\.$',
		 r'^\tvoid\tInit\(void\);$', r'^\tvoid\tStart\(void\) \{ mp->Init\(\); \}$'],
		[r'Rename family', r'by one name']),
	('safe-delete-macro', dict(MakeMacroSymbolsCopy(), **{
		#Safe Delete of a macro nothing uses (NavigationGapsPlan.txt L5), offered at its #define: the whole directive,
		#its continuation line and the comment over it go, as a declaration's lines would.
		'WAIT_INDEX': '1', 'OPEN': 'Limits.h', 'CARET': '15:9',
		'DEBUG': 'edit:renamesearch:---s,edit:contextactions,edit:safedelete,printdisklines:Limits.h'}),
		[r'^Context actions: .*Safe Delete\.\.\.$', r'^Safe Delete: UNUSED_PAIR \[#UNUSED_PAIR\], 1 symbol, no usages$', r'^  takes out Limits\.h 14:1-19:1$',
		 r'^Status: Deleted UNUSED_PAIR: 1 #define in 1 file\.$', r'^12\|#endif$', r'^13\|$', r'^14\|int Count\(void\);$', r'^17 lines$'], [r'UNUSED_PAIR\(a']),
	('safe-delete-macro-anyway', dict(MakeMacroSymbolsCopy(), **{
		#A used macro deleted anyway: its #define and its #undef go, and what is left using it is its uses.
		'WAIT_INDEX': '1', 'OPEN': 'Limits.h', 'CARET': '5:9', 'DEBUG': 'edit:renamesearch:---s,edit:safedelete:anyway,printdisklines:Main.cpp'}),
		[r'^Safe Delete: MAX_ITEMS \[#MAX_ITEMS\], 1 symbol, 4 usages$', r'^  takes out Limits\.h 5:1-6:1$', r'^  takes out Main\.cpp 16:1-18:1$',
		 r'^Status: Deleted MAX_ITEMS: 1 #define and 1 #undef in 2 files\.  Left using it: 4 usages\.$', r'^14\|\}$', r'^15\|$', r'^16\|#define JOIN'],
		[r'#undef MAX_ITEMS']),
	('safe-delete-macro-uses', dict(MakeMacroSymbolsCopy(), **{
		#A use ## pasting makes is a use, and is said to be one; a macro the configuration defines can't be deleted;
		#a #define in inactive code is left, and counted (decision 8).
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '19:9',
		'DEBUG': 'edit:renamesearch:---s,edit:safedelete,edit:caret:21:9,edit:safedelete,edit:open:Limits.h,edit:caret:9:9,edit:safedelete'}),
		[r'^Safe Delete: SIZE_A \[#SIZE_A\], 1 symbol, 1 usage \(1 made by ## pasting\)$', r'^  used at Main\.cpp 20:16$', r'^Safe Delete: not deleted, it is used$',
		 r"^Safe Delete: LIST_CHECKED \[#LIST_CHECKED\] can't be deleted: it is defined by the configuration or the compiler, not by a #define$",
		 r'^Safe Delete: LIST_SIZE \[#LIST_SIZE\], 1 symbol, 1 usage, 1 #define in inactive code left$', r'^  takes out Limits\.h 9:1-10:1$',
		 r'^  used at List\.cpp 4:14$'], [r'^Status: Deleted']),
	('safe-delete-function', dict(MakeSafeDeleteCopy(), **{
		#Safe Delete (Refactorings.txt, 1) of a member function nothing calls: its declaration's line in the class and its
		#definition with the comment over it are taken out, the functions around it left two blank lines apart as they
		#were.  Its parameter and its local go with it.  printdisklines numbers the lines, so what is left is exact.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '26:9',
		'DEBUG': 'edit:renamesearch:---s,edit:safedelete,printdisklines:Shape.h,printdisklines:Shape.cpp'}),
		[r'^Safe Delete: CShape::Unused \[CShape::Unused\(int\)\], 4 symbols, no usages$', r'^  takes out Shape\.h 26:1-27:1$', r'^  takes out Shape\.cpp 38:1-52:1$',
		 r'^Status: Deleted CShape::Unused: 2 declarations and definitions in 2 files, with 3 things declared in it\.$',
		 r'^25\|\tint\t\tArea\(void\);$', r'^26\|\tvirtual void\tDraw\(void\);$', r'^27\|\};$', r'^54 lines$',
		 r'^35\|\}$', r'^36\|$', r'^37\|$', r'^38\|/+$', r'^39\|//$', r'^40\|//$', r'^41\|/+$', r'^42\|void CShape::Draw\(void\)$'],
		[r'\|.*Unused\(int', r'Safe Delete stopped', r'not deleted']),
	('safe-delete-unparsed-unit', dict(MakeSafeDeleteUnparsedCopy(), **{
		#A unit that didn't parse names the function in its code (RefactoringGapsPlan.txt A1): the index has no place
		#there, so it is found as text and is a usage, said to be one in a unit that didn't parse.  Its name in the
		#unit's comment and string isn't one.  Nothing is deleted.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '26:9', 'DEBUG': 'edit:renamesearch:---s,edit:safedelete,printdisklines:Shape.h'}),
		[r"^Safe Delete: CShape::Unused \[CShape::Unused\(int\)\], 4 symbols, 1 usage \(1 in Broken\.cpp, which didn't parse\)$", r'^  used at Broken\.cpp 8:18$',
		 r'^Safe Delete: not deleted, it is used$', r'^26\|\tint\t\tUnused\(int iScale\);$'],
		[r'^Status: Deleted', r'used at Broken\.cpp [47]:']),
	('rename-unparsed-unit', dict(MakeSafeDeleteUnparsedCopy(), **{
		#Rename of it: the index's places are renamed, and the status line says a place is left in the unit that didn't
		#parse.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '26:9', 'DEBUG': 'edit:renamesearch:---s,edit:rename:Spare,edit:saveall,printdisklines:Broken.cpp'}),
		[r"^Status: Renamed Unused to Spare: 2 places in 2 files\.  1 place in Broken\.cpp, which didn't parse, is left: rename there by hand\.$",
		 r'^8\|\treturn pcShape->Unused\(3;$'],
		[]),
	('rename-unparsed-unit-text', dict(MakeSafeDeleteUnparsedCopy(), **{
		#With the search for text occurrences that place is renamed as one, and nothing is said to be left.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '26:9', 'DEBUG': 'edit:renamesearch:-t-s,edit:rename:Spare,edit:saveall,printdisklines:Broken.cpp'}),
		[r'^Status: Renamed Unused to Spare: 2 places, 1 text occurrence in 3 files\.$', r'^7\|\tLog\("Unused"\);$', r'^8\|\treturn pcShape->Spare\(3;$'],
		[r'is left']),
	('safe-delete-enumerator-rows', dict(MakeSafeDeleteRowsCopy(), **{
		#An enumerator's rows go with it (RefactoringGapsPlan.txt A2): the arrays whose bound is the enum's count and
		#that have a row for each enumerator lose the row at its place, the last with the comma before it, one in the
		#middle with the comma after it.  An array with fewer rows is left as it is.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '12:2',
		'DEBUG': 'edit:renamesearch:---s,edit:safedelete,edit:caret:11:2,edit:safedelete:anyway,printdisklines:Shape.h,printdisklines:Shape.cpp'}),
		[r'^Safe Delete: EShapeKind::SK_Spare \[EShapeKind::SK_Spare\], 1 symbol, no usages, with its rows of gaszKindNames and gaiKindSides$',
		 r'^  takes out Shape\.h 12:1-13:1$', r'^  takes out Shape\.cpp 115:1-116:1$', r'^  takes out Shape\.cpp 117:41-117:44$',
		 r'^Status: Deleted EShapeKind::SK_Spare: 1 declaration in 2 files, with its rows of gaszKindNames and gaiKindSides\.$',
		 r'^  takes out Shape\.cpp 114:1-115:1$', r'^  takes out Shape\.cpp 116:38-116:41$',
		 r'^Status: Deleted EShapeKind::SK_Square: 1 declaration in 2 files, with its rows of gaszKindNames and gaiKindSides\.  Left using it: 1 usage\.$',
		 r'^10\|\tSK_Circle,$', r'^11\|\tSK_NumKinds,$', r'^12\|\};$',
		 r'^111\|const char\*\tgaszKindNames\[SK_NumKinds\] =$', r'^113\|\t"circle",$', r'^114\|\};$',
		 r'^115\|int\t\t\tgaiKindSides\[SK_NumKinds\] = \{ 0 \};$', r'^116\|int\t\t\tgaiKindFew\[SK_NumKinds\] = \{ 1 \};$'],
		[r'rows? of .*gaiKindFew']),
	('safe-delete-leaves-unused', dict(MakeSafeDeleteLeftCopy(), **{
		#What only the deleted function used is said (RefactoringGapsPlan.txt A3): the static table and the static
		#function nothing else names, not the one another function calls.  They are left.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.cpp', 'CARET': '114:5', 'DEBUG': 'edit:renamesearch:---s,edit:safedelete,printdisklines:Shape.cpp'}),
		[r'^Safe Delete: Lookup \[Lookup\(int\)\], 2 symbols, no usages$', r'^  leaves unused gaiLookups$', r'^  leaves unused Scale$',
		 r'^Status: Deleted Lookup: 1 declaration in 1 file, with 1 thing declared in it\.  Nothing else uses gaiLookups and Scale\.$',
		 r'^111\|static int\tgaiLookups\[3\] = \{ 1, 2, 3 \};$', r'^112\|static int Scale\(int i\)', r'^114\|int Other\(void\)'],
		[r'unused Shared', r'uses .*Shared']),
	('safe-delete-asks-unused', dict(MakeSafeDeleteChainCopy(), **{
		#The command asks whether what the deletion leaves unused is deleted too, as IntelliJ does (question 8): the
		#table and the function only Lookup named, each ticked, then the function only that function called.  All are
		#taken out with it, and one undo puts all of it back.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.cpp', 'CARET': '115:5', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|OK|OK',
		'DEBUG': 'command:Refactor.SafeDelete,answered:3,printstatus,edit:saveall,printdisklines:Shape.cpp,command:Edit.Undo,edit:saveall,printdisklines:Shape.cpp'}),
		[r'^Dialog \[Safe Delete\] answered OK$', r'^Dialog \[Unused Symbols\] answered OK$', r'^Dialog \[Unused Symbols\] answered OK$',
		 r'^Status: Deleted Lookup: 1 declaration in 1 file, with 1 thing declared in it\.  Deleted with it: gaiLookups, Scale and Half\.$',
		 r'^111\|static int Shared\(int i\)', r'^112\|int Other\(void\)', r'^112 lines$',
		 r'^111\|static int\tgaiLookups\[3\] = \{ 1, 2, 3 \};$', r'^112\|static int Half\(int i\)', r'^113\|static int Scale\(int i\)', r'^115\|int Lookup\(int iKind\)', r'^116 lines$'],
		[r'Nothing else uses']),
	('safe-delete-asks-unused-keep', dict(MakeSafeDeleteChainCopy(), **{
		#Keep leaves them: only the function is deleted, and the status line names what nothing else uses.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.cpp', 'CARET': '115:5', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|Cancel',
		'DEBUG': 'command:Refactor.SafeDelete,answered:2,printstatus,edit:saveall,printdisklines:Shape.cpp'}),
		[r'^Dialog \[Safe Delete\] answered OK$', r'^Dialog \[Unused Symbols\] answered Cancel$',
		 r'^Status: Deleted Lookup: 1 declaration in 1 file, with 1 thing declared in it\.  Nothing else uses gaiLookups and Scale\.$',
		 r'^111\|static int\tgaiLookups\[3\] = \{ 1, 2, 3 \};$', r'^113\|static int Scale\(int i\)', r'^115\|int Other\(void\)', r'^115 lines$'],
		[r'Deleted with it', r'int Lookup']),
	('safe-delete-asks-unused-some', dict(MakeSafeDeleteChainCopy(), **{
		#A tick taken off keeps that one: the table goes with the function, Scale stays (so Half, which it calls, isn't
		#asked about), and it isn't asked about again.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.cpp', 'CARET': '115:5', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|OK', 'DIALOG_KEYS': '|tab,space',
		'DEBUG': 'command:Refactor.SafeDelete,answered:2,printstatus,edit:saveall,printdisklines:Shape.cpp'}),
		[r'^Dialog \[Safe Delete\] answered OK$', r'^Dialog \[Unused Symbols\] answered OK$',
		 r'^Status: Deleted Lookup: 1 declaration in 1 file, with 1 thing declared in it\.  Deleted with it: gaiLookups\.  Nothing else uses Scale\.$',
		 r'^111\|static int Half\(int i\)', r'^112\|static int Scale\(int i\)', r'^114\|int Other\(void\)', r'^114 lines$'],
		[r'gaiLookups\[3\]', r'int Lookup']),
	('safe-delete-extern-c', dict(MakeNamespacesCopy(), **{
		#Safe Delete of a function declared extern "C" without braces (only the assembly calls it, so anyway): the
		#extern "C" goes with it.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '37:19', 'DEBUG': 'edit:safedelete:anyway,edit:saveall,printdisklines:Shapes.h'}),
		[r'^  takes out Shapes\.h 37:1-38:1$', r'^Status: Deleted Drawing::Clear: 1 declaration in 1 file\.',
		 r'^35\|\tvoid\tPlot\(Geometry::CPoint\* pcPoint\);$', r'^36\|$', r'^37\|\}$', r'^40 lines$'],
		[r'extern "C"', r'Unsaved']),
	('safe-delete-used', dict(MakeSafeDeleteCopy(), **{
		#What is used isn't deleted: the usages are listed, and the files are as they were.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '23:9', 'DEBUG': 'edit:renamesearch:---s,edit:safedelete,printdisklines:Shape.h'}),
		[r'^Safe Delete: CShape::Init \[CShape::Init\(\)\], 1 symbol, 2 usages$', r'^  used at Main\.cpp 12:9$', r'^  used at Main\.cpp 16:11$',
		 r'^Safe Delete: not deleted, it is used$', r'^23\|\tvoid\tInit\(void\);$', r'^55 lines$'],
		[r'^Status: Deleted']),
	('safe-delete-anyway', dict(MakeSafeDeleteCopy(), **{
		#Deleted anyway, the status line says what is left using it.  One declarator of two goes with its comma.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '20:17', 'DEBUG': 'edit:renamesearch:---s,edit:safedelete:anyway,printdisklines:Shape.h'}),
		[r'^Safe Delete: CShape::miHeight \[CShape::miHeight\], 1 symbol, 1 usage$', r'^  takes out Shape\.h 20:14-20:24$', r'^  used at Shape\.cpp 14:2$',
		 r'^Status: Deleted CShape::miHeight: 1 declaration in 1 file\.  Left using it: 1 usage\.$', r'^20\|\tint\t\tmiWidth;$', r'^55 lines$'],
		[r'miHeight;']),
	('safe-delete-class', dict(MakeSafeDeleteCopy(), **{
		#A class nothing else uses goes with its members' definitions (their uses of each other aren't usages) and the
		#comment over it.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '39:8', 'DEBUG': 'edit:renamesearch:---s,edit:safedelete,printdisklines:Shape.h,printdisklines:Shape.cpp'}),
		[r'^Safe Delete: CLonely \[CLonely\], 4 symbols, no usages$', r'^  takes out Shape\.h 38:1-49:1$',
		 r'^Status: Deleted CLonely: 3 declarations and definitions in 2 files, with 3 things declared in it\.$',
		 r'^35\|\};$', r'^36\|$', r'^37\|$', r'^38\|typedef int\tTSpare;$', r'^44 lines$',
		 r'^67\|\}$', r'^68\|$', r'^69\|$', r'^70\|/+$', r'^75\|int UnusedFunction\(int iValue\)$'],
		[r'\|.*CLonely', r'\|.*Nothing uses it but itself', r'not deleted']),
	('safe-delete-files', dict(MakeSafeDeleteCopy(), **{
		#A class whose files have nothing else: they are deleted with it, off the disk and out of the project, and
		#the #include of its header goes from the file that has it.  Undo makes them again as they were and puts the
		#include back; redo deletes them again.
		'WAIT_INDEX': '1', 'OPEN': 'Lone.h', 'CARET': '6:8',
		'DEBUG': 'edit:renamesearch:---s,edit:safedelete,printprojectfiles,printdisklines:Lone.h,printdisklines:Lone.cpp,printdisklines:LoneUser.cpp,edit:open:LoneUser.cpp,edit:undoall,edit:undoall,printprojectfiles,'
				 'printdisklines:Lone.h,printdisklines:LoneUser.cpp,edit:redoall,edit:redoall,printprojectfiles,printdisklines:Lone.cpp,printdisklines:LoneUser.cpp'}),
		[r'^Safe Delete: CLone \[CLone\], 4 symbols, no usages$', r'^  leaves nothing in Lone\.h$', r'^  leaves nothing in Lone\.cpp$',
		 r'^Status: Deleted CLone and Lone\.h and Lone\.cpp, which had nothing else, with 3 things declared in it\.$',
		 r'^Project files: Extra\.cpp LoneUser\.cpp Main\.cpp Shape\.cpp Extra\.h Shape\.h ShapeW65C816\.asm$',
		 r'^Disk lines Lone\.h:$', r'^\(none\)$', r'^Disk lines Lone\.cpp:$', r'^\(none\)$', r'^1\|#include "Shape\.h"$', r'^2\|$', r'^11 lines$',
		 r'^Project files: Extra\.cpp Lone\.cpp LoneUser\.cpp Main\.cpp Shape\.cpp Extra\.h Lone\.h Shape\.h ShapeW65C816\.asm$',
		 r'^6\|class CLone$', r'^16 lines$', r'^1\|#include "Shape\.h"$', r'^2\|#include "Lone\.h"$', r'^12 lines$',
		 r'^Project files: Extra\.cpp LoneUser\.cpp Main\.cpp Shape\.cpp Extra\.h Shape\.h ShapeW65C816\.asm$',
		 r'^Disk lines Lone\.cpp:$', r'^\(none\)$', r'^11 lines$'],
		[]),
	('safe-delete-files-delete-fails', dict(MakeSafeDeleteLockedCopy(), **{
		#The class's files can't be deleted (their folder is locked): the #include of its header stays, its tab stays
		#open with what was taken out of it, and the status says the files weren't deleted (CleanupPlan3 P6: the
		##include went and the tab was closed before the delete was tried).
		'WAIT_INDEX': '1', 'OPEN': 'Lone.h', 'CARET': '6:8',
		'DEBUG': 'edit:renamesearch:---s,edit:safedelete,printtabs,edit:open:LoneUser.cpp,edit:caret:2:1,edit:print'}),
		[r"^Status: Deleted CLone: .*Lone\.h and Lone\.cpp couldn't be deleted", r'^Tabs: .*Lone\.h', r'LoneUser\.cpp (\(focus\) )?line 2: \[#include "Lone\.h"\]'],
		[r'which had nothing else']),
	('safe-delete-class-used', dict(MakeSafeDeleteCopy(), **{
		#A class's usages are its members' too, and its labels in assembly; a class derived from it uses it.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '17:8', 'DEBUG': 'edit:safedelete'}),
		[r'^Safe Delete: CShape \[CShape\], 12 symbols, 5 usages, 1 in assembly$', r'^  used at Shape\.h 31:24$', r'^  used at Main\.cpp 6:2$',
		 r'^  used at Main\.cpp 18:29$', r'^Safe Delete: not deleted, it is used$'],
		[r'^Status: Deleted']),
	('safe-delete-overridden', dict(MakeSafeDeleteCopy(), **{
		#A virtual function a derived class overrides: the override's declaration and definition are usages.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '27:17', 'DEBUG': 'edit:safedelete'}),
		[r'^Safe Delete: CShape::Draw \[CShape::Draw\(\)\], 1 symbol, 2 usages \(1 function overrides it\)$', r'^  used at Shape\.h 34:7$', r'^  used at Shape\.cpp 65:15$',
		 r'^Safe Delete: not deleted, it is used$'],
		[r'^Status: Deleted']),
	('safe-delete-override', dict(MakeSafeDeleteCopy(), **{
		#The override itself overrides nothing below it: it has no usages and goes.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '34:8', 'DEBUG': 'edit:renamesearch:---s,edit:safedelete,printdisklines:Shape.h'}),
		[r'^Safe Delete: CCircle::Draw \[CCircle::Draw\(\)\], 1 symbol, no usages$', r'^Status: Deleted CCircle::Draw: 2 declarations and definitions in 2 files\.$',
		 r'^31\|class CCircle : public CShape$', r'^33\|public:$', r'^34\|\};$'],
		[r'override;', r'not deleted']),
	('safe-delete-assembly', dict(MakeSafeDeleteCopy(), **{
		#A function only hand written assembly calls, by its label, is used.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '24:9', 'DEBUG': 'edit:safedelete'}),
		[r'^Safe Delete: CShape::Kill \[CShape::Kill\(\)\], 1 symbol, 1 in assembly$', r'^Safe Delete: not deleted, it is used$'],
		[r'^Status: Deleted']),
	('safe-delete-others', dict(MakeSafeDeleteCopy(), **{
		#An enumerator with its line; a typedef; a function that only calls itself, its declaration and its definition; a
		#global's extern declaration and its definition; a class only ever declared; a local.  A parameter is Change
		#Signature's.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:26:20,edit:safedelete,edit:caret:52:13,edit:safedelete,edit:caret:50:7,edit:safedelete,edit:caret:49:13,edit:safedelete,'
		         'edit:caret:12:3,edit:safedelete,edit:caret:5:8,edit:safedelete,edit:open:Main.cpp,edit:caret:9:10,edit:safedelete,'
		         'printdisklines:Shape.h,printdisklines:Shape.cpp,printdisklines:Main.cpp'}),
		[r"^Safe Delete: iScale \[@.*Shape\.h:26:14:iScale\] can't be deleted: a parameter is removed by changing its function's signature$",
		 r'^Status: Deleted giUnused: 2 declarations and definitions in 2 files\.$',
		 r'^Status: Deleted UnusedFunction: 2 declarations and definitions in 2 files, with 2 things declared in it\.$',
		 r'^Status: Deleted TSpare: 1 declaration in 1 file\.$', r'^Status: Deleted EShapeKind::SK_Spare: 1 declaration in 1 file\.$',
		 r'^Status: Deleted CUnused: 1 declaration in 1 file\.$', r'^Status: Deleted iUnusedLocal: 1 declaration in 1 file\.$',
		 r'^Disk lines Shape\.h:$', r'^2\|#define __SHAPE_H__$', r'^3\|$', r'^4\|$', r'^5\|enum EShapeKind$', r'^7\|\tSK_Circle,$', r'^8\|\tSK_Square,$', r'^9\|\};$',
		 r'^42\|\};$', r'^43\|$', r'^44\|$', r'^45\|int\t\tUsedFunction\(int iValue\);$', r'^46\|$', r'^47\|$', r'^48\|#endif // __SHAPE_H__$', r'^48 lines$',
		 r'^Disk lines Shape\.cpp:$', r'^1\|#include "Shape\.h"$', r'^2\|$', r'^3\|$', r'^4\|/+$', r'^8\|void CShape::Init\(void\)$',
		 r'^91\|int UsedFunction\(int iValue\)$', r'^94 lines$',
		 r'^Disk lines Main\.cpp:$', r'^8\|\tEShapeKind\teKind;$', r'^9\|$', r'^10\|\t//UnusedFunction'],
		[r'not deleted', r'Safe Delete stopped', r'\|.*giUnused', r'\|.*SK_Spare', r'\|.*CUnused', r'\|typedef', r'\|.*iUnusedLocal', r'\|int UnusedFunction']),
	('safe-delete-searches', dict(MakeSafeDeleteCopy(), **{
		#As IntelliJ's searches: the name in a comment or a string is a usage when they are searched, and not otherwise.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '50:7',
		'DEBUG': 'edit:safedeletesearch:c-,edit:safedelete,edit:caret:49:13,edit:safedelete,edit:safedeletesearch:--,edit:safedeletable'}),
		[r'^Safe Delete: UnusedFunction \[UnusedFunction\(int\)\], 3 symbols, 1 in comments and strings$', r'^Safe Delete: not deleted, it is used$',
		 r'^Safe Delete: TSpare \[TSpare\], 1 symbol, 1 in comments and strings$', r'^Safe Delete: not deleted, it is used$',
		 r'^Safe Delete: TSpare \[TSpare\], 1 symbol, no usages$'],
		[r'^Status: Deleted']),
	('safe-delete-dialog', dict(MakeSafeDeleteCopy(), **{
		#The dialog, then the deletion, when nothing uses it.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '26:9', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'safedelete,answered:1,printstatus'}),
		[r'^Dialog \[Safe Delete\] answered OK$', r'^Status: Deleted CShape::Unused: 2 declarations and definitions in 2 files, with 3 things declared in it\.$'],
		[r'Usages Detected']),
	('safe-delete-dialog-usages', dict(MakeSafeDeleteCopy(), **{
		#Used: Usages Detected says how much, and View Usages shows them in Find Usages with nothing deleted.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '23:9', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|View Usages',
		'DEBUG': 'safedelete,answered:2,edit:printusages,printstatus'}),
		[r'^Dialog \[Safe Delete\] answered OK$', r'^Dialog \[Usages Detected\] answered View Usages$', r'Main\.cpp'],
		[r'^Status: Deleted']),
	('safe-delete-dialog-anyway', dict(MakeSafeDeleteCopy(), **{
		#Delete Anyway deletes it; Cancel in the first dialog does nothing.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '23:9', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK|OK|Cancel',
		'DEBUG': 'safedelete,answered:2,printstatus,edit:caret:25:9,safedelete,answered:3,printstatus'}),
		[r'^Dialog \[Usages Detected\] answered OK$', r'^Status: Deleted CShape::Init: 2 declarations and definitions in 2 files\.  Left using it: 2 usages\.$',
		 r'^Dialog \[Safe Delete\] answered Cancel$', r'^Status line: Deleted CShape::Init'],
		[r'Deleted CShape::Area']),
	('safe-delete-namespace', dict(MakeSafeDeleteCopy(), **{
		#A namespace goes with what is in it, a function's definition outside it too; an alias.
		'WAIT_INDEX': '1', 'OPEN': 'Extra.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:46:8,edit:safedelete,edit:caret:5:12,edit:safedelete,printdisklines:Extra.h,printdisklines:Extra.cpp'}),
		[r'^Safe Delete: TWord \[TWord\], 1 symbol, no usages$', r'^Status: Deleted TWord: 1 declaration in 1 file\.$',
		 r'^Safe Delete: NSpare \[NSpare\], 6 symbols, no usages$', r'^  takes out Extra\.h 5:1-17:1$', r'^  takes out Extra\.cpp 4:1-14:1$',
		 r'^Status: Deleted NSpare: 2 declarations and definitions in 2 files, with 5 things declared in it\.$',
		 r'^Disk lines Extra\.h:$', r'^2\|#define __EXTRA_H__$', r'^3\|$', r'^4\|$', r'^5\|template<class M>$', r'^6\|M Largest\(M a, M b\)$',
		 r'^31\|\}$', r'^32\|$', r'^33\|$', r'^34\|#endif // __EXTRA_H__$', r'^34 lines$',
		 r'^Disk lines Extra\.cpp:$', r'^1\|#include "Extra\.h"$', r'^2\|$', r'^3\|$', r'^4\|/+$', r'^8\|int UseBox\(void\)$'],
		[r'\|.*NSpare', r'\|.*TWord', r'\|.*CInside', r'not deleted']),
	('safe-delete-template', dict(MakeSafeDeleteCopy(), **{
		#In templates (Refactorings.txt, "In a template"): a function template goes with its template<...> line; a class
		#template's member defined outside it goes with its own template<...> and the comment over it; what an instance
		#uses is used (CBox<int>'s Set and Get in Extra.cpp), and so is what the template's own body uses (mItem).
		'WAIT_INDEX': '1', 'OPEN': 'Extra.h',
		'DEBUG': 'edit:renamesearch:---s,edit:caret:31:8,edit:safedelete,edit:caret:28:5,edit:safedelete,edit:caret:25:8,edit:safedelete,edit:caret:18:4,edit:safedelete,'
		         'printdisklines:Extra.h'}),
		[r'^Safe Delete: CBox::Set \[CBox::Set\(M\)\], 4 symbols, 1 usage$', r'^  takes out Extra\.h 31:1-32:1$', r'^  takes out Extra\.h 35:1-46:1$', r'^  used at Extra\.cpp 22:7$',
		 r'^Safe Delete: not deleted, it is used$',
		 r'^Safe Delete: CBox::mItem \[CBox::mItem\], 1 symbol, 2 usages$', r'^  used at Extra\.h 30:24$', r'^  used at Extra\.h 42:2$', r'^Safe Delete: not deleted, it is used$',
		 r'^Safe Delete: CBox \[CBox\], 8 symbols, 3 usages$', r'^Safe Delete: not deleted, it is used$',
		 r'^Safe Delete: Largest \[Largest\(M, M\)\], 4 symbols, no usages$', r'^  takes out Extra\.h 17:1-24:1$',
		 r'^Status: Deleted Largest: 1 declaration in 1 file, with 3 things declared in it\.$',
		 r'^14\|\}$', r'^15\|$', r'^16\|$', r'^17\|template<class M>$', r'^18\|class CBox$', r'^42 lines$'],
		[r'\|.*Largest']),
	('safe-delete-template-instance', dict(MakeRenameTemplateCopy(), **{
		#A member only a template's body names, through an instance, is used (T1): CFoo::Init by CHolder<CFoo>'s
		#mp->Init(), as well as by main.
		'WAIT_INDEX': '1', 'OPEN': 'Foo.h', 'CARET': '10:8', 'DEBUG': 'edit:safedelete'}),
		[r'^Safe Delete: CFoo::Init \[CFoo::Init\(\)\], 1 symbol, 2 usages, 2 in assembly$', r'^  used at Holder\.h 11:25$', r'^Safe Delete: not deleted, it is used$'],
		[r'^Status: Deleted']),
	('safe-delete-undo', dict(MakeSafeDeleteCopy(), **{
		#One Undo Across Files puts back everything a deletion took out, in every file.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '39:8',
		'DEBUG': 'edit:safedelete,edit:undoall,edit:renamesearch:---s,edit:caret:21:9,edit:safedelete,printdisklines:Shape.h,printdisklines:Shape.cpp'}),
		[r'^Status: Deleted CLonely: 3 declarations and definitions in 2 files, with 3 things declared in it\.$', r'^Status: Deleted CShape::miSpare: 1 declaration in 1 file\.$',
		 r'^37\|//Nothing uses it but itself\.$', r'^38\|class CLonely$', r'^54 lines$', r'^74\|void CLonely::Init\(void\)$', r'^84\|int CLonely::Get\(void\)$', r'^108 lines$'],
		[r'Safe Delete stopped']),
	('rename-file-unsafe-name', dict(MakeMoveMembersAmpersandCopy(), **{
		#Rename File to a name with an &, and of a file whose name has one: both refused, the project as it was
		#(CleanupPlan3 P1: the second moved the file and left the project naming Q&A.h, saying it had renamed it).
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h',
		'DEBUG': 'edit:renamefile:Q&B.h,edit:open:Q&A.h,edit:renamefile:QandA.h,printprojectfiles'}),
		[r"Q&B\.h: a project can't name a file with &", r"Q&A\.h: a project can't name a file with &", r'^Project files: .*Q&A\.h'],
		[r'QandA\.h', r'Q&B\.h(?!:)']),
	('rename-assembly-class', dict(MakeRenameAssemblyCopy(), **{
		#A class renamed in hand written assembly's labels (_CEngine__Init, __0, __2), in parameter lists with its length
		#(FPC7CEngine to FPC6CMotor), in generated layout constants (SIZEOF_CEngine, CEngine_miSpeed: in the assembly, the
		#.inc and a C++ string) and in comments; not CEngineCache's labels or constants, or an assembly string.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:ct-s,edit:rename:CMotor,printdiskfile:EngineW65C816.asm,printdiskfile:EngineLayout.inc,printdiskfile:Engine.cpp'}),
		[r'^Status: Renamed CEngine to CMotor: .*, 16 in assembly in 4 files\.$', r"^; CMotor's functions in assembly", r'^_CMotor__0:$', r'^_CMotor__Init:$',
		 r'^\t\tjsr _CEngineCache__Init$', r'^_CMotor__Run__Fi:$', r'^_CMotor__Mix__Fi:$', r'^\t\tlda CMotor_miSpeed,x$', r'^\t\tldy #SIZEOF_CMotor$', r'^_CMotor__Mix__Fl:$', r'^_CPart__Attach__FPC6CMotor:$', r'^_EngineCount__FPC6CMotor:$', r'^\t\tlda #<_CMotor__2$',
		 r'^_CEngineCache__Init:$', r'^\t\t\.byte "CEngine", 0$',
		 r'^CMotor_miSpeed = 0x0$', r'^SIZEOF_CMotor = 0x2$', r'^CEngineCache_miSpeed = 0x0$', r'^SIZEOF_CEngineCache = 0x2$',
		 r'^const char\* gszEngineSpeed = "CMotor_miSpeed";$'],
		[r'_CEngine__', r'7CEngine', r'CMotorCache', r'CEngine_miSpeed', r'SIZEOF_CEngine\b']),
	('rename-assembly-field', dict(MakeRenameAssemblyCopy(), **{
		#A field renamed in generated layout constants, its class's (CEngine_miSpeed) not another's (CEngineCache_miSpeed).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '8:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:miPace,printdiskfile:EngineW65C816.asm,printdiskfile:EngineLayout.inc'}),
		[r'^Status: Renamed miSpeed to miPace: .*, 2 in assembly in 4 files\.$', r'^\t\tlda CEngine_miPace,x$', r'^CEngine_miPace = 0x0$', r'^CEngineCache_miSpeed = 0x0$'],
		[r'CEngine_miSpeed', r'CEngineCache_miPace']),
	('rename-assembly-member', dict(MakeRenameAssemblyCopy(), **{
		#A member function: _CEngine__Init, not _CEngineCache__Init.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '10:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Start,printdiskfile:EngineW65C816.asm'}),
		[r'^Status: Renamed Init to Start: .*, 2 in assembly in 3 files\.$', r'^_CEngine__Start:$', r'^\t\tjsr _CEngineCache__Init$', r'^\t\tjsr _CEngine__Start$',
		 r'^_CEngineCache__Init:$'], [r'_CEngine__Init', r'_CEngineCache__Start']),
	('rename-assembly-overloaded', dict(MakeRenameAssemblyCopy(), **{
		#An overloaded member: the label whose parameters are Run(int)'s (Fi) and no other overload's, not Run(char)'s (Fc).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '11:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Go,printdiskfile:EngineW65C816.asm'}),
		[r'^Status: Renamed Run to Go: .*, 1 in assembly in 3 files\.$', r'^_CEngine__Go__Fi:$', r'^_CEngine__Run__Fc:$'], [r'_CEngine__Go__Fc', r'check by hand']),
	('rename-assembly-overload-int', dict(MakeRenameAssemblyCopy(), **{
		#Mix(int) beside Mix(long): its label (Fi) and not Mix(long)'s (Fl), as the compiler codes every int i and every
		#long l (ExistingFacilitiesPlan question 14: the IDE's own reader had long as i or x, and left Fi as both's).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '13:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Blend,printdiskfile:EngineW65C816.asm'}),
		[r'^Status: Renamed Mix to Blend: .*, 1 in assembly in 3 files\.$', r'^_CEngine__Blend__Fi:$', r'^_CEngine__Mix__Fl:$'],
		[r'_CEngine__Blend__Fl', r'check by hand']),
	('rename-assembly-overload-long', dict(MakeRenameAssemblyCopy(), **{
		#Mix(long): its label (Fl), which the IDE's own reader couldn't read (it had no l, m, a, w, D or O: question 14).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '14:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Blend,printdiskfile:EngineW65C816.asm'}),
		[r'^Status: Renamed Mix to Blend: .*, 1 in assembly in 3 files\.$', r'^_CEngine__Mix__Fi:$', r'^_CEngine__Blend__Fl:$'],
		[r'_CEngine__Blend__Fi', r'check by hand']),
	('rename-assembly-overload-unsure', dict(MakeRenameAssemblyCopy(), **{
		#A label that fits two overloads (Fi is Tune(int)'s, and could be Tune(TPace)'s: a typedef the IDE doesn't know
		#fits any scalar) is left, and the status line says so.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '40:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Adjust,printdiskfile:EngineW65C816.asm'}),
		[r'^Status: Renamed Tune to Adjust: .*1 assembly label fits this overload and another: left, check by hand\.$', r'^_CTuner__Tune__Fi:$'],
		[r'_CTuner__Adjust']),
	('rename-assembly-unsure-once', dict(MakeRenameAssemblyCommentCopy(), **{
		#A label that fits two overloads, in a file with something else of the rename to change (a comment that names
		#it): counted once, not by both looks at the file (CleanupPlan3 R18: said 2).
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '40:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Adjust,printdiskfile:EngineW65C816.asm'}),
		[r'^Status: Renamed Tune to Adjust: .*1 assembly label fits this overload and another: left, check by hand\.$'],
		[r'2 assembly labels fit']),
	('rename-assembly-function', dict(MakeRenameAssemblyCopy(), **{
		#A function outside a class: its label, its parameter list as it was.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'CARET': '32:6', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:MotorCount,printdiskfile:EngineW65C816.asm'}),
		[r'^Status: Renamed EngineCount to MotorCount: .*, 1 in assembly in 3 files\.$', r'^_MotorCount__FPC7CEngine:$'], [r'_EngineCount__']),
	('rename-assembly-namespace', dict(MakeRenameAssemblyCopy(), **{
		#A namespace: a part of labels (_NGear__Spin) and of length-prefixed names, the lengths of the names they are in
		#with them (C23CBox__T_C12NGear__CGear to C22CBox__T_C11NCog__CGear).
		'WAIT_INDEX': '1', 'OPEN': 'Gear.h', 'CARET': '5:12', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:NCog,printdiskfile:GearW65C816.asm'}),
		[r'^Status: Renamed NGear to NCog: .*, 11 in assembly in \d+ files\.$', r"^; NCog's and CBox's functions", r'^_NCog__CGear__Turn:$', r'^_NCog__Spin__FPC11NCog__CGear:$',
		 r'^\t\tjsr _NCog__CGear__Turn$', r'^_CBox__T_C11NCog__CGear__Fill:$', r'^_CBox__T_i__Fill:$', r'^_Pack__FPC22CBox__T_C11NCog__CGear:$',
		 r'^\t\tjsr _CBox__T_C11NCog__CGear__Fill$', r'^_Load__FPC9CBox__T_i:$'],
		[r'_NGear', r'NGear__']),
	('rename-assembly-namespace-class', dict(MakeRenameAssemblyCopy(), **{
		#A class in a namespace, in a template argument too.
		'WAIT_INDEX': '1', 'OPEN': 'Gear.h', 'CARET': '7:9', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:CCog,printdiskfile:GearW65C816.asm'}),
		[r'^Status: Renamed CGear to CCog: .*, 6 in assembly in \d+ files\.$', r'^_NGear__CCog__Turn:$', r'^_NGear__Spin__FPC11NGear__CCog:$',
		 r'^\t\tjsr _NGear__CCog__Turn$', r'^_CBox__T_C11NGear__CCog__Fill:$', r'^_Pack__FPC22CBox__T_C11NGear__CCog:$', r'^\t\tjsr _CBox__T_C11NGear__CCog__Fill$'],
		[r'__CGear']),
	('rename-assembly-template', dict(MakeRenameAssemblyCopy(), **{
		#A class template: its instances' labels (_CBox__T_i) and their length-prefixed names.
		'WAIT_INDEX': '1', 'OPEN': 'Gear.h', 'CARET': '20:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:CCrate,printdiskfile:GearW65C816.asm'}),
		[r'^Status: Renamed CBox to CCrate: .*, 8 in assembly in \d+ files\.$', r"^; NGear's and CCrate's functions", r'^_CCrate__T_C12NGear__CGear__Fill:$', r'^_CCrate__T_i__Fill:$',
		 r'^_Pack__FPC25CCrate__T_C12NGear__CGear:$', r'^\t\tjsr _CCrate__T_C12NGear__CGear__Fill$', r'^_Load__FPC11CCrate__T_i:$', r'^\t\tjsr _CCrate__T_i__Fill$', r'^\t\tjsr _Load__FPC11CCrate__T_i$'],
		[r'CBox__']),
	('rename-assembly-template-member', dict(MakeRenameAssemblyCopy(), **{
		#A class template's member: its label in every instance, after the instance's template arguments.
		'WAIT_INDEX': '1', 'OPEN': 'Gear.h', 'CARET': '25:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Stuff,printdiskfile:GearW65C816.asm'}),
		[r'^Status: Renamed Fill to Stuff: .*, 4 in assembly in \d+ files\.$', r'^_CBox__T_C12NGear__CGear__Stuff:$', r'^_CBox__T_i__Stuff:$',
		 r'^\t\tjsr _CBox__T_C12NGear__CGear__Stuff$', r'^\t\tjsr _CBox__T_i__Stuff$'],
		[r'__Fill']),
	('rename-assembly-namespace-function', dict(MakeRenameAssemblyCopy(), **{
		#A function in a namespace: _NGear__Spin and its parameters.
		'WAIT_INDEX': '1', 'OPEN': 'Gear.h', 'CARET': '15:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Whirl,printdiskfile:GearW65C816.asm'}),
		[r'^Status: Renamed Spin to Whirl: .*, 1 in assembly in \d+ files\.$', r'^_NGear__Whirl__FPC12NGear__CGear:$'], [r'__Spin']),
	('rename-assembly-extern-c', dict(MakeRenameAssemblyCopy(), **{
		#A function declared inside extern "C" in a namespace: its label is its name alone (_GearCount), not the namespace's
		#and parameters' (_NGear__GearCount__Fi, as a C++ function's would be).
		'WAIT_INDEX': '1', 'OPEN': 'Gear.h', 'CARET': '37:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:CogCount,printdiskfile:GearW65C816.asm'}),
		[r'^Status: Renamed GearCount to CogCount: .*, 2 in assembly in \d+ files\.$', r'^_CogCount:$', r'^_NGear__GearCount__Fi:$', r'^\t\tjsr _CogCount$'],
		[r'^_GearCount:', r'_NGear__CogCount']),
	('rename-assembly-namespace-overload-none', dict(MakeRenameAssemblyCopy(), **{
		#NGear::Fix() beside NGear::Fix(int): its label is its name alone (_NGear__Fix), which the compiler's reader takes
		#for NGear's parameters (int, long long), as the writer writes both so; it ends at the name, so it has none
		#(ExistingFacilitiesPlan question 14).
		'WAIT_INDEX': '1', 'OPEN': 'Gear.h', 'CARET': '44:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Mend,printdiskfile:GearW65C816.asm'}),
		[r'^Status: Renamed Fix to Mend: .*, 1 in assembly in \d+ files\.$', r'^_NGear__Mend:$', r'^_NGear__Fix__Fi:$'],
		[r'_NGear__Mend__Fi', r'check by hand']),
	('rename-assembly-namespace-overload-int', dict(MakeRenameAssemblyCopy(), **{
		#NGear::Fix(int) beside NGear::Fix(): _NGear__Fix__Fi, not _NGear__Fix.
		'WAIT_INDEX': '1', 'OPEN': 'Gear.h', 'CARET': '45:8', 'DEBUG': 'edit:renamesearch:ct-s,edit:rename:Mend,printdiskfile:GearW65C816.asm'}),
		[r'^Status: Renamed Fix to Mend: .*, 1 in assembly in \d+ files\.$', r'^_NGear__Fix:$', r'^_NGear__Mend__Fi:$'],
		[r'^_NGear__Mend:', r'check by hand']),
	('rename-file-refused', dict(MakeRenameFileCopy(), **{
		#A name that is taken, one with a directory, and the same name: nothing is renamed.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'DEBUG': 'edit:renamefile:EngineCache.h,edit:renamefile:Sub/Engine.h,edit:renamefile:Engine.h,printprojectfiles'}),
		[r"^Status: Can't rename: EngineCache\.h is already there\.$",
		 r"^Status: Can't rename: a file's new name can't be empty or have directories in it\.$",
		 r"^Status: Can't rename: Engine\.h is already called that\.$",
		 r'^Project files: Commented\.cpp Engine\.cpp Engine_Linux\.cpp .* Engine\.h EngineCache\.h'],
		[r'^Status: Renamed']),
	('rename-file-includes-same-name', {
		#Other/Engine.h, a file with the same name, is found only by the #include next to it.
		'SOLUTION': RENAME_FILE, 'WAIT_INDEX': '1', 'OPEN': 'Other/Engine.h', 'EDIT': 'printincludes'},
		[r'^Includes of Engine\.h: 1$', r'^  OtherUser\.cpp 1:11 8$'], [r'Sub/', r'Tool/']),
	('rename-while-reindexing', {
		'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'CARET': '35:2', 'TYPE': 'int iTypedName; ', 'EDITS_DELAY': '1500',
		'DEBUG': 'wait:700,printedits,edit:caret:35:7,edit:renamable,printedits'},
		[r'^Edits thread: busy$',
		 r'^Rename: iTypedName \[.*CalculatorParser\.cpp:35:6:iTypedName\] at 1 places, 0 overrides$',
		 r'^Edits thread: idle$'], []),
]
