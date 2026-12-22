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
#include "BaseLib/StringHelper.h"
#include "AllocationSizeArithmetic.h"


//The allocations, and which argument is the size.
static const char* gaszAllocationSizeArithmeticCalls[] = { "malloc", "Malloc", "realloc", "Realloc", NULL };
static const int32 gaiAllocationSizeArithmeticArguments[] = { 0, 0, 1, 1 };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CAllocationSizeArithmetic::GetName(void)
{
	return "AllocationSizeArithmetic";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CAllocationSizeArithmetic::GetFinds(void)
{
	return "An allocation (`#!text malloc`, `#!text realloc`, BaseLib's) whose size multiplies two values or more "
		"that aren't constants (a literal, a `sizeof`, a capitals name), none of them in an if's, while's or "
		"assert's condition in the function: a large count wraps to a small buffer.  A count times a `sizeof` "
		"isn't reported.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CAllocationSizeArithmetic::GetDo(void)
{
	return "Test the product against the largest size first.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CAllocationSizeArithmetic::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// An allocation's size argument that is a product of two factors or more
// that aren't constants, none of them tested in the function.
//
//////////////////////////////////////////////////////////////////////////
void CAllocationSizeArithmetic::InspectToken(int32 iToken)
{
	size	uiCall;
	int32	iFirst;
	int32	iLast;
	int32	i;
	int32	iFactor;
	int32	iVariables;
	bool	bTested;

	uiCall = FindStringInList(Text(iToken), gaszAllocationSizeArithmeticCalls);
	if ((uiCall == ARRAY_ELEMENT_NOT_FOUND) || !IsCall(iToken, Text(iToken)))
	{
		return;
	}
	iFirst = FindArgument(iToken + 1, gaiAllocationSizeArithmeticArguments[uiCall], &iLast);
	if (iFirst < 0)
	{
		return;
	}
	iVariables = 0;
	bTested = false;
	iFactor = iFirst;
	for (i = iFirst; i <= iLast + 1; i++)
	{
		if ((i <= iLast) && (Is(i, "(") || Is(i, "[")))
		{
			i = FindClose(i);
			continue;
		}
		if ((i > iLast) || (Is(i, "*") && (GetRank(i) > 0)))
		{
			if (!IsConstant(iFactor, i - 1))
			{
				iVariables++;
				bTested = bTested || IsTested(iFactor, i - 1);
			}
			iFactor = i + 1;
		}
		else if (GetRank(i) > 0)
		{
			return;
		}
	}
	if ((iVariables >= 2) && !bTested)
	{
		Report(iToken, "This allocation's size multiplies values that aren't constants, and nothing here tests that the product fits: a large count wraps to a small buffer.  Test it against SIZE_MAX / the other first.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the factor from iFirst to iLast is a constant: a literal, a
// sizeof, or a name written in capitals (a macro or a constant).
//
//////////////////////////////////////////////////////////////////////////
bool CAllocationSizeArithmetic::IsConstant(int32 iFirst, int32 iLast)
{
	const char*	szText;
	size		i;

	iFirst = SkipCasts(iFirst);
	if (Is(iFirst, "sizeof") || ((iFirst == iLast) && IsLiteral(iFirst)))
	{
		return true;
	}
	if ((iFirst != iLast) || IsLocal(iFirst))
	{
		return false;
	}
	szText = Text(iFirst);
	for (i = 0; szText[i] != '\0'; i++)
	{
		if ((szText[i] >= 'a') && (szText[i] <= 'z'))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a factor's name is in an if's or a while's condition, or an
// assert's, anywhere in the body: a test that may bound it.
//
//////////////////////////////////////////////////////////////////////////
bool CAllocationSizeArithmetic::IsTested(int32 iFirst, int32 iLast)
{
	int32	i;
	int32	j;
	int32	iClose;

	for (i = 0; i < miTokens; i++)
	{
		if ((Is(i, "if") || Is(i, "while") || Is(i, "assert")) && Is(i + 1, "("))
		{
			iClose = FindClose(i + 1);
			for (j = i + 2; (j > 0) && (j < iClose); j++)
			{
				if (IsSame(j, j + iLast - iFirst, iFirst, iLast))
				{
					return true;
				}
			}
		}
	}
	return false;
}

