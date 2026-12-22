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
#include "SizeofPointer.h"


//The memory calls: destination first, size last.
static const char* gaszSizeofPointerCalls[] = { "memset", "memcpy", "memmove", "memcmp", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSizeofPointer::GetName(void)
{
	return "SizeofPointer";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSizeofPointer::GetFinds(void)
{
	return "`#!text memset`, `#!text memcpy`, `#!text memmove` or `#!text memcmp` given its destination's `sizeof` "
		"where the destination is a pointer by the house's prefix (`#!text p...`): the pointer's size, not what "
		"it points at.  An array's `sizeof` isn't reported.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSizeofPointer::GetDo(void)
{
	return "Write `#!text sizeof(*p)`, or the count's size.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CSizeofPointer::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// A memory call whose size is sizeof(d), d its destination and a pointer.
//
//////////////////////////////////////////////////////////////////////////
void CSizeofPointer::InspectToken(int32 iToken)
{
	int32	iDestination;
	int32	iDestinationLast;
	int32	iSize;
	int32	iSizeLast;
	CChars	szMessage;

	if (!IsStringInList(Text(iToken), gaszSizeofPointerCalls) || !IsCall(iToken, Text(iToken)))
	{
		return;
	}
	iDestination = FindArgument(iToken + 1, 0, &iDestinationLast);
	iSize = FindArgument(iToken + 1, 2, &iSizeLast);
	if ((iDestination < 0) || (iSize < 0) || (iDestination != iDestinationLast) || !IsPointerName(iDestination))
	{
		return;
	}
	if (Is(iSize, "sizeof") && Is(iSize + 1, "(") && (FindClose(iSize + 1) == iSizeLast) && (iSizeLast == iSize + 3) && IsSame(iSize + 2, iSize + 2, iDestination, iDestination))
	{
		szMessage.Init("sizeof(");
		szMessage.Append(Text(iDestination));
		szMessage.Append(") is the pointer's size, not what it points at.  Write sizeof(*");
		szMessage.Append(Text(iDestination));
		szMessage.Append(") or the count's size.");
		Report(iToken, szMessage.Text());
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token is a local named as a pointer by the house's
// prefixes: p, then lower case letters or none, then a capital.
//
//////////////////////////////////////////////////////////////////////////
bool CSizeofPointer::IsPointerName(int32 iToken)
{
	const char*	szText;
	size		i;

	if (!IsLocal(iToken))
	{
		return false;
	}
	szText = Text(iToken);
	if (szText[0] != 'p')
	{
		return false;
	}
	for (i = 1; (szText[i] >= 'a') && (szText[i] <= 'z'); i++)
	{
	}
	return (szText[i] >= 'A') && (szText[i] <= 'Z');
}

