/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __STATEMENT_TOKENS_H__
#define __STATEMENT_TOKENS_H__
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndexBodies.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The tokens of one statement of a body, as the shape checks (HandLoop, WordInList, CharacterTest) read them: its
//grouping parentheses (a ( not after a name or a keyword, or after return, case, else, do or throw, with its )) left
//out, so (a) && (b) reads as a && b, and its braces too if asked, so a block of one statement reads as the statement.
class CStatementTokens
{
protected:
	CCPPIndexBodies*	mpcBodies;
	CArrayInt			maiTokens;
	CArrayInt			maiIndices;		//Each token's index in the body's tokens.

public:
	void		Init(CCPPIndexBodies* pcBodies);
	void		Kill(void);

	void		Gather(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, bool bBraces);

	size		NumTokens(void);
	int32		GetToken(size uiIndex);
	int32		GetBodyIndex(size uiIndex);
	const char*	GetText(size uiIndex);
	int32		GetKind(size uiIndex);
	bool		Is(size uiIndex, const char* szText);
	bool		IsName(size uiIndex);
	size		FindClose(size uiOpen);
	size		FindTopLevel(size uiFrom, size uiEnd, const char* szText);
	bool		IsSame(size uiFirst, size uiEnd, size uiOtherFirst, size uiOtherEnd);
	bool		Mentions(size uiFirst, size uiEnd, int32 iToken);
};


#endif // __STATEMENT_TOKENS_H__

