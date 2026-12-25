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
#ifndef __INDEX_TOOLS_H__
#define __INDEX_TOOLS_H__
#include "MCPServer.h"


//The name Claude Code has hcp65mcp registered by, so its tools are mcp__hcp65__find_usages and the others.
#define INDEX_SERVER_NAME	"hcp65"

//The rule that lets Claude Code call every tool of it without asking.
#define INDEX_SERVER_RULE	"mcp__" INDEX_SERVER_NAME


//The tools the running IDE's index answers (hcp65mcp lists them, IDE open or not; CIDEIndexServer answers them), in the
//order they are listed.
enum EIndexTool
{
	IT_FindSymbol,
	IT_FindDefinition,
	IT_FindUsages,
	IT_FindPages,
	IT_FindHierarchy,
	IT_FindCallers,

	IT_NumTools
};


//The arguments' names.
#define INDEX_ARGUMENT_PATTERN	"pattern"
#define INDEX_ARGUMENT_SYMBOL	"symbol"
#define INDEX_ARGUMENT_AT		"at"
#define INDEX_ARGUMENT_FOLDER	"folder"
#define INDEX_ARGUMENT_KIND		"kind"
#define INDEX_ARGUMENT_CALLEES	"callees"


const SMCPTool*	GetIndexTools(void);
bool			FindIndexTool(const char* szName, EIndexTool* peTool);
const char*		GetIndexInstructions(void);


#endif // __INDEX_TOOLS_H__

