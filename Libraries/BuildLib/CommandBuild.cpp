/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BuildLib

Codaphela BuildLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BuildLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BuildLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "CommandBuild.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommandBuild::Init(CVcxSolution* pcSolution, CBuildConfiguration* pcConfiguration, const char* szRoot)
{
	CBuild::Init(pcSolution, pcConfiguration, szRoot);
	masCommands.Init();
	muiNext = 0;
	masRunning.Init();
	miAtOnce = NumHardwareThreads();
	mbFailed = false;
	mbCancel = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Programs still running are stopped.
//
//////////////////////////////////////////////////////////////////////////
void CCommandBuild::Kill(void)
{
	ClearRunning();
	masRunning.Kill();
	ClearCommands();
	masCommands.Kill();
	CBuild::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Stops the programs still running, outright.
//
//////////////////////////////////////////////////////////////////////////
void CCommandBuild::ClearRunning(void)
{
	size			i;
	SBuildRunning*	psRunning;

	for (i = 0; i < masRunning.NumElements(); i++)
	{
		psRunning = masRunning.Get(i);
		psRunning->cProcess.Kill();
		psRunning->aszLines.Kill();
	}
	masRunning.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// How many commands that can run beside each other run at once, at most:
// as many as the machine has hardware threads unless set.
//
//////////////////////////////////////////////////////////////////////////
void CCommandBuild::SetAtOnce(int iAtOnce)
{
	miAtOnce = iAtOnce;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommandBuild::ClearCommands(void)
{
	size			i;
	SBuildCommand*	psCommand;

	for (i = 0; i < masCommands.NumElements(); i++)
	{
		psCommand = masCommands.Get(i);
		psCommand->szDescription.Kill();
		psCommand->szDirectory.Kill();
		psCommand->aszArguments.Kill();
		psCommand->szExecutable.Kill();
	}
	masCommands.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A program to run, in szDirectory (NULL for this program's); add its
// arguments to the command's aszArguments.  It runs alone unless its
// iBeside is given a number.
//
//////////////////////////////////////////////////////////////////////////
SBuildCommand* CCommandBuild::AddCommand(const char* szExecutable, const char* szDirectory, const char* szDescription)
{
	SBuildCommand*	psCommand;

	psCommand = masCommands.Add();
	psCommand->iBeside = 0;
	psCommand->szExecutable.Init(szExecutable);
	psCommand->aszArguments.Init();
	psCommand->szDirectory.Init(szDirectory ? szDirectory : "");
	psCommand->szDescription.Init(szDescription);
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
// A Makefile project's build command (its configuration's
// NMakeBuildCommandLine) with its MSBuild macros expanded, run by the
// shell in the project's directory as Visual Studio runs it; its output
// is the build's like a compiler's.  NULL, adding nothing, if the project
// has no build command.  (Before, the macros went to the shell, which
// ran $(SolutionDir) as a command.)
//
//////////////////////////////////////////////////////////////////////////
SBuildCommand* CCommandBuild::AddMakefileCommand(SBuildProject* psProject)
{
	char*			szWritten;
	CChars			szCommandLine;
	CChars			szDescription;
	SBuildCommand*	psCommand;

	szWritten = psProject->pcConfiguration->GetProperty("NMakeBuildCommandLine");
	if ((szWritten == NULL) || (szWritten[0] == '\0'))
	{
		return NULL;
	}
	szCommandLine.Init();
	psProject->pcProject->ExpandMacros(szWritten, psProject->pcConfiguration, mpcSolution->GetDirectory(), &szCommandLine);
	szDescription.Init("Building ");
	szDescription.Append(psProject->pcProject->GetName());
	szDescription.Append(": ");
	szDescription.Append(szCommandLine);
#ifdef _WIN32
	psCommand = AddCommand("cmd.exe", psProject->pcProject->GetDirectory(), szDescription.Text());
	psCommand->aszArguments.Add("/c");
#else
	psCommand = AddCommand("/bin/sh", psProject->pcProject->GetDirectory(), szDescription.Text());
	psCommand->aszArguments.Add("-c");
#endif
	psCommand->aszArguments.Add(szCommandLine.Text());
	szDescription.Kill();
	szCommandLine.Kill();
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
// Works out what to run and runs the first.  False, with why in
// paszLines, if the build couldn't start.
//
//////////////////////////////////////////////////////////////////////////
bool CCommandBuild::Start(CArrayChars* paszLines)
{
	ClearRunning();
	ClearCommands();
	muiNext = 0;
	mbFailed = false;
	mbCancel = false;
	meState = BS_Running;
	if (!AddCommands(paszLines))
	{
		Finish(BS_Failed, paszLines);
		return false;
	}
	if (masCommands.NumElements() == 0)
	{
		paszLines->Add("Nothing to build.");
		Finish(BS_Succeeded, paszLines);
		return true;
	}
	return Continue(paszLines);
}


//////////////////////////////////////////////////////////////////////////
//
// Starts what can be started now.  Once nothing is running and nothing
// more is to be, the build has finished: false.
//
//////////////////////////////////////////////////////////////////////////
bool CCommandBuild::Continue(CArrayChars* paszLines)
{
	while (!mbCancel && !mbFailed && CanStartNext())
	{
		if (!StartCommand(paszLines))
		{
			mbFailed = true;
		}
	}
	if (masRunning.NumElements() > 0)
	{
		return true;
	}
	Finish(mbCancel ? BS_Cancelled : (mbFailed ? BS_Failed : BS_Succeeded), paszLines);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there is a next command and it can run now: nothing is running,
// or it runs beside the command before it and there is room.  (What is
// running then is that command and others it runs beside: nothing was
// started beside any other.)
//
//////////////////////////////////////////////////////////////////////////
bool CCommandBuild::CanStartNext(void)
{
	int	iBeside;

	if (muiNext == masCommands.NumElements())
	{
		return false;
	}
	if (masRunning.NumElements() == 0)
	{
		return true;
	}
	iBeside = masCommands.Get(muiNext)->iBeside;
	return (iBeside != 0) && (iBeside == masCommands.Get(muiNext - 1)->iBeside) && (masRunning.NumElements() < (size)miAtOnce);
}


//////////////////////////////////////////////////////////////////////////
//
// Runs command muiNext, which is the progress.
//
//////////////////////////////////////////////////////////////////////////
bool CCommandBuild::StartCommand(CArrayChars* paszLines)
{
	SBuildCommand*	psCommand;
	SBuildRunning*	psRunning;
	CChars			szProgress;
	SLogConfig		sLogConfig;
	bool			bStarted;

	psCommand = masCommands.Get(muiNext);
	szProgress.Init();
	szProgress.Append((uint32)(muiNext + 1));
	szProgress.Append(" of ");
	szProgress.Append((uint32)masCommands.NumElements());
	szProgress.Append(": ");
	szProgress.Append(psCommand->szDescription);
	SetProgress(szProgress.Text());
	SetSteps(muiNext - masRunning.NumElements(), masCommands.NumElements());
	szProgress.Kill();

	psRunning = masRunning.Add();
	psRunning->uiCommand = muiNext;
	psRunning->aszLines.Init();
	psRunning->cProcess.Init();
	//What a command starts (cl.exe under MSBuild, make's shells) is stopped with it when the build is cancelled.
	psRunning->cProcess.SetOwnGroup(true);
	muiNext++;

	//A program that isn't there is the build's failure, said in its output, not the log's error.
	sLogConfig = gcLogger.SetSilent();
	bStarted = psRunning->cProcess.Start(psCommand->szExecutable.Text(), &psCommand->aszArguments, psCommand->szDirectory.Empty() ? NULL : psCommand->szDirectory.Text());
	gcLogger.SetConfig(&sLogConfig);
	if (!bStarted || (psCommand->iBeside == 0))
	{
		paszLines->Add(psCommand->szDescription.Text());
	}
	if (!bStarted)
	{
		psRunning->cProcess.Kill();
		psRunning->aszLines.Kill();
		masRunning.RemoveTail();
		szProgress.Init("Could not run ");
		szProgress.Append(psCommand->szExecutable);
		szProgress.Append('.');
		paszLines->Add(szProgress.Text());
		szProgress.Kill();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds what the running programs have written.  When one exits what comes
// next is run, unless it failed.  Returns true while the build is running.
//
//////////////////////////////////////////////////////////////////////////
bool CCommandBuild::Poll(CArrayChars* paszLines)
{
	SBuildRunning*	psRunning;
	size			i;

	if (meState != BS_Running)
	{
		return false;
	}
	for (i = 0; i < masRunning.NumElements();)
	{
		psRunning = masRunning.Get(i);
		if (PollCommand(psRunning, paszLines))
		{
			i++;
		}
		else
		{
			psRunning->cProcess.Kill();
			psRunning->aszLines.Kill();
			masRunning.RemoveAt(i);
			SetSteps(muiNext - masRunning.NumElements(), masCommands.NumElements());
		}
	}
	return Continue(paszLines);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds what a running program has written to paszLines, or, if it runs
// beside others, all it wrote once it has exited.  True while it is
// running.  One that failed says how it exited, and has failed the build.
// What one of several wrote as a cancel stopped it isn't added: each
// would say that it was stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CCommandBuild::PollCommand(SBuildRunning* psRunning, CArrayChars* paszLines)
{
	SBuildCommand*	psCommand;
	CChars			szLine;
	size			i;

	psCommand = masCommands.Get(psRunning->uiCommand);
	if (psRunning->cProcess.Poll((psCommand->iBeside == 0) ? paszLines : &psRunning->aszLines))
	{
		return true;
	}
	if (mbCancel)
	{
		return false;
	}

	if (psCommand->iBeside != 0)
	{
		paszLines->Add(psCommand->szDescription.Text());
		for (i = 0; i < psRunning->aszLines.NumElements(); i++)
		{
			paszLines->Add(psRunning->aszLines.GetText(i));
		}
	}
	if (psRunning->cProcess.GetExitCode() != 0)
	{
		szLine.Init(psCommand->szExecutable);
		szLine.Append(" exited with ");
		szLine.Append(psRunning->cProcess.GetExitCode());
		szLine.Append('.');
		paszLines->Add(szLine.Text());
		szLine.Kill();
		mbFailed = true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The command added last isn't run after all.
//
//////////////////////////////////////////////////////////////////////////
void CCommandBuild::RemoveLastCommand(void)
{
	SBuildCommand*	psCommand;

	psCommand = masCommands.Tail();
	psCommand->aszArguments.Kill();
	psCommand->szDescription.Kill();
	psCommand->szDirectory.Kill();
	psCommand->szExecutable.Kill();
	masCommands.RemoveTail();
}


//////////////////////////////////////////////////////////////////////////
//
// The running programs are asked to stop, each with what it started (its
// own group: MSBuild cancels its build, make deletes what it was making),
// and no more are run; CProcess stops what is left outright after a grace
// time.  Poll says the build was cancelled once they have all exited.
// Not waited for here, so the IDE goes on meanwhile.
//
//////////////////////////////////////////////////////////////////////////
void CCommandBuild::Cancel(void)
{
	size	i;

	if ((meState != BS_Running) || mbCancel)
	{
		return;
	}
	for (i = 0; i < masRunning.NumElements(); i++)
	{
		masRunning.Get(i)->cProcess.Terminate();
	}
	mbCancel = true;
	SetProgress("Cancelling.");
}


size CCommandBuild::NumCommands(void) const { return masCommands.NumElements(); }
SBuildCommand* CCommandBuild::GetCommand(size uiIndex) { return masCommands.Get(uiIndex); }

