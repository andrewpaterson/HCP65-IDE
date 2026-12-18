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
#include "BaseLib/Chars.h"
#include "IgnoredResult.h"


//A call's rule is to be tested when at least this many of its calls are tested...
#define IGNORED_RESULT_SUPPORT		10
//...and those ignoring it are at most one in this many of them.
#define IGNORED_RESULT_RATIO		9


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIgnoredResult::GetName(void)
{
	return "IgnoredResult";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ECallOutcome CIgnoredResult::GetBreaking(void)
{
	return CO_Ignored;
}


//////////////////////////////////////////////////////////////////////////
//
// A name whose calls are tested: IGNORED_RESULT_SUPPORT of them at least,
// with one in IGNORED_RESULT_RATIO at most ignoring the result.
//
//////////////////////////////////////////////////////////////////////////
bool CIgnoredResult::IsRule(SCallOutcomeCounts* psCounts, int32* piRule, int32* piOf)
{
	int32	iTested;
	int32	iIgnored;

	iTested = CCallOutcomes::CountTested(psCounts);
	iIgnored = psCounts->aiCounts[CO_Ignored];
	*piRule = iTested;
	*piOf = iTested + iIgnored;
	return (iTested >= IGNORED_RESULT_SUPPORT) && (iIgnored * IGNORED_RESULT_RATIO <= iTested);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIgnoredResult::AppendMessage(const char* szName, int32 iRule, int32 iOf, CChars* pszDest)
{
	pszDest->Append(szName)->Append("'s result is ignored here, where ")->Append(iRule)->Append(" of its ")->Append(iOf);
	pszDest->Append(" calls that are statements or an if's condition test it.  Test it, or say why this call can't fail.");
}
