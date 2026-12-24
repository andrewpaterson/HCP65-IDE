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
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDEGitUpdate.h"


#define IDE_GIT_SETTINGS_TAG		"Git"
#define IDE_GIT_UPDATE_ATTRIBUTE	"Update"

#define IDE_GIT_UPDATE_WIDTH		520
#define IDE_GIT_PULL_WIDTH			480


//The methods, in EIDEGitUpdateMethod's order: as the settings file has them, and as they are shown.
static const char* gaszGitUpdateNames[IGU_NumMethods] = { "Ask", "Merge", "Rebase" };
static const char* gaszGitUpdateTexts[IGU_NumMethods] =
{
	"Ask the next time",
	"Merge them into the current branch",
	"Rebase the current branch onto them",
};


const char* GetIDEGitUpdateMethodName(EIDEGitUpdateMethod eMethod) { return gaszGitUpdateNames[eMethod]; }
const char* GetIDEGitUpdateMethodText(EIDEGitUpdateMethod eMethod) { return gaszGitUpdateTexts[eMethod]; }


bool FindIDEGitUpdateMethod(const char* szName, EIDEGitUpdateMethod* peDest)
{
	size	i;

	for (i = 0; szName && (i < IGU_NumMethods); i++)
	{
		if (StringCompare(gaszGitUpdateNames[i], szName) == 0)
		{
			*peDest = (EIDEGitUpdateMethod)i;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	meMethod = IGU_Ask;
	meTask = IGUT_None;
	mapcWaiting.Init();
	mpcStopped = NULL;
	maszDone.Init();
	maszCurrent.Init();
	maszStopped.Init();
	maszFailed.Init();
	maszPassedBy.Init();
	mapcPulled.Init();
	PostInit();
}


void CIDEGitUpdate::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(EIDEGitUpdateMethod, meMethod);
	U_Unknown(EIDEGitUpdateTask, meTask);
	U_Unknown(CArrayTemplate<CGitTask*>, mapcWaiting);
	U_Pointer(mpcStopped);
	U_Unknown(CArrayChars, maszDone);
	U_Unknown(CArrayChars, maszCurrent);
	U_Unknown(CArrayChars, maszStopped);
	U_Unknown(CArrayChars, maszFailed);
	U_Unknown(CArrayChars, maszPassedBy);
	M_Pointer(mpDialog);
	U_Unknown(CArrayTemplate<CGitRepository*>, mapcPulled);
	M_Pointer(mpRepository);
	M_Pointer(mpRemote);
	M_Pointer(mpBranch);
	M_Pointer(mpRebase);
	M_Pointer(mpFastForward);
	M_Pointer(mpProblem);
}


void CIDEGitUpdate::Free(void)
{
	ForgetWaiting();
	mapcPulled.Kill();
	maszPassedBy.Kill();
	maszFailed.Kill();
	maszStopped.Kill();
	maszCurrent.Kill();
	maszDone.Kill();
	mapcWaiting.Kill();
}


void CIDEGitUpdate::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Git.Update", "Update Project...", "Control+T", Ptr<CImageCel>(), this, &CIDEGitUpdate::UpdateProject)->SetEnabledCheck(this, &CIDEGitUpdate::CanStart);
	pCommands->AddPosted("Git.Pull", "Pull...", "", Ptr<CImageCel>(), this, &CIDEGitUpdate::Pull)->SetEnabledCheck(this, &CIDEGitUpdate::CanStart);
	pCommands->Add("Git.Fetch", "Fetch", "", Ptr<CImageCel>(), this, &CIDEGitUpdate::Fetch)->SetEnabledCheck(this, &CIDEGitUpdate::CanStart);
}


void CIDEGitUpdate::AddGitItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Git.Update"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Git.Pull"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Git.Fetch"));
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::Clear(void)
{
	ForgetWaiting();
	mpcStopped = NULL;
	meTask = IGUT_None;
}


void CIDEGitUpdate::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;

	pcTag = pcSettings->GetTag(IDE_GIT_SETTINGS_TAG);
	if (pcTag)
	{
		FindIDEGitUpdateMethod(pcTag->GetStringAttribute(IDE_GIT_UPDATE_ATTRIBUTE), &meMethod);
	}
}


void CIDEGitUpdate::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_GIT_SETTINGS_TAG);
	pcWriter->Attribute(IDE_GIT_UPDATE_ATTRIBUTE, GetIDEGitUpdateMethodName(meMethod));
	pcWriter->End();
}


EIDEGitUpdateMethod CIDEGitUpdate::GetMethod(void) const { return meMethod; }


void CIDEGitUpdate::SetMethod(EIDEGitUpdateMethod eMethod)
{
	meMethod = eMethod;
	mpcContent->GetSettings()->WriteSettings();
}


bool CIDEGitUpdate::CanStart(void) { return (meTask == IGUT_None) && (mpcContent->GetGitStatus()->GetGit()->NumRepositories() > 0); }


//////////////////////////////////////////////////////////////////////////
//
// Every repository's remotes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::Fetch(void)
{
	CGitRepositories*	pcGit;
	CGitTask*			pcTask;
	CArrayChars			aszRemotes;
	size				i;

	if (!CanStart())
	{
		return;
	}
	mpcContent->GetGitStatus()->ReadGitStatus();
	Begin(IGUT_Fetch);
	pcGit = mpcContent->GetGitStatus()->GetGit();
	for (i = 0; i < pcGit->NumRepositories(); i++)
	{
		aszRemotes.Init();
		ReadGitRemotes(pcGit->GetRepository(i), &aszRemotes);
		if (aszRemotes.NumElements() == 0)
		{
			PassBy(pcGit->GetRepository(i), "it has no remote");
		}
		else
		{
			pcTask = NewMalloc<CGitFetchTask>();
			((CGitFetchTask*)pcTask)->Init(pcGit->GetRepository(i));
			mapcWaiting.Add(&pcTask);
		}
		aszRemotes.Kill();
	}
	RunNext();
}


//////////////////////////////////////////////////////////////////////////
//
// Every repository's branch given its upstream's commits, asking how the
// first time.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::UpdateProject(void)
{
	CGitRepositories*	pcGit;
	CGitRepository*		pcRepository;
	CGitTask*			pcTask;
	CChars				szWhy;
	CChars				szRemote;
	CChars				szBranch;
	size				i;

	if (!CanStart() || ((meMethod == IGU_Ask) && !AskMethod()))
	{
		return;
	}
	mpcContent->GetGitStatus()->ReadGitStatus();  //It may have changed since: git can be used outside the IDE.
	Begin(IGUT_Update);
	pcGit = mpcContent->GetGitStatus()->GetGit();
	for (i = 0; i < pcGit->NumRepositories(); i++)
	{
		pcRepository = pcGit->GetRepository(i);
		szWhy.Init();
		if (FindWhyNot(pcRepository, &szWhy))
		{
			PassBy(pcRepository, szWhy.Text());
			szWhy.Kill();
			continue;
		}
		szWhy.Kill();
		szRemote.Init();
		szBranch.Init();
		if (SplitGitUpstream(pcRepository, pcRepository->GetStatus()->GetUpstream(), &szRemote, &szBranch))
		{
			pcTask = NewMalloc<CGitUpdateTask>();
			((CGitUpdateTask*)pcTask)->Init(pcRepository, "Update", szRemote.Text(), pcRepository->GetStatus()->GetUpstream(), (meMethod == IGU_Rebase) ? GUP_Rebase : GUP_Merge);
			mapcWaiting.Add(&pcTask);
		}
		else
		{
			PassBy(pcRepository, (pcRepository->GetStatus()->GetUpstream()[0] == '\0') ? "its branch has no upstream" : "its branch follows a local one");
		}
		szBranch.Kill();
		szRemote.Kill();
	}
	RunNext();
}


//////////////////////////////////////////////////////////////////////////
//
// Merge or rebase, kept for the next time.  False if Cancel was clicked.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitUpdate::AskMethod(void)
{
	Ptr<CComboBox>	pMethod;
	bool			bResult;

	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Update Project");
	pMethod = mpDialog->AddComboBox("The remote's commits:", &gaszGitUpdateTexts[IGU_Merge], IGU_NumMethods - IGU_Merge, 0);
	mpDialog->GetForm()->AddText("Settings' Git page changes this.", true);
	mpDialog->SetOKCaption("Update");
	bResult = mpDialog->Show(IDE_GIT_UPDATE_WIDTH);
	if (bResult)
	{
		SetMethod((EIDEGitUpdateMethod)(IGU_Merge + pMethod->GetSelected()));
	}
	mpDialog = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the repository is in no state to be given commits, and why.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitUpdate::FindWhyNot(CGitRepository* pcRepository, CChars* pszWhy)
{
	if (pcRepository->GetOperation() != GOP_None)
	{
		pszWhy->Append("a ")->Append(GetGitOperationNoun(pcRepository->GetOperation()))->Append(" is under way");
	}
	else if (pcRepository->GetStatus()->NumConflicts() > 0)
	{
		pszWhy->Append("it has files in conflict");
	}
	else if (pcRepository->GetStatus()->IsDetached())
	{
		pszWhy->Append("no branch is checked out");
	}
	return !pszWhy->Empty();
}


void CIDEGitUpdate::PassBy(CGitRepository* pcRepository, const char* szWhy)
{
	CChars	sz;

	sz.Init(FindPathFileName(pcRepository->GetRoot()));
	sz.Append(" (")->Append(szWhy)->Append(')');
	maszPassedBy.Add(sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Pull dialog: a repository with a remote, the active file's to begin
// with, and the branch its current one follows.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::Pull(void)
{
	CGitTask*	pcTask;
	CChars		szFrom;
	EGitUpdate	eUpdate;

	if (!CanStart())
	{
		return;
	}
	mpcContent->GetGitStatus()->ReadGitStatus();
	CreatePullDialog();
	if (mapcPulled.NumElements() == 0)
	{
		mpcContent->ShowStatus("There is nothing to pull from: no repository has a remote.");
	}
	else if (mpDialog->Show(IDE_GIT_PULL_WIDTH))
	{
		Begin(IGUT_Pull);
		eUpdate = mpRebase->IsTicked() ? GUP_Rebase : (mpFastForward->IsTicked() ? GUP_FastForward : GUP_Merge);
		szFrom.Init(mpRemote->GetSelectedText());
		szFrom.Append('/')->Append(mpBranch->GetSelectedText());
		pcTask = NewMalloc<CGitUpdateTask>();
		((CGitUpdateTask*)pcTask)->Init(GetPulled(), "Pull", mpRemote->GetSelectedText(), szFrom.Text(), eUpdate);
		mapcWaiting.Add(&pcTask);
		szFrom.Kill();
		RunNext();
	}
	mpRepository->GetSelectionEvent()->Remove(this);
	mpRemote->GetSelectionEvent()->Remove(this);
	mpRebase->GetChangeEvent()->Remove(this);
	mpFastForward->GetChangeEvent()->Remove(this);
	mpRepository = NULL;
	mpRemote = NULL;
	mpBranch = NULL;
	mpRebase = NULL;
	mpFastForward = NULL;
	mpProblem = NULL;
	mpDialog = NULL;
	mapcPulled.ReInit();
}


void CIDEGitUpdate::CreatePullDialog(void)
{
	CGitRepositories*	pcGit;
	CGitRepository*		pcRepository;
	CArrayChars			aszRemotes;
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;
	size				i;
	int32				iCurrent;

	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Pull");
	pWindow = mpDialog->GetWindow();
	pTheme = mpcContent->GetTheme();
	OTMallocHeld<CComboBox>(mpRepository, pWindow, pTheme);
	OTMallocHeld<CComboBox>(mpRemote, pWindow, pTheme);
	OTMallocHeld<CComboBox>(mpBranch, pWindow, pTheme);
	mpRepository->SetAlignment(CSH_Stretch, CSV_Center);
	mpRemote->SetAlignment(CSH_Stretch, CSV_Center);
	mpBranch->SetAlignment(CSH_Stretch, CSV_Center);
	mpDialog->AddEditor("Repository:", mpRepository);
	mpDialog->AddEditor("Remote:", mpRemote);
	mpDialog->AddEditor("Branch:", mpBranch);
	mpRebase = mpDialog->AddCheckBox("Rebase onto it, rather than merging it (--rebase)", false);
	mpFastForward = mpDialog->AddCheckBox("Only by a fast-forward (--ff-only)", false);
	mpProblem = mpDialog->GetForm()->AddText("", true);

	pcGit = mpcContent->GetGitStatus()->GetGit();
	iCurrent = 0;
	for (i = 0; i < pcGit->NumRepositories(); i++)
	{
		pcRepository = pcGit->GetRepository(i);
		aszRemotes.Init();
		ReadGitRemotes(pcRepository, &aszRemotes);
		if (aszRemotes.NumElements() > 0)
		{
			if (pcRepository == mpcContent->GetGitStatus()->FindCurrentRepository())
			{
				iCurrent = (int32)mapcPulled.NumElements();
			}
			mapcPulled.Add(&pcRepository);
			mpRepository->AddItem(FindPathFileName(pcRepository->GetRoot()));
		}
		aszRemotes.Kill();
	}
	mpRepository->GetSelectionEvent()->Add(this, &CIDEGitUpdate::RepositoryChosen);
	mpRemote->GetSelectionEvent()->Add(this, &CIDEGitUpdate::RemoteChosen);
	mpRebase->GetChangeEvent()->Add(this, &CIDEGitUpdate::RebaseChanged);
	mpFastForward->GetChangeEvent()->Add(this, &CIDEGitUpdate::FastForwardChanged);
	if (mapcPulled.NumElements() > 0)
	{
		mpRepository->Select(iCurrent);
		mpRepository->SetEnabled(mapcPulled.NumElements() > 1);
		mpDialog->SetFirstEditor(mpRepository->IsEnabled() ? mpRepository : mpRemote);
		RepositoryChosen();
	}
	mpDialog->SetOKCaption("Pull");
	mpDialog->SetApprover(this, &CIDEGitUpdate::ApprovePull);
}


CGitRepository* CIDEGitUpdate::GetPulled(void) { return *mapcPulled.Get((size)mpRepository->GetSelected()); }


//////////////////////////////////////////////////////////////////////////
//
// The repository's remotes, the one its branch follows a branch of chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::RepositoryChosen(void)
{
	CArrayChars	aszRemotes;
	CChars		szRemote;
	CChars		szBranch;

	aszRemotes.Init();
	ReadGitRemotes(GetPulled(), &aszRemotes);
	mpRemote->RemoveAllItems();
	mpRemote->AddItems(&aszRemotes);
	mpRemote->Select(0);
	szRemote.Init();
	szBranch.Init();
	if (SplitGitUpstream(GetPulled(), GetPulled()->GetStatus()->GetUpstream(), &szRemote, &szBranch))
	{
		mpRemote->SelectText(szRemote.Text());
	}
	szBranch.Kill();
	szRemote.Kill();
	aszRemotes.Kill();
	RemoteChosen();
}


//////////////////////////////////////////////////////////////////////////
//
// The remote's branches, the one the current branch follows chosen, or
// the one of its name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::RemoteChosen(void)
{
	CGitBranches	cBranches;
	SGitBranch*		psBranch;
	CChars			szPrefix;
	size			i;

	szPrefix.Init(mpRemote->GetSelectedText());
	szPrefix.Append('/');
	cBranches.Init();
	cBranches.Read(GetPulled());
	mpBranch->RemoveAllItems();
	for (i = 0; i < cBranches.NumBranches(); i++)
	{
		psBranch = cBranches.GetBranch(i);
		if (psBranch->bRemote && psBranch->szName.StartsWith(szPrefix.Text()))
		{
			mpBranch->AddItem(psBranch->szName.Text() + szPrefix.Length());
		}
	}
	mpBranch->Select(0);
	mpBranch->SelectText(GetPulled()->GetStatus()->GetBranch());
	for (i = 0; i < mpBranch->NumItems(); i++)
	{
		szPrefix.Set(mpRemote->GetSelectedText());
		szPrefix.Append('/')->Append(mpBranch->GetItemText(i));
		if (szPrefix.Equals(GetPulled()->GetStatus()->GetUpstream()))
		{
			mpBranch->Select((int32)i);
		}
	}
	cBranches.Kill();
	szPrefix.Kill();
}


void CIDEGitUpdate::RebaseChanged(void)
{
	if (mpRebase->IsTicked())
	{
		mpFastForward->SetTicked(false);
	}
}


void CIDEGitUpdate::FastForwardChanged(void)
{
	if (mpFastForward->IsTicked())
	{
		mpRebase->SetTicked(false);
	}
}


bool CIDEGitUpdate::ApprovePull(void)
{
	CChars	szWhy;
	CChars	szProblem;
	bool	bResult;

	szWhy.Init();
	szProblem.Init();
	if (FindWhyNot(GetPulled(), &szWhy))
	{
		szProblem.Append("It can't be pulled into: ")->Append(szWhy)->Append('.');
	}
	else if (mpBranch->GetSelected() < 0)
	{
		szProblem.Append("No branch of this remote is known.  Git, Fetch finds what it has.");
	}
	mpProblem->SetText(szProblem.Text());
	bResult = szProblem.Empty();
	szProblem.Kill();
	szWhy.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The tasks waiting are run one after another, and what came of each is
// kept for the status line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::Begin(EIDEGitUpdateTask eTask)
{
	ForgetWaiting();
	meTask = eTask;
	mpcStopped = NULL;
	maszDone.ReInit();
	maszCurrent.ReInit();
	maszStopped.ReInit();
	maszFailed.ReInit();
	maszPassedBy.ReInit();
}


void CIDEGitUpdate::RunNext(void)
{
	CGitTask*	pcTask;

	if (mapcWaiting.NumElements() == 0)
	{
		ShowDone();
		meTask = IGUT_None;
		return;
	}
	pcTask = *mapcWaiting.Get(0);
	mapcWaiting.RemoveAt(0);
	if (!mpcContent->GetGitCommands()->Run(pcTask, this, meTask != IGUT_Fetch))
	{
		ForgetWaiting();
		meTask = IGUT_None;
	}
}


void CIDEGitUpdate::ForgetWaiting(void)
{
	CGitTask*	pcTask;
	size		i;

	for (i = 0; i < mapcWaiting.NumElements(); i++)
	{
		pcTask = *mapcWaiting.Get(i);
		SafeKill(pcTask);
	}
	mapcWaiting.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// One that failed doesn't keep the rest from being done; one cancelled
// does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::GitTaskEnded(CGitTask* pcTask)
{
	if (pcTask->WasCancelled())
	{
		mpcContent->GetGitCommands()->ShowFailure(pcTask);
		ForgetWaiting();
		meTask = IGUT_None;
		return;
	}
	if (!pcTask->Succeeded())
	{
		mpcContent->GetGitCommands()->ShowFailure(pcTask);
		maszFailed.Add(FindPathFileName(pcTask->GetRepository()->GetRoot()));
	}
	else if (meTask == IGUT_Fetch)
	{
		FetchEnded(pcTask);
	}
	else
	{
		UpdateEnded((CGitUpdateTask*)pcTask);
	}
	RunNext();
}


void CIDEGitUpdate::FetchEnded(CGitTask* pcTask)
{
	CChars	sz;
	int32	iBehind;

	sz.Init(FindPathFileName(pcTask->GetRepository()->GetRoot()));
	iBehind = pcTask->GetRepository()->GetStatus()->GetBehind();
	if (iBehind > 0)
	{
		sz.Append(" (")->Append(iBehind)->Append((iBehind == 1) ? " commit to pull)" : " commits to pull)");
	}
	maszDone.Add(sz.Text());
	sz.Kill();
}


void CIDEGitUpdate::UpdateEnded(CGitUpdateTask* pcTask)
{
	CChars	sz;

	sz.Init(FindPathFileName(pcTask->GetRepository()->GetRoot()));
	if (pcTask->StoppedOnConflicts())
	{
		maszStopped.Add(sz.Text());
		mpcStopped = mpcStopped ? mpcStopped : pcTask->GetRepository();
	}
	else if (pcTask->NumCommits() == 0)
	{
		maszCurrent.Add(sz.Text());
	}
	else
	{
		sz.Append(" (")->Append((uint64)pcTask->NumCommits())->Append((pcTask->NumCommits() == 1) ? " commit, " : " commits, ");
		sz.Append((uint64)pcTask->NumFiles())->Append((pcTask->NumFiles() == 1) ? " file)" : " files)");
		maszDone.Add(sz.Text());
	}
	sz.Kill();
}


static void AppendIDEGitNames(CChars* pszDest, const char* szSays, CArrayChars* paszNames)
{
	if (paszNames->NumElements() > 0)
	{
		pszDest->Append(pszDest->Empty() ? "" : "  ")->Append(szSays);
		paszNames->Join(pszDest, ", ", " and ");
		pszDest->Append('.');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What came to every repository, on the status line.  One that failed
// alone is there already, with what git said.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitUpdate::ShowDone(void)
{
	CChars		szStatus;
	const char*	szDone;

	if ((maszFailed.NumElements() == 0) || (maszDone.NumElements() + maszCurrent.NumElements() + maszStopped.NumElements() + maszPassedBy.NumElements() > 0))
	{
		szDone = (meTask == IGUT_Fetch) ? "Fetched " : ((meTask == IGUT_Pull) ? "Pulled into " : "Updated ");
		szStatus.Init();
		AppendIDEGitNames(&szStatus, szDone, &maszDone);
		AppendIDEGitNames(&szStatus, "Already up to date: ", &maszCurrent);
		AppendIDEGitNames(&szStatus, "Stopped with conflicts: ", &maszStopped);
		AppendIDEGitNames(&szStatus, "Failed, as Git's Console says: ", &maszFailed);
		AppendIDEGitNames(&szStatus, "Passed by: ", &maszPassedBy);
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
	if (mpcStopped)
	{
		mpcContent->GetGitConflicts()->PostConflicts(mpcStopped);
	}
}

