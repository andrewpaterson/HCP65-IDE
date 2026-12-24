/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela GitLib

Codaphela GitLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela GitLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela GitLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "GitCommand.h"


#define GIT_EXECUTABLE_LENGTH	1024


//The program run as git: "git" finds it on the path.
char gszGitExecutable[GIT_EXECUTABLE_LENGTH] = "git";

//Before the command's own arguments.  -C (and the repository) goes first.
const char* gaszGitOptions[] =
{
	"--no-pager",
	"--no-optional-locks",
	"-c", "core.quotepath=off",
	"-c", "color.ui=false",
	NULL
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitCommand::Init(void)
{
	mcProcess.Init();
	mszOutput.Init();
	mszErrors.Init();
	mbStarted = false;

	//(":" is git's own name for an editor that does nothing.)
	mcProcess.SetOwnGroup(true);
	mcProcess.SetOwnSession(true);
	mcProcess.SetEnvironment("GIT_TERMINAL_PROMPT", "0");
	mcProcess.SetEnvironment("GIT_EDITOR", ":");
	mcProcess.SetEnvironment("LANGUAGE", "en");
}


//////////////////////////////////////////////////////////////////////////
//
// A command still running is stopped.
//
//////////////////////////////////////////////////////////////////////////
void CGitCommand::Kill(void)
{
	mszErrors.Kill();
	mszOutput.Kill();
	mcProcess.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts git in szRepository (any folder in it) with paszArguments, the
// command and its own arguments, after the options it is always given.
// The last command's output and errors are cleared.  False if git
// couldn't be started or the last command is still running.
//
//////////////////////////////////////////////////////////////////////////
bool CGitCommand::Start(const char* szRepository, CArrayChars* paszArguments)
{
	CArrayChars	aszArguments;
	size		i;
	bool		bResult;

	if (mcProcess.IsRunning())
	{
		return false;
	}

	aszArguments.Init();
	aszArguments.Add("-C");
	aszArguments.Add(szRepository);
	for (i = 0; gaszGitOptions[i] != NULL; i++)
	{
		aszArguments.Add(gaszGitOptions[i]);
	}
	for (i = 0; i < paszArguments->NumElements(); i++)
	{
		aszArguments.Add(paszArguments->GetText(i));
	}

	mszOutput.Clear();
	mszErrors.Clear();
	bResult = mcProcess.StartCapture(gszGitExecutable, &aszArguments, NULL);
	aszArguments.Kill();
	mbStarted = bResult;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads what git has written so far.  True while it is running.
//
//////////////////////////////////////////////////////////////////////////
bool CGitCommand::Poll(void)
{
	return mcProcess.PollCapture(&mszOutput, &mszErrors);
}


//////////////////////////////////////////////////////////////////////////
//
// Starts git and waits for it.  True if it succeeded (exited with 0).
//
//////////////////////////////////////////////////////////////////////////
bool CGitCommand::Run(const char* szRepository, CArrayChars* paszArguments)
{
	if (!Start(szRepository, paszArguments))
	{
		return false;
	}
	mcProcess.WaitCapture(&mszOutput, &mszErrors);
	return Succeeded();
}


//////////////////////////////////////////////////////////////////////////
//
// Asks git to stop; Poll finds it has failed, and stops it outright if it
// hasn't in a few seconds.
//
//////////////////////////////////////////////////////////////////////////
void CGitCommand::Terminate(void)
{
	mcProcess.Terminate();
}


//////////////////////////////////////////////////////////////////////////
//
// The commands started from now on have the environment variable szName
// as szValue: an editor of a rebase's list of commits.
//
//////////////////////////////////////////////////////////////////////////
void CGitCommand::SetEnvironment(const char* szName, const char* szValue)
{
	mcProcess.SetEnvironment(szName, szValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces pszDest with the last thing git has said of how far it is, in
// its errors as read so far: "Receiving objects:  45% (9/20)".  git
// writes each over the last with a carriage return, given --progress.
//
//////////////////////////////////////////////////////////////////////////
void CGitCommand::GetProgress(CChars* pszDest)
{
	const char*	szErrors;
	size		uiStart;
	size		uiEnd;

	pszDest->Clear();
	szErrors = mszErrors.Text();
	uiEnd = mszErrors.Length();
	while ((uiEnd > 0) && ((szErrors[uiEnd - 1] == '\r') || (szErrors[uiEnd - 1] == '\n') || (szErrors[uiEnd - 1] == ' ')))
	{
		uiEnd--;
	}
	uiStart = uiEnd;
	while ((uiStart > 0) && (szErrors[uiStart - 1] != '\r') && (szErrors[uiStart - 1] != '\n'))
	{
		uiStart--;
	}
	pszDest->Append(&szErrors[uiStart], uiEnd - uiStart);
}


//////////////////////////////////////////////////////////////////////////
//
// True once git has exited with 0.  On Linux a git that couldn't be run
// exits with 127.
//
//////////////////////////////////////////////////////////////////////////
bool CGitCommand::Succeeded(void)
{
	return mbStarted && !mcProcess.IsRunning() && (mcProcess.GetExitCode() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// git run in szDirectory with paszArguments, waited for: what it wrote
// added to pszOutput if it succeeded, what it said of why it failed to
// pszErrors (NULL for neither).  True if it succeeded.  Before, each
// command that waited was these lines round its arguments.
//
//////////////////////////////////////////////////////////////////////////
bool RunGit(const char* szDirectory, CArrayChars* paszArguments, CChars* pszOutput, CChars* pszErrors)
{
	CGitCommand	cCommand;
	bool		bResult;

	cCommand.Init();
	bResult = cCommand.Run(szDirectory, paszArguments);
	if (bResult && pszOutput)
	{
		pszOutput->Append(cCommand.GetOutput()->Text(), cCommand.GetOutput()->Length());
	}
	if (!bResult && pszErrors)
	{
		pszErrors->Append(cCommand.GetErrors()->Text());
		pszErrors->StripWhitespace(true);
	}
	cCommand.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// RunGit for a question whose words are known: szCommand's, and szLast
// after them if it isn't NULL, which may have spaces in it.
//
//////////////////////////////////////////////////////////////////////////
bool AskGit(const char* szDirectory, const char* szCommand, const char* szLast, CChars* pszOutput)
{
	CArrayChars	aszArguments;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Split(szCommand, ' ');
	if (szLast)
	{
		aszArguments.Add(szLast);
	}
	bResult = RunGit(szDirectory, &aszArguments, pszOutput, NULL);
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces pszDest with the hash of the commit szRevision names.  False,
// with none, if it names none.
//
//////////////////////////////////////////////////////////////////////////
bool ReadGitRevision(const char* szRepository, const char* szRevision, CChars* pszDest)
{
	CChars	szCommit;
	bool	bResult;

	pszDest->Clear();
	szCommit.Init(szRevision);
	szCommit.Append("^{commit}");
	bResult = AskGit(szRepository, "rev-parse --verify --quiet", szCommit.Text(), pszDest);
	pszDest->StripWhitespace(true);
	szCommit.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The version of the git run ("git version 2.43.0"): 2 and 43.  False if
// it can't be run.
//
//////////////////////////////////////////////////////////////////////////
bool ReadGitVersion(int* piMajor, int* piMinor)
{
	CChars	szOutput;
	bool	bResult;

	szOutput.Init();
	bResult = AskGit(".", "--version", NULL, &szOutput) && (sscanf(szOutput.Text(), "git version %d.%d", piMajor, piMinor) == 2);
	szOutput.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szExecutable is run as git, with its folder if it isn't on the path.
//
//////////////////////////////////////////////////////////////////////////
void SetGitExecutable(const char* szExecutable)
{
	strncpy(gszGitExecutable, szExecutable, GIT_EXECUTABLE_LENGTH - 1);
	gszGitExecutable[GIT_EXECUTABLE_LENGTH - 1] = '\0';
}


bool CGitCommand::IsRunning(void) { return mcProcess.IsRunning(); }
int CGitCommand::GetExitCode(void) const { return mcProcess.GetExitCode(); }
CChars* CGitCommand::GetOutput(void) { return &mszOutput; }  //Byte for byte: its Length counts '\0's in it.
CChars* CGitCommand::GetErrors(void) { return &mszErrors; }
char* GetGitExecutable(void) { return gszGitExecutable; }

