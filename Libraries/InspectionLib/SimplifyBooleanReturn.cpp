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
#include "SimplifyBooleanReturn.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSimplifyBooleanReturn::GetName(void)
{
	return "SimplifyBooleanReturn";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSimplifyBooleanReturn::GetFinds(void)
{
	return "An if returning `true` and then (its else or the next statement) `false`, or the reverse.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSimplifyBooleanReturn::GetDo(void)
{
	return "Return the condition, or its negation.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CSimplifyBooleanReturn::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// if (c) return true; else return false; and its forms: braces or none,
// the else or the next statement, true or false first.
//
//////////////////////////////////////////////////////////////////////////
void CSimplifyBooleanReturn::InspectToken(int32 iToken)
{
	int32	iClose;
	int32	iNext;
	bool	bFirst;
	bool	bSecond;

	if (!Is(iToken, "if") || !Is(iToken + 1, "(") || Is(iToken - 1, "else"))
	{
		return;
	}
	iClose = FindClose(iToken + 1);
	iNext = (iClose > 0) ? MatchReturn(iClose + 1, &bFirst) : -1;
	if (iNext < 0)
	{
		return;
	}
	if (Is(iNext, "else"))
	{
		iNext++;
	}
	if ((MatchReturn(iNext, &bSecond) >= 0) && (bFirst != bSecond))
	{
		Report(iToken, bFirst ? "This if returns true and then false: return its condition instead." : "This if returns false and then true: return its condition negated instead.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// return true; or return false; at iFirst, braced or not: the token after
// it, its value in *pbValue; -1 if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
int32 CSimplifyBooleanReturn::MatchReturn(int32 iFirst, bool* pbValue)
{
	int32	i;
	bool	bBrace;

	i = iFirst;
	bBrace = Is(i, "{");
	if (bBrace)
	{
		i++;
	}
	if (!Is(i, "return") || !(Is(i + 1, "true") || Is(i + 1, "false")) || !Is(i + 2, ";"))
	{
		return -1;
	}
	*pbValue = Is(i + 1, "true");
	i += 3;
	if (bBrace)
	{
		if (!Is(i, "}"))
		{
			return -1;
		}
		i++;
	}
	return i;
}

