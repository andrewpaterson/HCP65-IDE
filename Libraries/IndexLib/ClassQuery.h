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
#ifndef __CLASS_QUERY_H__
#define __CLASS_QUERY_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayInt.h"


//The shapes a class's fields can be asked for (CClassQuery::AddShapes).
#define CLASS_QUERY_POINTER		0x01	//A field that is a pointer ("pointer").
#define CLASS_QUERY_COUNT		0x02	//A field of an integer type ("count").
#define CLASS_QUERY_SELF		0x04	//A field that points at its own class: a list or a tree by hand ("self").


//A class the query found: where it is defined, the comment over it, and what matched.
struct SClassQueryMatch
{
	CChars	szKey;
	CChars	szFile;
	int32	iLine;		//0 based.
	CChars	szComment;	//The // lines directly over it (or over its template line), each without its //, joined by
						//new lines; empty if it has none.
	CChars	szWhy;		//What matched: 'name "pool"', 'comment "reuse"', 'field mpvChunks "chunk"', and the shapes'
						//fields ("holds a pointer mpvData, a count miUsed").

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SClassQueryMatch>	CArrayClassQueryMatches;


//A field of a class the query looks at: its name and the type written before it.
struct SClassQueryField
{
	CChars	szName;
	CChars	szType;

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SClassQueryField>	CArrayClassQueryFields;


class CWorkspaceIndex;
class CCPPIndex;
class CCPPIndexSymbol;
struct SCPPIndexLocation;


//The classes of the indexed solutions that might already be what a session is about to write: those whose name,
//header comment or fields' names and types have one of the words in them (letters' case aside), and whose fields
//have every shape asked for.  hcp65index -classes runs it before a class that holds other things or hands out
//memory is declared.  Only the classes of the workspace's solutions' files are asked, not the system headers'.
class CClassQuery
{
protected:
	CArrayChars		maszWords;		//Lower case.
	uint32			muiShapes;		//CLASS_QUERY_.

	CCPPIndex*		mpcIndex;
	CArrayChars		maszTexts;		//The files read, each by its place in maiTextOf.
	CArrayInt		maiTextOf;		//A file of the index (by its number) to its text in maszTexts, -1 if it isn't read, -2 if it can't be.
	CArrayInt		maiOwnFile;		//A file of the index: 1 if one of the workspace's solutions has it, 0 if none does, -1 not asked yet.

public:
	void			Init(void);
	void			Kill(void);

	void			AddWords(const char* szWords);
	bool			AddShapes(const char* szShapes);
	size			NumWords(void) const;
	uint32			GetShapes(void) const;

	size			Run(CWorkspaceIndex* pcWorkspace, CArrayClassQueryMatches* pasDest);

	static void		KillMatches(CArrayClassQueryMatches* pasMatches);
	static void		ReadComment(const char* szText, int32 iLine, CChars* pszDest);
	static size		FindLine(const char* szText, int32 iLine);

protected:
	const char*		GetText(uint32 uiFile);
	bool			IsOwnFile(CWorkspaceIndex* pcWorkspace, uint32 uiFile);
	void			ReadFieldType(const char* szText, SCPPIndexLocation* psLocation, CChars* pszDest);
	bool			MatchWords(const char* szName, const char* szComment, CArrayClassQueryFields* pasFields, CChars* pszWhy);
	bool			MatchShapes(const char* szName, CArrayClassQueryFields* pasFields, CChars* pszWhy);
};


bool IsClassQueryIntegerType(const char* szType);
bool IsClassQueryPointerType(const char* szType);
void ReadClassQueryFieldType(const char* szText, size uiLine, int32 iColumn, CChars* pszDest);


#endif // __CLASS_QUERY_H__

