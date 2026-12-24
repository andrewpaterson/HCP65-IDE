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
#include "GitLib/GitCommit.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDEGitLogCommands.h"


#define IDE_GIT_RESET_WIDTH		560
#define IDE_GIT_MESSAGE_WIDTH	560
#define IDE_GIT_MESSAGE_HEIGHT	320
#define IDE_GIT_MESSAGE_GAP		8


//What each reset does with the files, in EGitReset's order.
static const char* gaszIDEGitResets[GRS_NumResets] =
{
	"Soft: files stay as they are, and what differs is staged",
	"Mixed: files stay as they are, and nothing is staged",
	"Hard: files are as in the commit, and uncommitted changes are lost",
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLogCommands::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpcRepository = NULL;
	meTask = IGLT_None;
	mszHash.Init();
	mszSubject.Init();
	mszMessage.Init();
	maszInTheWay.Init();
	PostInit();
}


void CIDEGitLogCommands::Class(void)
{
	CIDEFeature::Class();
	U_Pointer(mpcRepository);
	U_Unknown(EIDEGitLogTask, meTask);
	U_String(mszHash);
	U_String(mszSubject);
	U_String(mszMessage);
	U_Unknown(CArrayChars, maszInTheWay);
	M_Pointer(mpDialog);
	M_Pointer(mpMessage);
}


void CIDEGitLogCommands::Free(void)
{
	maszInTheWay.Kill();
	mszMessage.Kill();
	mszSubject.Kill();
	mszHash.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLogCommands::Clear(void)
{
	mpcRepository = NULL;
	meTask = IGLT_None;
}


void CIDEGitLogCommands::SetCommit(CGitRepository* pcRepository, SGitLogCommit* psCommit)
{
	mpcRepository = pcRepository;
	mszHash.Set(psCommit->szHash);
	mszSubject.Set(psCommit->szSubject);
}


//////////////////////////////////////////////////////////////////////////
//
// A merge can't be picked or reverted: which of its sides isn't said.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitLogCommands::CanPick(CGitRepository* pcRepository, SGitLogCommit* psCommit)
{
	return (pcRepository->GetOperation() == GOP_None) && !psCommit->szParents.Contains(' ');
}


bool CIDEGitLogCommands::CanReset(CGitRepository* pcRepository) { return (pcRepository->GetOperation() == GOP_None) && !pcRepository->GetStatus()->IsDetached(); }


//////////////////////////////////////////////////////////////////////////
//
// The branch's last commit, if there is one before it to go back to.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitLogCommands::CanUndo(CGitRepository* pcRepository, SGitLogCommit* psCommit)
{
	return CanReset(pcRepository) && !psCommit->szParents.Empty() && !psCommit->szParents.Contains(' ') && psCommit->szHash.Equals(pcRepository->GetStatus()->GetHead());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the commit is on the branch's upstream already, as far as has
// been fetched.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitLogCommands::IsPushed(void)
{
	const char*	szUpstream;

	szUpstream = mpcRepository->GetStatus()->GetUpstream();
	return (szUpstream[0] != '\0') && IsGitAncestor(mpcRepository, mszHash.Text(), szUpstream);
}


void CIDEGitLogCommands::Pick(CGitRepository* pcRepository, SGitLogCommit* psCommit, bool bRevert)
{
	SetCommit(pcRepository, psCommit);
	meTask = bRevert ? IGLT_Revert : IGLT_CherryPick;
	RunPick(false);
}


void CIDEGitLogCommands::RunPick(bool bSmart)
{
	CGitPickTask*	pcTask;

	pcTask = NewMalloc<CGitPickTask>();
	pcTask->Init(mpcRepository, mszHash.Text(), meTask == IGLT_Revert);
	if (bSmart)
	{
		pcTask->SetSmart((meTask == IGLT_Revert) ? "changes before reverting a commit" : "changes before a cherry-pick");
	}
	mpcContent->GetGitCommands()->Run(pcTask, this, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The branch moved to the commit, after asking what becomes of the files.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLogCommands::Reset(CGitRepository* pcRepository, SGitLogCommit* psCommit)
{
	Ptr<CComboBox>	pReset;
	CChars			szText;
	int32			iReset;

	SetCommit(pcRepository, psCommit);
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Git Reset");
	szText.Init(pcRepository->GetStatus()->GetBranch());
	szText.Append(" -> ")->Append(mszHash.Text(), IDE_GIT_SHORT_HASH)->Append("  ")->Append(mszSubject);
	mpDialog->GetForm()->AddText(szText.Text(), false);
	szText.Kill();
	pReset = mpDialog->AddComboBox("Reset:", gaszIDEGitResets, GRS_NumResets, GRS_Mixed);
	mpDialog->SetOKCaption("Reset");
	iReset = mpDialog->Show(IDE_GIT_RESET_WIDTH) ? pReset->GetSelected() : -1;
	mpDialog = NULL;
	if (iReset >= 0)
	{
		RunReset((EGitReset)iReset, mszHash.Text(), IGLT_Reset);
	}
}


void CIDEGitLogCommands::RunReset(EGitReset eReset, const char* szRevision, EIDEGitLogTask eTask)
{
	CGitCommandTask*	pcTask;

	pcTask = NewMalloc<CGitCommandTask>();
	pcTask->Init(mpcRepository, (eTask == IGLT_Undo) ? "Undo Commit" : "Reset");
	pcTask->AddArgument("reset");
	pcTask->AddArgument(GetGitResetName(eReset));
	pcTask->AddArgument(szRevision);
	pcTask->AddArgument("--");
	meTask = eTask;
	mpcContent->GetGitCommands()->Run(pcTask, this, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The last commit taken back, its changes left as they were before it was
// made.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLogCommands::Undo(CGitRepository* pcRepository, SGitLogCommit* psCommit)
{
	CChars	szText;
	bool	bUndo;

	SetCommit(pcRepository, psCommit);
	ReadGitMessage(mpcRepository, mszHash.Text(), &mszMessage);
	bUndo = true;
	if (IsPushed())
	{
		szText.Init("This commit is already on ");
		szText.Append(mpcRepository->GetStatus()->GetUpstream())->Append(".\nOnce it is undone the branch needs a forced push.");
		bUndo = mpcContent->GetGitCommands()->Ask("Undo Commit", szText.Text(), NULL, "Undo") == IGA_Yes;
		szText.Kill();
	}
	if (bUndo)
	{
		RunReset(GRS_Soft, psCommit->szParents.Text(), IGLT_Undo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last commit is amended.  An earlier one is made again, with those
// after it, which git can't do over a merge.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLogCommands::EditMessage(CGitRepository* pcRepository, SGitLogCommit* psCommit)
{
	CGitCommitTask*	pcAmend;
	CGitRewordTask*	pcReword;
	CGitTask*		pcTask;
	CChars			szMessage;
	bool			bLast;

	SetCommit(pcRepository, psCommit);
	bLast = mszHash.Equals(mpcRepository->GetStatus()->GetHead());
	if (!bLast && !IsGitAncestor(mpcRepository, mszHash.Text(), "HEAD"))
	{
		mpcContent->ShowStatus("Its message can't be changed: the commit isn't on the branch checked out.");
		return;
	}
	if (!bLast && HasGitMergesAfter(mpcRepository, mszHash.Text()))
	{
		mpcContent->ShowStatus("Its message can't be changed: there is a merge between the commit and the branch's last.");
		return;
	}

	szMessage.Init();
	ReadGitMessage(mpcRepository, mszHash.Text(), &szMessage);
	if (AskMessage(&szMessage))
	{
		if (bLast)
		{
			pcAmend = NewMalloc<CGitCommitTask>();
			pcAmend->Init(mpcRepository, szMessage.Text(), true);
			pcTask = pcAmend;
		}
		else
		{
			pcReword = NewMalloc<CGitRewordTask>();
			pcReword->Init(mpcRepository, mszHash.Text(), szMessage.Text());
			pcTask = pcReword;
		}
		meTask = IGLT_Message;
		mpcContent->GetGitCommands()->Run(pcTask, this, true);
	}
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// False if Cancel was clicked or the message wasn't changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitLogCommands::AskMessage(CChars* pszMessage)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CScrollPane>	pPane;
	Ptr<CGridContainer>	pBody;
	Ptr<CLabel>			pLabel;
	CChars				szText;
	bool				bResult;

	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Edit Commit Message");
	pWindow = mpDialog->GetWindow();
	pTheme = mpcContent->GetTheme();
	OTMallocHeld<CTextArea>(mpMessage, pWindow, pTheme, mpcContent->GetCodeFamily(), pszMessage->Text());
	mpMessage->SetWordWrap(true);
	mpMessage->SetColour(pTheme->GetColour(TC_Text));
	mpMessage->SetAlignment(CSH_Stretch, CSV_Stretch);
	pPane = OTMalloc<CScrollPane>(pWindow, pTheme);
	pPane->SetContent(mpMessage);
	pPane->SetAlignment(CSH_Stretch, CSV_Stretch);

	szText.Init("Message of ");
	szText.Append(mszHash.Text(), IDE_GIT_SHORT_HASH)->Append(':');
	pLabel = OTMalloc<CLabel>(pWindow, pTheme->GetFont(), szText.Text());
	pLabel->SetAlignment(CSH_Left, CSV_Top);
	szText.Kill();
	pBody = OTMalloc<CGridContainer>(pWindow, CSH_Stretch, CSV_Stretch);
	pBody->AddComponent(pLabel, 0, 0, 1, 1, 1, 0);
	pBody->AddGap(0, 1, 1, IDE_GIT_MESSAGE_GAP);
	pBody->AddComponent(CreateLine(pWindow), 0, 2, 1, 1, 1, 0);
	pBody->AddComponent(pPane, 0, 3, 1, 1, 1, 1);
	pBody->AddComponent(CreateLine(pWindow), 0, 4, 1, 1, 1, 0);
	pBody->AddGap(0, 5, 1, IDE_GIT_MESSAGE_GAP);
	if (IsPushed())
	{
		szText.Init("It is already on ");
		szText.Append(mpcRepository->GetStatus()->GetUpstream())->Append(": the branch will need a forced push.");
		pLabel = OTMalloc<CLabel>(pWindow, pTheme->GetFont(), szText.Text());
		pLabel->SetAlignment(CSH_Left, CSV_Top);
		pBody->AddComponent(pLabel, 0, 6, 1, 1, 1, 0);
		pBody->AddGap(0, 7, 1, IDE_GIT_MESSAGE_GAP);
		szText.Kill();
	}

	mpDialog->SetBody(pBody, mpMessage);
	mpDialog->SetApprover(this, &CIDEGitLogCommands::ApproveMessage);
	mpDialog->SetResizable(IDE_GIT_MESSAGE_WIDTH / 2, IDE_GIT_MESSAGE_HEIGHT / 2);
	bResult = mpDialog->Show(IDE_GIT_MESSAGE_WIDTH, IDE_GIT_MESSAGE_HEIGHT);
	szText.Init(mpMessage->GetText());
	szText.StripWhitespace(true);
	bResult &= !szText.Equals(*pszMessage);
	pszMessage->Set(szText);
	szText.Kill();
	mpMessage = NULL;
	mpDialog = NULL;
	return bResult;
}


bool CIDEGitLogCommands::ApproveMessage(void)
{
	CChars	szText;
	bool	bResult;

	szText.Init(mpMessage->GetText());
	szText.StripWhitespace(true);
	bResult = !szText.Empty();
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLogCommands::GitTaskEnded(CGitTask* pcTask)
{
	CGitPickTask*	pcPick;

	pcPick = ((meTask == IGLT_CherryPick) || (meTask == IGLT_Revert)) ? (CGitPickTask*)pcTask : NULL;
	if (pcTask->Succeeded())
	{
		if (pcPick && pcPick->StoppedOnConflicts())
		{
			mpcContent->GetGitConflicts()->PostConflicts(pcTask->GetRepository());
			return;
		}
		ShowDone(pcTask);
		return;
	}
	if (pcPick && (pcPick->GetRefusal() == GRF_LocalChanges))
	{
		maszInTheWay.ReInit();
		maszInTheWay.Copy(pcPick->GetInTheWay());
		mpcContent->GetWindow()->Post(this, &CIDEGitLogCommands::AskInTheWay);
		return;
	}
	if (pcPick)
	{
		mpcContent->GetGitCommands()->ShowRefusal(pcPick);
	}
	else
	{
		mpcContent->GetGitCommands()->ShowFailure(pcTask);
	}
}


void CIDEGitLogCommands::AskInTheWay(void)
{
	const char*	szTitle;

	if (mpcRepository == NULL)
	{
		return;
	}
	szTitle = (meTask == IGLT_Revert) ? "Revert Commit" : "Cherry-pick";
	if (mpcContent->GetGitCommands()->Ask(szTitle, "Your uncommitted changes are in the way.\nThey can be stashed, and put back after.", &maszInTheWay, (meTask == IGLT_Revert) ? "Smart Revert" : "Smart Cherry-pick") == IGA_Yes)
	{
		RunPick(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An undone commit's message is in the Commit window for the next, unless
// one is being written.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitLogCommands::ShowDone(CGitTask* pcTask)
{
	CChars	szStatus;

	szStatus.Init();
	switch (meTask)
	{
	case IGLT_CherryPick:
		if (((CGitPickTask*)pcTask)->IsEmpty())
		{
			szStatus.Append("There was nothing to cherry-pick: the branch has these changes already.");
		}
		else
		{
			szStatus.Append("Cherry-picked: ")->Append(mszSubject);
		}
		break;

	case IGLT_Revert:
		if (((CGitPickTask*)pcTask)->IsEmpty())
		{
			szStatus.Append("There was nothing to revert: the branch hasn't these changes any more.");
		}
		else
		{
			szStatus.Append("Reverted: ")->Append(mszSubject);
		}
		break;

	case IGLT_Undo:
		szStatus.Append("Undone, its changes left uncommitted: ")->Append(mszSubject);
		if (mpcContent->GetCommit()->GetMessageArea()->GetText()[0] == '\0')
		{
			mpcContent->GetCommit()->SetMessage(mszMessage.Text());
		}
		break;

	case IGLT_Message:
		szStatus.Append("Changed the commit's message.");
		break;

	default:
		szStatus.Append(pcTask->GetRepository()->GetStatus()->GetBranch())->Append(" is reset to ")->Append(mszHash.Text(), IDE_GIT_SHORT_HASH)->Append(": ")->Append(mszSubject);
		break;
	}
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
}

