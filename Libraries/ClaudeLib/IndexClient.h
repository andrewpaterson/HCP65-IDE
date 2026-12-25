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
#ifndef __INDEX_CLIENT_H__
#define __INDEX_CLIENT_H__
#include "IndexMessage.h"
#include "IndexServerFile.h"
#include "MCPServer.h"


//How long the IDE has to answer (milliseconds).
#define INDEX_ANSWER_TIMEOUT	10000


//What came of asking one IDE.
enum EIndexAsked
{
	IA_Answered,	//It answered, if only to say why it couldn't.
	IA_Gone,		//Nothing listens on its port.
	IA_NotIDE,		//What listens there isn't it: another program has the port now.
	IA_Busy,		//It didn't answer in time.
};


//hcp65mcp's side: does the index's tools by asking the running IDE.  Each call finds the IDE again, asks, and closes the
//connection, so an IDE started or restarted since the last is found.
class CIndexClient : public CMCPTools
{
protected:
	CChars		mszFolder;		//The folder Claude Code was started in.
	int			miTimeout;

public:
	void		Init(const char* szFolder, int iTimeout = INDEX_ANSWER_TIMEOUT);
	void		Kill(void);

	bool		CallTool(const SMCPTool* psTool, CMCPArguments* pcArguments, CChars* pszAnswer) override;

protected:
	EIndexAsked	Ask(CIndexServerFile* pcFile, CIndexRequest* pcRequest, bool* pbError, CChars* pszAnswer);
	void		SayNoIDE(CIndexServerFiles* pcFiles, CChars* pszAnswer);
};


#endif // __INDEX_CLIENT_H__

