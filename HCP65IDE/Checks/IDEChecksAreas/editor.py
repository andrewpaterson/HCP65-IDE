#The IDE checks of the editor: typing, keys, completion, quick info, documentation, undo, the keymap, fonts, files
#and tabs.
#IDEChecks.py runs them, and its constants and the fixtures several areas use are theirs (CleanupPlan2 K4).
import atexit, os, shutil, tempfile
from IDEChecks import *


def MakeMoveMembersDirectivesCopy():
	#A copy of Input/MoveMembers whose Drum.h ends with C++'s #if defined(X), #if(1) and #else, before its guard's
	##endif (CleanupPlan3 W5).
	asCopy = MakeMoveMembersCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Drum.h')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	assert '#endif // __DRUM_H__' in szText
	szText = szText.replace('#endif // __DRUM_H__', '#if defined(DRUM_EXTRA)\n#endif\n#if(1)\n#else\n#endif\n\n\n#endif // __DRUM_H__', 1)
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText)
	return asCopy


def MakeDocsCopy():
	#A copy of Input/Docs (HCP65/Website/DocsPlan.txt E): the library Docs, CShape in Shapes.h and Shapes.cpp, and its
	#page Docs/shapes.md, which names CShape, CShape::Init and CShape::GetSides with references to code, one that
	#names nothing, and a plain code span naming CShape, and Docs/index.md, which links to it; Site is a Makefile
	#project whose build command prints a problem as GCC would.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Docs')
	shutil.copytree(os.path.join(HERE, 'Input', 'Docs'), szFolder)
	#Open.sh (Open.cmd on Windows, which ShellExecute runs itself: Open.sh ran only as Git's bash had .sh files) stands in
	#for the system's program that opens a file (Open with System Program).
	return {'SOLUTION': os.path.join(szFolder, 'Docs.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml'),
			'SYSTEM_OPEN': os.path.join(szFolder, 'Open.cmd' if os.name == 'nt' else 'Open.sh')}


def MakeDocsParametersCopy():
	#A copy of Input/Docs (MakeDocsCopy) whose page also names CShape::Init with its parameters (shapes.md:5).
	asCopy = MakeDocsCopy()
	with open(os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Docs', 'shapes.md'), 'a', newline='') as cFile:
		cFile.write('With its sides: [`CShape::Init(int)`].\n')
	return asCopy


def MakeDocsDescriptionCopy():
	#A copy of Input/Docs (MakeDocsCopy) with Shapes.md beside Shapes.h, CShape's description (HCP65/Website/DocsPlan.txt
	#J1), an item of the project.
	asCopy = MakeDocsCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	with open(os.path.join(szFolder, 'Shapes.md'), 'w', newline='') as cFile:
		cFile.write('## [`CShape`]\n\nA shape.\n')
	szProject = os.path.join(szFolder, 'Docs.vcxproj')
	with open(szProject, 'rb') as cFile:
		abProject = cFile.read()
	abItem = b'    <None Include="Docs\\index.md" />\r\n'
	assert abProject.count(abItem) == 1
	with open(szProject, 'wb') as cFile:
		cFile.write(abProject.replace(abItem, b'    <None Include="Shapes.md" />\r\n' + abItem))
	return asCopy


def MakeDocsParameterListCopy():
	#MakeDocsDescriptionCopy's copy with CShape::Init given three parameters, each in its description's list under its
	#### heading (HCP65/Website/tools/class_pages.py: "- `pCel`: ..."), the first over two lines.
	asCopy = MakeDocsDescriptionCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	for szName, szOld, szNew in (('Shapes.h', 'Init(int iSides);', 'Init(int iSides, bool bRound, int iSize);'),
								 ('Shapes.cpp', 'Init(int iSides)', 'Init(int iSides, bool bRound, int iSize)')):
		with open(os.path.join(szFolder, szName), newline='') as cFile:
			szText = cFile.read()
		assert szText.count(szOld) == 1
		with open(os.path.join(szFolder, szName), 'w', newline='') as cFile:
			cFile.write(szText.replace(szOld, szNew))
	with open(os.path.join(szFolder, 'Shapes.md'), 'a', newline='') as cFile:
		cFile.write('\n### [`CShape::Init`]\n\nMakes it.\n\n- `iSides`: how many.\n  More about them.\n- `bRound`: whether round.\n- `iSize`: how big.\n')
	return asCopy


def MakeDocsClassPageCopy():
	#A copy of Input/Docs as a library, Libraries/Shapes, in a website (Web/mkdocs.yml, an item of the project, listing
	#its Docs folder at libraries/shapes): Shapes.md beside Shapes.h is CShape's description, and Docs/shapes.md links
	#to CShape's class page the website makes from it (classes/CShape.md, HCP65/Website/DocsPlan.txt J) and to a
	#class page with a longer name.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Libraries', 'Shapes')
	shutil.copytree(os.path.join(HERE, 'Input', 'Docs'), szFolder)
	with open(os.path.join(szFolder, 'Shapes.md'), 'w', newline='') as cFile:
		cFile.write('## [`CShape`]\n\nA shape.\n')
	os.mkdir(os.path.join(szFolder, 'Web'))
	with open(os.path.join(szFolder, 'Web', 'mkdocs.yml'), 'w', newline='') as cFile:
		cFile.write('site_name: Shapes\nextra:\n  sources:\n    - folder: Shapes/Docs\n      site: libraries/shapes\n      branch: main\n')
	with open(os.path.join(szFolder, 'Docs', 'shapes.md'), 'a', newline='') as cFile:
		cFile.write('See [its page](classes/CShape.md#members) and [another](classes/CShapes.md).\n')
	szProject = os.path.join(szFolder, 'Docs.vcxproj')
	with open(szProject, 'rb') as cFile:
		abProject = cFile.read()
	abItem = b'    <None Include="Docs\\index.md" />\r\n'
	assert abProject.count(abItem) == 1
	with open(szProject, 'wb') as cFile:
		cFile.write(abProject.replace(abItem, b'    <None Include="Shapes.md" />\r\n    <None Include="Web\\mkdocs.yml" />\r\n' + abItem))
	return {'SOLUTION': os.path.join(szFolder, 'Docs.sln'), 'RECENT': os.path.join(szRoot, 'Recent.xml'),
			'SYSTEM_OPEN': os.path.join(szFolder, 'Open.cmd' if os.name == 'nt' else 'Open.sh')}


def MakeDocsPreviewCopy(szUser):
	#A copy of Input/Docs (MakeDocsCopy) whose workspace's per-user file begins with szUser, between its root's tags,
	#with {folder} for the copy's folder.
	asCopy = MakeDocsCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	open(os.path.join(szFolder, 'Docs.hcp65user'), 'w').write('<?xml version="1.0" encoding="UTF-8"?>\n<UserSettings>\n' + szUser.replace('{folder}', szFolder) + '</UserSettings>\n')
	return asCopy


def MakeDocsGCCErrorCopy():
	#A copy of Input/Docs (MakeDocsCopy) whose Site's build command prints a problem in Shapes.cpp as GCC would, with
	#its kind fatal error (CleanupPlan3 W2).
	asCopy = MakeDocsCopy()
	szPath = os.path.join(os.path.dirname(asCopy['SOLUTION']), 'Site', 'Site.vcxproj')
	with open(szPath, newline='') as cFile:
		szText = cFile.read()
	szOld = 'echo ../Docs/shapes.md:4:9: error: a problem the website build found'
	assert szOld in szText
	with open(szPath, 'w', newline='') as cFile:
		cFile.write(szText.replace(szOld, 'echo Shapes.cpp:4:9: fatal error: a problem GCC found'))
	return asCopy


def MakeQuickInfoForceinlineCopy():
	#A copy of Input/QuickInfo whose Paint.cpp ends with __forceinline int PaintClamp(int i) (line 59) (CleanupPlan3 W11).
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'QuickInfo')
	shutil.copytree(os.path.join(HERE, 'Input', 'QuickInfo'), szFolder)
	with open(os.path.join(szFolder, 'Paint.cpp'), 'a', newline='') as cFile:
		cFile.write('\n\n__forceinline int PaintClamp(int i)\n{\n\treturn i;\n}\n')
	return {'SOLUTION': os.path.join(szFolder, 'QuickInfo.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


def MakeDocumentationCommentsCopy():
	#A copy of Input/Documentation whose Gauge.h ends with block and trailing comments: SDialFace (line 33) under a /* */,
	#its fields iRadius, iTicks and iColour (35 to 37) each with a ///<, /**< or /* */ after it, PointNeedle (46) under
	#a /** */ of Doxygen's shape, and NoComment (53) parted by a blank line from a banner of stars.
	szRoot = tempfile.mkdtemp(prefix='IDEChecks-')
	atexit.register(shutil.rmtree, szRoot, True)
	szFolder = os.path.join(szRoot, 'Documentation')
	shutil.copytree(os.path.join(HERE, 'Input', 'Documentation'), szFolder)
	with open(os.path.join(szFolder, 'Gauge.h'), 'a', newline='') as cFile:
		cFile.write('\n\n/* A dial\'s face, drawn under its needle.\n * It is round. */\nstruct SDialFace\n{\n'
					'\tint\tiRadius;  ///< How wide the face is, from its middle.\n\tint\tiTicks;  /**< How many marks round its edge. */\n'
					'\tint\tiColour;  /* Its paint. */\n};\n\n\n/**\n * The dial\'s needle, pointing at a value.\n *\n'
					' * @param iValue What it points at.\n */\nint\t\tPointNeedle(int iValue);\n\n\n'
					'/*********************\n * Unused.\n *********************/\n\nint\t\tNoComment(void);\n')
	return {'SOLUTION': os.path.join(szFolder, 'Documentation.vcxproj'), 'RECENT': os.path.join(szRoot, 'Recent.xml')}


CHECKS = [
	('new-project', MakeNewProject('Coprocessor program', 'Mandel', 'printprojectfiles,command:Build.Build,built,printbuild'),
		#File, New, Project... (NewProjectPlan.txt): HCP65's Coprocessor template made as Mandel and opened in place of
		#Enums: its job block and program renamed (MandelJob.h, Mandel/Mandel.cpp), Host kept; both build, mandel.cop
		#first, from where the project is (the paths to HCP65's libraries written again).
		[r'^New Project templates: Coprocessor program Program SFT board program$', r'^New Project form: template \[Coprocessor program\] name \[Mandel\] git \[Create Git repository ticked\]$',
		 r'^New Project dialog: OK \[\]$', r'^Dialog \[New Project\] answered OK$', r'^Project files: .*[/\\]Mandel[/\\]MandelJob\.h .*[/\\]Mandel[/\\]Mandel[/\\]Mandel\.cpp',
		 r'^Mandel: Debug\|HCP65C816$', r'^Wrote \d+ bytes to .*[/\\]Mandel[/\\]Mandel[/\\]Output[/\\]HCP65C816[/\\]Debug[/\\]mandel\.cop\.$',
		 r'^Host: Debug\|HCP65C816$', r'^Wrote \d+ bytes to .*[/\\]Mandel[/\\]Host[/\\]Output[/\\]HCP65C816[/\\]Debug[/\\]host\.exe\.$'],
		[r'ERROR', r'build failed', r'Squares', r'squares']),
	('new-project-each', MakeNewProject('Program', 'Sketch', 'command:Build.Build,built,printbuild'),
		#HCP65's other template, Program, made as Sketch: sketch.exe builds.
		[r'^New Project form: template \[Program\] name \[Sketch\]', r'^Sketch: Debug\|HCP65C816$',
		 r'^Wrote \d+ bytes to .*[/\\]Sketch[/\\]Sketch[/\\]Output[/\\]HCP65C816[/\\]Debug[/\\]sketch\.exe\.$'],
		[r'ERROR', r'build failed', r'Hello', r'hello']),
	('new-project-refused', dict(MakeNewProject('Program', 'Sketch', 'printstatus'), **{
		#Create refused, with why: a name that doesn't start with a capital, one with other than letters and digits, an
		#empty one, a location that is a file, a folder there already with files in it.  In a git working tree the box
		#adds the files to it instead.  Cancel makes nothing.
		'DIALOG_ANSWER': 'Cancel',
		'NEW_PROJECT_EDITS': 'template:Program;name:mandel;check;name:Man-del;check;name:;check;name:Mandel;location:' + os.path.join(HERE, 'Input', 'Enums', 'Use.cpp') + ';check;'
		                     'location:' + os.path.join(HERE, 'Input') + ';name:Enums;check;location:' + MakeNewProjectRoot(True) + ';name:Mandel;print;check'}),
		[r'^New Project dialog: refused \[A name starts with a capital letter\.\]$', r'^New Project dialog: refused \[A name has only letters and digits\.\]$',
		 r'^New Project dialog: refused \[A name is needed\.\]$', r"^New Project dialog: refused \[.*Use\.cpp isn't a folder\.\]$",
		 r'^New Project dialog: refused \[.*[/\\]Input[/\\]Enums has files in it already\.\]$',
		 r'^New Project form: template \[Program\] name \[Mandel\] git \[Add the files to Git ticked\]$', r'^New Project dialog: OK \[\]$',
		 r'^Dialog \[New Project\] answered Cancel$'],
		[r'ERROR', r'Sketch: Debug']),
	('new-project-wraps', dict(MakeNewProject('Program', 'Sketch', 'printstatus'), **{
		#The template's description wraps to the dialog's width: on one line before the dialog is laid out; then to its
		#width shown; wider, fewer rows, and narrower, more, as the dialog is resized; and another template's to the
		#width it has.
		'DIALOG_ANSWER': 'Cancel',
		'NEW_PROJECT_EDITS': 'template:Coprocessor program;printrows;size:760x400;printrows;size:1100x400;printrows;size:560x400;printrows;template:Program;printrows'}),
		[r"^New Project description rows \(0 wide\): \[A program for a Coprocessor Board's processor, and the host program that loads it into a coprocessor, gives it a job and checks the result\.  F5 debugs both on the emulator's Coprocessor machine\.\]$",
		 r"^New Project description rows \(496 wide\): \[A program for a Coprocessor Board's processor, and the host program that\] \[loads it into a coprocessor, gives it a job and checks the result\.  F5 debugs\] \[both on the emulator's Coprocessor machine\.\]$",
		 r"^New Project description rows \(836 wide\): \[A program for a Coprocessor Board's processor, and the host program that loads it into a coprocessor, gives it a job and checks the\] \[result\.  F5 debugs both on the emulator's Coprocessor machine\.\]$",
		 r"^New Project description rows \(296 wide\): \[A program for a Coprocessor Board's\] \[processor, and the host program that loads it\] \[into a coprocessor, gives it a job and checks\] \[the result\.  F5 debugs both on the emulator's\] \[Coprocessor machine\.\]$",
		 r"^New Project description rows \(296 wide\): \[A program the HCP65's kernal runs: it prints a\] \[line and ends\.  F5 debugs it on the emulator\.\]$",
		 r'^Dialog \[New Project\] answered Cancel$'],
		[r'ERROR', r'Sketch: Debug']),
	('edit-menu-floated', dict(MakeBrokenKernel(), **{
		#With the Build tab floated and its text selected by its keys, the main menu's Edit > Copy copies it there: the
		#Edit commands act on what the keys last went to in a tool window too, and the editor doesn't take the keys.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'BUILD': '1', 'DOCK': 'float:Build',
		'DEBUG': 'built,edit:outputcaret:build:build failed,edit:keys:Control+A,clickmenu:Edit/Copy,edit:printclipboard,edit:print'}),
		[r'^Clipboard:$', r'^Kernel: ', r'Kernel\.cpp line 1: '], [r'Kernel\.cpp \(focus\)']),
	('tab-menu-path', dict(MakeRenameFileCopy(), **{
		#A document tab's menu has Copy Path, which puts the full path of the tab's file on the clipboard, and Select
		#in Solution Explorer, which selects it there.
		'WAIT_INDEX': '1', 'OPEN': 'Engine.h', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'tabmenu,command:Document.CopyPath,edit:printclipboard,tabmenu,command:Document.SelectInExplorer,printexplorer,printstatus'}),
		[r'^Clipboard:$', r'^.*[/\\]RenameFile[/\\]Engine\.h$', r'^Explorer: \[.*[/\\]RenameFile[/\\]Engine\.h\]$', r'^Status line: $'], [r'ERROR']),
	('compare-with-clipboard', {
		#The editor's menu has Toggle Bookmark, Toggle Breakpoint, Compare with Clipboard and Ask Claude.  Compare with
		#Clipboard opens a diff tab of the clipboard's text (left) and the selection (right); with nothing selected the
		#right is the whole file.  The diff tab's own menu has Next and Previous Difference, which step as F7 and
		#Shift+F7 do, and Copy and Select All.  Ask Claude shows the Claude tab with the keys in its request.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '12:1',
		'DEBUG': 'contextmenu,printmenus,edit:selectto:13:1,command:Edit.Copy,edit:caret:23:1,edit:selectto:24:1,command:Edit.CompareWithClipboard,printdiffs,printdifftext,'
		         'printtabs,edit:open:Shapes.cpp,edit:caret:10:1,edit:selectto:15:1,command:Edit.Copy,edit:caret:1:1,command:Edit.CompareWithClipboard,printdiffs,printdifftext,diffmenu,edit:outputmenuclick:Next Difference,printdifftext,'
		         'diffmenu,edit:outputmenuclick:Next Difference,printdifftext,diffmenu,edit:outputmenuclick:Previous Difference,printdifftext,command:Claude.Ask,edit:printclaude'},
		[r'^Menu Editor: Go to Source \[Ctrl\+B\](\(disabled\))?, Find Usages \[Alt\+F7\](\(disabled\))?, Find Usages Settings\.\.\. \[Ctrl\+Alt\+Shift\+F7\](\(disabled\))?, Show Class Uses Diagram \[Ctrl\+Alt\+Shift\+U\], Show Class Users Diagram \[Ctrl\+Alt\+Shift\+I\], Show Context Actions \[Alt\+Enter\], Rename\.\.\. \[Shift\+F6\](\(disabled\))?, Refactor>, Toggle Bookmark \[Ctrl\+F11\], Toggle Breakpoint \[F9\], Add Watch, QuickWatch\.\.\. \[Shift\+F9\](\(disabled\))?, Cut \[Ctrl\+X\], Copy \[Ctrl\+C\], Paste \[Ctrl\+V\], Paste from History\.\.\. \[Ctrl\+Shift\+V\], Compare with Clipboard, Ask Claude\.\.\.$', r'^Diffs: \[>Clipboard vs\. Selection from Shapes\.cpp\]$', r'^Diff left \[Clipboard\]:$', r'^\treturn 3 \* miRadius \* miRadius;$',
		 r'^Diff right \[Selection from Shapes\.cpp\]:$', r'^\treturn miSide \* miSide;$', r'^Diff block: 1 of 1$',
		 r'^Diffs: \[Clipboard vs\. Selection from Shapes\.cpp\] \[>Clipboard vs\. Shapes\.cpp\]$', r'^Diff left \[Clipboard\]:$', r'^Diff right \[Shapes\.cpp\]:$', r'^Diff block: 1 of 3$',
		 r'^Menu Diff: Next Difference \[F7\], Previous Difference \[Shift\+F7\], Copy \[Ctrl\+C\], Select All \[Ctrl\+A\]$', r'^Diff block: 2 of 3$', r'^Menu Diff: Next Difference \[F7\], Previous Difference \[Shift\+F7\], Copy \[Ctrl\+C\], Select All \[Ctrl\+A\]$', r'^Diff block: 3 of 3$', r'^Menu Diff: Next Difference \[F7\], Previous Difference \[Shift\+F7\], Copy \[Ctrl\+C\], Select All \[Ctrl\+A\]$', r'^Diff block: 2 of 3$', r'^Claude: .* keys request$'], [r'ERROR', r'Menu Diff: none']),
	('new-class', dict(MakeMoveMembersCopy(), **{
		#File, New, C++ Class with Drum.h open: CBarrel's Barrel.h and Barrel.cpp, from the C++ Class template and its
		#C++ Class Source child, made beside Drum.h in its project (whose licence is None: no File Header), added to the
		#project, and opened.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'DIALOG_KEYS': 'type:CBarrel', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/New/C++ Class...,answered:1,printstatus,printdisklines:Barrel.h,printdisklines:Barrel.cpp,printdiskfile:MoveMembers.vcxproj,printtabs'}),
		[r'^Dialog \[New C\+\+ Class\] answered OK$', r'^Status: Made Barrel\.h and Barrel\.cpp from the C\+\+ Class template\.$',
		 r'^1\|#ifndef __BARREL_H__$', r'^2\|#define __BARREL_H__$', r'^3\|$', r'^4\|$', r'^5\|class CBarrel$', r'^6\|\{$', r'^7\|public:$', r'^8\|\tvoid\tInit\(void\);$',
		 r'^10\|\};$', r'^11\|$', r'^12\|$', r'^13\|#endif // __BARREL_H__$', r'^13 lines$',
		 r'^1\|#include "Barrel\.h"$', r'^2\|$', r'^3\|$', r'^4\|/{74}$', r'^8\|void CBarrel::Init\(void\)$', r'^9\|\{$', r'^10\|\}$', r'^17\|void CBarrel::Kill\(void\)$', r'^19\|\}$', r'^19 lines$',
		 r'<ClCompile Include="Barrel\.cpp" />', r'<ClInclude Include="Barrel\.h" />', r'^Tabs: .*Barrel\.h Barrel\.cpp$'],
		[r'COPYRIGHT', r'^Status: New:']),
	('new-class-undo', dict(MakeMoveMembersCopy(), **{
		#One undo takes New's files away, off the disk and out of the project; redo makes them again, in the project
		#(where New put them: nothing beside them was copied), with what they had.  The first press of each shows it.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'DIALOG_KEYS': 'type:CBarrel', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/New/C++ Class...,answered:1,printprojectfiles,edit:undoall,edit:undoall,edit:saveall,printprojectfiles,printdisklines:Barrel.h,'
				 'edit:redoall,edit:redoall,printprojectfiles,printdisklines:Barrel.h'}),
		[r'^Project files: Main\.cpp Rack\.cpp Vessel\.cpp Drum\.cpp Pair\.cpp Barrel\.cpp Vessel\.h Drum\.h Crate\.h Pair\.h Rack\.h Barrel\.h$',
		 r'^Project files: Main\.cpp Rack\.cpp Vessel\.cpp Drum\.cpp Pair\.cpp Vessel\.h Drum\.h Crate\.h Pair\.h Rack\.h$', r'^Disk lines Barrel\.h:$', r'^\(none\)$',
		 r'^Project files: Main\.cpp Rack\.cpp Vessel\.cpp Drum\.cpp Pair\.cpp Barrel\.cpp Vessel\.h Drum\.h Crate\.h Pair\.h Rack\.h Barrel\.h$',
		 r'^5\|class CBarrel$', r'^13 lines$'],
		[]),
	('new-class-refused', dict(MakeMoveMembersCopy(), **{
		#New with a name a file of the solution has (CDrum's Drum.h): refused, and nothing is made.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'DIALOG_KEYS': 'type:CDrum', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/New/C++ Class...,answered:1,printstatus'}),
		[r'^Status: New: a file of the solution is called Drum\.h already\.$'],
		[r'^Status: Made']),
	('new-file-unsafe-name', dict(MakeMoveMembersCopy(), **{
		#New with a name that has an &: refused, as a project can't name the file (CleanupPlan3 P1: the .vcxproj was
		#written Include="Q&A.h", which Visual Studio can't read).
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'DIALOG_KEYS': 'type:Q&A', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/New/C++ Header...,answered:1,printstatus,printprojectfiles'}),
		[r"^Status: New: Q&A\.h: a project can't name a file with & < > \" ; % \$ @ ' \? or \* in its name\.$", r'^Project files: '],
		[r'Q&A\.h\b(?!:)', r'^Status: Made']),
	('new-asks-variables', dict(MakeMoveMembersCopy(None, [('Files', 'C++ Header', '// ${DESCRIPTION}\n#parse("Include Guard Open")\n#parse("Include Guard Close")\n', 'h', '${NAME}')]), **{
		#A Workspace scheme's C++ Header that uses ${DESCRIPTION}, which nothing gives: New's dialog has a field for
		#it after the name, and the file has what is written in it.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'DIALOG_KEYS': 'type:Pump,tab,type:A pump', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/New/C++ Header...,answered:1,printstatus,printdisklines:Pump.h'}),
		[r'^Status: Made Pump\.h from the C\+\+ Header template\.$', r'^1\|// A pump$', r'^2\|#ifndef __PUMP_H__$', r'^4\|#endif // __PUMP_H__$', r'^4 lines$'],
		[r'^Status: New:']),
	('save-file-as-template', dict(MakeMoveMembersCopy(), **{
		#File, Save File as Template with Drum.h open: a Workspace scheme's Files template called Drum, its guard and
		#its class made their variables and its files named by the class's stem; New from it makes CTun's Tun.h.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'DIALOG_KEYS': '|type:CTun', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:File.SaveAsTemplate,answered:1,printstatus,printdisklines:fileTemplates/Files/Drum.h.ft,clickmenu:File/New/Drum...,answered:2,printstatus,printdisklines:Tun.h'}),
		[r"^Status: Saved Drum\.h as the Workspace scheme's template Drum: finish it in Settings, File and Code Templates\.$",
		 r'^1\|#ifndef \$\{INCLUDE_GUARD\}$', r'^2\|#define \$\{INCLUDE_GUARD\}$', r'^6\|class \$\{CLASS_NAME\} : public CVessel$', r'^27\|class CKeg : public CVessel$',
		 r'^Status: Made Tun\.h from the Drum template\.$', r'^1\|#ifndef __TUN_H__$', r'^6\|class CTun : public CVessel$'],
		[r'^Status: New:', r'Save File as Template:']),
	('save-file-as-template-directives', dict(MakeMoveMembersDirectivesCopy(), **{
		#Save File as Template escapes the # of what TemplateLib reads (#if(1), #else) and not C++'s #if defined(X),
		##ifndef or #endif, which are text to it; New from the template gives them back as they were (CleanupPlan3 W5:
		#a list of its own escaped #if followed by anything).
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'DIALOG_KEYS': '|type:CTun', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'command:File.SaveAsTemplate,answered:1,printdisklines:fileTemplates/Files/Drum.h.ft,clickmenu:File/New/Drum...,answered:2,printstatus,printdisklines:Tun.h'}),
		[r'^\d+\|#if defined\(DRUM_EXTRA\)$', r'^\d+\|\\#if\(1\)$', r'^\d+\|\\#else$', r'^\d+\|#endif // \$\{INCLUDE_GUARD\}$',
		 r'^Status: Made Tun\.h from the Drum template\.$', r'^\d+\|#if defined\(DRUM_EXTRA\)$', r'^\d+\|#if\(1\)$', r'^\d+\|#else$', r'^\d+\|#endif // __TUN_H__$'],
		[r'^\d+\|\\#if defined', r'^\d+\|\\#endif', r'^Status: New:']),
	('new-header', dict(MakeMoveMembersCopy(), **{
		#New C++ Header: one file named as written, from the C++ Header template.
		'WAIT_INDEX': '1', 'OPEN': 'Drum.h', 'DIALOG_KEYS': 'type:Pump', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/New/C++ Header...,answered:1,printstatus,printdisklines:Pump.h'}),
		[r'^Status: Made Pump\.h from the C\+\+ Header template\.$', r'^1\|#ifndef __PUMP_H__$', r'^2\|#define __PUMP_H__$', r'^\d+\|#endif // __PUMP_H__$'],
		[r'^Status: New:']),
	('project-licence', dict(MakeMoveMembersCopy(), **{
		#Properties... on a project in Solution Explorer: its licence (None, as its .hcp65project has it) made LGPL 3,
		#written to the .hcp65project.
		'WAIT_INDEX': '1', 'DIALOG_KEYS': 'up,up', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:explorerselect:MoveMembers,command:Explorer.ProjectProperties,answered:1,printdisklines:MoveMembers.hcp65project'}),
		[r'^Dialog \[MoveMembers Properties\] answered OK$', r"^Status: MoveMembers's new files are written with the licence LGPL 3\.$",
		 r'^\d+\|<HCP65Project Licence="LGPL 3"/>$'],
		[r'Licence="None"']),
	('recolour-off-ui-thread', {
		#Opened (not coloured yet) and typed in, given to the edits thread (held back), typed again while it is busy: what
		#it made is of the old text, so it isn't shown; the new text is given to it once it has finished, and shown.
		'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'CARET': '35:2', 'TYPE': 'int iTypedName; ', 'EDITS_DELAY': '5000',
		'DEBUG': 'printspans,waitdelay:recolour,printedits,edit:type:x,waitdelay:edits,printedits,printspans,waitdelay:edits,printedits,printspans,'
		         'edit:caret:35:7,edit:renamable'},
		[r'^Spans: same$', r'^Edits thread: busy$', r'^Edits thread: busy$', r'^Spans: same$', r'^Edits thread: idle$',
		 r'^Spans: changed$', r'^Rename: iTypedName \[.*CalculatorParser\.cpp:35:6:iTypedName\] at 1 places'], []),
	('header-edit-in-unit', {
		#A header opened is coloured a moment later, and its edits are worked out in the unit that includes it: its new
		#member is indexed as the class's.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcParentheses.h', 'CARET': '42:2', 'TYPE': 'int miTypedMember; ',
		'DEBUG': 'printspans,editsdone,printedits,printspans,edit:caret:42:7,edit:renamable'},
		[r'^Spans: same$', r'^Edits thread: idle$', r'^Spans: changed$',
		 r'^Rename: miTypedMember \[CCalcParentheses::miTypedMember\] at 1 places, 0 overrides$'], []),
	('edits-kept-after-configuration', {
		#The index built again for another configuration has the open files' edits, not just their files.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalculatorParser.cpp', 'CARET': '35:2', 'TYPE': 'int iTypedName; ',
		'DEBUG': 'configuration:Debug|HCP65C816,waitindex,edit:caret:35:7,edit:renamable'},
		[r'^Rename: iTypedName \[.*CalculatorParser\.cpp:35:6:iTypedName\] at 1 places'], []),
	('undo-out-of-view', {
		#Ctrl+Z in an editor undoes an edit in view at once; one scrolled out of view is shown by the first press, which
		#says so, and undone by the second.
		'OPEN': 'CalculatorParser.cpp', 'CARET': '37:2', 'TYPE': 'X',
		'DEBUG': 'edit:caret:401:1,edit:keys:Control+Z,edit:print,edit:keys:Control+Z,edit:print'},
		[r'^Status: Ctrl\+Z again to undo the change in CalculatorParser\.cpp at line 37\.$', r'CalculatorParser\.cpp \* \(focus\) line 401: ',
		 r'CalculatorParser\.cpp \(focus\) line 37: \[\tmpcCalculator'], []),
	('undo-keys-across-files', {
		#Ctrl+Z in an editor undoes the other open files' edits too, newest first, as they were made: typed in one file,
		#then in another, the second's is undone, then the first's is shown and undone; Ctrl+Shift+Z redoes them.
		'OPEN': 'CalculatorParser.cpp', 'CARET': '37:2',
		'DEBUG': 'edit:type:X,edit:open:CalculatorSymbols.cpp,edit:type:Y,edit:keys:Control+Z,edit:print,edit:keys:Control+Z,edit:print,'
		         'edit:keys:Control+Z,edit:print,edit:keys:Control+Shift+Z,edit:keys:Control+Shift+Z,edit:keys:Control+Shift+Z,edit:print'},
		[r'CalculatorSymbols\.cpp \(focus\) line 1: \[#include "Logger\.h"\]', r'^Status: Ctrl\+Z again to undo the change in CalculatorParser\.cpp at line 37\.$',
		 r'CalculatorParser\.cpp \* \(focus\) line 37: \[\tXmpcCalculator', r'CalculatorParser\.cpp \(focus\) line 37: \[\tmpcCalculator',
		 r'^Status: Ctrl\+Shift\+Z again to redo the change in CalculatorSymbols\.cpp at line 1\.$',
		 r'CalculatorSymbols\.cpp \* \(focus\) line 1: \[Y#include'], []),
	('edit-menu-focus', {
		'OPEN': 'CalculatorParser.cpp', 'EDIT': 'focus:build,print,focus:claude,print'},
		[r'^Edit menu: Undo\(disabled\) Redo\(disabled\) Cut\(disabled\) Copy Paste\(disabled\) Paste from History\.\.\.\(disabled\) Select All',
		 r'^Edit menu: Undo\(disabled\) Redo\(disabled\) Cut Copy Paste Paste from History\.\.\. Select All'], []),
	('commands', {
		'OPEN': 'Kernal.cpp', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'command:Debug.NewBreakpoint,answered:1,printtabs,command:Window.CloseAllDocuments,printtabs,command:No.Such'},
		[r'^Tabs: .*>Kernal\.cpp', r'^Tabs:\s*$', r'^Command \[No\.Such\] not found'], []),
	('keys-and-buttons', {
		'DEBUG': 'printkeys,printbuttons'},
		[r'^Keys: Navigate\.GoToDefinition F12 bound$',
		 r'^Keys: View\.IncreaseFontSize Control\+= bound$', r'^Keys: View\.DecreaseFontSize Control\+- bound$', r'^Keys: View\.ResetFontSize Control\+0 bound$', r'^Keys: Navigate\.GoToClass Control\+N bound$', r'^Keys: Navigate\.GoToAction Control\+Shift\+A bound$',
		 r'^Keys: Navigate\.GoToImplementation Control\+Alt\+B bound$', r'^Keys: Navigate\.GoToSuperMethod Control\+U bound$',
		 r'^Keys: Navigate\.GoToTypeDeclaration Control\+Shift\+B bound$', r'^Keys: Navigate\.GoToRelatedSymbol Control\+Alt\+Home bound$',
		 r'^Keys: Navigate\.GoToLine Control\+G bound$', r'^Keys: Navigate\.FileStructure Control\+F12 bound$', r'^Keys: Navigate\.NextMethod Alt\+Cursor Down bound$',
		 r'^Keys: Navigate\.PreviousMethod Alt\+Cursor Up bound$', r'^Keys: View\.Structure Alt\+7 bound$',
		 r'^Keys: Bookmarks\.Toggle Control\+F11 bound$', r'^Keys: Bookmarks\.ToggleMnemonic Control\+Shift\+F11 bound$', r'^Keys: Bookmarks\.Next Alt\+F2 bound$',
		 r'^Keys: Bookmarks\.Previous Alt\+Shift\+F2 bound$', r'^Keys: Bookmarks\.GoTo1 Control\+1 bound$', r'^Keys: Bookmarks\.GoTo9 Control\+9 bound$',
		 r'^Keys: Navigate\.NextChange Control\+Alt\+Shift\+Cursor Down bound$', r'^Keys: Navigate\.PreviousChange Control\+Alt\+Shift\+Cursor Up bound$',
		 r'^Keys: Navigate\.HighlightUsages Control\+Shift\+F7 bound$',
		 r'^Keys: Navigate\.RecentFiles Control\+E bound$', r'^Keys: Navigate\.RecentLocations Control\+Shift\+E bound$',
		 r'^Keys: Navigate\.LastEditLocation Control\+Shift\+Backspace bound$', r'^Keys: Navigate\.SelectIn Alt\+F1 bound$',
		 r'^Keys: Window\.Switcher Control\+Tab bound$', r'^Keys: Window\.SwitcherBackward Control\+Shift\+Tab bound$',
		 r'^Keys: Window\.NextTab Alt\+Cursor Right bound$', r'^Keys: Window\.PreviousTab Alt\+Cursor Left bound$',
		 r'^Keys: View\.QuickDefinition Control\+Shift\+I bound$', r'^Keys: View\.ParameterInfo Control\+P bound$', r'^Keys: View\.TypeInfo Control\+Shift\+P bound$',
		 r'^Keys: Navigate\.TypeHierarchy Control\+H bound$', r'^Keys: Navigate\.MethodHierarchy Control\+Shift\+H bound$', r'^Keys: Navigate\.CallHierarchy Control\+Alt\+H bound$',
		 r'^Keys: View\.Hierarchy Alt\+8 bound$', r'^Keys: View\.Bookmarks Alt\+2 bound$', r'^Keys: View\.FindUsages Alt\+3 bound$', r'^Keys: View\.Run Alt\+4 bound$',
		 r'^Keys: View\.Debug Alt\+5 bound$', r'^Keys: View\.Build Alt\+6 bound$', r'^Keys: View\.Find Alt\+9 bound$', r'^Keys: View\.HideAllToolWindows Control\+Shift\+F12 bound$',
		 r'^Keys: Navigate\.ShowUsages Control\+Alt\+F7 bound$', r'^Keys: Edit\.Find Control\+F bound$', r'^Keys: Edit\.Replace Control\+R bound$',
		 r'^Keys: Edit\.FindNext F3 bound$', r'^Keys: Edit\.FindPrevious Shift\+F3 bound$', r'^Keys: Edit\.FindWordAtCaret Control\+F3 bound$',
		 r'^Keys: Edit\.FindInFiles Control\+Shift\+F bound$', r'^Keys: Edit\.ReplaceInFiles Control\+Shift\+R bound$',
		 r'^Keys: Build\.Build Control\+F9 bound$', r'^Keys: Build\.Cancel Control\+Pause/Break bound$',
		 r'^Keys: Run\.Start Control\+F5 bound$', r'^Keys: Debug\.Start F5 bound$', r'^Keys: Debug\.BreakAll Control\+Alt\+Pause/Break bound$',
		 r'^Buttons: Run \[Run\.Start\] Debug \[Debug\.Start\] Profile \[Run\.Profile\]$'], [r'NOT BOUND', r'\[none\]']),
	('docs-go-to-source', dict(MakeDocsCopy(), **{
		#Control+B on a page's reference to code goes where the website's link goes: CShape::Init's declaration in its
		#header (not its definition in Shapes.cpp).
		'WAIT_INDEX': '1', 'OPEN': 'Docs/shapes.md', 'CARET': '3:36', 'DEBUG': 'gotosource,edit:print'}),
		[r'Shapes\.h \(focus\) line 11: \[\tvoid\tInit\(int iSides\);\]$'], [r'Shapes\.cpp \(focus\)']),
	('docs-find-usages', dict(MakeDocsCopy(), **{
		#A page's references are usages of what they name, in their own group: CShape is named by three of them.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '5:8', 'EDIT': 'usages'}),
		[r'^Usages of CShape  5 usages$', r'^  Usage in documentation  3 usages$', r'^      shapes\.md  3$', r'^        3: A \[`CShape`\]'], []),
	('docs-change-signature', dict(MakeDocsParametersCopy(), **{
		#A page's reference isn't in Change Signature's way (RefactoringGapsPlan.txt B6: it was "named without being
		#called ... its address, or a pointer to it"), and one that writes the parameters is written with the new ones.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '11:7',
		'DEBUG': 'edit:renamesearch:---s,edit:changesignature:0;+bool|bRound|false|,printdisklines:Docs/shapes.md,printdisklines:Shapes.h'}),
		[r'^New signature: void CShape::Init\(int iSides, bool bRound\)$', r"^Status: Changed CShape::Init's signature: .*  1 reference in a page\.$",
		 r'^3\|A \[`CShape`\] is made by \[`CShape::Init`\] and asked \[`CShape::GetSides`\]\.$', r'^5\|With its sides: \[`CShape::Init\(int, bool\)`\]\.$',
		 r'^11\|\tvoid\tInit\(int iSides, bool bRound\);$'],
		[r'^Conflict', r'not changed']),
	('docs-change-signature-list', dict(MakeDocsParameterListCopy(), **{
		#A description's list of the parameters follows Change Signature: iSize renamed iLength and moved first, bRound
		#taken out, iSides's two lines kept whole.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '11:7',
		'DEBUG': 'edit:renamesearch:---s,edit:changesignature:2=iLength;0,printdisklines:Shapes.md'}),
		[r'^New signature: void CShape::Init\(int iLength, int iSides\)$',
		 r"^Status: Changed CShape::Init's signature: .*  1 list of its parameters in a description\.$",
		 r'^9\|- `iLength`: how big\.$', r'^10\|- `iSides`: how many\.$', r'^11\|  More about them\.$', r'^11 lines$'],
		[r'bRound`', r'^Conflict', r'not changed']),
	('docs-rename', dict(MakeDocsCopy(), **{
		#Rename changes a page's references exactly: CShape::Init's, and not CShape::GetSides's.  With the search for
		#text occurrences on, the page's reference isn't changed twice.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '11:7',
		'DEBUG': 'edit:renamesearch:-t-s,edit:rename:Start,printdisklines:Docs/shapes.md'}),
		[r'^3\|A \[`CShape`\] is made by \[`CShape::Start`\] and asked \[`CShape::GetSides`\]\.$'], [r'StartStart', r'Rename stopped']),
	('docs-rename-class-page', dict(MakeDocsClassPageCopy(), **{
		#Rename of a class changes the links to its class page (classes/CShape.md, made from its description Shapes.md),
		#its #anchor kept, and not a link to another class's; its description's heading is a reference, renamed too.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '5:8',
		'DEBUG': 'edit:renamesearch:---s,edit:rename:CFigure,printdisklines:Docs/shapes.md,printdisklines:Shapes.md'}),
		[r'^Status: Renamed CShape to CFigure: .*, 1 link to its class page in ',
		 r'^5\|See \[its page\]\(classes/CFigure\.md#members\) and \[another\]\(classes/CShapes\.md\)\.$', r'^1\|## \[`CFigure`\]$'],
		[r'classes/CShape\.md', r'Rename stopped']),
	('docs-rename-file', dict(MakeDocsCopy(), **{
		#Rename File on a page changes the links to it in the other pages: index.md's, its #anchor kept.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/shapes.md', 'DEBUG': 'edit:renamefile:figures.md,printdiskfile:Docs/index.md'}),
		[r'^Status: Renamed shapes\.md to figures\.md: 0 #includes, 1 link in 1 file, 1 project\.$', r'^See \[the shapes\]\(figures\.md#making\)\.$'],
		[r'shapes\.md#making']),
	('docs-rename-file-description', dict(MakeDocsDescriptionCopy(), **{
		#Rename File on a header with its related files takes its description with it (Shapes.md beside Shapes.h:
		#HCP65/Website/DocsPlan.txt J5): on the disk and in the project.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'DEBUG': 'edit:renamefilerelated:Figures.h,printprojectfiles,printdiskfile:Figures.md'}),
		[r'^Status: Renamed Shapes\.h to Figures\.h and 2 more files: ', r'^Project files: .*Figures\.cpp .*Figures\.h .*Figures\.md',
		 r'^## \[`CShape`\]$'],
		[r'Project files:.* Shapes\.(h|md|cpp)', r'Rename stopped', r"Can't rename"]),
	('docs-problems', dict(MakeDocsCopy(), **{
		#A page's problems are what the website's build would say: a reference that names nothing is an error, a plain
		#code span naming a class a warning.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/shapes.md', 'DEBUG': 'checked,printproblems'}),
		[r'^Problems: shapes\.md 1 errors, 1 warnings$', r'^  4:9 error: \[`CShape::Kill`\] names nothing the indexed solutions declare$',
		 r'^  4:35 warning: `CShape` names class CShape \(\S*Shapes\.h:5\): write \[`CShape`\] to link to it$'], []),
	('problems-host-globals', dict(MakeIncludeChainCopy(), **{
		#A native configuration's check has no error at a global the compiler would write a start up routine for (a
		#struct, or a table of them, holding a string's or a variable's address): the host has no back end, and each was
		#"This global's construction or destruction uses C++ the IR front end doesn't support yet", a red mark on
		#CppTokeniser.cpp's and Punctuators.cpp's tables (RefactoringGapsPlan.txt question 6).
		'WAIT_INDEX': '1', 'OPEN': 'Table.cpp', 'DEBUG': 'checked,printproblems'}),
		[r'^Problems: Table\.cpp 0 errors, 0 warnings$'], [r"doesn't support yet"]),
	('docs-colours', dict(MakeDocsCopy(), **{
		#A page is coloured as Markdown (CMarkdownHighlighter), its references as what they name; it was plain before.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/shapes.md', 'DEBUG': 'checked,printspans'}),
		[r'^Spans: changed$'], []),
	('docs-open-with-system', dict(MakeDocsCopy(), **{
		#Open with System Program, in Solution Explorer's menu, starts the system's program on the selected file (here
		#the checks' stand-in, which writes the file it was given in Opened.txt).
		'WAIT_INDEX': '1', 'DEBUG': 'edit:explorerselect:shapes.md,command:Explorer.OpenWithSystemProgram,diskfile:Opened.txt,printstatus,printdiskfile:Opened.txt'}),
		[r"^Status line: Opened shapes\.md with the system's program\.$", r'Docs[/\\]shapes\.md$'], [r"Couldn't open"]),
	('docs-build', dict(MakeDocsCopy(), **{
		#A Makefile project is built by its build command, its output the build's: Site's prints a problem as GCC would.
		'WAIT_INDEX': '1', 'CONFIGURATION': 'Debug|GCC-x64', 'DEBUG': 'command:Build.Build,built,printbuild'}),
		[r'Building Site: echo', r'^\.\./Docs/shapes\.md:4:9: error: a problem the website build found$', r'build succeeded'], [r'MSVC builds need Windows']),
	('docs-build-problems', dict(MakeDocsGCCErrorCopy(), **{
		#The Project tab after a build whose problem is GCC's form (file:line:column: fatal error: text): its row is
		#the text and its place (CleanupPlan3 W2: it was the whole output line, as only MSVC's "): " was looked for).
		'WAIT_INDEX': '1', 'CONFIGURATION': 'Debug|GCC-x64', 'DEBUG': 'command:Build.Build,built,edit:problems:project'}),
		[r'^Problems tab: Project$', r'^Shapes\.cpp  1 error$', r'^  a problem GCC found  4:9$'],
		[r'^  .*Shapes\.cpp:4:9', r'^  .*fatal error']),
	('docs-preview', dict(MakeDocsCopy(), **{
		#A page's tab shows its preview beside its editor (MarkdownPreviewPlan.txt P4): its blocks with their source
		#lines, its runs' styles and links; a reference to code in the colour of what it names, one that names nothing
		#in the error colour; a ```cpp block coloured; a mermaid flowchart a diagram, drawn as the website draws it, and a
		#class diagram (DiagramPlan.txt F2), at the page's end, its base above.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/preview.md', 'DEBUG': 'checked,wait:200,edit:printpreview'}),
		[r'^Preview: EditorAndPreview, top line 1, editor top line 1, caret line 1$', r'^Heading 0-0 level 1 "Preview"$',
		 r'^Paragraph 2-3 "A paragraph with " "bold"b ", " "italic"i " and " "code"c "\. It names " "Shapes\.h"c@0 " and " "CMissing"c@1 "\."$',
		 r'^List 7-10$', r'^    Paragraph 7-7 "A page: " "the index"@2 "\."$', r'^        Paragraph 10-10 "A nested item\."$',
		 r'^Table 12-15$', r'^  Row 12-12 header$', r'^    Cell 15-15 level 1 "4"$', r'^Code 19-21 \[cpp\] "int iSides = 3;  // A comment\."$',
		 r'^Diagram 23-26 \[mermaid\]', r'^Box 28-29 \[A note\]$', r'^Quote 31-31$', r'^Rule 33-33$',
		 r'^Paragraph 153-153 "Paragraph 60 of the tail, so the page scrolls\."$', r'^Diagram 155-161 \[mermaid\]',
		 r'^Link 0: reference Shapes\.h -> Shapes\.h:0$', r'^Link 1: reference CMissing error: \[`CMissing`\] names nothing',
		 r'^Link 2: page index\.md#docs -> index\.md #docs$', r'^Link 3: anchor #code #code$', r'^Link 4: external https://example\.com/$',
		 r'^Preview coloured: 2 runs, 3 code colours$', r'^Diagram drawn: 2 boxes, 1 lines, left to right, fits$',
		 r'^Diagram drawn: 2 boxes, 1 lines, top to bottom, fits$'], [r'not parsed', r'^Preview: none']),
	('docs-preview-layouts', dict(MakeDocsCopy(), **{
		#The View menu's layouts change the active page's tab, as its bar's buttons do, and the page keeps the layout
		#it was left in, in the workspace's per-user file; Editor and Preview, the default, isn't written.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/preview.md', 'SAVE_LAYOUT': '1',
		'DEBUG': 'checked,command:View.PreviewOnly,wait:100,edit:printpreview,command:View.EditorOnly,edit:printpreview,printuserfile,'
				 'command:View.EditorAndPreview,edit:printpreview,printuserfile'}),
		[r'^Preview: PreviewOnly, top line 1, editor top line 0, caret line 1$', r'^Preview: EditorOnly, top line 0, editor top line 1, caret line 1$',
		 r'^User file:$', r'<PreviewLayout File="\S*preview\.md" Layout="EditorOnly"/>',
		 r'^Preview: EditorAndPreview, top line 1, editor top line 1, caret line 1$', r'^User file:$'], [r'Layout="PreviewOnly"', r'Layout="EditorAndPreview"']),
	('docs-preview-layout-kept', dict(MakeDocsPreviewCopy('  <PreviewLayout File="{folder}/Docs/preview.md" Layout="PreviewOnly"/>\n'), **{
		#A page opened shows the layout its tab was left in.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/preview.md', 'DEBUG': 'checked,wait:100,edit:printpreview'}),
		[r'^Preview: PreviewOnly, top line 1, editor top line 0, caret line 1$'], []),
	('docs-preview-links', dict(MakeDocsCopy(), **{
		#A press on a preview's link: a reference to code goes to what it names (Back returns), a link to another page
		#opens it at its anchor's heading, a link to a heading of the page scrolls the preview there (the editor
		#follows), a link to another website shows its address and copies it.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/preview.md',
		'DEBUG': 'checked,wait:100,edit:previewlink:the code,wait:100,edit:printpreview,edit:previewlink:https://example.com/,printstatus,'
				 'edit:printclipboard,edit:previewlink:Shapes.h,edit:print,command:Navigate.Back,edit:print,edit:previewlink:the index,wait:300,edit:print'}),
		[r'^Preview: EditorAndPreview, top line 18, editor top line 18, caret line 1$', r'^Status line: https://example\.com/ \(copied\)$',
		 r'^https://example\.com/$', r'Shapes\.h \(focus\) line 1: \[#ifndef __SHAPES_H__\]$', r'preview\.md \(focus\) line 1: \[# Preview\]$',
		 r'index\.md \(focus\) line 1: \[# Docs\]$'], [r'has no link', r'names no file', r'no such heading']),
	('docs-preview-scroll', dict(MakeDocsCopy(), **{
		#The editor and its preview scroll together, by the source line at their tops, each way.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/preview.md',
		'DEBUG': 'checked,wait:100,edit:scroll:60,wait:100,edit:printpreview,edit:previewscroll:100,wait:100,edit:printpreview'}),
		[r'^Preview: EditorAndPreview, top line 60, editor top line 60, caret line 1$',
		 r'^Preview: EditorAndPreview, top line 100, editor top line 100, caret line 1$'], []),
	('docs-preview-scroll-off', dict(MakeDocsCopy(), **{
		#Settings' Editor page: the tick for scrolling a page's preview with its editor, unticked and kept by OK, is
		#written with the settings, and the editor then scrolls alone.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/preview.md', 'SETTINGS': MakeSettingsFile(), 'EDITOR_EDITS': 'previewsync:false', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'checked,wait:100,clickmenu:File/Settings...,answered:1,printsettings,edit:scroll:60,wait:100,edit:printpreview'}),
		[r'^Dialog \[Settings\] answered OK$', r'<Editor Breadcrumbs="true" StickyLines="true" PreviewScrollSync="false"/>',
		 r'^Preview: EditorAndPreview, top line 1, editor top line 60, caret line 1$'], []),
	('docs-preview-edit', dict(MakeDocsCopy(), **{
		#The preview follows the page's edits, after the pause before it is coloured again, the caret's line in view.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/preview.md',
		'DEBUG': 'checked,wait:100,edit:caret:120:1,edit:type:Typed ,wait:700,checked,wait:100,edit:printpreview'}),
		[r'^Preview: EditorAndPreview, top line 1[01][0-9], editor top line 1[01][0-9], caret line 120$',
		 r'^Paragraph 119-119 "Typed Paragraph 43 of the tail, so the page scrolls\."$'], []),
	('docs-preview-find', dict(MakeDocsCopy(), **{
		#Find in Preview Only searches the preview's text, block after block in page order (the user, MarkdownPreviewPlan.txt
		#decision 9), each match marked on the preview's scroll bar: Enter and Shift+F3 step its matches round the ends, the
		#preview scrolled to each; Replace and In Selection aren't offered there.  Back in Editor and Preview the bar
		#searches the editor, In Selection shown again; Escape closes it.  F3 with no bar open in Preview Only opens it on the preview with what was last searched for.
		'WAIT_INDEX': '1', 'OPEN': 'Docs/preview.md',
		'DEBUG': 'checked,command:View.PreviewOnly,wait:100,command:Edit.Find,edit:findbar:text:of the tail,edit:printfindbar,edit:key:enter,edit:printfindbar,'
				 'edit:keys:Shift+F3,edit:keys:Shift+F3,edit:printfindbar,wait:100,edit:printpreview,edit:findbar:text:Sides,edit:printfindbar,'
				 'edit:key:enter,edit:printfindbar,command:Edit.Replace,edit:printfindbar,command:View.EditorAndPreview,edit:printfindbar,edit:key:escape,'
				 'edit:printfindbar,command:View.PreviewOnly,edit:keys:F3,edit:printfindbar'}),
		[r'^Find bar: \[of the tail\] 1 of 60 in preview line 36 no In Selection, 60 marks$', r'^Find bar: \[of the tail\] 2 of 60 in preview line 38 no In Selection, 60 marks$',
		 r'^Find bar: \[of the tail\] 60 of 60 in preview line 154 no In Selection, 60 marks$', r'^Preview: PreviewOnly, top line 1[0-5][0-9], editor top line 0, caret line 1$',
		 r'^Find bar: \[Sides\] 1 of 2 in preview line 13 no In Selection, 2 marks$', r'^Find bar: \[Sides\] 2 of 2 in preview line 2[01] no In Selection, 2 marks$',
		 r'^Find bar: \[Sides\] 2 of 2 in preview line 2[01] no In Selection, 2 marks$', r'^Find bar: \[Sides\] [12] of 2, 2 marks$', r'^Find bar: closed, 0 marks$',
		 r'^Find bar: \[Sides\] 1 of 2 in preview line 13 no In Selection, 2 marks$'], [r'replace \[']),
	('virtual-after-edits', {
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'CalcExpression.h', 'CARET': '37:18',
		'EDIT': 'renamable,replace:37|virtual |,caret:37:9,renamable'},
		[r'^Rename: IsParentheses \[CCalcExpression::IsParentheses\(\) const\] at 7 places, 1 overrides$',
		 r'^Rename: IsParentheses \[CCalcExpression::IsParentheses\(\) const\] at 5 places, 0 overrides$'], []),
	('keymap-save', {
		#Keys added and taken away apply straight away and are kept, and a command's others stay.
		'DIALOG_ANSWER': 'OK', 'KEYMAP': MakeKeymapFile(),
		'KEYMAP_EDITS': 'select:Navigate.GoToSource;add:Control+K;select:Debug.StepOver;remove;select:Edit.Copy;remove;add:Control+Shift+K',
		'DEBUG': 'command:File.Settings,answered:1,printstatus,printkeys,printmenus,printkeymap'},
		[r'^Keymap: Ctrl\+K is free\.$', r'^Keymap: Ctrl\+Shift\+K is free\.  It shadows Git: Push there\.$', r'^Status line: Saved the keymap\.$',
		 r'^Keys: Edit\.Copy Control\+Shift\+K bound$', r'^Keys: Navigate\.GoToSource Control\+B bound$', r'^Keys: Navigate\.GoToSource Control\+K bound$',
		 r'Copy \[Ctrl\+Shift\+K\]', r'Step Over,', r'^Menu Editor: Go to Source \[Ctrl\+B\]',
		 r'^Keymap file:$', r'Name="Edit\.Copy"', r'Control\+Shift\+K', r'Name="Navigate\.GoToSource"', r'Control\+B', r'Control\+K', r'Name="Debug\.StepOver"'],
		[r'Keys: Debug\.StepOver', r'Keys: Edit\.Copy Control\+C', r'Name="File\.Save"', r'NOT BOUND', r'ERROR']),
	('keymap-read', {
		#Those kept come back as the IDE starts, and a command that isn't one any more is ignored.
		'KEYMAP': MakeKeymapFile('<Keymap>\n  <Command Name="Navigate.GoToSource"><Keys>Control+K</Keys></Command>\n'
			'  <Command Name="Debug.StepOver"/>\n  <Command Name="Edit.Copy"><Keys>Control+Shift+K</Keys></Command>\n'
			'  <Command Name="No.Such"><Keys>F1</Keys></Command>\n</Keymap>\n'),
		'DEBUG': 'printkeys,printmenus'},
		[r'^Keys: Edit\.Copy Control\+Shift\+K bound$', r'^Keys: Navigate\.GoToSource Control\+K bound$', r'Copy \[Ctrl\+Shift\+K\]', r'^Menu Editor: Go to Source \[Ctrl\+K\]'],
		[r'Keys: Debug\.StepOver', r'Keys: Navigate\.GoToSource Control\+B', r'Keys: Edit\.Copy Control\+C', r'No\.Such', r'NOT BOUND', r'ERROR']),
	('keymap-bad-file', {
		#One that isn't a keymap is said, and the default keys are used.
		'KEYMAP': MakeKeymapFile('<NotAKeymap/>\n'), 'DEBUG': 'printkeys'},
		[r"^Status: The keymap couldn't be read: the default keys are used\.$", r'^Keys: Edit\.Copy Control\+C bound$', r'^Keys: Debug\.StepOver F10 bound$'], [r'NOT BOUND']),
	('keymap-cancel', {
		#Nothing changes, nothing is written.
		'DIALOG_ANSWER': 'Cancel', 'KEYMAP': MakeKeymapFile(), 'KEYMAP_EDITS': 'select:Debug.StepOver;remove;add:Control+K',
		'DEBUG': 'command:File.Settings,answered:1,printkeys,printkeymap'},
		[r'^Keys: Debug\.StepOver F10 bound$', r'^\(none\)$'], [r'Keys: Debug\.StepOver Control\+K', r'Saved the keymap']),
	('keymap-move', {
		#A key has one command, so giving it to another moves it, and two can swap theirs.
		'DIALOG_ANSWER': 'OK', 'KEYMAP': MakeKeymapFile(),
		'KEYMAP_EDITS': 'select:Navigate.GoToSource;add:F5;select:Debug.Start;add:Control+B;select:Navigate.GoToSource;show',
		'DEBUG': 'command:File.Settings,answered:1,printkeys'},
		[r'^Keymap: F5 moves here from Debug: Start Debugging\.$', r'^Keymap: Ctrl\+B moves here from Navigate: Go to Source\.$',
		 r'^Keymap row: Navigate\.GoToSource \[F5\]$', r'^Keymap row: Debug\.Start \[Ctrl\+B\]$',
		 r'^Keys: Navigate\.GoToSource F5 bound$', r'^Keys: Debug\.Start Control\+B bound$'],
		[r'Keys: Navigate\.GoToSource Control\+B', r'Keys: Debug\.Start F5', r'NOT BOUND', r'ERROR']),
	('keymap-refused', {
		#What types can't be had by anything, and what a dialog or text field needs only by an editor's.  A Global key an
		#editor action has stays the editor's there, which is said.
		'DIALOG_ANSWER': 'OK', 'KEYMAP': MakeKeymapFile(),
		'KEYMAP_EDITS': 'select:Debug.StepOver;add:Q;add:Shift+Q;add:Space;add:Enter;add:Control+C;add:Cursor Up;add:F10;add:Control+D;select:Editor.Up;add:Q;add:F8;select:Edit.Copy;add:Tab',
		'DEBUG': 'command:File.Settings,answered:1,printkeys'},
		[r'^Keymap: Q types a character: add Ctrl or Alt\.$', r'^Keymap: Shift\+Q types a character: add Ctrl or Alt\.$', r'^Keymap: Space types a character: add Ctrl or Alt\.$',
		 r'^Keymap: Enter is needed by dialogs and text fields\.$', r'^Keymap: Ctrl\+C moves here|^Keymap: Ctrl\+C is needed by dialogs and text fields\.$', r'^Keymap: Up is needed by dialogs and text fields\.$',
		 r'^Keymap: F10 is already its shortcut\.$', r'^Keymap: Ctrl\+D is free\.  Editor Actions: Duplicate keeps it over the Editor\.$',
		 r'^Keymap: Q types a character: add Ctrl or Alt\.$', r'^Keymap: F8 is free\.$', r'^Keymap: Tab moves here from Editor Actions: Tab\.$',
		 r'^Keys: Edit\.Copy Tab bound$', r'^Keys: Editor\.Up Cursor Up bound$', r'^Keys: Editor\.Up F8 bound$', r'^Keys: Editor\.Duplicate Control\+D bound$', r'^Keys: Debug\.StepOver F10 bound$', r'^Keys: Debug\.StepOver Control\+D bound$'],
		[r'Keys: Debug\.StepOver Q', r'Keys: Debug\.StepOver Enter', r'Keys: Editor\.Tab', r'NOT BOUND', r'ERROR']),
	('keymap-reset', {
		#One command back, taking its keys from whichever has them, then all of them, which leaves nothing to keep.
		'DIALOG_ANSWER': 'OK', 'KEYMAP': MakeKeymapFile(),
		'KEYMAP_EDITS': 'select:Navigate.GoToSource;add:F5;select:Debug.Start;reset;select:Navigate.GoToSource;show;select:Debug.StepOver;remove;resetall',
		'DEBUG': 'command:File.Settings,answered:1,printkeys,printkeymap'},
		[r'^Keymap row: Navigate\.GoToSource \[Ctrl\+B\]$', r'^Keys: Debug\.Start F5 bound$', r'^Keys: Debug\.StepOver F10 bound$', r'^Keymap file:$', r'<Keymap'],
		[r'Keys: Navigate\.GoToSource F5', r'Name="', r'NOT BOUND', r'ERROR']),
	('keymap-capture', {
		#Add Shortcut, over the Settings dialog: OK gives the command the keys.
		'DIALOG_ANSWER': 'OK', 'KEYMAP': MakeKeymapFile(), 'KEYMAP_EDITS': 'select:Navigate.GoToSource;capture:Control+K',
		'DEBUG': 'command:File.Settings,answered:2,printkeys'},
		[r'^Dialog \[Add Shortcut\] answered OK$', r'^Dialog \[Settings\] answered OK$', r'^Keys: Navigate\.GoToSource Control\+K bound$'], [r'ERROR']),
	('keymap-capture-cancel', {
		#Cancel in Add Shortcut, and Settings is still there to be answered.
		'DIALOG_ANSWER': 'Cancel', 'KEYMAP': MakeKeymapFile(), 'KEYMAP_EDITS': 'select:Navigate.GoToSource;capture:Control+K',
		'DEBUG': 'command:File.Settings,answered:2,printkeys'},
		[r'^Dialog \[Add Shortcut\] answered Cancel$', r'^Dialog \[Settings\] answered Cancel$'], [r'Keys: Navigate\.GoToSource Control\+K', r'ERROR']),
	('file-commands', {
		#Menu items that became commands run from their names, as their keys would.  A file chooser isn't answered, so
		#those aren't run here.
		'OPEN': 'CalculatorParser.cpp', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'command:Git.CompareWithBranch,answered:1,command:Git.CompareWithRevision,answered:2,command:Git.CompareWithHead,printdiffs,command:Window.ResetLayout,printtabs'},
		[r'^Dialog \[.*\] answered Cancel$', r'^Dialog \[.*\] answered Cancel$', r'^Diffs: \[>CalculatorParser\.cpp \(HEAD vs\. Your version\)\]$', r'^Tabs: .*CalculatorParser\.cpp'], [r'not found']),
	('view-menu', {
		'OPEN': 'CalculatorParser.cpp', 'DEBUG': 'clickmenu:View/Debug,clickmenu:Window/Close All Documents,printtabs'},
		[r'^Tabs:$'], [r'not found', r'disabled']),
	('editor-clicks', {
		#A double click in the editor selects the word under the pointer, a triple click its line with its line feed (the
		#caret then on the next line).  Real presses through the window, column 10 being the P of IsParentheses.
		'OPEN': 'CalcParentheses.h', 'CARET': '42:1',
		'DEBUG': 'edit:doubleclick:42:10,edit:printselection,waitdelay:doubleclick,edit:tripleclick:42:10,edit:printselection'},
		[r'^Selection: \[IsParentheses\] on line 42, caret line 42$', r'^Selection: \[\tbool\t\tIsParentheses\(void\) const override;$', r'^\] on line 43, caret line 43$'], []),
	('editor-drag-text', {
		#Dragging the selected text moves it: IsParentheses, selected by a double click, is pressed on and dropped at
		#the start of line 43's "void", where it stays selected.  Real presses through the window.
		'OPEN': 'CalcParentheses.h', 'CARET': '42:1',
		'DEBUG': 'edit:doubleclick:42:10,waitdelay:doubleclick,edit:dragtext:42:12:43:2,edit:printselection,edit:print'},
		[r'^Selection: \[IsParentheses\] on line 43, caret line 43$', r'CalcParentheses\.h \* \(focus\) line 43: \[\tIsParenthesesvoid\t\tPrint\(CChars\* psz\) override;\]$'], []),
	('editor-occurrences', {
		#The selected text's other occurrences in the file are highlighted: void, selected by a double click on line
		#42, is in the header six more times (case and all).  They are found at a tick after the selection changes.
		'OPEN': 'CalcParentheses.h', 'CARET': '42:1',
		'DEBUG': 'edit:doubleclick:42:22,edit:printselection,edit:printoccurrences'},
		[r'^Selection: \[void\] on line 42, caret line 42$', r'^Occurrences: 6 at 38:2 39:2 39:13 40:20 41:2 43:2$'], []),
	('editor-caret-usages', {
		#The caret resting on a symbol (300 ms) highlights its usages in the file, where it is declared marked w: pcChild in
		#Calculator.cpp's StripParentheses.  Moved within one they stay; moved off, or the file edited, they go at once;
		#after an edit they come back once the index has the edited text (where the edit moved one, there).  Only this
		#file's: StripParentheses' definition and uses, not its declaration in Calculator.h.
		'RECENT': CALCULATOR_RECENT, 'WAIT_INDEX': '1', 'OPEN': 'Calculator.cpp', 'CARET': '371:21',
		'DEBUG': 'waitdelay:caretusages,edit:printcaretusages,edit:caret:377:5,edit:printcaretusages,edit:caret:373:3,edit:printcaretusages,'
		         'edit:caret:371:21,edit:printcaretusages,waitdelay:caretusages,edit:printcaretusages,edit:replace:378|= pcChild|=  pcChild,edit:printcaretusages,'
		         'editsdone,edit:printcaretusages,edit:caret:369:20,waitdelay:caretusages,edit:printcaretusages'},
		[r'^Caret usages: 4 at 371:20w 377:4 378:21 379:13$', r'^Caret usages: 4 at 371:20w 377:4 378:21 379:13$', r'^Caret usages: 0 at$', r'^Caret usages: 0 at$',
		 r'^Caret usages: 4 at 371:20w 377:4 378:21 379:13$', r'^Caret usages: 0 at$', r'^Caret usages: 4 at 371:20w 377:4 378:22 379:13$',
		 r'^Caret usages: 6 at 369:19w 402:3 408:3 409:3 416:3 431:3$'], []),
	('editor-extend-selection', {
		#Extend Selection grows through the syntax as well as the text: from mpcLeft to the member access (the syntax's),
		#the brackets' inside then the brackets (the text's), the call (the syntax's); Shrink goes back.  Straight after an
		#edit (before the edits pause) the text is parsed for it then and there.
		'OPEN': 'Calculator.cpp', 'CARET': '408:33',
		'DEBUG': 'edit:extend,edit:printselection,edit:extend,edit:printselection,edit:extend,edit:printselection,'
		         'edit:extend,edit:printselection,edit:extend,edit:printselection,edit:shrink,edit:printselection,'
		         'edit:replace:409|->mpcRight)|->mpcRight ),edit:caret:409:33,edit:extend,edit:extend,edit:printselection'},
		[r'^Selection: \[mpcLeft\] on line 408', r'^Selection: \[pcBinary->mpcLeft\] on line 408', r'^Selection: \[&pcBinary->mpcLeft\] on line 408',
		 r'^Selection: \[\(&pcBinary->mpcLeft\)\] on line 408', r'^Selection: \[StripParentheses\(&pcBinary->mpcLeft\)\] on line 408',
		 r'^Selection: \[\(&pcBinary->mpcLeft\)\] on line 408', r'^Selection: \[pcBinary->mpcRight\] on line 409'], []),
	('editor-box-selection', {
		#Alt+Shift and the arrows make a box (column) selection, as Visual Studio's: from void on line 41 down two rows and
		#right four characters is each row's first word.  Typing replaces each, leaving a caret on each row; undo puts the
		#text back and ends the box.
		'OPEN': 'CalcParentheses.h', 'CARET': '41:2',
		'DEBUG': 'edit:keys:Alt+Shift+Cursor Down,edit:keys:Alt+Shift+Cursor Down,edit:keys:Alt+Shift+Cursor Right,'
		         'edit:keys:Alt+Shift+Cursor Right,edit:keys:Alt+Shift+Cursor Right,edit:keys:Alt+Shift+Cursor Right,edit:printbox,'
		         'edit:key:type:X,edit:printbox,edit:print,command:Edit.Undo,edit:printbox,edit:print'},
		[r'^Box: \[void\] \[bool\] \[void\]$', r'^Box: \[\] \[\] \[\]$', r'CalcParentheses\.h \* \(focus\) line 43: \[\tX\t\tPrint\(CChars\* psz\) override;\]$',
		 r'^Box: none$', r'CalcParentheses\.h \(focus\) line 43: \[\tvoid\t\tPrint\(CChars\* psz\) override;\]$'], []),
	('editor-gutter-select', {
		#Pressing a line's number in the gutter selects the line with its line feed; a shift press on line 40's number
		#then selects from where that selection started (line 42's start) up to line 40's start.  Real presses through
		#the window.
		'OPEN': 'CalcParentheses.h', 'CARET': '42:1',
		'DEBUG': 'edit:gutterclick:42,edit:printselection,waitdelay:doubleclick,edit:shiftgutterclick:40,edit:printselection'},
		[r'^Selection: \[\tbool\t\tIsParentheses\(void\) const override;$', r'^\] on line 43, caret line 43$', r'^Selection: \[\tCNumber\t\tEvaluate\(void\) override;$', r'^\tvoid\t\tSetExpression\(CCalcExpression\* pcExpression\);$', r'^\] on line 42, caret line 40$'], []),	('editor-paste-history', {
		#Paste from History (Control+Shift+V), as IntelliJ IDEA's: three words copied from line 42 are the clipboard's
		#history, newest first; Choose Content to Paste lists them, down selects and previews the second, and OK pastes
		#it at the caret and makes it the newest, so a plain Control+V pastes it again.  The run's clipboard is its own,
		#not the system's.
		'OPEN': 'CalcParentheses.h', 'CARET': '42:1', 'DIALOG_KEYS': 'down', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:doubleclick:42:2,edit:keys:Control+C,edit:doubleclick:42:10,edit:keys:Control+C,edit:doubleclick:42:22,edit:keys:Control+C,edit:printclipboardhistory,edit:caret:1:1,edit:keys:Control+Shift+V,answered:1,edit:printclipboardhistory,edit:keys:Control+V,edit:print'},
		[r'^Clipboard history: 3 \[void\] \[IsParentheses\] \[bool\]$', r'^Paste history \[\]: void \*IsParentheses bool$', r'^Paste preview: \[IsParentheses\]$',
		 r'^Dialog \[Choose Content to Paste\] answered OK$', r'^Clipboard history: 3 \[IsParentheses\] \[void\] \[bool\]$',
		 r'^Edit menu:.* Paste Paste from History\.\.\. Select All', r'CalcParentheses\.h \* \(focus\) line 1: \[IsParenthesesIsParentheses/\*\* -'], []),
	('editor-paste-block', {
		#What a box selection copies is a block: pasted at a plain caret it goes in as a column, a row to each line from
		#the caret down.  "bool" and "void" from lines 42 and 43, pasted at the start of line 1: line 2, which is empty,
		#gets the second.
		'OPEN': 'CalcParentheses.h', 'CARET': '42:2',
		'DEBUG': 'edit:keys:Alt+Shift+Cursor Down,edit:keys:Alt+Shift+Cursor Right,edit:keys:Alt+Shift+Cursor Right,edit:keys:Alt+Shift+Cursor Right,edit:keys:Alt+Shift+Cursor Right,edit:printbox,edit:keys:Control+C,edit:printclipboardhistory,edit:caret:1:1,edit:keys:Control+V,edit:print'},
		[r'^Box: \[bool\] \[void\]$', r'^Clipboard history: 1 \[bool$', r'^void\]$', r'CalcParentheses\.h \* \(focus\) line 2: \[void\]$'], []),
	('editor-document-keys-scroll', {
		#Control+End and Control+Home, pressed on a keyboard (the script's, which the component input hears as it hears
		#a real one), move the caret to the document's end and start and the view with it.  The keys' actions keep the
		#layout, so the scroll pane has to ask for the layout that moves the text itself: it didn't, and the view stayed
		#where it was unless something else happened to lay the window out.
		'OPEN': 'CalculatorParser.cpp',
		'DEBUG': 'edit:printview,edit:press:Left Control,edit:tap:End,edit:release:Left Control,edit:printview,edit:press:Left Control,edit:tap:Home,edit:release:Left Control,edit:printview'},
		[r'^View: lines 1 to \d+, caret line 1$', r'^View: lines \d+ to (\d{3,}), caret line \1$', r'^View: lines 1 to \d+, caret line 1$'], []),
	('key-repeat-default', {
		#Held keys repeat in the IDE (CComponentInput::SetRepeat) as Windows' defaults do: after half a second, thirty
		#times a second.
		'SOLUTION': NAVIGATION, 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'printkeyrepeat'},
		[r'^Key repeat: 500 ms, every 33 ms$'], []),
	('key-repeat-settings', {
		#Settings' Editor page: the delay and rate typed are kept by OK, given to the window's input straight away, and
		#written with the settings.
		'SOLUTION': NAVIGATION, 'SETTINGS': MakeSettingsFile(), 'EDITOR_EDITS': 'repeat:true;delay:300;rate:20', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/Settings...,answered:1,printkeyrepeat,printsettings'},
		[r'^Dialog \[Settings\] answered OK$', r'^Key repeat: 300 ms, every 50 ms$', r'<KeyRepeat On="true" Delay="300" Rate="20"/>'], []),
	('key-repeat-off', {
		#Unticked, held keys don't repeat; a number out of range keeps what there was.
		'SOLUTION': NAVIGATION, 'SETTINGS': MakeSettingsFile(), 'EDITOR_EDITS': 'repeat:false;delay:5;rate:500', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/Settings...,answered:1,printkeyrepeat,printsettings'},
		[r'^Key repeat: off$', r'<KeyRepeat On="false" Delay="500" Rate="30"/>'], []),
	('key-repeat-read', {
		#The settings as they were written.
		'SOLUTION': NAVIGATION,
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <KeyRepeat On="true" Delay="250" Rate="40"/>\n</Settings>\n'),
		'DEBUG': 'printkeyrepeat'},
		[r'^Key repeat: 250 ms, every 25 ms$'], []),
	('font-zoom-keys', {
		#View's Increase and Decrease Font Size (Control+= and Control+-) zoom every code view a pixel at a time, the
		#active editor's lines with it; Reset Font Size (Control+0) goes back to 13.  Each is shown and written.
		'SOLUTION': NAVIGATION, 'OPEN': 'Main.cpp', 'SETTINGS': MakeSettingsFile(),
		'DEBUG': 'printfontsize,command:View.IncreaseFontSize,command:View.IncreaseFontSize,printfontsize,command:View.DecreaseFontSize,printfontsize,'
		         'printsettings,command:View.ResetFontSize,printfontsize'},
		[r'^Font size: 13, editor lines 18 pixels, wheel zoom on$', r'^Status: Font size: 14$', r'^Status: Font size: 15$',
		 r'^Font size: 15, editor lines 21 pixels, wheel zoom on$', r'^Status: Font size: 14$', r'^Font size: 14, editor lines \d+ pixels',
		 r'<CodeFont Size="14" WheelZoom="true"/>', r'^Status: Font size: 13$', r'^Font size: 13, editor lines \d+ pixels'], []),
	('font-zoom-settings', {
		#Settings' Editor page: the size typed and the wheel's zoom unticked are kept by OK and written.
		'SOLUTION': NAVIGATION, 'OPEN': 'Main.cpp', 'SETTINGS': MakeSettingsFile(), 'EDITOR_EDITS': 'fontsize:18;wheelzoom:false', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/Settings...,answered:1,printfontsize,printsettings'},
		[r'^Dialog \[Settings\] answered OK$', r'^Font size: 18, editor lines \d+ pixels, wheel zoom off$', r'<CodeFont Size="18" WheelZoom="false"/>'], []),
	('font-zoom-range', {
		#A size out of range typed keeps what there was; zoomed, the size stops at 8 and 32.
		'SOLUTION': NAVIGATION, 'OPEN': 'Main.cpp', 'SETTINGS': MakeSettingsFile(), 'EDITOR_EDITS': 'fontsize:99', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:File/Settings...,answered:1,printfontsize,' + ','.join(['command:View.DecreaseFontSize'] * 7) + ',printfontsize'},
		[r'^Font size: 13, ', r'^Font size: 8, '], [r'^Font size: 7']),
	('font-zoom-read', {
		#The settings as they were written: the code opens in that size.
		'SOLUTION': NAVIGATION, 'OPEN': 'Main.cpp',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <CodeFont Size="20" WheelZoom="false"/>\n</Settings>\n'),
		'DEBUG': 'printfontsize'},
		[r'^Font size: 20, editor lines \d+ pixels, wheel zoom off$'], []),
	('quick-link', {
		#With Control held over a name the name is underlined and its declaration shown under it, as it is written,
		#with where it is declared: a member function's as its class declares it (the one of two of a name that the
		#call is of), a function's, an enumerator's, a parameter's, a local variable's, a class's, a field's with its
		#array's bounds, a typedef's and a static variable's.  A macro has its #define's line; a keyword and a number
		#have none.
		'SOLUTION': QUICK_INFO, 'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '1:1',
		'DEBUG': 'edit:printinfo,edit:linkhover:51:15,edit:printinfo,edit:linkhover:54:15,edit:printinfo,edit:linkhover:51:23,edit:printinfo,edit:linkhover:51:53,edit:printinfo,edit:linkhover:51:4,edit:printinfo,'
		         'edit:linkhover:45:8,edit:printinfo,edit:linkhover:43:14,edit:printinfo,edit:linkhover:21:3,edit:printinfo,edit:linkhover:7:21,edit:printinfo,edit:linkhover:4:20,edit:printinfo,'
		         'edit:linkhover:31:22,edit:printinfo,edit:linkhover:27:9,edit:printinfo,edit:linkhover:49:3,edit:printinfo,edit:linkhover:51:46,edit:printinfo,edit:linkhover:9:3,edit:printinfo,edit:linkhover:off,edit:printinfo'},
		[r'^Link: none$', r'^Link: \[Rect\] void Rect\(int iX, int iY, int iWidth, int iHeight, EPaintMode eMode = PM_Fill\) \| CPainter, Paint\.h:28$',
		 r'^Link: \[Rect\] void Rect\(int iX, int iY\) \| CPainter, Paint\.h:27$', r'^Link: \[Blend\] int Blend\(int iFirst, int iSecond, float fAmount\) \| Paint\.h:34$',
		 r'^Link: \[PM_Outline\] PM_Outline = 4 \| EPaintMode, Paint\.h:11$', r'^Link: \[pcPainter\] CPainter\* pcPainter \| Paint\.cpp:43$', r'^Link: \[iTotal\] int iTotal \| Paint\.cpp:45$',
		 r'^Link: \[CPainter\] class CPainter \| Paint\.h:19$', r'^Link: \[maiSizes\] int maiSizes\[PAINT_MAXIMUM\] \| CPainter, Paint\.h:23$',
		 r'^Link: \[PaintColour\] typedef unsigned int PaintColour \| Paint\.h:15$', r'^Link: \[gcDefaultPainter\] static CPainter gcDefaultPainter \| Paint\.cpp:4$',
		 r'^Link: \[Default\] static CPainter\* Default\(void\) \| CPainter, Paint\.h:30$', r'^Link: \[PAINT_MAXIMUM\] #define PAINT_MAXIMUM 8 \| Paint\.h:5$', r'^Link: none$', r'^Link: none$',
		 r'^Link: \[muiColour\] PaintColour muiColour \| CPainter, Paint\.h:22$', r'^Link: none$'], [r'ERROR', r'^Info: (parameters|type)']),
	('quick-link-pointer', {
		#The same with the pointer and the keys themselves: nothing until Control is down, then the name under the
		#pointer as it moves (the one just before it, on a comma), nothing once Shift is down too or Control is let
		#go; and Control+click still goes to the name's source.  The pointer is a hand while a name is a link, and
		#the text's I-beam otherwise.
		'SOLUTION': QUICK_INFO, 'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '51:1',
		'DEBUG': 'edit:printcrumbs,edit:pointer:51:15,edit:printinfo,edit:press:Left Control,edit:printinfo,edit:pointer:51:23,edit:printinfo,edit:pointer:51:20,edit:printinfo,edit:pointer:52:25,edit:printinfo,'
		         'edit:press:Left Shift,edit:printinfo,edit:release:Left Shift,edit:printinfo,edit:release:Left Control,edit:printinfo,'
		         'edit:press:Left Control,edit:controlclick:51:23,edit:release:Left Control,edit:printinfo,edit:print'},
		[r'^Link: none$', r'^Pointer: text, text over it$',
		 r'^Link: \[Rect\] void Rect\(int iX, int iY, int iWidth, int iHeight, EPaintMode eMode = PM_Fill\) \| CPainter, Paint\.h:28$', r'^Pointer: hand, hand over it$',
		 r'^Link: \[Blend\] int Blend\(int iFirst, int iSecond, float fAmount\) \| Paint\.h:34$', r'^Link: \[i\] int i \| Paint\.cpp:46$',
		 r'^Link: \[Count\] int Count\(void\) const \| CPainter, Paint\.h:29$', r'^Link: none$', r'^Pointer: text, text over it$',
		 r'^Link: \[Count\] int Count\(void\) const \| CPainter, Paint\.h:29$', r'^Pointer: hand, hand over it$', r'^Link: none$', r'^Pointer: text, text over it$',
		 r'^Link: none$', r'Paint\.cpp \(focus\) line 37: \[int Blend\(int iFirst, int iSecond, float fAmount\)\]'], [r'ERROR', r'^Info: (parameters|type)']),
	('quick-parameters', {
		#Parameter Info (Control+P): the parameters of the call the caret is in, the function called first and the
		#other of its name after it, the caret's argument's parameter marked; it follows the caret into a call
		#inside the call, on along the arguments and to another call, stays as an argument is typed, and goes when
		#the caret leaves every call or on Escape.  Outside a call, and in a for's brackets, the status line says so.
		'SOLUTION': QUICK_INFO, 'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '51:19',
		'DEBUG': 'command:View.ParameterInfo,edit:printinfo,edit:caret:51:31,edit:printinfo,edit:caret:51:46,edit:printinfo,edit:caret:51:52,edit:printinfo,edit:caret:54:27,edit:printinfo,'
		         'edit:key:type:1,edit:printinfo,edit:key:backspace,edit:caret:52:30,edit:printinfo,edit:caret:48:5,edit:printinfo,command:View.ParameterInfo,printstatus,edit:caret:49:8,command:View.ParameterInfo,printstatus,'
		         'edit:caret:15:7,command:View.ParameterInfo,edit:printinfo,edit:key:escape,edit:printinfo,edit:print'},
		[r'^Info: parameters$', r'^  \[int iX\], int iY, int iWidth, int iHeight, EPaintMode eMode = PM_Fill$', r'^  \[int iX\], int iY$',
		 r'^Info: parameters$', r'^  int iFirst, \[int iSecond\], float fAmount$', r'^Info: parameters$', r'^  int iX, int iY, \[int iWidth\], int iHeight, EPaintMode eMode = PM_Fill$', r'^  int iX, int iY$',
		 r'^Info: parameters$', r'^  int iX, int iY, int iWidth, int iHeight, \[EPaintMode eMode = PM_Fill\]$', r'^Info: parameters$', r'^  int iX, \[int iY\]$',
		 r'^  int iX, \[int iY\], int iWidth, int iHeight, EPaintMode eMode = PM_Fill$', r'^Info: parameters$', r'^  int iX, \[int iY\]$', r'^Info: parameters$', r'^  <no parameters>$',
		 r'^Info: none$', r"^Status line: The caret isn.t among a call.s arguments\.$", r"^Status line: The caret isn.t among a call.s arguments\.$",
		 r'^Info: parameters$', r'^  \[int iX\], int iY, int iWidth, int iHeight, EPaintMode eMode = PM_Fill$', r'^Info: none$', r'Paint\.cpp \* \(focus\) line 15: '], [r'ERROR', r'^Link: \[']),
	('quick-parameters-using', dict(MakeUsagesKernel('class CBase\n{\npublic:\n\tvoid Set(int i);\n\tvoid Set(const char* sz);\n};\n'
	                                                 'class CDerived : public CBase\n{\npublic:\n\tusing CBase::Set;\n\tvoid Set(float f);\n};\n'
	                                                 'void F(CDerived* p) { p->Set(1.5f); }\n'
	                                                 'class COther : public CBase\n{\npublic:\n\tvoid Set(float f);\n};\n'
	                                                 'void G(COther* p) { p->Set(2.5f); }\n'
	                                                 'int main(void) { return 0; }\n'), **{
		#Parameter Info lists after the called function the base class's functions of its name that a
		#using-declaration brings into its class, in the order the base declares them; a class without one hides them.
		'WAIT_INDEX': '1', 'OPEN': 'Kernel.cpp', 'CARET': '13:30',
		'DEBUG': 'command:View.ParameterInfo,edit:printinfo,edit:key:escape,edit:caret:19:30,command:View.ParameterInfo,edit:printinfo'}),
		[r'^Info: parameters$', r'^  \[float f\]$', r'^  \[int i\]$', r'^  \[const char\* sz\]$', r'^Info: parameters$', r'^  \[float f\]$'],
		[r'ERROR']),
	('quick-type', {
		#Type Info (Control+Shift+P): the type the symbol at the caret is declared with (a local variable's, a
		#parameter's, what a function returns, a field's with its array's bounds, a class as it is declared), or the
		#selected expression's; it goes when the caret moves.  With neither, the status line says so.
		'SOLUTION': QUICK_INFO, 'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '52:5',
		'DEBUG': 'command:View.TypeInfo,edit:printinfo,edit:caret:51:5,edit:printinfo,command:View.TypeInfo,edit:printinfo,edit:caret:52:25,command:View.TypeInfo,edit:printinfo,edit:caret:21:3,command:View.TypeInfo,edit:printinfo,'
		         'edit:caret:31:22,command:View.TypeInfo,edit:printinfo,edit:caret:52:13,edit:selectto:52:31,command:View.TypeInfo,edit:printinfo,edit:caret:43:14,command:View.TypeInfo,edit:printinfo,'
		         'edit:caret:47:1,command:View.TypeInfo,printstatus,edit:printinfo'},
		[r'^Info: type$', r'^  int$', r'^Info: none$', r'^Info: type$', r'^  CPainter\*$', r'^Info: type$', r'^  int$', r'^Info: type$', r'^  int\[PAINT_MAXIMUM\]$', r'^Info: type$', r'^  CPainter\*$',
		 r'^Info: type$', r'^  int$', r'^Info: type$', r'^  class CPainter$', r'^Status line: No type is known for what is at the caret\.$', r'^Info: none$'], [r'ERROR', r'^Link: \[']),
	('quick-type-forceinline', dict(MakeQuickInfoForceinlineCopy(), **{
		#Type Info of a __forceinline function is what it returns (CleanupPlan3 W11: the word was shown as its type's).
		'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '59:20', 'DEBUG': 'command:View.TypeInfo,edit:printinfo'}),
		[r'^Info: type$', r'^  int$'], [r'__forceinline']),
	('quick-documentation', {
		#Quick Documentation (Control+Q): what is written about the symbol at the caret, under its line: its
		#declaration, where it is declared, the comment over its definition without its slashes or its banner's rules
		#(over its declaration where its definition has none, after it on its line for a field and a local variable,
		#none for an empty banner or a // inside a string), and the pages that name it, each once at its first place.
		#A macro has its #define and the comment over it.  It goes when the caret moves; where there is no name the
		#status line says so.
		'SOLUTION': DOCUMENTATION, 'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '95:12',
		'DEBUG': 'edit:printinfo,command:View.QuickDocumentation,edit:printinfo,edit:caret:96:20,edit:printinfo,command:View.QuickDocumentation,edit:printinfo,'
		         'edit:caret:89:17,command:View.QuickDocumentation,edit:printinfo,edit:caret:11:3,command:View.QuickDocumentation,edit:printinfo,edit:caret:12:3,command:View.QuickDocumentation,edit:printinfo,'
		         'edit:caret:98:10,command:View.QuickDocumentation,edit:printinfo,edit:caret:98:28,command:View.QuickDocumentation,edit:printinfo,edit:caret:96:3,command:View.QuickDocumentation,edit:printinfo,'
		         'edit:caret:92:9,command:View.QuickDocumentation,edit:printinfo,edit:caret:93:1,command:View.QuickDocumentation,printstatus,edit:printinfo'},
		[r'^Documentation: none$', r'^Tip: none$',
		 r'^Documentation: \[SetValue\]$', r'^  bool SetValue\(int iValue\)$', r'^  CGauge, \[Gauge\.h:20\]$', r'^  $', r'^  The needle goes to iValue, or to the limit if that is less\.$', r'^  $',
		 r'^  False if it was past the limit\.$', r'^  A value under nothing is nothing\.$', r'^  The machine is not told\.$', r'^  $', r'^  Documentation:$', r'^    \[gauges\.md:3\]$',
		 r'^Documentation: none$',
		 r'^Documentation: \[GetValue\]$', r'^  int GetValue\(void\)$', r'^  CGauge, \[Gauge\.h:19\]$', r'^  $', r'^  Documentation:$', r'^    \[gauges\.md:3\]$',
		 r'^Documentation: \[CGauge\]$', r'^  class CGauge$', r'^  \[Gauge\.h:11\]$', r'^  $', r'^  A gauge shows one value of its machine as a needle on a dial\.$', r'^  Its machine reads it each tick\.$', r'^  $',
		 r'^  Documentation:$', r'^    \[dials\.md:5\]$', r'^    \[gauges\.md:3\]$',
		 r'^Documentation: \[miValue\]$', r'^  int miValue$', r'^  CGauge, \[Gauge\.h:14\]$', r'^  $', r'^  What the needle points at\.$',
		 r'^Documentation: \[miLimit\]$', r'^  int miLimit$', r'^  CGauge, \[Gauge\.h:15\]$', r'^Tip: none$',
		 r'^Documentation: \[ClampGauge\]$', r'^  int ClampGauge\(int iValue, int iLimit\)$', r'^  \[Gauge\.h:25\]$', r'^  $', r'^  iValue, kept from nothing to iLimit\.$',
		 r'^Documentation: \[GAUGE_MAXIMUM\]$', r'^  #define GAUGE_MAXIMUM 100$', r'^  \[Gauge\.h:6\]$', r'^  $', r'^  The most a gauge reads\.$',
		 r'^Documentation: \[iTotal\]$', r'^  int iTotal$', r'^  \[Gauge\.cpp:91\]$', r'^  $', r'^  Of every value read: "one // two" is a string\.$',
		 r'^Documentation: \[szName\]$', r'^  char\* szName = \(char\*\)"one // two"$', r'^  \[Gauge\.cpp:92\]$', r'^Tip: none$',
		 r'^Status line: Nothing is known about what is at the caret\.$', r'^Documentation: none$'], [r'ERROR', r'////', r'^  //']),
	('quick-documentation-block-comments', dict(MakeDocumentationCommentsCopy(), **{
		#Quick Documentation reads /* */ and /** */ comments as plain text, without their marks or the stars down their
		#side: one ending directly over a declaration, or a ///<, /**< or /* */ after a field on its line.  A comment
		#parted from the declaration by a blank line isn't its.
		'WAIT_INDEX': '1', 'OPEN': 'Gauge.h', 'CARET': '33:8',
		'DEBUG': 'command:View.QuickDocumentation,edit:printinfo,edit:caret:35:6,command:View.QuickDocumentation,edit:printinfo,'
				 'edit:caret:36:6,command:View.QuickDocumentation,edit:printinfo,edit:caret:37:6,command:View.QuickDocumentation,edit:printinfo,'
				 'edit:caret:46:6,command:View.QuickDocumentation,edit:printinfo,edit:caret:53:6,command:View.QuickDocumentation,edit:printinfo'}),
		[r'^Documentation: \[SDialFace\]$', r"^  A dial's face, drawn under its needle\.$", r'^  It is round\.$',
		 r'^Documentation: \[iRadius\]$', r'^  How wide the face is, from its middle\.$',
		 r'^Documentation: \[iTicks\]$', r'^  How many marks round its edge\.$',
		 r'^Documentation: \[iColour\]$', r'^  Its paint\.$',
		 r'^Documentation: \[PointNeedle\]$', r"^  The dial's needle, pointing at a value\.$", r'^  $', r'^  @param iValue What it points at\.$',
		 r'^Documentation: \[NoComment\]$'], [r'Unused', r'\*/', r'/\*', r'///', r'^  \*']),
	('quick-documentation-keep', {
		#Control+Q again while it shows keeps it: it follows the caret to each symbol it comes to and stays as it is
		#where there is none; once more and it goes with the caret again.  Escape closes it kept or not.
		'SOLUTION': DOCUMENTATION, 'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '95:12',
		'DEBUG': 'command:View.QuickDocumentation,command:View.QuickDocumentation,printstatus,edit:printinfo,edit:caret:96:20,edit:printinfo,edit:caret:93:1,edit:printinfo,'
		         'command:View.QuickDocumentation,printstatus,edit:printinfo,edit:caret:94:12,edit:printinfo,'
		         'command:View.QuickDocumentation,command:View.QuickDocumentation,edit:printinfo,edit:key:escape,edit:printinfo,command:View.QuickDocumentation,edit:printinfo,edit:key:escape,edit:printinfo,edit:print'},
		[r'^Status line: Quick Documentation follows the caret until Escape\.$', r'^Documentation: \[SetValue\], kept$', r'^Documentation: \[GetValue\], kept$', r'^  int GetValue\(void\)$',
		 r'^Documentation: \[GetValue\], kept$', r'^Status line: Quick Documentation goes when the caret moves\.$', r'^Documentation: \[GetValue\]$', r'^Documentation: none$',
		 r'^Documentation: \[Init\], kept$', r'^  The gauge reads nothing, and its needle stops at iLimit\.$', r'^Documentation: none$', r'^Documentation: \[Init\]$', r'^Documentation: none$',
		 r'Gauge\.cpp \(focus\) line 94: '], [r'ERROR']),
	('quick-documentation-scroll', {
		#More than it shows at once scrolls: Page Down and Page Up by a page, Control with Down and Up by a line, and
		#no further than its ends; the caret stays where it is, so it stays open.  One that fits leaves the keys to
		#the editor: Page Down moves the caret and it goes.
		'SOLUTION': DOCUMENTATION, 'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '97:12',
		'DEBUG': 'command:View.QuickDocumentation,edit:printinfo,edit:tap:Page Down,edit:printinfo,edit:press:Left Control,edit:tap:Cursor Down,edit:release:Left Control,edit:printinfo,'
		         'edit:tap:Page Down,edit:tap:Page Down,edit:printinfo,edit:press:Left Control,edit:tap:Cursor Up,edit:release:Left Control,edit:printinfo,edit:tap:Page Up,edit:tap:Page Up,edit:printinfo,edit:print,'
		         'edit:caret:95:12,command:View.QuickDocumentation,edit:printinfo,edit:tap:Page Up,edit:printinfo,edit:print'},
		[r'^Documentation: \[Reset\]$', r'^  void Reset\(void\)$', r'^  CGauge, \[Gauge\.h:21\]$', r'^  The needle goes back to nothing, a step at a time\.$', r'^  Step 20: the needle is moved a little nearer to nothing\.$',
		 r'^Documentation: \[Reset\], scrolled \d+$', r'^Documentation: \[Reset\], scrolled \d+$', r'^Documentation: \[Reset\], scrolled 9$', r'^Documentation: \[Reset\], scrolled 8$', r'^Documentation: \[Reset\]$',
		 r'Gauge\.cpp \(focus\) line 97: ', r'^Documentation: \[SetValue\]$', r'^Documentation: none$', r'Gauge\.cpp \(focus\) line \d+: '], [r'ERROR', r'Gauge\.cpp \(focus\) line 95: ']),
	('quick-documentation-press', {
		#A press on a page it lists opens the page at the reference, where Quick Documentation is of what the
		#reference names; a press on where the symbol is declared goes there.  It has closed either way.
		'SOLUTION': DOCUMENTATION, 'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '89:17',
		'DEBUG': 'command:View.QuickDocumentation,edit:docpress:2,edit:printinfo,edit:print,command:View.QuickDocumentation,edit:printinfo,'
		         'edit:open:Gauge.cpp,edit:caret:95:12,command:View.QuickDocumentation,edit:docpress:0,edit:printinfo,edit:print,edit:docpress:0'},
		[r'^Documentation: none$', r'gauges\.md \(focus\) line 3: ', r'^Documentation: \[CGauge\]$', r'^  class CGauge$', r'^    \[dials\.md:5\]$',
		 r'^Documentation: none$', r'Gauge\.h \(focus\) line 20: \[\tbool\tSetValue\(int iValue\);\]$', r'^Quick Documentation has no part 0 to press$'], [r'ERROR']),
	('quick-tip', {
		#The tool tip of a name: its declaration, where it is declared and the first three lines of its comment, with
		#three dots when there is more; without a comment, the first two.  Nothing for what is no name.  The pointer
		#itself: nothing until it has rested on the name, then its tip, which goes when the pointer is on another
		#name and comes for that one after the wait; a key that moves the caret takes it away for that name, and
		#Control held shows the link instead.
		'SOLUTION': DOCUMENTATION, 'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '94:1',
		'DEBUG': 'edit:tiphover:95:12,edit:printinfo,edit:tiphover:96:20,edit:printinfo,edit:tiphover:89:17,edit:printinfo,edit:tiphover:93:1,edit:printinfo,edit:tiphover:off,edit:printinfo,'
		         'edit:printcrumbs,edit:pointer:95:12,edit:printinfo,waitdelay:tip,edit:printinfo,edit:pointer:96:20,edit:printinfo,waitdelay:tip,edit:printinfo,edit:tap:Cursor Down,edit:printinfo,waitdelay:tip,edit:printinfo,'
		         'edit:pointer:98:10,waitdelay:tip,edit:printinfo,edit:press:Left Control,edit:printinfo,edit:release:Left Control,edit:printinfo'},
		[r'^Tip: \[SetValue\] bool SetValue\(int iValue\) \| CGauge, Gauge\.h:20 \|  \| The needle goes to iValue, or to the limit if that is less\. \|  \| False if it was past the limit\. \| \.\.\.$',
		 r'^Tip: \[GetValue\] int GetValue\(void\) \| CGauge, Gauge\.h:19$',
		 r'^Tip: \[CGauge\] class CGauge \| Gauge\.h:11 \|  \| A gauge shows one value of its machine as a needle on a dial\. \| Its machine reads it each tick\.$',
		 r'^Tip: none$', r'^Tip: none$',
		 r'^Tip: none$', r'^Tip: \[SetValue\] bool SetValue\(int iValue\) \| CGauge, Gauge\.h:20 \| ', r'^Tip: none$', r'^Tip: \[GetValue\] int GetValue\(void\) \| CGauge, Gauge\.h:19$',
		 r'^Tip: none$', r'^Tip: none$', r'^Tip: \[ClampGauge\] int ClampGauge\(int iValue, int iLimit\) \| Gauge\.h:25 \|  \| iValue, kept from nothing to iLimit\.$',
		 r'^Link: \[ClampGauge\] int ClampGauge\(int iValue, int iLimit\) \| Gauge\.h:25$', r'^Tip: none$', r'^Link: none$'], [r'ERROR', r'^Documentation: \[']),
	('quick-tip-off', {
		#Settings' Editor page: the tick for a name's tool tip, unticked and kept by OK, is written with the settings
		#and no tip is shown however long the pointer rests; Quick Documentation is as it was.
		'SOLUTION': DOCUMENTATION, 'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '95:12',
		'SETTINGS': MakeSettingsFile(), 'EDITOR_EDITS': 'tooltips:false', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:printcrumbs,edit:pointer:95:12,waitdelay:tip,edit:printinfo,clickmenu:File/Settings...,answered:1,printsettings,edit:pointer:96:20,waitdelay:tip,edit:printinfo,command:View.QuickDocumentation,edit:printinfo'},
		[r'^Tip: \[SetValue\] ', r'^Dialog \[Settings\] answered OK$', r'<Editor Breadcrumbs="true" StickyLines="true" NameToolTips="false"/>', r'^Tip: none$', r'^Documentation: \[SetValue\]$', r'^Tip: none$'], [r'ERROR', r'^Tip: \[GetValue\]']),
	('quick-tip-off-read', {
		#The settings as they were written: no tool tips for names.
		'SOLUTION': DOCUMENTATION, 'WAIT_INDEX': '1', 'OPEN': 'Gauge.cpp', 'CARET': '94:1',
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Editor Breadcrumbs="true" StickyLines="true" NameToolTips="false"/>\n</Settings>\n'),
		'DEBUG': 'edit:printcrumbs,edit:pointer:95:12,waitdelay:tip,edit:printinfo'},
		[r'^Tip: none$'], [r'ERROR', r'^Tip: \[']),
	('completion-member', {
		#After "." and "->" the list opens by itself with the fields and functions of what is before them, its base
		#classes' after its own, and only what can be used there (CVehicle's private and protected members aren't):
		#a parameter's class; what a call returns, a typedef of a pointer too; a class by value; a template that
		#holds one, by "->" what it holds and by "." its own; a cast in brackets; an indexed pointer.  Nothing
		#where what is before them is no class: "this" outside a class, an int, a void.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->,edit:printline:77,edit:printcompletion,'
		         'edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->GetWheel(1)->,edit:printline:77,edit:printcompletion,edit:key:escape,'
		         'edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->GetSpare()->,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\tcTruck.,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,'
		         'edit:key:type:\tcHeld->,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tcHeld.,'
		         'edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\t((CTruck*)pcVehicle)->,edit:printline:77,'
		         'edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcWheel[0].,edit:printline:77,edit:printcompletion,'
		         'edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tthis->,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\tpcVehicle->GetSpeed().,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\tpcVehicle->SetSpeed(1).,edit:printline:77,edit:printcompletion,edit:key:escape'},
		[r'^Completion: member \[\] 8 rows$', r'^  > meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Completion: member \[\] 3 rows$', r'^  > miPressure \| int$', r'^    Inflate\(int iPressure\) \| void$', r'^    GetPressure\(\) \| int$', r'^Line 77: \[\	pcVehicle->GetSpare\(\)->\]$', r'^Completion: member \[\] 3 rows$', r'^  > miPressure \| int$', r'^    Inflate\(int iPressure\) \| void$', r'^    GetPressure\(\) \| int$', r'^Completion: member \[\] 11 rows$', r'^  > miLoad \| int$', r'^    Load\(int iWeight\) \| void$', r'^    GetLoad\(\) \| int$', r'^    meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Line 77: \[\	cHeld->\]$', r'^Completion: member \[\] 8 rows$', r'^  > meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Completion: member \[\] 2 rows$', r'^  > mpHeld \| M\*$', r'^    Get\(\) \| M\*$', r'^Completion: member \[\] 11 rows$', r'^  > miLoad \| int$', r'^    Load\(int iWeight\) \| void$', r'^    GetLoad\(\) \| int$', r'^    meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Line 77: \[\	pcWheel\[0\]\.\]$', r'^Completion: member \[\] 3 rows$', r'^  > miPressure \| int$', r'^    Inflate\(int iPressure\) \| void$', r'^    GetPressure\(\) \| int$', r'^Line 77: \[\	this->\]$', r'^Completion: none$', r'^Completion: none$', r'^Completion: none$'], [r'ERROR', r'miSerial', r'macWheels', r'Service', r'Scrap', r'operator']),
	('completion-digit-separator', {
		#After "->" on a call whose argument has a digit separator (1'000): the ' isn't a character's, so the call's
		#brackets are found and the list opens with what it returns (CleanupPlan3 W3: it found no brackets, and nothing
		#opened).
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': "edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->GetWheel(1'000)->,edit:printline:77,edit:printcompletion,edit:key:escape"},
		[r"GetWheel\(1'000\)->", r'^Completion: member \[\] \d+ rows$'],
		[r'^Completion: none']),
	('completion-scope', {
		#After "::" the list opens by itself with what the namespace or class before it declares, and with nothing
		#before it what is outside any scope; a call through a namespace is typed as any other.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tGarage::,edit:printline:77,edit:printcompletion,edit:key:escape,'
		         'edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tGarage::Find(1)->,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\tCVehicle::,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,'
		         'edit:key:type:\t::,edit:printline:77,edit:printcompletion,edit:key:escape'},
		[r'^Completion: scope \[\] 3 rows$', r'^  > Park\(CVehicle\* pcVehicle\) \| int$', r'^    Find\(int iSerial\) \| CVehicle\*$', r'^    giSpaces \| int$', r'^Completion: member \[\] 8 rows$', r'^  > meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Completion: scope \[\] 8 rows$', r'^  > meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Completion: scope \[\] 8 rows$', r'^  > CTruck$', r'^    CVehicle$', r'^    CWheel$', r'^    EVehicleKind$', r'^    WheelPointer$', r'^    CHolder$', r'^    Garage$', r'^    Drive\(CVehicle\* pcVehicle, CTruck cTruck, CHolder<CVehicle> cHeld\) \| int$'], [r'ERROR', r'miSerial']),
	('completion-header', {
		#Member completion in a header an indexed unit includes: the checked parse is of the unit with the header's
		#text as it is in the editor, given to that parse alone (CleanupPlan3 H1: it used to be set for everyone, from
		#the edits thread, which waited for itself and hung the IDE).  Reindex All after it waits for the edits thread.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.h', 'CARET': '47:1',
		'DEBUG': 'edit:caret:47:1,edit:selectto:47:200,edit:key:type:\tCWheel*\tGetWheel(int iIndex) { return macWheels[0].,edit:printline:47,'
		         'edit:printcompletion,edit:key:escape,edit:reindexall,edit:printline:47'},
		[r'^Line 47: \[\tCWheel\*\tGetWheel\(int iIndex\) \{ return macWheels\[0\]\.\]$', r'^Completion: member \[\] 3 rows$', r'^  > miPressure \| int$', r'^    Inflate\(int iPressure\) \| void$',
		 r'^    GetPressure\(\) \| int$'], [r'ERROR']),
	('completion-access', {
		#In a member function of CTruck, which CVehicle is a base of: its own members and CVehicle's public and
		#protected ones, by name and through "this", and never CVehicle's private ones.  Names that start with what
		#is typed come before those that only have it in them, the nearest in scope first, the language's words
		#after what is declared.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:56:1,edit:selectto:56:200,edit:key:type:\tmi,command:Edit.CompleteCode,edit:printline:56,'
		         'edit:printcompletion,edit:key:escape,edit:caret:56:1,edit:selectto:56:200,edit:key:type:\tthis->,edit:printline:56,edit:printcompletion,'
		         'edit:key:escape,edit:caret:56:1,edit:selectto:56:200,edit:key:type:\tS,command:Edit.CompleteCode,edit:printline:56,edit:printcompletion,'
		         'edit:key:escape'},
		[r'^Completion: name \[mi\] 2 rows$', r'^  > miLoad \| int$', r'^    miSpeed \| int$', r'^Completion: member \[\] 14 rows$', r'^  > miLoad \| int$', r'^    Load\(int iWeight\) \| void$', r'^    GetLoad\(\) \| int$', r'^    macWheels \| CWheel\[VEHICLE_WHEELS\]$', r'^    miSpeed \| int$', r'^    meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^    Service\(\) \| void$', r'^Completion: name \[S\] 18 rows$', r'^  > SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    Service\(\) \| void$', r'^    short$', r'^    switch$', r'^    miSpeed \| int$', r'^    GetSpeed\(\) \| int$', r'^    GetSpare\(\) \| WheelPointer$'], [r'ERROR', r'miSerial', r'Scrap']),
	('completion-name', {
		#Complete Code (Control+Space) on a name: what is in scope that it matches, the function's parameters and
		#locals first, then what is outside (an enum's enumerators by themselves), then the language's words.  With
		#one match it is written at once; a function is written with its brackets, the caret between them, and its
		#parameters shown.  Where nothing matches the status line says so.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\ti,command:Edit.CompleteCode,edit:printline:77,'
		         'edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpc,command:Edit.CompleteCode,edit:printline:77,'
		         'edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tVK,command:Edit.CompleteCode,edit:printline:77,'
		         'edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tiDi,command:Edit.CompleteCode,edit:printline:77,'
		         'edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tGarage::Pa,command:Edit.CompleteCode,edit:printline:77,'
		         'edit:printcompletion,edit:printinfo,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tzq,command:Edit.CompleteCode,'
		         'edit:printline:77,edit:printcompletion,printstatus,edit:key:escape'},
		[r'^Completion: name \[i\] 11 rows$', r'^  > iDistance \| int$', r'^    if$', r'^    inline$', r'^    int$', r'^Completion: name \[pc\] 2 rows$', r'^  > pcVehicle \| CVehicle\*$', r'^    pcWheel \| CWheel\*$', r'^Completion: name \[VK\] 3 rows$', r'^  > VK_Car \| EVehicleKind$', r'^    VK_Truck \| EVehicleKind$', r'^    EVehicleKind$', r'^Line 77: \[\	iDistance\]$', r'^Completion: none$', r'^Line 77: \[\	Garage::Park\(\)\]$', r'^Completion: none$', r'^Info: parameters$', r'^  \[CVehicle\* pcVehicle\]$', r'^Line 77: \[\	zq\]$', r'^Completion: none$', r'^Status line: Nothing is known to complete what is at the caret\.$'], [r'ERROR']),
	('completion-keyword-words', {
		#The language's words offered are the tokeniser's: thread_local and wchar_t, which it lacked (CleanupPlan3 W4);
		#with one match it is written at once.  wchar matches its other spelling, __wchar_t, too.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tthread_l,command:Edit.CompleteCode,edit:printline:77,'
		         'edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\twchar,command:Edit.CompleteCode,edit:printcompletion,edit:key:escape'},
		[r'^Line 77: \[\tthread_local\]$', r'^  (> |  )wchar_t$'], []),
	('completion-keys', {
		#The editor keeps the keys.  What is typed after the list opens filters it; Up and Down move through it,
		#round its ends, and Page Down goes to its end; the caret moving back inside the name filters by less, and
		#out of the name closes it, as typing what nothing matches does, and Escape, which leaves what was typed.
		#Nothing opens in a comment or a string.  Enter writes the selected entry in place of what was typed of it
		#(a function with its brackets and its parameters shown); Tab in place of the whole name the caret is in,
		#whose bracket is kept.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->Ge,edit:printcompletion,edit:tap:Cursor Up,'
		         'edit:printcompletion,edit:tap:Cursor Down,edit:tap:Cursor Down,edit:printcompletion,edit:tap:Page Down,edit:printcompletion,edit:tap:Cursor Left,'
		         'edit:printcompletion,edit:tap:Cursor Left,edit:tap:Cursor Left,edit:tap:Cursor Left,edit:printcompletion,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\tpcVehicle->Gezz,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,'
		         'edit:key:type:\tpcVehicle->Get,edit:printcompletion,edit:key:escape,edit:printcompletion,edit:printline:77,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\t//pcVehicle->,edit:printcompletion,command:Edit.CompleteCode,printstatus,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\tszName = "pcVehicle->,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,'
		         'edit:key:type:\tpcVehicle->GetW,edit:tap:Enter,edit:printline:77,edit:printinfo,edit:printcompletion,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\t,edit:caret:76:26,command:Edit.CompleteCode,edit:printcompletion,edit:tap:Cursor Down,edit:tap:Cursor Down,'
		         'edit:tap:Tab,edit:printline:76,edit:printcompletion,edit:caret:76:26,command:Edit.CompleteCode,edit:tap:Enter,edit:printline:76,edit:print'},
		[r'^Completion: member \[Ge\] 3 rows$', r'^  > GetSpeed\(\) \| int$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^Completion: member \[Ge\] 3 rows$', r'^    GetSpeed\(\) \| int$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^  > GetSpare\(\) \| WheelPointer$', r'^Completion: member \[Ge\] 3 rows$', r'^    GetSpeed\(\) \| int$', r'^  > GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^Completion: member \[Ge\] 3 rows$', r'^    GetSpeed\(\) \| int$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^  > GetSpare\(\) \| WheelPointer$', r'^Completion: member \[G\] 3 rows$', r'^Completion: none$', r'^Completion: none$', r'^Completion: member \[Get\] 3 rows$', r'^Completion: none$', r'^Line 77: \[\	pcVehicle->Get\]$', r'^Completion: none$', r'^Status line: Nothing is known to complete what is at the caret\.$', r'^Completion: none$', r'^Line 77: \[\	pcVehicle->GetWheel\(\)\]$', r'^Info: parameters$', r'^  \[int iIndex\]$', r'^Completion: none$', r'^Completion: member \[Get\] 3 rows$', r'^Line 76: \[\	pcWheel = pcVehicle->GetSpare\(0\);\]$', r'^Completion: none$', r'^Line 76: \[\	pcWheel = pcVehicle->GetSpeed\(\)Spare\(0\);\]$'], [r'ERROR']),
	('completion-include', {
		#In an #include's name: the folders and headers of the directories it is looked for in.  A folder is written
		#with its slash and the list opens again for what it has; a header ends the name with its quote.  After the
		#name is closed there is nothing to complete.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:2:1,edit:selectto:2:200,edit:key:type:#include "Pa,command:Edit.CompleteCode,edit:printcompletion,'
		         'edit:tap:Enter,edit:printline:2,edit:printcompletion,edit:tap:Enter,edit:printline:2,edit:printcompletion,edit:key:escape,edit:caret:2:1,'
		         'edit:selectto:2:200,edit:key:type:#include "Vehic,command:Edit.CompleteCode,edit:printline:2,edit:printcompletion,edit:key:escape,edit:caret:2:1,'
		         'edit:selectto:2:200,edit:key:type:#include "Parts/Wheel.h",command:Edit.CompleteCode,printstatus,edit:print'},
		[r'^  > Parts \| folder$', r'^Line 2: \[\#include "Parts/\]$', r'^Completion: include \[\] 1 rows$', r'^  > Wheel\.h$', r'^Line 2: \[\#include "Parts/Wheel\.h"\]$', r'^Completion: none$', r'^Line 2: \[\#include "Vehicle\.h"\]$', r'^Completion: none$', r'^Status line: Nothing is known to complete what is at the caret\.$'], [r'ERROR']),
	('completion-parse', {
		#What the light typer can't say, the compiler's type checker does, on the edits thread (slowed here so that
		#the wait is seen): what a template's function returns, and a pointer with a star before it.  The list
		#opens with nothing and says it is working, then has what the parse found; it closes where the parse finds
		#no class either.  Where the light typer did say, the list is there at once and the parse adds nothing to
		#it.  What is typed while it works filters what comes.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1', 'EDITS_DELAY': '600', 
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tcHeld.Get()->,edit:printline:77,edit:printcompletion,completed,'
		         'edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\t(*pcVehicle).,edit:printline:77,edit:printcompletion,'
		         'completed,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->GetSpeed().,edit:printline:77,'
		         'edit:printcompletion,completed,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->,edit:printline:77,'
		         'edit:printcompletion,completed,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tcHeld.Get()->,'
		         'edit:key:type:Ge,edit:printcompletion,completed,edit:printcompletion,edit:key:escape'},
		[r'^Line 77: \[\	cHeld\.Get\(\)->\]$', r'^Completion: member \[\] 0 rows, working$', r'^Completion: member \[\] 8 rows$', r'^  > meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Line 77: \[\	\(\*pcVehicle\)\.\]$', r'^Completion: member \[\] 0 rows, working$', r'^Completion: member \[\] 8 rows$', r'^  > meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Line 77: \[\	pcVehicle->GetSpeed\(\)\.\]$', r'^Completion: member \[\] 0 rows, working$', r'^Completion: none$', r'^Line 77: \[\	pcVehicle->\]$', r'^Completion: member \[\] 8 rows, working$', r'^  > meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Completion: member \[\] 8 rows$', r'^  > meKind \| EVehicleKind$', r'^    Init\(EVehicleKind eKind\) \| void$', r'^    GetSpeed\(\) \| int$', r'^    SetSpeed\(int iSpeed\) \| void$', r'^    SetSpeed\(int iSpeed, int iGear\) \| void$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^    Count\(\) \| int$', r'^Completion: member \[Ge\] 0 rows, working$', r'^Completion: member \[Ge\] 3 rows$', r'^  > GetSpeed\(\) \| int$', r'^    GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$'], [r'ERROR', r'miSerial']),
	('completion-by-type', {
		#Complete Code by Type (Control+Shift+Space): only what has the type wanted where the caret is.  The right of
		#an "=" wants what the left is (a variable being declared, its type); an argument, its parameter's type, of
		#every function of the name; "return", what the function returns; "==", what the left is, and an enum's
		#enumerators are of it.  After "->" it is the members that are filtered, a typedef of the pointer wanted
		#fitting it.  Where nothing says what is wanted, or nothing has it, the status line says so; with one entry
		#for what is typed it is written at once.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1', 
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcWheel = ,command:Edit.CompleteCodeByType,edit:printline:77,'
		         'edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->SetSpeed(,command:Edit.CompleteCodeByType,'
		         'edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\treturn ,command:Edit.CompleteCodeByType,'
		         'edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->Init(,'
		         'command:Edit.CompleteCodeByType,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,'
		         'edit:key:type:\tCVehicle* pcOther = ,command:Edit.CompleteCodeByType,edit:printline:77,edit:printcompletion,edit:key:escape,edit:caret:77:1,'
		         'edit:selectto:77:200,edit:key:type:\tiDistance = pcVehicle->,command:Edit.CompleteCodeByType,edit:printline:77,edit:printcompletion,edit:key:escape,'
		         'edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tif (pcVehicle->meKind == ,command:Edit.CompleteCodeByType,edit:printline:77,edit:printcompletion,'
		         'edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcWheel = pcVehicle->,command:Edit.CompleteCodeByType,edit:printline:77,'
		         'edit:printcompletion,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tx + ,command:Edit.CompleteCodeByType,printstatus,'
		         'edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcWheel = pc,command:Edit.CompleteCodeByType,edit:printline:77,edit:key:escape,'
		         'edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tCTruck* pcBig = ,command:Edit.CompleteCodeByType,printstatus,edit:print'},
		[r'^Completion: name of CWheel\* \[\] 1 rows$', r'^  > pcWheel \| CWheel\*$', r'^Line 77: \[\	pcVehicle->SetSpeed\(\]$', r'^Completion: name of int \[\] 2 rows$', r'^  > iDistance \| int$', r'^    Drive\(CVehicle\* pcVehicle, CTruck cTruck, CHolder<CVehicle> cHeld\) \| int$', r'^Line 77: \[\	return \]$', r'^Completion: name of int \[\] 2 rows$', r'^  > iDistance \| int$', r'^    Drive\(CVehicle\* pcVehicle, CTruck cTruck, CHolder<CVehicle> cHeld\) \| int$', r'^Completion: name of EVehicleKind \[\] 2 rows$', r'^  > VK_Car \| EVehicleKind$', r'^    VK_Truck \| EVehicleKind$', r'^Completion: name of CVehicle\* \[\] 1 rows$', r'^  > pcVehicle \| CVehicle\*$', r'^Line 77: \[\	iDistance = pcVehicle->\]$', r'^Completion: member of int \[\] 2 rows$', r'^  > GetSpeed\(\) \| int$', r'^    Count\(\) \| int$', r'^Completion: name of EVehicleKind \[\] 2 rows$', r'^  > VK_Car \| EVehicleKind$', r'^    VK_Truck \| EVehicleKind$', r'^Line 77: \[\	pcWheel = pcVehicle->\]$', r'^Completion: member of CWheel\* \[\] 2 rows$', r'^  > GetWheel\(int iIndex\) \| CWheel\*$', r'^    GetSpare\(\) \| WheelPointer$', r'^Status line: No type is known to be wanted at the caret\.$', r'^Line 77: \[\	pcWheel = pcWheel\]$', r'^Status line: Nothing known here has the type wanted at the caret\.$'], [r'ERROR']),
	('completion-documentation', {
		#Quick Documentation (Control+Q) while the list is open is of the entry selected, follows the selection, and
		#goes with the list, which stays open under it.  An entry that is a word of the language has none.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1', 
		'DEBUG': 'edit:printcrumbs,edit:key:escape,edit:caret:77:1,edit:selectto:77:200,edit:key:type:\tpcVehicle->,command:View.QuickDocumentation,edit:printinfo,'
		         'edit:tap:Cursor Down,edit:tap:Cursor Down,edit:tap:Cursor Down,edit:printinfo,edit:printcompletion,edit:key:escape,edit:printinfo,edit:key:escape,'
		         'edit:caret:77:1,edit:selectto:77:200,edit:key:type:\ti,command:Edit.CompleteCode,edit:tap:Cursor Down,command:View.QuickDocumentation,printstatus,'
		         'edit:printinfo,edit:key:escape'},
		[r'^Documentation: \[meKind\]$', r'^  EVehicleKind meKind$', r'^  CVehicle, \[Vehicle\.h:41\]$', r'^Documentation: \[SetSpeed\]$', r'^  void SetSpeed\(int iSpeed\)$', r'^  CVehicle, \[Vehicle\.h:45\]$', r'^Completion: member \[\] 8 rows$', r'^Documentation: none$', r'^Status line: Nothing is known about the entry selected\.$', r'^Documentation: none$'], [r'ERROR']),
	('editor-indent', {
		#Enter starts the new line with the indent of the line it leaves; after a "{" with a tab more; a "}" typed on
		#a line of its own goes under its "{"'s line; Enter between a "{" and its "}" puts the "}" on its own line
		#with the caret on the line between.  Tab types a tab.  Shift+Enter starts a line after the caret's with its
		#indent, and an undo takes each back.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:printcrumbs,edit:caret:76:35,edit:tap:Enter,edit:key:type:if (iDistance),edit:tap:Enter,edit:key:type:{,edit:tap:Enter,edit:key:type:iDistance++;,'
		         'edit:tap:Enter,edit:key:type:},edit:printline:77,edit:printline:78,edit:printline:79,edit:printline:80,edit:tap:Enter,edit:key:type:while (1) {},'
		         'edit:tap:Cursor Left,edit:tap:Enter,edit:key:type:x,edit:printline:81,edit:printline:82,edit:printline:83,edit:tap:Tab,edit:key:type:y,'
		         'edit:printline:82,edit:press:Left Shift,edit:tap:Enter,edit:release:Left Shift,edit:key:type:z,edit:printline:83,command:Edit.Undo,command:Edit.Undo,'
		         'edit:printline:82,edit:printline:83'},
		[r'^Line 77: \[\tif \(iDistance\)\]$', r'^Line 78: \[\t\{\]$', r'^Line 79: \[\t\tiDistance\+\+;\]$', r'^Line 80: \[\t\}\]$', r'^Line 81: \[\twhile \(1\) \{\]$', r'^Line 82: \[\t\tx\]$', r'^Line 83: \[\t\}\]$', r'^Line 82: \[\t\tx\ty\]$', r'^Line 83: \[\t\tz\]$', r'^Line 82: \[\t\tx\ty\]$', r'^Line 83: \[\t\}\]$'], [r'ERROR']),
	('editor-line-commands', {
		#Comment Selection (Control+K then C, control held or not for the second key) comments out the caret's line
		#with the mark at its indent, and the caret stays on the line; again adds another mark, and Uncomment
		#Selection (Control+K then U) takes one off at a time.  On selected lines the marks go in one column.  Tab
		#indents the selected lines by a tab and Shift+Tab takes it off.  Control+Shift+Down moves the caret's line
		#down and the caret with it, and Move Line Up back.  Comment with Block Comment wraps the selection and
		#unwraps it, each one undo.
		'SOLUTION': COMPLETION, 'WAIT_INDEX': '1', 'OPEN': 'Vehicle.cpp', 'CARET': '77:1',
		'DEBUG': 'edit:printcrumbs,edit:caret:75:5,edit:press:Left Control,edit:tap:K,edit:tap:C,edit:release:Left Control,edit:printline:75,edit:printline:76,'
		         'edit:print,command:Editor.CommentLines,edit:printline:75,edit:press:Left Control,edit:tap:K,edit:release:Left Control,edit:tap:U,edit:printline:75,'
		         'command:Editor.UncommentLines,edit:printline:75,edit:caret:75:1,edit:selectto:77:1,edit:press:Left Control,edit:tap:K,edit:tap:C,'
		         'edit:release:Left Control,edit:printline:75,edit:printline:76,edit:press:Left Control,edit:tap:K,edit:release:Left Control,edit:tap:U,'
		         'edit:printline:75,edit:printline:76,edit:tap:Tab,edit:printline:75,edit:printline:76,edit:press:Left Shift,edit:tap:Tab,edit:release:Left Shift,'
		         'edit:printline:75,edit:printline:76,edit:caret:75:5,edit:press:Left Control,edit:press:Left Shift,edit:tap:Cursor Down,edit:release:Left Shift,'
		         'edit:release:Left Control,edit:printline:75,edit:printline:76,command:Editor.MoveLinesUp,edit:printline:75,edit:printline:76,edit:caret:75:2,'
		         'edit:selectto:75:11,command:Editor.CommentBlock,edit:printline:75,command:Editor.CommentBlock,edit:printline:75,command:Edit.Undo,edit:printline:75'},
		[r'^Line 75: \[\t//iDistance = 0;\]$', r'^Line 76: \[\tpcWheel = pcVehicle->GetWheel\(0\);\]$', r'Vehicle\.cpp \* \(focus\) line 75: ', r'^Line 75: \[\t////iDistance = 0;\]$', r'^Line 75: \[\t//iDistance = 0;\]$', r'^Line 75: \[\tiDistance = 0;\]$', r'^Line 75: \[\t//iDistance = 0;\]$', r'^Line 76: \[\t//pcWheel = pcVehicle->GetWheel\(0\);\]$', r'^Line 75: \[\tiDistance = 0;\]$', r'^Line 76: \[\tpcWheel = pcVehicle->GetWheel\(0\);\]$', r'^Line 75: \[\t\tiDistance = 0;\]$', r'^Line 76: \[\t\tpcWheel = pcVehicle->GetWheel\(0\);\]$', r'^Line 75: \[\tiDistance = 0;\]$', r'^Line 76: \[\tpcWheel = pcVehicle->GetWheel\(0\);\]$', r'^Line 75: \[\tpcWheel = pcVehicle->GetWheel\(0\);\]$', r'^Line 76: \[\tiDistance = 0;\]$', r'^Line 75: \[\tiDistance = 0;\]$', r'^Line 76: \[\tpcWheel = pcVehicle->GetWheel\(0\);\]$', r'^Line 75: \[\t/\*iDistance\*/ = 0;\]$', r'^Line 75: \[\tiDistance = 0;\]$', r'^Line 75: \[\t/\*iDistance\*/ = 0;\]$'], [r'ERROR']),
	('editor-comment-page', {
		#A documentation page has no line comment, and its block comment is HTML's; Enter keeps its indent and a brace
		#means nothing in it.
		'SOLUTION': DOCUMENTATION, 'WAIT_INDEX': '1', 'OPEN': 'Docs/gauges.md', 'CARET': '3:3',
		'DEBUG': 'command:Editor.CommentLines,command:Editor.UncommentLines,edit:printline:3,edit:caret:3:3,edit:selectto:3:13,command:Editor.CommentBlock,edit:printline:3,edit:caret:5:35,edit:key:type: {,edit:tap:Enter,edit:key:type:x,edit:printline:6'},
		[r'^Line 3: \[A \[`CGauge`\] is set with ', r'^Line 3: \[A <!--\[`CGauge`\]--> is set with ', r'^Line 6: \[x\]$'], [r'ERROR']),
	('quick-definition', {
		#Quick Definition (Control+Shift+I): the definition of the symbol at the caret in a chooser that previews its
		#code; Enter goes to it.  With no symbol there the status line says so.
		'SOLUTION': QUICK_INFO, 'WAIT_INDEX': '1', 'OPEN': 'Paint.cpp', 'CARET': '51:15',
		'DEBUG': 'command:View.QuickDefinition,edit:printchooser,edit:key:escape,edit:print,command:View.QuickDefinition,edit:key:enter,edit:print,edit:caret:47:1,command:View.QuickDefinition,printstatus'},
		[r'^Chooser: Definition of CPainter::Rect$', r'^  >CPainter::Rect \| Paint\.cpp:19$', r'^Chooser preview: Paint\.cpp$', r'Paint\.cpp \(focus\) line 51: ',
		 r'Paint\.cpp \(focus\) line 19: \[void CPainter::Rect\(int iX, int iY, int iWidth, int iHeight, EPaintMode eMode\)\]',
		 r'^Status line: There is no symbol at the caret to show the definition of\.$'], [r'ERROR']),
	('quick-definition-several', {
		#Quick Definition of a virtual function lists its definition and what implements it.
		'SOLUTION': NAVIGATION, 'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '12:12',
		'DEBUG': 'command:View.QuickDefinition,edit:printchooser,edit:key:escape'},
		[r'^Chooser: Definition of CShape::Draw  4$', r'^  >CShape::Draw \| Shape\.cpp:\d+$', r'CCircle::Draw \| Shapes\.cpp:4$', r'CSquare::Draw \| Shapes\.cpp:16$', r'CRoundedSquare::Draw \| Shapes\.cpp:27$'], [r'ERROR']),
]

if os.name == 'nt':
	#Linux's own: the site's Makefile project built as Debug|GCC-x64, a build that on Windows doesn't start
	#(ConfigurationsPlan.txt C3-4).
	CHECKS = [sCheck for sCheck in CHECKS if sCheck[0] not in ('docs-build', 'docs-build-problems')]
