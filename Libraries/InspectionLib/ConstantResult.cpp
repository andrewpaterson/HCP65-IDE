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
#include "ConstantResult.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CConstantResult::GetName(void)
{
	return "ConstantResult";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CConstantResult::GetFinds(void)
{
	return "A function that does some work and returns `true` (or [`TRITRUE`]) on every path: its callers' tests of "
		"it are dead.  Not a callback, nor an error helper a caller returns.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CConstantResult::GetDo(void)
{
	return "Make it return nothing, and take out its callers' tests.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CConstantResult::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each body whose returns all return one constant, reported at its
// function's first declaration (or its definition).
//
//////////////////////////////////////////////////////////////////////////
void CConstantResult::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*				pcIndex;
	CCPPIndexBodies*		pcBodies;
	SCPPIndexBody*			psBody;
	CCPPIndexSymbol*		pcFunction;
	SCPPIndexLocation*		psPlace;
	CHashMapString<int32>	cFunctions;
	CMapStringInt			cEnumerators;
	CMapStringInt			cReturned;
	size					i;
	int32					iFunction;
	const char*				szFileName;
	CChars					szResult;
	CChars					szMessage;

	pcIndex = pcAnalysis->GetIndex();
	pcBodies = pcIndex->GetBodies();
	cFunctions.Init();
	CAnalysis::FindBodyFunctions(pcIndex, &cFunctions);
	cEnumerators.Init();
	CAnalysis::FindEnumerators(pcIndex, &cEnumerators);
	cReturned.Init();
	FindReturnedCalls(pcBodies, &cReturned);
	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		iFunction = CAnalysis::GetInt(&cFunctions, psBody->szName.Text(), -1);
		if (iFunction < 0)
		{
			continue;
		}
		szResult.Init();
		pcFunction = pcIndex->GetSymbol((size)iFunction);
		if (FindResult(pcBodies, psBody, &cEnumerators, &szResult) && CAnalysis::IsOwnSignature(pcIndex, pcFunction) && IsOnlyCalled(pcFunction) && !IsReturned(pcFunction, &cReturned))
		{
			psPlace = CAnalysis::GetFirstPlace(pcFunction);
			szFileName = psPlace ? pcIndex->GetFileName(psPlace->uiFile) : NULL;
			if (szFileName && pcAnalysis->IsAnalysed(szFileName) && !CAnalysis::IsConditional(pcIndex->GetFileName(psBody->uiFile), psBody))
			{
				szMessage.Init();
				szMessage.Append(pcFunction->mszKey);
				szMessage.Append(" returns ");
				szMessage.Append(szResult);
				szMessage.Append(" on every path, so its result tells its callers nothing.  Make it return nothing, and take out its callers' tests of it (Change Signature).");
				pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, szMessage.Text());
				szMessage.Kill();
			}
		}
		szResult.Kill();
	}
	cReturned.Kill();
	cEnumerators.Kill();
	cFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every return of psBody returns success, true or TRITRUE, and it
// has a statement that isn't a return: the constant in pszDest.  One that
// always fails is an error's reporter (Fail, Warning, ReportError), and a
// constant count or value is a fact, not a result.
//
//////////////////////////////////////////////////////////////////////////
bool CConstantResult::FindResult(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, CMapStringInt* pcEnumerators, CChars* pszDest)
{
	int32		iTokens;
	int32		i;
	int32		iEnd;
	int32		iValue;
	int32		k;
	size		uiReturns;
	CChars		szValue;
	bool		bSame;

	iTokens = (int32)psBody->maiTokens.NumElements();
	uiReturns = 0;
	bSame = true;
	for (i = 1; (i < iTokens) && bSame; i++)
	{
		if (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)i)), "return") != 0)
		{
			continue;
		}
		for (iEnd = i + 1; iEnd < iTokens; iEnd++)
		{
			if (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)iEnd)), ";") == 0)
			{
				break;
			}
		}
		iValue = CAnalysis::FindConstant(pcBodies, psBody, i + 1, iEnd, pcEnumerators);
		if (iValue < 0)
		{
			bSame = false;
			break;
		}
		szValue.Init();
		for (k = iValue; k < iEnd; k++)
		{
			szValue.Append(pcBodies->GetText(psBody->maiTokens.GetValue((size)k)));
		}
		if (uiReturns == 0)
		{
			pszDest->Append(szValue);
		}
		else if (!pszDest->Equals(szValue))
		{
			bSame = false;
		}
		szValue.Kill();
		uiReturns++;
		i = iEnd;
	}
	bSame = bSame && (pszDest->Equals("true") || pszDest->Equals("TRITRUE"));
	return bSame && (uiReturns > 0) && (psBody->masStatements.NumElements() > uiReturns);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every reference to pcFunction is a call: a callback's address is
// taken, and its result is the one its table's type wants.
//
//////////////////////////////////////////////////////////////////////////
bool CConstantResult::IsOnlyCalled(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage != CPPUT_Documentation) && (psLocation->uiUsage != CPPUT_Call))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The names of the functions some body calls as "return Name(...)" (or
// "return pc->Name(...)", "return C::Name(...)"), each to 1.
//
//////////////////////////////////////////////////////////////////////////
void CConstantResult::FindReturnedCalls(CCPPIndexBodies* pcBodies, CMapStringInt* pcDest)
{
	SCPPIndexBody*	psBody;
	size			i;
	int32			j;
	int32			k;
	int32			iTokens;
	const char*		szText;

	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		iTokens = (int32)psBody->maiTokens.NumElements();
		for (j = 1; j + 1 < iTokens; j++)
		{
			if (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)j + 1)), "(") != 0)
			{
				continue;
			}
			szText = pcBodies->GetText(psBody->maiTokens.GetValue((size)j));
			if (!CTextNavigation::IsWordChar(szText[0]))
			{
				continue;
			}
			for (k = j - 1; k >= 1; k -= 2)
			{
				szText = pcBodies->GetText(psBody->maiTokens.GetValue((size)k));
				if ((StringCompare(szText, "::") != 0) && (StringCompare(szText, ".") != 0) && (StringCompare(szText, "->") != 0))
				{
					break;
				}
			}
			if ((k >= 1) && (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)k)), "return") == 0))
			{
				pcDest->Put(pcBodies->GetText(psBody->maiTokens.GetValue((size)j)), 1);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a body returns what pcFunction returns ("return Fail(...);"): an
// error helper, whose constant is its callers' result.
//
//////////////////////////////////////////////////////////////////////////
bool CConstantResult::IsReturned(CCPPIndexSymbol* pcFunction, CMapStringInt* pcReturned)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	CChars		szName;
	bool		bReturned;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	szName.Init(szKey, uiName, uiOpen);
	bReturned = pcReturned->Get(szName.Text(), 0) == 1;
	szName.Kill();
	return bReturned;
}
