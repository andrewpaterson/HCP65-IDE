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
#include "RedundantExpression.h"


//The operators whose two same operands give one value.
static const char* gaszRedundantExpressionOperators[] = { "==", "!=", "&&", "||", "-", "/", "%", "^", "<", ">", "<=", ">=", "&", "|", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantExpression::GetName(void)
{
	return "RedundantExpression";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantExpression::GetFinds(void)
{
	return "A binary operator with the same operand each side (`#!text a || a`, `#!text a - a`, `#!text a < a`): "
		"always one value.  Not an operand that calls, a literal alone, one a tighter operator beside it takes, "
		"nor `#!text x != x` or `#!text x == x`, the test for a NaN.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantExpression::GetDo(void)
{
	return "Write the other operand meant, or the value.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CRedundantExpression::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// A binary operator of the list with the same tokens each side.
//
//////////////////////////////////////////////////////////////////////////
void CRedundantExpression::InspectToken(int32 iToken)
{
	int32	iRank;
	int32	iLeft;
	int32	iRight;
	CChars	szMessage;

	iRank = GetRank(iToken);
	if ((iRank == 0) || !IsStringInList(Text(iToken), gaszRedundantExpressionOperators))
	{
		return;
	}
	if (!FindOperands(iToken, &iLeft, &iRight) || (GetRank(iLeft - 1) >= iRank) || (GetRank(iRight + 1) > iRank))
	{
		return;
	}
	if (!IsSame(iLeft, iToken - 1, iToken + 1, iRight) || Mentions(iLeft, iToken - 1, "(") || ((iLeft == iToken - 1) && IsLiteral(iLeft)))
	{
		return;
	}

	//x != x and x == x are the test for a NaN.
	if ((iLeft == iToken - 1) && (Is(iToken, "==") || Is(iToken, "!=")))
	{
		return;
	}
	szMessage.Init();
	AppendTokens(&szMessage, iLeft, iRight);
	szMessage.Append(" has the same operand each side of its ");
	szMessage.Append(Text(iToken));
	szMessage.Append(", so is always one value.  Write the other operand meant, or the value.");
	Report(iToken, szMessage.Text());
	szMessage.Kill();
}

