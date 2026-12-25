/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ClaudeLib

Codaphela ClaudeLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ClaudeLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ClaudeLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
#include "BaseLib/WindowsHeaders.h"
#endif
#include "ClaudeCommand.h"


#define CLAUDE_EXECUTABLE_LENGTH	1024


//The program run as Claude Code: "claude" finds it on the path.
char gszClaudeExecutable[CLAUDE_EXECUTABLE_LENGTH] = "claude";


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::Init(void)
{
	mcProcess.Init();
	mcStream.Init();
	mszOutput.Init();
	mszErrors.Init();
	mszPermissionMode.Init("acceptEdits");
	mszAllowedTools.Init();
	mszServers.Init();
	mszModel.Init();
	maszDirectories.Init();
	mbStarted = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A request still running is stopped.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::Kill(void)
{
	maszDirectories.Kill();
	mszModel.Kill();
	mszServers.Kill();
	mszAllowedTools.Kill();
	mszPermissionMode.Kill();
	mszErrors.Kill();
	mszOutput.Kill();
	mcStream.Kill();
	mcProcess.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Claude Code's --permission-mode: acceptEdits, default, plan or
// bypassPermissions.  plan only reads and plans, changing nothing.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::SetPermissionMode(const char* szMode)
{
	mszPermissionMode.Clear();
	mszPermissionMode.Append(szMode);
}


//////////////////////////////////////////////////////////////////////////
//
// Tools allowed without asking as well as the mode's, comma separated in
// Claude Code's form, such as "Bash(git diff:*),Bash(msbuild:*)".
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::SetAllowedTools(const char* szTools)
{
	mszAllowedTools.Clear();
	mszAllowedTools.Append(szTools);
}


//////////////////////////////////////////////////////////////////////////
//
// MCP servers Claude Code is to run as well as those it is set up with: its
// configuration's JSON, "" for none.  One of a name it has already is run in
// that one's place.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::SetServers(const char* szConfiguration)
{
	mszServers.Set(szConfiguration);
}


//////////////////////////////////////////////////////////////////////////
//
// A model's name or alias (opus, sonnet), "" for the user's own.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::SetModel(const char* szModel)
{
	mszModel.Clear();
	mszModel.Append(szModel);
}


//////////////////////////////////////////////////////////////////////////
//
// A folder Claude may read, search and change files in as well as the one
// it is run in (Claude Code's --add-dir), for the requests after.  One
// already added isn't added again.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::AddDirectory(const char* szDirectory)
{
	maszDirectories.AddIfUnique(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// Only the folder Claude is run in.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::ClearDirectories(void)
{
	maszDirectories.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments after the program: the request first, so an option
// taking a list (--allowedTools, --add-dir) can't take it as one of its
// own.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::GetArguments(const char* szRequest, CArrayChars* paszArguments)
{
	CChars*	pszRequest;
	size	i;

	paszArguments->Add("-p");

	//A request starting with '-' would be read as an option.
	pszRequest = paszArguments->Add();
	if (szRequest[0] == '-')
	{
		pszRequest->Append(' ');
	}
	pszRequest->Append(szRequest);

	paszArguments->Add("--output-format");
	paszArguments->Add("stream-json");
	paszArguments->Add("--verbose");
	paszArguments->Add("--permission-mode");
	paszArguments->Add(mszPermissionMode.Text());
	if (!mszModel.Empty())
	{
		paszArguments->Add("--model");
		paszArguments->Add(mszModel.Text());
	}
	if (mcStream.GetSessionId()[0] != '\0')
	{
		paszArguments->Add("--resume");
		paszArguments->Add(mcStream.GetSessionId());
	}
	if (!mszServers.Empty())
	{
		paszArguments->Add("--mcp-config");
		paszArguments->Add(mszServers.Text());
	}
	if (!mszAllowedTools.Empty())
	{
		paszArguments->Add("--allowedTools");
		paszArguments->Add(mszAllowedTools.Text());
	}
	if (maszDirectories.NumElements() > 0)
	{
		paszArguments->Add("--add-dir");
		for (i = 0; i < maszDirectories.NumElements(); i++)
		{
			paszArguments->Add(maszDirectories.GetText(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A variable of the environment Claude Code is started with, NULL for
// without it.  Set in this program's own environment, which the programs it
// starts inherit (CProcess passes it on, on both platforms).
//
//////////////////////////////////////////////////////////////////////////
void SetClaudeVariable(const char* szName, const char* szValue)
{
#ifdef _WIN32
	SetEnvironmentVariableA(szName, szValue);
#else
	if (szValue)
	{
		setenv(szName, szValue, 1);
	}
	else
	{
		unsetenv(szName);
	}
#endif
}


//////////////////////////////////////////////////////////////////////////
//
// Starts Claude Code in szDirectory with szRequest, carrying the
// conversation on if there is one.  The last request's events, changed
// files and errors are cleared.  False if it couldn't be started or the
// last request is still running.
//
//////////////////////////////////////////////////////////////////////////
bool CClaudeCommand::Start(const char* szDirectory, const char* szRequest)
{
	CArrayChars	aszArguments;
	bool		bResult;

	if (mcProcess.IsRunning())
	{
		return false;
	}

	aszArguments.Init();
	GetArguments(szRequest, &aszArguments);

	mszOutput.Clear();
	mszErrors.Clear();
	mcStream.Restart();

	//Claude Code reads the CLAUDE.md files of the folders it is given with --add-dir only with this: each repository's
	//says where its documentation and plans are and how it is built.
	SetClaudeVariable("CLAUDE_CODE_ADDITIONAL_DIRECTORIES_CLAUDE_MD", "1");
	bResult = mcProcess.StartCapture(gszClaudeExecutable, &aszArguments, szDirectory);
	aszArguments.Kill();
	mbStarted = bResult;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds what Claude has done since the last Poll to paEvents.  True while
// it is running.
//
//////////////////////////////////////////////////////////////////////////
bool CClaudeCommand::Poll(CArrayClaudeEvents* paEvents)
{
	bool	bRunning;

	if (!mbStarted)
	{
		return false;
	}

	bRunning = mcProcess.PollCapture(&mszOutput, &mszErrors);
	if (!mszOutput.Empty())
	{
		mcStream.Append(mszOutput.Text(), mszOutput.Length(), paEvents);
		mszOutput.Clear();
	}
	if (!bRunning)
	{
		mcStream.End(paEvents);
	}
	return bRunning;
}


//////////////////////////////////////////////////////////////////////////
//
// Stops Claude; Poll finds it has failed.  What it changed before it was
// stopped stays changed.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::Terminate(void)
{
	mcProcess.Terminate();
}


//////////////////////////////////////////////////////////////////////////
//
// The next request starts a new conversation.
//
//////////////////////////////////////////////////////////////////////////
void CClaudeCommand::Forget(void)
{
	mcStream.SetSessionId("");
}


//////////////////////////////////////////////////////////////////////////
//
// True once Claude has finished the request without an error.
//
//////////////////////////////////////////////////////////////////////////
bool CClaudeCommand::Succeeded(void)
{
	return mbStarted && !mcProcess.IsRunning() && (mcProcess.GetExitCode() == 0) && mcStream.Succeeded();
}


//////////////////////////////////////////////////////////////////////////
//
// szExecutable is run as Claude Code, with its folder if it isn't on the
// path.
//
//////////////////////////////////////////////////////////////////////////
void SetClaudeExecutable(const char* szExecutable)
{
	strncpy(gszClaudeExecutable, szExecutable, CLAUDE_EXECUTABLE_LENGTH - 1);
	gszClaudeExecutable[CLAUDE_EXECUTABLE_LENGTH - 1] = '\0';
}


bool CClaudeCommand::IsRunning(void) { return mcProcess.IsRunning(); }
bool CClaudeCommand::IsFinished(void) const { return mcStream.IsFinished(); }  //Claude said it had finished the last request, well or not.
int CClaudeCommand::GetExitCode(void) const { return mcProcess.GetExitCode(); }
const char* CClaudeCommand::GetSessionId(void) const { return mcStream.GetSessionId(); }  //"" for a new conversation.
void CClaudeCommand::SetSessionId(const char* szSessionId) { mcStream.SetSessionId(szSessionId); }  //To carry on a conversation from before.
CArrayChars* CClaudeCommand::GetChangedFiles(void) { return mcStream.GetChangedFiles(); }  //By the last request.
CChars* CClaudeCommand::GetErrors(void) { return &mszErrors; }
CArrayChars* CClaudeCommand::GetDirectories(void) { return &maszDirectories; }
char* GetClaudeExecutable(void) { return gszClaudeExecutable; }

