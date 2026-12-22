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
#include "CppCompilerLib/CppTokeniser.h"
#include "Analysis.h"
#include "RepeatedPattern.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int ComparePatternPlaces(const void* pvLeft, const void* pvRight)
{
	SPatternPlace*	psLeft;
	SPatternPlace*	psRight;

	psLeft = (SPatternPlace*)pvLeft;
	psRight = (SPatternPlace*)pvRight;
	if (psLeft->ulHash != psRight->ulHash)
	{
		return (psLeft->ulHash < psRight->ulHash) ? -1 : 1;
	}
	if (psLeft->iBody != psRight->iBody)
	{
		return (psLeft->iBody < psRight->iBody) ? -1 : 1;
	}
	if (psLeft->iCall != psRight->iCall)
	{
		return (psLeft->iCall < psRight->iCall) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint64 MixPatternHash(uint64 uiHash, uint64 uiValue)
{
	uiHash ^= uiValue + 0x9E3779B97F4A7C15ULL + (uiHash << 6) + (uiHash >> 2);
	return uiHash * 0x100000001B3ULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A name ending ToString: it writes a value into a message, and messages
// are written alike everywhere (Error2's MethodToString, SizeToString).
//
//////////////////////////////////////////////////////////////////////////
static bool IsToString(const char* szName)
{
	size	uiLength;

	uiLength = strlen(szName);
	return (uiLength >= 8) && (StringCompare(&szName[uiLength - 8], "ToString") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedPattern::GetName(void)
{
	return "RepeatedPattern";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedPattern::GetFinds(void)
{
	return "Four calls one after another, in one block and within three statements, calling three functions or "
		"more, two of them not common (not called in more than 1% of the functions), in five functions or more: "
		"one finding, at the first place, naming the next.  Not a test's, a builtin's, nor a call whose name "
		"ends ToString (a value written into a message).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedPattern::GetDo(void)
{
	return "Write a helper that makes the four calls, and call it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CRepeatedPattern::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every body's calls in order, not tests' (each test calls what it
// tests the same way), then the patterns among them.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedPattern::Inspect(CAnalysis* pcAnalysis)
{
	size	i;
	size	uiBodies;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	uiBodies = mpcBodies->NumBodies();
	maiFrequencies.Init();
	maiFrequencies.GrowToAtLeastNumElements(mpcBodies->NumTexts() + 1, true, 0);
	masCalls.Init();
	for (i = 0; i < uiBodies; i++)
	{
		masCalls.Add()->Init();
		if (!CAnalysis::IsTestFile(pcAnalysis->GetIndex()->GetFileName(mpcBodies->GetBody(i)->uiFile)))
		{
			AddCalls(i);
		}
	}
	masPlaces.Init();
	masTaken.Init();
	AddPlaces();
	FindPatterns();
	masTaken.Kill();
	masPlaces.Kill();
	for (i = 0; i < uiBodies; i++)
	{
		masCalls.Get(i)->Kill();
	}
	masCalls.Kill();
	maiFrequencies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A body's calls, a name not a keyword before a '(', in order, and each
// name it calls counted once towards how many bodies call it.  Not the
// compiler's builtins (va_arg's).
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedPattern::AddCalls(size uiBody)
{
	SCPPIndexBody*	psBody;
	SPatternCall*	psCall;
	CArrayInt		aiNames;
	CArrayInt		aiStatements;
	size			i;
	int32			iToken;
	int32			iNext;
	const char*		szText;
	char			c;

	psBody = mpcBodies->GetBody(uiBody);
	aiNames.Init();
	FindStatements(psBody, &aiStatements);
	for (i = 1; i + 1 < psBody->maiTokens.NumElements(); i++)
	{
		iToken = psBody->maiTokens.GetValue(i);
		iNext = psBody->maiTokens.GetValue(i + 1);
		if (((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed) || ((iNext & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed))
		{
			continue;
		}
		if (StringCompare(mpcBodies->GetText(iNext), "(") != 0)
		{
			continue;
		}
		szText = mpcBodies->GetText(iToken);
		c = szText[0];
		if (!IsAsciiNameStart(c) || IsCPPKeyword(szText, strlen(szText), false) || ((strlen(szText) >= 9) && (memcmp(szText, "__builtin", 9) == 0)) || IsToString(szText))
		{
			continue;
		}
		psCall = masCalls.Get(uiBody)->Add();
		psCall->iName = iToken >> CPP_BODY_TOKEN_KIND_BITS;
		psCall->iToken = (int32)i;
		psCall->iStatement = aiStatements.GetValue(i);
		if (aiNames.Find(psCall->iName) == ARRAY_ELEMENT_NOT_FOUND)
		{
			aiNames.Add(psCall->iName);
			maiFrequencies.SetValue((size)psCall->iName, maiFrequencies.GetValue((size)psCall->iName) + 1);
		}
	}
	aiStatements.Kill();
	aiNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost statement holding each of a body's tokens, -1 for none.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedPattern::FindStatements(SCPPIndexBody* psBody, CArrayInt* paiStatements)
{
	SCPPIndexStatement*	psStatement;
	SCPPIndexStatement*	psHolder;
	size				i;
	int32				j;
	int32				iHolder;

	paiStatements->Init();
	paiStatements->GrowToAtLeastNumElements(psBody->maiTokens.NumElements(), true, -1);
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		for (j = psStatement->iFirst; j <= psStatement->iLast; j++)
		{
			iHolder = paiStatements->GetValue((size)j);
			if (iHolder >= 0)
			{
				psHolder = psBody->masStatements.Get((size)iHolder);
				if (psHolder->iLast - psHolder->iFirst <= psStatement->iLast - psStatement->iFirst)
				{
					continue;
				}
			}
			paiStatements->SetValue((size)j, (int32)i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the REPEATED_PATTERN_CALLS calls from a body's call uiCall are
// in statements of one block, REPEATED_PATTERN_MOST_STATEMENTS apart at
// most (a block's statements are numbered one after another).
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedPattern::AreClose(size uiBody, size uiCall)
{
	SCPPIndexBody*	psBody;
	SPatternCall*	psFirst;
	SPatternCall*	psLast;
	int32			k;
	int32			iBlock;

	psBody = mpcBodies->GetBody(uiBody);
	psFirst = masCalls.Get(uiBody)->Get(uiCall);
	psLast = masCalls.Get(uiBody)->Get(uiCall + REPEATED_PATTERN_CALLS - 1);
	if ((psFirst->iStatement < 0) || (psLast->iStatement - psFirst->iStatement > REPEATED_PATTERN_MOST_STATEMENTS))
	{
		return false;
	}
	iBlock = psBody->masStatements.Get((size)psFirst->iStatement)->iBlock;
	for (k = 1; k < REPEATED_PATTERN_CALLS; k++)
	{
		psLast = masCalls.Get(uiBody)->Get(uiCall + (size)k);
		if ((psLast->iStatement < 0) || (psBody->masStatements.Get((size)psLast->iStatement)->iBlock != iBlock))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each REPEATED_PATTERN_CALLS calls one after another with
// REPEATED_PATTERN_MINIMUM_RARE or more of them not common and
// REPEATED_PATTERN_MINIMUM_NAMES or more different, by hash.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedPattern::AddPlaces(void)
{
	size			i;
	size			j;
	int32			k;
	int32			iRare;
	uint64			ulHash;
	SPatternPlace*	psPlace;
	SPatternCall*	psCall;

	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		for (j = 0; j + REPEATED_PATTERN_CALLS <= masCalls.Get(i)->NumElements(); j++)
		{
			ulHash = 0xCBF29CE484222325ULL;
			iRare = 0;
			for (k = 0; k < REPEATED_PATTERN_CALLS; k++)
			{
				psCall = masCalls.Get(i)->Get(j + (size)k);
				ulHash = MixPatternHash(ulHash, (uint64)(uint32)psCall->iName);
				if (!IsCommon(psCall->iName))
				{
					iRare++;
				}
			}
			if ((iRare >= REPEATED_PATTERN_MINIMUM_RARE) && (CountNames(i, j) >= REPEATED_PATTERN_MINIMUM_NAMES) && AreClose(i, j))
			{
				psPlace = masPlaces.Add();
				psPlace->ulHash = ulHash;
				psPlace->iBody = (int32)i;
				psPlace->iCall = (int32)j;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many different functions the REPEATED_PATTERN_CALLS calls from a
// body's call uiCall.
//
//////////////////////////////////////////////////////////////////////////
int32 CRepeatedPattern::CountNames(size uiBody, size uiCall)
{
	int32	k;
	int32	j;
	int32	iNames;
	bool	bSeen;

	iNames = 0;
	for (k = 0; k < REPEATED_PATTERN_CALLS; k++)
	{
		bSeen = false;
		for (j = 0; j < k; j++)
		{
			if (masCalls.Get(uiBody)->Get(uiCall + (size)j)->iName == masCalls.Get(uiBody)->Get(uiCall + (size)k)->iName)
			{
				bSeen = true;
				break;
			}
		}
		if (!bSeen)
		{
			iNames++;
		}
	}
	return iNames;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function is called in more than
// REPEATED_PATTERN_COMMON_PERMILLE thousandths of the bodies, and more
// than REPEATED_PATTERN_COMMON_MINIMUM (Init, Append, Kill): the house's
// every day, not a pattern's.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedPattern::IsCommon(int32 iName)
{
	size	uiBodies;

	uiBodies = (size)maiFrequencies.GetValue((size)iName);
	return (uiBodies > REPEATED_PATTERN_COMMON_MINIMUM) && (uiBodies * 1000 > mpcBodies->NumBodies() * REPEATED_PATTERN_COMMON_PERMILLE);
}


//////////////////////////////////////////////////////////////////////////
//
// The places sorted by hash; each run of the same calls in
// REPEATED_PATTERN_MINIMUM_BODIES bodies or more is a pattern.  The
// patterns are reported most bodies first, a place overlapping one
// reported left out, so a longer sequence is reported once.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedPattern::FindPatterns(void)
{
	CArrayInt			aiPlaces;
	CArrayInt			aiOrder;
	CArrayInt			aiStarts;
	size				i;
	size				j;
	size				uiEnd;
	size				uiBest;
	int32				iBodies;
	int32				iBest;
	SPatternPlace*		psPlace;
	SPatternPlace*		psTaken;
	SPatternPlace*		psFirst;

	masPlaces.TimSort(ComparePatternPlaces);

	//Each run of one hash: its start, and its bodies (as aiOrder, start then count of bodies).
	aiStarts.Init();
	aiOrder.Init();
	for (i = 0; i < masPlaces.NumElements(); i = uiEnd)
	{
		psFirst = masPlaces.Get(i);
		iBodies = 1;
		for (uiEnd = i + 1; (uiEnd < masPlaces.NumElements()) && (masPlaces.Get(uiEnd)->ulHash == psFirst->ulHash); uiEnd++)
		{
			if (masPlaces.Get(uiEnd)->iBody != masPlaces.Get(uiEnd - 1)->iBody)
			{
				iBodies++;
			}
		}
		if (iBodies >= REPEATED_PATTERN_MINIMUM_BODIES)
		{
			aiStarts.Add((int)i);
			aiOrder.Add(iBodies);
		}
	}

	aiPlaces.Init();
	while (aiStarts.NumElements() > 0)
	{
		//The pattern of most bodies left.
		uiBest = 0;
		iBest = -1;
		for (j = 0; j < aiOrder.NumElements(); j++)
		{
			if (aiOrder.GetValue(j) > iBest)
			{
				iBest = aiOrder.GetValue(j);
				uiBest = j;
			}
		}
		i = (size)aiStarts.GetValue(uiBest);
		aiStarts.RemoveAt(uiBest);
		aiOrder.RemoveAt(uiBest);

		psFirst = masPlaces.Get(i);
		aiPlaces.ReInit();
		for (j = i; (j < masPlaces.NumElements()) && (masPlaces.Get(j)->ulHash == psFirst->ulHash); j++)
		{
			psPlace = masPlaces.Get(j);
			if (!AreSame(psFirst, psPlace) || IsTaken(psPlace))
			{
				continue;
			}
			if ((aiPlaces.NumElements() > 0) && (masPlaces.Get((size)aiPlaces.GetValue(aiPlaces.NumElements() - 1))->iBody == psPlace->iBody))
			{
				continue;
			}
			aiPlaces.Add((int)j);
		}
		if (aiPlaces.NumElements() < REPEATED_PATTERN_MINIMUM_BODIES)
		{
			continue;
		}
		Report(&aiPlaces);
		for (j = 0; j < aiPlaces.NumElements(); j++)
		{
			psTaken = masTaken.Add();
			memcpy(psTaken, masPlaces.Get((size)aiPlaces.GetValue(j)), sizeof(SPatternPlace));
		}
	}
	aiPlaces.Kill();
	aiOrder.Kill();
	aiStarts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two places call the same names (their hashes being the same).
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedPattern::AreSame(SPatternPlace* psLeft, SPatternPlace* psRight)
{
	int32	k;

	for (k = 0; k < REPEATED_PATTERN_CALLS; k++)
	{
		if (masCalls.Get(psLeft->iBody)->Get((size)(psLeft->iCall + k))->iName != masCalls.Get(psRight->iBody)->Get((size)(psRight->iCall + k))->iName)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place shares a call with one reported.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedPattern::IsTaken(SPatternPlace* psPlace)
{
	size			i;
	SPatternPlace*	psTaken;

	for (i = 0; i < masTaken.NumElements(); i++)
	{
		psTaken = masTaken.Get(i);
		if ((psTaken->iBody == psPlace->iBody) && (psTaken->iCall < psPlace->iCall + REPEATED_PATTERN_CALLS) && (psPlace->iCall < psTaken->iCall + REPEATED_PATTERN_CALLS))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One finding, at the pattern's first call in file and line order,
// naming its calls, the next place and how many more.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedPattern::Report(CArrayInt* paiPlaces)
{
	CCPPIndex*				pcIndex;
	SPatternPlace*			psPlace;
	SPatternPlace*			psFirst;
	SPatternPlace*			psSecond;
	SCPPIndexBody*			psBody;
	SCPPIndexBody*			psFirstBody;
	SCPPIndexBody*			psSecondBody;
	CChars					szMessage;
	size					i;
	int32					k;

	pcIndex = mpcAnalysis->GetIndex();
	psFirst = NULL;
	psSecond = NULL;
	psFirstBody = NULL;
	psSecondBody = NULL;
	for (i = 0; i < paiPlaces->NumElements(); i++)
	{
		psPlace = masPlaces.Get((size)paiPlaces->GetValue(i));
		psBody = mpcBodies->GetBody((size)psPlace->iBody);
		if ((psFirst == NULL) || (CAnalysis::ComparePlaces(pcIndex->GetFileName(psBody->uiFile), psBody->iLine, psBody->iColumn, pcIndex->GetFileName(psFirstBody->uiFile), psFirstBody->iLine, psFirstBody->iColumn) < 0))
		{
			psSecond = psFirst;
			psSecondBody = psFirstBody;
			psFirst = psPlace;
			psFirstBody = psBody;
		}
		else if ((psSecond == NULL) || (CAnalysis::ComparePlaces(pcIndex->GetFileName(psBody->uiFile), psBody->iLine, psBody->iColumn, pcIndex->GetFileName(psSecondBody->uiFile), psSecondBody->iLine, psSecondBody->iColumn) < 0))
		{
			psSecond = psPlace;
			psSecondBody = psBody;
		}
	}

	szMessage.Init();
	szMessage.Append(psFirstBody->szName.Text());
	szMessage.Append(" calls ");
	for (k = 0; k < REPEATED_PATTERN_CALLS; k++)
	{
		if (k > 0)
		{
			szMessage.Append((k == REPEATED_PATTERN_CALLS - 1) ? " and " : ", ");
		}
		szMessage.Append(mpcBodies->GetText((masCalls.Get(psFirst->iBody)->Get((size)(psFirst->iCall + k))->iName << CPP_BODY_TOKEN_KIND_BITS) | CPPBT_Fixed));
	}
	szMessage.Append(" one after another, as ");
	szMessage.Append((int32)(paiPlaces->NumElements() - 1));
	szMessage.Append(" other functions do (");
	CAnalysis::AppendPlace(psSecondBody->szName.Text(), pcIndex->GetFileName(psSecondBody->uiFile), psSecondBody->iLine, &szMessage);
	szMessage.Append(" first): a helper not written.  Write it and call it.");
	mpcAnalysis->AddFinding(this, pcIndex->GetFileName(psFirstBody->uiFile), psFirstBody->iLine, psFirstBody->iColumn, szMessage.Text());
	szMessage.Kill();
}

