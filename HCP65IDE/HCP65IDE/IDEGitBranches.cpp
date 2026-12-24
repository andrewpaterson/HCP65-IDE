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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDEGitBranches.h"


//The popup's items that aren't branches.
#define IDE_GIT_NEW_BRANCH		((size)1 << 20)
#define IDE_GIT_REPOSITORIES	((size)1 << 21)		//And the repository's place.

#define IDE_GIT_NAME_WIDTH		440


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpcRepository = NULL;
	mcBranches.Init();
	meTask = IGBT_None;
	mszName.Init();
	maszArguments.Init();
	maszInTheWay.Init();
	PostInit();
}


void CIDEGitBranches::Class(void)
{
	CIDEFeature::Class();
	U_Pointer(mpcRepository);
	U_Unknown(CGitBranches, mcBranches);
	M_Pointer(mpCommands);
	M_Pointer(mpCurrentMenu);
	M_Pointer(mpLocalMenu);
	M_Pointer(mpRemoteMenu);
	M_Pointer(mpPopup);
	M_Pointer(mpDialog);
	M_Pointer(mpName);
	M_Pointer(mpProblem);
	U_Unknown(EIDEGitBranchTask, meTask);
	U_String(mszName);
	U_Unknown(CArrayChars, maszArguments);
	U_Unknown(CArrayChars, maszInTheWay);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::Free(void)
{
	if (mpPopup.IsNotNull())
	{
		mpPopup->GetChosenEvent()->Remove(this);
	}
	maszInTheWay.Kill();
	maszArguments.Kill();
	mszName.Kill();
	mcBranches.Kill();
}


void CIDEGitBranches::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Git.Branches", "Branches...", "", Ptr<CImageCel>(), this, &CIDEGitBranches::ShowPopup)->SetEnabledCheck(this, &CIDEGitBranches::HasRepository);
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::Clear(void)
{
	if (mpPopup.IsNotNull())
	{
		mpPopup->Close();
	}
	mpcRepository = NULL;
	meTask = IGBT_None;
}


bool CIDEGitBranches::HasRepository(void) { return mpcContent->GetGitStatus()->FindCurrentRepository() != NULL; }


void CIDEGitBranches::ShowPopup(void)
{
	if (HasRepository())
	{
		ShowPopupOf(mpcContent->GetGitStatus()->FindCurrentRepository());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The menus, made the first time the popup is opened.  Their commands
// show dialogs, so are run at the window's next tick, once the popup has
// closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::CreateMenus(void)
{
	Ptr<CCommand>	pCheckout;
	Ptr<CCommand>	pNewFrom;
	Ptr<CCommand>	pMerge;
	Ptr<CCommand>	pPush;
	Ptr<CCommand>	pRename;
	Ptr<CCommand>	pDelete;

	OTMallocHeld<CCommandSet>(mpCommands);
	mpCommands->SetPostWindow(mpcContent->GetWindow());
	pCheckout = mpCommands->AddPosted("Branch.Checkout", "Checkout", "", Ptr<CImageCel>(), this, &CIDEGitBranches::Checkout);
	pNewFrom = mpCommands->AddPosted("Branch.NewFrom", "New Branch from This...", "", Ptr<CImageCel>(), this, &CIDEGitBranches::NewBranchFrom);
	pMerge = mpCommands->AddPosted("Branch.Merge", "Merge into Current", "", Ptr<CImageCel>(), this, &CIDEGitBranches::Merge);
	pPush = mpCommands->AddPosted("Branch.Push", "Push...", "", Ptr<CImageCel>(), this, &CIDEGitBranches::Push);
	pRename = mpCommands->AddPosted("Branch.Rename", "Rename...", "", Ptr<CImageCel>(), this, &CIDEGitBranches::Rename);
	pDelete = mpCommands->AddPosted("Branch.Delete", "Delete", "", Ptr<CImageCel>(), this, &CIDEGitBranches::Delete);

	CreateMenu(mpCurrentMenu);
	mpCurrentMenu->AddItem(pNewFrom);
	mpCurrentMenu->AddItem(pPush);
	mpCurrentMenu->AddItem(pRename);
	CreateMenu(mpLocalMenu);
	mpLocalMenu->AddItem(pCheckout);
	mpLocalMenu->AddItem(pNewFrom);
	mpLocalMenu->AddItem(pMerge);
	mpLocalMenu->AddItem(pPush);
	mpLocalMenu->AddItem(pRename);
	mpLocalMenu->AddItem(pDelete);
	CreateMenu(mpRemoteMenu);
	mpRemoteMenu->AddItem(pCheckout);
	mpRemoteMenu->AddItem(pNewFrom);
	mpRemoteMenu->AddItem(pMerge);
}


//////////////////////////////////////////////////////////////////////////
//
// The repository's branches as they are now, under the toolbar's button.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::ShowPopupOf(CGitRepository* pcRepository)
{
	CGitRepositories*	pcGit;
	Ptr<CButton>		pButton;
	SInt32Vec2			sPosition;
	CChars				szTitle;
	size				i;

	if (mpPopup.IsNotNull())
	{
		mpPopup->Close();
		mpPopup->GetChosenEvent()->Remove(this);
	}
	if (mpCommands.IsNull())
	{
		CreateMenus();
	}
	mpcRepository = pcRepository;
	mcBranches.Read(mpcRepository);

	OTMallocHeld<CChooserPopup>(mpPopup, mpcContent->GetWindow(), mpcContent->GetDialogLook(), mpcContent->GetMatchFont());
	szTitle.Init("Branches of ");
	szTitle.Append(FindPathFileName(mpcRepository->GetRoot()));
	mpPopup->SetTitle(szTitle.Text());
	szTitle.Kill();
	mpPopup->AddFilter();
	mpPopup->AddMenu(mpCurrentMenu);
	mpPopup->AddMenu(mpLocalMenu);
	mpPopup->AddMenu(mpRemoteMenu);
	mpPopup->GetChosenEvent()->Add(this, &CIDEGitBranches::PopupChosen);

	mpPopup->AddItem("New Branch...", NULL, -1, IDE_GIT_NEW_BRANCH);
	if (mcBranches.GetRecent()->NumElements() > 0)
	{
		mpPopup->AddHeading("Recent");
		for (i = 0; i < mcBranches.GetRecent()->NumElements(); i++)
		{
			AddBranchItem(mcBranches.FindBranch(mcBranches.GetRecent()->GetText(i)));
		}
	}
	AddBranches("Local", false);
	AddBranches("Remote", true);
	pcGit = mpcContent->GetGitStatus()->GetGit();
	if (pcGit->NumRepositories() > 1)
	{
		mpPopup->AddHeading("Other repositories");
		for (i = 0; i < pcGit->NumRepositories(); i++)
		{
			if (pcGit->GetRepository(i) != mpcRepository)
			{
				mpPopup->AddItem(FindPathFileName(pcGit->GetRepository(i)->GetRoot()), pcGit->GetRepository(i)->GetStatus()->GetBranch(), -1, IDE_GIT_REPOSITORIES + i);
			}
		}
	}

	pButton = mpcContent->GetGitStatus()->GetBranchButton();
	sPosition = pButton->GetPosition();
	sPosition.y += pButton->GetActualSize().y;
	mpPopup->Open(sPosition, pButton);
}


void CIDEGitBranches::AddBranches(const char* szHeading, bool bRemote)
{
	size	i;
	bool	bHeading;

	bHeading = false;
	for (i = 0; i < mcBranches.NumBranches(); i++)
	{
		if (mcBranches.GetBranch(i)->bRemote == bRemote)
		{
			if (!bHeading)
			{
				mpPopup->AddHeading(szHeading);
				bHeading = true;
			}
			AddBranchItem(mcBranches.GetBranch(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A branch, with what it follows and how far apart they are, dim.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::AddBranchItem(SGitBranch* psBranch)
{
	CChars	szWhere;
	size	uiBranch;

	szWhere.Init(psBranch->bCurrent ? "current" : "");
	if (!psBranch->szUpstream.Empty())
	{
		szWhere.Append(psBranch->bCurrent ? ", " : "")->Append(psBranch->szUpstream);
		if (psBranch->bUpstreamGone)
		{
			szWhere.Append(" (deleted)");
		}
		if (psBranch->iAhead > 0)
		{
			szWhere.Append(", ")->Append(psBranch->iAhead)->Append(" to push");
		}
		if (psBranch->iBehind > 0)
		{
			szWhere.Append(", ")->Append(psBranch->iBehind)->Append(" to pull");
		}
	}
	for (uiBranch = 0; mcBranches.GetBranch(uiBranch) != psBranch; uiBranch++)
	{
	}
	mpPopup->AddItem(psBranch->szName.Text(), szWhere.Text(), -1, uiBranch);
	mpPopup->SetItemMenu(mpPopup->NumItems() - 1, psBranch->bCurrent ? 0 : (psBranch->bRemote ? 2 : 1));
	szWhere.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// New Branch..., or another repository, whose branches are listed
// instead; a branch opens its menu.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::PopupChosen(void)
{
	if (mpPopup->GetChosen()->uiData == IDE_GIT_NEW_BRANCH)
	{
		mpcContent->GetWindow()->Post(this, &CIDEGitBranches::NewBranchClicked);
	}
	else
	{
		mpcContent->GetWindow()->Post(this, &CIDEGitBranches::ShowChosenRepository);  //Not from the event of the popup it replaces.
	}
}


void CIDEGitBranches::ShowChosenRepository(void)
{
	CGitRepository*	pcRepository;
	SGoToItem*		psItem;

	psItem = mpPopup->GetChosen();
	pcRepository = psItem ? mpcContent->GetGitStatus()->GetGit()->GetRepository(psItem->uiData - IDE_GIT_REPOSITORIES) : NULL;
	if (pcRepository)
	{
		ShowPopupOf(pcRepository);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The branch whose menu was clicked in.
//
//////////////////////////////////////////////////////////////////////////
SGitBranch* CIDEGitBranches::GetChosen(void)
{
	SGoToItem*	psItem;

	psItem = (mpcRepository && mpPopup.IsNotNull()) ? mpPopup->GetChosen() : NULL;
	return psItem ? mcBranches.GetBranch(psItem->uiData) : NULL;
}


void CIDEGitBranches::NewBranchClicked(void)
{
	NewBranch(mpcRepository, NULL, NULL);
}


void CIDEGitBranches::NewBranchFrom(void)
{
	SGitBranch*	psBranch;

	psBranch = GetChosen();
	if (psBranch)
	{
		NewBranch(mpcRepository, psBranch->szName.Text(), psBranch->szName.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new branch from szStart, a branch or a commit called szSaid, or from
// what is checked out if it is NULL: its name is asked for, and whether it
// is to be checked out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::NewBranch(CGitRepository* pcRepository, const char* szStart, const char* szSaid)
{
	CChars	szName;
	bool	bCheckout;

	if (pcRepository == NULL)
	{
		return;
	}
	mpcRepository = pcRepository;
	szName.Init();
	bCheckout = true;
	if (AskName("New Branch", szSaid, "Create", &szName, &bCheckout))
	{
		mszName.Set(szName);
		if (bCheckout)
		{
			maszArguments.ReInit();
			maszArguments.Add("switch");
			maszArguments.Add("--no-track");
			maszArguments.Add("--create");
			maszArguments.Add(szName.Text());
			if (szStart)
			{
				maszArguments.Add(szStart);
			}
			RunWorkTree(IGBT_Checkout, false, false);
		}
		else
		{
			RunCommand(IGBT_Other, "New Branch", "branch", "--no-track", szName.Text(), szStart ? szStart : "HEAD");
		}
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A branch's name asked for, pszName what the field starts with.  False
// if Cancel was clicked.  pbCheckout is NULL for one that isn't made.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitBranches::AskName(const char* szTitle, const char* szFrom, const char* szButton, CChars* pszName, bool* pbCheckout)
{
	Ptr<CCheckBox>	pCheckout;
	CChars			szText;
	bool			bResult;

	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szTitle);
	if (szFrom)
	{
		szText.Init("From ");
		szText.Append(szFrom);
		mpDialog->GetForm()->AddText(szText.Text(), true);
		szText.Kill();
	}
	mpName = mpDialog->AddTextField("Name:", pszName->Text());
	if (pbCheckout)
	{
		pCheckout = mpDialog->AddCheckBox("Check it out", *pbCheckout);
	}
	mpProblem = mpDialog->GetForm()->AddText("", true);
	mpDialog->SetOKCaption(szButton);
	mpDialog->SetApprover(this, &CIDEGitBranches::ApproveName);
	bResult = mpDialog->Show(IDE_GIT_NAME_WIDTH);
	if (bResult)
	{
		pszName->Set(mpName->GetText());
		if (pbCheckout)
		{
			*pbCheckout = pCheckout->IsTicked();
		}
	}
	mpProblem = NULL;
	mpName = NULL;
	mpDialog = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name can be a new branch's; if not the dialog says why and
// stays.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitBranches::ApproveName(void)
{
	CGitBranches	cBranches;
	SGitBranch*		psBranch;
	const char*		szProblem;

	szProblem = "";
	if (mpName->GetText()[0] == '\0')
	{
		szProblem = "Type a name.";
	}
	else if (!IsGitBranchName(mpcRepository, mpName->GetText()))
	{
		szProblem = "git doesn't allow this name for a branch.";
	}
	else
	{
		cBranches.Init();
		cBranches.Read(mpcRepository);
		psBranch = cBranches.FindBranch(mpName->GetText());
		if (psBranch && !psBranch->bRemote)
		{
			szProblem = "There is a branch of this name.";
		}
		cBranches.Kill();
	}
	mpProblem->SetText(szProblem);
	return *szProblem == '\0';
}


//////////////////////////////////////////////////////////////////////////
//
// A remote's branch is checked out as a local one of its name that
// follows it, made if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::Checkout(void)
{
	SGitBranch*	psBranch;
	SGitBranch*	psLocal;
	const char*	szLocal;

	psBranch = GetChosen();
	if (psBranch == NULL)
	{
		return;
	}
	maszArguments.ReInit();
	maszArguments.Add("switch");
	mszName.Set(psBranch->szName);
	if (psBranch->bRemote)
	{
		szLocal = strchr(psBranch->szName.Text(), '/');
		szLocal = szLocal ? szLocal + 1 : psBranch->szName.Text();
		mszName.Set(szLocal);
		psLocal = mcBranches.FindBranch(szLocal);
		if ((psLocal == NULL) || psLocal->bRemote)
		{
			maszArguments.Add("--track");
			maszArguments.Add("--create");
			maszArguments.Add(szLocal);
			maszArguments.Add(psBranch->szName.Text());
			RunWorkTree(IGBT_Checkout, false, false);
			return;
		}
	}
	maszArguments.Add(mszName.Text());
	RunWorkTree(IGBT_Checkout, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A commit checked out, on no branch.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::CheckoutRevision(CGitRepository* pcRepository, const char* szHash)
{
	mpcRepository = pcRepository;
	mszName.Clear();
	mszName.Append(szHash, IDE_GIT_SHORT_HASH);
	maszArguments.ReInit();
	maszArguments.Add("switch");
	maszArguments.Add("--detach");
	maszArguments.Add(szHash);
	RunWorkTree(IGBT_Checkout, false, false);
}


void CIDEGitBranches::Merge(void)
{
	SGitBranch*	psBranch;

	psBranch = GetChosen();
	if (psBranch)
	{
		mszName.Set(psBranch->szName);
		maszArguments.ReInit();
		maszArguments.Add("merge");
		maszArguments.Add(mszName.Text());
		RunWorkTree(IGBT_Merge, false, false);
	}
}


void CIDEGitBranches::Push(void)
{
	SGitBranch*	psBranch;

	psBranch = GetChosen();
	if (psBranch)
	{
		mpcContent->GetGitPush()->ShowPush(mpcRepository, psBranch->szName.Text());
	}
}


void CIDEGitBranches::Rename(void)
{
	SGitBranch*	psBranch;
	CChars		szName;

	psBranch = GetChosen();
	if (psBranch)
	{
		szName.Init(psBranch->szName);
		if (AskName("Rename Branch", NULL, "Rename", &szName, NULL))
		{
			mszName.Set(szName);
			RunCommand(IGBT_Other, "Rename Branch", "branch", "--move", psBranch->szName.Text(), szName.Text());
		}
		szName.Kill();
	}
}


void CIDEGitBranches::Delete(void)
{
	SGitBranch*	psBranch;

	psBranch = GetChosen();
	if (psBranch)
	{
		mszName.Set(psBranch->szName);
		RunCommand(IGBT_Delete, "Delete Branch", "branch", "--delete", mszName.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The checkout or the merge maszArguments is, smart or by force once it
// has been refused.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::RunWorkTree(EIDEGitBranchTask eTask, bool bSmart, bool bForce)
{
	CGitWorkTreeTask*	pcTask;
	CChars				szWhy;
	size				i;

	pcTask = NewMalloc<CGitWorkTreeTask>();
	pcTask->Init(mpcRepository, (eTask == IGBT_Merge) ? "Merge" : "Checkout");
	for (i = 0; i < maszArguments.NumElements(); i++)
	{
		pcTask->AddArgument(maszArguments.GetText(i));
		if ((i == 0) && bForce)
		{
			pcTask->AddArgument("--discard-changes");
		}
	}
	if (bSmart)
	{
		szWhy.Init((eTask == IGBT_Merge) ? "changes before merging " : "changes before checking out ");
		szWhy.Append(mszName);
		pcTask->SetSmart(szWhy.Text());
		szWhy.Kill();
	}
	meTask = eTask;
	mpcContent->GetGitCommands()->Run(pcTask, this, true);
}


void CIDEGitBranches::RunCommand(EIDEGitBranchTask eTask, const char* szTitle, const char* szArgument1, const char* szArgument2, const char* szArgument3, const char* szArgument4)
{
	CGitCommandTask*	pcTask;

	pcTask = NewMalloc<CGitCommandTask>();
	pcTask->Init(mpcRepository, szTitle);
	pcTask->AddArgument(szArgument1);
	pcTask->AddArgument(szArgument2);
	if (szArgument3)
	{
		pcTask->AddArgument(szArgument3);
	}
	if (szArgument4)
	{
		pcTask->AddArgument(szArgument4);
	}
	meTask = eTask;
	mpcContent->GetGitCommands()->Run(pcTask, this, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A refusal that can be got round is asked about, at the window's next
// tick: a dialog isn't shown from this one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::GitTaskEnded(CGitTask* pcTask)
{
	CGitWorkTreeTask*	pcWorkTree;
	CChars				szStatus;

	pcWorkTree = ((meTask == IGBT_Checkout) || (meTask == IGBT_Merge)) ? (CGitWorkTreeTask*)pcTask : NULL;
	if (pcTask->Succeeded())
	{
		if (pcWorkTree && pcWorkTree->StoppedOnConflicts())
		{
			mpcContent->GetGitConflicts()->PostConflicts(pcTask->GetRepository());
			return;
		}
		ShowDone(pcTask);
		return;
	}
	if (pcWorkTree && (pcWorkTree->GetRefusal() == GRF_LocalChanges))
	{
		maszInTheWay.ReInit();
		maszInTheWay.Copy(pcWorkTree->GetInTheWay());
		mpcContent->GetWindow()->Post(this, &CIDEGitBranches::AskInTheWay);
		return;
	}
	if ((meTask == IGBT_Delete) && ((CGitCommandTask*)pcTask)->IsUnmerged())
	{
		mpcContent->GetWindow()->Post(this, &CIDEGitBranches::AskUnmerged);
		return;
	}
	mpcContent->GetGitCommands()->ShowFailure(pcTask);
	if (pcWorkTree && (pcWorkTree->GetRefusal() == GRF_Untracked))
	{
		szStatus.Init(pcTask->GetTitle());
		szStatus.Append(" refused: ");
		pcWorkTree->GetInTheWay()->Join(&szStatus, ", ");
		szStatus.Append((pcWorkTree->GetInTheWay()->NumElements() == 1) ? " isn't in git here, and would be overwritten.  Move or delete it first." : " aren't in git here, and would be overwritten.  Move or delete them first.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
}


void CIDEGitBranches::ShowDone(CGitTask* pcTask)
{
	CChars	szStatus;

	szStatus.Init();
	switch (meTask)
	{
	case IGBT_Checkout:
		szStatus.Append("Checked out ")->Append(mszName);
		break;

	case IGBT_Merge:
		if (strstr(pcTask->GetConsole(), "Already up to date") != NULL)
		{
			szStatus.Append(pcTask->GetRepository()->GetStatus()->GetBranch())->Append(" already has everything of ")->Append(mszName);
		}
		else
		{
			szStatus.Append("Merged ")->Append(mszName)->Append(" into ")->Append(pcTask->GetRepository()->GetStatus()->GetBranch());
		}
		break;

	case IGBT_Delete:
		szStatus.Append("Deleted branch ")->Append(mszName);
		break;

	default:
		szStatus.Append(pcTask->GetTitle())->Append(": ")->Append(mszName);
		break;
	}
	szStatus.Append('.');
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Uncommitted changes in the way: stashed and put back after (smart),
// lost by a checkout by force, or left with nothing done.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitBranches::AskInTheWay(void)
{
	EIDEGitAnswer	eAnswer;
	const char*		szMessage;

	if (mpcRepository == NULL)
	{
		return;
	}
	if (meTask == IGBT_Merge)
	{
		szMessage = "Your changes to these files would be overwritten by the merge.\nSmart Merge stashes them, merges, and puts them back.";
		eAnswer = mpcContent->GetGitCommands()->Ask("Merge", szMessage, &maszInTheWay, "Smart Merge", NULL, "Don't Merge");
	}
	else
	{
		szMessage = "Your changes to these files would be overwritten by the checkout.\nSmart Checkout stashes them, checks out, and puts them back.  Force Checkout loses them.";
		eAnswer = mpcContent->GetGitCommands()->Ask("Checkout", szMessage, &maszInTheWay, "Smart Checkout", "Force Checkout", "Don't Checkout");
	}
	if (eAnswer != IGA_Cancel)
	{
		RunWorkTree(meTask, eAnswer == IGA_Yes, eAnswer == IGA_Other);
	}
}


void CIDEGitBranches::AskUnmerged(void)
{
	CChars	szMessage;

	if (mpcRepository == NULL)
	{
		return;
	}
	szMessage.Init("The branch ");
	szMessage.Append(mszName)->Append(" has commits that aren't in the current branch or on its upstream.\nThey are lost if it is deleted.");
	if (mpcContent->GetGitCommands()->Ask("Delete Branch", szMessage.Text(), NULL, "Delete") == IGA_Yes)
	{
		RunCommand(IGBT_Delete, "Delete Branch", "branch", "--delete", "--force", mszName.Text());
	}
	szMessage.Kill();
}


Ptr<CChooserPopup> CIDEGitBranches::GetPopup(void) const { return mpPopup; }
Ptr<CCommandSet> CIDEGitBranches::GetCommands(void) const { return mpCommands; }

