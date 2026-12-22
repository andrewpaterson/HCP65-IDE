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
#include "TerminatorRoom.h"


//The allocations whose size is their first argument.
static const char* gaszTerminatorRoomAllocations[] = { "malloc", "Malloc", "alloca", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTerminatorRoom::GetName(void)
{
	return "TerminatorRoom";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTerminatorRoom::GetFinds(void)
{
	return "No room for a text's terminator (CWE-170, CWE-131): `#!text malloc(strlen(s))`, `#!text new "
		"char[strlen(s)]`, and `#!text strncpy(d, s, sizeof(d))`, which leaves `#!text d` unterminated when "
		"`#!text s` is as long.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTerminatorRoom::GetDo(void)
{
	return "Allocate `#!text strlen(s) + 1`; use `#!text StrCpySafe`.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CTerminatorRoom::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// An allocation of strlen's length alone, or strncpy given its
// destination's sizeof.
//
//////////////////////////////////////////////////////////////////////////
void CTerminatorRoom::InspectToken(int32 iToken)
{
	int32	iFirst;
	int32	iLast;
	int32	iDestination;
	int32	iDestinationLast;

	if (IsStringInList(Text(iToken), gaszTerminatorRoomAllocations) && IsCall(iToken, Text(iToken)))
	{
		iFirst = FindArgument(iToken + 1, 0, &iLast);
		if ((iFirst >= 0) && IsLengthAlone(iFirst, iLast))
		{
			Report(iToken, "This allocation is the text's length, with no room for its terminator.  Allocate strlen(s) + 1.");
		}
	}
	else if (Is(iToken, "new") && Is(iToken + 1, "char") && Is(iToken + 2, "["))
	{
		iLast = FindClose(iToken + 2) - 1;
		if ((iLast > iToken + 2) && IsLengthAlone(iToken + 3, iLast))
		{
			Report(iToken, "This array is the text's length, with no room for its terminator.  Make it strlen(s) + 1.");
		}
	}
	else if (IsCall(iToken, "strncpy"))
	{
		iDestination = FindArgument(iToken + 1, 0, &iDestinationLast);
		iFirst = FindArgument(iToken + 1, 2, &iLast);
		if ((iDestination >= 0) && (iFirst >= 0) && Is(iFirst, "sizeof") && Is(iFirst + 1, "(") && (FindClose(iFirst + 1) == iLast) && IsSame(iDestination, iDestinationLast, iFirst + 2, iLast - 1))
		{
			Report(iToken, "strncpy given the destination's whole size leaves it unterminated when the text is as long.  Use StrCpySafe, or copy one less and set the last character to 0.");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from iFirst to iLast are strlen(...) or StrLen(...)
// alone.
//
//////////////////////////////////////////////////////////////////////////
bool CTerminatorRoom::IsLengthAlone(int32 iFirst, int32 iLast)
{
	return (Is(iFirst, "strlen") || Is(iFirst, "StrLen")) && Is(iFirst + 1, "(") && (FindClose(iFirst + 1) == iLast);
}

