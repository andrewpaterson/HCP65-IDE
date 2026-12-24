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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "GitLib/GitBranches.h"
#include "IDEGit.h"
#include "IDEGitLog.h"


#define IDE_GIT_LOG_POLL			20		//Milliseconds between looks at git while it writes the log.
#define IDE_GIT_LOG_TYPING			400		//After the last character typed in a filter before it is applied.
#define IDE_GIT_LOG_SHARE			(SPLIT_CONTAINER_WHOLE * 2 / 3)
#define IDE_GIT_LOG_TEXT_COLUMNS	16
#define IDE_GIT_LOG_FIELD_COLUMNS	10
#define IDE_GIT_LOG_GAP				8		//Pixels between the filters.
#define IDE_GIT_LOG_ALL				"All branches"


//The Date box's choices, and how git is asked for them.  The last asks for dates.
struct SIDEGitLogDate
{
	const char*	szName;
	const char*	szSince;
};


static const SIDEGitLogDate	gasIDEGitLogDates[] =
{
	{ "Any date", "" },
	{ "Last 24 hours", "24 hours ago" },
	{ "Last 7 days", "7 days ago" },
	{ "Last 30 days", "30 days ago" },
	{ "Last year", "1 year ago" },
	{ "Select...", NULL },
};


#define IDE_GIT_LOG_NUM_DATES	(sizeof(gasIDEGitLogDates) / sizeof(gasIDEGitLogDates[0]))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcLog.Init();
	msFilter.Init();
	mpcRepository = NULL;
	mszSeen.Init();
	muiShown = 0;
	mbReplace = false;
	mbReload = false;
	miTypedTime = 0;
	mszSelected.Init();
	mszSince.Init();
	mszUntil.Init();
	PostInit();
}


void CIDEGitLog::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CGitLog, mcLog);
	U_Unknown(SGitLogFilter, msFilter);
	U_Pointer(mpcRepository);
	U_String(mszSeen);
	U_Size(muiShown);
	U_Bool(mbReplace);
	U_Bool(mbReload);
	U_Int64(miTypedTime);
	U_String(mszSelected);
	M_Pointer(mpTab);
	M_Pointer(mpPanel);
	M_Pointer(mpToolbar);
	M_Pointer(mpCommands);
	M_Pointer(mpMenu);
	M_Pointer(mpText);
	M_Pointer(mpRegex);
	M_Pointer(mpMatchCase);
	M_Pointer(mpRepositories);
	M_Pointer(mpBranches);
	M_Pointer(mpAuthor);
	M_Pointer(mpDates);
	M_Pointer(mpPath);
	M_Pointer(mpCount);
	M_Pointer(mpTable);
	M_Pointer(mpGraph);
	M_Pointer(mpDetails);
	M_Pointer(mpSplit);
	M_Pointer(mpDialog);
	U_String(mszSince);
	U_String(mszUntil);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::Free(void)
{
	if (mpTable.IsNotNull())
	{
		mpTable->GetTree()->GetSelectionEvent()->Remove(this);
		mpText->GetChangeEvent()->Remove(this);
		mpAuthor->GetChangeEvent()->Remove(this);
		mpPath->GetChangeEvent()->Remove(this);
		mpRegex->GetChangeEvent()->Remove(this);
		mpMatchCase->GetChangeEvent()->Remove(this);
		mpBranches->GetSelectionEvent()->Remove(this);
		mpDates->GetSelectionEvent()->Remove(this);
		mpRepositories->GetSelectionEvent()->Remove(this);
	}
	mszUntil.Kill();
	mszSince.Kill();
	mszSelected.Kill();
	mszSeen.Kill();
	msFilter.Kill();
	mcLog.Kill();
}


void CIDEGitLog::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Git.ShowLog", "Show Log", "", Ptr<CImageCel>(), this, &CIDEGitLog::ShowLog);
}


//////////////////////////////////////////////////////////////////////////
//
// The Git tool window's Log tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::CreateTab(void)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CCommand>		pRefresh;
	size				i;

	pWindow = mpcContent->GetWindow();
	pTheme = mpcContent->GetTheme();
	OTMallocHeld<CCommandSet>(mpCommands);
	mpCommands->SetPostWindow(pWindow);
	pRefresh = mpCommands->Add("Log.Refresh", "Refresh", "", mpcContent->GetToolIcon(ITI_Rerun), this, &CIDEGitLog::Refresh);

	OTMallocHeld<CTextField>(mpText, pWindow, pTheme, "");
	mpText->SetColumns(IDE_GIT_LOG_TEXT_COLUMNS);
	mpText->SetToolTip("A text in the message, or a commit's hash");
	mpText->GetChangeEvent()->Add(this, &CIDEGitLog::Typed);
	OTMallocHeld<CCheckBox>(mpRegex, pWindow, pTheme, "Regex");
	mpRegex->GetChangeEvent()->Add(this, &CIDEGitLog::FilterChosen);
	OTMallocHeld<CCheckBox>(mpMatchCase, pWindow, pTheme, "Match Case");
	mpMatchCase->GetChangeEvent()->Add(this, &CIDEGitLog::FilterChosen);
	OTMallocHeld<CComboBox>(mpBranches, pWindow, pTheme);
	mpBranches->AddItem(IDE_GIT_LOG_ALL);
	mpBranches->Select(0);
	mpBranches->GetSelectionEvent()->Add(this, &CIDEGitLog::FilterChosen);
	OTMallocHeld<CTextField>(mpAuthor, pWindow, pTheme, "");
	mpAuthor->SetColumns(IDE_GIT_LOG_FIELD_COLUMNS);
	mpAuthor->GetChangeEvent()->Add(this, &CIDEGitLog::Typed);
	OTMallocHeld<CComboBox>(mpDates, pWindow, pTheme);
	for (i = 0; i < IDE_GIT_LOG_NUM_DATES; i++)
	{
		mpDates->AddItem(gasIDEGitLogDates[i].szName);
	}
	mpDates->Select(0);
	mpDates->GetSelectionEvent()->Add(this, &CIDEGitLog::DateChosen);
	OTMallocHeld<CTextField>(mpPath, pWindow, pTheme, "");
	mpPath->SetColumns(IDE_GIT_LOG_FIELD_COLUMNS);
	mpPath->SetToolTip("A file or a folder, from the repository's top");
	mpPath->GetChangeEvent()->Add(this, &CIDEGitLog::Typed);
	OTMallocHeld<CComboBox>(mpRepositories, pWindow, pTheme);
	mpRepositories->SetToolTip("Whose log it is");
	mpRepositories->GetSelectionEvent()->Add(this, &CIDEGitLog::RepositoryChosen);
	OTMallocHeld<CLabel>(mpCount, pWindow, mpcContent->GetDimFont(), "");

	OTMallocHeld<CToolbar>(mpToolbar, pWindow, pTheme, false);
	mpToolbar->SetAlignment(CSH_Stretch, CSV_Top);
	mpToolbar->AddCommand(pRefresh);
	mpToolbar->Append(mpRepositories);
	mpToolbar->AddGap(IDE_GIT_LOG_GAP);
	mpToolbar->Append(mpText);
	mpToolbar->Append(mpRegex);
	mpToolbar->AddGap(IDE_GIT_LOG_GAP);
	mpToolbar->Append(mpMatchCase);
	mpToolbar->AddGap(IDE_GIT_LOG_GAP);
	mpToolbar->Append(mpBranches);
	mpToolbar->AddGap(IDE_GIT_LOG_GAP);
	mpToolbar->Append(CreateCaption("User"));
	mpToolbar->Append(mpAuthor);
	mpToolbar->AddGap(IDE_GIT_LOG_GAP);
	mpToolbar->Append(mpDates);
	mpToolbar->AddGap(IDE_GIT_LOG_GAP);
	mpToolbar->Append(CreateCaption("Path"));
	mpToolbar->Append(mpPath);
	mpToolbar->AddStretch();
	mpToolbar->Append(mpCount);

	OTMallocHeld<CTreeTable>(mpTable, pWindow, pTheme);
	SetUpIDECommitTable(mpTable);
	OTMallocHeld<CIDEGitGraphDraw>(mpGraph);
	mpTable->GetTree()->SetRowDraw(mpGraph);
	mpTable->GetTree()->GetSelectionEvent()->Add(this, &CIDEGitLog::CommitSelected);
	CreateMenu(mpMenu);
	mpMenu->AddItem(mpCommands->Add("Log.CopyHash", "Copy Revision Number", "", Ptr<CImageCel>(), this, &CIDEGitLog::CopyHash));
	mpCommands->Find("Log.CopyHash")->SetEnabledCheck(this, &CIDEGitLog::HasCommit);
	mpMenu->AddSeparator();
	mpMenu->AddItem(mpCommands->AddPosted("Log.CherryPick", "Cherry-pick", "", Ptr<CImageCel>(), this, &CIDEGitLog::CherryPick));
	mpCommands->Find("Log.CherryPick")->SetEnabledCheck(this, &CIDEGitLog::CanPick);
	mpMenu->AddItem(mpCommands->AddPosted("Log.Revert", "Revert Commit", "", Ptr<CImageCel>(), this, &CIDEGitLog::Revert));
	mpCommands->Find("Log.Revert")->SetEnabledCheck(this, &CIDEGitLog::CanPick);
	mpMenu->AddItem(mpCommands->AddPosted("Log.Reset", "Reset Current Branch to Here...", "", Ptr<CImageCel>(), this, &CIDEGitLog::Reset));
	mpCommands->Find("Log.Reset")->SetEnabledCheck(this, &CIDEGitLog::CanReset);
	mpMenu->AddItem(mpCommands->AddPosted("Log.Undo", "Undo Commit...", "", Ptr<CImageCel>(), this, &CIDEGitLog::Undo));
	mpCommands->Find("Log.Undo")->SetEnabledCheck(this, &CIDEGitLog::CanUndo);
	mpMenu->AddItem(mpCommands->AddPosted("Log.EditMessage", "Edit Commit Message...", "", Ptr<CImageCel>(), this, &CIDEGitLog::EditMessage));
	mpCommands->Find("Log.EditMessage")->SetEnabledCheck(this, &CIDEGitLog::CanReset);
	mpMenu->AddSeparator();
	mpMenu->AddItem(mpCommands->AddPosted("Log.NewBranch", "New Branch...", "", Ptr<CImageCel>(), this, &CIDEGitLog::NewBranch));
	mpCommands->Find("Log.NewBranch")->SetEnabledCheck(this, &CIDEGitLog::HasCommit);
	mpMenu->AddItem(mpCommands->AddPosted("Log.Checkout", "Checkout Revision", "", Ptr<CImageCel>(), this, &CIDEGitLog::CheckoutRevision));
	mpCommands->Find("Log.Checkout")->SetEnabledCheck(this, &CIDEGitLog::HasCommit);
	mpTable->SetContextMenu(mpMenu);

	OTMallocHeld<CIDEGitCommitPane>(mpDetails, mpcContent);
	OTMallocHeld<CSplitContainer>(mpSplit, pWindow, pTheme, true);
	mpSplit->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpSplit->SetComponents(mpTable, mpDetails->GetComponent());
	mpSplit->SetShare(IDE_GIT_LOG_SHARE);

	OTMallocHeld<CGridContainer>(mpPanel, pWindow, CSH_Stretch, CSV_Stretch);
	mpPanel->AddComponent(mpToolbar, 0, 0, 1, 1, 1, 0);
	mpPanel->AddComponent(mpSplit, 0, 1, 1, 1, 1, 1);
	mpTab = mpcContent->GetGitWindow()->AddTab("Log", mpPanel, false);
}


Ptr<CLabel> CIDEGitLog::CreateCaption(const char* szText) { return OTMalloc<CLabel>(mpcContent->GetWindow(), mpcContent->GetDimFont(), szText); }


//////////////////////////////////////////////////////////////////////////
//
// Git, Show Log: the tool window with the log in front, of the active
// file's repository if none has been looked at yet.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitLog::ShowLog(void)
{
	mpcContent->GetGitWindow()->ShowTab(mpTab);
	mpcContent->GetWindow()->GetFocus()->SetFocus(mpTable->GetTree());
	mpcContent->GetWindow()->RequestTick(0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: what git has written of the log is added to the rows, and a
// log that is out of date is read again while it can be seen.  Returns
// the milliseconds until it next needs a tick, -1 for none.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEGitLog::PollLog(int64 iNow)
{
	CChars	szNow;

	if (mpTab.IsNull() || !mpcContent->GetGitWindow()->IsTabVisible(mpTab))
	{
		return -1;
	}
	ChooseRepository();
	if (mpcRepository == NULL)
	{
		return -1;
	}
	if ((miTypedTime != 0) && (iNow - miTypedTime >= IDE_GIT_LOG_TYPING))
	{
		FilterChosen();
	}

	//Nothing is read half way through a change the IDE is making.
	if (!mpcContent->GetGitCommands()->IsRunningOn(mpcRepository))
	{
		szNow.Init();
		ReadRepository(&szNow);
		mbReload |= !szNow.Equals(mszSeen);
		if (mbReload)
		{
			mszSeen.Set(szNow.Text());
			StartLog();
		}
		szNow.Kill();
	}

	if (mcLog.IsRunning())
	{
		mcLog.Poll();
		AddRows();
		if (!mcLog.IsRunning())
		{
			LogEnded();
		}
	}
	if (mcLog.IsRunning())
	{
		return IDE_GIT_LOG_POLL;
	}
	return (miTypedTime != 0) ? IDE_GIT_LOG_TYPING - (iNow - miTypedTime) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories there are now are in their box, disabled when there is
// no choice.  The log is of the active file's until another
// is chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::ChooseRepository(void)
{
	CGitRepositories*	pcGit;
	size				i;

	pcGit = mpcContent->GetGitStatus()->GetGit();
	if (mpRepositories->NumItems() != pcGit->NumRepositories())
	{
		mpRepositories->RemoveAllItems();
		for (i = 0; i < pcGit->NumRepositories(); i++)
		{
			mpRepositories->AddItem(FindPathFileName(pcGit->GetRepository(i)->GetRoot()));
		}
		if (mpcRepository)
		{
			mpRepositories->SelectText(FindPathFileName(mpcRepository->GetRoot()));
		}
		mpRepositories->SetEnabled(pcGit->NumRepositories() > 1);
	}
	if (mpcRepository == NULL)
	{
		mpcRepository = mpcContent->GetGitStatus()->FindCurrentRepository();
		for (i = 0; mpcRepository && (i < pcGit->NumRepositories()); i++)
		{
			if (pcGit->GetRepository(i) == mpcRepository)
			{
				mpRepositories->Select((int32)i);
			}
		}
		mbReload = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What of the repository's last status a commit, a checkout or a fetch
// would change.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::ReadRepository(CChars* pszDest)
{
	CGitStatus*	pcStatus;

	pcStatus = mpcRepository->GetStatus();
	pszDest->Append(pcStatus->GetHead())->Append(' ')->Append(pcStatus->GetBranch())->Append(' ')->Append(pcStatus->GetUpstream());
	pszDest->Append(' ')->Append(pcStatus->GetAhead())->Append(' ')->Append(pcStatus->GetBehind());
}


//////////////////////////////////////////////////////////////////////////
//
// The branches there are now are in their box, the one chosen still so if
// it is there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::ShowBranches(void)
{
	CGitBranches	cBranches;
	CArrayChars		aszBranches;
	CChars			szChosen;

	szChosen.Init(mpBranches->GetSelectedText());
	aszBranches.Init();
	cBranches.Init();
	cBranches.Read(mpcRepository);
	cBranches.GetNames(&aszBranches);
	cBranches.Kill();
	mpBranches->RemoveAllItems();
	mpBranches->AddItem(IDE_GIT_LOG_ALL);
	mpBranches->AddItems(&aszBranches);
	if (!mpBranches->SelectText(szChosen.Text()))
	{
		mpBranches->Select(0);
	}
	aszBranches.Kill();
	szChosen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The log is read again, with the filters as they are.  Its rows stay
// until there are others.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::StartLog(void)
{
	SGitLogCommit*	psSelected;

	psSelected = GetSelectedCommit();
	if (psSelected && mszSelected.Empty())
	{
		mszSelected.Set(psSelected->szHash.Text());
	}
	ShowBranches();
	msFilter.Kill();
	msFilter.Init();
	GetFilter(&msFilter);
	mbReload = false;
	mbReplace = true;
	muiShown = 0;
	mcLog.Start(mpcRepository->GetRoot(), &msFilter);
}


//////////////////////////////////////////////////////////////////////////
//
// The filters as their fields say.  A path can be typed with either
// slash.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::GetFilter(SGitLogFilter* psDest)
{
	CChars	szPath;

	psDest->szText.Set(mpText->GetText());
	psDest->bRegex = mpRegex->IsTicked();
	psDest->bMatchCase = mpMatchCase->IsTicked();
	if (mpBranches->GetSelected() > 0)
	{
		psDest->szBranch.Set(mpBranches->GetSelectedText());
	}
	psDest->szAuthor.Set(mpAuthor->GetText());
	if ((mpDates->GetSelected() >= 0) && (gasIDEGitLogDates[mpDates->GetSelected()].szSince != NULL))
	{
		psDest->szSince.Set(gasIDEGitLogDates[mpDates->GetSelected()].szSince);
	}
	else
	{
		psDest->szSince.Set(mszSince.Text());
		psDest->szUntil.Set(mszUntil.Text());
	}
	szPath.Init(mpPath->GetText());
	szPath.StripWhitespace(true);
	NormaliseGitPath(&szPath);
	if (!szPath.Empty())
	{
		psDest->aszPaths.Add(szPath.Text());
	}
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A row for each commit read since the last look, and in the graph if
// their parents are listed too: under a filter that leaves some out the
// lines would lead nowhere.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::AddRows(void)
{
	if (mbReplace && ((mcLog.NumCommits() > 0) || !mcLog.IsRunning()))
	{
		mbReplace = false;
		mpTable->GetTree()->RemoveAllNodes();
		mpGraph->GetGraph()->Clear();
	}
	for (; muiShown < mcLog.NumCommits(); muiShown++)
	{
		if (msFilter.IsWholeHistory())
		{
			mpGraph->GetGraph()->Add(mcLog.GetCommit(muiShown)->szHash.Text(), mcLog.GetCommit(muiShown)->szParents.Text());
		}
		AddIDECommitRow(mpcContent, mpTable, mcLog.GetCommit(muiShown), (int64)muiShown + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The whole log is there: the commit that was selected is again, and how
// many there are is said.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::LogEnded(void)
{
	if (!mszSelected.Empty())
	{
		if (!SelectCommit(mszSelected.Text()))
		{
			mpDetails->Clear();
		}
		mszSelected.Clear();
	}
	else if (GetSelectedCommit() == NULL)
	{
		mpDetails->Clear();
	}
	ShowCount();
}


void CIDEGitLog::ShowCount(void)
{
	CChars	szText;

	szText.Init();
	if (mcLog.GetErrors()[0] != '\0')
	{
		szText.Append(mcLog.GetErrors(), strcspn(mcLog.GetErrors(), "\n"));
	}
	else
	{
		szText.Append(mcLog.IsLimited() ? "The latest " : "")->Append((uint32)mcLog.NumCommits());
		szText.Append((mcLog.NumCommits() == 1) ? " commit" : " commits");
	}
	mpCount->SetText(szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The commit whose hash starts with szHash selected, and shown beside the
// log.  False if the log hasn't it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitLog::SelectCommit(const char* szHash)
{
	size	uiCommit;

	uiCommit = mcLog.FindCommit(szHash);
	if ((uiCommit == MAX_SIZE) || (uiCommit >= muiShown))
	{
		return false;
	}
	mpTable->GetTree()->SelectNode((int32)uiCommit);
	CommitSelected();
	return true;
}


SGitLogCommit* CIDEGitLog::GetSelectedCommit(void)
{
	int32	iNode;

	iNode = mpTable.IsNotNull() ? mpTable->GetTree()->GetSelectedNode() : TREE_NO_NODE;
	if ((iNode == TREE_NO_NODE) || mbReplace)
	{
		return NULL;
	}
	return mcLog.GetCommit((size)mpTable->GetTree()->GetNodeData(iNode) - 1);
}


void CIDEGitLog::CommitSelected(void)
{
	SGitLogCommit*	psCommit;

	psCommit = GetSelectedCommit();
	if (psCommit && mpcRepository)
	{
		mpDetails->ShowCommit(mpcRepository, psCommit->szHash.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going.  The filters stay as they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::Clear(void)
{
	mcLog.Stop();
	mpcRepository = NULL;
	mszSeen.Clear();
	mszSelected.Clear();
	mbReplace = false;
	muiShown = 0;
	if (mpTable.IsNotNull())
	{
		mpTable->GetTree()->RemoveAllNodes();
		mpGraph->GetGraph()->Clear();
		mpDetails->Clear();
		mpRepositories->RemoveAllItems();
		mpCount->SetText("");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE has done something to the repository: its log is read again,
// as a fetch brings commits its status doesn't show.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::RepositoryChanged(CGitRepository* pcRepository)
{
	mbReload |= pcRepository == mpcRepository;
}


void CIDEGitLog::Typed(void)
{
	miTypedTime = GetDebugTickCount();
	mpcContent->GetWindow()->RequestTick(IDE_GIT_LOG_TYPING);
}


void CIDEGitLog::FilterChosen(void)
{
	miTypedTime = 0;
	mbReload = true;
	mpcContent->GetWindow()->RequestTick(0);
}


void CIDEGitLog::DateChosen(void)
{
	if ((mpDates->GetSelected() >= 0) && (gasIDEGitLogDates[mpDates->GetSelected()].szSince == NULL))
	{
		mpcContent->GetWindow()->Post(this, &CIDEGitLog::AskDates);
		return;
	}
	FilterChosen();
}


//////////////////////////////////////////////////////////////////////////
//
// Date's Select...: the dates the commits are from and to, as git reads
// them, either left empty for none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::AskDates(void)
{
	CTextField*	pcSince;
	CTextField*	pcUntil;

	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Commits by Date");
	pcSince = &mpDialog->AddTextField("After", mszSince.Text());
	pcUntil = &mpDialog->AddTextField("Before", mszUntil.Text());
	if (mpDialog->Show())
	{
		mszSince.Set(pcSince->GetText());
		mszUntil.Set(pcUntil->GetText());
	}
	mpDialog = NULL;
	FilterChosen();
}


void CIDEGitLog::RepositoryChosen(void)
{
	CGitRepository*	pcChosen;

	pcChosen = mpcContent->GetGitStatus()->GetGit()->GetRepository((size)mpRepositories->GetSelected());
	if (pcChosen && (pcChosen != mpcRepository))
	{
		mpcRepository = pcChosen;
		mszSelected.Clear();
		mpDetails->Clear();
		FilterChosen();
	}
}


void CIDEGitLog::Refresh(void) { FilterChosen(); }
bool CIDEGitLog::HasCommit(void) { return GetSelectedCommit() != NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Copy Revision Number: the commit's whole hash.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::CopyHash(void)
{
	if (HasCommit())
	{
		mpcContent->GetWindow()->GetClipboard()->SetText(GetSelectedCommit()->szHash.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A branch made at the selected commit, or the commit checked out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::NewBranch(void)
{
	CChars	szHash;
	CChars	szSaid;

	if (HasCommit())
	{
		szHash.Init(GetSelectedCommit()->szHash);
		szSaid.Init();
		szSaid.Append(szHash.Text(), IDE_GIT_SHORT_HASH);
		mpcContent->GetGitBranches()->NewBranch(mpcRepository, szHash.Text(), szSaid.Text());
		szSaid.Kill();
		szHash.Kill();
	}
}


void CIDEGitLog::CheckoutRevision(void)
{
	if (HasCommit())
	{
		mpcContent->GetGitBranches()->CheckoutRevision(mpcRepository, GetSelectedCommit()->szHash.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What changes the branch checked out (CIDEGitLogCommands).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitLog::CanPick(void) { return HasCommit() && mpcContent->GetGitLogCommands()->CanPick(mpcRepository, GetSelectedCommit()); }
bool CIDEGitLog::CanReset(void) { return HasCommit() && mpcContent->GetGitLogCommands()->CanReset(mpcRepository); }
bool CIDEGitLog::CanUndo(void) { return HasCommit() && mpcContent->GetGitLogCommands()->CanUndo(mpcRepository, GetSelectedCommit()); }


void CIDEGitLog::CherryPick(void)
{
	if (CanPick())
	{
		mpcContent->GetGitLogCommands()->Pick(mpcRepository, GetSelectedCommit(), false);
	}
}


void CIDEGitLog::Revert(void)
{
	if (CanPick())
	{
		mpcContent->GetGitLogCommands()->Pick(mpcRepository, GetSelectedCommit(), true);
	}
}


void CIDEGitLog::Reset(void)
{
	if (CanReset())
	{
		mpcContent->GetGitLogCommands()->Reset(mpcRepository, GetSelectedCommit());
	}
}


void CIDEGitLog::Undo(void)
{
	if (CanUndo())
	{
		mpcContent->GetGitLogCommands()->Undo(mpcRepository, GetSelectedCommit());
	}
}


void CIDEGitLog::EditMessage(void)
{
	if (CanReset())
	{
		mpcContent->GetGitLogCommands()->EditMessage(mpcRepository, GetSelectedCommit());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the log shown is the repository's as it is now, by its filters
// as they are, or it can't be seen: for scripted runs to wait for.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitLog::IsShown(void)
{
	CChars	szNow;
	bool	bResult;

	if (mpTab.IsNull() || !mpcContent->GetGitWindow()->IsTabVisible(mpTab))
	{
		return true;
	}
	if ((mpcRepository == NULL) || mbReload || mbReplace || mcLog.IsRunning() || (miTypedTime != 0))
	{
		return false;
	}
	szNow.Init();
	ReadRepository(&szNow);
	bResult = szNow.Equals(mszSeen);
	szNow.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose log it is, the rows, "> " before the selected one, and each row's
// lane in the graph of how many, if it is drawn, for scripted runs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::Print(CChars* pszDest)
{
	size	i;

	pszDest->Append("Of ")->Append(mpRepositories->GetSelectedText())->Append(mpRepositories->IsEnabled() ? "" : ", the only one")->Append('\n');
	PrintIDECommitRows(mpTable, pszDest);
	pszDest->Append(mpCount->GetText())->Append('\n');
	if (mpGraph->GetGraph()->NumRows() > 0)
	{
		pszDest->Append("Lanes");
		for (i = 0; i < mpGraph->GetGraph()->NumRows(); i++)
		{
			pszDest->Append(' ')->Append(mpGraph->GetGraph()->GetLane(i))->Append('/')->Append(mpGraph->GetGraph()->GetWidth(i));
		}
		pszDest->Append('\n');
	}
}


Ptr<CTextField> CIDEGitLog::GetTextField(void) const { return mpText; }
Ptr<CTextField> CIDEGitLog::GetAuthorField(void) const { return mpAuthor; }
Ptr<CTextField> CIDEGitLog::GetPathField(void) const { return mpPath; }
Ptr<CComboBox> CIDEGitLog::GetBranchBox(void) const { return mpBranches; }
Ptr<CComboBox> CIDEGitLog::GetDateBox(void) const { return mpDates; }
Ptr<CCheckBox> CIDEGitLog::GetRegexBox(void) const { return mpRegex; }
Ptr<CCheckBox> CIDEGitLog::GetMatchCaseBox(void) const { return mpMatchCase; }
Ptr<CTreeTable> CIDEGitLog::GetTable(void) const { return mpTable; }
Ptr<CIDEGitCommitPane> CIDEGitLog::GetDetails(void) const { return mpDetails; }
Ptr<CCommandSet> CIDEGitLog::GetCommands(void) const { return mpCommands; }

