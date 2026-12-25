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
#ifndef __INDEX_SERVER_FILE_H__
#define __INDEX_SERVER_FILE_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/Chars.h"


//Names the one file hcp65mcp is to use (the Claude tab sets it), and the folder the files are in (a scripted run of the
//IDE serves its index only when it is set).
#define INDEX_FILE_VARIABLE		"HCP65_IDE_INDEX"
#define INDEX_FOLDER_VARIABLE	"HCP65_IDE_INDEX_FOLDER"


//How a running IDE is found: a file of its own, named by its process, that says which port it listens on, the token a
//request to it must begin with, and what it has open.  Only the user can read it.  It is there while the IDE serves its
//index, and is left behind by one that was killed.
class CIndexServerFile
{
public:
	CChars			mszFileName;	//Where it was read from.
	int				miPort;
	CChars			mszToken;
	CChars			mszWorkspace;	//What the IDE calls what is open.
	CArrayChars		maszRoots;		//The folders its code is in.
	int64			miUsed;			//When it was written (GetDebugTickCount, one clock for every process): the IDE used last has the most.

	void	Init(void);
	void	Kill(void);

	bool	Write(const char* szFileName);
	bool	Read(const char* szFileName);
	bool	IsFor(const char* szFolder);
	bool	IsUnchanged(void);
};


typedef CArrayTemplatePtr<CIndexServerFile>	CArrayIndexServerFilePtr;


//The files of the IDEs that are running, or were: the one of HCP65_IDE_INDEX, or those of the folder.
class CIndexServerFiles
{
protected:
	CArrayIndexServerFilePtr	mapcFiles;	//The one used last first.
	bool						mbNamed;	//HCP65_IDE_INDEX named the one there is.

public:
	void				Init(void);
	void				Kill(void);

	void				Read(void);
	void				ReadFolder(const char* szFolder);
	bool				IsNamed(void) const;
	size				NumElements(void) const;
	CIndexServerFile*	Get(size uiIndex);

protected:
	bool				ReadFile(const char* szFileName);
};


void	GetIDEUserFolder(CChars* pszDest);
void	GetIndexFolder(CChars* pszDest);
void	GetIndexFileName(CChars* pszDest);


#endif // __INDEX_SERVER_FILE_H__

