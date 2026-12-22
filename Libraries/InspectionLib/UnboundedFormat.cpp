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
#include "UnboundedFormat.h"


//The calls with no bound, and what to use instead.
static const char* gaszUnboundedFormatCalls[] = { "sprintf", "vsprintf", "strcpy", "strcat", "gets", "wcscpy", "wcscat", NULL };
static const char* gaszUnboundedFormatInstead[] = { "snprintf with the buffer's size, or a CChars", "vsnprintf with the buffer's size", "StrCpySafe, or a CChars", "StrCatSafe, or a CChars", "fgets with the buffer's size", "wcsncpy with the buffer's size", "wcsncat with the room left", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnboundedFormat::GetName(void)
{
	return "UnboundedFormat";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnboundedFormat::GetFinds(void)
{
	return "A call writing into a buffer with no bound on its size: `#!text sprintf`, `#!text vsprintf`, `#!text "
		"strcpy`, `#!text strcat`, `#!text gets` (and `#!text wcscpy`, `#!text wcscat`).  Not a copy of a string "
		"literal, nor a literal format with no `%s`.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnboundedFormat::GetDo(void)
{
	return "Use the bounded call the finding names, or a [`CChars`].";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnboundedFormat::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// A call of the list's.
//
//////////////////////////////////////////////////////////////////////////
void CUnboundedFormat::InspectToken(int32 iToken)
{
	size	uiCall;
	CChars	szMessage;

	uiCall = FindStringInList(Text(iToken), gaszUnboundedFormatCalls);
	if ((uiCall == ARRAY_ELEMENT_NOT_FOUND) || !IsCall(iToken, Text(iToken)) || IsBounded(iToken))
	{
		return;
	}
	szMessage.Init();
	szMessage.Append(Text(iToken));
	szMessage.Append(" writes with no bound on its destination's size: a longer text overruns it.  Use ");
	szMessage.Append(gaszUnboundedFormatInstead[uiCall]);
	szMessage.Append(".");
	Report(iToken, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what the call writes is bounded by what it is given: a copy of
// a string literal (strcpy(sz, "...")), or a format that is a literal
// with no %s (only numbers and fixed text).
//
//////////////////////////////////////////////////////////////////////////
bool CUnboundedFormat::IsBounded(int32 iCall)
{
	int32		iFirst;
	int32		iLast;
	const char*	szText;
	size		i;

	iFirst = FindArgument(iCall + 1, 1, &iLast);
	if ((iFirst < 0) || (iFirst != iLast) || !IsString(iFirst))
	{
		return false;
	}
	if (!(Is(iCall, "sprintf") || Is(iCall, "vsprintf")))
	{
		return true;
	}
	szText = Text(iFirst);
	for (i = 0; szText[i] != '\0'; i++)
	{
		if (szText[i] == '%')
		{
			for (i++; (szText[i] != '\0') && (strchr("-+ #0123456789.*lhzjt", szText[i]) != NULL); i++)
			{
			}
			if ((szText[i] == 's') || (szText[i] == 'S'))
			{
				return false;
			}
		}
	}
	return true;
}
