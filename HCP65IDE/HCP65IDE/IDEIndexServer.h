/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __IDE_INDEX_SERVER_H__
#define __IDE_INDEX_SERVER_H__
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "ClaudeLib/IndexListener.h"


class CIDEContent;
class CMarkupTag;
class CXMLWriter;


//Milliseconds between looking for a call while there is none, and while one is being read, waits or is being sent.
#define IDE_INDEX_POLL			250
#define IDE_INDEX_CALL_POLL		20

//Milliseconds before listening is tried again after it couldn't be.
#define IDE_INDEX_RETRY			10000

//Milliseconds a call waits at least, for a file changed just before it to be noticed, and at most, for what was edited
//or changed to be in the index.
#define IDE_INDEX_NOTICE		100
#define IDE_INDEX_WAIT			3000


//The IDE's index served to Claude Code: the calls hcp65mcp passes on to it are taken and answered from the window's
//tick (Poll), where the index's other queries are made, so nothing is added to an idle IDE but the look for a call.  No
//read or write of a connection waits (CIndexListener).  What each tool answers is CIDEIndexCall's.
//
//A call is answered once the index has every edit in the editors and every change on the disk, the IDE going on as usual
//until then, or after IDE_INDEX_WAIT without them.  Nothing is hurried for it: what the edits are parsed for and when
//is CIDEEditedFiles' as ever.
//
//hcp65mcp finds the IDE by its file (CIndexServerFile), which is there while it listens: written when it starts to, when
//the solutions open change and when the window is activated (the IDE used last is the one asked, of several), and
//deleted when it stops.  The IDE listens while the setting is on and a solution is open.  A scripted run doesn't, unless
//HCP65_IDE_INDEX_FOLDER names a folder for the file.
//Design page: Docs/ide/design/code-model.md
class CIDEIndexServer : public CIDEFeature
{
CONSTRUCTABLE(CIDEIndexServer);
DESTRUCTABLE(CIDEIndexServer);
protected:
	CIndexListener	mcListener;
	CChars			mszFile;		//The file written, empty while there is none.
	bool			mbServing;		//The setting.
	bool			mbWrite;		//The file is to be written at the next poll.
	int64			miRetry;		//When listening is to be tried again, 0 for now.
	size			muiAnswered;	//The calls answered, for the checks.

public:
	void		Init(CIDEContent* pcContent);
	void		Class(void) override;
	void		Free(void) override;

	int64		Poll(int64 iNow);
	void		Stop(void);
	void		WorkspaceChanged(void);
	void		WindowActivated(void);

	bool		IsServing(void) const;
	void		SetServing(bool bServing);
	void		ReadSettings(CMarkupTag* pcSettings);
	void		WriteSettings(CXMLWriter* pcWriter);
	const char*	GetFileName(void) const;
	bool		HasAnswered(size uiCalls) const;
	void		Print(void);

protected:
	bool		CanServe(void);
	bool		Start(int64 iNow);
	bool		WriteFile(void);
	void		GetWorkspaceName(CChars* pszDest);
	bool		IsAnswerable(CIndexConnection* pcConnection, int64 iNow);
	void		AnswerCall(CIndexConnection* pcConnection, int64 iNow);
};


#endif // __IDE_INDEX_SERVER_H__

