#The IDE checks of git: its statuses, change bars and diffs, annotations, and the Commit and Git tool windows, on
#repositories of their own but for the first few, which look at CommonLibraries'.  IDEChecks.py runs them, and its
#constants and the fixtures several areas use are theirs.
import atexit, os, re, shutil, subprocess, tempfile
from IDEChecks import *


def RunGit(szFolder, asArguments, szAuthor='', szDate='', bCheck=True):
	#git run in szFolder, leaving the user's own git settings out; a commit's author and time are given, so they are the
	#same each run.
	asEnvironment = dict(os.environ, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM='1', GIT_AUTHOR_DATE=szDate, GIT_COMMITTER_DATE=szDate)
	asOptions = ['-c', 'core.autocrlf=false', '-c', 'commit.gpgsign=false']
	if szAuthor:
		asOptions += ['-c', 'user.name=' + szAuthor, '-c', 'user.email=' + szAuthor.split()[0].lower() + '@example.com']
	subprocess.run(['git', '-C', szFolder] + asOptions + asArguments, check=bCheck, env=asEnvironment, stdout=subprocess.DEVNULL, stderr=None if bCheck else subprocess.DEVNULL)


def WriteText(szFile, szText):
	open(szFile, 'w', newline='').write(szText)


def MakeAnnotateCopy():
	#A copy of Input/Definitions in a git repository of its own, for Annotate with Git Blame: every file committed by Ann
	#Example on 2026-01-02, Tank.cpp's line 19 changed in a second commit by Bo Example on 2026-03-04, and its line 20
	#changed in the work tree since, so not committed.  The times are fixed, so the dates shown are, and the user's own
	#git settings are left out.
	asCopy = MakeDefinitionsCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	szTank = os.path.join(szFolder, 'Tank.cpp')

	def ReplaceInTank(szOld, szNew):
		szText = open(szTank, newline='').read()
		open(szTank, 'w', newline='').write(szText.replace(szOld, szNew, 1))

	RunGit(szFolder, ['init', '-q'])
	RunGit(szFolder, ['add', '-A'])
	RunGit(szFolder, ['commit', '-q', '-m', 'First'], 'Ann Example', '2026-01-02T10:00:00+0200')
	ReplaceInTank('\tmiLevel = 0;\n\tmiSize = iSize;', '\tmiLevel = 1;\n\tmiSize = iSize;')
	RunGit(szFolder, ['commit', '-q', '-a', '-m', 'Second'], 'Bo Example', '2026-03-04T05:06:07+0000')
	ReplaceInTank('\tmiLevel = 1;\n\tmiSize = iSize;', '\tmiLevel = 1;\n\tmiSize = iSize + 0;')
	return asCopy


def MakeGitCopy(asChanges=None, szBranch='main'):
	#A copy of Input/Definitions in a git repository of its own, all of it committed by Ann Example on 2026-01-02, who
	#is its own user too, so what the IDE commits is hers; then the files of asChanges written (None deletes one).
	asCopy = MakeDefinitionsCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	RunGit(szFolder, ['init', '-q', '--initial-branch=' + szBranch])
	for szName, szValue in (('user.name', 'Ann Example'), ('user.email', 'ann@example.com'), ('core.autocrlf', 'false'), ('commit.gpgsign', 'false')):
		RunGit(szFolder, ['config', szName, szValue])
	os.mkdir(os.path.join(szFolder, 'Notes'))
	WriteText(os.path.join(szFolder, 'Notes', 'Plan.txt'), 'one\ntwo\nthree\n')
	WriteText(os.path.join(szFolder, 'Old.txt'), 'old\n')
	RunGit(szFolder, ['add', '-A'])
	RunGit(szFolder, ['commit', '-q', '-m', 'First'], 'Ann Example', '2026-01-02T10:00:00+0200')
	for szName, szText in (asChanges or {}).items():
		szFile = os.path.join(szFolder, *szName.split('/'))
		if szText is None:
			os.remove(szFile)
		else:
			WriteText(szFile, szText)
	return asCopy


def FolderOf(asCopy):
	return os.path.dirname(asCopy['SOLUTION'])


def OpenIn(asCopy, szName):
	#asCopy opening a file of its folder that no project has, which is named in full ('OPEN').
	return dict(asCopy, OPEN=os.path.join(FolderOf(asCopy), *szName.split('/')))


def MakeHook(asCopy, szName, szText):
	#A hook of the copy's repository.
	szHook = os.path.join(FolderOf(asCopy), '.git', 'hooks', szName)
	os.makedirs(os.path.dirname(szHook), exist_ok=True)
	WriteText(szHook, szText)
	os.chmod(szHook, 0o755)
	return asCopy


def MakeConflictCopy(szCommand, bMore=False):
	#A copy (MakeGitCopy) in the middle of szCommand ("merge", "rebase", "cherry-pick") with the branch other, stopped
	#by a conflict in Notes/Plan.txt's second line: "ours" on main, "theirs" on other.  With bMore New.txt was added on
	#both too, and Old.txt changed on main and deleted on other.
	asCopy = MakeGitCopy()
	szFolder = FolderOf(asCopy)
	szPlan = os.path.join(szFolder, 'Notes', 'Plan.txt')
	RunGit(szFolder, ['checkout', '-q', '-b', 'other'])
	WriteText(szPlan, 'one\ntheirs\nthree\n')
	if bMore:
		WriteText(os.path.join(szFolder, 'New.txt'), 'theirs\n')
		os.remove(os.path.join(szFolder, 'Old.txt'))
		RunGit(szFolder, ['add', '-A'])
	RunGit(szFolder, ['commit', '-q', '-a', '-m', 'Theirs'], 'Bo Example', '2026-02-02T10:00:00+0200')
	RunGit(szFolder, ['checkout', '-q', 'main'])
	WriteText(szPlan, 'one\nours\nthree\n')
	if bMore:
		WriteText(os.path.join(szFolder, 'New.txt'), 'ours\n')
		WriteText(os.path.join(szFolder, 'Old.txt'), 'ours\n')
		RunGit(szFolder, ['add', '-A'])
	RunGit(szFolder, ['commit', '-q', '-a', '-m', 'Ours'], 'Ann Example', '2026-02-03T10:00:00+0200')
	RunGit(szFolder, [szCommand, 'other'], bCheck=False)
	return asCopy


MERGE_LINES = ['one', 'two', 'three', 'four', 'five', 'six', 'seven', 'eight', 'nine']


def MakeMergeCopy(szCommand, szEnd='\n'):
	#A copy (MakeGitCopy) in the middle of szCommand ("merge", "rebase") with the branch other, stopped by a conflict in
	#Notes/Merge.txt: nine lines, one to nine, each ended by szEnd, of which main changed the second and the fifth
	#("two ours", "five ours") and other the fifth and the eighth ("five theirs", "eight theirs").
	asCopy = MakeGitCopy()
	szFolder = FolderOf(asCopy)

	def Commit(asChanged, szMessage, szAuthor, szDate):
		WriteText(os.path.join(szFolder, 'Notes', 'Merge.txt'), ''.join(asChanged.get(szLine, szLine) + szEnd for szLine in MERGE_LINES))
		RunGit(szFolder, ['add', '-A'])
		RunGit(szFolder, ['commit', '-q', '-m', szMessage], szAuthor, szDate)

	Commit({}, 'Base', 'Ann Example', '2026-02-01T10:00:00+0200')
	RunGit(szFolder, ['checkout', '-q', '-b', 'other'])
	Commit({'five': 'five theirs', 'eight': 'eight theirs'}, 'Theirs', 'Bo Example', '2026-02-02T10:00:00+0200')
	RunGit(szFolder, ['checkout', '-q', 'main'])
	Commit({'two': 'two ours', 'five': 'five ours'}, 'Ours', 'Ann Example', '2026-02-03T10:00:00+0200')
	RunGit(szFolder, [szCommand, 'other'], bCheck=False)
	return asCopy


def MakeBranchesCopy(asChanges=None):
	#A copy (MakeGitCopy) with a bare repository beside it as origin.  main is one commit ahead of its upstream, Main's,
	#and one behind, Remote's.  other changed Notes/Plan.txt's second line and added Extra.txt; origin/topic, which has
	#no local branch, added Topic.txt.  Then the files of asChanges are written.
	asCopy = MakeGitCopy()
	szFolder = FolderOf(asCopy)
	szRemote = os.path.join(os.path.dirname(szFolder), 'Remote.git')
	subprocess.run(['git', 'init', '-q', '--bare', '--initial-branch=main', szRemote], check=True)
	RunGit(szFolder, ['remote', 'add', 'origin', szRemote])

	def Commit(szName, szText, szMessage, szDate):
		WriteText(os.path.join(szFolder, *szName.split('/')), szText)
		RunGit(szFolder, ['add', '-A'])
		RunGit(szFolder, ['commit', '-q', '-m', szMessage], 'Ann Example', szDate)

	RunGit(szFolder, ['checkout', '-q', '-b', 'topic'])
	Commit('Topic.txt', 'topic\n', 'Topic', '2026-01-03T10:00:00+0200')
	RunGit(szFolder, ['checkout', '-q', '-b', 'other', 'main'])
	WriteText(os.path.join(szFolder, 'Extra.txt'), 'extra\n')
	Commit('Notes/Plan.txt', 'one\ntheirs\nthree\n', 'Theirs', '2026-01-04T10:00:00+0200')
	RunGit(szFolder, ['checkout', '-q', 'main'])
	Commit('Remote.txt', 'remote\n', 'Remote', '2026-01-05T10:00:00+0200')
	RunGit(szFolder, ['push', '-q', '-u', 'origin', 'main', 'topic'])
	RunGit(szFolder, ['reset', '-q', '--hard', 'HEAD^'])
	Commit('Mine.txt', 'mine\n', 'Main', '2026-01-06T10:00:00+0200')
	RunGit(szFolder, ['branch', '-q', '-D', 'topic'])
	RunGit(szFolder, ['reflog', 'expire', '--expire=now', '--all'])
	for szName, szText in (asChanges or {}).items():
		WriteText(os.path.join(szFolder, *szName.split('/')), szText)
	return asCopy


def PushOthers(asCopy, asFiles, szBranch='main'):
	#Another clone of a MakeBranchesCopy's remote pushes a commit of the files to the branch, made if it isn't there: what
	#the copy hasn't fetched.
	szParent = os.path.dirname(FolderOf(asCopy))
	szOther = os.path.join(szParent, 'Others')
	if not os.path.exists(szOther):
		subprocess.run(['git', 'clone', '-q', os.path.join(szParent, 'Remote.git'), szOther], check=True)
		RunGit(szOther, ['config', 'user.name', 'Bob Example'])
		RunGit(szOther, ['config', 'user.email', 'bob@example.com'])
	RunGit(szOther, ['checkout', '-q', '-B', szBranch])
	for szName, szText in asFiles.items():
		WriteText(os.path.join(szOther, *szName.split('/')), szText)
	RunGit(szOther, ['add', '-A'])
	RunGit(szOther, ['commit', '-q', '-m', 'News'], 'Bob Example', '2026-01-07T10:00:00+0200')
	RunGit(szOther, ['push', '-q', 'origin', szBranch])
	return asCopy


def AddSecondRepository(asCopy):
	#A repository beside the copy's, Second, with no remote: known to the IDE once its Note.txt is opened.
	szFolder = os.path.join(os.path.dirname(FolderOf(asCopy)), 'Second')
	os.mkdir(szFolder)
	RunGit(szFolder, ['init', '-q', '--initial-branch=main'])
	RunGit(szFolder, ['config', 'user.name', 'Ann Example'])
	RunGit(szFolder, ['config', 'user.email', 'ann@example.com'])
	WriteText(os.path.join(szFolder, 'Note.txt'), 'note\n')
	RunGit(szFolder, ['add', '-A'])
	RunGit(szFolder, ['commit', '-q', '-m', 'Note'], 'Ann Example', '2026-01-02T10:00:00+0200')
	return dict(asCopy, OPEN=os.path.join(szFolder, 'Note.txt') + ',Tank.cpp')


def MakeUnstashCopy():
	#A copy (MakeGitCopy) with a stash of Notes/Plan.txt put back over a commit of the same line, in conflict.
	asCopy = MakeGitCopy({'Notes/Plan.txt': 'one\nstashed\nthree\n'})
	szFolder = FolderOf(asCopy)
	RunGit(szFolder, ['stash', 'push', '-q', '-m', 'Mine'])
	WriteText(os.path.join(szFolder, 'Notes', 'Plan.txt'), 'one\ncommitted\nthree\n')
	RunGit(szFolder, ['commit', '-q', '-a', '-m', 'Second'], 'Ann Example', '2026-02-03T10:00:00+0200')
	RunGit(szFolder, ['stash', 'pop', '-q'], bCheck=False)
	return asCopy


#What the Commit window's checks begin with: Notes/Plan.txt changed, Old.txt deleted, and New.txt unversioned.
def MakeHistoryCopy():
	#MakeGitCopy with a history: First and Second (Bo's, tagged v1) on main, Topic on the branch topic made from First,
	#merged by Merged; then Gone, which deletes what Second added.  Topic's clock was wrong: it is dated before First.
	asCopy = MakeGitCopy()
	szFolder = os.path.dirname(asCopy['SOLUTION'])
	def Commit(szMessage, szAuthor, szDate):
		RunGit(szFolder, ['add', '-A'])
		RunGit(szFolder, ['commit', '-q', '-m', szMessage], szAuthor, szDate)
	RunGit(szFolder, ['checkout', '-q', '-b', 'topic'])
	RunGit(szFolder, ['mv', 'Old.txt', 'Older.txt'])
	Commit('Topic', 'Ann Example', '2025-12-01T10:00:00+0200')
	RunGit(szFolder, ['checkout', '-q', 'main'])
	WriteText(os.path.join(szFolder, 'Notes', 'Plan.txt'), 'one\nTWO\nthree\n')
	WriteText(os.path.join(szFolder, 'Notes', 'Extra.txt'), 'extra\n')
	Commit('Second [part]\n\nIts body.', 'Bo Other', '2026-01-03T10:00:00+0200')
	RunGit(szFolder, ['tag', 'v1'])
	RunGit(szFolder, ['merge', '-q', '-m', 'Merged', 'topic'], 'Ann Example', '2026-01-04T10:00:00+0200')
	os.remove(os.path.join(szFolder, 'Notes', 'Extra.txt'))
	Commit('Gone', 'Ann Example', '2026-01-05T10:00:00+0200')
	return asCopy


GIT_CHANGES = {'Notes/Plan.txt': 'one\nTWO\nthree\n', 'Old.txt': None, 'New.txt': 'new\n'}


CHECKS = [
	('git-and-diffs', {
		'OPEN': 'CalculatorParser.cpp', 'CARET': '35:2', 'TYPE': 'X', 'CHANGE': '35', 'DIALOG_ANSWER': "Don't Save",
		'DEBUG': 'gitread,printgit,clickmenu:Git/Compare with HEAD,printdiffs,closeall,printdiffs'},
		[r'^Git: branch \[Git: \w+\] change popup open$',
		 r'^Diffs: \[>CalculatorParser\.cpp \(HEAD vs\. Your version\)\]$', r'^Diffs:$'], []),
	('git-change-popup-closes', {
		#The change popup shows the change as it was when it opened, so a press in the code, an edit, Escape and a
		#scroll each close it (Rollback would otherwise put the old lines over lines an edit had moved there), and it
		#is told however it closed.  It opens at the left of the code in view, though X typed in line 35 scrolls the
		#code sideways.  Its change bar is clicked for real each time.
		'OPEN': 'CalculatorParser.cpp', 'CARET': '35:2', 'TYPE': 'X', 'DIALOG_ANSWER': "Don't Save",
		'DEBUG': 'gitread,edit:changebarclick:35,printgit,edit:presseditor,printgit,'
		         'edit:changebarclick:35,printgit,edit:type:Y,printgit,'
		         'edit:changebarclick:35,printgit,edit:keys:Escape,printgit,'
		         'edit:changebarclick:35,printgit,edit:keys:Control+End,wait:300,printgit'},
		[r'^Git: branch \[Git: \w+\] change popup open$', r"^Git: change popup 0 right of the code's left$", r'^Pressed: the editor$', r'^Git: branch \[Git: \w+\] change popup closed$',
		 r'^Git: branch \[Git: \w+\] change popup open$', r'^Git: branch \[Git: \w+\] change popup closed$', r'^Git: branch \[Git: \w+\] change popup open$', r'^Git: branch \[Git: \w+\] change popup closed$', r'^Git: branch \[Git: \w+\] change popup open$', r'^Git: branch \[Git: \w+\] change popup closed$'], []),
	('git-dialogs', {
		'OPEN': 'CalculatorParser.cpp', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'clickmenu:Git/Compare with Revision...,answered:1,printdiffs,clickmenu:Git/Compare with Branch...,answered:2,printdiffs'},
		[r'^Diffs: \[>CalculatorParser\.cpp \(HEAD~1 vs\. Your version\)\]$',
		 r'^Diffs: \[CalculatorParser\.cpp \(HEAD~1 vs\. Your version\)\] \[>CalculatorParser\.cpp \(\w+ vs\. Your version\)\]$'], []),
	('annotate', dict(MakeAnnotateCopy(), **{
		#Annotate with Git Blame shows each line's date and author: the first commit's, the second's on line 19, and
		#nothing on line 20, changed since.  Resting on a line shows its commit, a line each for its hash, author and
		#time, then its summary (printed with " / " for the line feeds); on line 20 there is none.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Annotate,annotated,edit:printannotations,edit:annotationtip:19,edit:annotationtip:20,edit:annotationtip:1'}),
		[r'^Annotations: \|(2026-01-02 Ann Example\|){18}2026-03-04 Bo Example\|\|(2026-01-02 Ann Example\|){45}\|?$',
		 r'^Annotation tip: Commit: [0-9a-f]{8} / Author: Bo Example <bo@example\.com> / Date: 2026-03-04 05:06 /  / Second$', r'^Annotation tip: none$',
		 r'^Annotation tip: Commit: [0-9a-f]{8} / Author: Ann Example <ann@example\.com> / Date: 2026-01-02 10:00 /  / First$'], []),
	('annotate-edit', dict(MakeAnnotateCopy(), **{
		#A line edited goes blank, and the lines keep their commits as the code moves.
		'OPEN': 'Tank.cpp', 'CARET': '31:2', 'TYPE': 'X', 'DIALOG_ANSWER': "Don't Save",
		'DEBUG': 'gitread,command:Git.Annotate,annotated,edit:printannotations'}),
		[r'^Annotations: \|(2026-01-02 Ann Example\|){18}2026-03-04 Bo Example\|\|(2026-01-02 Ann Example\|){10}\|(2026-01-02 Ann Example\|){34}\|?$'], []),
	('annotate-close', dict(MakeAnnotateCopy(), **{
		#Annotate with Git Blame again closes them; so does Close Annotations, first in the gutter's menu on the column.
		#Elsewhere in the gutter the menu starts with Annotate with Git Blame.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Annotate,annotated,edit:printannotations,command:Git.Annotate,edit:printannotations,'
		         'command:Git.Annotate,annotated,edit:annotationmenu:19,edit:guttermenuclick:Close Annotations,edit:printannotations,'
		         'edit:guttermenu:19,edit:guttermenuclick:Annotate with Git Blame,annotated,edit:printannotations'}),
		[r'^Annotations: \|2026', r'^Annotations: none$', r'^Menu Gutter: Close Annotations, Copy Revision Number, Show Diff$', r'^Annotations: none$',
		 r'^Menu Gutter: Annotate with Git Blame, Add Bookmark', r'^Annotations: \|2026'], []),
	('annotate-click', dict(MakeAnnotateCopy(), **{
		#A click on a line's annotation opens what its commit did to the file: the second commit against the first, and
		#the first, which has no parent, against nothing.  Tank.cpp is brought back between them, as the diff's tab covers it.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Annotate,annotated,edit:annotationclick:19,printdiffs,edit:open:Tank.cpp,edit:annotationclick:1,printdiffs'}),
		[r'^Diffs: \[>Tank\.cpp \([0-9a-f]{8} vs\. [0-9a-f]{8}\)\]$',
		 r'^Diffs: \[Tank\.cpp \([0-9a-f]{8} vs\. [0-9a-f]{8}\)\] \[>Tank\.cpp \(none\) vs\. Tank\.cpp \([0-9a-f]{8}\)\]$'], []),
	('annotate-menu', dict(MakeAnnotateCopy(), **{
		#The gutter's menu on the annotations' column, as IntelliJ's: Copy Revision Number puts the line's commit's full
		#hash on the clipboard, and Show Diff opens its diff as a click would.  On line 20, blank, both are greyed.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Annotate,annotated,edit:annotationmenu:20,edit:keys:Escape,'
		         'edit:annotationmenu:19,edit:guttermenuclick:Copy Revision Number,edit:printclipboard,'
		         'edit:annotationmenu:19,edit:guttermenuclick:Show Diff,printdiffs'}),
		[r'^Menu Gutter: Close Annotations, Copy Revision Number\(disabled\), Show Diff\(disabled\)$',
		 r'^Menu Gutter: Close Annotations, Copy Revision Number, Show Diff$', r'^Clipboard:$', r'^[0-9a-f]{40}$',
		 r'^Menu Gutter: Close Annotations, Copy Revision Number, Show Diff$', r'^Diffs: \[>Tank\.cpp \([0-9a-f]{8} vs\. [0-9a-f]{8}\)\]$'], []),
	('annotate-not-in-git', dict(MakeDefinitionsCopy(), **{
		#A file not in git can't be annotated: the gutter's menu has the item greyed, and the command does nothing.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'edit:guttermenu:19,command:Git.Annotate,edit:printannotations'}),
		[r'^Menu Gutter: Annotate with Git Blame\(disabled\), Add Bookmark', r'^Annotations: none$'], []),
	('commit', dict(MakeGitCopy(GIT_CHANGES), **{
		#Git, Commit... lists what is changed, ticked, and what is unversioned, not; Commit can't be used without a
		#message.  A commit is of the ticked files: the deleted one is unticked here, so it is left.  Then the window is
		#ready for the next, with nothing ticked that wasn't.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Commit,printcommit,committick:Old.txt,committick:New.txt,commitmessage:Second\\n\\nMore of it.,printcommit,'
		         'commitrun,gitdone,printstatus,printcommit,printgitconsole,rungit:log -1 --format=%an|%B --name-status,rungit:status --porcelain'}),
		[r'^Commit\| \[x\] Changes  2 files$', r'^Commit\|   \[x\] Old\.txt$', r'^Commit\|   \[x\] Plan\.txt  Notes$',
		 r'^Commit\| \[ \] Unversioned Files  1 file$', r'^Commit\|   \[ \] New\.txt$', r'^Commit\| Message \[\], commit disabled$',
		 r'^Commit\| \[-\] Changes  2 files$', r'^Commit\|   \[ \] Old\.txt$', r'^Commit\|   \[x\] Plan\.txt  Notes$',
		 r'^Commit\| \[x\] Unversioned Files  1 file$', r'^Commit\|   \[x\] New\.txt$', r'^Commit\| Message \[Second /  / More of it\.\], commit enabled$',
		 r'^Status line: Committed 2 files: Second$',
		 r'^Commit\| \[ \] Changes  1 file$', r'^Commit\|   \[ \] Old\.txt$', r'^Commit\| Message \[\], commit disabled$',
		 r'^Console hidden$', r'^Console\| > git add --pathspec-from-file=', r'^Console\| > git commit --file=.* --only --pathspec-from-file=',
		 r'^git\| Ann Example\|Second$', r'^git\| More of it\.$', r'^git\| A\tNew\.txt$', r'^git\| M\tNotes/Plan\.txt$', r'^git\|  D Old\.txt$'], []),
	('commit-hook-refuses', dict(MakeHook(MakeGitCopy(GIT_CHANGES), 'pre-commit', '#!/bin/sh\necho "Tabs, please." >&2\nexit 1\n'), **{
		#A hook that refuses the commit: what it said is on the status line and in the console, which is shown; the
		#message and the ticks are as they were, and the new file isn't tracked.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Commit,committick:New.txt,commitmessage:Second,commitrun,gitdone,printstatus,printcommit,printgitconsole,rungit:status --porcelain'}),
		[r'^Status line: Commit failed: Tabs, please\.$', r'^Commit\|   \[x\] New\.txt$', r'^Commit\| Message \[Second\], commit enabled$',
		 r'^Console shown$', r'^Console\| Tabs, please\.$', r'^Console\| > git rm --cached', r'^git\|  M Notes/Plan\.txt$', r'^git\| \?\? New\.txt$'], []),
	('commit-saves', dict(MakeGitCopy(), **{
		#An edit not saved is saved by Git, Commit..., so it is listed and committed; the editor's change bar goes, as
		#it is the last commit's text now.
		'OPEN': 'Tank.cpp', 'CARET': '19:1', 'TYPE': 'X',
		'DEBUG': 'command:Git.Commit,printtabs,printcommit,commitmessage:Typed,commitrun,gitdone,printstatus,printcommit,rungit:log --format=%s --name-status -1'}),
		[r'^Tabs: >Tank\.cpp$', r'^Commit\| \[x\] Changes  1 file$', r'^Commit\|   \[x\] Tank\.cpp$', r'^Status line: Committed 1 file: Typed$',
		 r'^Commit\| Message \[\], commit disabled$', r'^git\| Typed$', r'^git\| M\tTank\.cpp$'], []),
	('commit-amend', dict(MakeGitCopy(GIT_CHANGES), **{
		#Amend puts the last commit's message in the box and, cleared, takes it out again.  With nothing ticked it changes
		#the message alone.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Commit,committick:Changes,commitamend,printcommit,commitamend,printcommit,commitamend,commitmessage:First of all,commitrun,'
		         'gitdone,printstatus,printcommit,rungit:log --format=%s,rungit:status --porcelain'}),
		[r'^Commit\| \[ \] Changes  2 files$', r'^Commit\| Message \[First\], amend, commit enabled$', r'^Commit\| Message \[\], commit disabled$',
		 r'^Status line: Amended with 0 files: First of all$', r'^Commit\| Message \[\], commit disabled$', r'^git\| First of all$', r'^git\|  M Notes/Plan\.txt$'], [r'^git\| First$']),
	('commit-merge', dict(MakeConflictCopy('merge'), **{
		#A merge under way: a file in conflict can't be committed.  Resolved, its box stays ticked, as git commits every
		#change of a merge, and git's message is there to use.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Commit,printcommit,diskwrite:Notes/Plan.txt|one\\nboth\\nthree\\n,rungit:add Notes/Plan.txt,commitcommand:Commit.Refresh,'
		         'committick:Plan.txt,printcommit,commitrun,gitdone,printstatus,rungit:log -1 --format=%s|%p,commitcommand:Commit.Refresh,printcommit'}),
		[r"^Commit\| Message \[Merge branch 'other'\], amend disabled, commit disabled, note: Resolve the files in conflict to commit\.$",
		 r'^Commit\|   \[x\] Plan\.txt  Notes$', r"^Commit\| Message \[Merge branch 'other'\], amend disabled, commit enabled, note: Merging: git commits every change\.$",
		 r"^Status line: Committed 1 file: Merge branch 'other'$", r"^git\| Merge branch 'other'\|[0-9a-f]+ [0-9a-f]+$", r'^Commit\| Message \[\], commit disabled$'], []),
	('commit-rebase', dict(MakeConflictCopy('rebase'), **{
		#While a rebase is under way Commit can't be used: its Continue commits.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'diskwrite:Notes/Plan.txt|one\\nboth\\nthree\\n,rungit:add Notes/Plan.txt,command:Git.Commit,commitmessage:Mine,printcommit,commitrun'}),
		[r'^Commit\| Message \[Mine\], amend disabled, commit disabled, note: Rebasing: Git, Continue commits what is resolved\.$', r"^Commit: can't$"], []),
	('conflicts', dict(OpenIn(MakeConflictCopy('merge', True), 'Notes/Plan.txt'), **{
		#A merge that stopped: the branch label says so and Continue waits.  In the dialog one file is taken from here, and
		#one is opened in the merge tool, which is cancelled, so it stays in conflict; its markers edited out by hand, Mark
		#Resolved asks about them until they are gone; the last is deleted as the other branch deleted it, which closes
		#the dialog.  Then the merge goes on.
		'DIALOG_ANSWER': 'Close|Close|Cancel|Close|Cancel', 'DIALOG_KEYS': '|tab,tab,tab,space|tab,tab,tab,tab,tab,space|||tab,tab,tab,tab,space',
		'DEBUG': 'gitread,printgit,printmenus,command:Git.ResolveConflicts,answered:1,command:Git.ResolveConflicts,answered:2,command:Git.ResolveConflicts,answered:4,'
		         'printtabs,'
		         'command:Git.MarkResolved,answered:5,rungit:diff --name-only --diff-filter=U,diskwrite:Notes/Plan.txt|one\\nboth\\nthree\\n,waitexternal,'
		         'command:Git.MarkResolved,wait:200,gitdone,printstatus,command:Git.ResolveConflicts,wait:200,gitdone,printstatus,rungit:status --porcelain,command:Git.Continue,'
		         'gitdone,printstatus,printgit,rungit:log -1 --format=%s,printdisklines:New.txt'}),
		[r'^Git: branch \[Git: main \(Merging\)\]', r'^Menu Git: .*Resolve Conflicts\.\.\., Mark Resolved, Continue\(disabled\), Abort\.\.\., ',
		 r'^Conflicts\| Merging into main\.  Yours is main, theirs is what is being merged into it\.$', r'^Conflicts\| > New\.txt \| Added \| Added$',
		 r'^Conflicts\|   Plan\.txt  Notes \| Modified \| Modified$', r'^Conflicts\|   Old\.txt \| Modified \| Deleted$', r'^Conflicts\| Accept enabled, Merge enabled$',
		 r'^Dialog \[Conflicts\] answered Close$', r'^Conflicts\| > Plan\.txt  Notes \| Modified \| Modified$', r'^Merge\| Merge Revisions for Notes/Plan\.txt$',
		 r'^Merge\| \[main\] \[Result\] \[other\]$', r'^Merge\| 1 conflict, untouched$', r'^Dialog \[Merge Revisions for Notes/Plan\.txt\] answered Cancel$',
		 r'^Tabs: .*>Plan\.txt', r'^Dialog \[Mark Resolved\] answered Cancel$',
		 r'^git\| Notes/Plan\.txt$', r'^Status line: Resolved\.  1 file is still in conflict\.$', r'^Status line: Every conflict is resolved\.  Git, Continue goes on with the merge\.$',
		 r'^git\| M  Notes/Plan\.txt$', r'^git\| D  Old\.txt$', r'^Status line: Continue merge: done\.$', r'^Git: branch \[Git: main\]', r"^git\| Merge branch 'other'$", r'^1\|ours$'],
		[r'^git\| .*New\.txt']),
	('merge-tool', dict(OpenIn(MakeMergeCopy('merge'), 'Notes/Merge.txt'), **{
		#The merge tool, opened by the Conflicts dialog's Merge... on a file with a change from each side and a conflict
		#between them: a change taken, the conflict's two sides taken one after the other, both kept, and the rest
		#applied.  Apply Changes writes the result and marks the file resolved; it was the last, so the dialog closes.  The
		#file's tab in the editor is read again.
		'DIALOG_ANSWER': 'OK', 'DIALOG_KEYS': 'tab,tab,tab,tab,tab,space|merge:take:0:left,merge:take:1:left,merge:take:1:right,merge:applyall',
		'DEBUG': 'gitread,command:Git.ResolveConflicts,wait:200,gitdone,printstatus,rungit:status --porcelain,printdisklines:Notes/Merge.txt,edit:printline:6'}),
		[r'^Conflicts\| > Merge\.txt  Notes \| Modified \| Modified$', r'^Merge step take:0:left: done$', r'^Merge step take:1:right: done$', r'^Merge step applyall: done$',
		 r'^Merge\| Merge Revisions for Notes/Merge\.txt$', r'^Merge\| \[main\] \[Result\] \[other\]$',
		 r'^Merge\|   change base 1-2; left 1-2 modified taken; right 1-2 unchanged; result 1-2$',
		 r'^Merge\|   conflict base 4-5; left 4-5 modified taken; right 4-5 modified taken; result 4-6$',
		 r'^Merge\|   change base 7-8; left 7-8 unchanged; right 7-8 modified taken; result 8-9$', r'^Merge\| No changes left, touched$',
		 r'^Dialog \[Merge Revisions for Notes/Merge\.txt\] answered OK$', r'^Status line: Every conflict is resolved\.  Git, Continue goes on with the merge\.$',
		 r'^git\| M  Notes/Merge\.txt$', r'^2\|two ours$', r'^5\|five ours$', r'^6\|five theirs$', r'^9\|eight theirs$', r'^10 lines$', r'^Line 6: \[five theirs\]$'],
		[r'^Dialog \[Apply Changes\]', r'^Dialog \[Conflicts\] answered']),
	('merge-tool-asks', dict(MakeMergeCopy('merge'), **{
		#What the tool asks before it closes, each only when something would be lost.  Apply Changes with changes still
		#waiting, not gone on with: the tool is there again as it was.  Cancel after the result was typed into, not gone on
		#with either.  Then Accept Right, which loses the work in the result: the file is the other branch's, whole.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK|Cancel|Cancel|Cancel|Accept Right|OK', 'DIALOG_KEYS': 'tab,tab,tab,tab,tab,space|merge:take:0:left,merge:type:0:typed ',
		'DEBUG': 'gitread,command:Git.ResolveConflicts,wait:200,gitdone,printstatus,rungit:status --porcelain,printdisklines:Notes/Merge.txt'}),
		[r'^Merge step type:0:typed : done$', r'^Merge\|   change base 1-2; left 1-2 modified taken; right 1-2 unchanged; result 1-2$', r'^Merge\| 1 change, 1 conflict, touched$',
		 r'^Dialog \[Merge Revisions for Notes/Merge\.txt\] answered OK$', r'^Dialog \[Apply Changes\] answered Cancel$', r'^Merge\| 1 change, 1 conflict, touched$',
		 r'^Dialog \[Merge Revisions for Notes/Merge\.txt\] answered Cancel$', r'^Dialog \[Cancel Merge\] answered Cancel$', r'^Merge\| 1 change, 1 conflict, touched$',
		 r'^Dialog \[Merge Revisions for Notes/Merge\.txt\] answered Accept Right$', r'^Dialog \[Accept Right\] answered OK$',
		 r'^Status line: Every conflict is resolved\.  Git, Continue goes on with the merge\.$', r'^git\| M  Notes/Merge\.txt$', r'^1\|one$', r'^2\|two$', r'^5\|five theirs$', r'^8\|eight theirs$', r'^9 lines$'],
		[r'^[0-9]+\|.*typed', r'^Dialog \[Conflicts\] answered']),
	('merge-tool-undo', dict(MakeMergeCopy('merge'), **{
		#A change taken and a side ignored, each undone: nothing has been done then, and Cancel closes the tool without
		#asking.  The file stays in conflict.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'Cancel|Close', 'DIALOG_KEYS': 'tab,tab,tab,tab,tab,space|merge:take:0:left,merge:ignore:1:right,merge:undo,merge:undo',
		'DEBUG': 'gitread,command:Git.ResolveConflicts,wait:200,gitdone,rungit:status --porcelain'}),
		[r'^Merge step ignore:1:right: done$', r'^Merge step undo: done$', r'^Merge step undo: done$',
		 r'^Merge\|   change base 1-2; left 1-2 modified waiting; right 1-2 unchanged; result 1-2$',
		 r'^Merge\|   conflict base 4-5; left 4-5 modified waiting; right 4-5 modified waiting; result 4-5$', r'^Merge\| 2 changes, 1 conflict, untouched$',
		 r'^Dialog \[Merge Revisions for Notes/Merge\.txt\] answered Cancel$', r'^Dialog \[Conflicts\] answered Close$', r'^git\| UU Notes/Merge\.txt$'],
		[r'^Dialog \[Cancel Merge\]']),
	('merge-tool-keys', dict(MakeMergeCopy('merge'), **{
		#The keys for the change at the caret, each given as the command it gives.  Shown, the carets are on the first
		#change, which the right didn't make: its key does nothing, and the left's takes it.  Next Difference puts the
		#carets on the conflict: its left is ignored and its right taken.  The caret put by hand on the right's own
		#change, that is ignored.  Nothing is left, so Apply Changes writes without asking.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK',
		'DIALOG_KEYS': 'tab,tab,tab,tab,tab,space|merge:acceptright,merge:acceptleft,merge:next,merge:ignoreleft,merge:acceptright,merge:caret:right:7,merge:ignoreright',
		'DEBUG': 'gitread,command:Git.ResolveConflicts,wait:200,gitdone,printstatus,rungit:status --porcelain,printdisklines:Notes/Merge.txt'}),
		[r'^Merge step acceptright: not done$', r'^Merge step acceptleft: done$', r'^Merge step next: done$', r'^Merge step ignoreleft: done$', r'^Merge step acceptright: done$',
		 r'^Merge step caret:right:7: done$', r'^Merge step ignoreright: done$',
		 r'^Merge\|   change base 1-2; left 1-2 modified taken; right 1-2 unchanged; result 1-2$',
		 r'^Merge\|   conflict base 4-5; left 4-5 modified ignored; right 4-5 modified taken; result 4-5$',
		 r'^Merge\|   change base 7-8; left 7-8 unchanged; right 7-8 modified ignored; result 7-8$', r'^Merge\| No changes left, touched$',
		 r'^Dialog \[Merge Revisions for Notes/Merge\.txt\] answered OK$', r'^Status line: Every conflict is resolved\.  Git, Continue goes on with the merge\.$',
		 r'^git\| M  Notes/Merge\.txt$', r'^2\|two ours$', r'^5\|five theirs$', r'^8\|eight$', r'^9 lines$'],
		[r'^Dialog \[Apply Changes\]', r'five ours', r'eight theirs']),
	('merge-tool-tips', dict(MakeMergeCopy('merge'), **{
		#The pointer resting on the conflict's chevron on the left divider (its fourth mark): the tool's window shows
		#the mark's tool tip.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'Cancel|Close', 'DIALOG_KEYS': 'tab,tab,tab,tab,tab,space|merge:tip:left:3',
		'DEBUG': 'gitread,command:Git.ResolveConflicts,wait:200,gitdone'}),
		[r'^Merge step tip:left:3: done$', r'^Merge\| 2 changes, 1 conflict, untouched$', r'^Merge\| Tip: Accept \(Control\+Click: Resolve Using Left\)$'], []),
	('merge-tool-rebase', dict(MakeMergeCopy('rebase', '\r\n'), **{
		#In a rebase the left is the commit being moved, the user's own, and the right what it is moved onto.  The file's
		#lines end with carriage returns and line feeds: the result is written with them.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK', 'DIALOG_KEYS': 'tab,tab,tab,tab,tab,space|merge:using:1:left,merge:applyall,merge:type:0:typed ',
		'DEBUG': 'gitread,command:Git.ResolveConflicts,wait:200,gitdone,printstatus,rungit:status --porcelain,printdiskfile:Notes/Merge.txt,rungit:ls-files --eol Notes/Merge.txt'}),
		[r'^Merge\| \[Rebasing [0-9a-f]{8} Ours from main\] \[Result\] \[Already rebased commits and commits from other\]$',
		 r'^Merge\|   change base 1-2; left 1-2 modified taken; right 1-2 unchanged; result ',
		 r'^Merge\|   conflict base 4-5; left 4-5 modified taken; right 4-5 modified ignored; result ', r'^Merge\| No changes left, touched$',
		 r'^Status line: Every conflict is resolved\.  Git, Continue goes on with the rebase\.$', r'^git\| M  Notes/Merge\.txt$',
		 r'^typed one', r'two ours', r'five ours', r'eight theirs', r'^git\| i/crlf +w/crlf '], [r'five theirs', r'w/mixed', r'w/lf']),
	('merge-tool-unstash', dict(MakeUnstashCopy(), **{
		#A stash put back in conflict: the left is what was stashed, the right the branch.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'Cancel|Close', 'DIALOG_KEYS': 'tab,tab,tab,tab,tab,space|',
		'DEBUG': 'gitread,command:Git.ResolveConflicts,wait:200,gitdone'}),
		[r'^Merge\| Merge Revisions for Notes/Plan\.txt$', r'^Merge\| \[Stashed changes\] \[Result\] \[main\]$',
		 r'^Merge\|   conflict base 1-2; left 1-2 modified waiting; right 1-2 modified waiting; result 1-2$', r'^Merge\| 1 conflict, untouched$'], []),
	('conflicts-rebase', dict(MakeConflictCopy('rebase'), **{
		#In a rebase what git calls theirs is the user's own, so Yours is it.  Then the next is abandoned, once asked.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'Cancel|OK', 'DIALOG_KEYS': 'tab,tab,tab,space||',
		'DEBUG': 'gitread,printgit,command:Git.ResolveConflicts,wait:200,gitdone,printdisklines:Notes/Plan.txt,command:Git.Abort,answered:1,printgit,command:Git.Abort,answered:2,'
		         'gitdone,printstatus,printgit,printdisklines:Notes/Plan.txt,rungit:status --porcelain'}),
		[r'^Git: branch \[Git: main \(Rebasing\)\]', r'^2\|ours$', r'^Dialog \[Abort rebase\] answered Cancel$', r'^Git: branch \[Git: main \(Rebasing\)\]',
		 r'^Dialog \[Abort rebase\] answered OK$', r'^Status line: Abort rebase: done\.$', r'^Git: branch \[Git: main\]', r'^2\|ours$'], [r'^git\| ']),
	('conflicts-unstash', dict(MakeUnstashCopy(), **{
		#A stash of the user's own put back in conflict: Yours is what was stashed, there is nothing to abort or go on
		#with, and the stash stays in git's list.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'Close', 'DIALOG_KEYS': '|tab,tab,tab,space',
		'DEBUG': 'gitread,printgit,command:Git.ResolveConflicts,answered:1,command:Git.ResolveConflicts,wait:200,gitdone,printstatus,printmenus,printdisklines:Notes/Plan.txt,rungit:stash list'}),
		[r'^Git: branch \[Git: main\]', r'^Conflicts\| Unstashing\.  Yours is the changes that were stashed, theirs is main as it was committed\.$',
		 r"^Conflicts\| The stash is still in git's list, and stays there: it isn't one the IDE made\.$", r'^Status line: Every conflict is resolved\.$',
		 r'^Menu Git: .*Resolve Conflicts\.\.\.\(disabled\), Mark Resolved\(disabled\), Continue\(disabled\), Abort\.\.\.\(disabled\), ', r'^2\|stashed$', r'^git\| .*Mine$'], []),
	('branches', dict(MakeBranchesCopy(), **{
		#The branches popup: the local branches and the remote's, how far main is from its upstream, and each kind's menu.
		#A remote's branch is checked out as a local one that follows it; then main again, which is in Recent.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,printgit,command:Git.Branches,printbranches,branchselect:other,printbranches,branchselect:main,printbranches,branchselect:origin/topic,printbranches,'
		         'branchmenu:Checkout,wait:200,gitdone,printgit,printstatus,printbranches,rungit:rev-parse --abbrev-ref topic@{upstream},command:Git.Branches,printbranches,'
		         'branchselect:main,branchmenu:Checkout,wait:200,gitdone,printgit,command:Git.Branches,branchselect:other,branchmenu:Merge into Current,wait:200,gitdone,printstatus,'
		         'printgitconsole,rungit:log -1 --format=%s'}),
		[r'^Git: branch \[Git: main\]', r'^Branches: Branches of Definitions$', r'^Branches\|   New Branch\.\.\. \| $', r'^Branches\| \[Local\]$',
		 r'^Branches\|   main \| current, origin/main, 1 to push, 1 to pull$', r'^Branches\|   other \| $', r'^Branches\| \[Remote\]$', r'^Branches\|   origin/main \| $',
		 r'^Branches\|   origin/topic \| $', r'^Branches menu: Checkout, New Branch from This\.\.\., Merge into Current, Push\.\.\., Rename\.\.\., Delete$',
		 r'^Branches menu: New Branch from This\.\.\., Push\.\.\., Rename\.\.\.$', r'^Branches menu: Checkout, New Branch from This\.\.\., Merge into Current$', r'^Git: branch \[Git: topic\]',
		 r'^Status line: Checked out topic\.$', r'^Branches: closed$', r'^git\| origin/topic$', r'^Branches\| \[Recent\]$', r'^Branches\|   main \| origin/main, 1 to push, 1 to pull$',
		 r'^Branches\|   topic \| current, origin/topic$', r'^Git: branch \[Git: main\]', r'^Status line: Merged other into main\.$', r"^git\| Merge branch 'other'$"],
		[r'^Branches\| \[Other']),
	('branches-made', dict(MakeBranchesCopy(), **{
		#New Branch... asks a name git allows and no branch has; one made from another without being checked out; renamed;
		#and deleted, once it has been said that its commits would be lost.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK|OK|OK|Cancel|OK',
		'DIALOG_KEYS': 'type:a b,enter,type:x,backspace,backspace,backspace,backspace,type:other,enter,type:2|type:made,tab,space|type:renamed|',
		'DEBUG': 'gitread,command:Git.Branches,branchselect:New Branch...,wait:300,gitdone,printgit,command:Git.Branches,branchselect:origin/topic,branchmenu:New Branch from This...,'
		         'wait:300,gitdone,printstatus,printgit,command:Git.Branches,branchselect:made,branchmenu:Rename...,wait:300,gitdone,printstatus,rungit:branch --format=%(refname:short),'
		         'command:Git.Branches,branchselect:renamed,branchmenu:Delete,wait:300,gitdone,rungit:branch --list renamed,'
		         'command:Git.Branches,branchselect:renamed,branchmenu:Delete,wait:300,gitdone,printstatus,rungit:branch --format=%(refname:short)'}),
		[r'^Dialog \[New Branch\] answered OK$', r'^Git: branch \[Git: other2\]', r'^Dialog \[New Branch\] answered OK$', r'^Status line: New Branch: made\.$', r'^Git: branch \[Git: other2\]',
		 r'^Dialog \[Rename Branch\] answered OK$', r'^Status line: Rename Branch: renamed\.$', r'^git\| other2$', r'^git\| renamed$', r'^Dialog \[Delete Branch\] answered', r'^git\|   renamed$',
		 r'^Dialog \[Delete Branch\] answered', r'^Status line: Deleted branch renamed\.$', r'^git\| other2$'], []),
	('branches-smart', dict(MakeBranchesCopy({'Notes/Plan.txt': 'one\ntwo\nthree\nfour\n'}), **{
		#A checkout over uncommitted changes asks: not done, then smart, which brings them along, then by force, which
		#loses them.  A merge that way conflicts with its own changes to put back after, and opens the Conflicts dialog.
		'OPEN': 'Notes/Plan.txt', 'DIALOG_ANSWER': "Don't Checkout|OK|Force Checkout|OK|Close",
		'DEBUG': 'gitread,command:Git.Branches,branchselect:other,branchmenu:Checkout,answered:1,printgit,command:Git.Branches,branchselect:other,branchmenu:Checkout,answered:2,wait:200,'
		         'gitdone,wait:300,printgit,printdisklines:Notes/Plan.txt,rungit:stash list,command:Git.Branches,branchselect:main,branchmenu:Checkout,answered:3,wait:200,gitdone,'
		         'wait:300,printgit,printdisklines:Notes/Plan.txt,diskwrite:Notes/Plan.txt|one\\nmine\\nthree\\n,waitexternal,command:Git.Branches,branchselect:other,'
		         'branchmenu:Merge into Current,answered:4,wait:200,gitdone,answered:5,printgit,rungit:log -1 --format=%s,rungit:stash list'}),
		[r"^Dialog \[Checkout\] answered Don't Checkout$", r'^Git: branch \[Git: main\]', r'^Dialog \[Checkout\] answered OK$', r'^Git: branch \[Git: other\]', r'^2\|theirs$', r'^4\|four$',
		 r'^Dialog \[Checkout\] answered Force Checkout$', r'^Git: branch \[Git: main\]', r'^2\|two$', r'^3 lines$', r'^Dialog \[Merge\] answered OK$',
		 r'^Conflicts\| Unstashing\.  ', r'^Conflicts\| The stash is kept until every file is resolved\.$', r'^Dialog \[Conflicts\] answered Close$', r'^Git: branch \[Git: main\]',
		 r"^git\| Merge branch 'other'$", r'^git\| stash@\{0\}: On main: HCP65 IDE: changes before merging other$'], []),
	('branches-untracked', dict(MakeBranchesCopy({'Extra.txt': 'mine\n'}), **{
		#One refused for an untracked file, which a stash doesn't help, isn't asked about: the file is named.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Branches,branchselect:other,branchmenu:Checkout,wait:200,gitdone,printstatus,printgitconsole,printgit'}),
		[r"^Status line: Checkout refused: Extra\.txt isn't in git here, and would be overwritten\.  Move or delete it first\.$", r'^Console shown$', r'^Git: branch \[Git: main\]'], []),
	('git-log-branches', dict(MakeHistoryCopy(), **{
		#The log's menu makes a branch at a commit, and checks a commit out.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK', 'DIALOG_KEYS': 'type:old,tab,space',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:Second,logcommand:Log.NewBranch,answered:1,wait:200,gitdone,rungit:log -1 --format=%s old,printgit,'
		         'logselect:Topic,logcommand:Log.Checkout,wait:200,gitdone,printgit,rungit:log -1 --format=%s'}),
		[r'^git\| Second \[part\]$', r'^Git: branch \[Git: main\]', r'^Git: branch \[Git: [0-9a-f]{7}\]', r'^git\| Topic$'], []),
	('git-fetch', dict(AddSecondRepository(PushOthers(PushOthers(MakeBranchesCopy(), {'News.txt': 'news\n'}), {'Late.txt': 'late\n'}, 'late')), **{
		#Fetch goes over every repository, passing by one with no remote, and the log and the branches have what came.
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,printlog,command:Git.Fetch,wait:200,gitdone,printstatus,wait:200,gitdone,printlog,'
		         'command:Git.Branches,printbranches'}),
		[r'^Status line: Fetched Definitions \(2 commits to pull\)\.  Passed by: Second \(it has no remote\)\.$', r'^Log.* News', r'^Branches\|   main \| current, origin/main, 1 to push, 2 to pull$',
		 r'^Branches\|   origin/late \| $', r'^Branches\| \[Other repositories\]$', r'^Branches\|   Second \| main$'], []),
	('git-update', dict(PushOthers(MakeBranchesCopy({'Notes/Plan.txt': 'one\ntwo\nthree\nfour\n'}), {'News.txt': 'news\n'}), **{
		#Update Project asks merge or rebase, and keeps it; the open file's uncommitted line is brought along, and nothing
		#is left stashed.  Again, there is nothing to take, and it doesn't ask.
		'OPEN': 'Notes/Plan.txt', 'SETTINGS': MakeSettingsFile(), 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'gitread,command:Git.Update,answered:1,wait:200,gitdone,printstatus,printsettings,rungit:log -1 --format=%s,rungit:stash list,rungit:status --short,'
		         'command:Git.Update,wait:200,gitdone,printstatus'}),
		[r'^Dialog \[Update Project\] answered OK$', r'^Status line: Updated Definitions \(2 commits, 2 files\)\.$', r'<Git Update="Merge"/>', r"^git\| Merge remote-tracking branch 'origin/main'$",
		 r'^git\|  M Notes/Plan\.txt$', r'^Status line: Already up to date: Definitions\.$'], [r'^git\| stash@']),
	('git-update-rebase', dict(MakeBranchesCopy(), **{
		#Chosen on Settings' Git page, it rebases without asking: the branch's own commit is on top.
		'OPEN': 'Tank.cpp', 'SETTINGS': MakeSettingsFile(), 'GIT_EDITS': 'update:Rebase', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'gitread,clickmenu:File/Settings...,answered:1,printsettings,command:Git.Update,wait:200,gitdone,printstatus,rungit:log -3 --format=%s'}),
		[r'^Dialog \[Settings\] answered OK$', r'<Git Update="Rebase"/>', r'^Status line: Updated Definitions \(1 commit, 1 file\)\.$', r'^git\| Main$', r'^git\| Remote$', r'^git\| First$'],
		[r'^Dialog \[Update Project\]']),
	('git-update-conflict', dict(PushOthers(MakeBranchesCopy({'Tank.cpp': '//Mine\n'}), {'Mine.txt': 'theirs\n'}), **{
		#One that stops with a conflict opens the Conflicts dialog; the changes put aside come back once it is aborted.
		#While it is under way the repository is passed by.
		'OPEN': 'Main.cpp', 'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Git Update="Merge"/>\n</Settings>\n'), 'DIALOG_ANSWER': 'Close|OK',
		'DEBUG': 'gitread,command:Git.Update,wait:200,gitdone,answered:1,printstatus,printgit,rungit:stash list,command:Git.Update,printstatus,command:Git.Abort,answered:2,wait:200,'
		         'gitdone,printgit,rungit:stash list,rungit:status --short'}),
		[r'^Conflicts\| > Mine\.txt \| Added \| Added$', r'^Dialog \[Conflicts\] answered Close$', r'^Status line: Stopped with conflicts: Definitions\.$', r'^Git: branch \[Git: main \(Merging\)\]',
		 r'^git\| stash@\{0\}: On main: HCP65 IDE: changes before updating$', r'^Status line: Passed by: Definitions \(a merge is under way\)\.$', r'^Git: branch \[Git: main\]', r'^git\|  M Tank\.cpp$'],
		[]),
	('git-update-none', dict(AddSecondRepository(MakeBranchesCopy()), **{
		#A branch without an upstream, and none checked out: each is said.
		'SETTINGS': MakeSettingsFile('<?xml version="1.0" encoding="UTF-8"?>\n<Settings>\n  <Git Update="Merge"/>\n</Settings>\n'),
		'DEBUG': 'gitread,rungit:checkout -q --detach,gitread,command:Git.Update,wait:200,gitdone,printstatus'}),
		[r'^Status line: Passed by: Definitions \(no branch is checked out\) and Second \(its branch has no upstream\)\.$'], []),
	('git-pull', dict(MakeBranchesCopy(), **{
		#Pull offers the repositories with a remote, and the branch the current one follows.  Only if it has no commits
		#of its own fails here, and git says why; by a rebase it does.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK|OK', 'DIALOG_KEYS': 'tab,tab,tab,space|tab,tab,space,tab,space,tab,tab,tab,tab,tab,space',
		'DEBUG': 'gitread,command:Git.Pull,answered:1,wait:200,gitdone,rungit:log -2 --format=%s,command:Git.Pull,answered:2,wait:200,gitdone,printstatus,rungit:log -2 --format=%s'}),
		[r'^Dialog \[Pull\] answered OK$', r'^Status line: Pulled into Definitions \(1 commit, 1 file\)\.$', r'^git\| Main$', r'^git\| Remote$'], []),
	('git-push', dict(AddSecondRepository(MakeBranchesCopy()), **{
		#The commits origin's main hasn't, ticked; a repository with no remote can't be.  Pushed, there are none.  By
		#force is offered for main as for any branch, while something is ticked.
		'DIALOG_ANSWER': 'OK|Cancel',
		'DEBUG': 'gitread,rungit:rebase -q origin/main,command:Git.Push,answered:1,wait:200,gitdone,printstatus,rungit:log -2 --format=%s origin/main,rungit:-C ../Remote.git log -1 --format=%s,'
		         'command:Git.Push,answered:2,printstatus'}),
		[r'^Push\| > \[x\] Definitions: main -> origin/main, 1 commit$', r'^Push\|     [0-9a-f]{8}  Main$', r'^Push\|   Second: it has no remote$', r'^Push\| main follows origin/main\.$',
		 r'^Push\| Push enabled, Force Push enabled$', r'^Dialog \[Push Commits\] answered OK$', r'^Status line: Pushed Definitions \(1 commit to origin/main\)\.$', r'^git\| Main$', r'^git\| Remote$',
		 r'^git\| Main$', r'^Push\| > \[ \] Definitions: main -> origin/main, nothing to push$', r'^Push\| Push disabled, Force Push disabled$', r'^Dialog \[Push Commits\] answered Cancel$'], []),
	('git-push-rejected', dict(MakeBranchesCopy({'Tank.cpp': '//Mine\n'}), **{
		#The remote has a commit main hasn't: not pushed, then merged and pushed, the uncommitted change kept.
		'OPEN': 'Main.cpp', 'DIALOG_ANSWER': 'OK|Cancel|OK|OK',
		'DEBUG': 'gitread,command:Git.Push,answered:1,wait:200,gitdone,answered:2,printstatus,command:Git.Push,answered:3,wait:200,gitdone,answered:4,wait:300,gitdone,wait:100,gitdone,printstatus,'
		         'rungit:-C ../Remote.git log -1 --format=%s,rungit:status --short'}),
		[r'^Dialog \[Push Commits\] answered OK$', r'^Dialog \[Push Rejected\] answered Cancel$', r'^Status line: Not pushed: Definitions\.$', r'^Dialog \[Push Rejected\] answered OK$',
		 r'^Status line: Pushed Definitions \(1 commit to origin/main\)\.$', r"^git\| Merge remote-tracking branch 'origin/main'$", r'^git\|  M Tank\.cpp$'], []),
	('git-push-new', dict(MakeBranchesCopy(), **{
		#A branch that follows none, from its menu in the branches: under a name typed, one git allows, which it then
		#follows.  Amended, it takes a forced push, asked about first.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK|Force Push|OK', 'DIALOG_KEYS': 'tab,tab,type:x y,enter,backspace,backspace,type:/z||',
		'DEBUG': 'gitread,command:Git.Branches,branchselect:other,branchmenu:Push...,answered:1,wait:200,gitdone,printstatus,rungit:rev-parse --abbrev-ref other@{upstream},'
		         'rungit:switch -q other,rungit:commit -q --amend -m Again,gitread,command:Git.Push,answered:2,answered:3,wait:200,gitdone,printstatus,rungit:-C ../Remote.git log -1 --format=%s otherx/z'}),
		[r'^Push\| > \[x\] Definitions: other -> origin/otherx/z \(new\), 1 commit$', r'^Push\| Push other to: \[origin\] \[otherx/z\]$', r'^Dialog \[Push Commits\] answered OK$',
		 r'^Status line: Pushed Definitions \(1 commit to origin/otherx/z\)\.$', r'^git\| origin/otherx/z$', r'^Push\| > \[x\] Definitions: other -> origin/otherx/z, 1 commit$',
		 r'^Push\| Push enabled, Force Push enabled$', r'^Dialog \[Force Push\] answered OK$', r'^Status line: Pushed Definitions', r'^git\| Again$'], []),
	('git-commit-push', dict(MakeBranchesCopy({'Tank.cpp': '//Mine\n'}), **{
		#The Commit window's Commit and Push... commits, then shows the Push dialog with what it made in it.
		'OPEN': 'Main.cpp', 'DIALOG_ANSWER': 'Cancel',
		'DEBUG': 'gitread,command:Git.Commit,commitmessage:Third,commitpush,gitdone,answered:1,printcommit'}),
		[r'^Status: Committed 1 file: Third$', r'^Push\| > \[x\] Definitions: main -> origin/main, 2 commits$', r'^Push\|     [0-9a-f]{8}  Third$', r'^Push\|     [0-9a-f]{8}  Main$',
		 r'^Dialog \[Push Commits\] answered Cancel$', r'^Commit\| Message \[\], commit disabled$'], []),
	('git-log-cherry-pick', dict(MakeBranchesCopy({'Notes/Plan.txt': 'one\ntwo\nthree\nfour\n'}), **{
		#A commit of another branch picked onto main, its file's uncommitted line stashed and put back; again there is
		#nothing to pick.  Then it is reverted.
		'OPEN': 'Notes/Plan.txt', 'DIALOG_ANSWER': 'Cancel|OK|OK',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:Theirs,logcommand:Log.CherryPick,answered:1,gitdone,logcommand:Log.CherryPick,answered:2,wait:200,gitdone,printstatus,'
		         'rungit:log -2 --format=%s,printdisklines:Notes/Plan.txt,rungit:stash list,rungit:checkout -q Notes/Plan.txt,wait:200,gitdone,logselect:Topic,'
		         'logcommand:Log.CherryPick,wait:200,gitdone,printstatus,wait:200,gitdone,logselect:Topic,logcommand:Log.CherryPick,wait:200,gitdone,printstatus,wait:200,gitdone,logselect:Topic,'
		         'logcommand:Log.Revert,wait:200,gitdone,printstatus,rungit:log -3 --format=%s'}),
		[r'^Dialog \[Cherry-pick\] answered Cancel$', r'^Dialog \[Cherry-pick\] answered OK$', r'^Status line: Cherry-picked: Theirs$', r'^git\| Theirs$', r'^git\| Main$', r'^2\|theirs$', r'^4\|four$',
		 r'^Status line: Cherry-picked: Topic$', r'^Status line: There was nothing to cherry-pick: the branch has these changes already\.$', r'^Status line: Reverted: Topic$',
		 r'^git\| Revert "Topic"$', r'^git\| Topic$', r'^git\| Theirs$'], [r'^git\| stash@']),
	('git-log-cherry-pick-conflict', dict(MakeBranchesCopy(), **{
		#One that conflicts opens the Conflicts dialog, and Abort takes it back.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'Close|OK',
		'DEBUG': 'gitread,diskwrite:Notes/Plan.txt|mine\\n,rungit:commit -q -a -m Mine,command:Git.ShowLog,gitdone,logselect:Theirs,logcommand:Log.CherryPick,wait:200,gitdone,answered:1,printgit,'
		         'command:Git.Abort,answered:2,wait:200,gitdone,printgit,rungit:log -1 --format=%s'}),
		[r'^Conflicts\| > Plan\.txt  Notes \| ', r'^Dialog \[Conflicts\] answered Close$', r'^Git: branch \[Git: main \(Cherry-picking\)\]', r'^Git: branch \[Git: main\]', r'^git\| Mine$'], []),
	('git-log-cherry-pick-untracked', dict(MakeBranchesCopy({'Extra.txt': 'mine\n'}), **{
		#One refused for an untracked file isn't asked about: the file is named, as a checkout's is.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:Theirs,logcommand:Log.CherryPick,wait:200,gitdone,printstatus,printgit'}),
		[r"^Status line: Cherry-pick refused: Extra\.txt isn't in git here, and would be overwritten\.  Move or delete it first\.$", r'^Git: branch \[Git: main\]'], []),
	('git-log-undo', dict(MakeBranchesCopy({'Notes/Plan.txt': 'one\ntwo\nthree\nfour\n'}), **{
		#The last commit undone: what it added is uncommitted again, and its message is in the Commit window.  Only the
		#last can be.  Then the branch is reset to an earlier one, by default with the files left, and hard, without.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK|OK', 'DIALOG_KEYS': '|down',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:First,logcommand:Log.Undo,logselect:Main,logcommand:Log.Undo,wait:200,gitdone,printstatus,rungit:status --short,'
		         'rungit:log -1 --format=%s,printcommit,wait:200,gitdone,logselect:Theirs,logcommand:Log.Reset,answered:1,wait:200,gitdone,printstatus,rungit:status --short,wait:200,gitdone,'
		         'logselect:First,logcommand:Log.Reset,answered:2,wait:200,gitdone,printstatus,rungit:status --short,rungit:log -1 --format=%s'}),
		[r'^Status line: Undone, its changes left uncommitted: Main$', r'^git\| A  Mine\.txt$', r'^git\|  M Notes/Plan\.txt$', r'^git\| First$', r'^Commit\| Message \[Main\]',
		 r'^Dialog \[Git Reset\] answered OK$', r'^Status line: main is reset to [0-9a-f]{8}: Theirs$', r'^git\|  M Notes/Plan\.txt$', r'^git\| \?\? Mine\.txt$',
		 r'^Dialog \[Git Reset\] answered OK$', r'^Status line: main is reset to [0-9a-f]{8}: First$', r'^git\| \?\? Mine\.txt$', r'^git\| First$'], []),
	('git-log-message', dict(MakeBranchesCopy({'Tank.cpp': '//Mine\n'}), **{
		#The last commit's message, then the first's, already on origin, which makes those after it again; the
		#uncommitted change stays.  A message emptied, or left as it was, changes nothing; and only the branch's own can be.
		'OPEN': 'Main.cpp', 'DIALOG_ANSWER': 'OK|OK|OK', 'DIALOG_KEYS': 'type:The ,enter|type:The very |',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:Main,logcommand:Log.EditMessage,answered:1,wait:200,gitdone,printstatus,rungit:log -1 --format=%B,wait:200,gitdone,logselect:First,'
		         'logcommand:Log.EditMessage,answered:2,wait:200,gitdone,printstatus,rungit:log --format=%s,rungit:status --short,wait:200,gitdone,logselect:Theirs,logcommand:Log.EditMessage,'
		         'printstatus'}),
		[r'^Dialog \[Edit Commit Message\] answered OK$', r"^Status line: Changed the commit's message\.$", r'^git\| The *$', r'^git\| Main$', r'^Dialog \[Edit Commit Message\] answered OK$',
		 r"^Status line: Changed the commit's message\.$", r'^git\| The Main$', r'^git\| The very First$', r'^git\|  M Tank\.cpp$', r"^Status line: Its message can't be changed: the commit isn't on the branch checked out\.$"], []),
	('git-remote-missing', dict(MakeBranchesCopy(), **{
		#A remote that isn't there: the console shows what git said.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,rungit:remote set-url origin ../Nowhere.git,command:Git.Fetch,wait:200,gitdone,printstatus,printgitconsole'}),
		[r'^Status line: Fetch failed: ', r'^Console shown$', r'git fetch --all --prune'], [r'^Status line: Fetched']),
	('commit-follows', dict(MakeGitCopy(GIT_CHANGES), **{
		#The window follows the statuses while it is open: a file changed since is ticked if everything beside it is, and
		#an unversioned one isn't, as none beside it are.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Commit,diskwrite:Notes/Later.txt|x\\n,diskwrite:Valve.h|y\\n,commitcommand:Commit.Refresh,printcommit,'
		         'committick:Old.txt,diskwrite:Valve.cpp|z\\n,commitcommand:Commit.Refresh,printcommit'}),
		[r'^Commit\| \[x\] Changes  3 files$', r'^Commit\|   \[x\] Valve\.h$', r'^Commit\|   \[ \] Later\.txt  Notes$',
		 r'^Commit\| \[-\] Changes  4 files$', r'^Commit\|   \[ \] Valve\.cpp$'], []),
	('commit-diff', dict(MakeGitCopy(GIT_CHANGES), **{
		#A file's diff with the last commit from its row: changed, deleted (its right side is empty) and unversioned (its
		#left is); F4 opens it, but not one that is deleted.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.Commit,commitselect:Plan.txt,commitcommand:Commit.ShowDiff,printdiffs,commitselect:Old.txt,commitcommand:Commit.ShowDiff,printdiffs,'
		         'commitcommand:Commit.JumpToSource,commitselect:New.txt,commitcommand:Commit.ShowDiff,printdiffs,commitcommand:Commit.JumpToSource,printtabs,'
		         'commitselect:Changes,commitcommand:Commit.ShowDiff'}),
		[r'^Diffs: \[>Plan\.txt \(HEAD vs\. Your version\)\]$', r'^Diffs: .*\[>Old\.txt \(HEAD\) vs\. Old\.txt \(deleted\)\]$', r'^Commit: \[Commit\.JumpToSource\] disabled$',
		 r'^Diffs: .*\[>New\.txt \(HEAD vs\. Your version\)\]$', r'^Tabs: .*>New\.txt$', r'^Commit: \[Commit\.ShowDiff\] disabled$'], []),
	('commit-rollback', dict(MakeGitCopy(dict(GIT_CHANGES, **{'Tank.h': 'int giLost;\n'})), **{
		#Rollback... on the group puts every changed file back once it has been asked about, not the unversioned one, and
		#an open file is read again.  Cancelled the first time, it does nothing.
		'OPEN': 'Tank.h', 'DIALOG_ANSWER': 'Cancel|OK',
		'DEBUG': 'gitread,command:Git.Commit,commitselect:Changes,command:Git.Rollback,answered:1,printcommit,command:Git.Rollback,answered:2,gitdone,waitexternal,'
		         'printcommit,printtabs,rungit:status --porcelain,printdisklines:Notes/Plan.txt'}),
		[r'^Dialog \[Rollback Changes\] answered Cancel$', r'^Commit\| \[x\] Changes  3 files$', r'^Dialog \[Rollback Changes\] answered OK$',
		 r'^Commit\| \[ \] Unversioned Files  1 file$', r'^Tabs: >Tank\.h$', r'^git\| \?\? New\.txt$', r'^2\|two$'], [r'^git\| .*Tank']),
	('commit-rollback-editor', dict(MakeGitCopy(GIT_CHANGES), **{
		#With the keys in an editor Rollback... is for its file: what was typed is saved, asked about and put back.  A file
		#with no changes has nothing to roll back.
		'OPEN': 'Tank.cpp', 'CARET': '19:1', 'TYPE': 'X', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'edit:keys:Control+S,gitread,command:Git.Rollback,answered:1,gitdone,waitexternal,rungit:status --porcelain,command:Git.Rollback,wait:100,printmenus'}),
		[r'^Dialog \[Rollback Changes\] answered OK$', r'^git\|  M Notes/Plan\.txt$', r'^Menu Git: .*Rollback\.\.\. \[Ctrl\+Alt\+Z\]\(disabled\)'], [r'^git\| .*Tank']),
	('commit-unversioned', dict(MakeGitCopy({'New.txt': 'new\n', 'Junk.txt': 'junk\n'}), **{
		#An unversioned file's own commands: Add to Git, which moves it among the changes, ticked by no one; and Delete...,
		#which asks.  Neither is for a changed file.
		'OPEN': 'Tank.cpp', 'DIALOG_ANSWER': 'OK',
		'DEBUG': 'gitread,command:Git.Commit,commitselect:Junk.txt,commitcommand:Commit.Delete,answered:1,printcommit,commitselect:New.txt,commitcommand:Commit.AddToGit,'
		         'printcommit,commitselect:New.txt,commitcommand:Commit.AddToGit,commitcommand:Commit.Delete,rungit:status --porcelain'}),
		[r'^Dialog \[Delete\] answered OK$', r'^Commit\| \[ \] Unversioned Files  1 file$', r'^Commit\| \[ \] Changes  1 file$', r'^Commit\|   \[ \] New\.txt$',
		 r'^Commit: \[Commit\.AddToGit\] disabled$', r'^Commit: \[Commit\.Delete\] disabled$', r'^git\| A  New\.txt$'], [r'Junk\.txt$']),
	('commit-messages-kept', dict(MakeGitCopy(GIT_CHANGES), **{
		#The messages committed are kept in the workspace's user's file, a line end in one too.
		'OPEN': 'Tank.cpp', 'SAVE_LAYOUT': '1',
		'DEBUG': 'gitread,command:Git.Commit,commitmessage:One "quoted" \\\\ line\\nand more,commitrun,gitdone,waitdelay:userfile,printuserfile'}),
		[r'^User file:$', r'<CommitMessage Text="One &quot;quoted&quot; .* line\\nand more"/>'], []),
	('git-log', dict(MakeHistoryCopy(), **{
		#Show Log: every branch's commits, newest first but none before one made from it, with the names at each; the one
		#selected beside them, a merge with what it brought in.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,printlog,logselect:Merged,printlogcommit,logselect:Second,printlogcommit,logcommand:Log.CopyHash'}),
		[r'^Log\| Of Definitions\w*, the only one$', r'^Log\|   \[main\] Gone \| Ann Example \| 2026-01-05 10:00$', r'^Log\|   Merged \| Ann Example', r'^Log\|   \[v1\] Second \[part\] \| Bo Other \| 2026-01-03 10:00$',
		 r'^Log\|   \[topic\] Topic \| Ann Example \| 2025-12-01 10:00$', r'^Log\|   First \|', r'^Log\| 5 commits$', r'^Log\| Lanes 0/1 0/2 0/2 1/2 0/2$',
		 r'^Shown\| Renamed Older\.txt  renamed from Old\.txt$', r'^Shown\| Merged$', r'^Shown\| Added Extra\.txt  Notes$', r'^Shown\| Modified Plan\.txt  Notes$',
		 r'^Shown\| Its body\.$', r'^Shown\| [0-9a-f]{8}  Bo Other <bo@example\.com> on 2026-01-03 10:00$', r'^Shown\| In 1 branch: main$'], [r'^Log: ']),
	('git-log-filters', dict(MakeHistoryCopy(), **{
		#Each filter over the log: a text, as a regular expression and by case; a user; a path; a branch; and a text that
		#passes none.  The lines between the commits are only drawn for a branch.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logfilter:text=[PART],gitdone,printlog,logfilter:case,gitdone,printlog,logfilter:text=^(Gone|First),logfilter:regex,gitdone,printlog,'
		         'logfilter:text=,logfilter:user=bo,gitdone,printlog,logfilter:user=,logfilter:path=Old.txt,gitdone,printlog,logfilter:path=,logfilter:branch=topic,gitdone,printlog,'
		         'logfilter:date=Last 24 hours,gitdone,printlog'}),
		[r'^Log\|   \[v1\] Second \[part\] ', r'^Log\| 1 commit$', r'^Log\| 0 commits$', r'^Log\|   \[main\] Gone ', r'^Log\|   First ', r'^Log\| 2 commits$',
		 r'^Log\|   \[topic\] Topic ', r'^Log\|   First ', r'^Log\| 2 commits$'], [r'^Log: ', r'^Log\| Lanes 0/1( 1/2)?$']),
	('git-log-diffs', dict(MakeHistoryCopy(), **{
		#A file's diff from the commit shown: changed, added (its left side is empty), renamed (its old name on the left) and
		#deleted (its right is).  A deleted file has nothing local to compare with.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:Second,logfile:Plan.txt,logcommand:Files.ShowDiff,printdiffs,logfile:Extra.txt,logcommand:Files.ShowDiff,printdiffs,'
		         'logselect:Topic,logfile:Older.txt,logcommand:Files.ShowDiff,printdiffs,logselect:Gone,logfile:Extra.txt,logcommand:Files.ShowDiff,printdiffs,'
		         'logcommand:Files.CompareWithLocal,logselect:Second,logfile:Plan.txt,logcommand:Files.CompareWithLocal,printdiffs,logcommand:Files.JumpToSource,printtabs'}),
		[r'^Diffs: \[>Plan\.txt \([0-9a-f]{8} vs\. [0-9a-f]{8}\)\]$', r'^Diffs: .*\[>Extra\.txt \(none\) vs\. Extra\.txt \([0-9a-f]{8}\)\]$',
		 r'^Diffs: .*\[>Old\.txt \([0-9a-f]{8}\) vs\. Older\.txt \([0-9a-f]{8}\)\]$', r'^Diffs: .*\[>Extra\.txt \([0-9a-f]{8}\) vs\. Extra\.txt \(deleted\)\]$',
		 r'^Log: \[Files\.CompareWithLocal\] disabled$', r'^Diffs: .*\[>Plan\.txt \([0-9a-f]{8} vs\. Your version\)\]$', r'^Tabs: .*>Plan\.txt$'], []),
	('git-log-follows', dict(MakeHistoryCopy(), **{
		#The log is read again after a commit the IDE makes, and one made outside it, the commit selected still so.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:Merged,diskwrite:Notes/Plan.txt|x\\n,command:Git.Commit,commitcommand:Commit.Refresh,commitmessage:Inside,commitrun,gitdone,'
		         'command:Git.ShowLog,gitdone,printlog,rungit:commit -q --allow-empty -m Outside,commitcommand:Commit.Refresh,gitdone,printlog,printlogcommit'}),
		[r'^Log\|   \[main\] Inside \|', r'^Log\| > Merged \|', r'^Log\| 6 commits$', r'^Log\|   \[main\] Outside \|', r'^Log\| 7 commits$', r'^Shown\| Merged$'], [r'^Log: ']),
	('git-history', dict(MakeHistoryCopy(), **{
		#Show History: the active file's commits, by its name before a rename too, with the diff of what each did and the
		#file then against now.  One tab for each file; closing the solution closes them.  Solution Explorer's menu shows
		#the selected file's.
		'OPEN': 'Tank.cpp',
		'DEBUG': 'gitread,command:Git.ShowLog,gitdone,logselect:Topic,logfile:Older.txt,logcommand:Files.JumpToSource,command:Git.ShowHistory,gitdone,printhistory,historycommand:History.ShowDiff,printdiffs,historyselect:First,historycommand:History.ShowDiff,printdiffs,'
		         'historycommand:History.CompareWithLocal,printdiffs,command:Git.ShowLog,gitdone,logselect:Second,logfile:Plan.txt,logcommand:Files.JumpToSource,'
		         'command:Git.ShowHistory,gitdone,printhistory,edit:explorerselect:Tank.cpp,clickmenu:Explorer/Git/Show History,gitdone,printhistory,'
		         'command:File.CloseSolution,wait:200,printhistory'}),
		[r'^History\| Older\.txt$', r'^History\| > \[topic\] Topic \| Ann', r'^History\|   First \|', r'^Diffs: \[>Old\.txt \([0-9a-f]{8}\) vs\. Older\.txt \([0-9a-f]{8}\)\]$',
		 r'^Diffs: .*\[>Old\.txt \(none\) vs\. Old\.txt \([0-9a-f]{8}\)\]$', r'^Diffs: .*\[>Old\.txt \([0-9a-f]{8}\) vs\. Older\.txt\]$',
		 r'^History\| Plan\.txt$', r'^History\| > \[v1\] Second \[part\] \|', r'^History\|   First \|', r'^History\| Tank\.cpp$', r'^History\| > First \|', r'^History\| none shown$'], [r'^History: ']),
]
