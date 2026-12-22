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
#include "BaseLib/StringHelper.h"
#include "BitwiseLogicalMix.h"


//What ends the reach of a bitwise operator's operands: looser operators, and the expression's ends.
static const char* gaszBitwiseLogicalMixStops[] = { "||", "&&", "?", ":", ",", ";", "=", "{", "}", "return", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBitwiseLogicalMix::GetName(void)
{
	return "BitwiseLogicalMix";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBitwiseLogicalMix::GetFinds(void)
{
	return "A bitwise `&`, `|` or `^` beside a `==` or `!=` with no parentheses between: `#!text a & b == c` is "
		"`#!text a & (b == c)`.  Not an address taken after a cast (`#!text (T*)&x == p`).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBitwiseLogicalMix::GetDo(void)
{
	return "Put the bitwise operation in parentheses.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CBitwiseLogicalMix::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// A binary &, | or ^ with a == or != at its own depth before it or after
// it, nothing looser between.
//
//////////////////////////////////////////////////////////////////////////
void CBitwiseLogicalMix::InspectToken(int32 iToken)
{
	int32	iComparison;
	CChars	szMessage;

	if (!(Is(iToken, "&") || Is(iToken, "|") || Is(iToken, "^")) || (GetRank(iToken) == 0))
	{
		return;
	}
	iComparison = FindComparison(iToken + 1, 1);
	if (iComparison < 0)
	{
		iComparison = FindComparison(iToken - 1, -1);
	}
	if (iComparison < 0)
	{
		return;
	}
	szMessage.Init("The ");
	szMessage.Append(Text(iComparison));
	szMessage.Append(" is worked out before the ");
	szMessage.Append(Text(iToken));
	szMessage.Append(" (it binds tighter), so this compares, then ");
	szMessage.Append(Is(iToken, "&") ? "masks" : "combines");
	szMessage.Append(" the result.  Put the ");
	szMessage.Append(Text(iToken));
	szMessage.Append(" in parentheses: (a ");
	szMessage.Append(Text(iToken));
	szMessage.Append(" b) == c.");
	Report(iToken, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A == or != from iFrom, going by iStep (1 forward, -1 back) over
// brackets, before a looser operator or the expression's end; -1 if none.
//
//////////////////////////////////////////////////////////////////////////
int32 CBitwiseLogicalMix::FindComparison(int32 iFrom, int32 iStep)
{
	int32	i;

	for (i = iFrom; (i >= 0) && (i < miTokens); i += iStep)
	{
		if ((iStep > 0) && (Is(i, "(") || Is(i, "[")))
		{
			i = FindClose(i);
		}
		else if ((iStep < 0) && (Is(i, ")") || Is(i, "]")))
		{
			i = FindOpen(i);
		}
		else if (Is(i, ")") || Is(i, "]") || Is(i, "(") || Is(i, "[") || IsStringInList(Text(i), gaszBitwiseLogicalMixStops))
		{
			return -1;
		}
		else if ((Is(i, "==") || Is(i, "!=")) && (GetRank(i) > 0))
		{
			return i;
		}
		if (i < 0)
		{
			return -1;
		}
	}
	return -1;
}

