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

#include "BaseLib/FileUtil.h"
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "Analysis.h"
#include "RepeatedValueSet.h"


//A test and its values' hash, for sorting tests of the same set together.
struct SValueSetEntry
{
	uint64	ulHash;
	int32	iTest;
};

typedef CArrayTemplate<SValueSetEntry>	CArrayValueSetEntries;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareValueSetEntries(const void* pvLeft, const void* pvRight)
{
	SValueSetEntry*	psLeft;
	SValueSetEntry*	psRight;

	psLeft = (SValueSetEntry*)pvLeft;
	psRight = (SValueSetEntry*)pvRight;
	if (psLeft->ulHash != psRight->ulHash)
	{
		return (psLeft->ulHash < psRight->ulHash) ? -1 : 1;
	}
	if (psLeft->iTest != psRight->iTest)
	{
		return (psLeft->iTest < psRight->iTest) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedValueSet::GetName(void)
{
	return "RepeatedValueSet";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedValueSet::GetFinds(void)
{
	return "The same three or more values (enumerators, macros, strings or characters) tested together in several "
		"places: a `switch`'s case labels that return or set `true` or `false`, or a chain `e == A || e == B || "
		"e == C` (or `!=` joined by `&&`).  Two places, or three when all are in one file.  Sets of characters "
		"are compared only within one folder.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedValueSet::GetDo(void)
{
	return "Call the function that tests that set, which the finding names; if there is none, write one beside the "
		"values and call it in each place.";
}


//////////////////////////////////////////////////////////////////////////
//
// 70% of a sample were real before S6's changes; Review until measured
// again (Docs/ide/design/analysis.md).
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CRepeatedValueSet::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedValueSet::Inspect(CAnalysis* pcAnalysis)
{
	CArrayInt	aiCandidates;
	size		i;
	SValueTest*	psTest;

	mpcAnalysis = pcAnalysis;
	mcTests.Init(pcAnalysis->GetIndex());
	aiCandidates.Init();
	for (i = 0; i < mcTests.NumTests(); i++)
	{
		psTest = mcTests.GetTest(i);
		if (psTest->bTrueFalse && (psTest->iNumValues >= REPEATED_VALUE_SET_MINIMUM_VALUES))
		{
			aiCandidates.Add((int32)i);
		}
	}
	FindSets(&aiCandidates);
	aiCandidates.Kill();
	mcTests.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The candidates in groups of the same values, each group reported.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedValueSet::FindSets(CArrayInt* paiCandidates)
{
	CArrayValueSetEntries	asEntries;
	SValueSetEntry*			psEntry;
	CArrayInt				aiRun;
	CArrayInt				aiGroup;
	CArrayInt				aiLeft;
	size					i;
	size					j;
	size					k;
	SValueTest*				psFirst;
	SValueTest*				psTest;

	asEntries.Init();
	for (i = 0; i < paiCandidates->NumElements(); i++)
	{
		psEntry = asEntries.Add();
		psEntry->iTest = paiCandidates->GetValue(i);
		psEntry->ulHash = HashValues(mcTests.GetTest((size)psEntry->iTest));
	}
	asEntries.QuickSort(&CompareValueSetEntries);

	aiRun.Init();
	aiGroup.Init();
	aiLeft.Init();
	i = 0;
	while (i < asEntries.NumElements())
	{
		aiRun.ReInit();
		for (j = i; (j < asEntries.NumElements()) && (asEntries.Get(j)->ulHash == asEntries.Get(i)->ulHash); j++)
		{
			aiRun.Add(asEntries.Get(j)->iTest);
		}
		i = j;
		while (aiRun.NumElements() > 0)
		{
			psFirst = mcTests.GetTest((size)aiRun.GetValue(0));
			aiGroup.ReInit();
			aiLeft.ReInit();
			for (k = 0; k < aiRun.NumElements(); k++)
			{
				psTest = mcTests.GetTest((size)aiRun.GetValue(k));
				if (mcTests.SameValues(psFirst, psTest))
				{
					aiGroup.Add(aiRun.GetValue(k));
				}
				else
				{
					aiLeft.Add(aiRun.GetValue(k));
				}
			}
			if (IsCharacterSet(psFirst))
			{
				SplitByFolder(&aiGroup);
			}
			else
			{
				ReportGroup(&aiGroup, NULL);
			}
			aiRun.ReInit();
			aiRun.Add(aiLeft.GetData(), aiLeft.NumElements());
		}
	}
	aiLeft.Kill();
	aiGroup.Kill();
	aiRun.Kill();
	asEntries.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A character set's places, each folder's reported apart: two libraries
// testing for the same punctuation share no knowledge.  But a helper
// any code can call (IsShared) is named to every folder's places.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedValueSet::SplitByFolder(CArrayInt* paiGroup)
{
	CArrayInt	aiFolder;
	CArrayInt	aiLeft;
	CChars		szFolder;
	CChars		szOther;
	size		i;
	SValueTest*	psShared;
	SValueTest*	psTest;

	psShared = NULL;
	for (i = 0; i < paiGroup->NumElements(); i++)
	{
		psTest = mcTests.GetTest((size)paiGroup->GetValue(i));
		if (IsHelper(psTest) && IsShared(psTest) && (psShared == NULL))
		{
			psShared = psTest;
		}
	}

	aiFolder.Init();
	aiLeft.Init();
	while (paiGroup->NumElements() > 0)
	{
		szFolder.Init();
		GetFolder(mcTests.GetTest((size)paiGroup->GetValue(0)), &szFolder);
		aiFolder.ReInit();
		aiLeft.ReInit();
		for (i = 0; i < paiGroup->NumElements(); i++)
		{
			szOther.Init();
			GetFolder(mcTests.GetTest((size)paiGroup->GetValue(i)), &szOther);
			if (szOther.Equals(szFolder.Text()))
			{
				aiFolder.Add(paiGroup->GetValue(i));
			}
			else
			{
				aiLeft.Add(paiGroup->GetValue(i));
			}
			szOther.Kill();
		}
		szFolder.Kill();
		ReportGroup(&aiFolder, (psShared && (aiFolder.Find((int32)(psShared - mcTests.GetTest(0))) == ARRAY_ELEMENT_NOT_FOUND)) ? psShared : NULL);
		paiGroup->ReInit();
		paiGroup->Add(aiLeft.GetData(), aiLeft.NumElements());
	}
	aiLeft.Kill();
	aiFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A group of two or more places (three when all are in one file): a
// finding at each place that isn't the helper, naming the helper to call
// or the first other place; another helper of the same set is one to
// remove.  The helper kept is the first other files can call, else the
// first; psShared, one from another folder, is named when the group has
// none.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedValueSet::ReportGroup(CArrayInt* paiGroup, SValueTest* psShared)
{
	size			i;
	size			uiOthers;
	SValueTest*		psTest;
	SValueTest*		psHelper;
	SValueTest*		psOther;
	bool			bOneFile;
	CChars			szMessage;
	int32			iLine;
	int32			iColumn;
	SCPPIndexBody*	psBody;

	if ((paiGroup->NumElements() == 0) || ((paiGroup->NumElements() < 2) && (psShared == NULL)))
	{
		return;
	}
	SortTests(paiGroup);
	bOneFile = psShared == NULL;
	psHelper = NULL;
	for (i = 0; i < paiGroup->NumElements(); i++)
	{
		psTest = mcTests.GetTest((size)paiGroup->GetValue(i));
		if (psTest->iBody != mcTests.GetTest((size)paiGroup->GetValue(0))->iBody)
		{
			if (StringCompare(GetFileName(psTest), GetFileName(mcTests.GetTest((size)paiGroup->GetValue(0)))) != 0)
			{
				bOneFile = false;
			}
		}
		if (IsHelper(psTest) && ((psHelper == NULL) || (!IsShared(psHelper) && IsShared(psTest))))
		{
			psHelper = psTest;
		}
	}
	if (bOneFile && (paiGroup->NumElements() < 3))
	{
		return;
	}
	if (psHelper == NULL)
	{
		psHelper = psShared;
	}

	for (i = 0; i < paiGroup->NumElements(); i++)
	{
		psTest = mcTests.GetTest((size)paiGroup->GetValue(i));
		if (!mpcAnalysis->IsAnalysed(GetFileName(psTest)) || (psTest == psHelper))
		{
			continue;
		}
		szMessage.Init();
		AppendValues(psTest, &szMessage);
		if (psHelper && IsHelper(psTest))
		{
			psBody = mpcAnalysis->GetIndex()->GetBodies()->GetBody((size)psTest->iBody);
			szMessage.Insert(0, " tests ");
			szMessage.Insert(0, &psBody->szName);
			szMessage.Append(", as ");
			AppendPlace(psHelper, &szMessage);
			szMessage.Append(" does.  Keep one.");
		}
		else if (psHelper)
		{
			szMessage.Append(" is what ");
			AppendPlace(psHelper, &szMessage);
			szMessage.Append(" tests.  Call it.");
		}
		else
		{
			psOther = mcTests.GetTest((size)paiGroup->GetValue((i == 0) ? 1 : 0));
			uiOthers = paiGroup->NumElements() - 2;
			szMessage.Append(" is tested here and in ");
			AppendPlace(psOther, &szMessage);
			CAnalysis::AppendOtherPlaces(uiOthers, &szMessage);
			szMessage.Append(".  Write a function that tests it, beside the values, and call it in each place.");
		}
		mcTests.GetPlace(psTest, &iLine, &iColumn);
		mpcAnalysis->AddFinding(this, GetFileName(psTest), iLine, iColumn, szMessage.Text());
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A function whose body is the test: "{ return e == A || e == B || e ==
// C; }", in brackets or not, or a switch with little else whose case group returns true or
// false, and perhaps a return after it.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedValueSet::IsHelper(SValueTest* psTest)
{
	CCPPIndexBodies*	pcBodies;
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	int32				iTokens;
	int32				iOther;
	size				i;
	int32				iOwn;

	pcBodies = mpcAnalysis->GetIndex()->GetBodies();
	psBody = pcBodies->GetBody((size)psTest->iBody);
	iTokens = (int32)psBody->maiTokens.NumElements();
	if (psTest->eKind == VTK_Chain)
	{
		if ((iTokens < 4) || (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue(1)), "return") != 0) || (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)(iTokens - 2))), ";") != 0))
		{
			return false;
		}
		for (iOwn = 2; iOwn < psTest->iFirst; iOwn++)
		{
			if (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)iOwn)), "(") != 0)
			{
				return false;
			}
		}
		for (iOwn = psTest->iLast + 1; iOwn < iTokens - 2; iOwn++)
		{
			if (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)iOwn)), ")") != 0)
			{
				return false;
			}
		}
		return true;
	}

	iOther = iTokens - (psTest->iLast - psTest->iFirst + 1);
	if (iOther > REPEATED_VALUE_SET_HELPER_TOKENS)
	{
		return false;
	}
	iOwn = 0;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if (psStatement->iBlock != 0)
		{
			continue;
		}
		if (iOwn == 0)
		{
			if (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst)), "switch") != 0)
			{
				return false;
			}
		}
		else if (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst)), "return") != 0)
		{
			return false;
		}
		iOwn++;
	}
	return (iOwn == 1) || (iOwn == 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A helper other files can call: one a header defines, or a class's
// member.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedValueSet::IsShared(SValueTest* psTest)
{
	CChars			szName;
	SCPPIndexBody*	psBody;

	psBody = mpcAnalysis->GetIndex()->GetBodies()->GetBody((size)psTest->iBody);
	if (psBody->szName.Contains("::"))
	{
		return true;
	}
	szName.Fake(GetFileName(psTest));
	return szName.EndsWithIgnoreCase(".h") || szName.EndsWithIgnoreCase(".hpp");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedValueSet::IsCharacterSet(SValueTest* psTest)
{
	int32	i;

	for (i = 0; i < psTest->iNumValues; i++)
	{
		if (mcTests.GetTextKind(mcTests.GetValue(psTest, i)) != VXK_Character)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CRepeatedValueSet::HashValues(SValueTest* psTest)
{
	uint64	ulHash;
	int32	i;

	ulHash = 0xCBF29CE484222325ULL;
	for (i = 0; i < psTest->iNumValues; i++)
	{
		ulHash ^= (uint64)(uint32)mcTests.GetValue(psTest, i);
		ulHash *= 0x100000001B3ULL;
	}
	return ulHash;
}


//////////////////////////////////////////////////////////////////////////
//
// "{A, B, C}": the first five in order of name, then how many more.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedValueSet::AppendValues(SValueTest* psTest, CChars* pszDest)
{
	CArrayInt	aiOrder;
	int32		i;
	size		j;
	int32		iValue;

	aiOrder.Init();
	for (i = 0; i < psTest->iNumValues; i++)
	{
		iValue = mcTests.GetValue(psTest, i);
		for (j = aiOrder.NumElements(); (j > 0) && (StringCompare(mcTests.GetValueText(iValue), mcTests.GetValueText(aiOrder.GetValue(j - 1))) < 0); j--)
		{
		}
		aiOrder.InsertAt(iValue, j);
	}
	pszDest->Append('{');
	for (i = 0; (i < psTest->iNumValues) && (i < 5); i++)
	{
		if (i > 0)
		{
			pszDest->Append(", ");
		}
		pszDest->Append(mcTests.GetValueText(aiOrder.GetValue((size)i)));
	}
	if (psTest->iNumValues > 5)
	{
		pszDest->Append(" and ");
		pszDest->Append(psTest->iNumValues - 5);
		pszDest->Append(" more");
	}
	pszDest->Append('}');
	aiOrder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "IsKeyword (Token.h:12)": a test's function, file and line.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedValueSet::AppendPlace(SValueTest* psTest, CChars* pszDest)
{
	SCPPIndexBody*	psBody;
	int32			iLine;
	int32			iColumn;

	psBody = mpcAnalysis->GetIndex()->GetBodies()->GetBody((size)psTest->iBody);
	mcTests.GetPlace(psTest, &iLine, &iColumn);
	CAnalysis::AppendPlace(psBody->szName.Text(), GetFileName(psTest), iLine, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedValueSet::GetFolder(SValueTest* psTest, CChars* pszDest)
{
	const char*	szFile;
	const char*	szSlash;

	szFile = GetFileName(psTest);
	szSlash = FindLastPathSeparator(szFile);
	pszDest->Append(szFile, szSlash ? (size)(szSlash - szFile) : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedValueSet::GetFileName(SValueTest* psTest)
{
	SCPPIndexBody*	psBody;

	psBody = mpcAnalysis->GetIndex()->GetBodies()->GetBody((size)psTest->iBody);
	return mpcAnalysis->GetIndex()->GetFileName(psBody->uiFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The tests in order of file, line and column.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedValueSet::SortTests(CArrayInt* paiTests)
{
	size	i;
	size	j;
	int32	iTest;

	for (i = 1; i < paiTests->NumElements(); i++)
	{
		iTest = paiTests->GetValue(i);
		for (j = i; (j > 0) && (CompareTests(mcTests.GetTest((size)iTest), mcTests.GetTest((size)paiTests->GetValue(j - 1))) < 0); j--)
		{
			paiTests->SetValue(j, paiTests->GetValue(j - 1));
		}
		paiTests->SetValue(j, iTest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CRepeatedValueSet::CompareTests(SValueTest* psLeft, SValueTest* psRight)
{
	int32	iLeftLine;
	int32	iRightLine;
	int32	iLeftColumn;
	int32	iRightColumn;

	mcTests.GetPlace(psLeft, &iLeftLine, &iLeftColumn);
	mcTests.GetPlace(psRight, &iRightLine, &iRightColumn);
	return CAnalysis::ComparePlaces(GetFileName(psLeft), iLeftLine, iLeftColumn, GetFileName(psRight), iRightLine, iRightColumn);
}
