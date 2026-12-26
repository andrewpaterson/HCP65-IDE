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
#include "BaseLib/FileUtil.h"
#include "BaseLib/JSONWriter.h"
#include "ThreadLib/ProcessFork.h"
#include "ClaudeCommand.h"
#include "IndexTools.h"
#include "IndexRegistration.h"


//////////////////////////////////////////////////////////////////////////
//
// The full name of the hcp65mcp in the folder this program was started from,
// which was built with it.  False if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool FindIndexProgram(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Clear();
	if (GetThisExecutable(pszDest))
	{
		cFileUtil.RemoveLastFromPath(pszDest);
		cFileUtil.AppendToPath(pszDest, INDEX_PROGRAM_NAME);
		if (cFileUtil.Exists(pszDest->Text()))
		{
			return true;
		}
	}
	pszDest->Clear();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The entry a server has in Claude Code's configuration, appended.
//
//////////////////////////////////////////////////////////////////////////
static void WriteIndexServerEntry(CJSONWriter* pcWriter, const char* szName, const char* szProgram)
{
	pcWriter->StartObject(szName);
	pcWriter->WriteString("type", "stdio");
	pcWriter->WriteString("command", szProgram);
	pcWriter->StartArray("args");
	pcWriter->EndArray();
	pcWriter->WriteBool("alwaysLoad", true);
	pcWriter->EndObject();
}


//////////////////////////////////////////////////////////////////////////
//
// The server's entry alone, as claude mcp add-json takes it.
//
//////////////////////////////////////////////////////////////////////////
void GetIndexServerEntry(const char* szProgram, CChars* pszDest)
{
	CJSONWriter	cWriter;

	cWriter.Init(pszDest);
	WriteIndexServerEntry(&cWriter, NULL, szProgram);
	cWriter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A configuration with the one server, as --mcp-config takes it.
//
//////////////////////////////////////////////////////////////////////////
void GetIndexServerConfiguration(const char* szProgram, CChars* pszDest)
{
	CJSONWriter	cWriter;

	cWriter.Init(pszDest);
	cWriter.StartObject();
	cWriter.StartObject("mcpServers");
	WriteIndexServerEntry(&cWriter, INDEX_SERVER_NAME, szProgram);
	cWriter.EndObject();
	cWriter.EndObject();
	cWriter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexRegistration::Init(void)
{
	mcProcess.Init();
	mszProgram.Init();
	mszOutput.Init();
	mbAdding = false;
	mbSucceeded = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A command still running is stopped.
//
//////////////////////////////////////////////////////////////////////////
void CIndexRegistration::Kill(void)
{
	mszOutput.Kill();
	mszProgram.Kill();
	mcProcess.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts registering szProgram, hcp65mcp's full name.  False if Claude Code
// couldn't be started or the last registration hasn't ended.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexRegistration::Start(const char* szProgram)
{
	if (IsRunning())
	{
		return false;
	}
	mszProgram.Set(szProgram);
	mbSucceeded = false;
	return StartCommand(false);
}


//////////////////////////////////////////////////////////////////////////
//
// claude's arguments for removing the last entry or adding the new one.
//
//////////////////////////////////////////////////////////////////////////
void CIndexRegistration::GetArguments(bool bAdding, CArrayChars* paszArguments)
{
	paszArguments->Add("mcp");
	if (bAdding)
	{
		paszArguments->Add("add-json");
		paszArguments->Add("--scope");
		paszArguments->Add("user");
		paszArguments->Add(INDEX_SERVER_NAME);
		GetIndexServerEntry(mszProgram.Text(), paszArguments->Add());
	}
	else
	{
		paszArguments->Add("remove");
		paszArguments->Add("--scope");
		paszArguments->Add("user");
		paszArguments->Add(INDEX_SERVER_NAME);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexRegistration::StartCommand(bool bAdding)
{
	CArrayChars	aszArguments;
	bool		bStarted;

	mbAdding = bAdding;
	mszOutput.Clear();
	aszArguments.Init();
	GetArguments(bAdding, &aszArguments);
	bStarted = mcProcess.StartCapture(GetClaudeExecutable(), &aszArguments);
	aszArguments.Kill();
	return bStarted;
}


//////////////////////////////////////////////////////////////////////////
//
// True while it is going on.  Removing fails when there was nothing to
// remove, which is as good; adding says whether it succeeded.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexRegistration::Poll(void)
{
	if (!IsRunning())
	{
		return false;
	}
	if (mcProcess.PollCapture(&mszOutput, &mszOutput))
	{
		return true;
	}
	if (!mbAdding)
	{
		return StartCommand(true);
	}
	mbSucceeded = (mcProcess.GetExitCode() == 0);
	return false;
}


bool CIndexRegistration::IsRunning(void) const { return mcProcess.IsRunning(); }
bool CIndexRegistration::Succeeded(void) const { return mbSucceeded; }
const char* CIndexRegistration::GetOutput(void) const { return mszOutput.Text(); }  //What Claude Code said, for when it failed.

