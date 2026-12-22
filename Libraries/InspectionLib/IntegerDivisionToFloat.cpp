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
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "IntegerDivisionToFloat.h"


//The float types a cast may name.
static const char* gaszIntegerDivisionToFloatTypes[] = { "float", "double", "float32", "float64", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIntegerDivisionToFloat::GetName(void)
{
	return "IntegerDivisionToFloat";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIntegerDivisionToFloat::GetFinds(void)
{
	return "Two integers divided where the result goes into a float, or is cast to one after (`#!text fRatio = iA / "
		"iB`, `#!text (float)(iA / iB)`): the fraction is dropped first.  The types are read from the house's "
		"prefixes (`#!text i`, `#!text ui`, `#!text i`, `#!text j` or `#!text k` alone; `#!text f`, `#!text d`).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIntegerDivisionToFloat::GetDo(void)
{
	return "Cast an operand to the float's type.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CIntegerDivisionToFloat::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// A / of two integer operands, not after another * / or %, whose result is
// assigned to a float or cast to one.
//
//////////////////////////////////////////////////////////////////////////
void CIntegerDivisionToFloat::InspectToken(int32 iToken)
{
	int32	iLeft;
	int32	iRight;
	int32	iTarget;
	CChars	szPrefix;
	bool	bFloat;

	if (!Is(iToken, "/") || (GetRank(iToken) == 0))
	{
		return;
	}
	if (!FindOperands(iToken, &iLeft, &iRight) || (GetRank(iLeft - 1) == GetRank(iToken)) || !IsIntegerOperand(iLeft, iToken - 1) || !IsIntegerOperand(iToken + 1, iRight))
	{
		return;
	}
	iTarget = FindTarget(iLeft - 1);
	if (iTarget == -2)
	{
		Report(iToken, "This divides two integers, then casts the result to a float: the fraction is dropped first.  Cast an operand instead.");
		return;
	}
	if (iTarget < 0)
	{
		return;
	}
	szPrefix.Init();
	GetPrefix(Text(iTarget), &szPrefix);
	bFloat = szPrefix.Equals("f") || szPrefix.Equals("d");
	szPrefix.Kill();
	if (bFloat)
	{
		Report(iToken, "This divides two integers and puts the result in a float: the fraction is dropped first.  Cast an operand to the float's type.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the operand from iFirst to iLast is an integer by its name's
// prefix (i, ui; i, j or k alone), or an integer literal: one name, or a
// member's or an element's, no call or cast.
//
//////////////////////////////////////////////////////////////////////////
bool CIntegerDivisionToFloat::IsIntegerOperand(int32 iFirst, int32 iLast)
{
	const char*	szText;
	CChars		szPrefix;
	bool		bInteger;
	int32		i;

	if (Mentions(iFirst, iLast, "(") || Is(iFirst, "*") || Is(iFirst, "-") || Is(iFirst, "!"))
	{
		return false;
	}
	if (iFirst == iLast)
	{
		szText = Text(iFirst);
		if (IsLiteral(iFirst))
		{
			return IsNumberKind(iFirst) && ((szText[0] == '0' && (szText[1] == 'x' || szText[1] == 'X')) || (strpbrk(szText, ".eEfF") == NULL));
		}
	}
	i = iLast;
	if (Is(i, "]"))
	{
		i = FindOpen(i) - 1;
	}
	if ((i < iFirst) || !IsName(i))
	{
		return false;
	}
	szText = Text(i);
	if (((szText[0] == 'i') || (szText[0] == 'j') || (szText[0] == 'k')) && (szText[1] == '\0'))
	{
		return true;
	}
	szPrefix.Init();
	GetPrefix(szText, &szPrefix);
	bInteger = szPrefix.Equals("i") || szPrefix.Equals("ui");
	szPrefix.Kill();
	return bInteger;
}


//////////////////////////////////////////////////////////////////////////
//
// What the expression ending at iFrom is put in: the name assigned (an
// element's or a member's last name), -2 if it is a parenthesised
// operand cast to a float, -1 for anything else.
//
//////////////////////////////////////////////////////////////////////////
int32 CIntegerDivisionToFloat::FindTarget(int32 iFrom)
{
	int32	i;
	int32	iTarget;

	for (i = iFrom; i >= 0; i--)
	{
		if (Is(i, ")") || Is(i, "]"))
		{
			i = FindOpen(i);
			if (i < 0)
			{
				return -1;
			}
		}
		else if (Is(i, "("))
		{
			if (IsCastClose(i - 1) && (FindOpen(i - 1) >= 0) && IsStringInList(Text(i - 2), gaszIntegerDivisionToFloatTypes))
			{
				return -2;
			}
			return -1;
		}
		else if (Is(i, "="))
		{
			iTarget = i - 1;
			if (Is(iTarget, "]"))
			{
				iTarget = FindOpen(iTarget) - 1;
			}
			return IsName(iTarget) ? iTarget : -1;
		}
		else if (Is(i, ";") || Is(i, "{") || Is(i, "}") || Is(i, ",") || Is(i, "return") || Is(i, "?") || Is(i, ":"))
		{
			return -1;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A name's type prefix (pszDest): its lower case letters before its first
// capital, an m or a g (a field's, a global's) and an a (an array's)
// taken off first.
//
//////////////////////////////////////////////////////////////////////////
const char* CIntegerDivisionToFloat::GetPrefix(const char* szName, CChars* pszDest)
{
	size	i;

	if (((szName[0] == 'm') || (szName[0] == 'g')) && (szName[1] >= 'a') && (szName[1] <= 'z'))
	{
		szName++;
	}
	while ((szName[0] == 'a') && (szName[1] >= 'a') && (szName[1] <= 'z'))
	{
		szName++;
	}
	for (i = 0; (szName[i] >= 'a') && (szName[i] <= 'z'); i++)
	{
	}
	if ((szName[i] < 'A') || (szName[i] > 'Z'))
	{
		return pszDest->Text();
	}
	pszDest->Append(szName, i);
	return pszDest->Text();
}

