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
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextNavigation.h"
#include "BaseLib/Chars.h"
#include "Analysis.h"
#include "CallOutcomes.h"


//////////////////////////////////////////////////////////////////////////
//
// Each body's call statements and the ifs testing a call, counted by the
// called name.
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomes::Init(CCPPIndexBodies* pcBodies)
{
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	size				i;
	size				j;
	int32				iName;
	int32				iArguments;
	ECallOutcome		eOutcome;

	mpcBodies = pcBodies;
	mcCounts.Init();
	masSites.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		for (j = 0; j < psBody->masStatements.NumElements(); j++)
		{
			psStatement = psBody->masStatements.Get(j);
			iName = FindDiscarded(mpcBodies, psBody, psStatement, &iArguments);
			eOutcome = CO_Ignored;
			if (iName < 0)
			{
				iName = FindTested(psBody, psStatement, &eOutcome, &iArguments);
			}
			if (iName >= 0)
			{
				AddSite(mpcBodies->GetTokenText(psBody, iName), iArguments, (uint32)i, (uint32)j, eOutcome);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomes::Kill(void)
{
	masSites.Kill();
	mcCounts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomes::AddSite(const char* szName, int32 iArguments, uint32 uiBody, uint32 uiStatement, ECallOutcome eOutcome)
{
	SCallOutcomeCounts*	psCounts;
	SCallOutcomeSite*	psSite;
	CChars				szKey;

	szKey.Init();
	AppendKey(szName, iArguments, &szKey);
	psCounts = mcCounts.Get(szKey.Text());
	if (psCounts == NULL)
	{
		psCounts = mcCounts.Put(szKey.Text());
		memset(psCounts, 0, sizeof(SCallOutcomeCounts));
	}
	szKey.Kill();
	psCounts->aiCounts[eOutcome]++;

	psSite = masSites.Add();
	psSite->szName = szName;
	psSite->iArguments = iArguments;
	psSite->uiBody = uiBody;
	psSite->uiStatement = uiStatement;
	psSite->eOutcome = eOutcome;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCallOutcomeCounts* CCallOutcomes::GetCounts(SCallOutcomeSite* psSite)
{
	SCallOutcomeCounts*	psCounts;
	CChars				szKey;

	szKey.Init();
	AppendKey(psSite->szName, psSite->iArguments, &szKey);
	psCounts = mcCounts.Get(szKey.Text());
	szKey.Kill();
	return psCounts;
}


//////////////////////////////////////////////////////////////////////////
//
// A name and its call's argument count, as the counts are kept: F/2.
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomes::AppendKey(const char* szName, int32 iArguments, CChars* pszDest)
{
	pszDest->Append(szName)->Append('/')->Append(iArguments);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCallOutcomes::NumSites(void) const
{
	return masSites.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCallOutcomeSite* CCallOutcomes::GetSite(size uiIndex)
{
	return masSites.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The calls of a name whose result an if tests.
//
//////////////////////////////////////////////////////////////////////////
int32 CCallOutcomes::CountTested(SCallOutcomeCounts* psCounts)
{
	return psCounts->aiCounts[CO_FailedFalse] + psCounts->aiCounts[CO_FailedTrue] + psCounts->aiCounts[CO_FailedOther] + psCounts->aiCounts[CO_Tested];
}


//////////////////////////////////////////////////////////////////////////
//
// A call from iFirst: names joined by ., -> or ::, the last followed by
// (.  Its ) before iEnd, or -1; piName is the last name's token and
// piArguments how many arguments it is given.
//
//////////////////////////////////////////////////////////////////////////
int32 CCallOutcomes::ParseCall(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, int32 iFirst, int32 iEnd, int32* piName, int32* piArguments)
{
	int32		j;
	int32		iDepth;
	int32		iArguments;
	const char*	szText;
	bool		bName;

	bName = false;
	*piName = -1;
	for (j = iFirst; j < iEnd; j++)
	{
		szText = pcBodies->GetTokenText(psBody, j);
		if (!bName && CTextNavigation::IsWordChar(szText[0]) && !((szText[0] >= '0') && (szText[0] <= '9')))
		{
			bName = true;
			*piName = j;
		}
		else if (bName && ((StringCompare(szText, ".") == 0) || (StringCompare(szText, "->") == 0) || (StringCompare(szText, "::") == 0)))
		{
			bName = false;
		}
		else
		{
			break;
		}
	}
	if (!bName || (j >= iEnd) || (StringCompare(pcBodies->GetTokenText(psBody, j), "(") != 0))
	{
		return -1;
	}
	iDepth = 0;
	iArguments = (StringCompare(pcBodies->GetTokenText(psBody, j + 1), ")") == 0) ? 0 : 1;
	for (; j < iEnd; j++)
	{
		szText = pcBodies->GetTokenText(psBody, j);
		if ((StringCompare(szText, "(") == 0) || (StringCompare(szText, "[") == 0) || (StringCompare(szText, "{") == 0))
		{
			iDepth++;
		}
		else if ((StringCompare(szText, ")") == 0) || (StringCompare(szText, "]") == 0) || (StringCompare(szText, "}") == 0))
		{
			iDepth--;
			if (iDepth == 0)
			{
				if (piArguments)
				{
					*piArguments = iArguments;
				}
				return j;
			}
		}
		else if ((iDepth == 1) && (StringCompare(szText, ",") == 0))
		{
			iArguments++;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The name of the call that is the whole statement, or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CCallOutcomes::FindDiscarded(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, int32* piArguments)
{
	int32	iName;

	if ((psStatement->iLast - psStatement->iFirst < 3) || (StringCompare(pcBodies->GetTokenText(psBody, psStatement->iLast), ";") != 0))
	{
		return -1;
	}
	if (ParseCall(pcBodies, psBody, psStatement->iFirst, psStatement->iLast, &iName, piArguments) != psStatement->iLast - 1)
	{
		return -1;
	}
	return iName;
}


//////////////////////////////////////////////////////////////////////////
//
// An if whose condition is a call or its !: the call's name, or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CCallOutcomes::FindTested(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, ECallOutcome* peOutcome, int32* piArguments)
{
	int32	iFirst;
	int32	iClose;
	int32	iName;
	bool	bNot;

	iFirst = psStatement->iFirst;
	if ((psStatement->iLast - iFirst < 5) || !IsText(psBody, iFirst, "if") || !IsText(psBody, iFirst + 1, "("))
	{
		return -1;
	}
	iFirst += 2;
	bNot = IsText(psBody, iFirst, "!");
	if (bNot)
	{
		iFirst++;
	}
	iClose = ParseCall(mpcBodies, psBody, iFirst, psStatement->iLast, &iName, piArguments);
	if ((iClose < 0) || !IsText(psBody, iClose + 1, ")"))
	{
		return -1;
	}
	*peOutcome = bNot ? FailedOutcome(psBody, iClose + 2, psStatement->iLast) : CO_Tested;
	return iName;
}


//////////////////////////////////////////////////////////////////////////
//
// What an if (!F(...)) does when F failed, its statement from iThen:
// return false or true, or a block ending in one.
//
//////////////////////////////////////////////////////////////////////////
ECallOutcome CCallOutcomes::FailedOutcome(SCPPIndexBody* psBody, int32 iThen, int32 iEnd)
{
	int32	iReturn;
	int32	iDepth;
	int32	j;

	iReturn = -1;
	if (IsText(psBody, iThen, "return"))
	{
		iReturn = iThen;
	}
	else if (IsText(psBody, iThen, "{"))
	{
		iDepth = 0;
		for (j = iThen; j <= iEnd; j++)
		{
			if (IsText(psBody, j, "{"))
			{
				iDepth++;
			}
			else if (IsText(psBody, j, "}"))
			{
				iDepth--;
				if (iDepth == 0)
				{
					break;
				}
			}
		}
		if ((j <= iEnd) && (j - 3 > iThen) && IsText(psBody, j - 3, "return"))
		{
			iReturn = j - 3;
		}
	}
	if ((iReturn < 0) || !IsText(psBody, iReturn + 2, ";"))
	{
		return CO_FailedOther;
	}
	if (IsText(psBody, iReturn + 1, "false"))
	{
		return CO_FailedFalse;
	}
	if (IsText(psBody, iReturn + 1, "true"))
	{
		return CO_FailedTrue;
	}
	return CO_FailedOther;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCallOutcomes::IsText(SCPPIndexBody* psBody, int32 iToken, const char* szText)
{
	if ((iToken < 0) || ((size)iToken >= psBody->maiTokens.NumElements()))
	{
		return false;
	}
	return StringCompare(mpcBodies->GetTokenText(psBody, iToken), szText) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CCallOutcomeInspection::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each call breaking its name's rule, in the code analysed.
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomeInspection::Inspect(CAnalysis* pcAnalysis)
{
	CCallOutcomes		cOutcomes;
	CCPPIndexBodies*	pcBodies;
	SCallOutcomeSite*	psSite;
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	const char*			szFileName;
	CChars				szMessage;
	size				i;
	int32				iRule;
	int32				iOf;
	ECallOutcome		eBreaking;

	pcBodies = pcAnalysis->GetIndex()->GetBodies();
	cOutcomes.Init(pcBodies);
	eBreaking = GetBreaking();
	for (i = 0; i < cOutcomes.NumSites(); i++)
	{
		psSite = cOutcomes.GetSite(i);
		if ((psSite->eOutcome != eBreaking) || !IsRule(cOutcomes.GetCounts(psSite), &iRule, &iOf))
		{
			continue;
		}
		psBody = pcBodies->GetBody(psSite->uiBody);
		szFileName = pcAnalysis->GetIndex()->GetFileName(psBody->uiFile);
		if ((szFileName == NULL) || !pcAnalysis->IsAnalysedCode(szFileName))
		{
			continue;
		}
		psStatement = psBody->masStatements.Get(psSite->uiStatement);
		szMessage.Init();
		AppendMessage(psSite->szName, iRule, iOf, &szMessage);
		pcAnalysis->AddFinding(this, szFileName, psStatement->iLine, psStatement->iColumn, szMessage.Text());
		szMessage.Kill();
	}
	cOutcomes.Kill();
}
