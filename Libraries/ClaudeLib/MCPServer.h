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
#ifndef __MCP_SERVER_H__
#define __MCP_SERVER_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "BaseLib/JSONDocument.h"
#include "BaseLib/JSONWriter.h"


//The newest version of the Model Context Protocol the server speaks, answered when it is asked for one it doesn't know.
#define MCP_NEWEST_VERSION	"2025-11-25"

//JSON-RPC 2.0's errors.
#define MCP_PARSE_ERROR			-32700
#define MCP_INVALID_REQUEST		-32600
#define MCP_METHOD_NOT_FOUND	-32601
#define MCP_INVALID_PARAMS		-32602


//What a tool takes.
enum EMCPArgumentType
{
	MAT_Text,
	MAT_Bool,
};


struct SMCPToolArgument
{
	const char*			szName;
	EMCPArgumentType	eType;
	bool				bRequired;
	const char*			szDescription;
};


//A tool as the model is told of it.
struct SMCPTool
{
	const char*				szName;
	const char*				szDescription;
	const SMCPToolArgument*	pasArguments;
	size					uiArguments;
	bool					bReadOnly;		//It changes nothing.
};


//What a call gave a tool: names and values, a text as it is, a number as it was written, true or false.
class CMCPArguments
{
protected:
	CArrayChars		maszNames;
	CArrayChars		maszValues;

public:
	void		Init(void);
	void		Kill(void);

	void		Add(const char* szName, const char* szValue);
	const char*	Get(const char* szName);
	bool		GetBool(const char* szName);
	size		NumElements(void) const;
	const char*	GetName(size uiIndex);
	const char*	GetValue(size uiIndex);
};


//Who does what a server's tools say they do.
class CMCPTools
{
public:
	//A call of psTool, its arguments checked against its definition.  pszAnswer is given the text for the model; false
	//says it is why the call failed.
	virtual bool	CallTool(const SMCPTool* psTool, CMCPArguments* pcArguments, CChars* pszAnswer) =0;
};


//The server's side of the Model Context Protocol, by which Claude Code is given tools: it is given a line and gives back
//the line to answer with, so what carries the lines (hcp65mcp's standard input and output) is its caller's.  Each line
//is a JSON-RPC 2.0 message.  It answers initialize, ping, tools/list and tools/call, and refuses any other request:
//Claude Code starts with one, server/discover, and goes on with initialize when it is refused.  A notification (a message
//without an id) has no answer.
//
//A call whose arguments aren't what the tool takes is answered as a call that failed, not as a JSON-RPC error, so the
//model is told what was wrong and can ask again.
class CMCPServer
{
protected:
	const char*			mszName;
	const char*			mszVersion;
	const char*			mszInstructions;	//Given to the model; Claude Code cuts them at 4,096 characters.
	const SMCPTool*		mpasTools;
	size				muiTools;
	CMCPTools*			mpcTools;			//Not held.
	CJSONDocument		mcMessage;			//The line being answered.

public:
	void			Init(const char* szName, const char* szVersion, const char* szInstructions, const SMCPTool* pasTools, size uiTools, CMCPTools* pcTools);
	void			Kill(void);

	bool			Answer(const char* szLine, size uiLength, CChars* pszAnswer);

	static bool		IsVersionKnown(const char* szVersion);

protected:
	void			StartAnswer(CJSONWriter* pcWriter, size uiId);
	void			WriteError(CJSONWriter* pcWriter, size uiId, int iCode, const char* szMessage);
	void			AnswerInitialize(CJSONWriter* pcWriter, size uiParams);
	void			AnswerToolsList(CJSONWriter* pcWriter);
	void			WriteTool(CJSONWriter* pcWriter, const SMCPTool* psTool);
	bool			CallTool(const SMCPTool* psTool, size uiArguments, CChars* pszText);
	bool			ReadArguments(const SMCPTool* psTool, size uiArguments, CMCPArguments* pcDest, CChars* pszProblem);
	const SMCPTool*	FindTool(const char* szName);
};


#endif // __MCP_SERVER_H__

