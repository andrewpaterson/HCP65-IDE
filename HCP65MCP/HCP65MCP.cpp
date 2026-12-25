/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65MCP

Codaphela HCP65MCP is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65MCP is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65MCP.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif // _WIN32
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Socket.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "ClaudeLib/IndexClient.h"
#include "ClaudeLib/IndexTools.h"
#include "ClaudeLib/MCPServer.h"


#define HCP65_MCP_VERSION		"1"
#define HCP65_MCP_READ_SIZE		4096


//////////////////////////////////////////////////////////////////////////
//
// The next line of the standard input, without what ends it.  False once
// there are no more.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadLine(CChars* pszDest)
{
	char	acRead[HCP65_MCP_READ_SIZE];

	pszDest->Clear();
	while (fgets(acRead, sizeof(acRead), stdin) != NULL)
	{
		pszDest->Append(acRead);
		if (pszDest->EndsWith("\n"))
		{
			pszDest->RemoveLastCharacter();
			return true;
		}
	}
	return !pszDest->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// hcp65mcp: the server Claude Code starts to be given the open IDE's index
// as tools.  Each line of the standard input is a message, answered with a
// line of the standard output, until the input ends.  Nothing else is
// written there.  The logger isn't started, since a line of it could have
// the port in it.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	CFileUtil		cFileUtil;
	CIndexClient	cClient;
	CMCPServer		cServer;
	CChars			szFolder;
	CChars			szLine;
	CChars			szAnswer;

	if (argc > 1)
	{
		printf("hcp65mcp gives Claude Code the index of the HCP65 IDE that is open, as tools (the Model Context Protocol).\n"
			"Claude Code runs it, with no options, and talks to it on its standard input and output.  Register it with\n"
			"the IDE's Settings, Claude page.\n");
		return (StringCompare(argv[1], "-help") == 0) ? 0 : 2;
	}

#ifdef _WIN32
	//A message ends with a new line alone.
	_setmode(_fileno(stdin), _O_BINARY);
	_setmode(_fileno(stdout), _O_BINARY);
#endif // _WIN32

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	SocketsInit();

	szFolder.Init();
	cFileUtil.CurrentDirectory(&szFolder);
	cClient.Init(szFolder.Text());
	cServer.Init(INDEX_SERVER_NAME, HCP65_MCP_VERSION, GetIndexInstructions(), GetIndexTools(), IT_NumTools, &cClient);

	szLine.Init();
	szAnswer.Init();
	while (ReadLine(&szLine))
	{
		szAnswer.Clear();
		if (cServer.Answer(szLine.Text(), szLine.Length(), &szAnswer))
		{
			szAnswer.Append('\n');
			fwrite(szAnswer.Text(), 1, szAnswer.Length(), stdout);
			fflush(stdout);
		}
	}
	szAnswer.Kill();
	szLine.Kill();

	cServer.Kill();
	cClient.Kill();
	szFolder.Kill();

	SocketsKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	return 0;
}

