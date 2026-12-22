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
#include "IdenticalBranches.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIdenticalBranches::GetName(void)
{
	return "IdenticalBranches";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIdenticalBranches::GetFinds(void)
{
	return "An if whose branch and else are the same, token for token.  Not an `#!text else if` (RepeatedBranch's).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIdenticalBranches::GetDo(void)
{
	return "Keep one without the if, or make the branch that was meant to differ do so.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CIdenticalBranches::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// An if ( ... ) branch else branch, the two branches the same tokens (a
// block's without its braces).
//
//////////////////////////////////////////////////////////////////////////
void CIdenticalBranches::InspectToken(int32 iToken)
{
	int32	iClose;
	int32	iThenEnd;
	int32	iElseEnd;
	int32	iThen;
	int32	iElse;

	if (!Is(iToken, "if") || !Is(iToken + 1, "("))
	{
		return;
	}
	iClose = FindClose(iToken + 1);
	iThenEnd = FindBranchEnd(iClose + 1);
	if ((iClose < 0) || (iThenEnd < 0) || !Is(iThenEnd + 1, "else") || Is(iThenEnd + 2, "if"))
	{
		return;
	}
	iElseEnd = FindBranchEnd(iThenEnd + 2);
	if (iElseEnd < 0)
	{
		return;
	}
	iThen = iClose + 1;
	iElse = iThenEnd + 2;
	if (Is(iThen, "{"))
	{
		iThen++;
		iThenEnd--;
	}
	if (Is(iElse, "{"))
	{
		iElse++;
		iElseEnd--;
	}
	if (IsSame(iThen, iThenEnd, iElse, iElseEnd))
	{
		Report(iToken, "This if's branch and its else do the same.  Keep one without the if, or make the branch that was meant to differ do so.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last token of the branch starting at iFirst: a block's }, or a
// plain statement's ;.  -1 for any other statement (an if, a loop), which
// isn't compared.
//
//////////////////////////////////////////////////////////////////////////
int32 CIdenticalBranches::FindBranchEnd(int32 iFirst)
{
	int32	i;

	if (Is(iFirst, "{"))
	{
		return FindClose(iFirst);
	}
	if (Is(iFirst, "if") || Is(iFirst, "for") || Is(iFirst, "while") || Is(iFirst, "do") || Is(iFirst, "switch") || Is(iFirst, "try"))
	{
		return -1;
	}
	for (i = iFirst; i < miTokens; i++)
	{
		if (Is(i, "(") || Is(i, "["))
		{
			i = FindClose(i);
			if (i < 0)
			{
				return -1;
			}
		}
		else if (Is(i, ";"))
		{
			return i;
		}
		else if (Is(i, "{") || Is(i, "}"))
		{
			return -1;
		}
	}
	return -1;
}

