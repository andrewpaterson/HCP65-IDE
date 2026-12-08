/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __WORKSPACE_INCLUDES_H__
#define __WORKSPACE_INCLUDES_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/TextFile.h"


class CWorkspaceIndex;


//An #include in a file's text: where its name is (between its quotes or angle brackets) and on which line.
struct SIncludeDirective
{
	size	uiNameStart;
	size	uiNameEnd;
	int32	iLine;		//0 based.
	size	uiLineStart;
	bool	bSystem;
};


typedef CArrayTemplate<SIncludeDirective>	CArrayIncludeDirectives;


//An #include a file writes (CWorkspaceIndex::FindIncludesIn), where it is in the file's text.
struct SWorkspaceInclude
{
	size	uiLineStart;	//Its line,
	size	uiLineEnd;		//and the start of the next.
	size	uiNameStart;	//The name it gives, between its quotes or angle brackets.
	size	uiNameEnd;
	int32	iLine;			//From 0.
	bool	bSystem;		//<> rather than "".
	bool	bConditional;	//Inside an #if, other than its file's include guard.
	CChars	szFileName;		//The file it finds, empty if none.
};


typedef CArrayTemplate<SWorkspaceInclude>	CArrayWorkspaceIncludes;


//A symbol a file names that another file declares (CWorkspaceIndex::FindNeeds).
struct SWorkspaceNeed
{
	CChars	szUser;			//The file that names it,
	CChars	szKey;
	uint8	uiKind;			//ECPPSymbolKind.
	CChars	szDeclared;		//the file that declares it (a class's or an enum's is the one that defines it),
	bool	bDeclaredByUser;	//and whether the file that names it declares it too (a class's forward declaration).
};


typedef CArrayTemplate<SWorkspaceNeed>	CArrayWorkspaceNeeds;


//Where a file's text comes from: in the IDE its editor's if it is open, else the disk's (pcFile reads it and keeps it).
class CWorkspaceFileTexts
{
public:
	virtual bool	GetFileText(const char* szFileName, CTextFile* pcFile, const char** pszText, size* puiLength) =0;
};


//The files' texts as they are on the disk: a program without editors (hcp65index's Analyse).
class CDiskFileTexts : public CWorkspaceFileTexts
{
public:
	bool	GetFileText(const char* szFileName, CTextFile* pcFile, const char** pszText, size* puiLength) override;
};


struct SIncludeGraphFile
{
	CChars		szFileName;
	bool		bRead;
	bool		bOpaque;		//Found by a <> #include: what it #includes isn't followed.
	CArrayInt	aiIncludes;
};


typedef CArrayTemplate<SIncludeGraphFile>	CArrayIncludeGraphFiles;


//Which file #includes which, read from the files' texts as it is asked (every #include a text writes, whatever #if
//it is in).  A file a <> #include finds is a leaf: the compiler's own headers aren't followed.
class CIncludeGraph
{
protected:
	CWorkspaceIndex*		mpcIndex;
	CWorkspaceFileTexts*	mpcTexts;
	CArrayIncludeGraphFiles	masFiles;

public:
	void	Init(CWorkspaceIndex* pcIndex, CWorkspaceFileTexts* pcTexts);
	void	Kill(void);

	int		Get(const char* szFileName);
	char*	GetFileName(int iFile);
	bool	IsOpaque(int iFile);
	size	NumFiles(void);
	size	NumIncludes(int iFile);
	int		GetInclude(int iFile, size uiIndex);
	void	FindReached(int iFrom, int iCutFrom, CArrayInt* paiCutTo, CArrayInt* paiDest);
	bool	Reaches(int iFrom, int iTo, int iCutFrom, CArrayInt* paiCutTo);
	int		FindProvider(CArrayInt* paiIncluded, int iDeclared);
	bool	ReachesOpaque(int iFile);
	bool	FindUsedMacro(int iInclude, const char* szText, CChars* pszDest);

protected:
	void	Read(int iFile);
};


void	FindIncludeDirectives(const char* szText, size uiLength, CArrayIncludeDirectives* pasDest);
void	KillWorkspaceIncludes(CArrayWorkspaceIncludes* pasIncludes);
void	KillWorkspaceNeeds(CArrayWorkspaceNeeds* pasNeeds);


#endif // __WORKSPACE_INCLUDES_H__

