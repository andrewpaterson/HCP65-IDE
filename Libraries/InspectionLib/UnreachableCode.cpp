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
#include "BaseLib/TextNavigation.h"
#include "Analysis.h"
#include "UnreachableCode.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnreachableCode::GetName(void)
{
	return "UnreachableCode";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnreachableCode::GetFinds(void)
{
	return "A statement after a `return`, `break`, `continue`, `goto` or `throw` in the same block.  Not one a "
		"`case`, `default` or label starts, nor one after a jump inside an `#if`.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnreachableCode::GetDo(void)
{
	return "Delete it, or move it before the jump.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnreachableCode::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each jump with a statement after it in its block that no label starts.
//
//////////////////////////////////////////////////////////////////////////
void CUnreachableCode::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexBodies*	pcBodies;
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	SCPPIndexStatement*	psNext;
	size				i;
	size				j;
	size				k;
	const char*			szFileName;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	pcBodies = pcIndex->GetBodies();
	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		szFileName = pcIndex->GetFileName(psBody->uiFile);
		if (!pcAnalysis->IsAnalysed(szFileName))
		{
			continue;
		}
		for (j = 0; j < psBody->masStatements.NumElements(); j++)
		{
			psStatement = psBody->masStatements.Get(j);
			if (!IsJump(pcBodies, psBody, psStatement))
			{
				continue;
			}
			psNext = NULL;
			for (k = j + 1; k < psBody->masStatements.NumElements(); k++)
			{
				if ((psBody->masStatements.Get(k)->iBlock == psStatement->iBlock) && (psBody->masStatements.Get(k)->iFirst > psStatement->iLast))
				{
					psNext = psBody->masStatements.Get(k);
					break;
				}
			}
			if ((psNext == NULL) || IsReachable(pcBodies, psBody, psNext) || CAnalysis::IsConditional(szFileName, psStatement->iLine, psStatement->iLastLine))
			{
				continue;
			}
			szMessage.Init();
			szMessage.Append("This statement can't be reached: the ");
			szMessage.Append(pcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst)));
			szMessage.Append(" before it (line ");
			szMessage.Append(psStatement->iLine + 1);
			szMessage.Append(") leaves the block.  Delete it, or move it before the ");
			szMessage.Append(pcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst)));
			szMessage.Append(".");
			pcAnalysis->AddFinding(this, szFileName, psNext->iLine, psNext->iColumn, szMessage.Text());
			szMessage.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psStatement is a return, break, continue, goto or throw.
//
//////////////////////////////////////////////////////////////////////////
bool CUnreachableCode::IsJump(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	static const char*	aszJumps[] = { "return", "break", "continue", "goto", "throw", NULL };
	const char*			szFirst;

	szFirst = pcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst));
	return IsStringInList(szFirst, aszJumps);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a jump may reach psStatement: a case, default or label starts
// it.  An empty statement is nothing to report.
//
//////////////////////////////////////////////////////////////////////////
bool CUnreachableCode::IsReachable(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	const char*	szFirst;
	const char*	szSecond;

	szFirst = pcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst));
	if ((StringCompare(szFirst, "case") == 0) || (StringCompare(szFirst, "default") == 0) || (StringCompare(szFirst, ";") == 0))
	{
		return true;
	}
	if ((psStatement->iFirst + 1 < (int32)psBody->maiTokens.NumElements()) && CTextNavigation::IsWordChar(szFirst[0]))
	{
		szSecond = pcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst + 1));
		if (StringCompare(szSecond, ":") == 0)
		{
			return true;
		}
	}
	return false;
}
