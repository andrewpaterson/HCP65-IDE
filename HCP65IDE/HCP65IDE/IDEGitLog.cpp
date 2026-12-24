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
#include "SupportLib/ColourARGB32.h"
#include "GitLib/GitBlame.h"
#include "IDEContent.h"
#include "IDEGitLog.h"


#define IDE_GIT_LOG_POLL			20		//Milliseconds between looks at git while it writes the log.
#define IDE_GIT_LOG_TYPING			400		//After the last character typed in a filter before it is applied.
#define IDE_GIT_LOG_AUTHOR_WIDTH	150
#define IDE_GIT_LOG_DATE_WIDTH		130
#define IDE_GIT_LOG_SUBJECT_WIDTH	400
#define IDE_GIT_LOG_SHARE			(SPLIT_CONTAINER_WHOLE * 2 / 3)
#define IDE_GIT_LOG_TEXT_COLUMNS	16
#define IDE_GIT_LOG_FIELD_COLUMNS	10
#define IDE_GIT_LOG_GAP				8		//Pixels between the filters.
#define IDE_GIT_LOG_ALL				"All branches"

//The names at a commit: the branch checked out, the other branches, the remotes' and the tags.
#define IDE_GIT_LOG_CURRENT			Set32BitColour((uint8)0xF2, (uint8)0xC5, (uint8)0x5C)
#define IDE_GIT_LOG_BRANCH			Set32BitColour((uint8)0x6A, (uint8)0xAB, (uint8)0x73)
#define IDE_GIT_LOG_REMOTE			Set32BitColour((uint8)0xB3, (uint8)0x89, (uint8)0xC5)
#define IDE_GIT_LOG_TAG				Set32BitColour((uint8)0x8A, (uint8)0x8E, (uint8)0x95)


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
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTable->AddColumn("Subject", IDE_GIT_LOG_SUBJECT_WIDTH);
	mpTable->AddColumn("Author", IDE_GIT_LOG_AUTHOR_WIDTH);
	mpTable->AddColumn("Date", IDE_GIT_LOG_DATE_WIDTH);
	mpTable->SetNamesStretch(true);
	mpTable->GetTree()->GetSelectionEvent()->Add(this, &CIDEGitLog::CommitSelected);
	CreateMenu(mpMenu);
	mpMenu->AddItem(mpCommands->Add("Log.CopyHash", "Copy Revision Number", "", Ptr<CImageCel>(), this, &CIDEGitLog::CopyHash));
	mpCommands->Find("Log.CopyHash")->SetEnabledCheck(this, &CIDEGitLog::HasCommit);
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
	CArrayChars	aszBranches;
	CChars		szChosen;

	szChosen.Init(mpBranches->GetSelectedText());
	aszBranches.Init();
	mpcRepository->ReadBranches(&aszBranches);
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
// A row for each commit read since the last look.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::AddRows(void)
{
	if (mbReplace && ((mcLog.NumCommits() > 0) || !mcLog.IsRunning()))
	{
		mbReplace = false;
		mpTable->GetTree()->RemoveAllNodes();
	}
	for (; muiShown < mcLog.NumCommits(); muiShown++)
	{
		AddRow(muiShown);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "[main] [origin/main] Subject", each name in its kind's colour, the
// author and the date.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::AddRow(size uiCommit)
{
	Ptr<CTreeContainer>	pTree;
	SGitLogCommit*		psCommit;
	SGitRef*			psRef;
	CArrayGitRefs		asRefs;
	CArraySize			auiEnds;
	CChars				szText;
	ARGB32				sColour;
	size				uiStart;
	size				i;
	int32				iNode;

	pTree = mpTable->GetTree();
	psCommit = mcLog.GetCommit(uiCommit);
	asRefs.Init();
	ReadGitRefs(psCommit->szRefs.Text(), &asRefs);
	auiEnds.Init();
	szText.Init();
	for (i = 0; i < asRefs.NumElements(); i++)
	{
		szText.Append('[')->Append(asRefs.Get(i)->szName)->Append(']');
		auiEnds.Add(szText.Length());
		szText.Append(' ');
	}
	szText.Append(psCommit->szSubject);
	iNode = pTree->AddNode(TREE_NO_NODE, szText.Text(), NULL, (int64)uiCommit + 1);
	uiStart = 0;
	for (i = 0; i < asRefs.NumElements(); i++)
	{
		psRef = asRefs.Get(i);
		sColour = psRef->bCurrent ? IDE_GIT_LOG_CURRENT : ((psRef->eKind == GRK_Remote) ? IDE_GIT_LOG_REMOTE : ((psRef->eKind == GRK_Tag) ? IDE_GIT_LOG_TAG : IDE_GIT_LOG_BRANCH));
		pTree->AddNodeRange(iNode, uiStart, auiEnds.GetValue(i) - uiStart, mpcContent->GetFontColours()->GetFont(sColour));
		uiStart = auiEnds.GetValue(i) + 1;
	}
	szText.Kill();
	auiEnds.Kill();
	KillRecords(&asRefs);

	mpTable->SetCellText(iNode, 1, psCommit->szAuthor.Text());
	szText.Init();
	FormatGitDate(psCommit->iTime, psCommit->iZone, true, &szText);
	mpTable->SetCellText(iNode, 2, szText.Text());
	szText.Kill();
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
// Whose log it is, then the rows, "> " before the selected one, for
// scripted runs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLog::Print(CChars* pszDest)
{
	Ptr<CTreeContainer>	pTree;
	int32				iNode;

	pszDest->Append("Of ")->Append(mpRepositories->GetSelectedText())->Append(mpRepositories->IsEnabled() ? "" : ", the only one")->Append('\n');
	pTree = mpTable->GetTree();
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		pszDest->Append((iNode == pTree->GetSelectedNode()) ? "> " : "  ");
		pTree->GetNodeText(iNode, pszDest);
		pszDest->Append(" | ")->Append(mpTable->GetCellText(iNode, 1))->Append(" | ")->Append(mpTable->GetCellText(iNode, 2))->Append('\n');
	}
	pszDest->Append(mpCount->GetText())->Append('\n');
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

