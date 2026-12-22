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
#include "AssignmentInCondition.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CAssignmentInCondition::GetName(void)
{
	return "AssignmentInCondition";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CAssignmentInCondition::GetFinds(void)
{
	return "An if's or while's condition that assigns at its top (`#!text if (a = b)`).  Not an assignment inside "
		"the condition's own parentheses (`#!text while ((c = Next()) != 0)`), the idiom.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CAssignmentInCondition::GetDo(void)
{
	return "Write `==`, or assign before the if.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CAssignmentInCondition::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// An = directly inside an if's or while's parentheses.
//
//////////////////////////////////////////////////////////////////////////
void CAssignmentInCondition::InspectToken(int32 iToken)
{
	int32	i;
	int32	iClose;
	CChars	szMessage;

	if (!(Is(iToken, "if") || Is(iToken, "while")) || !Is(iToken + 1, "("))
	{
		return;
	}
	iClose = FindClose(iToken + 1);
	for (i = iToken + 2; (i > 0) && (i < iClose); i++)
	{
		if (Is(i, "(") || Is(i, "[") || Is(i, "{"))
		{
			i = FindClose(i);
		}
		else if (Is(i, "="))
		{
			szMessage.Init("This ");
			szMessage.Append(Text(iToken));
			szMessage.Append("'s condition assigns (=), where == compares.  Write ==, or assign before the ");
			szMessage.Append(Text(iToken));
			szMessage.Append(".");
			Report(iToken, szMessage.Text());
			szMessage.Kill();
			return;
		}
	}
}

