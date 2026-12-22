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
#ifndef __STRING_DISPATCH_H__
#define __STRING_DISPATCH_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


#define STRING_DISPATCH_MINIMUM_RUNGS	4	//The fewest strings a ladder compares its value with.


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An if-else ladder comparing one value with STRING_DISPATCH_MINIMUM_RUNGS strings or more (StringCompare, strcmp,
//Equals), every branch, its else's too, setting one target to a constant or returning one: a table's shape.  Not a
//ladder of separate ifs, one any branch of which does more, nor one over a program's arguments.  Review.
class CStringDispatch : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;
	SCPPIndexBody*		mpsBody;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectStatement(SCPPIndexStatement* psStatement);
	int32			MatchBranch(int32 iFirst, int32 iLast, CChars* pszTarget);
	int32			MatchConstantStatement(int32 iFirst, int32 iLast, CChars* pszTarget);
	bool			MatchCompare(int32 iFirst, int32 iLast, CChars* pszSubject);
	bool			IsConstant(int32 iFirst, int32 iLast);
	bool			IsName(int32 iToken);
	int32			FindClose(int32 iOpen, int32 iLast);
	int32			FindTopLevel(int32 iFirst, int32 iLast, const char* szText);
	void			AppendTokens(int32 iFirst, int32 iLast, CChars* pszDest);
	const char*		GetToken(int32 iToken);
	int				GetKind(int32 iToken);
	bool			IsText(int32 iToken, const char* szText);
};


#endif // __STRING_DISPATCH_H__

