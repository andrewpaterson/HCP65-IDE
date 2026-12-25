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
#include "BaseLib/StringHelper.h"
#include "IndexTools.h"


//How a symbol is named, said once for every tool that takes one.
#define INDEX_SYMBOL_DESCRIPTION	"The symbol by its qualified name: \"CChars::Append\", \"CShape::Init(int)\" for one overload, \"MAX_ITEMS\" for a macro. Leave it out if \"at\" names it."
#define INDEX_AT_DESCRIPTION		"A file and line the symbol's name is written on, \"BaseLib/Chars.cpp:120\" (the end of the path is enough): for a local variable, or to choose between symbols of one name."


//In EIndexTool's order.  Each description is in the model's context in every session, so they are short.
static const SMCPToolArgument	gasFindSymbolArguments[] =
{
	{ INDEX_ARGUMENT_PATTERN,	MAT_Text,	true,	"Part of a name, matched as an IDE's Go to Symbol matches: \"repranges\", \"CTA::Repl\", \"TextArea\"." },
};


static const SMCPToolArgument	gasFindDefinitionArguments[] =
{
	{ INDEX_ARGUMENT_SYMBOL,	MAT_Text,	false,	INDEX_SYMBOL_DESCRIPTION },
	{ INDEX_ARGUMENT_AT,		MAT_Text,	false,	INDEX_AT_DESCRIPTION },
};


static const SMCPToolArgument	gasFindUsagesArguments[] =
{
	{ INDEX_ARGUMENT_SYMBOL,	MAT_Text,	false,	INDEX_SYMBOL_DESCRIPTION },
	{ INDEX_ARGUMENT_AT,		MAT_Text,	false,	INDEX_AT_DESCRIPTION },
	{ INDEX_ARGUMENT_FOLDER,	MAT_Text,	false,	"Only the uses in files under this folder: a full path, or the end of one (\"Libraries/WindowLib\")." },
	{ INDEX_ARGUMENT_KIND,		MAT_Text,	false,	"Only uses of these kinds, commas between them: call, read, write, type, template argument, base class, field type, local type, global type, parameter type, function type, alias, documentation, macro use, macro test, macro undef." },
};


static const SMCPToolArgument	gasFindPagesArguments[] =
{
	{ INDEX_ARGUMENT_SYMBOL,	MAT_Text,	false,	INDEX_SYMBOL_DESCRIPTION },
	{ INDEX_ARGUMENT_AT,		MAT_Text,	false,	INDEX_AT_DESCRIPTION },
};


static const SMCPToolArgument	gasFindHierarchyArguments[] =
{
	{ INDEX_ARGUMENT_SYMBOL,	MAT_Text,	false,	INDEX_SYMBOL_DESCRIPTION },
	{ INDEX_ARGUMENT_AT,		MAT_Text,	false,	INDEX_AT_DESCRIPTION },
};


static const SMCPToolArgument	gasFindCallersArguments[] =
{
	{ INDEX_ARGUMENT_SYMBOL,	MAT_Text,	false,	INDEX_SYMBOL_DESCRIPTION },
	{ INDEX_ARGUMENT_AT,		MAT_Text,	false,	INDEX_AT_DESCRIPTION },
	{ INDEX_ARGUMENT_CALLEES,	MAT_Bool,	false,	"True for the functions it calls instead of those that call it." },
};


#define INDEX_TOOL_ARGUMENTS(a)	a, sizeof(a) / sizeof((a)[0])


static const SMCPTool	gasIndexTools[IT_NumTools] =
{
	{
		"find_symbol",
		"Finds C++ symbols (classes, functions, fields, enums, macros) by part of their name, each with its kind and where it is defined. Use it when the exact name isn't known.",
		INDEX_TOOL_ARGUMENTS(gasFindSymbolArguments), true
	},
	{
		"find_definition",
		"Where a C++ symbol is defined and declared, with the line of code at each place, and what a virtual function overrides. A function named without its parameters is every overload of it.",
		INDEX_TOOL_ARGUMENTS(gasFindDefinitionArguments), true
	},
	{
		"find_usages",
		"Every use of a C++ symbol: its file and line, the function it is in, whether it is called, read or written, and the line of code. It knows overloads, members of the same name in other classes and virtual overrides, which a text search doesn't.",
		INDEX_TOOL_ARGUMENTS(gasFindUsagesArguments), true
	},
	{
		"find_pages",
		"The documentation pages that name a C++ symbol, with the line of each, its class's description and the design page its header names.",
		INDEX_TOOL_ARGUMENTS(gasFindPagesArguments), true
	},
	{
		"find_hierarchy",
		"A class's bases and every class derived from it, or for a virtual member function what it overrides and what overrides it.",
		INDEX_TOOL_ARGUMENTS(gasFindHierarchyArguments), true
	},
	{
		"find_callers",
		"The functions that call a function, with each call's place, or with callees the functions it calls.",
		INDEX_TOOL_ARGUMENTS(gasFindCallersArguments), true
	},
};


static const char	gszIndexInstructions[] =
	"These tools ask the index of the C++ IDE that is open on this code. It is made by a compiler's front end, so it knows which "
	"function a call calls and what overrides what, and it has the editor's unsaved edits.\n"
	"Ask it before searching the text for where a C++ symbol is defined, what uses, calls or overrides it, or which documentation "
	"pages cover it. Search the text for what isn't a name: comments, strings, build files, assembly, code an #if leaves out.\n"
	"An answer's first line says which workspace answered: it covers the projects of the solutions open in the IDE, so search the "
	"text for uses in code that is in none of them. Lines after it that say something isn't in the index yet mean it may be "
	"incomplete. If no IDE is running a call says so: search the text instead, or run hcp65index.";


//////////////////////////////////////////////////////////////////////////
//
// IT_NumTools of them, in EIndexTool's order.
//
//////////////////////////////////////////////////////////////////////////
const SMCPTool* GetIndexTools(void)
{
	return gasIndexTools;
}


//////////////////////////////////////////////////////////////////////////
//
// The tool named szName.  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool FindIndexTool(const char* szName, EIndexTool* peTool)
{
	size	uiTool;

	uiTool = FindStringInTable(szName, &gasIndexTools[0].szName, sizeof(gasIndexTools[0]), IT_NumTools);
	if (uiTool == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	*peTool = (EIndexTool)uiTool;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the model is told of the server.
//
//////////////////////////////////////////////////////////////////////////
const char* GetIndexInstructions(void)
{
	return gszIndexInstructions;
}

