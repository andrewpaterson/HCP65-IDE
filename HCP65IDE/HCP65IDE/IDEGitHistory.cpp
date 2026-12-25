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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDEGitHistory.h"


#define IDE_GIT_HISTORY_POLL	20		//Milliseconds between looks at git while it writes a history.
#define IDE_GIT_HISTORY_SHARE	(SPLIT_CONTAINER_WHOLE * 2 / 3)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistoryTab::Init(CIDEContent* pcContent, const char* szFile, CGitRepository* pcRepository)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;
	CChars				szTitle;

	PreInit();
	mpcContent = pcContent;
	mszFile.Init(szFile);
	mpcRepository = pcRepository;
	mcLog.Init();
	mszHead.Init();
	muiShown = 0;
	pWindow = mpcContent->GetWindow();
	pTheme = mpcContent->GetTheme();

	OTMallocHeld<CTreeTable>(mpTable, pWindow, pTheme);
	SetUpIDECommitTable(mpTable);
	mpTable->GetTree()->GetSelectionEvent()->Add(this, &CIDEGitHistoryTab::CommitSelected);
	mpTable->GetTree()->GetActivationEvent()->Add(this, &CIDEGitHistoryTab::ShowDiff);
	mpTable->GetTree()->AddInputAction(CIC_Duplicate, this, &CIDEGitHistoryTab::ShowDiff);

	OTMallocHeld<CCommandSet>(mpCommands);
	CreateMenu(mpMenu);
	mpMenu->AddItem(mpCommands->Add("History.ShowDiff", "Show Diff", "Control+D", Ptr<CImageCel>(), this, &CIDEGitHistoryTab::ShowDiff));
	mpCommands->Find("History.ShowDiff")->SetEnabledCheck(this, &CIDEGitHistoryTab::HasCommit);
	mpMenu->AddItem(mpCommands->Add("History.CompareWithLocal", "Compare with Local", "", Ptr<CImageCel>(), this, &CIDEGitHistoryTab::CompareWithLocal));
	mpCommands->Find("History.CompareWithLocal")->SetEnabledCheck(this, &CIDEGitHistoryTab::HasLocalFile);
	mpMenu->AddItem(mpCommands->Add("History.CopyHash", "Copy Revision Number", "", Ptr<CImageCel>(), this, &CIDEGitHistoryTab::CopyHash));
	mpCommands->Find("History.CopyHash")->SetEnabledCheck(this, &CIDEGitHistoryTab::HasCommit);
	mpTable->SetContextMenu(mpMenu);

	OTMallocHeld<CIDEGitCommitPane>(mpDetails, mpcContent);
	OTMallocHeld<CSplitContainer>(mpSplit, pWindow, pTheme, true);
	mpSplit->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpSplit->SetComponents(mpTable, mpDetails->GetComponent());
	mpSplit->SetShare(IDE_GIT_HISTORY_SHARE);

	szTitle.Init("History: ");
	szTitle.Append(FindPathFileName(szFile));
	mpTab = mpcContent->GetGitWindow()->AddTab(szTitle.Text(), mpSplit, true);
	szTitle.Kill();
	PostInit();
}


void CIDEGitHistoryTab::Class(void)
{
	CIDEFeature::Class();
	U_String(mszFile);
	U_Pointer(mpcRepository);
	U_Unknown(CGitLog, mcLog);
	U_String(mszHead);
	U_Size(muiShown);
	M_Pointer(mpCommands);
	M_Pointer(mpMenu);
	M_Pointer(mpTable);
	M_Pointer(mpDetails);
	M_Pointer(mpSplit);
	M_Pointer(mpTab);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistoryTab::Free(void)
{
	if (mpTable.IsNotNull())
	{
		mpTable->GetTree()->GetSelectionEvent()->Remove(this);
		mpTable->GetTree()->GetActivationEvent()->Remove(this);
	}
	mszHead.Kill();
	mcLog.Kill();
	mszFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// While the tab can be seen: read again when there has been a commit,
// and given a row for each commit read.  True while git is writing it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitHistoryTab::Poll(void)
{
	if (!mpcContent->GetGitWindow()->IsTabVisible(mpTab))
	{
		return false;
	}
	if (!mszHead.Equals(mpcRepository->GetStatus()->GetHead()) && !mpcContent->GetGitCommands()->IsRunningOn(mpcRepository))
	{
		StartLog();
	}
	if (!mcLog.IsRunning())
	{
		return false;
	}
	mcLog.Poll();
	for (; muiShown < mcLog.NumCommits(); muiShown++)
	{
		AddIDECommitRow(mpcContent, mpTable, mcLog.GetCommit(muiShown), (int64)muiShown + 1);
	}
	if (!mcLog.IsRunning() && (muiShown > 0))
	{
		mpTable->GetTree()->SelectNode(0);
		CommitSelected();
	}
	return mcLog.IsRunning();
}


void CIDEGitHistoryTab::StartLog(void)
{
	SGitLogFilter	sFilter;
	CChars			szPath;

	mszHead.Set(mpcRepository->GetStatus()->GetHead());
	mpTable->GetTree()->RemoveAllNodes();
	mpDetails->Clear();
	muiShown = 0;
	szPath.Init();
	mpcRepository->GetRelativePath(mszFile.Text(), &szPath);
	sFilter.Init();
	sFilter.aszPaths.Add(szPath.Text());
	sFilter.bFollow = true;
	mcLog.Start(mpcRepository->GetRoot(), &sFilter);
	sFilter.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the history is the file's as it is now, or can't be seen.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitHistoryTab::IsShown(void)
{
	return !mpcContent->GetGitWindow()->IsTabVisible(mpTab) || (mszHead.Equals(mpcRepository->GetStatus()->GetHead()) && !mcLog.IsRunning());
}


SGitLogCommit* CIDEGitHistoryTab::GetSelectedCommit(void)
{
	int32	iNode;

	iNode = mpTable->GetTree()->GetSelectedNode();
	return (iNode != TREE_NO_NODE) ? mcLog.GetCommit((size)mpTable->GetTree()->GetNodeData(iNode) - 1) : NULL;
}


void CIDEGitHistoryTab::CommitSelected(void)
{
	if (HasCommit())
	{
		mpDetails->ShowCommit(mpcRepository, GetSelectedCommit()->szHash.Text());
	}
}


bool CIDEGitHistoryTab::HasCommit(void) { return GetSelectedCommit() != NULL; }


bool CIDEGitHistoryTab::HasLocalFile(void)
{
	CFileUtil	cFileUtil;

	return HasCommit() && !GetSelectedCommit()->szPath.Empty() && cFileUtil.Exists(mszFile.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// What the commit did to the file: against the file, by its name then,
// in the commit it was made from.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistoryTab::ShowDiff(void)
{
	SGitLogCommit*	psCommit;

	psCommit = GetSelectedCommit();
	if (psCommit && !psCommit->szPath.Empty())
	{
		OpenIDECommitDiff(mpcContent, mpcRepository, psCommit->szHash.Text(), psCommit->szParents.Text(), psCommit->szPreviousPath.Text(), psCommit->szPath.Text(), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The file as it was after the commit, by its name then, against as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistoryTab::CompareWithLocal(void)
{
	CChars	szPath;
	CChars	szHash;

	if (!HasLocalFile())
	{
		return;
	}
	szPath.Init();
	GetIDEChangePath(mpcRepository, GetSelectedCommit()->szPath.Text(), &szPath);
	szHash.Init();
	szHash.Append(GetSelectedCommit()->szHash.Text(), IDE_GIT_SHORT_HASH);
	mpcContent->GetDiffs()->OpenDiff(szPath.Text(), szHash.Text(), mszFile.Text(), "");
	szHash.Kill();
	szPath.Kill();
}


//noinspection DuplicatedCode: CIDEGitLog's, of the tab's own selected commit: the two share no base that has one.
void CIDEGitHistoryTab::CopyHash(void)
{
	if (HasCommit())
	{
		mpcContent->GetWindow()->GetClipboard()->SetText(GetSelectedCommit()->szHash.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tab's name, then its rows, for scripted runs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistoryTab::Print(CChars* pszDest)
{
	pszDest->Append(FindPathFileName(mszFile.Text()))->Append('\n');
	PrintIDECommitRows(mpTable, pszDest);
}


bool CIDEGitHistoryTab::IsOf(const char* szFile) const { return mszFile.Equals(szFile); }
Ptr<CTabComponent> CIDEGitHistoryTab::GetTab(void) const { return mpTab; }
Ptr<CTreeTable> CIDEGitHistoryTab::GetTable(void) const { return mpTable; }
Ptr<CCommandSet> CIDEGitHistoryTab::GetCommands(void) const { return mpCommands; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistory::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	maTabs.Init();
	PostInit();
}


void CIDEGitHistory::Class(void)
{
	CIDEFeature::Class();
	M_Embedded(maTabs);
}


void CIDEGitHistory::Free(void)
{
	if (mpcContent && mpcContent->GetGitWindow().IsNotNull() && mpcContent->GetGitWindow()->GetTabs().IsNotNull())
	{
		mpcContent->GetGitWindow()->GetTabs()->GetRemovalEvent()->Remove(this);
	}
}


void CIDEGitHistory::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Git.ShowHistory", "Show History", "", Ptr<CImageCel>(), this, &CIDEGitHistory::ShowHistory)->SetEnabledCheck(this, &CIDEGitHistory::CanShowHistory);
	pCommands->Add("Explorer.ShowHistory", "Show History", "", Ptr<CImageCel>(), this, &CIDEGitHistory::ShowExplorerHistory)->SetEnabledCheck(this, &CIDEGitHistory::CanShowExplorerHistory);
}


//////////////////////////////////////////////////////////////////////////
//
// Solution Explorer's menu: Git, Show History, as IntelliJ IDEA's Project
// menu has it, for a selected file that git has commits of.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistory::AddExplorerItems(Ptr<CMenuContainer> pMenu)
{
	Ptr<CCommand>	pCommand;

	pCommand = mpcContent->GetCommands()->Find("Explorer.ShowHistory");
	if (pCommand->IsEnabled())
	{
		pMenu->AddSeparator();
		pMenu->AddSubMenu("Git")->AddItem(pCommand);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Git tool window is there: a history closed in it is let go.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistory::ListenToTabs(void)
{
	mpcContent->GetGitWindow()->GetTabs()->GetRemovalEvent()->Add(this, &CIDEGitHistory::TabRemoved);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether git has commits of the active file: the files that can be
// annotated are the ones that do.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitHistory::CanShowHistory(void) { return mpcContent->GetAnnotate()->CanAnnotate(); }


bool CIDEGitHistory::ShowHistory(void)
{
	return CanShowHistory() && ShowFileHistory(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
}


//////////////////////////////////////////////////////////////////////////
//
// The file selected in Solution Explorer, if git has commits of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitHistory::GetExplorerFile(CChars* pszDest)
{
	pszDest->Init();
	if (!mpcContent->GetExplorer()->GetSelectedFilePath(pszDest) || !mpcContent->GetGitStatus()->IsCommitted(pszDest->Text()))
	{
		pszDest->Kill();
		return false;
	}
	return true;
}


bool CIDEGitHistory::CanShowExplorerHistory(void)
{
	CChars	szFile;

	if (!GetExplorerFile(&szFile))
	{
		return false;
	}
	szFile.Kill();
	return true;
}


bool CIDEGitHistory::ShowExplorerHistory(void)
{
	CChars	szFile;
	bool	bShown;

	if (!GetExplorerFile(&szFile))
	{
		return false;
	}
	bShown = ShowFileHistory(szFile.Text());
	szFile.Kill();
	return bShown;
}


//////////////////////////////////////////////////////////////////////////
//
// The file's history in front, in the tab it has or a new one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitHistory::ShowFileHistory(const char* szFile)
{
	Ptr<CIDEGitHistoryTab>	pTab;
	CGitRepository*			pcRepository;
	size					i;

	for (i = 0; (i < maTabs.NumElements()) && pTab.IsNull(); i++)
	{
		if (maTabs.Get(i)->IsOf(szFile))
		{
			pTab = maTabs.Get(i);
		}
	}
	if (pTab.IsNull())
	{
		pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(szFile);
		if (pcRepository == NULL)
		{
			return false;
		}
		pTab = OTMalloc<CIDEGitHistoryTab>(mpcContent, szFile, pcRepository);
		maTabs.Add(pTab);
	}
	mpcContent->GetGitWindow()->ShowTab(pTab->GetTab());
	mpcContent->GetWindow()->GetFocus()->SetFocus(pTab->GetTable()->GetTree());
	mpcContent->GetWindow()->RequestTick(0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick.  Returns the milliseconds until they next need one, -1 for
// none.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEGitHistory::PollHistories(void)
{
	bool	bRunning;
	size	i;

	bRunning = false;
	for (i = 0; i < maTabs.NumElements(); i++)
	{
		bRunning |= maTabs.Get(i)->Poll();
	}
	return bRunning ? IDE_GIT_HISTORY_POLL : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going, and the histories with them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitHistory::Clear(void)
{
	while (maTabs.NumElements() > 0)
	{
		mpcContent->GetGitWindow()->RemoveTab(maTabs.Get(maTabs.NumElements() - 1)->GetTab());
	}
}


void CIDEGitHistory::TabRemoved(CTabComponent* pcTab, CComponent*)
{
	size	i;

	for (i = 0; i < maTabs.NumElements(); i++)
	{
		if (&maTabs.Get(i)->GetTab() == pcTab)
		{
			maTabs.RemoveAt(i);
			return;
		}
	}
}


bool CIDEGitHistory::AreShown(void)
{
	size	i;

	for (i = 0; i < maTabs.NumElements(); i++)
	{
		if (!maTabs.Get(i)->IsShown())
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The history that can be seen, NULL if none can.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEGitHistoryTab> CIDEGitHistory::GetShown(void)
{
	size	i;

	for (i = 0; i < maTabs.NumElements(); i++)
	{
		if (mpcContent->GetGitWindow()->IsTabVisible(maTabs.Get(i)->GetTab()))
		{
			return maTabs.Get(i);
		}
	}
	return NULL;
}

