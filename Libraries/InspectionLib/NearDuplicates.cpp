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
#include "NearDuplicates.h"


//A name of a body ordered by how many bodies hold it, then its value.
struct SNearName
{
	int32	iName;
	int32	iFrequency;
};


typedef CArrayTemplate<SNearName>	CArrayNearNames;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareNearNames(const void* pvLeft, const void* pvRight)
{
	SNearName*	psLeft;
	SNearName*	psRight;

	psLeft = (SNearName*)pvLeft;
	psRight = (SNearName*)pvRight;
	if (psLeft->iFrequency != psRight->iFrequency)
	{
		return (psLeft->iFrequency < psRight->iFrequency) ? -1 : 1;
	}
	if (psLeft->iName != psRight->iName)
	{
		return (psLeft->iName < psRight->iName) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::Init(CCPPIndex* pcIndex)
{
	mpcIndex = pcIndex;
	mpcBodies = pcIndex->GetBodies();
	masBodies.Init();
	masPairs.Init();
	maiFrequencies.Init();
	mpabAgainst = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::Kill(void)
{
	size		i;
	SNearBody*	psBody;

	for (i = 0; i < masBodies.NumElements(); i++)
	{
		psBody = masBodies.Get(i);
		psBody->aiTokens.Kill();
		psBody->aiRarest.Kill();
		psBody->aiNames.Kill();
	}
	masBodies.Kill();
	masPairs.Kill();
	maiFrequencies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Find compares the bodies pabAgainst has set (by body index) with the
// others, and makes no other pairs.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::SetAgainst(CArrayBit* pabAgainst)
{
	mpabAgainst = pabAgainst;
}


//////////////////////////////////////////////////////////////////////////
//
// The pairs of bodies nearly the same, each pair once.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::Find(void)
{
	AddBodies();
	FindCandidates();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CNearDuplicates::NumPairs(void)
{
	return masPairs.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SNearPair* CNearDuplicates::GetPair(size uiIndex)
{
	return masPairs.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The pair uiPair counted for iBody, one of its two (a check's report of
// each body): paiCount's count of its pairs one more, and paiBest's pair
// most like it (-1 for none yet) this one if it is closer.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::CountPair(size uiPair, int32 iBody, CArrayInt* paiBest, CArrayInt* paiCount)
{
	int32	iBest;

	paiCount->SetValue((size)iBody, paiCount->GetValue((size)iBody) + 1);
	iBest = paiBest->GetValue((size)iBody);
	if ((iBest < 0) || (GetPair((size)iBest)->iPercent < GetPair(uiPair)->iPercent))
	{
		paiBest->SetValue((size)iBody, (int)uiPair);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A finding's start for iBody and the pair uiPair, the other of its two
// named: "F's body is 85%" szBetween "G (File.cpp:12)", and " and 3 other
// places" for uiOthers.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::AppendBodyNear(int32 iBody, size uiPair, const char* szBetween, size uiOthers, CChars* pszDest)
{
	SNearPair*		psPair;
	SCPPIndexBody*	psBody;
	SCPPIndexBody*	psOther;

	psPair = GetPair(uiPair);
	psBody = GetBody(iBody);
	psOther = GetBody((psPair->iLeft == iBody) ? psPair->iRight : psPair->iLeft);
	pszDest->Append(psBody->szName.Text());
	pszDest->Append("'s body is ");
	pszDest->Append(psPair->iPercent);
	pszDest->Append("%");
	pszDest->Append(szBetween);
	CAnalysis::AppendPlace(psOther->szName.Text(), mpcIndex->GetFileName(psOther->uiFile), psOther->iLine, pszDest);
	CAnalysis::AppendOtherPlaces(uiOthers, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexBody* CNearDuplicates::GetBody(int32 iBody)
{
	return mpcBodies->GetBody((size)iBody);
}


//////////////////////////////////////////////////////////////////////////
//
// Each body long enough: its names and its tokens as compared, and each
// name's count of bodies.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::AddBodies(void)
{
	size			i;
	int32			j;
	int32			iToken;
	int32			iLast;
	SCPPIndexBody*	psBody;
	SNearBody*		psNear;
	size			uiName;

	maiFrequencies.GrowToAtLeastNumElements(mpcBodies->NumTexts() + 1, true, 0);
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		if (!IsCandidate(psBody))
		{
			continue;
		}
		psNear = masBodies.Add();
		psNear->iBody = (int32)i;
		psNear->aiNames.Init();
		psNear->aiRarest.Init();
		psNear->aiTokens.Init();
		psNear->bAgainst = (mpabAgainst != NULL) && mpabAgainst->Get(i);
		iLast = (int32)psBody->maiTokens.NumElements() - 2;
		for (j = 1; j <= iLast; j++)
		{
			iToken = GetToken(psBody->maiTokens.GetValue((size)j));
			psNear->aiTokens.Add(iToken);
			if (IsName(iToken))
			{
				psNear->aiNames.Add(iToken >> CPP_BODY_TOKEN_KIND_BITS);
			}
		}
		psNear->aiNames.QuickSort();
		for (uiName = 0; uiName < psNear->aiNames.NumElements(); uiName++)
		{
			if ((uiName == 0) || (psNear->aiNames.GetValue(uiName) != psNear->aiNames.GetValue(uiName - 1)))
			{
				iToken = psNear->aiNames.GetValue(uiName);
				maiFrequencies.SetValue((size)iToken, maiFrequencies.GetValue((size)iToken) + 1);
			}
		}
	}
	for (i = 0; i < masBodies.NumElements(); i++)
	{
		OrderRarest(masBodies.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A body of NEAR_DUPLICATES_MINIMUM_TOKENS and _STATEMENTS or more, and
// no more than NEAR_DUPLICATES_MOST_TOKENS, not in a test: tests are
// written alike, a case each, and their exact copies are R1's.
//
//////////////////////////////////////////////////////////////////////////
bool CNearDuplicates::IsCandidate(SCPPIndexBody* psBody)
{
	size	i;
	int32	iStatements;
	int32	iTokens;

	if (CAnalysis::IsTestFile(mpcIndex->GetFileName(psBody->uiFile)))
	{
		return false;
	}
	iTokens = (int32)psBody->maiTokens.NumElements() - 2;
	if ((iTokens < NEAR_DUPLICATES_MINIMUM_TOKENS) || (iTokens > NEAR_DUPLICATES_MOST_TOKENS))
	{
		return false;
	}
	iStatements = 0;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		if (psBody->masStatements.Get(i)->iBlock == 0)
		{
			iStatements += psBody->masStatements.Get(i)->iSize;
		}
	}
	return iStatements >= NEAR_DUPLICATES_MINIMUM_STATEMENTS;
}


//////////////////////////////////////////////////////////////////////////
//
// A body's names rarest first (fewest bodies holding them), so its prefix
// is what few others share.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::OrderRarest(SNearBody* psBody)
{
	CArrayNearNames	asNames;
	SNearName*		psName;
	size			i;

	asNames.Init();
	for (i = 0; i < psBody->aiNames.NumElements(); i++)
	{
		psName = asNames.Add();
		psName->iName = psBody->aiNames.GetValue(i);
		psName->iFrequency = maiFrequencies.GetValue((size)psName->iName);
	}
	asNames.TimSort(CompareNearNames);
	for (i = 0; i < asNames.NumElements(); i++)
	{
		psBody->aiRarest.Add(asNames.Get(i)->iName);
	}
	asNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// SourcererCC's prefix filter: two bodies sharing NEAR_DUPLICATES_PERCENT
// of the larger's names share a name among each one's first
// n - ceil(n * percent) + 1 rarest.  Each body is compared with the
// bodies before it holding one of its prefix's names in theirs.  With
// SetAgainst, its bodies are held first and only the others compared
// with them.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::FindCandidates(void)
{
	CArrayTemplate<CArrayInt>	aaiHolders;	//By name: the bodies with it in their prefix.
	CArrayInt					aiSeen;		//By body: the body last compared with it, plus one.
	CArrayInt*					paiHolders;
	SNearBody*					psBody;
	SNearBody*					psOther;
	size						i;
	size						j;
	size						k;
	size						uiPrefix;
	size						uiNames;
	size						uiPass;
	int32						iName;
	int32						iOther;
	bool						bCompare;
	bool						bHold;

	aaiHolders.Init();
	aaiHolders.GrowToAtLeastNumElements(maiFrequencies.NumElements(), false);
	for (i = 0; i < aaiHolders.NumElements(); i++)
	{
		aaiHolders.Get(i)->Init();
	}
	aiSeen.Init();
	aiSeen.GrowToAtLeastNumElements(masBodies.NumElements(), true, 0);
	for (uiPass = 0; uiPass < ((mpabAgainst != NULL) ? 2 : 1); uiPass++)
	{
		for (i = 0; i < masBodies.NumElements(); i++)
		{
			psBody = masBodies.Get(i);
			uiNames = psBody->aiRarest.NumElements();
			bCompare = (mpabAgainst == NULL) || ((uiPass == 1) && !psBody->bAgainst);
			bHold = (mpabAgainst == NULL) || ((uiPass == 0) && psBody->bAgainst);
			if ((uiNames == 0) || (!bCompare && !bHold))
			{
				continue;
			}
			uiPrefix = uiNames - (uiNames * NEAR_DUPLICATES_PERCENT + 99) / 100 + 1;
			for (j = 0; bCompare && (j < uiPrefix) && (j < uiNames); j++)
			{
				iName = psBody->aiRarest.GetValue(j);
				paiHolders = aaiHolders.Get((size)iName);
				for (k = 0; k < paiHolders->NumElements(); k++)
				{
					iOther = paiHolders->GetValue(k);
					if (aiSeen.GetValue((size)iOther) == (int)i + 1)
					{
						continue;
					}
					aiSeen.SetValue((size)iOther, (int)i + 1);
					psOther = masBodies.Get((size)iOther);
					Compare(psOther, psBody);
				}
			}
			for (j = 0; bHold && (j < uiPrefix) && (j < uiNames); j++)
			{
				iName = psBody->aiRarest.GetValue(j);
				paiHolders = aaiHolders.Get((size)iName);
				if ((paiHolders->NumElements() == 0) || (paiHolders->GetValue(paiHolders->NumElements() - 1) != (int)i))
				{
					paiHolders->Add((int)i);
				}
			}
		}
	}
	aiSeen.Kill();
	for (i = 0; i < aaiHolders.NumElements(); i++)
	{
		aaiHolders.Get(i)->Kill();
	}
	aaiHolders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pair kept when their names, then their tokens in order, share
// NEAR_DUPLICATES_PERCENT of the larger's, and their tokens aren't all
// the same (R1's), but with SetAgainst: a copy of the library's own is
// what is looked for.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::Compare(SNearBody* psLeft, SNearBody* psRight)
{
	size		uiLeft;
	size		uiRight;
	size		uiLarger;
	int32		iShared;
	SNearPair*	psPair;

	uiLeft = psLeft->aiNames.NumElements();
	uiRight = psRight->aiNames.NumElements();
	uiLarger = (uiLeft > uiRight) ? uiLeft : uiRight;
	if (((uiLeft < uiRight) ? uiLeft : uiRight) * 100 < uiLarger * NEAR_DUPLICATES_PERCENT)
	{
		return;
	}
	iShared = CountShared(&psLeft->aiNames, &psRight->aiNames);
	if ((size)iShared * 100 < uiLarger * NEAR_DUPLICATES_PERCENT)
	{
		return;
	}

	uiLeft = psLeft->aiTokens.NumElements();
	uiRight = psRight->aiTokens.NumElements();
	uiLarger = (uiLeft > uiRight) ? uiLeft : uiRight;
	if (((uiLeft < uiRight) ? uiLeft : uiRight) * 100 < uiLarger * NEAR_DUPLICATES_PERCENT)
	{
		return;
	}
	iShared = CountCommonSubsequence(&psLeft->aiTokens, &psRight->aiTokens);
	if (((size)iShared * 100 < uiLarger * NEAR_DUPLICATES_PERCENT) || ((mpabAgainst == NULL) && (uiLeft == uiRight) && ((size)iShared == uiLeft)))
	{
		return;
	}
	psPair = masPairs.Add();
	psPair->iLeft = psLeft->iBody;
	psPair->iRight = psRight->iBody;
	psPair->iPercent = (int32)(((size)iShared * 100) / uiLarger);
	CountDifferences(psLeft, psRight, psPair);
}


//////////////////////////////////////////////////////////////////////////
//
// How many of two sorted lists' values both hold, each as often as the
// one holding it fewer times.
//
//////////////////////////////////////////////////////////////////////////
int32 CNearDuplicates::CountShared(CArrayInt* paiLeft, CArrayInt* paiRight)
{
	size	i;
	size	j;
	int32	iShared;
	int		iLeft;
	int		iRight;

	i = 0;
	j = 0;
	iShared = 0;
	while ((i < paiLeft->NumElements()) && (j < paiRight->NumElements()))
	{
		iLeft = paiLeft->GetValue(i);
		iRight = paiRight->GetValue(j);
		if (iLeft == iRight)
		{
			iShared++;
			i++;
			j++;
		}
		else if (iLeft < iRight)
		{
			i++;
		}
		else
		{
			j++;
		}
	}
	return iShared;
}


//////////////////////////////////////////////////////////////////////////
//
// How two bodies differ, their tokens aligned: each gap where one has a
// single name and the other another is a swap (the same shape calling
// another function or naming another field); the tokens of every other
// gap are others.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::CountDifferences(SNearBody* psLeft, SNearBody* psRight, SNearPair* psPair)
{
	CArrayInt	aiMatched;
	size		i;
	int32		iLeftGap;
	int32		iRightGap;
	int32		iPrevious;
	int32		iMatched;
	int32		iLeftName;

	aiMatched.Init();
	AlignTokens(psLeft->aiTokens.GetData(), psLeft->aiTokens.NumElements(), psRight->aiTokens.GetData(), psRight->aiTokens.NumElements(), &aiMatched);
	psPair->iSwaps = 0;
	psPair->iOthers = 0;
	iLeftGap = 0;
	iLeftName = -1;
	iPrevious = -1;
	for (i = 0; i <= aiMatched.NumElements(); i++)
	{
		iMatched = (i < aiMatched.NumElements()) ? aiMatched.GetValue(i) : (int32)psRight->aiTokens.NumElements();
		if (iMatched < 0)
		{
			iLeftGap++;
			iLeftName = psLeft->aiTokens.GetValue(i);
			continue;
		}
		iRightGap = iMatched - iPrevious - 1;
		if ((iLeftGap == 1) && (iRightGap == 1) && IsName(iLeftName) && IsName(psRight->aiTokens.GetValue((size)(iMatched - 1))))
		{
			psPair->iSwaps++;
		}
		else
		{
			psPair->iOthers += iLeftGap + iRightGap;
		}
		iLeftGap = 0;
		iPrevious = iMatched;
	}
	aiMatched.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
// The length of two token lists' longest common subsequence, a row at a
// time.
//
//////////////////////////////////////////////////////////////////////////
int32 CNearDuplicates::CountCommonSubsequence(CArrayInt* paiLeft, CArrayInt* paiRight)
{
	CArrayInt	aiRows;
	int*		piPrevious;
	int*		piRow;
	int*		piSwap;
	int*		piLeft;
	int*		piRight;
	size		i;
	size		j;
	size		uiRight;
	int			iValue;

	uiRight = paiRight->NumElements();
	piLeft = paiLeft->GetData();
	piRight = paiRight->GetData();
	aiRows.Init();
	aiRows.GrowToAtLeastNumElements((uiRight + 1) * 2, true, 0);
	piPrevious = aiRows.GetData();
	piRow = piPrevious + uiRight + 1;
	for (i = 0; i < paiLeft->NumElements(); i++)
	{
		iValue = piLeft[i];
		for (j = 0; j < uiRight; j++)
		{
			if (piRight[j] == iValue)
			{
				piRow[j + 1] = piPrevious[j] + 1;
			}
			else
			{
				piRow[j + 1] = (piPrevious[j + 1] > piRow[j]) ? piPrevious[j + 1] : piRow[j];
			}
		}
		piSwap = piPrevious;
		piPrevious = piRow;
		piRow = piSwap;
	}
	iValue = piPrevious[uiRight];
	aiRows.Kill();
	return iValue;
}


//////////////////////////////////////////////////////////////////////////
//
// The two bodies' tokens aligned (their longest common subsequence, the
// tokens compared by their own text, locals too): for each of the left
// body's tokens between its braces, the right's token it is matched with,
// or -1.  Indices are from the first token after the brace.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::Align(int32 iLeft, int32 iRight, CArrayInt* paiMatched)
{
	SCPPIndexBody*	psLeft;
	SCPPIndexBody*	psRight;

	psLeft = mpcBodies->GetBody((size)iLeft);
	psRight = mpcBodies->GetBody((size)iRight);
	AlignTokens(psLeft->maiTokens.GetData() + 1, psLeft->maiTokens.NumElements() - 2, psRight->maiTokens.GetData() + 1, psRight->maiTokens.NumElements() - 2, paiMatched);
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the left's tokens: the index of the right's it is matched to in
// their longest common subsequence, or -1.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::AlignTokens(int* piLeft, size uiLeft, int* piRight, size uiRight, CArrayInt* paiMatched)
{
	CArrayInt		aiTable;
	int*			piTable;
	size			i;
	size			j;
	size			uiWidth;
	int				iUp;
	int				iBack;

	uiWidth = uiRight + 1;
	aiTable.Init();
	aiTable.GrowToAtLeastNumElements((uiLeft + 1) * uiWidth, true, 0);
	piTable = aiTable.GetData();

	//piTable[i * uiWidth + j]: the longest common subsequence of the left's tokens from i and the right's from j.
	for (i = uiLeft; i > 0; i--)
	{
		for (j = uiRight; j > 0; j--)
		{
			if (piLeft[i - 1] == piRight[j - 1])
			{
				piTable[(i - 1) * uiWidth + (j - 1)] = piTable[i * uiWidth + j] + 1;
			}
			else
			{
				iUp = piTable[(i - 1) * uiWidth + j];
				iBack = piTable[i * uiWidth + (j - 1)];
				piTable[(i - 1) * uiWidth + (j - 1)] = (iUp > iBack) ? iUp : iBack;
			}
		}
	}

	paiMatched->ReInit();
	i = 0;
	j = 0;
	while (i < uiLeft)
	{
		if ((j < uiRight) && (piLeft[i] == piRight[j]))
		{
			paiMatched->Add((int)j);
			i++;
			j++;
		}
		else if ((j < uiRight) && (piTable[i * uiWidth + j + 1] >= piTable[(i + 1) * uiWidth + j]))
		{
			j++;
		}
		else
		{
			paiMatched->Add(-1);
			i++;
		}
	}
	aiTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A token as compared: a local as any local, a literal as any of its
// kind.
//
//////////////////////////////////////////////////////////////////////////
int32 CNearDuplicates::GetToken(int32 iToken)
{
	int32	iKind;

	iKind = iToken & CPP_BODY_TOKEN_KIND_MASK;
	return (iKind == CPPBT_Fixed) ? iToken : iKind;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a token is a name: a fixed one (not a local) whose text starts
// with a letter or an underscore.
//
//////////////////////////////////////////////////////////////////////////
bool CNearDuplicates::IsName(int32 iToken)
{
	const char*	szText;
	char		c;

	if ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed)
	{
		return false;
	}
	szText = mpcBodies->GetText(iToken);
	c = szText[0];
	return IsAsciiNameStart(c);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the two differ mostly in which names they use: a family of
// the same shape (wrappers each calling another function, Kill's and
// Class()'s lists of fields), merged only through function pointers or
// callbacks.  Their readers judged none worth merging.
//
//////////////////////////////////////////////////////////////////////////
bool SNearPair::IsFamily(void)
{
	return iSwaps * NEAR_DUPLICATES_SWAP_WEIGHT >= iOthers;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pair is alike only in its shape, the false pairs the
// readers of NearDuplicate's findings found: two bodies that are each one switch or one chain of tests
// calling nothing and share no constant (two tables of different
// things), or two bodies in different folders, under
// NEAR_DUPLICATES_APART_PERCENT the same, that name nothing in common but
// their own locals (a function called, a field, a macro, an enumerator,
// a class).  A binary search written twice names nothing either, but is
// in one folder or more alike.
//
//////////////////////////////////////////////////////////////////////////
bool CNearDuplicates::IsShapeOnly(SNearPair* psPair)
{
	SCPPIndexBody*	psLeft;
	SCPPIndexBody*	psRight;
	CArrayInt		aiLeft;
	CArrayInt		aiRight;
	bool			bShapeOnly;

	psLeft = GetBody(psPair->iLeft);
	psRight = GetBody(psPair->iRight);
	aiLeft.Init();
	aiRight.Init();
	bShapeOnly = false;
	if (IsTestsOnly(psLeft) && IsTestsOnly(psRight))
	{
		AddOthersNames(psLeft, false, true, &aiLeft);
		AddOthersNames(psRight, false, true, &aiRight);
		bShapeOnly = !ShareAny(&aiLeft, &aiRight);
	}
	else if ((psPair->iPercent < NEAR_DUPLICATES_APART_PERCENT) && !IsSameFolder(psLeft, psRight))
	{
		AddOthersNames(psLeft, true, false, &aiLeft);
		AddOthersNames(psRight, true, false, &aiRight);
		bShapeOnly = !ShareAny(&aiLeft, &aiRight);
	}
	aiRight.Kill();
	aiLeft.Kill();
	return bShapeOnly;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a body calls nothing and is, besides its declarations, one
// switch, or ifs and a last return.
//
//////////////////////////////////////////////////////////////////////////
bool CNearDuplicates::IsTestsOnly(SCPPIndexBody* psBody)
{
	SCPPIndexStatement*	psStatement;
	size				i;
	size				uiStatements;
	size				uiSwitches;
	size				uiIfs;
	bool				bReturned;

	if (CallsSomething(psBody))
	{
		return false;
	}
	uiStatements = 0;
	uiSwitches = 0;
	uiIfs = 0;
	bReturned = false;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if ((psStatement->iBlock != 0) || (psStatement->iFlags & CPPIS_DECLARES_ONLY))
		{
			continue;
		}
		if (bReturned)
		{
			return false;
		}
		uiStatements++;
		if (IsStatementStart(psBody, psStatement, "switch"))
		{
			uiSwitches++;
		}
		else if (IsStatementStart(psBody, psStatement, "if"))
		{
			uiIfs++;
		}
		else if (IsStatementStart(psBody, psStatement, "return") && (uiIfs > 0))
		{
			bReturned = true;
		}
		else
		{
			return false;
		}
	}
	return ((uiSwitches == 1) && (uiStatements == 1)) || ((uiSwitches == 0) && bReturned);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a body calls something: a name, not a keyword, before a (.
//
//////////////////////////////////////////////////////////////////////////
bool CNearDuplicates::CallsSomething(SCPPIndexBody* psBody)
{
	size		i;
	int32		iToken;
	const char*	szText;

	for (i = 0; i + 1 < psBody->maiTokens.NumElements(); i++)
	{
		iToken = psBody->maiTokens.GetValue(i);
		if (!IsName(iToken) || (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(i + 1)), "(") != 0))
		{
			continue;
		}
		szText = mpcBodies->GetText(iToken);
		if (!IsCPPKeyword(szText, StrLen(szText), false))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNearDuplicates::IsStatementStart(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, const char* szWord)
{
	return StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst)), szWord) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The text indices of what a body names that isn't its own, each once:
// each name not a local, a keyword or NULL, TRUE or FALSE, that the house
// style writes as another's (a capital or _ first, or a field's m name if
// bFields); and its literals if bLiterals (a macro's constant is its
// number here).  A struct's member (psPlace->iLine) and a C function
// aren't told from a local's name, so they are left out.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicates::AddOthersNames(SCPPIndexBody* psBody, bool bFields, bool bLiterals, CArrayInt* paiDest)
{
	size		i;
	size		j;
	int32		iToken;
	int32		iKind;
	const char*	szText;
	bool		bOthers;

	for (i = 0; i < psBody->maiTokens.NumElements(); i++)
	{
		iToken = psBody->maiTokens.GetValue(i);
		iKind = iToken & CPP_BODY_TOKEN_KIND_MASK;
		szText = mpcBodies->GetText(iToken);
		if (IsCPPBodyLiteral(iKind))
		{
			bOthers = bLiterals;
		}
		else if (IsName(iToken))
		{
			if ((szText[0] >= 'A' && szText[0] <= 'Z') || (szText[0] == '_'))
			{
				bOthers = !IsCPPKeyword(szText, StrLen(szText), false) && (StringCompare(szText, "NULL") != 0) && (StringCompare(szText, "TRUE") != 0) && (StringCompare(szText, "FALSE") != 0);
			}
			else
			{
				for (j = 1; (szText[j] >= 'a') && (szText[j] <= 'z'); j++)
				{
				}
				bOthers = bFields && (szText[0] == 'm') && (szText[j] >= 'A') && (szText[j] <= 'Z');
			}
		}
		else
		{
			bOthers = false;
		}
		if (bOthers)
		{
			paiDest->AddIfUnique(iToken >> CPP_BODY_TOKEN_KIND_BITS);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNearDuplicates::ShareAny(CArrayInt* paiLeft, CArrayInt* paiRight)
{
	size	i;

	for (i = 0; i < paiLeft->NumElements(); i++)
	{
		if (paiRight->Find(paiLeft->GetValue(i)) != ARRAY_ELEMENT_NOT_FOUND)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNearDuplicates::IsSameFolder(SCPPIndexBody* psBody, SCPPIndexBody* psOther)
{
	const char*	szLeft;
	const char*	szRight;
	const char*	szLeftSlash;
	const char*	szRightSlash;

	szLeft = mpcIndex->GetFileName(psBody->uiFile);
	szRight = mpcIndex->GetFileName(psOther->uiFile);
	szLeftSlash = strrchr(szLeft, '/');
	szRightSlash = strrchr(szRight, '/');
	if ((szLeftSlash == NULL) || (szRightSlash == NULL))
	{
		return (szLeftSlash == NULL) && (szRightSlash == NULL);
	}
	return ((szLeftSlash - szLeft) == (szRightSlash - szRight)) && (memcmp(szLeft, szRight, (size_t)(szLeftSlash - szLeft)) == 0);
}
