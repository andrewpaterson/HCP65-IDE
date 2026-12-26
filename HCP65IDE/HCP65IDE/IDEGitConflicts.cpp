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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDEGitConflicts.h"


#define IDE_GIT_CONFLICTS_WIDTH		720
#define IDE_GIT_CONFLICTS_HEIGHT	380
#define IDE_GIT_CONFLICTS_MINIMUM	240
#define IDE_GIT_CONFLICTS_NAME		400		//The files' column, which takes what the others leave.
#define IDE_GIT_CONFLICTS_SIDE		110
#define IDE_GIT_CONFLICTS_GAP		8

//What git puts around the two versions of the lines both sides changed, each at the start of a line.
#define GIT_MARKER_START	"<<<<<<< "
#define GIT_MARKER_END		">>>>>>> "


//What a side did, by EGitSideChange.
static const char*	gaszGitSideChanges[] = { "Modified", "Added", "Deleted" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpcRepository = NULL;
	mcConflicts.Init(NULL);
	meTask = IGCT_None;
	mbMergeNext = false;
	PostInit();
}


void CIDEGitConflicts::Class(void)
{
	CIDEFeature::Class();
	U_Pointer(mpcRepository);
	U_Unknown(CGitConflicts, mcConflicts);
	U_Unknown(EIDEGitConflictsTask, meTask);
	M_Pointer(mpDialog);
	M_Pointer(mpTable);
	M_Pointer(mpYours);
	M_Pointer(mpTheirs);
	M_Pointer(mpMerge);
	U_Bool(mbMergeNext);
}


void CIDEGitConflicts::Free(void)
{
	mcConflicts.Kill();
}


void CIDEGitConflicts::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Git.ResolveConflicts", "Resolve Conflicts...", "", Ptr<CImageCel>(), this, &CIDEGitConflicts::ResolveConflicts)->SetEnabledCheck(this, &CIDEGitConflicts::HasConflicts);
	pCommands->AddPosted("Git.MarkResolved", "Mark Resolved", "", Ptr<CImageCel>(), this, &CIDEGitConflicts::MarkResolved)->SetEnabledCheck(this, &CIDEGitConflicts::CanMarkResolved);
	pCommands->AddPosted("Git.Abort", "Abort...", "", Ptr<CImageCel>(), this, &CIDEGitConflicts::Abort)->SetEnabledCheck(this, &CIDEGitConflicts::CanAbort);
	pCommands->Add("Git.Continue", "Continue", "", Ptr<CImageCel>(), this, &CIDEGitConflicts::Continue)->SetEnabledCheck(this, &CIDEGitConflicts::CanContinue);
}


void CIDEGitConflicts::AddGitItems(Ptr<CMenuContainer> pMenu)
{
	mpcContent->AddMenuCommands(pMenu, "Git.ResolveConflicts", "Git.MarkResolved", "Git.Continue", "Git.Abort", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The repository with files in conflict, or (bOperation) with something
// under way, which can be aborted or gone on with: the active file's, or
// the first that has.  NULL if none has.
//
//////////////////////////////////////////////////////////////////////////
CGitRepository* CIDEGitConflicts::FindStopped(bool bOperation)
{
	CGitRepositories*	pcGit;
	size				i;

	pcGit = mpcContent->GetGitStatus()->GetGit();
	if (IsStopped(mpcContent->GetGitStatus()->FindCurrentRepository(), bOperation))
	{
		return mpcContent->GetGitStatus()->FindCurrentRepository();
	}
	for (i = 0; i < pcGit->NumRepositories(); i++)
	{
		if (IsStopped(pcGit->GetRepository(i), bOperation))
		{
			return pcGit->GetRepository(i);
		}
	}
	return NULL;
}


bool CIDEGitConflicts::IsStopped(CGitRepository* pcRepository, bool bOperation)
{
	return pcRepository && (bOperation ? (pcRepository->GetOperation() != GOP_None) : (pcRepository->GetStatus()->NumConflicts() > 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Everything it asks for may change the files.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitConflicts::Run(CGitTask* pcTask, EIDEGitConflictsTask eTask)
{
	meTask = eTask;
	if (!mpcContent->GetGitCommands()->Run(pcTask, this, true))
	{
		meTask = IGCT_None;
	}
	return meTask != IGCT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// A resolve's result is shown in the dialog, if it is open.  Abort and
// Continue can stop at more conflicts, which are shown, or end what was
// under way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::GitTaskEnded(CGitTask* pcTask)
{
	EIDEGitConflictsTask	eTask;
	CChars					szStatus;

	eTask = meTask;
	meTask = IGCT_None;
	if (!pcTask->Succeeded())
	{
		mpcContent->GetGitCommands()->ShowFailure(pcTask);
	}
	if (eTask == IGCT_Resolve)
	{
		if (mpDialog.IsNotNull())
		{
			ShowFiles();
			if (mbMergeNext && pcTask->Succeeded() && (GetMerged() != NULL))
			{
				//Apply Changes goes on to the next file in conflict, which has taken the place of the one resolved.
				mpDialog->GetWindow()->Post(this, &CIDEGitConflicts::ShowMergeTool);
			}
		}
		mbMergeNext = false;
		if (pcTask->Succeeded())
		{
			mpcRepository = pcTask->GetRepository();
			ShowResolved();
		}
		return;
	}
	if (((CGitStoppingTask*)pcTask)->StoppedOnConflicts())
	{
		PostConflicts(pcTask->GetRepository());
	}
	else if (pcTask->Succeeded())
	{
		szStatus.Init(pcTask->GetTitle());
		szStatus.Append((eTask == IGCT_Unstash) ? ": your changes are back." : ": done.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		if (eTask == IGCT_Operation)
		{
			OperationEnded(pcTask->GetRepository());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The changes put aside while a merge, or whatever it was, stopped for
// conflicts are put back, now it has ended.  Nothing is done if it hasn't
// or none were.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::OperationEnded(CGitRepository* pcRepository)
{
	CGitSavedStash		cStash;
	CGitUnstashTask*	pcTask;
	bool				bWaiting;

	cStash.Init(pcRepository);
	bWaiting = (pcRepository->GetOperation() == GOP_None) && cStash.Read() && (cStash.GetState() == GSS_Waiting);
	cStash.Kill();
	if (bWaiting)
	{
		pcTask = NewMalloc<CGitUnstashTask>();
		pcTask->Init(pcRepository);
		Run(pcTask, IGCT_Unstash);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::Clear(void)
{
	mpcRepository = NULL;
	meTask = IGCT_None;
}


bool CIDEGitConflicts::HasConflicts(void) { return (meTask == IGCT_None) && (FindStopped(false) != NULL); }


void CIDEGitConflicts::ResolveConflicts(void)
{
	mpcRepository = FindStopped(false);
	ShowDialog();
}


//////////////////////////////////////////////////////////////////////////
//
// The repository's conflicts are shown at the window's next tick: what
// left them has just ended, in a tick, from which no dialog is shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::PostConflicts(CGitRepository* pcRepository)
{
	mpcRepository = pcRepository;
	if (mpDialog.IsNull())
	{
		mpcContent->GetWindow()->Post(this, &CIDEGitConflicts::ShowDialog);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcTask, which may be NULL, ended with conflicts left: they are
// shown if it did (PostConflicts).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitConflicts::PostIfStopped(CGitStoppingTask* pcTask)
{
	if (!pcTask || !pcTask->StoppedOnConflicts())
	{
		return false;
	}
	PostConflicts(pcTask->GetRepository());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog, until it is closed or no file is left in it.  The window
// under it doesn't tick, so its own ticks see to git.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::ShowDialog(void)
{
	if ((mpcRepository == NULL) || mpDialog.IsNotNull())
	{
		return;
	}
	MakeDialog();
	ShowFiles();
	if (mcConflicts.NumConflicts() > 0)
	{
		mpDialog->Show(IDE_GIT_CONFLICTS_WIDTH, IDE_GIT_CONFLICTS_HEIGHT);
	}
	mpTable->GetTree()->GetSelectionEvent()->Remove(this);
	mpTable->GetTree()->GetActivationEvent()->Remove(this);
	mpTable = NULL;
	mpYours = NULL;
	mpTheirs = NULL;
	mpMerge = NULL;
	mpDialog = NULL;
}


void CIDEGitConflicts::MakeDialog(void)
{
	Ptr<CWindow>		pWindow;
	Ptr<CGridContainer>	pBody;
	Ptr<CGridContainer>	pButtons;
	Ptr<CLabel>			pLabel;
	CArrayChars			aszLines;
	CChars				szMeaning;
	size				i;

	mcConflicts.Kill();
	mcConflicts.Init(mpcRepository);
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Conflicts");
	pWindow = mpDialog->GetWindow();
	OTMallocHeld<CTreeTable>(mpTable, pWindow, mpcContent->GetTheme());
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTable->AddColumn("File", IDE_GIT_CONFLICTS_NAME);
	mpTable->AddColumn("Yours", IDE_GIT_CONFLICTS_SIDE);
	mpTable->AddColumn("Theirs", IDE_GIT_CONFLICTS_SIDE);
	mpTable->SetNamesStretch(true);
	mpTable->GetTree()->SetMultiSelect(true);
	mpTable->GetTree()->GetSelectionEvent()->Add(this, &CIDEGitConflicts::SelectionChanged);
	mpTable->GetTree()->GetActivationEvent()->Add(this, &CIDEGitConflicts::MergeSelected);

	mpYours = mpDialog->CreateButton("Accept Yours");
	mpYours->GetClickEvent()->Add(this, &CIDEGitConflicts::AcceptYours);
	mpTheirs = mpDialog->CreateButton("Accept Theirs");
	mpTheirs->GetClickEvent()->Add(this, &CIDEGitConflicts::AcceptTheirs);
	mpMerge = mpDialog->CreateButton("Merge...");
	mpMerge->GetClickEvent()->Add(this, &CIDEGitConflicts::Merge);
	pButtons = mpDialog->CreateButtonRow(IDE_GIT_CONFLICTS_GAP, mpYours, mpTheirs, mpMerge);

	pBody = OTMalloc<CGridContainer>(pWindow, CSH_Stretch, CSV_Stretch);
	szMeaning.Init();
	AppendMeaning(&szMeaning);
	aszLines.Init();
	aszLines.Split(szMeaning.Text(), '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pLabel = OTMalloc<CLabel>(pWindow, mpcContent->GetTheme()->GetFont(), aszLines.GetText(i));
		pLabel->SetAlignment(CSH_Left, CSV_Top);
		pBody->AddComponent(pLabel, 0, (int32)i, 1, 1, 1, 0);
	}
	pBody->AddGap(0, (int32)aszLines.NumElements(), 1, IDE_GIT_CONFLICTS_GAP);
	pBody->AddComponent(mpDialog->CreateAboveButtons(mpTable, pButtons, IDE_GIT_CONFLICTS_GAP), 0, (int32)aszLines.NumElements() + 1, 1, 1, 1, 1);
	aszLines.Kill();
	szMeaning.Kill();

	mpDialog->SetBody(pBody, mpTable->GetTree());
	mpDialog->SetOKCaption("Close");
	mpDialog->SetCancelCaption(NULL);
	mpDialog->SetResizable(IDE_GIT_CONFLICTS_WIDTH / 2, IDE_GIT_CONFLICTS_MINIMUM);
	mpDialog->SetTicker(this, &CIDEGitConflicts::DialogTick);
}


//////////////////////////////////////////////////////////////////////////
//
// Which side is whose, and what becomes of a stash.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::AppendMeaning(CChars* pszDest)
{
	CGitSavedStash	cStash;
	const char*		szBranch;

	szBranch = mpcRepository->GetStatus()->IsDetached() ? "the commit checked out" : mpcRepository->GetStatus()->GetBranch();
	switch (mpcRepository->GetOperation())
	{
	case GOP_Merge:
		pszDest->Append("Merging into ")->Append(szBranch)->Append(".  Yours is ")->Append(szBranch)->Append(", theirs is what is being merged into it.");
		break;

	case GOP_Rebase:
		pszDest->Append("Rebasing ")->Append(mpcRepository->GetOperationBranch())->Append(".  Yours is the commit being rebased, theirs is what it goes on top of.");
		break;

	case GOP_CherryPick:
		pszDest->Append("Cherry-picking to ")->Append(szBranch)->Append(".  Yours is ")->Append(szBranch)->Append(", theirs is the commit being picked.");
		break;

	case GOP_Revert:
		pszDest->Append("Reverting a commit on ")->Append(szBranch)->Append(".  Yours is ")->Append(szBranch)->Append(", theirs is the files without the commit.");
		break;

	default:
		pszDest->Append("Unstashing.  Yours is the changes that were stashed, theirs is ")->Append(szBranch)->Append(" as it was committed.\n");
		cStash.Init(mpcRepository);
		if (cStash.Read() && cStash.IsAppliedHere())
		{
			pszDest->Append("The stash is kept until every file is resolved.");
		}
		else
		{
			pszDest->Append("The stash is still in git's list, and stays there: it isn't one the IDE made.");
		}
		cStash.Kill();
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The files as they are now; the dialog closes if there are none.  The
// one at the place of the first selected is selected, so they can be gone
// through in order.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::ShowFiles(void)
{
	Ptr<CTreeContainer>	pTree;
	SGitConflict*		psConflict;
	SGitChange			sChange;
	size				i;
	int32				iNode;
	int32				iSelected;
	bool				bSwapped;

	pTree = mpTable->GetTree();
	iSelected = pTree->GetSelectedNode();
	mcConflicts.Read();
	pTree->RemoveAllNodes();
	bSwapped = mcConflicts.IsTheirsYours();
	for (i = 0; i < mcConflicts.NumConflicts(); i++)
	{
		psConflict = mcConflicts.GetConflict(i);
		sChange.szPath.Init(psConflict->szPath);
		sChange.szOriginalPath.Init();
		sChange.eState = GFS_Conflicted;
		iNode = AddIDEChangeNode(mpcContent, pTree, TREE_NO_NODE, &sChange, (int64)i);
		sChange.szOriginalPath.Kill();
		sChange.szPath.Kill();
		mpTable->SetCellText(iNode, 1, gaszGitSideChanges[bSwapped ? psConflict->eTheirs : psConflict->eOurs]);
		mpTable->SetCellText(iNode, 2, gaszGitSideChanges[bSwapped ? psConflict->eOurs : psConflict->eTheirs]);
	}
	if (mcConflicts.NumConflicts() == 0)
	{
		mpDialog->Close("OK");
		return;
	}
	if (iSelected == TREE_NO_NODE)
	{
		iSelected = 0;
	}
	pTree->SelectNode((iSelected < pTree->NumNodes()) ? iSelected : pTree->NumNodes() - 1);
	SelectionChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's tick: what was asked for is run.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::DialogTick(void)
{
	int64	iWait;

	if (mpDialog.IsNull())
	{
		return;
	}
	iWait = mpcContent->GetGitCommands()->PollGitCommands();
	if (iWait >= 0)
	{
		mpDialog->GetWindow()->RequestTick((uint32)iWait);
	}
}


void CIDEGitConflicts::SelectionChanged(void)
{
	bool	bCan;

	bCan = (meTask == IGCT_None) && (mpTable->GetTree()->NumSelected() > 0);
	mpYours->SetEnabled(bCan);
	mpTheirs->SetEnabled(bCan);
	mpMerge->SetEnabled(GetMerged() != NULL);
}


void CIDEGitConflicts::AcceptYours(CButton*) { Accept(true); }
void CIDEGitConflicts::AcceptTheirs(CButton*) { Accept(false); }


//////////////////////////////////////////////////////////////////////////
//
// The files selected are resolved with one side's version, or deleted if
// that side deleted them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::Accept(bool bYours)
{
	CGitResolveTask*	pcTask;
	CArrayInt			aiNodes;
	size				i;

	if (meTask != IGCT_None)
	{
		return;
	}
	pcTask = NewMalloc<CGitResolveTask>();
	pcTask->Init(mpcRepository, (bYours != mcConflicts.IsTheirsYours()) ? GCS_Ours : GCS_Theirs);
	aiNodes.Init();
	mpTable->GetTree()->GetSelectedNodes(&aiNodes);
	for (i = 0; i < aiNodes.NumElements(); i++)
	{
		pcTask->AddConflict(mcConflicts.GetConflict((size)mpTable->GetTree()->GetNodeData(aiNodes.GetValue(i))));
	}
	aiNodes.Kill();
	Run(pcTask, IGCT_Resolve);
	SelectionChanged();
	mpDialog->GetWindow()->RequestTick(0);
}


//////////////////////////////////////////////////////////////////////////
//
// The one selected, for the merge tool, which says so if it is a file it
// doesn't merge.
//
//////////////////////////////////////////////////////////////////////////
SGitConflict* CIDEGitConflicts::GetMerged(void)
{
	SGitConflict*	psConflict;

	if ((meTask != IGCT_None) || (mpTable->GetTree()->NumSelected() != 1))
	{
		return NULL;
	}
	psConflict = mcConflicts.GetConflict((size)mpTable->GetTree()->GetNodeData(mpTable->GetTree()->GetSelectedNode()));
	return psConflict;
}


void CIDEGitConflicts::Merge(CButton*) { MergeSelected(); }


//////////////////////////////////////////////////////////////////////////
//
// Merge..., or a double click: the selected file is opened in the merge
// tool, from a posted call, as a window over a window is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::MergeSelected(void)
{
	if (GetMerged() != NULL)
	{
		mpDialog->GetWindow()->Post(this, &CIDEGitConflicts::ShowMergeTool);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The merge tool, shown over the dialog for the selected file until it
// is closed.  A side accepted there is taken as Accept Yours and Accept
// Theirs take one; the result applied is in the file already, which is
// marked resolved as it is, and the tool then opens for the next file.
// Cancelled, the file stays in conflict.  A file the tool doesn't merge
// is said to be one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::ShowMergeTool(void)
{
	SGitConflict*		psConflict;
	CGitConflictFile*	pcFile;
	CChars				szPath;
	CChars				szRefusal;
	EIDEMergeOutcome	eOutcome;

	psConflict = GetMerged();
	if ((mpDialog.IsNull()) || (psConflict == NULL))
	{
		return;
	}
	szPath.Init();
	GetIDEChangePath(mpcRepository, psConflict->szPath.Text(), &szPath);
	szRefusal.Init();
	eOutcome = mpcContent->GetMergeTool()->Merge(mpcRepository, szPath.Text(), mpDialog->GetWindow(), &szRefusal);
	pcFile = mpcContent->GetMergeTool()->GetFile();
	if (eOutcome == IMO_Refused)
	{
		mpcContent->GetGitCommands()->Ask("Merge", szRefusal.Text(), NULL, "OK");
	}
	else if (eOutcome == IMO_AcceptedLeft)
	{
		Resolve(psConflict, pcFile->GetLeft()->eSide);
	}
	else if (eOutcome == IMO_AcceptedRight)
	{
		Resolve(psConflict, pcFile->GetRight()->eSide);
	}
	else if (eOutcome == IMO_Applied)
	{
		mbMergeNext = true;
		Resolve(psConflict, GCS_File);
	}
	szRefusal.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file in conflict is resolved: as a side has it, or as it is in the
// work tree.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::Resolve(SGitConflict* psConflict, EGitConflictSide eSide)
{
	CGitResolveTask*	pcTask;

	if (meTask != IGCT_None)
	{
		return;
	}
	pcTask = NewMalloc<CGitResolveTask>();
	pcTask->Init(mpcRepository, eSide);
	pcTask->AddConflict(psConflict);
	Run(pcTask, IGCT_Resolve);
	SelectionChanged();
	mpDialog->GetWindow()->RequestTick(0);
}


bool CIDEGitConflicts::CanMarkResolved(void)
{
	return (meTask == IGCT_None) && HasActiveTab() && (mpcContent->GetGitStatus()->GetGit()->GetFileState(mpcContent->GetDocuments()->GetActiveTab()->GetFileName()) == GFS_Conflicted);
}


//////////////////////////////////////////////////////////////////////////
//
// The active file is resolved as it is, asking first if it still has
// git's markers in it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::MarkResolved(void)
{
	CGitConflicts		cConflicts;
	CGitResolveTask*	pcTask;
	CChars				szPath;
	CArrayChars			aszItems;
	size				uiLine;
	size				i;
	bool				bResolve;

	mpcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
	if (mpcRepository == NULL)
	{
		return;
	}
	szPath.Init();
	mpcRepository->GetRelativePath(mpcContent->GetDocuments()->GetActiveTab()->GetFileName(), &szPath);
	bResolve = true;
	if (FindMarkers(&uiLine))
	{
		aszItems.Init();
		aszItems.Add(szPath.Text());
		bResolve = mpcContent->GetGitCommands()->Ask("Mark Resolved", "This file still has git's conflict markers in it.  Mark it resolved as it is?", &aszItems, "Mark Resolved") == IGA_Yes;
		aszItems.Kill();
	}
	if (bResolve)
	{
		pcTask = NewMalloc<CGitResolveTask>();
		pcTask->Init(mpcRepository, GCS_File);
		cConflicts.Init(mpcRepository);
		cConflicts.Read();
		for (i = 0; i < cConflicts.NumConflicts(); i++)
		{
			if (cConflicts.GetConflict(i)->szPath.Equals(szPath))
			{
				pcTask->AddConflict(cConflicts.GetConflict(i));
			}
		}
		cConflicts.Kill();
		Run(pcTask, IGCT_Resolve);
	}
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first line of the active file (from 0) that begins one of git's
// conflicts.  False if there is none, or no end to one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitConflicts::FindMarkers(size* puiLine)
{
	const char*	szLine;
	size		uiLine;
	bool		bStarted;

	bStarted = false;
	uiLine = 0;
	for (szLine = mpcContent->GetDocuments()->GetActiveTab()->GetEditor()->GetText(); szLine; uiLine++)
	{
		if (!bStarted && StringStartsWith(szLine, GIT_MARKER_START))
		{
			*puiLine = uiLine;
			bStarted = true;
		}
		else if (bStarted && StringStartsWith(szLine, GIT_MARKER_END))
		{
			return true;
		}
		szLine = strchr(szLine, '\n');
		szLine = szLine ? szLine + 1 : NULL;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What is left to do, on the status bar.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::ShowResolved(void)
{
	CChars	szStatus;
	size	uiLeft;

	uiLeft = mpcRepository->GetStatus()->NumConflicts();
	szStatus.Init();
	if (uiLeft > 0)
	{
		szStatus.Append("Resolved.  ")->Append((uint64)uiLeft)->Append((uiLeft == 1) ? " file is still in conflict." : " files are still in conflict.");
	}
	else
	{
		szStatus.Append("Every conflict is resolved.");
		if (mpcRepository->GetOperation() != GOP_None)
		{
			szStatus.Append("  Git, Continue goes on with the ")->Append(GetGitOperationNoun(mpcRepository->GetOperation()))->Append('.');
		}
	}
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
}


bool CIDEGitConflicts::CanAbort(void) { return (meTask == IGCT_None) && (FindStopped(true) != NULL); }


//////////////////////////////////////////////////////////////////////////
//
// What is under way abandoned, if it is meant: what was resolved so far
// is lost.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::Abort(void)
{
	CGitRepository*		pcRepository;
	CGitOperationTask*	pcTask;
	CChars				szTitle;
	CChars				szMessage;

	pcRepository = FindStopped(true);
	if (pcRepository == NULL)
	{
		return;
	}
	szTitle.Init("Abort ");
	szTitle.Append(GetGitOperationNoun(pcRepository->GetOperation()));
	szMessage.Init("Abandon the ");
	szMessage.Append(GetGitOperationNoun(pcRepository->GetOperation()));
	szMessage.Append(" and put the files back as they were before it?  What has been resolved so far is lost.");
	if (mpcContent->GetGitCommands()->Ask(szTitle.Text(), szMessage.Text(), NULL, "Abort") == IGA_Yes)
	{
		pcTask = NewMalloc<CGitOperationTask>();
		pcTask->Init(pcRepository, true);
		Run(pcTask, IGCT_Operation);
	}
	szMessage.Kill();
	szTitle.Kill();
}


bool CIDEGitConflicts::CanContinue(void)
{
	CGitRepository*	pcRepository;

	pcRepository = FindStopped(true);
	return (meTask == IGCT_None) && pcRepository && (pcRepository->GetStatus()->NumConflicts() == 0);
}


bool CIDEGitConflicts::Continue(void)
{
	CGitOperationTask*	pcTask;

	if (!CanContinue())
	{
		return false;
	}
	pcTask = NewMalloc<CGitOperationTask>();
	pcTask->Init(FindStopped(true), false);
	return Run(pcTask, IGCT_Operation);
}


Ptr<CDialog> CIDEGitConflicts::GetDialog(void) const { return mpDialog; }


//////////////////////////////////////////////////////////////////////////
//
// The dialog as text, for scripted runs: which side is whose, then its
// rows, and which of its buttons can be clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitConflicts::Print(CChars* pszDest)
{
	AppendMeaning(pszDest);
	pszDest->Append('\n');
	PrintIDECommitRows(mpTable, pszDest);
	pszDest->Append("Accept ")->Append(mpYours->IsEnabled() ? "enabled" : "disabled")->Append(", Merge ")->Append(mpMerge->IsEnabled() ? "enabled" : "disabled")->Append('\n');
}

