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
#include "SwallowedError.h"


//A failed call's rule is to return false when at least this many of its failures return false...
#define SWALLOWED_ERROR_SUPPORT		3
//...and those returning true are at most one in this many of them, as are the ifs testing that it worked (a question,
//Contains or Exists, is tested both ways: its false isn't a failure).
#define SWALLOWED_ERROR_RATIO		4


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSwallowedError::GetName(void)
{
	return "SwallowedError";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSwallowedError::GetFinds(void)
{
	return "A failed call (`#!text if (!F(...))`) whose branch returns true, where most of F's other failures in "
		"the solution return false: the caller is told it worked.  A rule mined from F's callers: three failures "
		"returning false at least, and at most one in four returning true or testing that F worked (a question's "
		"false, `#!text Contains` or `#!text Exists`, isn't a failure).  Calls are told apart by their name and "
		"how many arguments they are given.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSwallowedError::GetDo(void)
{
	return "Return false, or say in a comment why this failure doesn't matter.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ECallOutcome CSwallowedError::GetBreaking(void)
{
	return CO_FailedTrue;
}


//////////////////////////////////////////////////////////////////////////
//
// A name whose failures return false: SWALLOWED_ERROR_SUPPORT of them at
// least, with one in SWALLOWED_ERROR_RATIO at most returning true, and
// as few if (F(...)) for each if (!F(...)).
//
//////////////////////////////////////////////////////////////////////////
bool CSwallowedError::IsRule(SCallOutcomeCounts* psCounts, int32* piRule, int32* piOf)
{
	int32	iFalse;
	int32	iTrue;
	int32	iFailed;

	iFalse = psCounts->aiCounts[CO_FailedFalse];
	iTrue = psCounts->aiCounts[CO_FailedTrue];
	iFailed = iFalse + iTrue + psCounts->aiCounts[CO_FailedOther];
	*piRule = iFalse;
	*piOf = iFalse + iTrue;
	return (iFalse >= SWALLOWED_ERROR_SUPPORT) && (iTrue * SWALLOWED_ERROR_RATIO <= iFalse) && (psCounts->aiCounts[CO_Tested] * SWALLOWED_ERROR_RATIO <= iFailed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwallowedError::AppendMessage(const char* szName, int32 iRule, int32 iOf, CChars* pszDest)
{
	pszDest->Append("A failed call of ")->Append(szName)->Append(" returns true here, where ")->Append(iRule)->Append(" of its ")->Append(iOf);
	pszDest->Append(" failures that return a bool return false: this function's caller is told it worked.  Return false, or say why this failure doesn't matter.");
}
