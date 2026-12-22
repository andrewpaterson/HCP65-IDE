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
#include "Analysis.h"
#include "LongFunction.h"


//The tokens that branch: each is a way through the body more.
static const char* gaszLongFunctionBranches[] = { "if", "for", "while", "case", "&&", "||", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLongFunction::GetName(void)
{
	return "LongFunction";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLongFunction::GetFinds(void)
{
	return "A function of more than 150 lines between its braces: a reader holds all of it at once, and a change to "
		"it is a change to every job it does.  Not a table: a body with fewer branches (`if`, `for`, `while`, "
		"`case`, `&&`, `||`) than one for each ten lines is mostly rows of data.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLongFunction::GetDo(void)
{
	return "Split it into functions named for its steps (Extract Method).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CLongFunction::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each analysed body over LONG_FUNCTION_MOST_LINES lines that isn't a
// table, at its definition.
//
//////////////////////////////////////////////////////////////////////////
void CLongFunction::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexBodies*	pcBodies;
	SCPPIndexBody*		psBody;
	size				i;
	int32				iLines;
	int32				iBranches;
	CChars				szMessage;

	pcBodies = pcAnalysis->GetIndex()->GetBodies();
	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		if (!pcAnalysis->IsAnalysedBody(psBody))
		{
			continue;
		}
		iLines = CountLines(psBody);
		if (iLines <= LONG_FUNCTION_MOST_LINES)
		{
			continue;
		}
		iBranches = CountBranches(pcBodies, psBody);
		if (iBranches * LONG_FUNCTION_LINES_A_BRANCH < iLines)
		{
			continue;
		}
		szMessage.Init(psBody->szName.Text());
		szMessage.Append(" is ");
		szMessage.Append(iLines);
		szMessage.Append(" lines long, with ");
		szMessage.Append(iBranches);
		szMessage.Append(" branches: a reader holds all of it at once.  Split it into functions named for its steps (Extract Method).");
		pcAnalysis->AddBodyFinding(this, psBody, psBody->iLine, psBody->iColumn, szMessage.Text());
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lines between a body's braces, as its last statement's last line
// less its definition's line: the { on the line after the definition's
// and the } on the line after the last statement's.  0 for a body of no
// statements.
//
//////////////////////////////////////////////////////////////////////////
int32 CLongFunction::CountLines(SCPPIndexBody* psBody)
{
	int32	iLast;

	iLast = CAnalysis::GetLastStatementLine(psBody);
	return (iLast > psBody->iLine) ? iLast - psBody->iLine : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A body's branches: its if, for, while, case, && and || tokens.
//
//////////////////////////////////////////////////////////////////////////
int32 CLongFunction::CountBranches(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody)
{
	size		i;
	int32		iBranches;
	int32		iToken;

	iBranches = 0;
	for (i = 0; i < psBody->maiTokens.NumElements(); i++)
	{
		iToken = psBody->maiTokens.GetValue(i);
		if ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed)
		{
			continue;
		}
		if (IsStringInList(pcBodies->GetText(iToken), gaszLongFunctionBranches))
		{
			iBranches++;
		}
	}
	return iBranches;
}
