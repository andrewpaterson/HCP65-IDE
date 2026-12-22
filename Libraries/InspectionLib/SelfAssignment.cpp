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
#include "SelfAssignment.h"


//What may come before an assignment statement's left side.
static const char* gaszSelfAssignmentBefore[] = { ";", "{", "}", ")", ",", "(", "else", "do", ":", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSelfAssignment::GetName(void)
{
	return "SelfAssignment";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSelfAssignment::GetFinds(void)
{
	return "A variable assigned to itself, alone in its statement (`#!text w = w;`).  Not one whose side calls.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSelfAssignment::GetDo(void)
{
	return "Assign what was meant, or delete the statement.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CSelfAssignment::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// An = whose two sides are the same tokens, alone in its statement.
//
//////////////////////////////////////////////////////////////////////////
void CSelfAssignment::InspectToken(int32 iToken)
{
	int32	iLeft;
	int32	iRight;
	CChars	szMessage;

	if (!Is(iToken, "=") || !IsOperandEnd(iToken - 1))
	{
		return;
	}
	if (!FindOperands(iToken, &iLeft, &iRight) || ((iLeft > 0) && !IsStringInList(Text(iLeft - 1), gaszSelfAssignmentBefore)) || !(Is(iRight + 1, ";") || Is(iRight + 1, ",") || Is(iRight + 1, ")")))
	{
		return;
	}
	if (!IsSame(iLeft, iToken - 1, iToken + 1, iRight) || Mentions(iLeft, iToken - 1, "("))
	{
		return;
	}
	szMessage.Init();
	AppendTokens(&szMessage, iLeft, iToken - 1);
	szMessage.Append(" is assigned to itself.  Assign what was meant, or delete the statement.");
	Report(iToken, szMessage.Text());
	szMessage.Kill();
}

