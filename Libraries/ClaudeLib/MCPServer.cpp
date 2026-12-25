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
#include "BaseLib/CharHelper.h"
#include "BaseLib/StringHelper.h"
#include "MCPServer.h"


//The versions Claude Code connects with (tried with 2.1.358: any other, a newer one too, and it says the server failed).
static const char*	gaszMCPVersions[] = { "2024-11-05", "2025-03-26", "2025-06-18", MCP_NEWEST_VERSION };


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMCPArguments::Init(void)
{
	maszNames.Init();
	maszValues.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMCPArguments::Kill(void)
{
	maszValues.Kill();
	maszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMCPArguments::Add(const char* szName, const char* szValue)
{
	maszNames.Add(szName);
	maszValues.Add(szValue);
}


//////////////////////////////////////////////////////////////////////////
//
// "" for one that wasn't given: a tool takes an empty text as none.
//
//////////////////////////////////////////////////////////////////////////
const char* CMCPArguments::Get(const char* szName)
{
	size	uiIndex;

	uiIndex = maszNames.GetIndex(szName);
	return (uiIndex == MAX_SIZE) ? "" : maszValues.GetText(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMCPServer::Init(const char* szName, const char* szVersion, const char* szInstructions, const SMCPTool* pasTools, size uiTools, CMCPTools* pcTools)
{
	mszName = szName;
	mszVersion = szVersion;
	mszInstructions = szInstructions;
	mpasTools = pasTools;
	muiTools = uiTools;
	mpcTools = pcTools;
	mcMessage.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMCPServer::Kill(void)
{
	mcMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The answer to szLine, the uiLength bytes of one line without its end, is
// appended to pszAnswer, on one line and without an end.  False if it has
// none: a notification, or an empty line.
//
//////////////////////////////////////////////////////////////////////////
bool CMCPServer::Answer(const char* szLine, size uiLength, CChars* pszAnswer)
{
	CJSONWriter		cWriter;
	CChars			szText;
	const SMCPTool*	psTool;
	const char*		szMethod;
	const char*		szTool;
	size			uiRoot;
	size			uiId;
	size			uiParams;
	size			i;
	bool			bSucceeded;

	for (i = 0; (i < uiLength) && IsWhitespace(szLine[i]); i++)
	{
	}
	if (i == uiLength)
	{
		return false;
	}

	cWriter.Init(pszAnswer);
	if (!mcMessage.Parse(szLine, uiLength))
	{
		WriteError(&cWriter, JSON_NONE, MCP_PARSE_ERROR, "Not JSON");
		cWriter.Kill();
		return true;
	}

	uiRoot = mcMessage.GetRoot();
	uiId = mcMessage.GetMember(uiRoot, "id");
	if ((mcMessage.GetType(uiId) != JT_String) && (mcMessage.GetType(uiId) != JT_Number))
	{
		uiId = JSON_NONE;
	}
	szMethod = (mcMessage.GetType(mcMessage.GetMember(uiRoot, "method")) == JT_String) ? mcMessage.GetString(uiRoot, "method") : NULL;
	if (szMethod == NULL)
	{
		//An answer to a request (it has a result or an error) isn't one: the server makes none, so nothing waits for it.
		if ((mcMessage.GetMember(uiRoot, "result") != JSON_NONE) || (mcMessage.GetMember(uiRoot, "error") != JSON_NONE))
		{
			cWriter.Kill();
			return false;
		}
		WriteError(&cWriter, uiId, MCP_INVALID_REQUEST, "Not a request");
		cWriter.Kill();
		return true;
	}
	if (uiId == JSON_NONE)
	{
		cWriter.Kill();
		return false;
	}

	uiParams = mcMessage.GetMember(uiRoot, "params");
	if (StringCompare(szMethod, "initialize") == 0)
	{
		StartAnswer(&cWriter, uiId);
		AnswerInitialize(&cWriter, uiParams);
		cWriter.EndObject();
	}
	else if (StringCompare(szMethod, "ping") == 0)
	{
		StartAnswer(&cWriter, uiId);
		cWriter.StartObject("result");
		cWriter.EndObject();
		cWriter.EndObject();
	}
	else if (StringCompare(szMethod, "tools/list") == 0)
	{
		StartAnswer(&cWriter, uiId);
		AnswerToolsList(&cWriter);
		cWriter.EndObject();
	}
	else if (StringCompare(szMethod, "tools/call") == 0)
	{
		szTool = mcMessage.GetString(uiParams, "name");
		psTool = (szTool != NULL) ? FindTool(szTool) : NULL;
		if (psTool == NULL)
		{
			WriteError(&cWriter, uiId, MCP_INVALID_PARAMS, "Unknown tool");
		}
		else
		{
			szText.Init();
			bSucceeded = CallTool(psTool, mcMessage.GetMember(uiParams, "arguments"), &szText);
			StartAnswer(&cWriter, uiId);
			cWriter.StartObject("result");
			cWriter.StartArray("content");
			cWriter.StartObject();
			cWriter.WriteString("type", "text");
			cWriter.WriteString("text", szText.Text(), szText.Length());
			cWriter.EndObject();
			cWriter.EndArray();
			cWriter.WriteBool("isError", !bSucceeded);
			cWriter.EndObject();
			cWriter.EndObject();
			szText.Kill();
		}
	}
	else
	{
		WriteError(&cWriter, uiId, MCP_METHOD_NOT_FOUND, "Method not found");
	}
	cWriter.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An answer's object, not ended, with the request's id as it was written:
// Claude Code's are numbers and texts.  null for a request whose id
// couldn't be read (uiId JSON_NONE).
//
//////////////////////////////////////////////////////////////////////////
void CMCPServer::StartAnswer(CJSONWriter* pcWriter, size uiId)
{
	pcWriter->StartObject();
	pcWriter->WriteString("jsonrpc", "2.0");
	if (uiId == JSON_NONE)
	{
		pcWriter->WriteNull("id");
	}
	else if (mcMessage.GetType(uiId) == JT_Number)
	{
		pcWriter->WriteWritten("id", mcMessage.GetText(uiId));
	}
	else
	{
		pcWriter->WriteString("id", mcMessage.GetText(uiId));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMCPServer::WriteError(CJSONWriter* pcWriter, size uiId, int iCode, const char* szMessage)
{
	StartAnswer(pcWriter, uiId);
	pcWriter->StartObject("error");
	pcWriter->WriteInt("code", iCode);
	pcWriter->WriteString("message", szMessage);
	pcWriter->EndObject();
	pcWriter->EndObject();
}


//////////////////////////////////////////////////////////////////////////
//
// The version asked for if it is one of those known, else the newest.
//
//////////////////////////////////////////////////////////////////////////
void CMCPServer::AnswerInitialize(CJSONWriter* pcWriter, size uiParams)
{
	const char*		szVersion;

	szVersion = mcMessage.GetString(uiParams, "protocolVersion");
	if ((szVersion == NULL) || !IsVersionKnown(szVersion))
	{
		szVersion = MCP_NEWEST_VERSION;
	}
	pcWriter->StartObject("result");
	pcWriter->WriteString("protocolVersion", szVersion);
	pcWriter->StartObject("capabilities");
	pcWriter->StartObject("tools");
	pcWriter->EndObject();
	pcWriter->EndObject();
	pcWriter->StartObject("serverInfo");
	pcWriter->WriteString("name", mszName);
	pcWriter->WriteString("version", mszVersion);
	pcWriter->EndObject();
	pcWriter->WriteString("instructions", mszInstructions);
	pcWriter->EndObject();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMCPServer::AnswerToolsList(CJSONWriter* pcWriter)
{
	size	i;

	pcWriter->StartObject("result");
	pcWriter->StartArray("tools");
	for (i = 0; i < muiTools; i++)
	{
		WriteTool(pcWriter, &mpasTools[i]);
	}
	pcWriter->EndArray();
	pcWriter->EndObject();
}


//////////////////////////////////////////////////////////////////////////
//
// A tool's name and description, and its arguments as a JSON Schema.
//
//////////////////////////////////////////////////////////////////////////
void CMCPServer::WriteTool(CJSONWriter* pcWriter, const SMCPTool* psTool)
{
	size	i;

	pcWriter->StartObject();
	pcWriter->WriteString("name", psTool->szName);
	pcWriter->WriteString("description", psTool->szDescription);
	pcWriter->StartObject("inputSchema");
	pcWriter->WriteString("type", "object");
	pcWriter->StartObject("properties");
	for (i = 0; i < psTool->uiArguments; i++)
	{
		pcWriter->StartObject(psTool->pasArguments[i].szName);
		pcWriter->WriteString("type", (psTool->pasArguments[i].eType == MAT_Bool) ? "boolean" : "string");
		pcWriter->WriteString("description", psTool->pasArguments[i].szDescription);
		pcWriter->EndObject();
	}
	pcWriter->EndObject();
	pcWriter->StartArray("required");
	for (i = 0; i < psTool->uiArguments; i++)
	{
		if (psTool->pasArguments[i].bRequired)
		{
			pcWriter->WriteString(NULL, psTool->pasArguments[i].szName);
		}
	}
	pcWriter->EndArray();
	pcWriter->WriteBool("additionalProperties", false);
	pcWriter->EndObject();
	pcWriter->StartObject("annotations");
	pcWriter->WriteBool("readOnlyHint", psTool->bReadOnly);
	pcWriter->EndObject();
	pcWriter->EndObject();
}


//////////////////////////////////////////////////////////////////////////
//
// The tool called, or why its arguments (uiArguments, an object) won't do.
//
//////////////////////////////////////////////////////////////////////////
bool CMCPServer::CallTool(const SMCPTool* psTool, size uiArguments, CChars* pszText)
{
	CMCPArguments	cArguments;
	bool			bResult;

	cArguments.Init();
	bResult = ReadArguments(psTool, uiArguments, &cArguments, pszText);
	if (bResult)
	{
		bResult = mpcTools->CallTool(psTool, &cArguments, pszText);
	}
	cArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// False with pszProblem saying why if one isn't an argument of the tool's,
// isn't of its type, or a required one isn't given.  A null is one that
// isn't given.  A text's value may be a number, as a model may write one.
//
//////////////////////////////////////////////////////////////////////////
bool CMCPServer::ReadArguments(const SMCPTool* psTool, size uiArguments, CMCPArguments* pcDest, CChars* pszProblem)
{
	const SMCPToolArgument*	psArgument;
	EJSONType				eType;
	size					uiArgument;
	size					i;

	for (uiArgument = mcMessage.GetFirst(uiArguments); uiArgument != JSON_NONE; uiArgument = mcMessage.GetNext(uiArgument))
	{
		eType = mcMessage.GetType(uiArgument);
		psArgument = NULL;
		for (i = 0; (i < psTool->uiArguments) && (mcMessage.GetName(uiArgument) != NULL); i++)
		{
			if (StringCompare(psTool->pasArguments[i].szName, mcMessage.GetName(uiArgument)) == 0)
			{
				psArgument = &psTool->pasArguments[i];
			}
		}
		if (psArgument == NULL)
		{
			pszProblem->Append(psTool->szName)->Append(" has no argument ")->Append((mcMessage.GetName(uiArgument) != NULL) ? mcMessage.GetName(uiArgument) : "without a name")->Append(": it takes");
			for (i = 0; i < psTool->uiArguments; i++)
			{
				pszProblem->Append((i == 0) ? " " : ", ")->Append(psTool->pasArguments[i].szName);
			}
			pszProblem->Append('.');
			return false;
		}
		if (eType == JT_Null)
		{
			continue;
		}
		if ((psArgument->eType == MAT_Bool) ? ((eType != JT_True) && (eType != JT_False)) : ((eType != JT_String) && (eType != JT_Number)))
		{
			pszProblem->Append(psTool->szName)->Append("'s ")->Append(psArgument->szName)->Append((psArgument->eType == MAT_Bool) ? " is true or false." : " is a text.");
			return false;
		}
		pcDest->Add(psArgument->szName, (psArgument->eType == MAT_Bool) ? ((eType == JT_True) ? "true" : "false") : mcMessage.GetText(uiArgument));
	}

	for (i = 0; i < psTool->uiArguments; i++)
	{
		if (psTool->pasArguments[i].bRequired && (pcDest->Get(psTool->pasArguments[i].szName)[0] == '\0'))
		{
			pszProblem->Append(psTool->szName)->Append(" needs ")->Append(psTool->pasArguments[i].szName)->Append('.');
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
const SMCPTool* CMCPServer::FindTool(const char* szName)
{
	size	i;

	for (i = 0; i < muiTools; i++)
	{
		if (StringCompare(mpasTools[i].szName, szName) == 0)
		{
			return &mpasTools[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CMCPServer::IsVersionKnown(const char* szVersion)
{
	size	i;

	for (i = 0; i < sizeof(gaszMCPVersions) / sizeof(gaszMCPVersions[0]); i++)
	{
		if (StringCompare(gaszMCPVersions[i], szVersion) == 0)
		{
			return true;
		}
	}
	return false;
}


bool CMCPArguments::GetBool(const char* szName) { return StringCompare(Get(szName), "true") == 0; }
size CMCPArguments::NumElements(void) const { return maszNames.NumElements(); }
const char* CMCPArguments::GetName(size uiIndex) { return maszNames.GetText(uiIndex); }
const char* CMCPArguments::GetValue(size uiIndex) { return maszValues.GetText(uiIndex); }

