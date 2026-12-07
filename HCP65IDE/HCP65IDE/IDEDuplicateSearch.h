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
#ifndef __IDE_DUPLICATE_SEARCH_H__
#define __IDE_DUPLICATE_SEARCH_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "IDERefactorUnit.h"
#include "IDEScope.h"
#include "IDEDuplicateMatcher.h"


class CIDEContent;


//What Find Duplicates looks for.
enum EIDEDuplicatesKind
{
	IDK_Expression,		//The selected expression.
	IDK_Statements,		//The selected statements, of one block.
	IDK_Function,		//The function the caret is in: its whole body, and runs of its statements.
};


//A statement of what is looked for: of one of the function's blocks (by its number), at its place in the block.
struct SIDEDuplicateStatement
{
	size	uiBlock;
	size	uiIndex;
	int32	iFirstToken;
	int32	iLastToken;
	size	uiStatements;	//It and those inside it (CountCPPStatements).
};


typedef CArrayTemplate<SIDEDuplicateStatement>	CArrayIDEDuplicateStatements;


//A place something looked for is written again: its file (by index, in the files found in) and where it is, lines
//and columns from 0, its end exclusive.  The group it is of.
struct SIDEDuplicatePlace
{
	size	uiGroup;
	size	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iEndLine;
	int32	iEndColumn;
};


typedef CArrayTemplate<SIDEDuplicatePlace>	CArrayIDEDuplicatePlaces;


//What was found written again: the whole of what was looked for, or a run of the function's statements (the
//statements from uiFirst, uiCount of them, of a block), with its size.
struct SIDEDuplicateGroup
{
	bool	bWhole;
	size	uiBlock;
	size	uiFirst;
	size	uiCount;
	int32	iFirstToken;	//Its tokens in the file looked from.
	int32	iLastToken;
	size	uiTokens;
	size	uiStatements;
	int32	iLine;			//Where it is in the file looked from, lines from 0.
	int32	iEndLine;
	size	uiPlaces;
};


typedef CArrayTemplate<SIDEDuplicateGroup>	CArrayIDEDuplicateGroups;


//Find Duplicates' search (CleanupPlan3 G6: it was CIDEDuplicates'): what is looked for, parsed from where the caret or
//selection is (Parse), then the scope's files searched a few at a time (Begin, SearchSome), each parsed only if it
//has every name some statement looked for must be written with, and the places found put in order (Finish).  What
//is found goes into CIDEDuplicates' lists, which show it and follow its files' edits.
class CIDEDuplicateSearch
{
protected:
	CIDEContent*					mpcContent;  //Not held.
	CArrayChars*					mpaszFiles;  //What is found goes in CIDEDuplicates' lists (it outlives a search): the
	CArrayIDEDuplicateGroups*		mpasGroups;  //files places are in, the groups, and the places.  Not held.
	CArrayIDEDuplicatePlaces*		mpasPlaces;

	//How it may be written again: the literals as others of their kind, the shortest run of statements (Begin's).
	bool							mbLiteralsFree;
	size							muiMinimumStatements;
	size							muiMinimumTokens;

	//What is looked for (Parse): in mcUnit, the file it is in (mszFile), parsed.
	CChars							mszFile;
	bool							mbParsed;  //mcUnit is.
	EIDEDuplicatesKind				meKind;
	CIDERefactorUnit				mcUnit;
	CIDEDuplicateMatcher			mcMatcher;
	CArrayChars						maszFree;  //The function's variables and parameters.
	CArrayChars						maszFixed;  //The names what is looked for must be written with, for passing over a file:
	CArrayInt						maiRequired;  //sets of them (by index, each set ended by -1), one of which a file must have all of.
	CArrayIDEDuplicateStatements	masStatements;  //Each block's, in order: an expression is one, of no block.
	CArrayInt						maiBlockStarts;  //Where each block's are in masStatements: the function's body is block 0.
	size							muiSelectedFirst;  //IDK_Statements: the selected statements, of block 0.
	size							muiSelectedCount;
	int32							miFunctionFirst;  //The function's tokens.
	int32							miFunctionLast;
	CChars							mszWhat;  //What is looked for, as the tree's title names it.
	CArrayChars						maszToSearch;  //The scope's files.
	size							muiNextFile;

public:
	void	Init(CIDEContent* pcContent, CArrayChars* paszFiles, CArrayIDEDuplicateGroups* pasGroups, CArrayIDEDuplicatePlaces* pasPlaces);
	void	Kill(void);

	bool				Parse(const char* szFile, int32 iLine, int32 iColumn, int32 iEndLine, int32 iEndColumn, bool bLiteralsFree, CChars* pszWhyNot);
	void				Begin(CIDEScope* pcScope, bool bLiteralsFree, size uiMinimumStatements, size uiMinimumTokens);
	bool				SearchSome(int64 iUntil);
	void				Finish(void);
	void				Stop(void);
	bool				IsParsed(void) const;
	EIDEDuplicatesKind	GetKind(void) const;
	const char*			GetWhat(void);
	size				NumSearched(void) const;
	size				NumToSearch(void) const;

protected:
	bool	FindSelected(int32 iFirst, int32 iLast, CChars* pszWhyNot);
	bool	FindFunction(CCPPSyntaxFunctionDefinition* pcFunction, CChars* pszWhyNot);
	void	AddBlocks(CCPPSyntax* pcNode);
	void	AddFixedNames(int32 iFirst, int32 iLast);
	void	FindRequired(void);
	void	AddRequired(int32 iFirst, int32 iLast);
	void	AppendFunctionName(CCPPSyntaxFunctionDefinition* pcFunction, CChars* pszDest);
	bool	MightBeIn(const char* szText);
	void	SearchFile(const char* szFileName);
	void	SearchUnit(CIDERefactorUnit* pcUnit, const char* szFileName);
	void	SearchExpressions(CIDERefactorUnit* pcUnit, const char* szFileName);
	void	SearchBlock(CIDERefactorUnit* pcUnit, const char* szFileName, CCPPSyntaxCompoundStatement* pcBlock, CArrayChars* paszFreeThere);
	void	SearchRuns(CIDERefactorUnit* pcUnit, const char* szFileName, CCPPSyntaxCompoundStatement* pcBlock, CArrayChars* paszFreeThere, size uiBlock, size uiFirst, size uiCount);
	size	MatchRun(CIDERefactorUnit* pcUnit, CCPPSyntaxCompoundStatement* pcBlock, size uiAt, CArrayChars* paszFreeThere, size uiFirst, size uiMost);
	bool	IsOwnPlace(CIDERefactorUnit* pcUnit, int32 iFirst, int32 iLast, int32 iPatternFirst, int32 iPatternLast);
	void	AddPlace(CIDERefactorUnit* pcUnit, const char* szFileName, int32 iFirst, int32 iLast, bool bWhole, size uiBlock, size uiFirst, size uiCount);
	void	RemoveContainedPlaces(void);
	void	SortPlaces(void);
	SIDEDuplicateStatement*	GetStatement(size uiBlock, size uiIndex);
	size	NumBlockStatements(size uiBlock);
};


#endif // __IDE_DUPLICATE_SEARCH_H__
