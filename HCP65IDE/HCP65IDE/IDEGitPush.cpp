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
#include "GitLib/GitLog.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDEGitPush.h"


#define IDE_GIT_PUSH_WIDTH		640
#define IDE_GIT_PUSH_HEIGHT		420
#define IDE_GIT_PUSH_MINIMUM	240
#define IDE_GIT_PUSH_GAP		8
#define IDE_GIT_PUSH_REMOTE		140
#define IDE_GIT_PUSH_SHOWN		100		//Of a branch's commits.  The rest are counted.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEGitPush::Init(CGitRepository* pcTheRepository)
{
	pcRepository = pcTheRepository;
	szBranch.Init();
	szRemote.Init();
	szRemoteBranch.Init();
	bFollows = false;
	bNew = false;
	bTicked = false;
	aszCommits.Init();
	uiCommits = 0;
	szProblem.Init();
}


void SIDEGitPush::Kill(void)
{
	szProblem.Kill();
	aszCommits.Kill();
	szRemoteBranch.Kill();
	szRemote.Kill();
	szBranch.Kill();
}


void SIDEGitPush::AppendTarget(CChars* pszDest) { pszDest->Append(szRemote)->Append('/')->Append(szRemoteBranch); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	masPushes.Init();
	meTask = IGPT_None;
	muiPush = 0;
	mbForce = false;
	maszPushed.Init();
	maszNotPushed.Init();
	mbShowing = false;
	mbFailed = false;
	PostInit();
}


void CIDEGitPush::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDEGitPushes, masPushes);
	U_Unknown(EIDEGitPushTask, meTask);
	U_Size(muiPush);
	U_Bool(mbForce);
	U_Unknown(CArrayChars, maszPushed);
	U_Unknown(CArrayChars, maszNotPushed);
	M_Pointer(mpDialog);
	M_Pointer(mpTree);
	M_Pointer(mpTarget);
	M_Pointer(mpBranch);
	M_Pointer(mpRemote);
	M_Pointer(mpRemoteBranch);
	U_Bool(mbShowing);
	U_Bool(mbFailed);
}


void CIDEGitPush::Free(void)
{
	ForgetPushes();
	maszNotPushed.Kill();
	maszPushed.Kill();
	masPushes.Kill();
}


void CIDEGitPush::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Git.Push", "Push...", "Control+Shift+K", Ptr<CImageCel>(), this, &CIDEGitPush::PushCurrent)->SetEnabledCheck(this, &CIDEGitPush::CanPush);
}


void CIDEGitPush::AddGitItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Git.Push"));
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::Clear(void)
{
	ForgetPushes();
	meTask = IGPT_None;
}


void CIDEGitPush::ForgetPushes(void)
{
	size	i;

	for (i = 0; i < masPushes.NumElements(); i++)
	{
		masPushes.Get(i)->Kill();
	}
	masPushes.ReInit();
}


bool CIDEGitPush::CanPush(void) { return (meTask == IGPT_None) && (mpcContent->GetGitStatus()->FindCurrentRepository() != NULL); }
void CIDEGitPush::PushCurrent(void) { ShowPush(mpcContent->GetGitStatus()->FindCurrentRepository(), NULL); }


//////////////////////////////////////////////////////////////////////////
//
// The dialog, with pcRepository's branch szBranch, or the one checked out
// if it is NULL, and the other repositories' branches checked out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::ShowPush(CGitRepository* pcRepository, const char* szBranch)
{
	CGitRepositories*	pcGit;
	size				i;
	bool				bPush;

	if ((meTask != IGPT_None) || (pcRepository == NULL) || mpDialog.IsNotNull())
	{
		return;
	}
	mpcContent->GetGitStatus()->ReadGitStatus();
	ForgetPushes();
	pcGit = mpcContent->GetGitStatus()->GetGit();
	for (i = 0; i < pcGit->NumRepositories(); i++)
	{
		AddPush(pcGit->GetRepository(i), (pcGit->GetRepository(i) == pcRepository) ? szBranch : NULL, pcGit->GetRepository(i) == pcRepository);
	}

	CreateDialog();
	ShowTree();
	for (i = 0; masPushes.Get(i)->pcRepository != pcRepository; i++)
	{
	}
	SelectPush(i);
	bPush = mpDialog->Show(IDE_GIT_PUSH_WIDTH, IDE_GIT_PUSH_HEIGHT);
	mbForce = !bPush && (StringCompare(mpDialog->GetClicked(), "Force Push") == 0);
	mpTree->GetCheckedEvent()->Remove(this);
	mpTree->GetSelectionEvent()->Remove(this);
	mpRemote->GetSelectionEvent()->Remove(this);
	mpRemoteBranch->GetChangeEvent()->Remove(this);
	mpTree = NULL;
	mpTarget = NULL;
	mpBranch = NULL;
	mpRemote = NULL;
	mpRemoteBranch = NULL;
	mpDialog = NULL;

	if (mbForce)
	{
		bPush = mpcContent->GetGitCommands()->Ask("Force Push", "The remotes' branches will be what yours are now.\nCommits there that yours haven't are lost.", NULL, "Force Push") == IGA_Yes;
	}
	if (bPush)
	{
		maszPushed.ReInit();
		maszNotPushed.ReInit();
		mbFailed = false;
		muiPush = 0;
		RunPush();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A repository's branch, where it goes and how many commits that is.
// Ticked are those with something to push; but a branch that follows none
// may be meant to stay here, so is only if it is the one asked for.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::AddPush(CGitRepository* pcRepository, const char* szBranch, bool bAsked)
{
	SIDEGitPush*	psPush;

	psPush = masPushes.Add();
	psPush->Init(pcRepository);
	psPush->szBranch.Set(szBranch ? szBranch : pcRepository->GetStatus()->GetBranch());
	if (psPush->szBranch.Empty())
	{
		psPush->szProblem.Set("no branch is checked out");
	}
	else if (pcRepository->GetStatus()->GetHead()[0] == '\0')
	{
		psPush->szProblem.Set("it has no commits");
	}
	else
	{
		FindTarget(psPush);
	}
	if (psPush->szProblem.Empty())
	{
		ReadCommits(psPush);
		psPush->bTicked = (psPush->uiCommits > 0) && (psPush->bFollows || bAsked);
	}
}


void CIDEGitPush::FindTarget(SIDEGitPush* psPush)
{
	CGitBranches	cBranches;
	SGitBranch*		psBranch;
	CArrayChars		aszRemotes;
	CChars			szTarget;

	cBranches.Init();
	cBranches.Read(psPush->pcRepository);
	psBranch = cBranches.FindBranch(psPush->szBranch.Text());
	aszRemotes.Init();
	ReadGitRemotes(psPush->pcRepository, &aszRemotes);
	if (aszRemotes.NumElements() == 0)
	{
		psPush->szProblem.Set("it has no remote");
	}
	else if (psBranch && !psBranch->szUpstream.Empty())
	{
		psPush->bFollows = SplitGitUpstream(psPush->pcRepository, psBranch->szUpstream.Text(), &psPush->szRemote, &psPush->szRemoteBranch);
		if (!psPush->bFollows)
		{
			psPush->szProblem.Set("its branch follows a local one");
		}
	}
	else
	{
		psPush->szRemote.Set(aszRemotes.GetText(0));
		psPush->szRemoteBranch.Set(psPush->szBranch);
	}
	szTarget.Init();
	psPush->AppendTarget(&szTarget);
	psPush->bNew = cBranches.FindBranch(szTarget.Text()) == NULL;
	szTarget.Kill();
	aszRemotes.Kill();
	cBranches.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories, each over its commits, and under them where the
// selected one's branch goes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::CreateDialog(void)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CScrollPane>	pPane;
	Ptr<CGridContainer>	pBody;

	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Push Commits");
	pWindow = mpDialog->GetWindow();
	pTheme = mpcContent->GetTheme();
	OTMallocHeld<CTreeContainer>(mpTree, pWindow, pTheme);
	mpTree->SetAlignment(CSH_Stretch, CSV_Top);
	mpTree->GetCheckedEvent()->Add(this, &CIDEGitPush::NodeChecked);
	mpTree->GetSelectionEvent()->Add(this, &CIDEGitPush::SelectionChanged);
	pPane = OTMalloc<CScrollPane>(pWindow, pTheme);
	pPane->SetContent(mpTree);
	pPane->SetAlignment(CSH_Stretch, CSV_Stretch);

	OTMallocHeld<CLabel>(mpBranch, pWindow, pTheme->GetFont(), "");
	mpBranch->SetAlignment(CSH_Left, CSV_Center);
	OTMallocHeld<CComboBox>(mpRemote, pWindow, pTheme);
	mpRemote->SetAlignment(CSH_Stretch, CSV_Center);
	mpRemote->SetDesiredSize(IDE_GIT_PUSH_REMOTE, -1);
	mpRemote->GetSelectionEvent()->Add(this, &CIDEGitPush::RemoteChosen);
	mpRemoteBranch = mpDialog->CreateField();
	mpRemoteBranch->SetAlignment(CSH_Stretch, CSV_Center);
	mpRemoteBranch->GetChangeEvent()->Add(this, &CIDEGitPush::RemoteBranchChanged);
	OTMallocHeld<CGridContainer>(mpTarget, pWindow, CSH_Stretch, CSV_Center);

	pBody = OTMalloc<CGridContainer>(pWindow, CSH_Stretch, CSV_Stretch);
	pBody->AddComponent(pPane, 0, 0, 1, 1, 1, 1);
	pBody->AddGap(0, 1, 1, IDE_GIT_PUSH_GAP);
	pBody->AddComponent(mpTarget, 0, 2, 1, 1, 1, 0);
	pBody->AddGap(0, 3, 1, IDE_GIT_PUSH_GAP);

	mpDialog->SetBody(pBody, mpTree);
	mpDialog->SetOKCaption("Push");
	mpDialog->AddExtraButton("Force Push");
	mpDialog->SetApprover(this, &CIDEGitPush::ApproveNames);
	mpDialog->SetResizable(IDE_GIT_PUSH_WIDTH / 2, IDE_GIT_PUSH_MINIMUM);
}


void CIDEGitPush::ShowTree(void)
{
	SIDEGitPush*	psPush;
	CChars			szText;
	size			i;
	size			j;
	int32			iNode;

	mpTree->RemoveAllNodes();
	for (i = 0; i < masPushes.NumElements(); i++)
	{
		psPush = masPushes.Get(i);
		szText.Init();
		AppendPush(psPush, &szText);
		iNode = mpTree->AddNode(TREE_NO_NODE, szText.Text(), Ptr<CImageCel>(), (int64)i + 1);
		szText.Kill();
		if (!psPush->szProblem.Empty())
		{
			mpTree->SetNodeFont(iNode, mpcContent->GetDimFont());
			continue;
		}
		mpTree->SetNodeChecked(iNode, psPush->bTicked);
		for (j = 0; j < psPush->aszCommits.NumElements(); j++)
		{
			mpTree->AddNode(iNode, psPush->aszCommits.GetText(j));
		}
		mpTree->SetExpanded(iNode, true);
	}
	UpdateButtons();
}


void CIDEGitPush::SelectPush(size uiPush)
{
	int32	iNode;

	for (iNode = 0; mpTree->GetNodeData(iNode) != (int64)uiPush + 1; iNode++)
	{
	}
	mpTree->SelectNode(iNode);
	SelectionChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// "HCP65: main -> origin/main, 2 commits", or why it can't be pushed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::AppendPush(SIDEGitPush* psPush, CChars* pszDest)
{
	pszDest->Append(FindPathFileName(psPush->pcRepository->GetRoot()))->Append(": ");
	if (!psPush->szProblem.Empty())
	{
		pszDest->Append(psPush->szProblem);
		return;
	}
	pszDest->Append(psPush->szBranch)->Append(" -> ");
	psPush->AppendTarget(pszDest);
	if (psPush->bNew)
	{
		pszDest->Append(" (new)");
	}
	if (psPush->uiCommits == 0)
	{
		pszDest->Append(", nothing to push");
	}
	else
	{
		pszDest->Append(", ")->Append((uint64)psPush->uiCommits)->Append((psPush->uiCommits == 1) ? " commit" : " commits");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The branch's commits that the remote's hasn't, or that none of the
// remote's have if it is new there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::ReadCommits(SIDEGitPush* psPush)
{
	CGitLog			cLog;
	SGitLogFilter	sFilter;
	CChars			szText;
	size			i;

	sFilter.Init();
	sFilter.szBranch.Set(psPush->szBranch);
	if (psPush->bNew)
	{
		sFilter.szNotIn.Set("--remotes=");
		sFilter.szNotIn.Append(psPush->szRemote);
	}
	else
	{
		psPush->AppendTarget(&sFilter.szNotIn);
	}
	cLog.Init();
	cLog.Run(psPush->pcRepository->GetRoot(), &sFilter);
	psPush->uiCommits = cLog.NumCommits();
	for (i = 0; (i < cLog.NumCommits()) && (i < IDE_GIT_PUSH_SHOWN); i++)
	{
		szText.Init();
		szText.Append(cLog.GetCommit(i)->szHash.Text(), IDE_GIT_SHORT_HASH)->Append("  ")->Append(cLog.GetCommit(i)->szSubject);
		psPush->aszCommits.Add(szText.Text());
		szText.Kill();
	}
	if (cLog.NumCommits() > IDE_GIT_PUSH_SHOWN)
	{
		szText.Init("and ");
		szText.Append((uint64)(cLog.NumCommits() - IDE_GIT_PUSH_SHOWN))->Append(" more");
		psPush->aszCommits.Add(szText.Text());
		szText.Kill();
	}
	cLog.Kill();
	sFilter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The push of the repository selected, or whose commit is.  MAX_SIZE for
// none.
//
//////////////////////////////////////////////////////////////////////////
size CIDEGitPush::FindSelected(void)
{
	int32	iNode;

	iNode = mpTree->GetSelectedNode();
	if ((iNode != TREE_NO_NODE) && (mpTree->GetNodeData(iNode) == 0))
	{
		iNode = mpTree->GetNodeParent(iNode);
	}
	return (iNode == TREE_NO_NODE) ? MAX_SIZE : (size)(mpTree->GetNodeData(iNode) - 1);
}


void CIDEGitPush::SelectionChanged(void)
{
	SIDEGitPush*	psPush;
	CArrayChars		aszRemotes;
	CChars			szText;
	size			uiSelected;
	bool			bChange;

	if (mbShowing)
	{
		return;
	}
	uiSelected = FindSelected();
	psPush = (uiSelected == MAX_SIZE) ? NULL : masPushes.Get(uiSelected);
	bChange = psPush && psPush->szProblem.Empty() && !psPush->bFollows;
	szText.Init();
	if (bChange)
	{
		mbShowing = true;
		aszRemotes.Init();
		ReadGitRemotes(psPush->pcRepository, &aszRemotes);
		mpRemote->RemoveAllItems();
		mpRemote->AddItems(&aszRemotes);
		mpRemote->SelectText(psPush->szRemote.Text());
		aszRemotes.Kill();
		mpRemoteBranch->SetText(psPush->szRemoteBranch.Text());
		mbShowing = false;
		szText.Append("Push ")->Append(psPush->szBranch)->Append(" to:");
	}
	else if (psPush && psPush->szProblem.Empty())
	{
		szText.Append(psPush->szBranch)->Append(" follows ");
		psPush->AppendTarget(&szText);
		szText.Append('.');
	}
	ShowTarget(szText.Text(), bChange);
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tree says where the push goes now.  What it was changed in, which
// has the focus, is left as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::ShowChanged(size uiPush)
{
	CChars	szText;

	mbShowing = true;
	ShowTree();
	SelectPush(uiPush);
	mbShowing = false;
	szText.Init("Push ");
	szText.Append(masPushes.Get(uiPush)->szBranch)->Append(" to:");
	mpBranch->SetText(szText.Text());  //Not that a name isn't allowed.
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The line under the tree.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::ShowTarget(const char* szBranch, bool bChange)
{
	mpBranch->SetText(szBranch);
	if (bChange && (mpTarget->NumComponents() > 1))
	{
		return;  //They are there, and one may have the focus.
	}
	mpTarget->RemoveAllComponents();
	mpTarget->AddComponent(mpBranch, 0, 0, 1, 1, bChange ? 0 : 1, 0);
	if (bChange)
	{
		mpTarget->AddGap(1, 0, IDE_GIT_PUSH_GAP, 1);
		mpTarget->AddComponent(mpRemote, 2, 0, 1, 1, 0, 0);
		mpTarget->AddGap(3, 0, IDE_GIT_PUSH_GAP, 1);
		mpTarget->AddComponent(mpRemoteBranch, 4, 0, 1, 1, 1, 0);
	}
}


void CIDEGitPush::NodeChecked(CTreeContainer* pcTree, int32 iNode)
{
	masPushes.Get((size)(pcTree->GetNodeData(iNode) - 1))->bTicked = pcTree->IsNodeChecked(iNode);
	UpdateButtons();
}


void CIDEGitPush::RemoteChosen(void)
{
	size	uiSelected;

	uiSelected = FindSelected();
	if (!mbShowing && (uiSelected != MAX_SIZE))
	{
		masPushes.Get(uiSelected)->szRemote.Set(mpRemote->GetSelectedText());
		ShowChanged(uiSelected);
	}
}


void CIDEGitPush::RemoteBranchChanged(void)
{
	size	uiSelected;

	uiSelected = FindSelected();
	if (!mbShowing && (uiSelected != MAX_SIZE))
	{
		masPushes.Get(uiSelected)->szRemoteBranch.Set(mpRemoteBranch->GetText());
		ShowChanged(uiSelected);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something ticked can be pushed, but not by force to main or master.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::UpdateButtons(void)
{
	SIDEGitPush*	psPush;
	size			i;
	bool			bPush;
	bool			bForce;

	bPush = false;
	bForce = true;
	for (i = 0; i < masPushes.NumElements(); i++)
	{
		psPush = masPushes.Get(i);
		if (psPush->bTicked)
		{
			bPush = true;
			bForce &= !psPush->szRemoteBranch.Equals("main") && !psPush->szRemoteBranch.Equals("master");
		}
	}
	mpDialog->SetOKEnabled(bPush);
	mpDialog->SetExtraEnabled(bPush && bForce);
}


//////////////////////////////////////////////////////////////////////////
//
// A name typed that git doesn't allow a branch is selected, and the
// dialog stays.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitPush::ApproveNames(void)
{
	SIDEGitPush*	psPush;
	size			i;

	for (i = 0; i < masPushes.NumElements(); i++)
	{
		psPush = masPushes.Get(i);
		if (psPush->bTicked && !IsGitBranchName(psPush->pcRepository, psPush->szRemoteBranch.Text()))
		{
			SelectPush(i);
			mpBranch->SetText("Not a branch's name:");
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The next one ticked, from muiPush on, is pushed; at the end the status
// line says what was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::RunPush(void)
{
	SIDEGitPush*	psPush;
	CGitPushTask*	pcTask;

	while ((muiPush < masPushes.NumElements()) && !masPushes.Get(muiPush)->bTicked)
	{
		muiPush++;
	}
	if (muiPush == masPushes.NumElements())
	{
		meTask = IGPT_None;
		ShowDone();
		return;
	}
	psPush = masPushes.Get(muiPush);
	pcTask = NewMalloc<CGitPushTask>();
	pcTask->Init(psPush->pcRepository, psPush->szRemote.Text(), psPush->szBranch.Text(), psPush->szRemoteBranch.Text());
	if (!psPush->bFollows)
	{
		pcTask->SetUpstream();
	}
	if (mbForce)
	{
		pcTask->SetForce();
	}
	meTask = IGPT_Push;
	if (!mpcContent->GetGitCommands()->Run(pcTask, this, false))
	{
		meTask = IGPT_None;
	}
}


void CIDEGitPush::PushNext(void)
{
	muiPush++;
	RunPush();
}


void CIDEGitPush::NotPushed(void)
{
	maszNotPushed.Add(FindPathFileName(masPushes.Get(muiPush)->pcRepository->GetRoot()));
}


void CIDEGitPush::GitTaskEnded(CGitTask* pcTask)
{
	CGitUpdateTask*	pcUpdate;

	if (pcTask->WasCancelled())
	{
		mpcContent->GetGitCommands()->ShowFailure(pcTask);
		meTask = IGPT_None;
		return;
	}
	if (meTask == IGPT_Push)
	{
		PushEnded((CGitPushTask*)pcTask);
		return;
	}

	pcUpdate = (CGitUpdateTask*)pcTask;
	if (!pcTask->Succeeded())
	{
		mpcContent->GetGitCommands()->ShowFailure(pcTask);
		mbFailed = true;
		NotPushed();
		PushNext();
	}
	else if (pcUpdate->StoppedOnConflicts())
	{
		mpcContent->GetGitConflicts()->PostConflicts(pcTask->GetRepository());
		NotPushed();
		PushNext();
	}
	else
	{
		RunPush();
	}
}


void CIDEGitPush::PushEnded(CGitPushTask* pcTask)
{
	SIDEGitPush*	psPush;
	CChars			sz;

	psPush = masPushes.Get(muiPush);
	if (pcTask->Succeeded())
	{
		sz.Init(FindPathFileName(psPush->pcRepository->GetRoot()));
		sz.Append(" (");
		if (psPush->uiCommits > 0)
		{
			sz.Append((uint64)psPush->uiCommits)->Append((psPush->uiCommits == 1) ? " commit to " : " commits to ");
		}
		psPush->AppendTarget(&sz);
		sz.Append(')');
		maszPushed.Add(sz.Text());
		sz.Kill();
		PushNext();
	}
	else if ((pcTask->GetRejection() == GRJ_Behind) && CanUpdate())
	{
		mpcContent->GetWindow()->Post(this, &CIDEGitPush::AskRejected);  //meTask stays: nothing else is pushed meanwhile.
	}
	else
	{
		mpcContent->GetGitCommands()->ShowFailure(pcTask);
		mbFailed = true;
		NotPushed();
		PushNext();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only the branch checked out can be given the remote's commits, with
// nothing under way.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitPush::CanUpdate(void)
{
	SIDEGitPush*	psPush;

	psPush = masPushes.Get(muiPush);
	return psPush->szBranch.Equals(psPush->pcRepository->GetStatus()->GetBranch()) && (psPush->pcRepository->GetOperation() == GOP_None);
}


//////////////////////////////////////////////////////////////////////////
//
// The remote has commits the branch hasn't: they are taken, and it is
// pushed again, or not pushed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::AskRejected(void)
{
	SIDEGitPush*	psPush;
	CGitUpdateTask*	pcTask;
	EIDEGitAnswer	eAnswer;
	CChars			szText;

	if ((meTask != IGPT_Push) || (muiPush >= masPushes.NumElements()))
	{
		return;
	}
	psPush = masPushes.Get(muiPush);
	szText.Init();
	psPush->AppendTarget(&szText);
	szText.Append(" has commits that ")->Append(psPush->szBranch)->Append(" hasn't, so it wasn't pushed.\nMerge them, or rebase onto them, and push again?");
	eAnswer = mpcContent->GetGitCommands()->Ask("Push Rejected", szText.Text(), NULL, "Merge", "Rebase");
	szText.Kill();
	if (meTask != IGPT_Push)
	{
		return;
	}
	if (eAnswer == IGA_Cancel)
	{
		NotPushed();
		PushNext();
		return;
	}

	szText.Init();
	psPush->AppendTarget(&szText);
	pcTask = NewMalloc<CGitUpdateTask>();
	pcTask->Init(psPush->pcRepository, "Update", psPush->szRemote.Text(), szText.Text(), (eAnswer == IGA_Yes) ? GUP_Merge : GUP_Rebase);
	szText.Kill();
	meTask = IGPT_Update;
	if (!mpcContent->GetGitCommands()->Run(pcTask, this, true))
	{
		meTask = IGPT_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that failed alone is on the status line already, with what git
// said.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::ShowDone(void)
{
	CChars	szStatus;

	if (!mbFailed || (maszPushed.NumElements() + maszNotPushed.NumElements() > 1))
	{
		szStatus.Init();
		AppendIDEGitNames(&szStatus, "Pushed ", &maszPushed);
		AppendIDEGitNames(&szStatus, "Not pushed: ", &maszNotPushed);
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
}


Ptr<CDialog> CIDEGitPush::GetDialog(void) const { return mpDialog; }


//////////////////////////////////////////////////////////////////////////
//
// The dialog for the IDE's checks: each repository with its tick, its
// commits, where the selected one goes and which buttons can be clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPush::Print(CChars* pszDest)
{
	CChars	szText;
	int32	iNode;

	for (iNode = 0; iNode < mpTree->NumNodes(); iNode++)
	{
		szText.Init();
		pszDest->Append((iNode == mpTree->GetSelectedNode()) ? "> " : "  ");
		if (mpTree->GetNodeData(iNode) == 0)
		{
			pszDest->Append("  ");
		}
		else if (mpTree->IsNodeCheckable(iNode))
		{
			pszDest->Append(mpTree->IsNodeChecked(iNode) ? "[x] " : "[ ] ");
		}
		pszDest->Append(mpTree->GetNodeText(iNode, &szText))->Append('\n');
		szText.Kill();
	}
	pszDest->Append(mpBranch->GetText());
	if (mpTarget->NumComponents() > 1)
	{
		pszDest->Append(" [")->Append(mpRemote->GetSelectedText())->Append("] [")->Append(mpRemoteBranch->GetText())->Append(']');
	}
	pszDest->Append('\n');
	pszDest->Append("Push ")->Append(mpDialog->IsOKEnabled() ? "enabled" : "disabled")->Append(", Force Push ")->Append(mpDialog->IsExtraEnabled() ? "enabled" : "disabled")->Append('\n');
}

