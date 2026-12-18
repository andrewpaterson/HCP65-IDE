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
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "Analysis.h"
#include "CallOutcomes.h"


//////////////////////////////////////////////////////////////////////////
//
// By file, then line, then column.
//
//////////////////////////////////////////////////////////////////////////
static int CompareCallOutcomePlace(const void* pvLeft, const void* pvRight)
{
	SCallOutcomePlace*	psLeft;
	SCallOutcomePlace*	psRight;

	psLeft = (SCallOutcomePlace*)pvLeft;
	psRight = (SCallOutcomePlace*)pvRight;
	if (psLeft->uiFile != psRight->uiFile)
	{
		return (psLeft->uiFile < psRight->uiFile) ? -1 : 1;
	}
	if (psLeft->iLine != psRight->iLine)
	{
		return (psLeft->iLine < psRight->iLine) ? -1 : 1;
	}
	if (psLeft->iColumn != psRight->iColumn)
	{
		return (psLeft->iColumn < psRight->iColumn) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Each body's call statements and the ifs testing a call, counted by the
// called name.
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomes::Init(CCPPIndex* pcIndex)
{
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	size				i;
	size				j;
	int32				iName;
	int32				iArguments;
	ECallOutcome		eOutcome;
	const char*			szName;

	mpcIndex = pcIndex;
	mpcBodies = pcIndex->GetBodies();
	mcCounts.Init();
	masSites.Init();
	masPlaces.Init();
	maiFamilies.Init();
	maiFamilies.GrowToAtLeastNumElements(pcIndex->NumSymbols(), true, 0xFF);
	AddPlaces();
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
				szName = mpcBodies->GetTokenText(psBody, iName);
				AddSite(szName, iArguments, FindFamily(Resolve(psBody, psStatement, iName, szName)), (uint32)i, (uint32)j, eOutcome);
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
	maiFamilies.Kill();
	masPlaces.Kill();
	masSites.Kill();
	mcCounts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomes::AddSite(const char* szName, int32 iArguments, int32 iSymbol, uint32 uiBody, uint32 uiStatement, ECallOutcome eOutcome)
{
	SCallOutcomeCounts*	psCounts;
	SCallOutcomeSite*	psSite;
	CChars				szKey;

	psSite = masSites.Add();
	psSite->szName = szName;
	psSite->iArguments = iArguments;
	psSite->iSymbol = iSymbol;
	psSite->uiBody = uiBody;
	psSite->uiStatement = uiStatement;
	psSite->eOutcome = eOutcome;

	szKey.Init();
	AppendSiteKey(psSite, &szKey);
	psCounts = mcCounts.Get(szKey.Text());
	if (psCounts == NULL)
	{
		psCounts = mcCounts.Put(szKey.Text());
		memset(psCounts, 0, sizeof(SCallOutcomeCounts));
	}
	szKey.Kill();
	psCounts->aiCounts[eOutcome]++;
}


//////////////////////////////////////////////////////////////////////////
//
// Every call's name the index has (a CPPUT_Call usage), sorted by where
// it is, so a statement's are found by its span.
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomes::AddPlaces(void)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SCallOutcomePlace*	psPlace;
	size				i;
	size				j;

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if (psLocation->uiUsage == CPPUT_Call)
			{
				psPlace = masPlaces.Add();
				psPlace->uiFile = psLocation->uiFile;
				psPlace->iLine = psLocation->iLine;
				psPlace->iColumn = psLocation->iColumn;
				psPlace->iSymbol = (int32)i;
			}
		}
	}
	masPlaces.QuickSort(CompareCallOutcomePlace);
}


//////////////////////////////////////////////////////////////////////////
//
// The first place at or after the file, line and column given.
//
//////////////////////////////////////////////////////////////////////////
size CCallOutcomes::FindFirstPlace(uint32 uiFile, int32 iLine, int32 iColumn)
{
	SCallOutcomePlace	sFind;
	size				uiLow;
	size				uiHigh;
	size				uiMiddle;

	sFind.uiFile = uiFile;
	sFind.iLine = iLine;
	sFind.iColumn = iColumn;
	sFind.iSymbol = CALL_OUTCOME_UNRESOLVED;
	uiLow = 0;
	uiHigh = masPlaces.NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = uiLow + (uiHigh - uiLow) / 2;
		if (CompareCallOutcomePlace(masPlaces.Get(uiMiddle), &sFind) < 0)
		{
			uiLow = uiMiddle + 1;
		}
		else
		{
			uiHigh = uiMiddle;
		}
	}
	return uiLow;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol iSymbol's calls are counted as: a virtual function's
// family's (CCPPIndex::FindOverrides) lowest symbol, the same whichever
// of them it is, else iSymbol; found once for each.  One that isn't a
// symbol (CALL_OUTCOME_UNRESOLVED, CALL_OUTCOME_AMBIGUOUS) is as it is.
//
//////////////////////////////////////////////////////////////////////////
int32 CCallOutcomes::FindFamily(int32 iSymbol)
{
	CArrayInt	aiFamily;
	int32		iFamily;
	size		i;

	if ((iSymbol < 0) || ((size)iSymbol >= maiFamilies.NumElements()))
	{
		return iSymbol;
	}
	iFamily = maiFamilies.GetValue((size)iSymbol);
	if (iFamily >= 0)
	{
		return iFamily;
	}
	aiFamily.Init();
	iFamily = iSymbol;
	if (mpcIndex->FindOverrides(mpcIndex->GetSymbol((size)iSymbol), &aiFamily))
	{
		for (i = 0; i < aiFamily.NumElements(); i++)
		{
			if (aiFamily.GetValue(i) < iFamily)
			{
				iFamily = aiFamily.GetValue(i);
			}
		}
	}
	aiFamily.Kill();
	maiFamilies.SetValue((size)iSymbol, iFamily);
	return iFamily;
}


//////////////////////////////////////////////////////////////////////////
//
// The function the statement's call at token iName (named szName)
// resolved to: the index's calls in the statement's span whose function
// has that name.  When there is one for each of the statement's calls of
// the name, the call's is the one in its order (if (a.Read()) b.Read();
// calls two).  Else one function called is the call's, more is
// CALL_OUTCOME_AMBIGUOUS and none CALL_OUTCOME_UNRESOLVED.
//
//////////////////////////////////////////////////////////////////////////
int32 CCallOutcomes::Resolve(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, int32 iName, const char* szName)
{
	SCallOutcomePlace*	psPlace;
	SCallOutcomePlace*	psOther;
	SCallOutcomePlace	sLast;
	size				i;
	size				uiFirst;
	int32				j;
	int32				iCalls;
	int32				iBefore;
	int32				iMatched;
	int32				iSymbol;
	int32				iNth;

	iCalls = 0;
	iBefore = 0;
	for (j = psStatement->iFirst; j < psStatement->iLast; j++)
	{
		if ((StringCompare(mpcBodies->GetTokenText(psBody, j), szName) == 0) && IsText(psBody, j + 1, "("))
		{
			if (j < iName)
			{
				iBefore++;
			}
			iCalls++;
		}
	}

	sLast.uiFile = psBody->uiFile;
	sLast.iLine = psStatement->iLastLine;
	sLast.iColumn = psStatement->iLastColumn;
	uiFirst = FindFirstPlace(psBody->uiFile, psStatement->iLine, psStatement->iColumn);
	iSymbol = CALL_OUTCOME_UNRESOLVED;
	iMatched = 0;
	iNth = -1;
	for (i = uiFirst; i < masPlaces.NumElements(); i++)
	{
		psPlace = masPlaces.Get(i);
		if (CompareCallOutcomePlace(psPlace, &sLast) > 0)
		{
			break;
		}
		if (IsNameOfKey(mpcIndex->GetSymbol(psPlace->iSymbol)->mszKey.Text(), szName))
		{
			if (iMatched == iBefore)
			{
				iNth = (int32)i;
			}
			iMatched++;
			if (iSymbol == CALL_OUTCOME_UNRESOLVED)
			{
				iSymbol = psPlace->iSymbol;
			}
			else if (iSymbol != psPlace->iSymbol)
			{
				iSymbol = CALL_OUTCOME_AMBIGUOUS;
			}
		}
	}

	if ((iSymbol != CALL_OUTCOME_AMBIGUOUS) || (iMatched != iCalls) || (iNth < 0))
	{
		return iSymbol;
	}

	//The call's own, unless another of the name's is at its place (a macro's calls are all at its use) to another function.
	psPlace = masPlaces.Get(iNth);
	for (i = uiFirst; i < masPlaces.NumElements(); i++)
	{
		psOther = masPlaces.Get(i);
		if (CompareCallOutcomePlace(psOther, &sLast) > 0)
		{
			break;
		}
		if ((CompareCallOutcomePlace(psOther, psPlace) == 0) && (psOther->iSymbol != psPlace->iSymbol) && IsNameOfKey(mpcIndex->GetSymbol(psOther->iSymbol)->mszKey.Text(), szName))
		{
			return CALL_OUTCOME_AMBIGUOUS;
		}
	}
	return psPlace->iSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function's key, C::F(int) or C<T>::F<U>(T), names szName:
// what is between its last :: before the ( and the ( or <.
//
//////////////////////////////////////////////////////////////////////////
bool CCallOutcomes::IsNameOfKey(const char* szKey, const char* szName)
{
	const char*	szOpen;
	const char*	szStart;
	const char*	sz;
	size		uiLength;

	szOpen = strchr(szKey, '(');
	if (szOpen == NULL)
	{
		return false;
	}
	szStart = szKey;
	for (sz = szKey; sz + 1 < szOpen; sz++)
	{
		if ((sz[0] == ':') && (sz[1] == ':'))
		{
			szStart = sz + 2;
		}
	}
	uiLength = strlen(szName);
	if (strncmp(szStart, szName, uiLength) != 0)
	{
		return false;
	}
	return (szStart[uiLength] == '(') || (szStart[uiLength] == '<');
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
	AppendSiteKey(psSite, &szKey);
	psCounts = mcCounts.Get(szKey.Text());
	szKey.Kill();
	return psCounts;
}


//////////////////////////////////////////////////////////////////////////
//
// What a site's call is counted by: the function it resolved to (its
// key, C::F(int)), else its name and argument count (F/1), so a call the
// index didn't resolve (a macro's body, a template's, the C library's)
// still counts with the others of its name.  The two never meet: a
// function's key has its parameters' (.
//
//////////////////////////////////////////////////////////////////////////
void CCallOutcomes::AppendSiteKey(SCallOutcomeSite* psSite, CChars* pszDest)
{
	if (psSite->iSymbol >= 0)
	{
		pszDest->Append(mpcIndex->GetSymbol(psSite->iSymbol)->mszKey.Text());
	}
	else
	{
		AppendKey(psSite->szName, psSite->iArguments, pszDest);
	}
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
	szText = pcBodies->GetTokenText(psBody, *piName);
	if (IsCPPKeyword(szText, strlen(szText), false))
	{
		//return (x), sizeof(x), while (F(x));: a keyword and its brackets, not a call.
		*piName = -1;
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
	cOutcomes.Init(pcAnalysis->GetIndex());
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
