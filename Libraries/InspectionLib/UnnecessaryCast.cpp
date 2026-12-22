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
#include "UnnecessaryCast.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnnecessaryCast::GetName(void)
{
	return "UnnecessaryCast";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnnecessaryCast::GetFinds(void)
{
	return "A cast to the type a cast straight after it gives (`#!text (int)(int)l`), or to `bool` of a comparison "
		"or a logical expression.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnnecessaryCast::GetDo(void)
{
	return "Drop the cast.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnnecessaryCast::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// A C cast followed by the same cast, or a cast to bool of a parenthesised
// comparison.
//
//////////////////////////////////////////////////////////////////////////
void CUnnecessaryCast::InspectToken(int32 iToken)
{
	int32	iClose;
	int32	iNextClose;
	CChars	szMessage;

	if (!Is(iToken, "(") || IsCastClose(iToken - 1))
	{
		return;
	}
	iClose = FindClose(iToken);
	if ((iClose < 0) || !IsCastClose(iClose))
	{
		return;
	}
	if (Is(iClose + 1, "("))
	{
		iNextClose = FindClose(iClose + 1);
		if ((iNextClose > 0) && IsCastClose(iNextClose) && IsSame(iToken + 1, iClose - 1, iClose + 2, iNextClose - 1))
		{
			szMessage.Init("This casts to ");
			AppendTokens(&szMessage, iToken + 1, iClose - 1);
			szMessage.Append(" what a cast to it straight after already made one.  Drop one cast.");
			Report(iToken, szMessage.Text());
			szMessage.Kill();
			return;
		}
	}
	if ((iClose == iToken + 2) && Is(iToken + 1, "bool") && IsBoolExpression(iClose + 1))
	{
		Report(iToken, "This casts to bool a comparison or a logical expression, which is a bool already.  Drop the cast.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the operand at iOpen is a parenthesised comparison or logical
// expression: one of == != < > <= >= && || at its top, or a ! starting it.
//
//////////////////////////////////////////////////////////////////////////
bool CUnnecessaryCast::IsBoolExpression(int32 iOpen)
{
	int32	i;
	int32	iClose;
	int32	iRank;

	if (!Is(iOpen, "("))
	{
		return false;
	}
	iClose = FindClose(iOpen);
	if (iClose < 0)
	{
		return false;
	}
	if (Is(iOpen + 1, "!") && (FindOperandEnd(iOpen + 1) == iClose - 1))
	{
		return true;
	}
	for (i = iOpen + 1; i < iClose; i++)
	{
		if (Is(i, "(") || Is(i, "["))
		{
			i = FindClose(i);
			if (i < 0)
			{
				return false;
			}
			continue;
		}
		iRank = GetRank(i);
		if (iRank == 1)
		{
			return false;
		}
		if ((iRank == 2) || (iRank == 3) || (iRank == 7) || ((iRank == 8) && !Is(i, "<<") && !Is(i, ">>")))
		{
			return true;
		}
	}
	return false;
}

