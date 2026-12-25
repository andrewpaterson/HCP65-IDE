/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __IDE_EXTERNAL_CHANGES_H__
#define __IDE_EXTERNAL_CHANGES_H__
#include "BaseLib/DirectoryWatcher.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "IDEEditorTab.h"


class CIDEContent;
class CBuildWorkspaceSolution;


//Files changed outside the IDE (another program, a git checkout), noticed as IntelliJ IDEA notices them: a
//CDirectoryWatcher watches the folders of every file the IDE holds (the workspace file, the solutions, their projects,
//filters and property sheets, the projects' items and the open files) and tracks the files, and the tick takes the paths
//it says changed (WindowLib has no way for another thread to wake a window).  Activating the window compares every
//file held again, on the watcher's thread, as a backstop for what wasn't told.
//
//The IDE's own writes aren't changes from outside: the files the IDE has read into its model (the workspace's, the
//solutions', the projects' and the open files) have the stamps they had when it read or wrote them, and a path told
//changed whose stamp is still that one is passed over.  Any other file held is stamped when it is first noticed, so
//the watcher telling of one write twice is one change.
//
//An open file changed is read again at once if its tab has no edits of its own (CIDEDocuments::ReloadFromDisk), one
//undo step for all read again together; one deleted keeps its tab, its text unsaved and its name saying "(deleted)".
//One whose tab has edits of its own is asked about, as IntelliJ IDEA's File Cache Conflict asks: Load Disk Changes
//(the tab's edits are one undo step back), Keep My Changes (Save writes them over the disk's) or Show Difference (the
//disk's text against the tab's, then the question again).
//
//A solution, project, filters file or property sheet changed is read again with its solution
//(CBuildWorkspace::ReopenSolution), once no build, debugged run or analysis holds the projects.  The workspace is
//indexed again only if the projects, or what indexing takes from one (CWorkspaceIndex::DescribeProjectSettings),
//changed; otherwise the items taken out are forgotten and those put in indexed.  A project item that isn't open is
//indexed again from the disk (CIDEEditedFiles::ReindexFromDisk), once no indexing or analysis is going; past IDE_EXTERNAL_MAX_FILES at once, or a quarter of
//the units, the workspace is indexed again instead.  The status line says what was noticed and what was done.
//
//File | Reload All from Disk (Ctrl+Alt+Y, IntelliJ IDEA's) compares every file held now, as activating the window
//does, and says so if nothing had changed.
//Design page: Docs/ide/design/external-changes.md
class CIDEExternalChanges : public CIDEFeature
{
CONSTRUCTABLE(CIDEExternalChanges);
DESTRUCTABLE(CIDEExternalChanges);
protected:
	CDirectoryWatcher		mcWatcher;
	CDirectoryWatcherPaths	mcHeld;			//Every file the IDE holds, as FullPath has it.
	CDirectoryWatcherPaths	mcProjectFiles;	//Those of them the workspace is read from: its file, the solutions, projects, filters and sheets.
	CDirectoryWatcherPaths	mcFolders;		//Their folders, watched.
	CDirectoryWatcherStamps	mcStamps;		//The files read into the IDE's model, with their stamps when it read or wrote them.
	CDirectoryWatcherPaths	mcNoticed;		//Changed outside and not an open file, each once, until followed (FollowNoticed).
	size					muiUnits;		//How many of the items are compiled (.cpp and .c).
	bool					mbWaitShown;	//The status line said the projects are read again once they are let go.
	bool					mbReloadAsked;	//Reload All from Disk is comparing: the status line says if nothing changed.
	size					muiReloadNoticed;	//muiNoticed when it was asked.
	size					muiNoticed;		//How many times a path not waiting to be taken was noticed, in all (for the checks).
	bool					mbGather;		//The files held are to be gathered again at the next tick.
	bool					mbRestamp;		//And those of the model stamped again: the IDE has just read them (WorkspaceChanged).
	size					muiCompares;	//The watcher's compares when one was last asked for.
	size					muiExpected;	//muiNoticed when the script last changed a file (ExpectChange).
	CArrayChars				maszConflicts;	//Open files changed on disk whose tabs have edits of their own, to ask about.
	bool					mbAskPosted;	//AskAboutConflicts is posted.
	bool					mbHeld;			//Nothing is followed: a git command of the IDE's is changing the files (SetHeld).
	bool					mbGits;			//The compare made once it had isn't done: what changed is its, not from outside.
	Ptr<CMessageDialog>		mpConflictDialog;	//While it's shown.

public:
	void					Init(CIDEContent* pcContent);
	void					Class(void) override;
	void					Free(void) override;

	void					HeldFilesChanged(bool bRead);
	void					FileWritten(const char* szFileName);
	void					WindowActivated(void);
	void					CompareAll(void);
	void					SetHeld(bool bHeld);
	void					ReloadAllFromDisk(void);
	void					AddCommands(Ptr<CCommandSet> pCommands);
	void					AddFileItems(Ptr<CMenuContainer> pFile);
	int64					PollExternalChanges(void);

	void					ExpectChange(void);
	bool					WaitForChange(int iMilliseconds);
	bool					WaitForCompare(int iMilliseconds);
	bool					WaitUntilWatching(int iMilliseconds);
	size					NumNoticed(void) const;
	CDirectoryWatcherPaths*	GetNoticed(void);
	size					NumHeld(void);
	size					NumWatched(void);
	bool					IsWatching(void);
	void					AskAboutConflicts(void);

protected:
	void					Gather(void);
	void					GatherHeldFiles(CArrayChars* paszProjectFiles, CArrayChars* paszTabs, CArrayChars* paszItems);
	void					AddHeldFile(CArrayChars* paszDest, const char* szFileName);
	void					WatchFolders(void);
	void					StampModel(CArrayChars* paszModel);
	bool					TakeChanges(void);
	bool					IsChange(const char* szPath);
	Ptr<CIDEEditorTab>		FindChangedTab(const char* szPath);
	const char*				ChangeOpenFile(Ptr<CIDEEditorTab> pTab);
	void					QueueConflict(Ptr<CIDEEditorTab> pTab);
	void					AskAboutConflict(const char* szFileName);
	void					FollowNoticed(void);
	bool					IsHoldingProjects(void);
	void					ReloadSolutions(CArrayChars* paszProjectFiles);
	void					AddSolutionFiles(CBuildWorkspaceSolution* pcSolution, CArrayChars* paszDest);
	void					DescribeProjects(CArrayChars* paszProjects, CArrayChars* paszSettings, CDirectoryWatcherPaths* pcItems);
	void					ReindexFiles(CArrayChars* paszFiles);
	void					ShowNoticed(CArrayChars* paszNew);
};


#endif // __IDE_EXTERNAL_CHANGES_H__
