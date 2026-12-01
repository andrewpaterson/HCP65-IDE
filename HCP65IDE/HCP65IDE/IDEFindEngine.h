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
#ifndef __IDE_FIND_ENGINE_H__
#define __IDE_FIND_ENGINE_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/TextSearch.h"
#include "WindowLib/FindInFilesDialog.h"
#include "IDEScope.h"
#include "IDECodeModel.h"


class CIDEContent;


//A place the text was found: its file (by index, in the files searched or the files found in), where it is in the
//file's text and its line and column (from 0, the column in bytes).
struct SIDEFindPlace
{
	size	uiFile;
	size	uiPosition;
	int32	iLine;
	int32	iColumn;
	int32	iLength;
};


typedef CArrayTemplate<SIDEFindPlace>	CArrayIDEFindPlaces;


//What Find in Files looks for, and how: the text, whatever its case unless bMatchCase, as whole words with bWholeWords,
//or as a regular expression with bRegex, in the files szFileMask lets through (IsIDEFileMaskMatch).  The last typed,
//each Find tool window tab's, and a search's (CleanupPlan3 G7: these were spelt out field by field).
struct SIDEFindQuery
{
	CChars	szText;
	bool	bMatchCase;
	bool	bWholeWords;
	bool	bRegex;
	CChars	szFileMask;

	void	Init(void);
	void	Kill(void);
	void	Set(SIDEFindQuery* psOther);
	void	Set(SFindInFilesQuery* psQuery);
	void	InitSearch(CTextSearch* pcSearch);
};


//Find in Files' search (CleanupPlan3 G7: it was CIDEFindInFiles'): what a query looks for in a scope's files (Start),
//a little at a time (SearchSome): a directory's files are listed, or a file is searched (an open one as its editor has
//it), each place found kept and, for the dialog, added to its items with its line.
class CIDEFindEngine
{
protected:
	CIDEContent*			mpcContent;  //Not held.
	CTextSearch				mcSearch;
	bool					mbSearch;  //mcSearch is made.
	CChars					mszMask;  //The query's file mask.
	CIDEScope				mcScope;  //Where it looks: as the IDE was when it started.
	CArrayChars				maszFiles;  //The files searched and to search.
	CArrayChars				maszDirectories;  //The directories whose files and directories are still to be listed, the next last.
	size					muiNextFile;  //In maszFiles.
	CArrayIDEFindPlaces		masPlaces;  //What was found, a dialog's item's by its data.

public:
	void			Init(CIDEContent* pcContent);
	void			Kill(void);

	void			Start(SIDEFindQuery* psQuery, CIDEScope* pcScope);
	bool			SearchSome(CFindInFilesItems* pcDest);
	bool			GetProblem(CChars* pszDest);
	size			NumPlaces(void) const;
	SIDEFindPlace*	GetPlace(size uiIndex);
	const char*		GetFileName(size uiFile);
	CArrayChars*	GetFiles(void);
	CIDEScope*		GetScope(void);

protected:
	void	ListDirectory(const char* szDirectory);
	void	SearchFile(size uiFile, CFindInFilesItems* pcDest);
	void	AddItem(CFindInFilesItems* pcDest, size uiFile, SIDEFindPlace* psPlace, const char* szLine, const char* szLineEnd, size uiPlace);
};


bool IsIDEFileMaskMatch(const char* szMask, const char* szFileName);
bool GetIDEFindPlaceLocation(CArrayChars* paszFiles, SIDEFindPlace* psPlace, SIDELocation* psDest);


#endif // __IDE_FIND_ENGINE_H__
