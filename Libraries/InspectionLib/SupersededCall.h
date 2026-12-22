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
#ifndef __SUPERSEDED_CALL_H__
#define __SUPERSEDED_CALL_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "SymbolInspection.h"


//How far up from a declaration SupersededCall looks, over the declarations grouped with it, for the comment above them.
#define SUPERSEDED_CALL_MOST_LINES_UP	8

//The mark FindMark gives for the attribute, not a comment.
#define SUPERSEDED_CALL_ATTRIBUTE	"[[deprecated]]"

//How far after "use " a comment's " instead" may be, for "use X instead".
#define SUPERSEDED_CALL_MOST_USE_CHARACTERS	40


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A call of a function the code itself says not to call: its declaration's or its definition's comment says "use X
//instead", "do not use this" (don't, shouldn't, should not; this or these), "not for new code" or "superseded by", or
//it is marked [[deprecated]] (in its code, not a comment).  The comment is the one on its line, the comment lines just
//above it, or those above the declarations grouped with it (no blank line between).  Once a calling function, at its
//first call; not a call from the function's own class, nor from one of the same name (a wrapper's own Write).  The
//plan's table of superseded functions mined from the history is a question for the user first.  Review.
class CSupersededCall : public CSymbolInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

	static bool		IsMark(const char* szComment);

protected:
	bool			IsInspectedKind(ECPPSymbolKind eKind) override;
	void			InspectSymbol(CCPPIndexSymbol* pcFunction) override;
	bool			FindMark(SCPPIndexLocation* psPlace, bool bGroup, CChars* pszDest);
	void			ReportCalls(CCPPIndexSymbol* pcFunction, const char* szMark);
	static bool		IsSameClass(const char* szKey, const char* szOtherKey);
	static bool		IsSameName(const char* szKey, const char* szOtherKey);
	static size		GetScopeLength(const char* szKey);
};


#endif // __SUPERSEDED_CALL_H__

