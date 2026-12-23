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
#include "BaseLib/ArrayChars.h"
#include "BaseLib/HashMapString.h"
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
	bool	bNext;		//#include_next: looked for after the include directory its file is in.
	bool	bInBraces;	//Inside braces (a function's body, a class's, an initialiser's), but not extern "C" { }'s.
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
	bool	bText;			//Code included as text: inside braces, or of a file that isn't a header of declarations (.inl, .inc).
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


//What a file can name that another declares, by name, from the index (CWorkspaceIndex::FindWrittenNames): classes,
//enums, typedefs, free functions, globals and enumerators, not members (Init would be every class's).  Find gives
//those a text writes the names of, outside comments and literals, whether the index has the file using them or not:
//a name in a macro's body, in a template's (resolved only in its instances) or in code an #if leaves out.
class CWrittenNames
{
protected:
	CHashMapString<int32>	mcFirst;		//Each name's first symbol, its index in the arrays below.
	CArrayInt				maiNext;		//The next symbol of the same name, -1 for none.
	CArrayInt				maiKinds;		//ECPPSymbolKind.
	CArrayChars				maszKeys;
	CArrayChars				maszDeclared;	//The file that declares each.

public:
	void	Init(void);
	void	Kill(void);
	void	Add(const char* szName, size uiNameLength, const char* szKey, int iKind, const char* szDeclared);
	size	NumNames(void);
	size	Find(const char* szUser, const char* szText, CArrayWorkspaceNeeds* pasDest);
};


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
	int			iExported;		//An exported header (its solution's settings say), -1 until it is asked.
	CArrayInt	aiIncludes;
	CArrayChars	aszSystem;		//For each, the name a <> #include gives it, empty for a "" one,
	CArrayChar	acConditional;	//and whether each #include of it is in an #if, other than the file's guard.
};


typedef CArrayTemplate<SIncludeGraphFile>	CArrayIncludeGraphFiles;


//Which file #includes which, read from the files' texts as it is asked (every #include a text writes, whatever #if
//it is in).  A file a <> #include finds is a leaf: the compiler's own headers aren't followed, unless it is asked to
//(FollowSystem), to say which <> #include brings a name of theirs.  One made with InitHeld
//is read with the index's mutex held (the Analyse command's checks).
//Facility: In the IDE
class CIncludeGraph
{
protected:
	CWorkspaceIndex*		mpcIndex;
	CWorkspaceFileTexts*	mpcTexts;
	CArrayIncludeGraphFiles	masFiles;
	bool					mbIndexHeld;
	bool					mbFollowSystem;

public:
	void	Init(CWorkspaceIndex* pcIndex, CWorkspaceFileTexts* pcTexts);
	void	InitHeld(CWorkspaceIndex* pcIndex, CWorkspaceFileTexts* pcTexts);
	void	Kill(void);
	void	FollowSystem(void);
	void	AddInclude(int iFile, int iIncluded);

	int		Get(const char* szFileName);
	char*	GetFileName(int iFile);
	bool	IsOpaque(int iFile);
	bool	IsExported(int iFile);
	size	NumFiles(void);
	size	NumIncludes(int iFile);
	int		GetInclude(int iFile, size uiIndex);
	char*	GetSystemName(int iFile, size uiIndex);
	void	FindReached(int iFrom, int iCutFrom, CArrayInt* paiCutTo, CArrayInt* paiDest);
	bool	Reaches(int iFrom, int iTo, int iCutFrom, CArrayInt* paiCutTo);
	int		FindDistance(int iFrom, CArrayInt* paiTo, bool bConditional);
	int		FindProvider(CArrayInt* paiIncluded, int iDeclared);
	bool	ReachesOpaque(int iFile);
	bool	FindUsedMacro(int iInclude, const char* szText, CChars* pszDest);
	void	FindUsedMacroBodies(CArrayInt* paiFiles, const char* szText, CArrayChars* paszNames, CArrayChars* paszBodies);
	bool	FindUsedThroughMacro(int iFile, CArrayInt* paiNodes, int iInclude, const char* szText, CChars* pszMacro, CChars* pszThrough);

protected:
	void	Read(int iFile);
};


void	FindIncludeDirectives(const char* szText, size uiLength, CArrayIncludeDirectives* pasDest);
void	KillWorkspaceIncludes(CArrayWorkspaceIncludes* pasIncludes);
void	KillWorkspaceNeeds(CArrayWorkspaceNeeds* pasNeeds);


#endif // __WORKSPACE_INCLUDES_H__

