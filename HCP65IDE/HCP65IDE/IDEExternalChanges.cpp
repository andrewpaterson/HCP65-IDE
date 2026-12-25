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
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/ClassDefines.h"
#include "BuildLib/BuildWorkspace.h"
#include "VisualStudioLib/VcxItem.h"
#include "IDEContent.h"
#include "IDEExternalChanges.h"


#define IDE_EXTERNAL_POLL		250		//Milliseconds between taking what the watcher was told.
#define IDE_EXTERNAL_SLEEP		10		//And between looks while a script waits for it.
#define IDE_EXTERNAL_NAMED		3		//Most files named on the status line; past that they are counted.
#define IDE_EXTERNAL_MAX_FILES	256		//Most files not open indexed again one by one (step 0's pulls); past it the workspace is.


//////////////////////////////////////////////////////////////////////////
//
// The watcher is started; it is given folders when the workspace is read
// (HeldFilesChanged).  Where it can't be started (no notifications on
// this platform) nothing outside is noticed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcWatcher.Init();
	mcHeld.Init();
	mcProjectFiles.Init();
	mcFolders.Init();
	mcStamps.Init();
	mcNoticed.Init();
	muiNoticed = 0;
	mbGather = false;
	mbRestamp = false;
	muiCompares = 0;
	muiExpected = 0;
	maszConflicts.Init();
	mbAskPosted = false;
	mbHeld = false;
	mbGits = false;
	muiUnits = 0;
	mbWaitShown = false;
	mbReloadAsked = false;
	muiReloadNoticed = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CDirectoryWatcher, mcWatcher);
	U_Unknown(CDirectoryWatcherPaths, mcHeld);
	U_Unknown(CDirectoryWatcherPaths, mcProjectFiles);
	U_Unknown(CDirectoryWatcherPaths, mcFolders);
	U_Unknown(CDirectoryWatcherStamps, mcStamps);
	U_Unknown(CDirectoryWatcherPaths, mcNoticed);
	U_Size(muiNoticed);
	U_Bool(mbGather);
	U_Bool(mbRestamp);
	U_Size(muiCompares);
	U_Size(muiExpected);
	U_Unknown(CArrayChars, maszConflicts);
	U_Bool(mbAskPosted);
	U_Bool(mbHeld);
	U_Bool(mbGits);
	M_Pointer(mpConflictDialog);
	U_Size(muiUnits);
	U_Bool(mbWaitShown);
	U_Bool(mbReloadAsked);
	U_Size(muiReloadNoticed);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running: the
// watcher's thread is stopped here.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::Free(void)
{
	mcWatcher.Kill();
	maszConflicts.Kill();
	mcNoticed.Kill();
	mcStamps.Kill();
	mcFolders.Kill();
	mcProjectFiles.Kill();
	mcHeld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The files the IDE holds changed (a solution read or closed, a tab
// opened or closed): they are gathered again at the next tick.  bRead:
// the IDE has just read the workspace's files again (WorkspaceChanged),
// so their stamps are taken again, its own writes to them among them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::HeldFilesChanged(bool bRead)
{
	mbGather = true;
	mbRestamp = mbRestamp || bRead;
	if (mpcContent->GetWindow().IsNotNull())
	{
		mpcContent->GetWindow()->RequestTick(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE wrote szFileName (Save, or the .inspections file): one it holds
// has the stamp it has now, a project's item that had none given one, so
// the watcher telling of the write isn't a change.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::FileWritten(const char* szFileName)
{
	CChars		szPath;
	CFileUtil	cFileUtil;
	SFileStamp*	psStamp;

	szPath.Init(szFileName);
	cFileUtil.FullPath(&szPath);
	psStamp = mcStamps.Get(szPath.Text());
	if (psStamp)
	{
		ReadFileStamp(szPath.Text(), psStamp);
	}
	else if (mcHeld.HasKey(szPath.Text()))
	{
		ReadFileStamp(szPath.Text(), mcStamps.Put(szPath.Text()));
	}
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ IDEA's "when switching to the IDE window": every file held is
// compared again, for what the watcher wasn't told.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::WindowActivated(void)
{
	CompareAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Every file held is compared again on the watcher's thread; what
// differs is taken at a tick, as the changes the watcher is told are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::CompareAll(void)
{
	if (!mcWatcher.IsRunning())
	{
		return;
	}
	if (mbGather)
	{
		Gather();
	}
	muiCompares = mcWatcher.NumCompares();
	mcWatcher.CompareTracked();
	if (mpcContent->GetWindow().IsNotNull())
	{
		mpcContent->GetWindow()->RequestTick(IDE_EXTERNAL_POLL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// While held nothing that changes on the disk is followed: a git command
// of the IDE's is writing the work tree, and is followed once, whole,
// when it has (CIDEGitCommands).  Let go, every file held is compared;
// the status line, which says how the command went, isn't given the
// files that turn out to have changed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::SetHeld(bool bHeld)
{
	if (mbHeld == bHeld)
	{
		return;
	}
	mbHeld = bHeld;
	if (!mbHeld)
	{
		CompareAll();
		mbGits = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tick's: the files held gathered again if they changed, and what the
// watcher was told taken.  Returns the milliseconds until it next needs
// a tick, -1 for none (nothing is watched).
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEExternalChanges::PollExternalChanges(void)
{
	bool	bCompared;

	if (!mcWatcher.IsRunning())
	{
		return -1;
	}
	if (mbHeld)
	{
		return IDE_EXTERNAL_POLL;
	}
	if (mbGather)
	{
		Gather();
	}
	bCompared = mcWatcher.NumCompares() > muiCompares;
	TakeChanges();
	if (bCompared)
	{
		mbGits = false;
	}
	if (mbReloadAsked && (mcWatcher.NumCompares() > muiCompares))
	{
		//The compare Reload All from Disk asked for is done, and what it found taken.
		mbReloadAsked = false;
		if (muiNoticed == muiReloadNoticed)
		{
			mpcContent->ShowStatus("Reload All from Disk: no file had changed outside the IDE.");
		}
	}
	return (mcHeld.NumElements() > 0) ? IDE_EXTERNAL_POLL : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// File | Reload All from Disk: every file held compared again now
// (CompareAll), as activating the window does.  What changed is followed
// as anything noticed is; if nothing had, the status line says so.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::ReloadAllFromDisk(void)
{
	if (!mcWatcher.IsRunning())
	{
		mpcContent->ShowStatus("Reload All from Disk: no solution is open.");
		return;
	}
	muiReloadNoticed = muiNoticed;
	CompareAll();
	mbReloadAsked = true;
}


//////////////////////////////////////////////////////////////////////////
//
// File | Reload All from Disk (Ctrl+Alt+Y, IntelliJ IDEA's).
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("File.ReloadAllFromDisk", "Reload All from Disk", "Control+Alt+Y", Ptr<CImageCel>(), this, &CIDEExternalChanges::ReloadAllFromDisk);
}


//////////////////////////////////////////////////////////////////////////
//
// After Save All, as IntelliJ IDEA's File menu has it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::AddFileItems(Ptr<CMenuContainer> pFile)
{
	pFile->AddItem(mpcContent->GetCommands()->Find("File.ReloadAllFromDisk"));
}


//////////////////////////////////////////////////////////////////////////
//
// The script's: it is about to change a file as another program would.
// WaitForChange waits for a change noticed since (a tick may notice it
// before the script's next step).
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::ExpectChange(void)
{
	muiExpected = muiNoticed;
}


//////////////////////////////////////////////////////////////////////////
//
// The script's: waits up to iMilliseconds for a change from outside to
// be noticed since ExpectChange.  True if one was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExternalChanges::WaitForChange(int iMilliseconds)
{
	int		iWaited;

	if (!WaitUntilWatching(iMilliseconds))
	{
		return false;
	}
	for (iWaited = 0; iWaited < iMilliseconds; iWaited += IDE_EXTERNAL_SLEEP)
	{
		TakeChanges();
		if (muiNoticed != muiExpected)
		{
			return true;
		}
		ThreadSleep(IDE_EXTERNAL_SLEEP);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The script's: waits up to iMilliseconds for the compare asked for last
// (CompareAll) to be made, and takes what it found.  True if it was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExternalChanges::WaitForCompare(int iMilliseconds)
{
	int		iWaited;

	for (iWaited = 0; iWaited < iMilliseconds; iWaited += IDE_EXTERNAL_SLEEP)
	{
		if (mcWatcher.NumCompares() > muiCompares)
		{
			TakeChanges();
			return true;
		}
		ThreadSleep(IDE_EXTERNAL_SLEEP);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The script's: waits up to iMilliseconds until the watcher's thread
// watches every folder and tracks every file held, so a file the script
// writes next is told.  True if it does.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExternalChanges::WaitUntilWatching(int iMilliseconds)
{
	int		iWaited;

	if (!mcWatcher.IsRunning())
	{
		return false;
	}
	if (mbGather)
	{
		Gather();
	}
	for (iWaited = 0; iWaited < iMilliseconds; iWaited += IDE_EXTERNAL_SLEEP)
	{
		if ((mcWatcher.NumWatched() == mcFolders.NumElements()) && (mcWatcher.NumTracked() == mcHeld.NumElements()))
		{
			return true;
		}
		ThreadSleep(IDE_EXTERNAL_SLEEP);
	}
	return false;
}


size CIDEExternalChanges::NumNoticed(void) const { return muiNoticed; }
CDirectoryWatcherPaths* CIDEExternalChanges::GetNoticed(void) { return &mcNoticed; }
size CIDEExternalChanges::NumHeld(void) { return mcHeld.NumElements(); }
size CIDEExternalChanges::NumWatched(void) { return mcFolders.NumElements(); }
bool CIDEExternalChanges::IsWatching(void) { return mcWatcher.IsRunning(); }


//////////////////////////////////////////////////////////////////////////
//
// The files held are gathered again: their folders are watched (and those
// no longer theirs let go), the files tracked, and the model's stamped.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::Gather(void)
{
	CArrayChars	aszProjectFiles;
	CArrayChars	aszTabs;
	CArrayChars	aszModel;
	CArrayChars	aszItems;
	CArrayChars	aszAll;
	size		i;

	mbGather = false;
	aszProjectFiles.Init();
	aszTabs.Init();
	aszItems.Init();
	GatherHeldFiles(&aszProjectFiles, &aszTabs, &aszItems);

	mcProjectFiles.ReInit();
	for (i = 0; i < aszProjectFiles.NumElements(); i++)
	{
		mcProjectFiles.FindOrAddIndex(aszProjectFiles.GetText(i));
	}
	aszModel.Init();
	aszModel.Copy(&aszProjectFiles);
	aszModel.Copy(&aszTabs);

	mcHeld.ReInit();
	aszAll.Init();
	for (i = 0; i < aszModel.NumElements(); i++)
	{
		mcHeld.FindOrAddIndex(aszModel.GetText(i));
	}
	for (i = 0; i < aszItems.NumElements(); i++)
	{
		mcHeld.FindOrAddIndex(aszItems.GetText(i));
	}
	for (i = 0; i < mcHeld.NumElements(); i++)
	{
		aszAll.Add(mcHeld.GetKey(i));
	}

	StampModel(&aszModel);
	mbRestamp = false;
	WatchFolders();
	mcWatcher.Track(&aszAll);

	aszAll.Kill();
	aszModel.Kill();
	aszItems.Kill();
	aszTabs.Kill();
	aszProjectFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The files the IDE holds: into paszProjectFiles those the workspace is
// read from (its file, the solutions, their projects, filters and
// property sheets), into paszTabs the open files and into paszItems the
// projects' items.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::GatherHeldFiles(CArrayChars* paszProjectFiles, CArrayChars* paszTabs, CArrayChars* paszItems)
{
	CBuildWorkspace*			pcWorkspace;
	CBuildWorkspaceSolution*	pcSolution;
	CVcxProject*				pcProject;
	size						i;
	size						j;
	size						k;

	muiUnits = 0;
	pcWorkspace = mpcContent->GetWorkspace();
	if (pcWorkspace->GetFile() && (pcWorkspace->GetFile()[0] != '\0'))
	{
		AddHeldFile(paszProjectFiles, pcWorkspace->GetFile());
	}
	for (i = 0; i < pcWorkspace->NumSolutions(); i++)
	{
		pcSolution = pcWorkspace->GetSolution(i);
		AddSolutionFiles(pcSolution, paszProjectFiles);
		for (j = 0; j < pcSolution->mcSolution.NumProjects(); j++)
		{
			pcProject = pcSolution->mcSolution.GetProject(j)->GetProject();
			for (k = 0; (pcProject != NULL) && (k < pcProject->NumItems()); k++)
			{
				AddHeldFile(paszItems, pcProject->GetItem(k)->GetFullPath());
				if (pcProject->GetItem(k)->GetType() == VIT_ClCompile)
				{
					muiUnits++;
				}
			}
		}
	}
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		AddHeldFile(paszTabs, mpcContent->GetDocuments()->GetTab(i)->GetFileName());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The files a solution is read from: its own, each Visual Studio
// project's (named by the solution, so one that couldn't be read, deleted
// say, is noticed coming back), its filters (though not there yet: one
// made beside the project is a change to it) and its property sheets.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::AddSolutionFiles(CBuildWorkspaceSolution* pcSolution, CArrayChars* paszDest)
{
	CVcxSolutionProject*	pcSolutionProject;
	CVcxProject*			pcProject;
	CChars					szFilters;
	size					i;
	size					j;

	AddHeldFile(paszDest, pcSolution->mszFile.Text());
	for (i = 0; i < pcSolution->mcSolution.NumProjects(); i++)
	{
		pcSolutionProject = pcSolution->mcSolution.GetProject(i);
		if (!pcSolutionProject->IsVcxProject())
		{
			continue;
		}
		AddHeldFile(paszDest, pcSolutionProject->GetFullPath());
		szFilters.Init(pcSolutionProject->GetFullPath());
		szFilters.Append(".filters");
		AddHeldFile(paszDest, szFilters.Text());
		szFilters.Kill();
		pcProject = pcSolutionProject->GetProject();
		for (j = 0; (pcProject != NULL) && (j < pcProject->NumSheets()); j++)
		{
			AddHeldFile(paszDest, pcProject->GetSheet(j));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName as FullPath has it (absolute, its ".." taken out), so the
// watcher's paths are found among them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::AddHeldFile(CArrayChars* paszDest, const char* szFileName)
{
	CFileUtil	cFileUtil;
	CChars*		pszPath;

	if ((szFileName == NULL) || (szFileName[0] == '\0'))
	{
		return;
	}
	pszPath = paszDest->Add(szFileName);
	cFileUtil.FullPath(pszPath);
}


//////////////////////////////////////////////////////////////////////////
//
// The folders of the files held are watched; those no longer theirs are
// let go.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::WatchFolders(void)
{
	CDirectoryWatcherPaths	cFolders;
	CChars					szFolder;
	const char*				szPath;
	const char*				szName;
	size					i;

	cFolders.Init();
	szFolder.Init();
	for (i = 0; i < mcHeld.NumElements(); i++)
	{
		szPath = mcHeld.GetKey(i);
		szName = FindPathFileName(szPath);
		if ((szName != NULL) && (szName > szPath))
		{
			szFolder.Clear();
			szFolder.Append(szPath, (size)(szName - szPath - 1));
			cFolders.FindOrAddIndex(szFolder.Text());
		}
	}
	szFolder.Kill();

	for (i = 0; i < mcFolders.NumElements(); i++)
	{
		if (!cFolders.HasKey(mcFolders.GetKey(i)))
		{
			mcWatcher.Unwatch(mcFolders.GetKey(i));
		}
	}
	for (i = 0; i < cFolders.NumElements(); i++)
	{
		if (!mcFolders.HasKey(cFolders.GetKey(i)))
		{
			mcWatcher.Watch(cFolders.GetKey(i));
		}
	}

	mcFolders.ReInit();
	for (i = 0; i < cFolders.NumElements(); i++)
	{
		mcFolders.FindOrAddIndex(cFolders.GetKey(i));
	}
	cFolders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The model's files have stamps: one new to it is stamped as it is now,
// and (mbRestamp) every one, the IDE having just read them all; one no
// longer held is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::StampModel(CArrayChars* paszModel)
{
	UpdateFileStamps(&mcStamps, paszModel, mbRestamp);
}


//////////////////////////////////////////////////////////////////////////
//
// The paths the watcher was told of are taken; each that is a change from
// outside is noticed and the status line says so.  True if any was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExternalChanges::TakeChanges(void)
{
	CArrayChars			aszPaths;
	CArrayChars			aszNew;
	bool				bLost;
	size				i;
	size				uiBefore;
	const char*			szPath;
	const char*			szDone;
	Ptr<CIDEEditorTab>	pTab;
	CChars*				pszShown;

	aszPaths.Init();
	if (!mcWatcher.TakeChanges(&aszPaths, &bLost))
	{
		aszPaths.Kill();
		if (mcNoticed.NumElements() > 0)
		{
			FollowNoticed();
		}
		return false;
	}

	//Every open file read again is one edit for undo: undoing any of them undoes them all, as the Claude tab's.
	aszNew.Init();
	mpcContent->GetEdit()->BeginUndoGroup();
	for (i = 0; i < aszPaths.NumElements(); i++)
	{
		szPath = aszPaths.GetText(i);
		if (!IsChange(szPath))
		{
			continue;
		}
		pTab = FindChangedTab(szPath);
		if (pTab.IsNotNull())
		{
			szDone = ChangeOpenFile(pTab);
			if (szDone != NULL)
			{
				pszShown = aszNew.Add(szPath);
				pszShown->Append(szDone);
				muiNoticed++;
			}
		}

		//A project's file open as text is read again in its tab and its solution read again too (step 5).
		if (pTab.IsNull() || mcProjectFiles.HasKey(szPath))
		{
			uiBefore = mcNoticed.NumElements();
			mcNoticed.FindOrAddIndex(szPath);
			if ((mcNoticed.NumElements() != uiBefore) && pTab.IsNull())
			{
				aszNew.Add(szPath);
				muiNoticed++;
				mpcContent->GetInspectionResults()->FileChangedOutside(szPath);
			}
		}
	}
	mpcContent->GetEdit()->EndUndoGroup();

	if ((aszNew.NumElements() > 0) && !mbGits)
	{
		ShowNoticed(&aszNew);
	}
	i = aszNew.NumElements();
	aszNew.Kill();
	aszPaths.Kill();
	FollowNoticed();
	return i > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The open file that is szPath, NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEExternalChanges::FindChangedTab(const char* szPath)
{
	Ptr<CIDEEditorTab>		pTab;
	CDirectoryWatcherPaths	cPath;
	CChars					szName;
	CFileUtil				cFileUtil;
	size					i;

	cPath.Init();
	cPath.FindOrAddIndex(szPath);
	szName.Init();
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		szName.Set(pTab->GetFileName());
		cFileUtil.FullPath(&szName);
		if (cPath.HasKey(szName.Text()))
		{
			szName.Kill();
			cPath.Kill();
			return pTab;
		}
	}
	szName.Kill();
	cPath.Kill();
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pTab's file changed outside the IDE: read again if the tab has no edits
// of its own, the tab marked deleted if the file has gone.  Returns what
// was done, for the status line, or NULL if the file is what the tab
// shows (nothing to say).
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEExternalChanges::ChangeOpenFile(Ptr<CIDEEditorTab> pTab)
{
	switch (mpcContent->GetDocuments()->ReloadFromDisk(pTab))
	{
	case IDR_Reloaded:
		return " (read again)";
	case IDR_Edited:
		QueueConflict(pTab);
		return " (its tab has unsaved changes: which to keep is asked)";
	case IDR_Missing:
		if (pTab->IsDeleted())
		{
			return NULL;
		}
		pTab->SetDeleted(true);
		return " (deleted: its tab keeps its text)";
	default:
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szPath, which the watcher was told changed, is a change from outside:
// it is a file held and, if the IDE has a stamp for it, its stamp isn't
// that one any more.  Either way the IDE has its stamp after.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExternalChanges::IsChange(const char* szPath)
{
	SFileStamp*	psStamp;
	SFileStamp	sStamp;

	if (!mcHeld.HasKey(szPath))
	{
		return false;
	}
	ReadFileStamp(szPath, &sStamp);
	psStamp = mcStamps.Get(szPath);
	if (psStamp)
	{
		if (sStamp.Equals(psStamp))
		{
			return false;
		}
		*psStamp = sStamp;
	}
	else
	{
		//Stamped from now on: the watcher often tells of one write twice (the file emptied, then written).
		*mcStamps.Put(szPath) = sStamp;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The status line names the files just noticed, the first few of them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::ShowNoticed(CArrayChars* paszNew)
{
	CChars	szStatus;
	size	i;

	szStatus.Init("Changed outside the IDE: ");
	if (paszNew->NumElements() > 1)
	{
		szStatus.Append((uint32)paszNew->NumElements());
		szStatus.Append(" files, ");
	}
	for (i = 0; (i < paszNew->NumElements()) && (i < IDE_EXTERNAL_NAMED); i++)
	{
		if (i > 0)
		{
			szStatus.Append(", ");
		}
		szStatus.Append(FindPathFileName(paszNew->GetText(i)));
	}
	if (paszNew->NumElements() > IDE_EXTERNAL_NAMED)
	{
		szStatus.Append(" ...");
	}
	szStatus.Append('.');
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pTab's file changed on disk and the tab has edits of its own: which to
// keep is asked once the tick is over (a dialog isn't shown from a tick).
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::QueueConflict(Ptr<CIDEEditorTab> pTab)
{
	if (!maszConflicts.Contains(pTab->GetFileName()))
	{
		maszConflicts.Add(pTab->GetFileName());
	}
	if (!mbAskPosted)
	{
		mbAskPosted = true;
		mpcContent->GetWindow()->Post(this, &CIDEExternalChanges::AskAboutConflicts);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each open file queued (QueueConflict) is asked about in turn.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::AskAboutConflicts(void)
{
	CChars	szFileName;

	mbAskPosted = false;
	while (maszConflicts.NumElements() > 0)
	{
		szFileName.Init(maszConflicts.GetText(0));
		maszConflicts.Remove((size)0);
		AskAboutConflict(szFileName.Text());
		szFileName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ IDEA's File Cache Conflict: the file changed on disk and its
// tab has edits of its own.  Load Disk Changes reads the file again over
// them (one undo step puts them back), Keep My Changes leaves the tab as
// it is (Save writes it over the disk's) and Show Difference shows the
// disk's text against the tab's and asks again.  Closing the dialog keeps
// the tab's.  Nothing is asked if the tab was closed, its edits undone
// (it is read again then) or the file is as the tab has it, since.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::AskAboutConflict(const char* szFileName)
{
	Ptr<CIDEEditorTab>	pTab;
	CTextFile			cFile;
	CChars				szMessage;
	CChars				szClicked;
	CChars				szStatus;
	bool				bLoad;
	bool				bAgain;

	pTab = mpcContent->GetDocuments()->FindTab(szFileName);
	if (pTab.IsNull())
	{
		return;
	}
	bAgain = true;
	while (bAgain)
	{
		bAgain = false;
		cFile.Init();
		if (!cFile.Read(pTab->GetFileName()) || SameIDEText(cFile.Text(), pTab->GetEditor()->GetText()))
		{
			cFile.Kill();
			return;
		}
		if (!pTab->HasUnsavedEdits())
		{
			cFile.Kill();
			mpcContent->GetDocuments()->ReloadFromDisk(pTab);
			return;
		}

		szMessage.Init(FindPathFileName(pTab->GetFileName()));
		szMessage.Append(" has changed on disk, and its tab has changes that aren't saved.");
		OTMallocHeld<CMessageDialog>(mpConflictDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "File Changed on Disk", szMessage.Text());
		szMessage.Kill();
		mpConflictDialog->GetDialog()->SetOKCaption("Load Disk Changes");
		mpConflictDialog->GetDialog()->AddExtraButton("Keep My Changes");
		mpConflictDialog->GetDialog()->AddExtraButton("Show Difference");
		bLoad = mpConflictDialog->Show();
		szClicked.Init(mpConflictDialog->GetClicked());
		mpConflictDialog = NULL;

		szStatus.Init(FindPathFileName(pTab->GetFileName()));
		if (bLoad || szClicked.Equals("Load Disk Changes"))
		{
			mpcContent->GetEdit()->BeginUndoGroup();
			mpcContent->GetDocuments()->ReloadFromDisk(pTab, true);
			mpcContent->GetEdit()->EndUndoGroup();
			szStatus.Append(" was read again from disk: Undo puts your changes back.");
			mpcContent->ShowStatus(szStatus.Text());
		}
		else if (szClicked.Equals("Show Difference"))
		{
			mpcContent->GetDiffs()->CompareWithDisk(pTab, cFile.Text());
			bAgain = true;
		}
		else
		{
			szStatus.Append(" keeps your changes: Save writes them over the file on disk.");
			mpcContent->ShowStatus(szStatus.Text());
		}
		szStatus.Kill();
		szClicked.Kill();
		cFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was noticed and isn't an open file is followed: solutions whose
// files changed are read again (once nothing holds the projects), and
// project items indexed again from the disk (once the index can be changed).
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::FollowNoticed(void)
{
	CArrayChars	aszProjectFiles;
	CArrayChars	aszItems;
	size		i;

	if (mcNoticed.NumElements() == 0)
	{
		return;
	}
	aszProjectFiles.Init();
	aszItems.Init();
	for (i = 0; i < mcNoticed.NumElements(); i++)
	{
		if (mcProjectFiles.HasKey(mcNoticed.GetKey(i)))
		{
			aszProjectFiles.Add(mcNoticed.GetKey(i));
		}
		else
		{
			aszItems.Add(mcNoticed.GetKey(i));
		}
	}

	if ((aszProjectFiles.NumElements() > 0) && IsHoldingProjects())
	{
		if (!mbWaitShown)
		{
			mpcContent->ShowStatus("Projects changed outside the IDE: they are read again once the build, the debugged run or the analysis ends.");
			mbWaitShown = true;
		}
		aszItems.Kill();
		aszProjectFiles.Kill();
		return;
	}
	mbWaitShown = false;
	mcNoticed.ReInit();
	if (aszProjectFiles.NumElements() > 0)
	{
		ReloadSolutions(&aszProjectFiles);
	}

	//A file changed while the workspace is being indexed may have been read already, and an analysis holds the index:
	//they stay noticed until that ends.
	if (mpcContent->GetCodeModel()->IsIndexing() || mpcContent->GetCodeModel()->IsAnalysing())
	{
		for (i = 0; i < aszItems.NumElements(); i++)
		{
			mcNoticed.FindOrAddIndex(aszItems.GetText(i));
		}
	}
	else
	{
		ReindexFiles(&aszItems);
	}
	aszItems.Kill();
	aszProjectFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A build, a debugged run or an analysis has the projects: they aren't
// read again until it ends.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExternalChanges::IsHoldingProjects(void)
{
	return mpcContent->GetBuilding()->IsBuilding() || mpcContent->GetDebugging()->IsDebugging() || mpcContent->GetCodeModel()->IsAnalysing();
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions whose files are among paszProjectFiles (the solution's,
// a project's, its filters' or a property sheet's) are read again.  The
// workspace is indexed again only if its projects, or what indexing takes
// from one, changed, or it was still being indexed, which reading them
// again stops; otherwise the items taken out are forgotten and those put
// in indexed.  Solution Explorer keeps its state.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::ReloadSolutions(CArrayChars* paszProjectFiles)
{
	CBuildWorkspace*			pcWorkspace;
	CBuildWorkspaceSolution*	pcSolution;
	CDirectoryWatcherPaths		cChanged;
	CArrayInt					aiReopen;
	CArrayChars					aszProjectsBefore;
	CArrayChars					aszSettingsBefore;
	CDirectoryWatcherPaths		cItemsBefore;
	CArrayChars					aszProjectsAfter;
	CArrayChars					aszSettingsAfter;
	CDirectoryWatcherPaths		cItemsAfter;
	CArrayChars					aszRemoved;
	CArrayChars					aszAdded;
	CArrayChars					aszFiles;
	CChars						szStatus;
	bool						bReopen;
	bool						bRead;
	bool						bShown;
	bool						bIndexing;
	bool						bFull;
	size						i;
	size						j;

	cChanged.Init();
	for (i = 0; i < paszProjectFiles->NumElements(); i++)
	{
		cChanged.FindOrAddIndex(paszProjectFiles->GetText(i));
	}

	//The solutions to read again: those any of whose files changed.
	pcWorkspace = mpcContent->GetWorkspace();
	aiReopen.Init();
	aszFiles.Init();
	for (i = 0; i < pcWorkspace->NumSolutions(); i++)
	{
		pcSolution = pcWorkspace->GetSolution(i);
		aszFiles.ReInit();
		AddSolutionFiles(pcSolution, &aszFiles);
		bReopen = false;
		for (j = 0; (j < aszFiles.NumElements()) && !bReopen; j++)
		{
			bReopen = cChanged.HasKey(aszFiles.GetText(j));
		}
		if (bReopen)
		{
			aiReopen.Add((int)i);
		}
	}
	aszFiles.Kill();
	cChanged.Kill();
	if (aiReopen.NumElements() == 0)
	{
		//The workspace file alone: the IDE writes it, and what it says (the solutions, the configuration chosen) is
		//read when the workspace is opened.
		aiReopen.Kill();
		return;
	}

	aszProjectsBefore.Init();
	aszSettingsBefore.Init();
	cItemsBefore.Init();
	DescribeProjects(&aszProjectsBefore, &aszSettingsBefore, &cItemsBefore);

	bIndexing = mpcContent->GetCodeModel()->IsIndexing();
	mpcContent->GetCodeModel()->Reset();
	bShown = !mbGits;
	szStatus.Init("Read again from disk: ");
	for (i = 0; i < aiReopen.NumElements(); i++)
	{
		bRead = pcWorkspace->ReopenSolution((size)aiReopen.GetValue(i));
		if (i > 0)
		{
			szStatus.Append(", ");
		}
		szStatus.Append(FindPathFileName(pcWorkspace->GetSolution((size)aiReopen.GetValue(i))->mszFile.Text()));
		if (!bRead)
		{
			//Shown "(load failed)" in Solution Explorer, as at opening; it is read again when it changes again.
			szStatus.Append(" (couldn't be read)");
			bShown = true;
		}
	}
	aiReopen.Kill();

	aszProjectsAfter.Init();
	aszSettingsAfter.Init();
	cItemsAfter.Init();
	DescribeProjects(&aszProjectsAfter, &aszSettingsAfter, &cItemsAfter);
	bFull = bIndexing || !aszProjectsBefore.Equals(&aszProjectsAfter) || !aszSettingsBefore.Equals(&aszSettingsAfter);

	aszRemoved.Init();
	aszAdded.Init();
	if (!bFull)
	{
		for (i = 0; i < cItemsBefore.NumElements(); i++)
		{
			if (!cItemsAfter.HasKey(cItemsBefore.GetKey(i)))
			{
				aszRemoved.Add(cItemsBefore.GetKey(i));
			}
		}
		for (i = 0; i < cItemsAfter.NumElements(); i++)
		{
			if (!cItemsBefore.HasKey(cItemsAfter.GetKey(i)))
			{
				aszAdded.Add(cItemsAfter.GetKey(i));
			}
		}
	}

	mpcContent->GetSolutions()->WorkspaceChanged(bFull);
	if (bFull)
	{
		szStatus.Append(bIndexing ? " (indexed again: the indexing hadn't finished)." : " (indexed again: the projects or their settings changed).");
	}
	else
	{
		//The open files' projects, as a file taken out of its project is open with none.
		for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
		{
			mpcContent->GetDocuments()->GetTab(i)->SetProject(mpcContent->GetCodeModel()->FindProjectOfFile(mpcContent->GetDocuments()->GetTab(i)->GetFileName()));
		}
		mpcContent->GetDiffs()->FindProjects();
		mpcContent->GetCodeModel()->ForgetFiles(&aszRemoved);
		mpcContent->GetEditedFiles()->ReindexFromDisk(&aszAdded);

		//Reset forgot the pages: they are found again once what was added is indexed.
		mpcContent->GetCodeModel()->WaitForEditsThread();
		mpcContent->GetCodeModel()->ReindexPages();
		szStatus.Append(" (")->Append((uint32)aszAdded.NumElements())->Append(" added, ")->Append((uint32)aszRemoved.NumElements())->Append(" taken out).");
	}
	if (bShown)
	{
		mpcContent->ShowStatus(szStatus.Text());
	}

	szStatus.Kill();
	aszAdded.Kill();
	aszRemoved.Kill();
	cItemsAfter.Kill();
	aszSettingsAfter.Kill();
	aszProjectsAfter.Kill();
	cItemsBefore.Kill();
	aszSettingsBefore.Kill();
	aszProjectsBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's projects as indexing sees them: each one's file, what
// indexing takes from it (CWorkspaceIndex::DescribeProjectSettings), and
// every project's items.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::DescribeProjects(CArrayChars* paszProjects, CArrayChars* paszSettings, CDirectoryWatcherPaths* pcItems)
{
	CBuildWorkspace*	pcWorkspace;
	CVcxProject*		pcProject;
	CArrayChars			aszItems;
	size				i;
	size				j;

	pcWorkspace = mpcContent->GetWorkspace();
	aszItems.Init();
	for (i = 0; i < pcWorkspace->NumProjects(); i++)
	{
		pcProject = pcWorkspace->GetSolutionProject(i)->GetProject();
		if (pcProject == NULL)
		{
			paszProjects->Add("");
			paszSettings->Add("");
			continue;
		}
		AddHeldFile(paszProjects, pcProject->GetFileName());
		mpcContent->GetCodeModel()->DescribeProjectSettings(i, paszSettings->Add(""));
		for (j = 0; j < pcProject->NumItems(); j++)
		{
			AddHeldFile(&aszItems, pcProject->GetItem(j)->GetFullPath());
		}
	}
	for (i = 0; i < aszItems.NumElements(); i++)
	{
		pcItems->FindOrAddIndex(aszItems.GetText(i));
	}
	aszItems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Project items that aren't open changed on the disk: each is indexed
// again from it, or, if there are more than IDE_EXTERNAL_MAX_FILES or a
// quarter of the units (a checkout, a pull), the workspace is.  One
// deleted is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExternalChanges::ReindexFiles(CArrayChars* paszFiles)
{
	CChars		szStatus;
	CArrayChars	aszGone;
	CFileUtil	cFileUtil;
	size		i;

	if (paszFiles->NumElements() == 0)
	{
		return;
	}

	//One deleted that its project still has is forgotten: there is nothing to index.
	aszGone.Init();
	for (i = paszFiles->NumElements(); i > 0; i--)
	{
		if (!cFileUtil.Exists(paszFiles->GetText(i - 1)))
		{
			aszGone.Add(paszFiles->GetText(i - 1));
			paszFiles->Remove(i - 1);
		}
	}
	mpcContent->GetCodeModel()->ForgetFiles(&aszGone);
	aszGone.Kill();
	if (paszFiles->NumElements() == 0)
	{
		return;
	}
	if ((paszFiles->NumElements() > IDE_EXTERNAL_MAX_FILES) || ((paszFiles->NumElements() > 1) && (paszFiles->NumElements() * 4 > muiUnits)))
	{
		if (!mbGits)
		{
			szStatus.Init();
			szStatus.Append((uint32)paszFiles->NumElements())->Append(" files changed outside the IDE: the workspace is indexed again.");
			mpcContent->ShowStatus(szStatus.Text());
			szStatus.Kill();
		}
		mpcContent->GetCodeModel()->StartIndexing();
		return;
	}
	mpcContent->GetEditedFiles()->ReindexFromDisk(paszFiles);
}
