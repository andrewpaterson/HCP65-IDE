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
#ifndef __IDE_INDEX_CALL_H__
#define __IDE_INDEX_CALL_H__
#include "BaseLib/ArrayChars.h"
#include "ClaudeLib/IndexAnswer.h"
#include "ClaudeLib/IndexMessage.h"
#include "IndexLib/MemberUsages.h"
#include "IDECodeModel.h"
#include "IDEDocuments.h"


class CIDEContent;


//The most symbols listed by an answer that lists them: find_symbol's, and the things a name could be.
#define IDE_INDEX_SYMBOLS	50

//The most find_usages names of the symbols it is about (overloads, and overrides), and of the folders it counts the
//uses in when there are too many to give.
#define IDE_INDEX_USED		10
#define IDE_INDEX_FOLDERS	30

//The most files an answer names that aren't in the index yet, or aren't saved.
#define IDE_INDEX_FILES		10

//The most lines find_callers gives of one function's calls.
#define IDE_INDEX_CALLS		10

//The comment a header names its design page in.
#define IDE_INDEX_DESIGN	"//Design page: "


//One call of a tool of the index's (IndexTools.h), answered: the symbols it is about found from its arguments, and what
//the tool says of them written, places with their lines of code.  It only reads, on the UI thread, with the code
//model's queries.
//Design page: Docs/ide/design/code-model.md
class CIDEIndexCall
{
protected:
	CIDEContent*	mpcContent;
	CIndexRequest*	mpcRequest;
	CIndexAnswer*	mpcAnswer;
	CIDEFileLines	mcLines;
	CArrayChars		maszKeys;		//The index's keys of the symbols the call is about.

public:
	void	Init(CIDEContent* pcContent, CIndexRequest* pcRequest, CIndexAnswer* pcAnswer);
	void	Kill(void);

	void	Answer(const char* szWorkspace);

protected:
	void	Refuse(const char* szFirst, const char* szSecond = "", const char* szThird = "", const char* szFourth = "");

	bool	FindSymbols(void);
	bool	FindSymbolsNamed(const char* szName);
	bool	FindSymbolsAt(const char* szAt, const char* szName);
	bool	FindPlace(const char* szAt, CChars* pszFile, int32* piLine);
	void	FindSymbolsOnLine(const char* szFile, int32 iLine, CArrayChars* paszNamed, CArrayChars* paszDeclared);
	void	KeepNamed(CArrayChars* paszKeys, const char* szName);

	void	FindDefinition(void);
	void	AddDefinition(const char* szKey);
	void	AddOverridden(const char* szKey);

	void	FindSymbol(void);
	void	AddTargets(CArrayIDETargets* pasTargets, size uiFound);

	void	FindUsages(void);
	bool	FindKinds(CArrayInt* paiKinds);
	void	KeepUsages(CArrayMemberUsages* pasUsages, const char* szFolder, CArrayInt* paiKinds);
	void	AddUsedSymbols(CArrayChars* paszOverrides);
	void	AddUsageCount(size uiUses, size uiKept, const char* szFolder, const char* szKinds);
	void	AddUsages(CArrayMemberUsages* pasUsages, bool bSeveral);
	void	AddFolders(CArrayMemberUsages* pasUsages);

	void	FindPages(void);
	void	AddDescriptions(void);
	void	AddDesignPages(const char* szFileName, CArrayChars* paszAdded);

	void	FindHierarchy(void);
	void	AddClassTree(const char* szTitle, const char* szKey, bool bBases);
	void	AddClassRows(const char* szKey, bool bBases, int32 iDepth, CArrayChars* paszAdded);
	void	AddOverriders(const char* szKey);

	void	FindCallers(void);
	void	AddSuperCallers(const char* szKey);
	void	AddCalls(const char* szTitle, CArrayIDECallRelations* pasRelations, bool bCallees);

	void	AddUnsaved(void);
	void	AddNotIndexed(void);
	void	AddNamed(const char* szTitle, CArrayChars* paszNames);

	void	AddSymbolLine(const char* szKey, uint8 uiKind);
	void	AppendSymbol(CChars* pszDest, const char* szKey, uint8 uiKind);
	bool	AddPlace(SIDELocation* psLocation, const char* szWhat);
};


void		GetIDEIndexName(const char* szKey, CChars* pszDest);
const char*	GetIDEIndexKindName(uint8 uiKind);
bool		IsIDEIndexFileIn(const char* szFileName, const char* szFolder);


#endif // __IDE_INDEX_CALL_H__

