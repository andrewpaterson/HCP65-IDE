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
#include "BaseLib/ArrayInt.h"
#include "BaseLib/Chars.h"
#include "RedundantCondition.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantCondition::GetName(void)
{
	return "RedundantCondition";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantCondition::GetFinds(void)
{
	return "An `#!text else if` testing what an if before it in its chain tested (never true there), or an if "
		"straight inside an if of the same condition (always true there).  The condition has no call and no "
		"assignment.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantCondition::GetDo(void)
{
	return "Test what was meant, or drop the test.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CRedundantCondition::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// At an if starting a chain: each else if's condition against the chain's
// before it, and the first statement of its branch against its own.
//
//////////////////////////////////////////////////////////////////////////
void CRedundantCondition::InspectToken(int32 iToken)
{
	CArrayInt	aiConditions;
	int32		iIf;
	int32		iClose;
	int32		iEnd;
	int32		iInner;
	size		i;
	CChars		szMessage;

	if (!Is(iToken, "if") || !Is(iToken + 1, "(") || Is(iToken - 1, "else"))
	{
		return;
	}
	iClose = FindClose(iToken + 1);
	if ((iClose < 0) || !IsStable(iToken + 2, iClose - 1))
	{
		return;
	}

	//The branch's first statement the same if.
	iInner = Is(iClose + 1, "{") ? iClose + 2 : iClose + 1;
	if (Is(iInner, "if") && Is(iInner + 1, "(") && (FindClose(iInner + 1) > 0) && IsSame(iToken + 2, iClose - 1, iInner + 2, FindClose(iInner + 1) - 1))
	{
		Report(iInner, "This if tests what the if round it tested: it is always true here.  Drop the test.");
	}

	aiConditions.Init();
	iIf = iToken;
	for (;;)
	{
		iClose = FindClose(iIf + 1);
		if ((iClose < 0) || !IsStable(iIf + 2, iClose - 1))
		{
			break;
		}
		for (i = 0; i < aiConditions.NumElements(); i += 2)
		{
			if (IsSame(aiConditions.GetValue(i), aiConditions.GetValue(i + 1), iIf + 2, iClose - 1))
			{
				szMessage.Init("This chain's else if (");
				AppendTokens(&szMessage, iIf + 2, iClose - 1);
				szMessage.Append(") tests what an if before it in the chain tested: it is never true there.  Test what was meant.");
				Report(iIf, szMessage.Text());
				szMessage.Kill();
				break;
			}
		}
		aiConditions.Add(iIf + 2);
		aiConditions.Add(iClose - 1);
		iEnd = FindStatementEnd(iClose + 1);
		if ((iEnd < 0) || !Is(iEnd + 1, "else") || !Is(iEnd + 2, "if") || !Is(iEnd + 3, "("))
		{
			break;
		}
		iIf = iEnd + 2;
	}
	aiConditions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the condition's tokens can't change between two tests: no
// call, no assignment, no step.
//
//////////////////////////////////////////////////////////////////////////
bool CRedundantCondition::IsStable(int32 iFirst, int32 iLast)
{
	int32	i;

	for (i = iFirst; i <= iLast; i++)
	{
		if ((Is(i, "(") && (IsName(i - 1) || Is(i - 1, ")") || Is(i - 1, ">"))) || Is(i, "=") || Is(i, "++") || Is(i, "--") || Is(i, "+=") || Is(i, "-="))
		{
			return false;
		}
	}
	return true;
}

