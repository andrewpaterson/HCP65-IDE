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
#include "SuspiciousMemset.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSuspiciousMemset::GetName(void)
{
	return "SuspiciousMemset";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSuspiciousMemset::GetFinds(void)
{
	return "A `#!text memset` whose size is 0 (and value isn't), or whose value is a `sizeof`: its value and size "
		"swapped.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSuspiciousMemset::GetDo(void)
{
	return "Write `#!text memset(destination, value, size)`.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CSuspiciousMemset::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// A call of memset whose third argument is 0 and second isn't, or whose
// second is a sizeof.
//
//////////////////////////////////////////////////////////////////////////
void CSuspiciousMemset::InspectToken(int32 iToken)
{
	int32	iValue;
	int32	iValueLast;
	int32	iSize;
	int32	iSizeLast;

	if (!IsCall(iToken, "memset"))
	{
		return;
	}
	iValue = FindArgument(iToken + 1, 1, &iValueLast);
	iSize = FindArgument(iToken + 1, 2, &iSizeLast);
	if ((iValue < 0) || (iSize < 0))
	{
		return;
	}
	if (((iSize == iSizeLast) && IsNumber(iSize, "0") && !((iValue == iValueLast) && IsNumber(iValue, "0"))) || Is(iValue, "sizeof"))
	{
		Report(iToken, "This memset's value and size look swapped: it is memset(destination, value, size), and a size of 0 sets nothing.");
	}
}

