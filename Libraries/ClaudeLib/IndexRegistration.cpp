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
#include "ThreadLib/ProcessFork.h"
#include "IndexTools.h"
#include "JSONWriter.h"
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

