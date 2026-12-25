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
#include "BaseLib/ArrayChars.h"
#include "ThreadLib/Process.h"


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


//Registers hcp65mcp with Claude Code for the user, so that every session of theirs has the index's tools.  Claude Code's
//own commands do it (claude mcp), its settings files aren't written: the entry registered before is removed, as it
//won't add a name it has (and it may name an hcp65mcp built elsewhere), and the new one added.  Each takes a second or
//so, so they are run one after the other by Poll, from a window's tick, which doesn't wait for them.
class CIndexRegistration
{
protected:
	CProcess	mcProcess;
	CChars		mszProgram;		//hcp65mcp's full name.
	CChars		mszOutput;		//What the command being run has written, its errors too.
	bool		mbAdding;		//The new entry is being added, not the last one removed.
	bool		mbSucceeded;

public:
	void		Init(void);
	void		Kill(void);

	bool		Start(const char* szProgram);
	bool		Poll(void);
	bool		IsRunning(void) const;
	bool		Succeeded(void) const;
	const char*	GetOutput(void) const;

	void		GetArguments(bool bAdding, CArrayChars* paszArguments);

protected:
	bool		StartCommand(bool bAdding);
};


#endif // __INDEX_REGISTRATION_H__

