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
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "BaseLib/StringHelper.h"
#include "Analysis.h"
#include "DuplicatedCode.h"


//////////////////////////////////////////////////////////////////////////
//
// Groups by score, most first (pvContext is the scores, by group).
//
//////////////////////////////////////////////////////////////////////////
static int CompareDuplicateGroupScores(const void* pvLeft, const void* pvRight, void* pvContext)
{
	int*	aiScores;
	int		iLeft;
	int		iRight;

	aiScores = (int*)pvContext;
	iLeft = aiScores[*((int*)pvLeft)];
	iRight = aiScores[*((int*)pvRight)];
	return (iLeft > iRight) ? -1 : ((iLeft < iRight) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareDuplicateWindows(const void* pvLeft, const void* pvRight)
{
	SDuplicateWindow*	psLeft;
	SDuplicateWindow*	psRight;

	psLeft = (SDuplicateWindow*)pvLeft;
	psRight = (SDuplicateWindow*)pvRight;
	if (psLeft->ulHash != psRight->ulHash)
	{
		return (psLeft->ulHash < psRight->ulHash) ? -1 : 1;
	}
	if (psLeft->iBody != psRight->iBody)
	{
		return (psLeft->iBody < psRight->iBody) ? -1 : 1;
	}
	if (psLeft->iStatement != psRight->iStatement)
	{
		return (psLeft->iStatement < psRight->iStatement) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint64 MixDuplicateHash(uint64 uiHash, uint64 uiValue)
{
	uiHash ^= uiValue + 0x9E3779B97F4A7C15ULL + (uiHash << 6) + (uiHash >> 2);
	return uiHash * 0x100000001B3ULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The places' key: equal for groups of the same places.
//
//////////////////////////////////////////////////////////////////////////
static int64 GetDuplicatePlacesKey(CArrayDuplicatePlaces* pasPlaces, CArrayInt* paiStatements)
{
	uint64				ulHash;
	size				i;
	SDuplicatePlace*	psPlace;

	ulHash = 0xCBF29CE484222325ULL;
	for (i = 0; i < pasPlaces->NumElements(); i++)
	{
		psPlace = pasPlaces->Get(i);
		ulHash = MixDuplicateHash(ulHash, (uint64)(uint32)psPlace->iBody);
		ulHash = MixDuplicateHash(ulHash, (uint64)(uint32)(paiStatements ? paiStatements->GetValue(i) : psPlace->iStatement));
	}
	return (int64)ulHash;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::Init(void)
{
	CInspection::Init();
	mpcIndex = NULL;
	mpcBodies = NULL;
	mbLiteralsFree = true;
	maiWholeClass.Init();
	masGroups.Init();
	maiBoilerplateStart.Init();
	mabBoilerplate.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::Kill(void)
{
	KillGroups(&masGroups);
	mabBoilerplate.Kill();
	maiBoilerplateStart.Kill();
	maiWholeClass.Kill();
	CInspection::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::KillGroups(CArrayDuplicateGroups* pasGroups)
{
	size	i;

	for (i = 0; i < pasGroups->NumElements(); i++)
	{
		pasGroups->Get(i)->masPlaces.Kill();
	}
	pasGroups->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDuplicatedCode::GetName(void)
{
	return "DuplicatedCode";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDuplicatedCode::GetFinds(void)
{
	return "A function's body, or a run of six or more statements, written again elsewhere: the same but for the "
		"names of its parameters and local variables and its literals (another number for a number, another "
		"string for a string).  In a test's file the literals must be the same too, and its tests, the functions "
		"whose names start Test, and `main` aren't checked.  Declarations that set nothing "
		"(`CChars sz;`), calls like `sz.Init();` and the statements inside a macro don't count towards the six: a "
		"macro's use is one statement.  An overload isn't a copy of the function it overloads: two functions of "
		"one name whose parameters differ.  Where copies overlap, the biggest is listed; the rest show once it "
		"is fixed.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDuplicatedCode::GetDo(void)
{
	return "Keep one and call it from the others ([Merge Duplicates](refactoring/merge-duplicates.md)), or [Extract "
		"Method](refactoring/extract.md#extract-method) from one copy and call that.";
}


//////////////////////////////////////////////////////////////////////////
//
// Measured 2026-12-07: 20 of 20 findings sampled in HCP65-IDE and 19 of
// 20 in CommonLibraries were code written again (Docs/ide/design/
// analysis.md).
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CDuplicatedCode::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// The whole bodies written again, then the runs of statements (where
// groups overlap, the biggest only), a finding at each place naming
// another.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::Inspect(CAnalysis* pcAnalysis)
{
	CArrayFunctionPlaces	asFunctions;

	KillGroups(&masGroups);
	masGroups.Init();
	maiWholeClass.ReInit();
	mpcIndex = pcAnalysis->GetIndex();
	mpcBodies = mpcIndex->GetBodies();

	FindBoilerplate();
	FindWholeBodies();
	FindRuns();
	KeepTestsLiterals(pcAnalysis);
	asFunctions.Init();
	CAnalysis::FindFunctionPlaces(mpcIndex, &asFunctions);
	DropWholeRuns();
	DropOverlapping();
	DropOverloads(&asFunctions);
	Report(pcAnalysis, &asFunctions);
	asFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Bodies of DUPLICATED_CODE_MINIMUM_TOKENS or more, between their
// braces and boilerplate not counted, grouped by their hash and then
// matched.  A test's isn't one (IsTest).
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::FindWholeBodies(void)
{
	CArrayDuplicateWindows	asWindows;
	CArrayDuplicateGroups	asGroups;
	SDuplicateWindow*		psWindow;
	SCPPIndexBody*			psBody;
	SDuplicateGroup*		psGroup;
	size					i;
	size					j;
	int32					iTokens;

	asWindows.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		maiWholeClass.Add(-1);
		psBody = mpcBodies->GetBody(i);
		iTokens = (int32)psBody->maiTokens.NumElements();
		if (IsTest(psBody) || (CountMeaningfulTokens(psBody) < DUPLICATED_CODE_MINIMUM_TOKENS))
		{
			continue;
		}
		psWindow = asWindows.Add();
		psWindow->ulHash = HashTokens(psBody, 0, iTokens - 1);
		psWindow->iBody = (int32)i;
		psWindow->iStatement = -1;
		psWindow->iCount = 0;
	}
	asGroups.Init();
	GroupWindows(&asWindows, &asGroups);
	asWindows.Kill();

	for (i = 0; i < asGroups.NumElements(); i++)
	{
		psGroup = masGroups.Add();
		memcpy(psGroup, asGroups.Get(i), sizeof(SDuplicateGroup));
		psGroup->bWhole = true;
		psGroup->bDropped = false;
		for (j = 0; j < psGroup->masPlaces.NumElements(); j++)
		{
			maiWholeClass.SetValue((size)psGroup->masPlaces.Get(j)->iBody, (int)(masGroups.NumElements() - 1));
		}
	}
	asGroups.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function is a test: one in a test's file (CAnalysis::
// IsTestFile) whose own name, after its class's, starts with the word
// Test (TestListAdd, Test65C64Load; not Tester or Testing), or the test
// program's main.  A test is written out step by step, much as the test
// before it is, and a main starts and ends what its tests use as every
// test program's does, so neither is reported nor a copy of anything.
// What a test's file has besides, its helpers and the classes it makes,
// is checked as other code is, and so is a function named Test in code
// that is no test's.
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsTestFunction(const char* szFileName, const char* szName)
{
	size	uiName;
	size	uiOpen;

	uiName = CAnalysis::FindFunctionName(szName, &uiOpen);
	if ((StringCompare(szName, "main") != 0) && !(StringStartsWith(&szName[uiName], "Test") && ((szName[uiName + 4] < 'a') || (szName[uiName + 4] > 'z'))))
	{
		return false;
	}
	return CAnalysis::IsTestFile(szFileName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsTest(SCPPIndexBody* psBody)
{
	return IsTestFunction(mpcIndex->GetFileName(psBody->uiFile), psBody->szName.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The runs: the shortest run long enough from each statement (a window),
// grouped by hash and matched, then each group of windows chained to the
// group of the next statements' windows at the same places, as far as
// the same places go on.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::FindRuns(void)
{
	CArrayDuplicateWindows	asWindows;
	CArrayDuplicateGroups	asWindowGroups;

	asWindows.Init();
	AddWindows(&asWindows);
	asWindowGroups.Init();
	GroupWindows(&asWindows, &asWindowGroups);
	asWindows.Kill();
	ChainGroups(&asWindowGroups);
	KillGroups(&asWindowGroups);
}


//////////////////////////////////////////////////////////////////////////
//
// From each statement, the fewest statements of its block that are
// DUPLICATED_CODE_MINIMUM_STATEMENTS (those inside them counted) and
// DUPLICATED_CODE_MINIMUM_TOKENS, if the block has as many after it.
// Boilerplate (IsBoilerplate) neither starts one nor counts: every
// function's is alike once its locals are renamed.  A test has none
// (IsTest).
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::AddWindows(CArrayDuplicateWindows* pasDest)
{
	size				i;
	size				j;
	size				k;
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psFirst;
	SCPPIndexStatement*	psStatement;
	int32				iSize;
	int32				iTokens;
	SDuplicateWindow*	psWindow;
	size				uiStatements;

	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		uiStatements = IsTest(psBody) ? 0 : psBody->masStatements.NumElements();
		for (j = 0; j < uiStatements; j++)
		{
			psFirst = psBody->masStatements.Get(j);
			if (IsBoilerplate(psBody, psFirst))
			{
				continue;
			}
			iSize = 0;
			iTokens = 0;
			for (k = j; k < uiStatements; k++)
			{
				psStatement = psBody->masStatements.Get(k);
				if (psStatement->iBlock != psFirst->iBlock)
				{
					break;
				}
				if (IsBoilerplate(psBody, psStatement))
				{
					continue;
				}
				iSize += psStatement->iSize;
				iTokens += psStatement->iLast - psStatement->iFirst + 1;
				if ((iSize >= DUPLICATED_CODE_MINIMUM_STATEMENTS) && (iTokens >= DUPLICATED_CODE_MINIMUM_TOKENS))
				{
					psWindow = pasDest->Add();
					psWindow->ulHash = HashTokens(psBody, psFirst->iFirst, psStatement->iLast);
					psWindow->iBody = (int32)i;
					psWindow->iStatement = (int32)j;
					psWindow->iCount = (int32)(k - j + 1);
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The windows of each hash split into groups that match (Matches), a
// window that overlaps one of its group's in the same body left out.
// Groups of two or more places go in pasDest.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::GroupWindows(CArrayDuplicateWindows* pasWindows, CArrayDuplicateGroups* pasDest)
{
	size				i;
	size				uiStart;
	size				j;
	size				k;
	size				uiGroups;
	SDuplicateWindow*	psWindow;
	SDuplicatePlace		sPlace;
	SDuplicateGroup*	psGroup;
	bool				bPlaced;
	bool				bOverlaps;

	pasWindows->TimSort(CompareDuplicateWindows);
	uiStart = 0;
	while (uiStart < pasWindows->NumElements())
	{
		uiGroups = pasDest->NumElements();
		for (i = uiStart; (i < pasWindows->NumElements()) && (pasWindows->Get(i)->ulHash == pasWindows->Get(uiStart)->ulHash); i++)
		{
			psWindow = pasWindows->Get(i);
			sPlace.iBody = psWindow->iBody;
			sPlace.iStatement = psWindow->iStatement;
			sPlace.iCount = psWindow->iCount;
			bPlaced = false;
			for (j = uiGroups; j < pasDest->NumElements(); j++)
			{
				psGroup = pasDest->Get(j);
				if (!Matches(psGroup->masPlaces.Get(0), &sPlace))
				{
					continue;
				}
				bOverlaps = false;
				for (k = 0; k < psGroup->masPlaces.NumElements(); k++)
				{
					if (Overlaps(psGroup->masPlaces.Get(k), &sPlace))
					{
						bOverlaps = true;
						break;
					}
				}
				if (!bOverlaps)
				{
					psGroup->masPlaces.Add(&sPlace);
				}
				bPlaced = true;
				break;
			}
			if (!bPlaced)
			{
				psGroup = pasDest->Add();
				psGroup->masPlaces.Init();
				psGroup->masPlaces.Add(&sPlace);
				psGroup->bWhole = false;
				psGroup->bDropped = false;
			}
		}

		//The groups of one place aren't kept.
		for (j = pasDest->NumElements(); j > uiGroups; j--)
		{
			psGroup = pasDest->Get(j - 1);
			if (psGroup->masPlaces.NumElements() < 2)
			{
				psGroup->masPlaces.Kill();
				pasDest->RemoveAt(j - 1, true);
			}
		}
		uiStart = i;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each group of windows whose places, a statement on, are another
// group's (in the same blocks) goes on into it: a chain of them is one
// run at each of its places, from its first group's window to its last's.
// A statement on is the next that isn't boilerplate (NextCounted), as no
// window starts at boilerplate: a run doesn't end at a "break;".
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::ChainGroups(CArrayDuplicateGroups* pasWindowGroups)
{
	CHashMapLongTemplate<int32>	cKeys;
	CArrayInt					aiNext;
	CArrayInt					aiHasPrevious;
	size						i;
	size						j;
	int32*						piGroup;
	int32						iGroup;
	SDuplicateGroup*			psGroup;
	SDuplicateGroup*			psNext;
	SDuplicateGroup*			psLast;
	SDuplicateGroup*			psRun;
	SDuplicatePlace*			psPlace;
	SDuplicatePlace*			psNextPlace;
	bool						bSame;
	CArrayInt					aiNextStatements;

	cKeys.Init();
	for (i = 0; i < pasWindowGroups->NumElements(); i++)
	{
		iGroup = (int32)i;
		cKeys.Put(GetDuplicatePlacesKey(&pasWindowGroups->Get(i)->masPlaces, NULL), &iGroup);
	}
	aiNextStatements.Init();
	aiNext.Init();
	aiHasPrevious.Init();
	for (i = 0; i < pasWindowGroups->NumElements(); i++)
	{
		aiNext.Add(-1);
		aiHasPrevious.Add(0);
	}
	for (i = 0; i < pasWindowGroups->NumElements(); i++)
	{
		psGroup = pasWindowGroups->Get(i);
		aiNextStatements.ReInit();
		for (j = 0; j < psGroup->masPlaces.NumElements(); j++)
		{
			psPlace = psGroup->masPlaces.Get(j);
			aiNextStatements.Add(NextCounted(mpcBodies->GetBody((size)psPlace->iBody), psPlace->iStatement));
		}
		piGroup = cKeys.Get(GetDuplicatePlacesKey(&psGroup->masPlaces, &aiNextStatements));
		if ((piGroup == NULL) || (*piGroup == (int32)i))
		{
			continue;
		}
		psNext = pasWindowGroups->Get((size)*piGroup);
		if (psNext->masPlaces.NumElements() != psGroup->masPlaces.NumElements())
		{
			continue;
		}
		bSame = true;
		for (j = 0; j < psGroup->masPlaces.NumElements(); j++)
		{
			psPlace = psGroup->masPlaces.Get(j);
			psNextPlace = psNext->masPlaces.Get(j);
			if ((psNextPlace->iBody != psPlace->iBody) || (psNextPlace->iStatement != aiNextStatements.GetValue(j)))
			{
				bSame = false;
				break;
			}
		}
		if (bSame)
		{
			aiNext.SetValue(i, *piGroup);
			aiHasPrevious.SetValue((size)*piGroup, 1);
		}
	}

	for (i = 0; i < pasWindowGroups->NumElements(); i++)
	{
		if (aiHasPrevious.GetValue(i))
		{
			continue;
		}
		psGroup = pasWindowGroups->Get(i);
		psLast = psGroup;
		for (iGroup = aiNext.GetValue(i); iGroup >= 0; iGroup = aiNext.GetValue((size)iGroup))
		{
			psLast = pasWindowGroups->Get((size)iGroup);
		}
		psRun = masGroups.Add();
		psRun->masPlaces.Init();
		psRun->bWhole = false;
		psRun->bDropped = false;
		for (j = 0; j < psGroup->masPlaces.NumElements(); j++)
		{
			psPlace = psRun->masPlaces.Add();
			*psPlace = *psGroup->masPlaces.Get(j);
			psPlace->iCount = psLast->masPlaces.Get(j)->iStatement + psLast->masPlaces.Get(j)->iCount - psPlace->iStatement;
		}
		VerifyGroup(psRun);
	}
	aiNextStatements.Kill();
	aiHasPrevious.Kill();
	aiNext.Kill();
	cKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The next statement after iStatement in its block that isn't
// boilerplate, -1 if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CDuplicatedCode::NextCounted(SCPPIndexBody* psBody, int32 iStatement)
{
	size				i;
	SCPPIndexStatement*	psFrom;
	SCPPIndexStatement*	psStatement;

	psFrom = psBody->masStatements.Get((size)iStatement);
	for (i = (size)iStatement + 1; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if (psStatement->iBlock != psFrom->iBlock)
		{
			return -1;
		}
		if (!IsBoilerplate(psBody, psStatement))
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A chained run's places that don't match its first over the whole run,
// or overlap one before them in the same body, taken out; dropped if
// fewer than two are left.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::VerifyGroup(SDuplicateGroup* psGroup)
{
	size	i;
	size	j;
	bool	bKeep;

	for (i = psGroup->masPlaces.NumElements(); i > 1; i--)
	{
		bKeep = Matches(psGroup->masPlaces.Get(0), psGroup->masPlaces.Get(i - 1));
		for (j = 0; bKeep && (j < i - 1); j++)
		{
			if (Overlaps(psGroup->masPlaces.Get(j), psGroup->masPlaces.Get(i - 1)))
			{
				bKeep = false;
			}
		}
		if (!bKeep)
		{
			psGroup->masPlaces.RemoveAt(i - 1, true);
		}
	}
	if (psGroup->masPlaces.NumElements() < 2)
	{
		psGroup->bDropped = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A group with a place in a test keeps only the places whose literals are
// the same as its first's: a test written
// again with other values is how tests are written.  Elsewhere a literal
// may be another of its kind (question 2).  A whole body taken out is no
// longer of its group.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::KeepTestsLiterals(CAnalysis* pcAnalysis)
{
	size				i;
	size				j;
	SDuplicateGroup*	psGroup;
	SDuplicatePlace*	psPlace;
	bool				bTest;
	bool				bLiteralsFree;

	if (!mbLiteralsFree)
	{
		return;
	}
	bLiteralsFree = mbLiteralsFree;
	mbLiteralsFree = false;
	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		if (psGroup->bDropped)
		{
			continue;
		}
		bTest = false;
		for (j = 0; !bTest && (j < psGroup->masPlaces.NumElements()); j++)
		{
			bTest = CAnalysis::IsTestFile(pcAnalysis->GetIndex()->GetFileName(mpcBodies->GetBody((size)psGroup->masPlaces.Get(j)->iBody)->uiFile));
		}
		if (!bTest)
		{
			continue;
		}
		for (j = psGroup->masPlaces.NumElements(); j > 1; j--)
		{
			psPlace = psGroup->masPlaces.Get(j - 1);
			if (!Matches(psGroup->masPlaces.Get(0), psPlace))
			{
				if (psGroup->bWhole)
				{
					maiWholeClass.SetValue((size)psPlace->iBody, -1);
				}
				psGroup->masPlaces.RemoveAt(j - 1, true);
			}
		}
		if (psGroup->masPlaces.NumElements() < 2)
		{
			psGroup->bDropped = true;
			if (psGroup->bWhole)
			{
				maiWholeClass.SetValue((size)psGroup->masPlaces.Get(0)->iBody, -1);
			}
		}
	}
	mbLiteralsFree = bLiteralsFree;
}


//////////////////////////////////////////////////////////////////////////
//
// An overload isn't a copy of the function it overloads: of a group of
// whole bodies, those with one name (CCodabase::Add) and parameters that
// differ (their keys do) are left with the first of them.  Such bodies
// pass their arguments on to a call that is overloaded too, so one body
// can't be written for them all.  Two functions of one name with the same
// parameters, a static function of two files, are copies as any are.  An
// operator has no symbol to tell it by: two of one name in one file are
// overloads, as a file can't define one function twice.  A group left with
// one place is dropped.  This is done last, after the
// group has had its bodies (DropWholeRuns, DropOverlapping), so the runs
// inside two overloads aren't reported in its place.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::DropOverloads(CArrayFunctionPlaces* pasFunctions)
{
	size				i;
	size				j;
	size				k;
	SDuplicateGroup*	psGroup;
	SCPPIndexBody*		psBody;
	SCPPIndexBody*		psKept;
	CCPPIndexSymbol*	pcSymbol;
	CCPPIndexSymbol*	pcKept;
	bool				bOverload;

	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		if (!psGroup->bWhole || psGroup->bDropped)
		{
			continue;
		}
		for (j = 1; j < psGroup->masPlaces.NumElements(); j++)
		{
			psBody = mpcBodies->GetBody((size)psGroup->masPlaces.Get(j)->iBody);
			pcSymbol = CAnalysis::FindBodyFunction(mpcIndex, pasFunctions, psBody);
			bOverload = false;
			for (k = 0; !bOverload && (k < j); k++)
			{
				psKept = mpcBodies->GetBody((size)psGroup->masPlaces.Get(k)->iBody);
				if (psKept->szName.Equals(psBody->szName))
				{
					pcKept = CAnalysis::FindBodyFunction(mpcIndex, pasFunctions, psKept);
					if ((pcKept != NULL) && (pcSymbol != NULL))
					{
						bOverload = !pcKept->mszKey.Equals(pcSymbol->mszKey);
					}
					else
					{
						bOverload = psKept->uiFile == psBody->uiFile;
					}
				}
			}
			if (bOverload)
			{
				psGroup->masPlaces.RemoveAt(j, true);
				j--;
			}
		}
		if (psGroup->masPlaces.NumElements() < 2)
		{
			psGroup->bDropped = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A run that is the whole of each of its bodies, which are a group of
// whole bodies, is that group's: dropped.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::DropWholeRuns(void)
{
	size				i;
	size				j;
	SDuplicateGroup*	psGroup;
	SDuplicatePlace*	psPlace;
	int					iClass;
	bool				bWhole;

	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		if (psGroup->bWhole || psGroup->bDropped)
		{
			continue;
		}
		iClass = maiWholeClass.GetValue((size)psGroup->masPlaces.Get(0)->iBody);
		bWhole = iClass >= 0;
		for (j = 0; bWhole && (j < psGroup->masPlaces.NumElements()); j++)
		{
			psPlace = psGroup->masPlaces.Get(j);
			bWhole = IsWholeBlock(psPlace) && (maiWholeClass.GetValue((size)psPlace->iBody) == iClass);
		}
		if (bWhole)
		{
			psGroup->bDropped = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where groups overlap (a run inside a whole body or a longer run, or
// the same statements matched at another alignment), only the one of
// most tokens times places is kept: the others are its parts, or show
// again once it is fixed.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::DropOverlapping(void)
{
	CArrayInt			aiOrder;
	CArrayInt			aiScores;
	CArrayTemplate<CArrayInt>	aaiTaken;	//Each body's places kept, pairs of their first and last tokens.
	size				i;
	size				j;
	size				k;
	SDuplicateGroup*	psGroup;
	SDuplicatePlace*	psPlace;
	CArrayInt*			paiTaken;
	int32				iFirst;
	int32				iLast;
	int32				iTokens;
	bool				bOverlaps;

	aiOrder.Init();
	aiScores.Init();
	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		GetSpan(psGroup->masPlaces.Get(0), &iFirst, &iLast);
		iTokens = iLast - iFirst + 1;
		aiScores.Add(iTokens * (int)psGroup->masPlaces.NumElements());
		if (psGroup->bDropped)
		{
			continue;
		}
		aiOrder.Add((int)i);
	}
	//By score, most first; groups of one score kept in their order.
	aiOrder.TimSort(&CompareDuplicateGroupScores, aiScores.GetData());

	aaiTaken.Init();
	aaiTaken.GrowToAtLeastNumElements(mpcBodies->NumBodies(), false);
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		aaiTaken.Get(i)->Init();
	}
	for (i = 0; i < aiOrder.NumElements(); i++)
	{
		psGroup = masGroups.Get((size)aiOrder.GetValue(i));
		bOverlaps = false;
		for (j = 0; !bOverlaps && (j < psGroup->masPlaces.NumElements()); j++)
		{
			psPlace = psGroup->masPlaces.Get(j);
			GetSpan(psPlace, &iFirst, &iLast);
			paiTaken = aaiTaken.Get((size)psPlace->iBody);
			for (k = 0; k + 1 < paiTaken->NumElements(); k += 2)
			{
				if ((iFirst <= paiTaken->GetValue(k + 1)) && (paiTaken->GetValue(k) <= iLast))
				{
					bOverlaps = true;
					break;
				}
			}
		}
		if (bOverlaps)
		{
			psGroup->bDropped = true;
			continue;
		}
		for (j = 0; j < psGroup->masPlaces.NumElements(); j++)
		{
			psPlace = psGroup->masPlaces.Get(j);
			GetSpan(psPlace, &iFirst, &iLast);
			paiTaken = aaiTaken.Get((size)psPlace->iBody);
			paiTaken->Add(iFirst);
			paiTaken->Add(iLast);
		}
	}
	for (i = 0; i < aaiTaken.NumElements(); i++)
	{
		aaiTaken.Get(i)->Kill();
	}
	aaiTaken.Kill();
	aiScores.Kill();
	aiOrder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at each place of each group left, naming the first other
// place in order of file and line, how many more there are, and what
// literals differ between the two.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::Report(CAnalysis* pcAnalysis, CArrayFunctionPlaces* pasFunctions)
{
	size				i;
	size				j;
	SDuplicateGroup*	psGroup;
	SDuplicatePlace*	psPlace;
	SDuplicatePlace*	psOther;
	SCPPIndexBody*		psBody;
	CChars				szMessage;
	size				uiOthers;
	int32				iLine;
	int32				iColumn;
	int32				iOtherLine;
	int32				iOtherColumn;
	SInspectionFinding*	psFinding;
	CArrayInt				aiFindings;

	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		if (psGroup->bDropped)
		{
			continue;
		}
		SortPlaces(pcAnalysis, &psGroup->masPlaces);
		aiFindings.Init();
		for (j = 0; j < psGroup->masPlaces.NumElements(); j++)
		{
			psPlace = psGroup->masPlaces.Get(j);
			psBody = mpcBodies->GetBody((size)psPlace->iBody);
			psOther = psGroup->masPlaces.Get((j == 0) ? 1 : 0);
			uiOthers = psGroup->masPlaces.NumElements() - 2;

			szMessage.Init();
			if (psGroup->bWhole)
			{
				szMessage.Append(psBody->szName.Text());
				szMessage.Append("'s body is the same as ");
				AppendPlace(pcAnalysis, psOther, &szMessage);
			}
			else
			{
				szMessage.Append("These ");
				szMessage.Append(CountStatements(psPlace));
				szMessage.Append(" statements of ");
				szMessage.Append(psBody->szName.Text());
				szMessage.Append(" are also in ");
				AppendPlace(pcAnalysis, psOther, &szMessage);
			}
			CAnalysis::AppendOtherPlaces(uiOthers, &szMessage);
			if (psGroup->bWhole)
			{
				szMessage.Append(".  Keep one and call it from the others.");
			}
			else
			{
				szMessage.Append(".  Extract them into a function and call it in each place (Extract Method).");
			}
			AppendLiteralsDiffering(psPlace, psOther, &szMessage);
			GetPlace(psPlace, &iLine, &iColumn);
			psFinding = pcAnalysis->AddBodyFinding(this, psBody, iLine, iColumn, szMessage.Text());
			aiFindings.Add(psFinding ? (int)(pcAnalysis->NumFindings() - 1) : -1);
			if (uiOthers == 0)
			{
				GetPlace(psOther, &iOtherLine, &iOtherColumn);
				CAnalysis::SetFindingPair(psFinding, mpcBodies->GetBody((size)psOther->iBody), iOtherLine, iOtherColumn);
			}
			szMessage.Kill();
		}
		GiveFixes(pcAnalysis, pasFunctions, psGroup, &aiFindings);
		aiFindings.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Merge Duplicates for a group's findings (their indices in the analysis,
// by place; -1 for one not made): each is of the copies whose literals are
// the same as its own, or differ in few enough to be parameters
// (CountLiteralParameters), its own first and then in the group's order.  A
// copy a //noinspection comment keeps, or whose function the index hasn't
// (FindBodyFunction), is in none; one left alone has no fix.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::GiveFixes(CAnalysis* pcAnalysis, CArrayFunctionPlaces* pasFunctions, SDuplicateGroup* psGroup, CArrayInt* paiFindings)
{
	CArrayInt			aiMergeable;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexBody*		psBody;
	SDuplicatePlace*	psPlace;
	SDuplicatePlace*	psOther;
	SInspectionFinding*	psFinding;
	CChars				szKeys;
	CChars				szStatements;
	size				i;
	size				j;
	size				k;
	size				uiCopies;
	int32				iLine;
	int32				iColumn;

	aiMergeable.Init();
	for (i = 0; i < psGroup->masPlaces.NumElements(); i++)
	{
		psPlace = psGroup->masPlaces.Get(i);
		psBody = mpcBodies->GetBody((size)psPlace->iBody);
		GetPlace(psPlace, &iLine, &iColumn);
		pcSymbol = (paiFindings->GetValue(i) != -1) && !pcAnalysis->IsPlaceSuppressed(GetName(), (int32)psBody->uiFile, iLine, iColumn) ? CAnalysis::FindBodyFunction(pcAnalysis->GetIndex(), pasFunctions, psBody) : NULL;
		aiMergeable.Add(pcSymbol ? 1 : 0);
	}
	for (i = 0; i < psGroup->masPlaces.NumElements(); i++)
	{
		if (aiMergeable.GetValue(i) == 0)
		{
			continue;
		}
		psPlace = psGroup->masPlaces.Get(i);
		szKeys.Init();
		szStatements.Init();
		uiCopies = 0;
		for (k = 0; k < psGroup->masPlaces.NumElements(); k++)
		{
			//Its own first, then the others in their order.
			j = (k == 0) ? i : ((k <= i) ? (k - 1) : k);
			psOther = psGroup->masPlaces.Get(j);
			if ((aiMergeable.GetValue(j) == 0) || ((j != i) && (CountLiteralParameters(psPlace, psOther) > DUPLICATED_CODE_MAXIMUM_LITERALS)))
			{
				continue;
			}
			pcSymbol = CAnalysis::FindBodyFunction(pcAnalysis->GetIndex(), pasFunctions, mpcBodies->GetBody((size)psOther->iBody));
			szKeys.Append((uiCopies > 0) ? "\n" : "")->Append(pcSymbol->mszKey);
			if (!psGroup->bWhole)
			{
				szStatements.Append((uiCopies > 0) ? "\n" : "")->Append(psOther->iStatement)->Append(' ')->Append(psOther->iCount)->Append(' ');
				szStatements.AppendHexLower(HashRun(mpcBodies, mpcBodies->GetBody((size)psOther->iBody), (size)psOther->iStatement, (size)psOther->iCount));
			}
			uiCopies++;
		}
		if (uiCopies > 1)
		{
			psFinding = pcAnalysis->GetFinding((size)paiFindings->GetValue(i));
			psFinding->eFix = IF_MergeDuplicates;
			psFinding->szSymbol.Set(szKeys);
			psFinding->szStatements.Set(szStatements);
		}
		szStatements.Kill();
		szKeys.Kill();
	}
	aiMergeable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many parameters two places would take to be one function: one for
// every literal that is one thing in the first and another in the second,
// however many places have the two.
//
//////////////////////////////////////////////////////////////////////////
size CDuplicatedCode::CountLiteralParameters(SDuplicatePlace* psFirst, SDuplicatePlace* psSecond)
{
	SCPPIndexBody*	psFirstBody;
	SCPPIndexBody*	psSecondBody;
	CArrayInt		aiPairs;
	size			uiParameters;
	size			j;
	int32			iFirst;
	int32			iLast;
	int32			iSecond;
	int32			iSecondLast;
	int32			iHere;
	int32			iThere;
	int32			i;

	psFirstBody = mpcBodies->GetBody((size)psFirst->iBody);
	psSecondBody = mpcBodies->GetBody((size)psSecond->iBody);
	GetSpan(psFirst, &iFirst, &iLast);
	GetSpan(psSecond, &iSecond, &iSecondLast);
	aiPairs.Init();
	for (i = 0; i <= iLast - iFirst; i++)
	{
		iHere = psFirstBody->maiTokens.GetValue((size)(iFirst + i));
		iThere = psSecondBody->maiTokens.GetValue((size)(iSecond + i));
		if ((iHere != iThere) && IsCPPBodyLiteral(iHere & CPP_BODY_TOKEN_KIND_MASK))
		{
			for (j = 0; (j < aiPairs.NumElements()) && ((aiPairs.GetValue(j) != iHere) || (aiPairs.GetValue(j + 1) != iThere)); j += 2);
			if (j == aiPairs.NumElements())
			{
				aiPairs.Add(iHere);
				aiPairs.Add(iThere);
			}
		}
	}
	uiParameters = aiPairs.NumElements() / 2;
	aiPairs.Kill();
	return uiParameters;
}


//////////////////////////////////////////////////////////////////////////
//
// How many literals of a place are another's at another place it matches,
// and the first of them, as each has it.
//
//////////////////////////////////////////////////////////////////////////
size CDuplicatedCode::FindLiteralsDiffering(SDuplicatePlace* psFirst, SDuplicatePlace* psSecond, int32* piHere, int32* piThere)
{
	SCPPIndexBody*	psFirstBody;
	SCPPIndexBody*	psSecondBody;
	size			uiDiffering;
	int32			iFirst;
	int32			iLast;
	int32			iSecond;
	int32			iSecondLast;
	int32			iHere;
	int32			iThere;
	int32			i;

	psFirstBody = mpcBodies->GetBody((size)psFirst->iBody);
	psSecondBody = mpcBodies->GetBody((size)psSecond->iBody);
	GetSpan(psFirst, &iFirst, &iLast);
	GetSpan(psSecond, &iSecond, &iSecondLast);
	uiDiffering = 0;
	for (i = 0; i <= iLast - iFirst; i++)
	{
		iHere = psFirstBody->maiTokens.GetValue((size)(iFirst + i));
		iThere = psSecondBody->maiTokens.GetValue((size)(iSecond + i));
		if ((iHere != iThere) && IsCPPBodyLiteral(iHere & CPP_BODY_TOKEN_KIND_MASK))
		{
			if (uiDiffering == 0)
			{
				*piHere = iHere;
				*piThere = iThere;
			}
			uiDiffering++;
		}
	}
	return uiDiffering;
}


//////////////////////////////////////////////////////////////////////////
//
// "  The literal 2 here is 3 there.", or how many differ and the first:
// nothing where none does.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::AppendLiteralsDiffering(SDuplicatePlace* psPlace, SDuplicatePlace* psOther, CChars* pszDest)
{
	size	uiDiffering;
	int32	iHere;
	int32	iThere;

	uiDiffering = FindLiteralsDiffering(psPlace, psOther, &iHere, &iThere);
	if (uiDiffering == 0)
	{
		return;
	}
	if (uiDiffering == 1)
	{
		pszDest->Append("  One literal differs, ");
	}
	else
	{
		pszDest->Append("  ")->Append((uint32)uiDiffering)->Append(" literals differ, the first ");
	}
	pszDest->Append(mpcBodies->GetText(iHere))->Append(" here and ")->Append(mpcBodies->GetText(iThere))->Append(" there.");
}


//////////////////////////////////////////////////////////////////////////
//
// "CShape::Draw (Shape.cpp:12)": a place's function, file and line.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::AppendPlace(CAnalysis* pcAnalysis, SDuplicatePlace* psPlace, CChars* pszDest)
{
	SCPPIndexBody*	psBody;
	int32			iLine;
	int32			iColumn;

	psBody = mpcBodies->GetBody((size)psPlace->iBody);
	GetPlace(psPlace, &iLine, &iColumn);
	CAnalysis::AppendPlace(psBody->szName.Text(), pcAnalysis->GetIndex()->GetFileName(psBody->uiFile), iLine, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two places' tokens are the same but for the locals, each always
// the same other one and no two the same one, and the literals, each
// another of its kind.
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::Matches(SDuplicatePlace* psFirst, SDuplicatePlace* psSecond)
{
	int32	iFirst;
	int32	iLast;
	int32	iSecondFirst;
	int32	iSecondLast;

	GetSpan(psFirst, &iFirst, &iLast);
	GetSpan(psSecond, &iSecondFirst, &iSecondLast);
	if (iLast - iFirst != iSecondLast - iSecondFirst)
	{
		return false;
	}
	return MatchTokens(mpcBodies->GetBody((size)psFirst->iBody), iFirst, mpcBodies->GetBody((size)psSecond->iBody), iSecondFirst, iLast - iFirst + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::MatchTokens(SCPPIndexBody* psFirst, int32 iFirst, SCPPIndexBody* psSecond, int32 iSecond, int32 iTokens)
{
	CArrayInt	aiPairs;	//A local of the first and its name in the second, by text.
	int32		i;
	size		j;
	int32		iLeft;
	int32		iRight;
	int32		iKind;
	bool		bMatch;
	bool		bFound;

	aiPairs.Init();
	bMatch = true;
	for (i = 0; bMatch && (i < iTokens); i++)
	{
		iLeft = psFirst->maiTokens.GetValue((size)(iFirst + i));
		iRight = psSecond->maiTokens.GetValue((size)(iSecond + i));
		iKind = iLeft & CPP_BODY_TOKEN_KIND_MASK;
		if (iKind != (iRight & CPP_BODY_TOKEN_KIND_MASK))
		{
			bMatch = false;
		}
		else if (iKind == CPPBT_Local)
		{
			bFound = false;
			for (j = 0; j < aiPairs.NumElements(); j += 2)
			{
				if ((aiPairs.GetValue(j) == iLeft) || (aiPairs.GetValue(j + 1) == iRight))
				{
					bFound = true;
					bMatch = (aiPairs.GetValue(j) == iLeft) && (aiPairs.GetValue(j + 1) == iRight);
					break;
				}
			}
			if (!bFound)
			{
				aiPairs.Add(iLeft);
				aiPairs.Add(iRight);
			}
		}
		else if ((iKind == CPPBT_Fixed) || !mbLiteralsFree)
		{
			bMatch = iLeft == iRight;
		}
	}
	aiPairs.Kill();
	return bMatch;
}


//////////////////////////////////////////////////////////////////////////
//
// A place's tokens in its body: a run's, from its first statement's
// first to its last's last; a whole body's, between its braces.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::GetSpan(SDuplicatePlace* psPlace, int32* piFirst, int32* piLast)
{
	SCPPIndexBody*	psBody;

	psBody = mpcBodies->GetBody((size)psPlace->iBody);
	if (psPlace->iStatement < 0)
	{
		*piFirst = 1;
		*piLast = (int32)psBody->maiTokens.NumElements() - 2;
	}
	else
	{
		*piFirst = psBody->masStatements.Get((size)psPlace->iStatement)->iFirst;
		*piLast = psBody->masStatements.Get((size)(psPlace->iStatement + psPlace->iCount - 1))->iLast;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::Overlaps(SDuplicatePlace* psFirst, SDuplicatePlace* psSecond)
{
	int32	iFirst;
	int32	iLast;
	int32	iSecondFirst;
	int32	iSecondLast;

	if (psFirst->iBody != psSecond->iBody)
	{
		return false;
	}
	GetSpan(psFirst, &iFirst, &iLast);
	GetSpan(psSecond, &iSecondFirst, &iSecondLast);
	return (iFirst <= iSecondLast) && (iSecondFirst <= iLast);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a run is every statement of its body's own block.
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsWholeBlock(SDuplicatePlace* psPlace)
{
	SCPPIndexBody*	psBody;
	size			uiEnd;

	psBody = mpcBodies->GetBody((size)psPlace->iBody);
	if (psPlace->iStatement != 0)
	{
		return false;
	}
	uiEnd = (size)(psPlace->iStatement + psPlace->iCount);
	return (psBody->masStatements.Get(0)->iBlock == 0) && ((uiEnd == psBody->masStatements.NumElements()) || (psBody->masStatements.Get(uiEnd)->iBlock != 0));
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens' hash: the locals all alike, the literals by their kind.
//
//////////////////////////////////////////////////////////////////////////
uint64 CDuplicatedCode::HashTokens(SCPPIndexBody* psBody, int32 iFirst, int32 iLast)
{
	uint64	ulHash;
	int32	i;
	int32	iToken;
	int32	iKind;

	ulHash = 0xCBF29CE484222325ULL;
	for (i = iFirst; i <= iLast; i++)
	{
		iToken = psBody->maiTokens.GetValue((size)i);
		iKind = iToken & CPP_BODY_TOKEN_KIND_MASK;
		ulHash = MixDuplicateHash(ulHash, ((iKind == CPPBT_Fixed) || (!mbLiteralsFree && (iKind != CPPBT_Local))) ? (uint64)(uint32)iToken : (uint64)iKind);
	}
	return ulHash;
}


//////////////////////////////////////////////////////////////////////////
//
// How many statements a run is, those inside them counted, boilerplate
// not.
//
//////////////////////////////////////////////////////////////////////////
int32 CDuplicatedCode::CountStatements(SDuplicatePlace* psPlace)
{
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	int32				i;
	int32				iSize;

	psBody = mpcBodies->GetBody((size)psPlace->iBody);
	iSize = 0;
	for (i = 0; i < psPlace->iCount; i++)
	{
		psStatement = psBody->masStatements.Get((size)(psPlace->iStatement + i));
		if (!IsBoilerplate(psBody, psStatement))
		{
			iSize += psStatement->iSize;
		}
	}
	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//
// A group's places in order of file, line and column, so a finding
// names the same other place whatever order the index's bodies are in.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::SortPlaces(CAnalysis* pcAnalysis, CArrayDuplicatePlaces* pasPlaces)
{
	size			i;
	size			j;
	SDuplicatePlace	sPlace;

	for (i = 1; i < pasPlaces->NumElements(); i++)
	{
		sPlace = *pasPlaces->Get(i);
		for (j = i; (j > 0) && (ComparePlaces(pcAnalysis, &sPlace, pasPlaces->Get(j - 1)) < 0); j--)
		{
			*pasPlaces->Get(j) = *pasPlaces->Get(j - 1);
		}
		*pasPlaces->Get(j) = sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CDuplicatedCode::ComparePlaces(CAnalysis* pcAnalysis, SDuplicatePlace* psLeft, SDuplicatePlace* psRight)
{
	SCPPIndexBody*	psLeftBody;
	SCPPIndexBody*	psRightBody;
	int32			iLeftLine;
	int32			iRightLine;
	int32			iLeftColumn;
	int32			iRightColumn;

	psLeftBody = mpcBodies->GetBody((size)psLeft->iBody);
	psRightBody = mpcBodies->GetBody((size)psRight->iBody);
	GetPlace(psLeft, &iLeftLine, &iLeftColumn);
	GetPlace(psRight, &iRightLine, &iRightColumn);
	return CAnalysis::ComparePlaces(pcAnalysis->GetIndex()->GetFileName(psLeftBody->uiFile), iLeftLine, iLeftColumn, pcAnalysis->GetIndex()->GetFileName(psRightBody->uiFile), iRightLine, iRightColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a place's finding is: a run's first statement, a whole body's
// definition.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::GetPlace(SDuplicatePlace* psPlace, int32* piLine, int32* piColumn)
{
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;

	psBody = mpcBodies->GetBody((size)psPlace->iBody);
	if (psPlace->iStatement < 0)
	{
		*piLine = psBody->iLine;
		*piColumn = psBody->iColumn;
	}
	else
	{
		psStatement = psBody->masStatements.Get((size)psPlace->iStatement);
		*piLine = psStatement->iLine;
		*piColumn = psStatement->iColumn;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration that initialises nothing ("CChars sz;"), or a call with
// no arguments of a local's function ("sz.Init();", "sz.Kill();"): once
// the locals are renamed, every function's are alike, so they say
// nothing about whether two runs are a copy.  While literals are free, a
// call given literals only ("printf("...\n");") too: a usage text's lines
// are each other's then.  So is a
// switch of nothing but a local set to a literal ("iWidth = 4;") and
// "break;" by case, and its lines: a table of values by case is any
// other's (IsTableSwitch, IsTableStatement).
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsBoilerplate(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	size	uiBody;

	uiBody = (size)(psBody - mpcBodies->GetBody(0));
	return mabBoilerplate.Get((size)maiBoilerplateStart.GetValue(uiBody) + (size)(psStatement - psBody->masStatements.Get(0)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each body's statements are boilerplate (FindsBoilerplate), kept
// in mabBoilerplate: a table's lines look at the switch they are in, so
// each is found once, not at each window.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::FindBoilerplate(void)
{
	size			i;
	size			j;
	size			uiStart;
	SCPPIndexBody*	psBody;

	maiBoilerplateStart.ReInit();
	uiStart = 0;
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		maiBoilerplateStart.Add((int)uiStart);
		uiStart += mpcBodies->GetBody(i)->masStatements.NumElements();
	}
	mabBoilerplate.ReInit();
	mabBoilerplate.GrowTo(uiStart);
	mabBoilerplate.Zero();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		uiStart = (size)maiBoilerplateStart.GetValue(i);
		for (j = 0; j < psBody->masStatements.NumElements(); j++)
		{
			if (FindsBoilerplate(psBody, psBody->masStatements.Get(j)))
			{
				mabBoilerplate.Set(uiStart + j, true);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the statement is boilerplate, worked out (IsBoilerplate reads
// what FindBoilerplate kept of it).
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::FindsBoilerplate(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	//A statement counted as none: an empty one, or one of a block a macro wrote, which the macro's use is counted for.
	if ((psStatement->iSize == 0) || IsLocalBoilerplate(mpcBodies, psBody, psStatement))
	{
		return true;
	}
	return mbLiteralsFree && (IsLiteralCall(psBody, psStatement) || IsTableStatement(psBody, psStatement) || IsTableSwitch(psBody, psStatement));
}


//////////////////////////////////////////////////////////////////////////
//
// Boilerplate whatever the literals: a declaration that sets nothing
// ("CChars sz;"), or a call with no arguments of a local's function
// ("sz.Kill();").  RepeatedExpression leaves it out too.
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsLocalBoilerplate(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	static const char*	aszCall[] = { NULL, ".", NULL, "(", ")", ";" };
	int32				i;
	int32				iToken;

	if (psStatement->iFlags & CPPIS_DECLARES_ONLY)
	{
		return true;
	}
	if (psStatement->iLast - psStatement->iFirst + 1 != 6)
	{
		return false;
	}
	for (i = 0; i < 6; i++)
	{
		iToken = psBody->maiTokens.GetValue((size)(psStatement->iFirst + i));
		if (i == 0)
		{
			if ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Local)
			{
				return false;
			}
		}
		else if (aszCall[i] && (StringCompare(pcBodies->GetText(iToken), aszCall[i]) != 0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the statement is a line of a table of values by case (its case
// labels skipped), a local set to a literal ("iWidth = 4;", "iWidth =
// -1;") or "break;", in a switch of nothing else (IsTableSwitch).  Outside
// one, "iCount = 0;" opens a run as much as any statement does, and in a
// switch that does more, its "break;"s are part of the copy.
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsTableStatement(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	size				i;
	SCPPIndexStatement*	psSwitch;
	SCPPIndexStatement*	psInnermost;

	if (!IsTableLine(psBody, psStatement->iFirst, psStatement->iLast, false))
	{
		return false;
	}
	psInnermost = NULL;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psSwitch = psBody->masStatements.Get(i);
		if ((psSwitch->iFirst < psStatement->iFirst) && (psStatement->iLast <= psSwitch->iLast) && (StringCompare(mpcBodies->GetTokenText(psBody, psSwitch->iFirst), "switch") == 0))
		{
			if ((psInnermost == NULL) || (psSwitch->iFirst > psInnermost->iFirst))
			{
				psInnermost = psSwitch;
			}
		}
	}
	return (psInnermost != NULL) && IsTableSwitch(psBody, psInnermost);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the statement is a switch whose statements are all lines of a
// table (IsTableLine), its default's "return false;" among them: as a
// whole, any table is any other while literals are free.
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsTableSwitch(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	size				i;
	SCPPIndexStatement*	psInner;
	bool				bAny;

	if (StringCompare(mpcBodies->GetTokenText(psBody, psStatement->iFirst), "switch") != 0)
	{
		return false;
	}
	bAny = false;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psInner = psBody->masStatements.Get(i);
		if ((psInner->iFirst <= psStatement->iFirst) || (psInner->iLast > psStatement->iLast))
		{
			continue;
		}
		if (!IsTableLine(psBody, psInner->iFirst, psInner->iLast, true))
		{
			return false;
		}
		bAny = true;
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens iFirst to iLast, past their case labels ("case 8:",
// "default:"), are a local set to a literal, "break;", or with bReturns
// a literal returned ("return false;").
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsTableLine(SCPPIndexBody* psBody, int32 iFirst, int32 iLast, bool bReturns)
{
	int32	iCount;
	int32	iValue;

	iFirst = SkipCaseLabels(psBody, iFirst, iLast);
	iCount = iLast - iFirst + 1;
	if (StringCompare(mpcBodies->GetTokenText(psBody, iLast), ";") != 0)
	{
		return false;
	}
	if (iCount == 2)
	{
		return StringCompare(mpcBodies->GetTokenText(psBody, iFirst), "break") == 0;
	}
	if (bReturns && (StringCompare(mpcBodies->GetTokenText(psBody, iFirst), "return") == 0))
	{
		if ((iCount != 3) && ((iCount != 4) || (StringCompare(mpcBodies->GetTokenText(psBody, iFirst + 1), "-") != 0)))
		{
			return false;
		}
	}
	else
	{
		if ((iCount != 4) && (iCount != 5))
		{
			return false;
		}
		if (((psBody->maiTokens.GetValue((size)iFirst) & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Local) || (StringCompare(mpcBodies->GetTokenText(psBody, iFirst + 1), "=") != 0))
		{
			return false;
		}
		if ((iCount == 5) && (StringCompare(mpcBodies->GetTokenText(psBody, iFirst + 2), "-") != 0))
		{
			return false;
		}
	}
	iValue = psBody->maiTokens.GetValue((size)(iLast - 1));
	if (IsCPPBodyLiteral(iValue & CPP_BODY_TOKEN_KIND_MASK))
	{
		return true;
	}
	return (StringCompare(mpcBodies->GetTokenText(psBody, iLast - 1), "true") == 0) || (StringCompare(mpcBodies->GetTokenText(psBody, iLast - 1), "false") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The first token from iFirst past its case labels: "case" to its ":",
// and "default" ":", as many as there are before iLast.
//
//////////////////////////////////////////////////////////////////////////
int32 CDuplicatedCode::SkipCaseLabels(SCPPIndexBody* psBody, int32 iFirst, int32 iLast)
{
	int32	i;

	for (;;)
	{
		if ((StringCompare(mpcBodies->GetTokenText(psBody, iFirst), "default") == 0) && (iFirst + 1 < iLast) && (StringCompare(mpcBodies->GetTokenText(psBody, iFirst + 1), ":") == 0))
		{
			iFirst += 2;
			continue;
		}
		if (StringCompare(mpcBodies->GetTokenText(psBody, iFirst), "case") != 0)
		{
			return iFirst;
		}
		for (i = iFirst + 1; (i < iLast) && (StringCompare(mpcBodies->GetTokenText(psBody, i), ":") != 0); i++)
		{
		}
		if (i >= iLast)
		{
			return iFirst;
		}
		iFirst = i + 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the statement is a call of a function given literals only:
// "f(" then literals between commas, then ");".
//
//////////////////////////////////////////////////////////////////////////
bool CDuplicatedCode::IsLiteralCall(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	int32	i;
	int32	iToken;
	int32	iKind;

	if ((psStatement->iLast - psStatement->iFirst + 1 < 5) || ((psBody->maiTokens.GetValue((size)psStatement->iFirst) & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed))
	{
		return false;
	}
	if ((StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue((size)(psStatement->iFirst + 1))), "(") != 0) ||
		(StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue((size)(psStatement->iLast - 1))), ")") != 0) ||
		(StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iLast)), ";") != 0))
	{
		return false;
	}
	for (i = psStatement->iFirst + 2; i < psStatement->iLast - 1; i++)
	{
		iToken = psBody->maiTokens.GetValue((size)i);
		iKind = iToken & CPP_BODY_TOKEN_KIND_MASK;
		if (((i - psStatement->iFirst) % 2) == 0)
		{
			if (!IsCPPBodyLiteral(iKind))
			{
				return false;
			}
		}
		else if ((iKind != CPPBT_Fixed) || (StringCompare(mpcBodies->GetText(iToken), ",") != 0))
		{
			return false;
		}
	}
	return ((psStatement->iLast - 1 - psStatement->iFirst) % 2) == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a literal may be another of its kind at another place (Find
// Duplicates' option); otherwise it must be the same.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::SetLiteralsFree(bool bLiteralsFree)
{
	mbLiteralsFree = bLiteralsFree;
}


//////////////////////////////////////////////////////////////////////////
//
// A body's tokens between its braces, its boilerplate statements' not
// counted.
//
//////////////////////////////////////////////////////////////////////////
int32 CDuplicatedCode::CountMeaningfulTokens(SCPPIndexBody* psBody)
{
	int32				iTokens;
	size				i;
	SCPPIndexStatement*	psStatement;

	iTokens = (int32)psBody->maiTokens.NumElements() - 2;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if (IsBoilerplate(psBody, psStatement))
		{
			iTokens -= psStatement->iLast - psStatement->iFirst + 1;
		}
	}
	return iTokens;
}


//////////////////////////////////////////////////////////////////////////
//
// Where each of a finding's runs is now (SInspectionFinding::szStatements,
// a line for each of its functions), which edits may have moved: the run
// of as many statements with the same tokens, the nearest to where it was.
// How many are still there.
//
//////////////////////////////////////////////////////////////////////////
size CDuplicatedCode::FindFixRuns(CCPPIndex* pcIndex, CArrayChars* paszKeys, CArrayChars* paszStatements, CArrayDuplicateRuns* pasDest)
{
	CArrayFunctionPlaces	asFunctions;
	CCPPIndexSymbol*		pcFunction;
	SCPPIndexBody*			psBody;
	size					uiFound;
	size					i;
	size					j;
	size					k;

	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		pasDest->Add()->iFile = -1;
	}
	asFunctions.Init();
	CAnalysis::FindFunctionPlaces(pcIndex, &asFunctions);
	uiFound = 0;
	for (i = 0; i < pcIndex->GetBodies()->NumBodies(); i++)
	{
		psBody = pcIndex->GetBodies()->GetBody(i);
		pcFunction = CAnalysis::FindBodyFunction(pcIndex, &asFunctions, psBody);
		for (j = 0; pcFunction && (j < paszKeys->NumElements()) && (j < paszStatements->NumElements()); j++)
		{
			if ((pasDest->Get(j)->iFile == -1) && pcFunction->mszKey.Equals(paszKeys->GetText(j)))
			{
				FindRunNearest(pcIndex->GetBodies(), psBody, paszStatements->GetText(j), pasDest->Get(j));
				for (k = 0; (k < j) && (pasDest->Get(j)->iFile != -1); k++)
				{
					if ((pasDest->Get(k)->iFile == pasDest->Get(j)->iFile) && (pasDest->Get(k)->iLine == pasDest->Get(j)->iLine) && (pasDest->Get(k)->iColumn == pasDest->Get(j)->iColumn))
					{
						pasDest->Get(j)->iFile = -1;  //Two of one function's, one of them gone: the other is the first's.
					}
				}
				uiFound += (pasDest->Get(j)->iFile != -1) ? 1 : 0;
			}
		}
	}
	asFunctions.Kill();
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The run of a body a line of szStatements names: "4 6 <hash>".  Its file
// stays -1 if the body has none.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::FindRunNearest(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, const char* szStatements, SDuplicateRun* psDest)
{
	SCPPIndexStatement*	psFirst;
	SCPPIndexStatement*	psLast;
	char*				szEnd;
	uint64				ulHash;
	size				uiFirst;
	size				uiCount;
	size				uiBest;
	size				uiStatements;
	size				i;

	uiFirst = (size)strtoul(szStatements, &szEnd, 10);
	uiCount = (size)strtoul(szEnd, &szEnd, 10);
	ulHash = (uint64)strtoull(szEnd, NULL, 16);
	uiStatements = psBody->masStatements.NumElements();
	uiBest = ARRAY_ELEMENT_NOT_FOUND;
	for (i = 0; (uiCount > 0) && (i + uiCount <= uiStatements); i++)
	{
		if ((psBody->masStatements.Get(i)->iBlock == psBody->masStatements.Get(i + uiCount - 1)->iBlock) &&
			((uiBest == ARRAY_ELEMENT_NOT_FOUND) || (i <= uiFirst) || ((uiBest < uiFirst) && (i - uiFirst < uiFirst - uiBest))) && (HashRun(pcBodies, psBody, i, uiCount) == ulHash))
		{
			uiBest = i;
		}
	}
	if (uiBest == ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}
	psFirst = psBody->masStatements.Get(uiBest);
	psLast = psBody->masStatements.Get(uiBest + uiCount - 1);
	psDest->iFile = (int32)psBody->uiFile;
	psDest->iLine = psFirst->iLine;
	psDest->iColumn = psFirst->iColumn;
	psDest->iEndLine = psLast->iLastLine;
	psDest->iEndColumn = psLast->iLastColumn + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A run's tokens as they are written, its locals' names and literals too:
// the same run in another index of the code has the same.
//
//////////////////////////////////////////////////////////////////////////
uint64 CDuplicatedCode::HashRun(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, size uiStatement, size uiCount)
{
	const char*	szText;
	uint64		ulHash;
	int32		iLast;
	int32		i;

	ulHash = 0;
	iLast = psBody->masStatements.Get(uiStatement + uiCount - 1)->iLast;
	for (i = psBody->masStatements.Get(uiStatement)->iFirst; i <= iLast; i++)
	{
		for (szText = pcBodies->GetTokenText(psBody, i); *szText != '\0'; szText++)
		{
			ulHash = MixDuplicateHash(ulHash, (uint64)(uint8)*szText);
		}
		ulHash = MixDuplicateHash(ulHash, 0);
	}
	return ulHash;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions whose bodies are the same as a function's, but for few
// enough literals to be made parameters, and of any length: its key and
// then theirs, in the index's order; nothing if there is no other.
//
//////////////////////////////////////////////////////////////////////////
void CDuplicatedCode::FindSameBodies(CCPPIndex* pcIndex, const char* szKey, CArrayChars* paszKeys)
{
	CDuplicatedCode			cBodies;
	CArrayFunctionPlaces	asFunctions;
	CCPPIndexSymbol*		pcFunction;
	SCPPIndexBody*			psOwn;
	SCPPIndexBody*			psBody;
	SDuplicatePlace			sOwn;
	SDuplicatePlace			sPlace;
	size					i;

	cBodies.Init();
	cBodies.mpcBodies = pcIndex->GetBodies();
	asFunctions.Init();
	CAnalysis::FindFunctionPlaces(pcIndex, &asFunctions);
	psOwn = NULL;
	sOwn.iBody = -1;
	for (i = 0; (i < cBodies.mpcBodies->NumBodies()) && !psOwn; i++)
	{
		pcFunction = CAnalysis::FindBodyFunction(pcIndex, &asFunctions, cBodies.mpcBodies->GetBody(i));
		psOwn = (pcFunction && pcFunction->mszKey.Equals(szKey)) ? cBodies.mpcBodies->GetBody(i) : NULL;
		sOwn.iBody = (int32)i;
	}
	sOwn.iStatement = -1;
	sOwn.iCount = 0;
	sPlace = sOwn;
	for (i = 0; psOwn && (i < cBodies.mpcBodies->NumBodies()); i++)
	{
		psBody = cBodies.mpcBodies->GetBody(i);
		if ((psBody == psOwn) || (psBody->maiTokens.NumElements() != psOwn->maiTokens.NumElements()) || !cBodies.MatchTokens(psOwn, 0, psBody, 0, (int32)psOwn->maiTokens.NumElements()))
		{
			continue;
		}
		sPlace.iBody = (int32)i;
		if (cBodies.CountLiteralParameters(&sOwn, &sPlace) > DUPLICATED_CODE_MAXIMUM_LITERALS)
		{
			continue;
		}
		pcFunction = CAnalysis::FindBodyFunction(pcIndex, &asFunctions, psBody);
		if (pcFunction)
		{
			if (paszKeys->NumElements() == 0)
			{
				paszKeys->Add(szKey);
			}
			paszKeys->Add(pcFunction->mszKey.Text());
		}
	}
	asFunctions.Kill();
	cBodies.Kill();
}
