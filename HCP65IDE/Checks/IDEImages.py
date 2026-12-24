#!/usr/bin/env python3
#The pictures of the IDE in its pages (Docs/ide/...): each is drawn by a scripted run of the IDE, as a check is
#run (IDEChecks.py), and saved as its window looks when the script ends (HCP65_IDE_SNAPSHOT).
#
#  IDEImages.py [--all] [-jobs N] [picture...]
#
#Without --all only the pictures that are missing are drawn; those there are kept.  --all draws every one again (after
#a change to how the IDE looks).  Pictures named (as IMAGES names them, 'ide/images/find-usages.png') are the only
#ones drawn, missing or not.  The website's build (HCP65/web.py) runs it before its checks; web.py --ide-images
#passes --all.  A picture that couldn't be drawn is printed as "<picture>:1:1: error: ..." (which the IDE's Build pane
#opens) and fails it.
#
#The IDE is HCP65IDERef (IDEChecks.REFERENCE_EXECUTABLE, or $HCP65_IDE_REF), drawn on the reference screen in memory:
#no display is needed, and the pictures are the same on every machine.  Its window is 1920 by 1080 (WINDOW_SIZE; the
#checks' is 1280 by 800), and a picture is cropped to the part of it that shows the feature (IDEDocsPlan.txt part 2).
#Each run has a HOME of its own (no user's settings, keymap or recent solutions are read or written) and its own recent
#solutions.
import argparse, os, shutil, subprocess, sys, tempfile, threading
from concurrent.futures import ThreadPoolExecutor
from IDEChecks import RUN_LIMIT, RunLimited

HERE = os.path.dirname(os.path.abspath(__file__))
IDE_DIR = os.path.join(HERE, '..', 'HCP65IDE')
DOCS = os.path.join(IDE_DIR, 'Docs')
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
if os.name == 'nt':
	REFERENCE_EXECUTABLE = os.path.join(HERE, '..', 'x64', 'Reference', 'HCP65IDERef.exe')
else:
	REFERENCE_EXECUTABLE = os.path.join(ROOT, 'build', 'HCP65IDERelease', 'HCP65IDERef')
#The window's size for every picture (HCP65_IDE_WINDOW_SIZE).
WINDOW_SIZE = '1920x1080'
#Where a picture that changes its solution (a build's output, an edit git sees) works on a copy of it ('copy'):
#Checks/Copies/<folder>, as deep as Input/<folder>, so the projects' relative paths to HCP65 and CommonLibraries hold.  The
#name is fixed, as the IDE shows it in paths, so those pictures are drawn one at a time (COPY_LOCK).
COPIES = os.path.join(HERE, 'Copies')
COPY_LOCK = threading.Lock()
#The emulator a debugging picture runs (IDEChecks.REFERENCE_EMULATOR), and the boot card TestHCP65Lib makes, which a
#'card' picture's copy is given as Output/<card> (IDEChecks.DEBUGGING_CARD).
if os.name == 'nt':
	REFERENCE_EMULATOR = os.path.join(ROOT, 'HCP65', 'HCP65-Emulator', 'x64', 'Reference', 'HCP65EmulatorRef.exe')
else:
	REFERENCE_EMULATOR = os.path.join(ROOT, 'build', 'HCP65EmulatorRelease', 'HCP65EmulatorRef')
BOOT_CARD = os.path.join(ROOT, 'HCP65', 'HCP65-Emulator', 'TestHCP65Lib', 'TestHCP65Lib', 'Output', 'BootCard.img')

#Each picture: its file, relative to Docs (where the pages are), the solution, project or workspace the IDE opens
#(relative to this folder), and its HCP65_IDE_* variables without the prefix, as a check's (IDEChecksAreas): the file
#opened, the caret, the commands run.  SNAPSHOT_TICKS (30 unless given: a popup takes a few to be drawn) is how many
#ticks the window is drawn for after the script ends.
#
#'part' is what of the window the picture shows (HCP65_IDE_SNAPSHOT_PART, CIDEScript::FindSnapshotPart): a tool
#window by its pane's ID (FindUsages, Build), editor, lines:<first>-<last> of it, popup, menubar or toolbar, or
#several joined by + (lines:13-17+popup), each cut to @<height> or @<width>x<height> from its top left if it is
#larger than what it shows (SolutionExplorer@340x240); a margin is kept round it.  Without one the picture is the
#whole window.  With 'dialog' the picture is of the first dialog the script opens, in its own window, once it is
#drawn (HCP65_IDE_DIALOG_SNAPSHOT; it is then cancelled), not of the IDE's window.
#
#Input/Pictures is their solution unless 'solution' names another (PICTURES), the Shapes and Geometry the pages'
#examples name.
#
#'copy' names a folder of Input that is copied first (to COPIES), and 'solution' is then in the copy.  The copy is a git
#repository of its own with everything committed, so Solution Explorer shows its files as unchanged and the toolbar
#'Git: main'; 'history' then adds to it: git's arguments, as a list, or a commit, as its message, author, date and the
#files it writes.  Arguments in a dict, {'stops': [...]}, are of a command that may end with an error: a merge that
#stops with conflicts.  'changes' are then written over its files, by name, so git sees them changed.  'card' copies the boot
#card to the copy's Output folder under that name, for a picture that debugs in the emulator.  'neutral' makes the
#copy in a folder of its own under /tmp, laid out as the checkout is (HCP65 and CommonLibraries linked beside it, and
#the emulator linked in as build/...), for a picture whose tab prints full paths (the Run tab): it then names /tmp,
#not the home folder of whoever drew it.  Not on Windows, where making links needs rights a build may not have.
PICTURES = 'Input/Pictures/Namespaces.vcxproj'
#navigation.md's: CShape and the classes derived from it.
NAVIGATION = 'Input/Pictures/Navigation/Navigation.vcxproj'
#building.md's and debugging.md's: the debugger checks' program, built for the W65C816 and run on the emulator.
DEBUGGING = 'Input/Debugging/Debugging.sln'
#A copy of it, for those that build it ('copy').
DEBUGGING_COPY = {'copy': 'Debugging', 'solution': 'Debugging.sln'}
#git.md's: a copy of Input/Pictures with Shapes.cpp changed since its commit: CPoint::Init's second line changed and a
#line added to CPoint::Sum.
SHAPES_CHANGED = open(os.path.join(HERE, 'Input', 'Pictures', 'Shapes.cpp'), newline='').read().replace(
	'\t\tmiY = Detail::Twice(iY);', '\t\tmiY = iY * 2;').replace(
	'\t\treturn miX + miY;', '\t\t//The point\'s coordinates added together.\n\t\treturn miX + miY;')
#Its log: Rounded, made on the branch rounded and merged, between two commits of main, the last of which and the merge
#aren't on origin yet.
SHAPES_TWICE = SHAPES_CHANGED.replace('\t\t//The point\'s coordinates added together.\n', '')
PICTURES_HISTORY = [
	['checkout', '-q', '-b', 'rounded'],
	('Rounded shapes, planned', 'Bo Other', '2026-12-02T14:20:00+0200', {'Rounded.txt': 'A square whose corners are a circle\'s.\n'}),
	['checkout', '-q', 'main'],
	('CPoint::Init doubles Y itself', 'Ann Example', '2026-12-03T09:45:00+0200', {'Shapes.cpp': SHAPES_TWICE}),
	['remote', 'add', 'origin', '../origin'],
	['update-ref', 'refs/remotes/origin/main', 'HEAD'],
	['branch', '-q', '--set-upstream-to=origin/main'],
	['merge', '-q', '--no-ff', '-m', 'Merge branch \'rounded\'', 'rounded'],
	('Say what CPoint::Sum returns', 'Ann Example', '2026-12-04T11:10:00+0200', {'Shapes.cpp': SHAPES_CHANGED})]
#A merge of the branch rounded into main that stops with Shapes.cpp in conflict: both changed CPoint::Init's second
#line, rounded added a line to CPoint::Sum, and main changed what Area returns.
SHAPES_ROUNDED = SHAPES_CHANGED
SHAPES_MAIN = open(os.path.join(HERE, 'Input', 'Pictures', 'Shapes.cpp'), newline='').read().replace(
	'\t\tmiY = Detail::Twice(iY);', '\t\tmiY = iY + iY;').replace(
	'\treturn pcPoint->Sum() * giCount;', '\treturn giCount * pcPoint->Sum();')
PICTURES_CONFLICT = [
	['checkout', '-q', '-b', 'rounded'],
	('CPoint::Init doubles Y itself', 'Bo Other', '2026-12-02T14:20:00+0200', {'Shapes.cpp': SHAPES_ROUNDED}),
	['checkout', '-q', 'main'],
	('Area multiplies the count', 'Ann Example', '2026-12-03T09:45:00+0200', {'Shapes.cpp': SHAPES_MAIN}),
	{'stops': ['merge', '-q', 'rounded']}]
#A copy of it, for the refactorings' pictures of the code after.
PICTURES_COPY = {'copy': 'Pictures', 'solution': 'Namespaces.vcxproj'}
NAVIGATION_COPY = {'copy': 'Pictures', 'solution': 'Navigation/Navigation.vcxproj'}
PICTURES_CHANGED = {'copy': 'Pictures', 'solution': 'Namespaces.vcxproj', 'changes': {'Shapes.cpp': SHAPES_CHANGED}}
#One that debugs it: built, on its card in the emulator, stopped on Sum's 'return 0;' (line 37, the recursion's end:
#iDepth 0, with Sum four times on the stack) and settled, then the steps after.
def Debugging(sImage, szSteps, asVariables={}):
	return dict(DEBUGGING_COPY, card='Debugging.img', **dict(sImage, variables=dict({'OPEN': 'Debugging.cpp', 'BUILD': '1',
		'EMULATOR': REFERENCE_EMULATOR, 'DEBUG': 'built,line:37,start,stopped,settled' + (',' + szSteps if szSteps else '')}, **asVariables)))
#The Run tab's: main checks its answer, as a test does, and exits 0 when it is right, so the run ends green (the checks'
#return 9, which keeps iTotal for debug-optimised, and would end red as if it had failed).  Line 54 is still main's last.
DEBUGGING_PASSES = open(os.path.join(HERE, 'Input', 'Debugging', 'Debugging.cpp'), newline='').read().replace(
	"\treturn iTotal + gszName[0] - 'D';", "\treturn (iTotal + gszName[0] - 'D' == 9) ? 0 : 1;")
#Its Sum with an error a build reports: giMissing is declared nowhere.
#A refactoring's three pictures (refactoring/*.md): the code before, the caret where it starts (szSelect selects first); its
#dialog, opened by szDialog, with asDialog's variables (a name typed); and the code after, in a copy, that dialog answered
#OK, then szAfter's steps (or, with szInstead, those steps' doing).  Each shows szPart of szOpen in sCopy's solution, the
#after szAfterPart if the change makes it longer.
def Refactoring(szName, sCopy, szOpen, szCaret, szSelect, szPart, szDialog, asDialog, szAfter='', szAfterPart=None, szInstead=None):
	asStart = {'WAIT_INDEX': '1', 'OPEN': szOpen, 'CARET': szCaret}
	szImages = 'ide/images/refactor-' + szName
	return [
		{'image': szImages + '-before.png', 'solution': NAVIGATION if sCopy is NAVIGATION_COPY else PICTURES, 'part': szPart,
			'variables': dict(asStart, DEBUG=szSelect + 'checked')},
		{'image': szImages + '-dialog.png', 'solution': NAVIGATION if sCopy is NAVIGATION_COPY else PICTURES, 'dialog': True,
			'variables': dict(asStart, DEBUG=szSelect + szDialog, **asDialog)},
		dict(sCopy, **{'image': szImages + '-after.png', 'part': szAfterPart or szPart, 'variables':
			dict(asStart, DEBUG=szSelect + szInstead) if szInstead else
			dict(asStart, DEBUG=szSelect + szDialog + ',answered:1' + szAfter, DIALOG_ANSWER='OK', **asDialog)})]
DEBUGGING_BROKEN = open(os.path.join(HERE, 'Input', 'Debugging', 'Debugging.cpp'), newline='').read().replace(
	'\treturn iBelow + gaiValues[iDepth - 1];', '\treturn iBelow + giMissing;')
IMAGES = [
	{'image': 'ide/images/window.png', 'variables': {
		#The window as index.md describes it: Shapes.cpp in front of the files the examples use.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'EDIT': 'open:Shapes.cpp,open:Main.cpp,open:Shapes.cpp'}},
	{'image': 'ide/images/editor-menu.png', 'part': 'lines:13-17+popup', 'variables': {
		#The editor's right-click menu, opened on CPoint::Init's name.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '13:16', 'DEBUG': 'contextmenu'}},
	{'image': 'ide/images/solution-explorer.png', 'solution': 'Input/Pictures/Pictures.hcp65workspace', 'part': 'SolutionExplorer@340x240', 'variables': {
		#A workspace of two solutions: the startup solution and its startup project bold.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'EDIT': 'explorer'}},
	{'image': 'ide/images/editor-completion.png', 'part': 'lines:35-38+popup', 'variables': {
		#Code completion opened by itself after "->": CPoint's fields and functions.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp',
		'DEBUG': 'edit:caret:37:1,edit:selectto:37:200,edit:key:type:\treturn pcPoint->,edit:printcompletion'}},
	{'image': 'ide/images/editor-box.png', 'part': 'lines:13-17', 'variables': {
		#A box selection: miX and miY, made with Alt+Shift and the arrows.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '15:3',
		'DEBUG': 'edit:keys:Alt+Shift+Cursor Down,edit:keys:Alt+Shift+Cursor Right,edit:keys:Alt+Shift+Cursor Right,'
		         'edit:keys:Alt+Shift+Cursor Right'}},
	{'image': 'ide/images/editor-usages.png', 'part': 'lines:23-38', 'variables': {
		#The usages of the name at the caret, CPoint::Sum: its definition in the write colour, its call in the read colour.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '24:19', 'DEBUG': 'waitdelay:caretusages,edit:printcaretusages'}},
	{'image': 'ide/images/go-to-file.png', 'dialog': True, 'variables': {
		#Go to File with "sha" typed: the files found, each with its folder, and the first one's preview.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'DEBUG': 'goto:1:sha'}},
	{'image': 'ide/images/nav-implementations.png', 'solution': NAVIGATION, 'part': 'lines:12-16+popup', 'variables': {
		#Go to Implementation on CShape::Draw: the chooser of its overrides, each with its place, and the preview.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'CARET': '14:17', 'DEBUG': 'command:Navigate.GoToImplementation'}},
	{'image': 'ide/images/nav-quick-documentation.png', 'solution': NAVIGATION, 'part': 'lines:4-7+popup', 'variables': {
		#Quick Documentation on CShape: its declaration, where it is and its comment.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '4:16', 'DEBUG': 'command:View.QuickDocumentation'}},
	{'image': 'ide/images/nav-type-hierarchy.png', 'solution': NAVIGATION, 'part': 'Hierarchy', 'variables': {
		#Type Hierarchy on CSquare: under CShape, with CRoundedSquare under it.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '17:8', 'DOCK': 'size:Hierarchy:300', 'DEBUG': 'command:Navigate.TypeHierarchy'}},
	{'image': 'ide/images/nav-call-hierarchy.png', 'solution': NAVIGATION, 'part': 'Hierarchy', 'variables': {
		#Call Hierarchy on CShape::Draw: its callers, DrawAll opened to main.
		'WAIT_INDEX': '1', 'DOCK': 'size:Hierarchy:300', 'OPEN': 'Shape.h', 'CARET': '14:17',
		'DEBUG': 'command:Navigate.CallHierarchy,edit:hierarchyexpand:DrawAll,edit:hierarchyexpand:main'}},
	{'image': 'ide/images/nav-recent-files.png', 'solution': NAVIGATION, 'part': 'popup', 'variables': {
		#Recent Files (Control+E): the files shown in editors, the one before this selected.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'EDIT': 'open:Shapes.h,open:Shapes.cpp,open:Main.cpp',
		'DEBUG': 'command:Navigate.RecentFiles'}},
	{'image': 'ide/images/nav-switcher.png', 'solution': NAVIGATION, 'part': 'popup', 'variables': {
		#The Switcher (Control+Tab held): the open files, most recent first, then the tool windows.
		'WAIT_INDEX': '1', 'OPEN': 'Shape.h', 'EDIT': 'open:Shapes.h,open:Shapes.cpp,open:Main.cpp',
		'DEBUG': 'edit:switcher:hold'}},
	{'image': 'ide/images/nav-sticky-lines.png', 'solution': NAVIGATION, 'part': 'editor@900x2000', 'variables': {
		#Scrolled into CLadder::Climb: the namespace's, class's and function's first lines kept at the top, and the
		#breadcrumbs under the code.
		'WAIT_INDEX': '1', 'OPEN': 'Long.cpp', 'CARET': '45:9', 'DEBUG': 'edit:scroll:30'}},
	{'image': 'ide/images/nav-bookmarks.png', 'solution': NAVIGATION, 'part': 'Bookmarks', 'variables': {
		#The Bookmarks tool window: three bookmarks, one with a mnemonic.
		'WAIT_INDEX': '1', 'DOCK': 'size:Bookmarks:300', 'OPEN': 'Shapes.cpp', 'CARET': '4:6',
		'DEBUG': 'command:Bookmarks.Toggle,edit:caret:16:6,command:Bookmarks.Toggle,edit:open:Main.cpp,edit:caret:4:5,'
		         'command:Bookmarks.ToggleMnemonic,edit:key:type:1,edit:key:enter,command:View.Bookmarks'}},
	{'image': 'ide/images/nav-find-bar.png', 'solution': NAVIGATION, 'part': 'editor@900x220', 'variables': {
		#Find in the file (Control+F): the bar over the editor, its matches highlighted.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'DEBUG': 'command:Edit.Find,edit:findbar:text:Draw'}},
	{'image': 'ide/images/nav-find-usages.png', 'solution': NAVIGATION, 'part': 'FindUsages', 'variables': {
		#Find Usages on CShape::Draw: grouped by how each is used, project, file and class, the preview beside.
		'WAIT_INDEX': '1', 'DOCK': 'size:FindUsages:300', 'OPEN': 'Shape.h', 'CARET': '14:17', 'DEBUG': 'edit:usages,edit:select:4'}},
	{'image': 'ide/images/nav-find-in-files.png', 'solution': NAVIGATION, 'dialog': True, 'variables': {
		#Find in Files with Area typed: the matches as found, the selected one's code under them.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'DEBUG': 'find:0:Area'}},
	{'image': 'ide/images/nav-find-duplicates.png', 'solution': NAVIGATION, 'part': 'Duplicates', 'variables': {
		#Find Duplicates on TotalArea: SumOfAreas, the same with its parameters named otherwise.
		'WAIT_INDEX': '1', 'DOCK': 'size:Duplicates:300', 'OPEN': 'Main.cpp', 'CARET': '6:2', 'DEBUG': 'edit:duplicates'}},
	{'image': 'ide/images/nav-todo.png', 'solution': NAVIGATION, 'part': 'TODO', 'variables': {
		#The TODO tool window: the project's TODO and FIXME comments by file.
		'WAIT_INDEX': '1', 'DOCK': 'size:TODO:300', 'OPEN': 'Shape.cpp', 'DEBUG': 'checked,edit:todo:project'}},
	{'image': 'ide/images/build-run-configuration.png', 'solution': DEBUGGING, 'part': 'toolbar@540x50+popup', 'variables': {
		#The toolbar's configuration box opened: Debug, Release, then Edit Build Configurations...; the platform box and
		#the Run, Debug and Profile buttons beside it.
		'OPEN': 'Debugging.cpp', 'DEBUG': 'configurationbox'}},
	{'image': 'ide/images/build-configurations.png', 'solution': DEBUGGING, 'dialog': True, 'variables': {
		#Edit Build Configurations: the solution's configurations, Release|HCP65C816 selected.
		'OPEN': 'Debugging.cpp', 'DEBUG': 'command:Build.EditConfigurations'}},
	dict(DEBUGGING_COPY, **{'image': 'ide/images/build-error.png', 'part': 'Build', 'changes': {'Debugging.cpp': DEBUGGING_BROKEN}, 'variables': {
		#A build that failed: the compiler's error on Sum's line, and the bar red.
		'OPEN': 'Debugging.cpp', 'DOCK': 'size:Build:300', 'BUILD': '1', 'DEBUG': 'built'}}),
	{'image': 'ide/images/build-indexing.png', 'solution': DEBUGGING, 'part': 'Indexing', 'variables': {
		#The Indexing tab once the index is made: the bar green and how long it took.
		'WAIT_INDEX': '1', 'OPEN': 'Debugging.cpp', 'DEBUG': 'command:View.Indexing'}},
	dict(DEBUGGING_COPY, **{'image': 'ide/images/build-listing.png', 'part': 'lines:50-56', 'variables': {
		#After a build, the code main's call of Sum compiled to, shown under its line as its gutter mark's click shows it.
		'WAIT_INDEX': '1', 'OPEN': 'Debugging.cpp', 'CARET': '53:2', 'LISTING': '53', 'BUILD': '1', 'DEBUG': 'built'}}),
	Debugging({'image': 'ide/images/run-output.png', 'part': 'Run', 'neutral': True, 'changes': {'Debugging.cpp': DEBUGGING_PASSES}}, '', {
		#Start Without Debugging: the program written onto the card, the emulator's command line and what it printed,
		#and the program's exit code.  Drawn in a neutral folder, as the tab prints full paths.
		'DOCK': 'size:Run:260', 'DEBUG': 'built,command:Run.Start,ran'}),
	{'image': 'ide/images/run-configurations.png', 'solution': DEBUGGING, 'dialog': True, 'variables': {
		#Edit Configurations: the run configurations, the selected one's build configuration, card and where it is kept.
		'OPEN': 'Debugging.cpp', 'DEBUG': 'command:Run.EditConfigurations'}},
	Debugging({'image': 'ide/images/debug-stopped.png', 'part': 'lines:31-42'}, '', {
		#Stopped at the breakpoint on line 37: its red circle under the yellow arrow.
		}),
	Debugging({'image': 'ide/images/debug-tab.png', 'part': 'Debug'}, 'command:View.Debug', {
		#The Debug tab stopped there: the disassembly round the program address, and the registers.
		'DOCK': 'size:Debug:320'}),
	Debugging({'image': 'ide/images/debug-call-stack.png', 'part': 'CallStack@760x220'}, 'command:View.CallStack,dock:size:CallStack:760', {
		#Call Stack: Sum four times, each with its parameters and line, main, and the start up's [External Code].
		}),
	Debugging({'image': 'ide/images/debug-locals.png', 'part': 'Locals@540x230'}, 'frame:1,settled,open:Locals:pcCounter,settled', {
		#Locals of the call above (iDepth 1, at line 39): pcCounter opened to its members.
		}),
	Debugging({'image': 'ide/images/debug-watch.png', 'part': 'Watch1@540x230'},
		'watch:1:gaiValues,watch:1:gszName,watch:1:pcCounter->miCount,watch:1:gaiValues[iDepth + 2] + 1,settled,open:Watch1:gaiValues,settled', {
		#Watch 1: an array opened to its elements, a char* with its string, a member through a pointer and an expression.
		}),
	Debugging({'image': 'ide/images/debug-quick-watch.png', 'dialog': True}, 'edit:caret:40:18,command:Debug.QuickWatch', {
		#QuickWatch of gaiValues, at the caret on line 40.
		}),
	Debugging({'image': 'ide/images/debug-data-tip.png', 'part': 'lines:38-41+popup'}, 'datatip:40:18,settled,open:DataTip:gaiValues,settled', {
		#The pointer resting on gaiValues: its value under it, opened to its elements.
		}),
	Debugging({'image': 'ide/images/debug-data-breakpoint.png', 'dialog': True}, 'command:Debug.NewDataBreakpoint', {
		#New Data Breakpoint: an expression or an address, how many bytes, and whether reads stop it too.
		}),
	dict(PICTURES_CHANGED, **{'image': 'ide/images/git-colours.png', 'part': 'SolutionExplorer@340x180', 'variables': {
		#Solution Explorer once git is read: Shapes.cpp blue, changed, and its project blue for it.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'EDIT': 'explorer', 'DEBUG': 'gitread'}}),
	dict(PICTURES_CHANGED, **{'image': 'ide/images/git-change-bars.png', 'part': 'lines:12-28+popup', 'variables': {
		#The change bars beside Init's changed line and Sum's added one, and the changed line's popup opened: the line as
		#it was, Rollback and Show Diff.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'DEBUG': 'gitread,edit:changebarclick:16'}}),
	dict(PICTURES_CHANGED, **{'image': 'ide/images/git-diff.png', 'part': 'editor@2000x520', 'variables': {
		#Git, Compare with HEAD: the last commit on the left, the file as it is on the right, each change's band joined
		#across the divider.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'DEBUG': 'gitread,command:Git.CompareWithHead'}}),
	dict(PICTURES_CHANGED, **{'image': 'ide/images/git-commit.png', 'part': 'Commit', 'changes': {'Shapes.cpp': SHAPES_CHANGED, 'Rounded.txt': 'A square.\n'}, 'variables': {
		#The Commit window: the changed file ticked, one git doesn't track, and a message.
		'WINDOW_SIZE': '1280x600', 'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'DEBUG': 'gitread,command:Git.Commit,commitmessage:Say what CPoint::Sum returns'}}),
	dict(PICTURES_COPY, **{'image': 'ide/images/git-log.png', 'part': 'Git', 'history': PICTURES_HISTORY, 'variables': {
		#The log: two branches and their merge, the names at the commits, and the selected commit's file and message.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'DOCK': 'size:FindUsages:300', 'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:Say what,gitdone'}}),
	dict(PICTURES_COPY, **{'image': 'ide/images/git-push.png', 'dialog': True, 'history': PICTURES_HISTORY, 'variables': {
		#The Push dialog: the branch, where it goes, and the commits that aren't there yet.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'DEBUG': 'gitread,command:Git.Push,answered:1'}}),
	dict(PICTURES_COPY, **{'image': 'ide/images/git-merge-tool.png', 'dialog': True, 'history': PICTURES_CONFLICT, 'variables': {
		#The merge tool, opened by the Conflicts dialog's Merge... for a file in conflict: the two versions either side of
		#the result, a conflict and a change from each side.  The left's change has been taken, so it is outlined.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'DIALOG_KEYS': 'tab,tab,tab,tab,tab,space|merge:take:2:left', 'DIALOG_SNAPSHOT_TITLE': 'Merge Revisions',
		'DIALOG_ANSWER': 'Cancel|OK|Close', 'DEBUG': 'gitread,command:Git.ResolveConflicts,answered:3'}}),
	dict(PICTURES_COPY, **{'image': 'ide/images/git-branches.png', 'part': 'popup', 'history': PICTURES_HISTORY, 'variables': {
		#The branches' popup.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'DEBUG': 'gitread,command:Git.Branches,wait:200'}}),
	{'image': 'ide/images/claude-tab.png', 'part': 'Claude', 'variables': {
		#A request answered in the Claude tab, by a stand-in for Claude Code (Input/Pictures/Claude/claude) that reads
		#Shapes.cpp and Shapes.h and answers it: nothing is asked of Claude.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'DOCK': 'size:Claude:300',
		'CLAUDE_EXECUTABLE': os.path.join(HERE, 'Input', 'Pictures', 'Claude', 'claude'),
		'DEBUG': 'clickmenu:View/Claude,edit:claudeclick:request,edit:claudetype:What does Area return for the point Plot makes?,'
		         'edit:claudeclick:send,claudedone'}},
	{'image': 'ide/images/inspection-results.png', 'copy': 'Analysis', 'solution': 'Analysis.vcxproj', 'part': 'Problems', 'variables': {
		#Analyse Solution's findings in the Inspection Results tab: the first check's open, one finding selected, and at the
		#right its message and its code.
		'WAIT_INDEX': '1', 'DOCK': 'size:Problems:380', 'OPEN': 'Copied.cpp',
		'DEBUG': 'command:Build.Analyse,analysed,resultstool:inspections:Expand All,resultsselect:inspections:17'}},
	{'image': 'ide/images/inspection-report.png', 'copy': 'Analysis', 'solution': 'Analysis.vcxproj', 'part': 'Problems', 'variables': {
		#A check selected: what it finds and what to do.
		'WAIT_INDEX': '1', 'DOCK': 'size:Problems:380', 'OPEN': 'Copied.cpp',
		'DEBUG': 'command:Build.Analyse,analysed,resultsselect:inspections:4'}},
	{'image': 'ide/images/settings-inspections.png', 'copy': 'Analysis', 'solution': 'Analysis.vcxproj', 'neutral': True, 'dialog': True, 'variables': {
		#Settings' Inspections page: the checks with their ticks and severities, and the selected one's report.
		'WAIT_INDEX': '1', 'SETTINGS_PAGE': 'Inspections', 'INSPECTIONS_EDITS': 'select:DuplicatedCode', 'DEBUG': 'command:File.Settings'}},
	{'image': 'ide/images/settings.png', 'dialog': True, 'variables': {
		#File, Settings...: its pages on the left, the keymap first.
		'OPEN': 'Shapes.cpp', 'DEBUG': 'command:File.Settings'}},
	{'image': 'ide/images/templates.png', 'dialog': True, 'variables': {
		#Settings' File and Code Templates page: the Files templates, C++ Class selected and its text.
		'OPEN': 'Shapes.cpp', 'SETTINGS_PAGE': 'File and Code Templates', 'TEMPLATE_EDITS': 'select:C++ Class',
		'DEBUG': 'command:File.Settings'}},
	{'image': 'ide/images/new-project.png', 'dialog': True, 'variables': {
		#File, New, Project...: the IDE's templates on the left (HCP65's, then SFT65's), Coprocessor program chosen; its description, the name
		#Mandel, a location that names no one's home folder and the folder that will be made (NewProjectPlan.txt step 6).
		'OPEN': 'Shapes.cpp', 'NEW_PROJECT_EDITS': 'template:Coprocessor program;name:Mandel;location:' + tempfile.gettempdir(),
		'DEBUG': 'command:File.NewProject'}},
	{'image': 'ide/images/documentation.png', 'solution': NAVIGATION, 'part': 'editor@330', 'variables': {
		#A page in Editor and Preview: its text on the left, its references to code resolved; the page drawn on the right.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.md', 'DEBUG': 'checked'}},
	{'image': 'ide/images/refactor-menu.png', 'part': 'lines:20-27+popup', 'variables': {
		#The editor's right-click menu on CPoint::Sum, its Refactor menu opened.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.cpp', 'CARET': '24:19', 'DEBUG': 'contextsubmenu:Refactor'}},
	{'image': 'ide/images/refactor-context-actions.png', 'part': 'lines:18-23+popup', 'variables': {
		#Alt+Enter on Area's call in main: the refactorings and fixes that can be made there.
		'WAIT_INDEX': '1', 'OPEN': 'Main.cpp', 'CARET': '21:7', 'DEBUG': 'command:Refactor.ContextActions'}},
]
#Rename on CPoint::Sum: Total, at its definition and its call in Area.
IMAGES += Refactoring('rename', PICTURES_COPY, 'Shapes.cpp', '24:19', '', 'lines:20-38', 'rename', {'DIALOG_KEYS': 'type:Total'})
#Change Signature on Geometry::Detail::Twice, at its call in CPoint::Init: a parameter int iTimes added, 2 in the call.
IMAGES += Refactoring('change-signature', PICTURES_COPY, 'Shapes.cpp', '16:18', '', 'lines:13-17', 'changesignature',
	{'SIGNATURE_EDITS': 'add;type:int;name:iTimes;value:2'})
#Extract Method on main's two calls of Init: InitShapes, called where they were.
IMAGES += Refactoring('extract-method', NAVIGATION_COPY, 'Main.cpp', '28:1', 'edit:selecttext:28:1-29:21,', 'lines:20-32', 'extractmethod',
	{'DIALOG_KEYS': 'type:InitShapes'}, szAfterPart='lines:20-40')
#Extract Superclass on CPoint: CPair, in Pair.h, given miX, miY and Sum.
IMAGES += Refactoring('extract-superclass', PICTURES_COPY, 'Shapes.h', '10:9', '', 'lines:8-20', 'extractsuperclass',
	{'DIALOG_KEYS': 'type:CPair,tab,down,space,down,space,down,down,space'})
#Pull Members Up on CCircle: miRadius moved up to CShape.
IMAGES += Refactoring('pull-members-up', NAVIGATION_COPY, 'Shapes.h', '6:8', '', 'lines:1-16', 'pullmembersup', {'DIALOG_KEYS': 'tab,space'},
	',edit:open:Shape.h')
#Move to Namespace on CCircle: into Shapes, its uses named Shapes::CCircle.
IMAGES += Refactoring('move-to-namespace', NAVIGATION_COPY, 'Shapes.h', '6:8', '', 'lines:1-20', 'command:Refactor.MoveToNamespace',
	{'DIALOG_KEYS': 'type:Shapes'})
#Safe Delete on Drawing::Clear, used nowhere: its declaration gone.
IMAGES += Refactoring('safe-delete', PICTURES_COPY, 'Shapes.h', '37:19', '', 'lines:29-41', 'safedelete', {})
#Encapsulate Field on CPoint::miX: protected, with GetX and SetX.
IMAGES += Refactoring('encapsulate-field', PICTURES_COPY, 'Shapes.h', '13:12', '', 'lines:8-28', 'encapsulatefield', {})
#Introduce Variable on pcPoint->Sum() in Area: its choice of expressions, then iSum.
IMAGES += Refactoring('introduce-variable', PICTURES_COPY, 'Shapes.cpp', '37:19', '', 'lines:31-40', 'introducevariable', {},
	szInstead='edit:selecttext:37:9-37:23,edit:introduce:iSum')
IMAGES[-2] = dict(IMAGES[-2], image='ide/images/refactor-introduce-variable-choice.png', part='lines:31-40+popup')
del IMAGES[-2]['dialog']
IMAGES += [
	{'image': 'ide/images/refactor-usages-detected.png', 'dialog': True, 'variables': {
		#Safe Delete on Geometry::Detail::Twice, which is used: Usages Detected, saying how many.
		'WAIT_INDEX': '1', 'OPEN': 'Shapes.h', 'CARET': '26:8', 'DIALOG_ANSWER': 'OK|Cancel', 'DEBUG': 'safedelete'}},
	{'image': 'ide/images/refactor-merge-duplicates-dialog.png', 'copy': 'MergeCopies', 'solution': 'MergeCopies.vcxproj', 'dialog': True, 'variables': {
		#Merge Duplicates on Sum: Total goes, AddUp is made a call and SumShorts is left.
		'WAIT_INDEX': '1', 'OPEN': 'Tally.cpp', 'CARET': '5:5', 'DEBUG': 'command:Refactor.MergeDuplicates'}},
	{'image': 'ide/images/refactor-merge-literals-dialog.png', 'copy': 'MergeCopies', 'solution': 'MergeCopies.vcxproj', 'dialog': True, 'variables': {
		#Merge Duplicates on Share: two copies whose literals differ go, a parameter for each, and FarShare would take three.
		'WAIT_INDEX': '1', 'OPEN': 'Scales.cpp', 'CARET': '33:5', 'DEBUG': 'command:Refactor.MergeDuplicates'}},
	{'image': 'ide/images/new-menu.png', 'part': 'SolutionExplorer@340x200+popup', 'variables': {
		#Alt+Insert in Solution Explorer: the Files templates.
		'OPEN': 'Shapes.cpp', 'EDIT': 'explorer', 'DEBUG': 'command:File.New'}},
	{'image': 'ide/images/new-file.png', 'dialog': True, 'variables': {
		#File, New, C++ Class...: the class's name asked for.
		'OPEN': 'Shapes.cpp', 'EDIT': 'explorer', 'DEBUG': 'clickmenu:File/New/C++ Class...'}},
]


def Executable():
	return os.environ.get('HCP65_IDE_REF', REFERENCE_EXECUTABLE)


def MakeNeutral():
	#A folder under /tmp laid out as the checkout is, for a 'neutral' picture's copy: HCP65 and CommonLibraries linked
	#in, which the copy's projects reach by relative paths, and the emulator linked in where it is built.  The folder.
	szNeutral = tempfile.mkdtemp(prefix='Run-', dir='/tmp')
	for szName in ['CommonLibraries', 'HCP65']:
		os.symlink(os.path.join(ROOT, szName), os.path.join(szNeutral, szName))
	szEmulator = os.path.join(szNeutral, os.path.relpath(REFERENCE_EMULATOR, ROOT))
	os.makedirs(os.path.dirname(szEmulator))
	os.symlink(REFERENCE_EMULATOR, szEmulator)
	return szNeutral


def MakeCopy(sImage, szCopies=COPIES):
	#sImage's 'copy' of Input in szCopies, a repository of its own with it committed, then its 'changes' and 'card':
	#its folder, or why it couldn't be made.
	shutil.rmtree(szCopies, True)
	szCopy = os.path.join(szCopies, sImage['copy'])
	shutil.copytree(os.path.join(HERE, 'Input', sImage['copy']), szCopy,
					ignore=shutil.ignore_patterns('Output', 'Listing', '*.hcp65user', '*.layout.user'))
	asGit = ['git', '-c', 'user.name=Ann Example', '-c', 'user.email=ann@example.com', '-c', 'commit.gpgsign=false']
	aszCommands = [['init', '-q', '-b', 'main'], ('The picture\'s solution', 'Ann Example', '2026-12-01T10:00:00+0200', {})]
	szDate = ''
	for aszCommand in aszCommands + sImage.get('history', []):
		if isinstance(aszCommand, tuple):
			szMessage, szAuthor, szDate, asFiles = aszCommand
			for szName, szText in asFiles.items():
				open(os.path.join(szCopy, szName), 'w', newline='').write(szText)
			subprocess.run(asGit + ['add', '-A'], cwd=szCopy, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
			aszCommand = ['commit', '-q', '-m', szMessage, '--author=%s <%s@example.com>' % (szAuthor, szAuthor.split()[0].lower())]
		bStops = isinstance(aszCommand, dict)
		if bStops:
			aszCommand = aszCommand['stops']
		cResult = subprocess.run(asGit + aszCommand, cwd=szCopy, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
								 env=dict(os.environ, GIT_AUTHOR_DATE=szDate, GIT_COMMITTER_DATE=szDate) if szDate else None)
		if (cResult.returncode != 0) and not bStops:
			return None, 'git %s in its copy failed: %s' % (aszCommand[0], cResult.stderr.decode('latin-1').strip())
	for szName, szText in sImage.get('changes', {}).items():
		open(os.path.join(szCopy, szName), 'w', newline='').write(szText)
	if sImage.get('card'):
		if not os.path.isfile(BOOT_CARD):
			return None, 'there is no %s (run TestHCP65Lib first)' % BOOT_CARD
		os.makedirs(os.path.join(szCopy, 'Output'), exist_ok=True)
		if os.name == 'nt':
			shutil.copyfile(BOOT_CARD, os.path.join(szCopy, 'Output', sImage['card']))
		else:
			subprocess.run(['cp', '--sparse=always', BOOT_CARD, os.path.join(szCopy, 'Output', sImage['card'])], check=True)
	return szCopy, None


def Draw(sImage):
	#Draws one picture: None, or why it couldn't be.  One with a copy holds COPY_LOCK while it is drawn.
	if not sImage.get('copy'):
		return DrawIn(sImage, HERE)
	with COPY_LOCK:
		szNeutral = MakeNeutral() if sImage.get('neutral') and (os.name != 'nt') else None
		try:
			if szNeutral:
				szCopy, szProblem = MakeCopy(sImage, os.path.join(szNeutral, os.path.relpath(COPIES, ROOT)))
				sImage = dict(sImage, variables=dict(sImage.get('variables', {}), EMULATOR=os.path.join(szNeutral, os.path.relpath(REFERENCE_EMULATOR, ROOT))))
			else:
				szCopy, szProblem = MakeCopy(sImage)
			return szProblem if szProblem else DrawIn(sImage, szCopy)
		finally:
			shutil.rmtree(szNeutral or COPIES, True)


def DrawIn(sImage, szFolder):
	#Draws sImage with its solution in szFolder.
	szImage = os.path.join(DOCS, sImage['image'])
	szSolution = os.path.join(szFolder, sImage.get('solution', PICTURES))
	if not os.path.isfile(szSolution):
		#The IDE would open nothing and draw its empty window.
		return 'there is no %s to open' % os.path.abspath(szSolution)
	szRoot = tempfile.mkdtemp(prefix='IDEImages-')
	try:
		szSnapshot = os.path.join(szRoot, 'Snapshot.png')
		szDrawn = szSnapshot
		os.mkdir(os.path.join(szRoot, 'home'))
		asEnv = dict(os.environ)
		asEnv.pop('CLAUDE_CODE_ADDITIONAL_DIRECTORIES_CLAUDE_MD', None)
		asEnv['HOME'] = os.path.join(szRoot, 'home')
		asEnv['HCP65_IDE_RECENT'] = os.path.join(szRoot, 'RecentSolutions.xml')
		asEnv['HCP65_IDE_SNAPSHOT'] = szSnapshot
		asEnv['HCP65_IDE_SNAPSHOT_TICKS'] = '30'
		asEnv['HCP65_IDE_WINDOW_SIZE'] = WINDOW_SIZE
		if sImage.get('part'):
			asEnv['HCP65_IDE_SNAPSHOT_PART'] = sImage['part']
		if sImage.get('dialog'):
			szDrawn = os.path.join(szRoot, 'Dialog.png')
			asEnv['HCP65_IDE_DIALOG_SNAPSHOT'] = szDrawn
		for szKey, szValue in sImage.get('variables', {}).items():
			asEnv['HCP65_IDE_' + szKey] = szValue
		#The script ends once the open files are coloured (the debug script's editsdone), so every picture has its colours.
		szDebug = asEnv.get('HCP65_IDE_DEBUG', '')
		asEnv['HCP65_IDE_DEBUG'] = (szDebug + ',' if szDebug else '') + 'editsdone'
		aszCommand = [Executable(), szSolution]
		#Stopped with what it started (a debugging picture's emulator) if it runs too long, as a check's IDE is.
		iCode, abOut, abErr = RunLimited(aszCommand, IDE_DIR, asEnv)
		if iCode is None:
			return 'the IDE was still running after %d seconds' % RUN_LIMIT
		if iCode != 0:
			return 'the IDE ended with %d: %s' % (iCode, (abErr or b'').decode('latin-1').strip()[-300:])
		if not os.path.isfile(szDrawn):
			szSaid = (abErr or b'').decode('latin-1').strip()
			return 'the IDE ended without saving its %s%s' % ('dialog' if szDrawn != szSnapshot else 'window', (': ' + szSaid[-300:]) if szSaid else '')
		os.makedirs(os.path.dirname(szImage), exist_ok=True)
		shutil.copyfile(szDrawn, szImage)
		return None
	finally:
		shutil.rmtree(szRoot, True)


def main():
	cParser = argparse.ArgumentParser(description='Draw the pictures of the IDE in its pages.')
	cParser.add_argument('--all', action='store_true', help='draw every picture again, not only those missing')
	cParser.add_argument('-jobs', type=int, default=max(1, min(4, (os.cpu_count() or 1) // 2)), help='pictures drawn at once')
	cParser.add_argument('images', nargs='*', help='only these pictures (as IMAGES names them)')
	cArguments = cParser.parse_args()

	asImages = IMAGES
	if cArguments.images:
		asImages = [sImage for sImage in IMAGES if sImage['image'] in cArguments.images]
		aszUnknown = sorted(set(cArguments.images) - set(sImage['image'] for sImage in asImages))
		if aszUnknown:
			sys.exit('IDEImages: no picture %s.' % ', '.join(aszUnknown))
	elif not cArguments.all:
		asImages = [sImage for sImage in IMAGES if not os.path.isfile(os.path.join(DOCS, sImage['image']))]
	if not asImages:
		return 0
	if not os.path.isfile(Executable()):
		for sImage in asImages:
			print('%s:1:1: error: not drawn: there is no %s to draw it (build HCP65IDERef, or set HCP65_IDE_REF)' % (os.path.abspath(os.path.join(DOCS, sImage['image'])), Executable()))
		return 1

	print('Drawing %d picture%s of the IDE...' % (len(asImages), '' if len(asImages) == 1 else 's'), flush=True)
	with ThreadPoolExecutor(max_workers=cArguments.jobs) as cPool:
		aszProblems = list(cPool.map(Draw, asImages))
	iFailed = 0
	for sImage, szProblem in zip(asImages, aszProblems):
		if szProblem is not None:
			print('%s:1:1: error: not drawn: %s' % (os.path.abspath(os.path.join(DOCS, sImage['image'])), szProblem))
			iFailed += 1
	return 1 if iFailed else 0


if __name__ == '__main__':
	sys.exit(main())
