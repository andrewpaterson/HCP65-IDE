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
#ifndef __IDE_USER_FILE_H__
#define __IDE_USER_FILE_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"


#define IDE_USER_FILE_WRITE		500		//Milliseconds after a part last changed before the file is written.


class CIDEContent;
class CMarkupTag;
class CXMLWriter;


//Something kept in the workspace's per-user file (CIDEUserFile): it writes its own tags and reads them back.
class CIDEUserPart
{
public:
	//Its tags, into the file's root.
	virtual void	WriteUser(CXMLWriter* pcWriter) =0;

	//What it wrote is taken from the root's tags, in place of what it had; pcRoot is NULL when there is no file, and
	//it then has nothing.
	virtual void	ReadUser(CMarkupTag* pcRoot) =0;

protected:
	static bool		ReadPlace(CMarkupTag* pcTag, CChars* pszPath, int* piLine);
};


typedef CArrayTemplate<CIDEUserPart*>	CArrayIDEUserParts;


//The per-user file beside the workspace file (or the solution, if there isn't one), <workspace>.hcp65user: what a
//user leaves in a workspace that isn't the workspace's own, as Visual Studio's .suo.  Several features each keep a
//part of it (AddPart): the breakpoints, the bookmarks, the recent files.  It is read when a solution opens (Read:
//each part takes its own).  A part that changes says so (Changed); the file is then written whole, each part its own,
//once the changes have stopped for IDE_USER_FILE_WRITE (Poll), or at once when the solution is let go of (LetGo),
//and only when the IDE keeps its settings (a scripted run doesn't unless told to).  CleanupPlan3 P7 and G2: eight
//writes in five files each decided whether to write, so a bookmark rewrote the file without the recent files.
//
//	<UserSettings>
//		<Breakpoint File="D:\...\Start.asm" Line="42" Enabled="true"/>
//		<Bookmark File="D:\...\Shapes.cpp" Line="12" Mnemonic="1"/>
//	</UserSettings>
class CIDEUserFile : public CIDEFeature
{
CONSTRUCTABLE(CIDEUserFile);
DESTRUCTABLE(CIDEUserFile);
protected:
	CArrayIDEUserParts	mapcParts;  //Not held: the content holds them too.
	bool				mbChanged;  //A part has changed since the file was written or read,
	int64				miChanged;  //the last time at this (GetDebugTickCount).

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddPart(CIDEUserPart* pcPart);
	void	GetFileName(CChars* pszDest);
	bool	Read(void);
	void	Changed(void);
	int64	Poll(int64 iNow);
	void	LetGo(void);

protected:
	bool	Write(void);
};


#endif // __IDE_USER_FILE_H__

