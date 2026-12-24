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
#include <string.h>
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "GitTask.h"


//////////////////////////////////////////////////////////////////////////
//
// szTitle names what the task does, as a user would.
//
//////////////////////////////////////////////////////////////////////////
void CGitTask::Init(CGitRepository* pcRepository, const char* szTitle)
{
	mpcRepository = pcRepository;
	mszTitle.Init(szTitle);
	mcCommand.Init();
	mszConsole.Init();
	mszErrors.Init();
	maszFiles.Init();
	miStep = 0;
	mbRunning = false;
	mbFailed = false;
	mbCancelled = false;
	mbAllowed = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A command still running is stopped.  The files made for the commands
// go.
//
//////////////////////////////////////////////////////////////////////////
void CGitTask::Kill(void)
{
	CFileUtil	cFileUtil;
	size		i;

	mcCommand.Kill();
	if (mbRunning)
	{
		mpcRepository->SetTask(NULL);
	}
	for (i = 0; i < maszFiles.NumElements(); i++)
	{
		cFileUtil.Delete(maszFiles.GetText(i));
	}
	maszFiles.Kill();
	mszErrors.Kill();
	mszConsole.Kill();
	mszTitle.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts the first command.  True if the task is running; false if it has
// finished already (Succeeded says how), with nothing to run or git not
// started.
//
//////////////////////////////////////////////////////////////////////////
bool CGitTask::Start(void)
{
	mbRunning = true;
	return StartNext();
}


//////////////////////////////////////////////////////////////////////////
//
// True while the task is running: when a command ends the next is
// started.
//
//////////////////////////////////////////////////////////////////////////
bool CGitTask::Poll(void)
{
	if (!mbRunning)
	{
		return false;
	}
	if (mcCommand.Poll())
	{
		return true;
	}
	Finished();
	return StartNext();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts the task and waits for it.  True if it succeeded.
//
//////////////////////////////////////////////////////////////////////////
bool CGitTask::Run(void)
{
	Start();
	while (Poll())
	{
		ThreadSleep(2);
	}
	return Succeeded();
}


//////////////////////////////////////////////////////////////////////////
//
// Stops the command running, if stopping it loses nothing (CanCancel); the
// task fails once it has.
//
//////////////////////////////////////////////////////////////////////////
void CGitTask::Cancel(void)
{
	if (mbRunning && CanCancel())
	{
		mbCancelled = true;
		mcCommand.Terminate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is running can be stopped now with nothing left half done:
// what only talks to a remote.  Nothing else is, as a checkout stopped
// half way leaves some of its files changed.
//
//////////////////////////////////////////////////////////////////////////
bool CGitTask::CanCancel(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGitTask::StartNext(void)
{
	CArrayChars	aszArguments;
	bool		bStarted;

	aszArguments.Init();
	mbAllowed = false;
	bStarted = Next(&aszArguments);
	if (bStarted)
	{
		miStep++;
		AppendCommand(&aszArguments);
		bStarted = mcCommand.Start(mpcRepository->GetRoot(), &aszArguments);
		if (!bStarted)
		{
			Fail("git couldn't be started.");
		}
	}
	aszArguments.Kill();
	mbRunning = bStarted;
	mpcRepository->SetTask(bStarted ? this : NULL);
	return bStarted;
}


//////////////////////////////////////////////////////////////////////////
//
// The command running has ended: what it said goes in the console, and if
// it failed, and nothing said it might, the task has.
//
//////////////////////////////////////////////////////////////////////////
void CGitTask::Finished(void)
{
	AppendGitConsoleText(&mszConsole, mcCommand.GetOutput()->Text());
	AppendGitConsoleText(&mszConsole, mcCommand.GetErrors()->Text());
	if (mbCancelled)
	{
		Fail("Cancelled.");
	}
	else if (!mcCommand.Succeeded() && !mbAllowed)
	{
		FailAsSaid();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The task has failed, for the reason git gave when its last command did.
// Some of what git says of that is output ("nothing to commit").
//
//////////////////////////////////////////////////////////////////////////
void CGitTask::FailAsSaid(void)
{
	CChars	szErrors;

	szErrors.Init();
	AppendGitConsoleText(&szErrors, mcCommand.GetErrors()->Text());
	AppendGitConsoleText(&szErrors, mcCommand.GetOutput()->Text());
	szErrors.StripWhitespace(true);
	Fail(szErrors.Empty() ? "git failed." : szErrors.Text());
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The task has failed, because of szError: the first reason is kept, as
// what fails while undoing follows from it.
//
//////////////////////////////////////////////////////////////////////////
void CGitTask::Fail(const char* szError)
{
	if (!mbFailed)
	{
		mbFailed = true;
		mszErrors.Set(szError);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "git commit --only ...", as it would be typed: an argument with a space
// in quotes.  The options every command is given are left out.
//
//////////////////////////////////////////////////////////////////////////
void CGitTask::AppendCommand(CArrayChars* paszArguments)
{
	size	i;
	bool	bQuoted;

	mszConsole.Append("> git");
	for (i = 0; i < paszArguments->NumElements(); i++)
	{
		bQuoted = (strchr(paszArguments->GetText(i), ' ') != NULL) || (paszArguments->GetText(i)[0] == '\0');
		mszConsole.Append(bQuoted ? " \"" : " ")->Append(paszArguments->GetText(i));
		if (bQuoted)
		{
			mszConsole.Append('"');
		}
	}
	mszConsole.Append('\n');
}


//////////////////////////////////////////////////////////////////////////
//
// A file for a command to read, uiLength bytes of szText, in the folder
// git keeps what it knows of the repository in, where nothing lists it.
// Returns its full path, kept until the task is killed, which deletes it.
//
//////////////////////////////////////////////////////////////////////////
const char* CGitTask::WriteFile(const char* szName, const char* szText, size uiLength)
{
	CFileBasic	cFile;
	CDiskFile*	pcDiskFile;
	CChars		szFileName;
	bool		bResult;

	szFileName.Init();
	FindGitFolder(mpcRepository->GetRoot(), &szFileName);
	szFileName.Append("/HCP65IDE_")->Append(szName);
	pcDiskFile = DiskFile(szFileName.Text());
	cFile.Init(pcDiskFile);
	bResult = cFile.Open(EFM_Write_Replace);
	if (bResult)
	{
		bResult = cFile.WriteData(szText, uiLength);
		cFile.Close();
	}
	cFile.Kill();
	maszFiles.Add(szFileName.Text());
	if (!bResult)
	{
		szFileName.Append(" couldn't be written.");
		Fail(szFileName.Text());
	}
	szFileName.Kill();
	return maszFiles.GetText(maszFiles.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The options that give a command paszPaths to work on, in a file: there
// can be more than a command line holds.  Each is that path and no
// pattern (a '*' in it is a '*'): said of each, as git's option that says
// it of them all would be passed on to the user's hooks.
//
//////////////////////////////////////////////////////////////////////////
void CGitTask::AddPathsFile(CArrayChars* paszArguments, const char* szName, CArrayChars* paszPaths)
{
	CChars	szPaths;
	CChars	szOption;
	size	i;

	szPaths.Init();
	for (i = 0; i < paszPaths->NumElements(); i++)
	{
		szPaths.Append(":(literal)");
		szPaths.Append(paszPaths->GetText(i), strlen(paszPaths->GetText(i)) + 1);
	}
	szOption.Init("--pathspec-from-file=");
	szOption.Append(WriteFile(szName, szPaths.Text(), szPaths.Length()));
	paszArguments->Add(szOption.Text());
	paszArguments->Add("--pathspec-file-nul");
	szOption.Kill();
	szPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a command wrote, as a console shows it: of a line written over
// with carriage returns (progress), what was written last.  It ends with
// a line end if there is anything.
//
//////////////////////////////////////////////////////////////////////////
void AppendGitConsoleText(CChars* pszDest, const char* szText)
{
	const char*	szEnd;
	size		uiStart;
	size		uiLength;

	while (*szText != '\0')
	{
		szEnd = strchr(szText, '\n');
		uiLength = szEnd ? (size)(szEnd - szText) : strlen(szText);
		while ((uiLength > 0) && (szText[uiLength - 1] == '\r'))
		{
			uiLength--;
		}
		uiStart = uiLength;
		while ((uiStart > 0) && (szText[uiStart - 1] != '\r'))
		{
			uiStart--;
		}
		pszDest->Append(&szText[uiStart], uiLength - uiStart);
		pszDest->Append('\n');
		szText = szEnd ? szEnd + 1 : szText + strlen(szText);
	}
}


void CGitTask::Allow(void) { mbAllowed = true; }
bool CGitTask::LastSucceeded(void) { return mcCommand.Succeeded(); }
const char* CGitTask::GetLastOutput(void) { return mcCommand.GetOutput()->Text(); }
const char* CGitTask::GetLastErrors(void) { return mcCommand.GetErrors()->Text(); }
void CGitTask::GetProgress(CChars* pszDest) { mcCommand.GetProgress(pszDest); }
CGitRepository* CGitTask::GetRepository(void) { return mpcRepository; }
bool CGitTask::IsRunning(void) const { return mbRunning; }
bool CGitTask::Succeeded(void) const { return !mbRunning && !mbFailed; }
bool CGitTask::WasCancelled(void) const { return mbCancelled; }
const char* CGitTask::GetTitle(void) const { return mszTitle.Text(); }
const char* CGitTask::GetConsole(void) const { return mszConsole.Text(); }
const char* CGitTask::GetErrors(void) const { return mszErrors.Text(); }

