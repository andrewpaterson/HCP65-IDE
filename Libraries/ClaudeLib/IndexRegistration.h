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
#ifndef __INDEX_REGISTRATION_H__
#define __INDEX_REGISTRATION_H__
#include "BaseLib/Chars.h"


//hcp65mcp's file, built beside the IDE's.
#ifdef _WIN32
#define INDEX_PROGRAM_NAME	"hcp65mcp.exe"
#else
#define INDEX_PROGRAM_NAME	"hcp65mcp"
#endif // _WIN32


//How Claude Code is told of hcp65mcp: the server's entry as its configuration has one, and a whole configuration with
//only it, for --mcp-config.  The entry has "alwaysLoad", so the model has the tools from the start and doesn't have to
//search for them.
bool	FindIndexProgram(CChars* pszDest);		//The one beside this program's executable; false if there is none.
void	GetIndexServerEntry(const char* szProgram, CChars* pszDest);
void	GetIndexServerConfiguration(const char* szProgram, CChars* pszDest);


#endif // __INDEX_REGISTRATION_H__

