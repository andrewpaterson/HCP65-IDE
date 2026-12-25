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
#ifndef __INDEX_MESSAGE_H__
#define __INDEX_MESSAGE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/Numbers.h"
#include "MCPServer.h"


//What hcp65mcp and the IDE say to each other, and how: raise it when either changes, so that one built before the
//change is refused with a sentence rather than misread.  The two headers never change.
#define INDEX_PROTOCOL	1

//A token: 16 random bytes as lower case hexadecimal digits.
#define INDEX_TOKEN_BYTES	16
#define INDEX_TOKEN_LENGTH	32

//"HCP65IDX ", then the token, the protocol and the length of what follows with a space between them and a new line.
#define INDEX_REQUEST_HEADER_LENGTH	60

//"HCP65IDX ", then the protocol, 1 if the call failed or 0, and the length of the text, the same way.
#define INDEX_ANSWER_HEADER_LENGTH	29

//The longest there may be of each, without its header.
#define INDEX_REQUEST_LIMIT	(64 KB)
#define INDEX_ANSWER_LIMIT	(1 MB)


struct SIndexRequestHeader
{
	char	szToken[INDEX_TOKEN_LENGTH + 1];
	uint32	uiProtocol;
	uint32	uiLength;
};


struct SIndexAnswerHeader
{
	uint32	uiProtocol;
	bool	bError;
	uint32	uiLength;
};


//A call of one of the index's tools, as hcp65mcp sends it to the IDE: the tool, what it was given, and the folder Claude
//Code was started in.  Written as texts with their lengths, so the IDE needs to read no JSON.
class CIndexRequest
{
public:
	CChars			mszTool;
	CChars			mszFolder;
	CMCPArguments	mcArguments;

	void	Init(void);
	void	Kill(void);

	void	Write(CChars* pszDest, const char* szToken);
	bool	Read(const char* szText, size uiLength);
};


bool	ReadIndexRequestHeader(const char* szText, SIndexRequestHeader* psDest);
void	WriteIndexAnswer(CChars* pszDest, bool bError, const char* szText, size uiLength);
bool	ReadIndexAnswerHeader(const char* szText, SIndexAnswerHeader* psDest);

bool	MakeIndexToken(CChars* pszDest);
bool	IsSameIndexToken(const char* szToken, const char* szOther);


#endif // __INDEX_MESSAGE_H__

