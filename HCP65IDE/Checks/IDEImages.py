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
import argparse, os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
IDE_DIR = os.path.join(HERE, '..', 'HCP65IDE')
DOCS = os.path.join(IDE_DIR, 'Docs')
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
if os.name == 'nt':
	REFERENCE_EXECUTABLE = os.path.join(HERE, '..', 'x64', 'Reference', 'HCP65IDERef.exe')
else:
	REFERENCE_EXECUTABLE = os.path.join(ROOT, 'build', 'HCP65IDERelease', 'HCP65IDERef')
#How long a picture's IDE may run, in seconds, as a check's (IDEChecks.RUN_LIMIT).
RUN_LIMIT = 300
#The window's size for every picture (HCP65_IDE_WINDOW_SIZE).
WINDOW_SIZE = '1920x1080'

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
PICTURES = 'Input/Pictures/Namespaces.vcxproj'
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
]


def Executable():
	return os.environ.get('HCP65_IDE_REF', REFERENCE_EXECUTABLE)


def Draw(sImage):
	#Draws one picture: None, or why it couldn't be.
	szImage = os.path.join(DOCS, sImage['image'])
	szSolution = os.path.join(HERE, sImage.get('solution', PICTURES))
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
		try:
			cResult = subprocess.run(aszCommand, cwd=IDE_DIR, env=asEnv, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=RUN_LIMIT)
		except subprocess.TimeoutExpired:
			return 'the IDE was still running after %d seconds' % RUN_LIMIT
		if cResult.returncode != 0:
			return 'the IDE ended with %d: %s' % (cResult.returncode, cResult.stderr.decode('latin-1').strip()[-300:])
		if not os.path.isfile(szDrawn):
			szSaid = cResult.stderr.decode('latin-1').strip()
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
