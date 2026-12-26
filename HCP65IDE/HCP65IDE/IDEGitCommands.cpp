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
#include "BaseLib/PointerFunctions.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEGitCommands.h"


#define IDE_GIT_COMMANDS_POLL	20	//Milliseconds between looks at git while it runs.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	masTasks.Init();
	mbRecent = false;
	mbScrollToEnd = false;
	PostInit();
}


void CIDEGitCommands::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDEGitTasks, masTasks);
	U_Bool(mbRecent);
	U_Bool(mbScrollToEnd);
	M_Pointer(mpDialog);
	M_Pointer(mpConsole);
	M_Pointer(mpConsolePane);
	M_Pointer(mpConsoleMenu);
	M_Pointer(mpConsoleTab);
}


//////////////////////////////////////////////////////////////////////////
//
// What is left running was let finish (StopAll) before the repositories
// went.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::Free(void)
{
	size	i;

	for (i = 0; i < masTasks.NumElements(); i++)
	{
		SafeKill(masTasks.Get(i)->pcTask);
	}
	masTasks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Git.Cancel", "Cancel Git Command", "", Ptr<CImageCel>(), this, &CIDEGitCommands::CancelRunning)->SetEnabledCheck(this, &CIDEGitCommands::CanCancel);
}


//////////////////////////////////////////////////////////////////////////
//
// The Git tool window's Console tab, read only, with Stop and Clear All
// in its menu.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::CreateConsole(void)
{
	OTMallocHeld<CTextArea>(mpConsole, mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetCodeFamily(), "");
	mpConsole->SetEditable(false);
	mpConsole->SetTiledText(true);
	mpConsole->SetColour(mpcContent->GetTheme()->GetColour(TC_Text));
	mpConsole->SetAlignment(CSH_Stretch, CSV_Stretch);
	OTMallocHeld<CScrollPane>(mpConsolePane, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpConsolePane->SetContent(mpConsole);
	mpConsolePane->SetAlignment(CSH_Stretch, CSV_Stretch);
	OTMallocHeld<CIDEOutputMenu>(mpConsoleMenu, mpcContent, mpConsole);
	mpConsoleMenu->AddSeparator();
	mpConsoleMenu->AddCommand(mpcContent->GetCommands()->Find("Git.Cancel"));
	mpConsoleMenu->AddOwnCommand("GitConsole.Clear", "Clear All", "", this, &CIDEGitCommands::ClearConsole);
	mpConsoleTab = mpcContent->GetGitWindow()->AddTab("Console", mpConsolePane, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there is a git that can do what the features ask, looked at
// once: if not the status line says why not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitCommands::CanRun(void)
{
	CChars	szStatus;
	int		iMajor;
	int		iMinor;

	if (mbRecent)
	{
		return true;
	}
	if (!ReadGitVersion(&iMajor, &iMinor))
	{
		mpcContent->ShowStatus("git couldn't be run: is it installed, and on the path?");
		return false;
	}
	mbRecent = (iMajor > IDE_GIT_MAJOR) || ((iMajor == IDE_GIT_MAJOR) && (iMinor >= IDE_GIT_MINOR));
	if (!mbRecent)
	{
		szStatus.Init("git ");
		szStatus.Append(iMajor)->Append('.')->Append(iMinor)->Append(" is too old: the IDE needs ");
		szStatus.Append(IDE_GIT_MAJOR)->Append('.')->Append(IDE_GIT_MINOR)->Append(" or later.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
	return mbRecent;
}


//////////////////////////////////////////////////////////////////////////
//
// pcTask, which this owns from now, is run once what was asked for before
// it has ended; pcListener (NULL for none) is told when it has.  With
// bWorkTree it reads or changes the files, so every open file is saved
// first.  False, with the task killed, if it can't be: git is too old, or
// a file couldn't be saved.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitCommands::Run(CGitTask* pcTask, CIDEGitListener* pcListener, bool bWorkTree)
{
	SIDEGitTask*	psTask;
	bool			bResult;

	bResult = CanRun();
	if (bResult && bWorkTree && !mpcContent->GetDocuments()->SaveAllFiles())
	{
		mpcContent->ShowStatus("A file couldn't be saved, so git wasn't run.");
		bResult = false;
	}
	if (!bResult)
	{
		SafeKill(pcTask);
		return false;
	}

	psTask = masTasks.Add();
	psTask->pcTask = pcTask;
	psTask->pcListener = pcListener;
	psTask->bWorkTree = bWorkTree;
	psTask->bStarted = false;
	UpdateHold();
	StartFirst();
	mpcContent->GetWindow()->RequestTick(IDE_GIT_COMMANDS_POLL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first task, if there is one, is started if it hasn't been.  One
// that has nothing to run ends at the next look, as any does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::StartFirst(void)
{
	if (IsRunning() && !masTasks.Get(0)->bStarted)
	{
		masTasks.Get(0)->bStarted = true;
		masTasks.Get(0)->pcTask->Start();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Files changed on the disk aren't followed while a task that may change
// them runs or waits.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::UpdateHold(void)
{
	size	i;
	bool	bHeld;

	bHeld = false;
	for (i = 0; i < masTasks.NumElements(); i++)
	{
		bHeld |= masTasks.Get(i)->bWorkTree;
	}
	mpcContent->GetExternalChanges()->SetHeld(bHeld);
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: the task running is looked at, and when it has ended whoever
// asked for it is told and the next started.  Returns the milliseconds
// until it next needs a tick, -1 for none.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEGitCommands::PollGitCommands(void)
{
	ScrollConsole();
	while (masTasks.NumElements() > 0)
	{
		if (masTasks.Get(0)->pcTask->Poll())
		{
			return IDE_GIT_COMMANDS_POLL;
		}
		EndFirst();
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The first task has ended: what it said goes in the console, its
// repository's status is read as it is now, and whoever asked is told,
// who may ask for more.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::EndFirst(void)
{
	SIDEGitTask	sTask;
	CChars		szConsole;

	sTask = *masTasks.Get(0);
	masTasks.RemoveAt(0);
	szConsole.Init();
	ToIDEText(sTask.pcTask->GetConsole(), &szConsole);
	mpConsole->AppendText(szConsole.Text(), mpcContent->GetTheme()->GetColour(TC_Text));
	szConsole.Kill();
	mbScrollToEnd = true;

	sTask.pcTask->GetRepository()->ReadStatus();
	mpcContent->GetGitLog()->RepositoryChanged(sTask.pcTask->GetRepository());
	if (sTask.pcListener)
	{
		sTask.pcListener->GitTaskEnded(sTask.pcTask);
	}
	SafeKill(sTask.pcTask);
	UpdateHold();
	StartFirst();
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going (the solutions closed, or the IDE): what is
// running is let finish, or cancelled if it can be, and nothing that
// waited is run.  No one is told.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::StopAll(void)
{
	size		i;
	CGitTask*	pcTask;

	for (i = 0; i < masTasks.NumElements(); i++)
	{
		pcTask = masTasks.Get(i)->pcTask;
		pcTask->Cancel();
		while (pcTask->Poll())
		{
			ThreadSleep(2);
		}
		SafeKill(pcTask);
	}
	masTasks.ReInit();
	UpdateHold();
}


//////////////////////////////////////////////////////////////////////////
//
// Git's Cancel Git Command.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::CancelRunning(void)
{
	if (IsRunning())
	{
		masTasks.Get(0)->pcTask->Cancel();
	}
}


bool CIDEGitCommands::CanCancel(void) { return IsRunning() && masTasks.Get(0)->pcTask->IsRunning() && masTasks.Get(0)->pcTask->CanCancel(); }
bool CIDEGitCommands::IsRunning(void) const { return masTasks.NumElements() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether something is being done to the repository, or waits to be.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitCommands::IsRunningOn(CGitRepository* pcRepository)
{
	size	i;

	for (i = 0; i < masTasks.NumElements(); i++)
	{
		if (masTasks.Get(i)->pcTask->GetRepository() == pcRepository)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What is running, and how far it is if git says: "Push: Writing objects:
// 45% (9/20)".  Nothing if nothing is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::AppendProgress(CChars* pszDest)
{
	CChars	szProgress;

	if (masTasks.NumElements() == 0)
	{
		return;
	}
	pszDest->Append(masTasks.Get(0)->pcTask->GetTitle());
	szProgress.Init();
	masTasks.Get(0)->pcTask->GetProgress(&szProgress);
	if (szProgress.Contains('%'))
	{
		pszDest->Append(": ")->Append(szProgress);
	}
	else
	{
		pszDest->Append("...");
	}
	szProgress.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The task failed: the status line says so with the first line of why,
// and the console, which has it all, is shown.  One cancelled only says
// so.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::ShowFailure(CGitTask* pcTask)
{
	CChars		szStatus;
	const char*	szErrors;

	szStatus.Init(pcTask->GetTitle());
	if (pcTask->WasCancelled())
	{
		szStatus.Append(" cancelled.");
	}
	else
	{
		szErrors = pcTask->GetErrors();
		szStatus.Append(" failed: ");
		szStatus.Append(szErrors, strcspn(szErrors, "\n"));
		ShowConsole();
	}
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A command that changes the files, which git may have refused for those
// it doesn't track: it says which, and what to do.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::ShowRefusal(CGitWorkTreeTask* pcTask)
{
	CChars	szStatus;

	ShowFailure(pcTask);
	if (pcTask->GetRefusal() == GRF_Untracked)
	{
		szStatus.Init(pcTask->GetTitle());
		szStatus.Append(" refused: ");
		pcTask->GetInTheWay()->Join(&szStatus, ", ");
		szStatus.Append((pcTask->GetInTheWay()->NumElements() == 1) ? " isn't in git here, and would be overwritten.  Move or delete it first." : " aren't in git here, and would be overwritten.  Move or delete them first.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What pcTask didn't do: a refusal's reason too if it changes the files, when
// it is given as pcWorkTree as well (NULL if not).
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::ShowNotDone(CGitTask* pcTask, CGitWorkTreeTask* pcWorkTree)
{
	if (pcWorkTree)
	{
		ShowRefusal(pcWorkTree);
	}
	else
	{
		ShowFailure(pcTask);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Asks szMessage over the files it is about, if any (paszItems may be
// NULL), with szButton, szOther before it (NULL for none) and Cancel,
// called szCancel if that isn't NULL.  Asked from a posted call, as any
// dialog is shown.
//
//////////////////////////////////////////////////////////////////////////
EIDEGitAnswer CIDEGitCommands::Ask(const char* szTitle, const char* szMessage, CArrayChars* paszItems, const char* szButton, const char* szOther, const char* szCancel)
{
	EIDEGitAnswer	eAnswer;
	size			i;

	OTMallocHeld<CMessageDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szTitle, szMessage);
	for (i = 0; paszItems && (i < paszItems->NumElements()); i++)
	{
		mpDialog->AddItem(paszItems->GetText(i));
	}
	mpDialog->GetDialog()->SetOKCaption(szButton);
	if (szOther)
	{
		mpDialog->GetDialog()->AddExtraButton(szOther);
	}
	if (szCancel)
	{
		mpDialog->GetDialog()->SetCancelCaption(szCancel);
	}
	eAnswer = IGA_Cancel;
	if (mpDialog->Show())
	{
		eAnswer = IGA_Yes;
	}
	else if (szOther && (StringCompare(mpDialog->GetDialog()->GetClicked(), szOther) == 0))
	{
		eAnswer = IGA_Other;
	}
	mpDialog = NULL;
	return eAnswer;
}


//////////////////////////////////////////////////////////////////////////
//
// What was added to the console last is kept in view, once it is laid
// out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommands::ScrollConsole(void)
{
	if (mbScrollToEnd && mpcContent->GetGitWindow()->IsTabVisible(mpConsoleTab))
	{
		mbScrollToEnd = false;
		mpConsolePane->SetScrollPosition(0, mpConsole->GetDesiredSize().y);
	}
}


void CIDEGitCommands::ClearConsole(void) { mpConsole->SetText(""); }
void CIDEGitCommands::ShowConsole(void) { mpcContent->GetGitWindow()->ShowTab(mpConsoleTab); }
Ptr<CTextArea> CIDEGitCommands::GetConsole(void) const { return mpConsole; }


//////////////////////////////////////////////////////////////////////////
//
// Tasks waiting their turn that won't have it.
//
//////////////////////////////////////////////////////////////////////////
void ForgetIDEGitTasks(CArrayGitTasks* papcTasks)
{
	CGitTask*	pcTask;
	size		i;

	for (i = 0; i < papcTasks->NumElements(); i++)
	{
		pcTask = *papcTasks->Get(i);
		SafeKill(pcTask);
	}
	papcTasks->ReInit();
}

