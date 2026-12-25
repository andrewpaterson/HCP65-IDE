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
#include "BaseLib/ArrayBit.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "Analysis.h"
#include "DuplicatedCode.h"
#include "RepeatedExpression.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareRepeatedHashes(const void* pvLeft, const void* pvRight)
{
	SRepeatedFragment*	psLeft;
	SRepeatedFragment*	psRight;

	psLeft = (SRepeatedFragment*)pvLeft;
	psRight = (SRepeatedFragment*)pvRight;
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
// Most tokens times places first.
//
//////////////////////////////////////////////////////////////////////////
static int CompareRepeatedGroups(const void* pvLeft, const void* pvRight)
{
	SRepeatedGroup*	psLeft;
	SRepeatedGroup*	psRight;

	psLeft = (SRepeatedGroup*)pvLeft;
	psRight = (SRepeatedGroup*)pvRight;
	if (psLeft->iScore != psRight->iScore)
	{
		return (psLeft->iScore > psRight->iScore) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint64 MixRepeatedHash(uint64 uiHash, uint64 uiValue)
{
	uiHash ^= uiValue + 0x9E3779B97F4A7C15ULL + (uiHash << 6) + (uiHash >> 2);
	return uiHash * 0x100000001B3ULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedExpression::GetName(void)
{
	return "RepeatedExpression";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedExpression::GetFinds(void)
{
	return "A statement with none inside it, or two one after the other, of 15 tokens or more, written the same "
		"(but for its locals' names) in three to seven places, in two functions or more: one finding, at the "
		"first place, naming the next.  Not a test's, a macro's use, a declaration that sets nothing, a local's "
		"call with no arguments, a place beside one already reported (the same block seen through another of its statements), "
		"nor one written in eight places or more (how the house writes it), nor one call alone whose arguments "
		"are all variables (`#!text AddPlaceFinding(this, psPlace, szMessage.Text())`: nothing is left to write "
		"once).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedExpression::GetDo(void)
{
	return "Write it once, as a function or a named value, and call it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CRepeatedExpression::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every body's simple statements and pairs of them, not tests' (a test
// written again with other values is how tests are written), grouped,
// then reported most first (ReportGroups).
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedExpression::Inspect(CAnalysis* pcAnalysis)
{
	size	i;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	masSingles.Init();
	masPairs.Init();
	masGroups.Init();
	masTaken.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		if (!CAnalysis::IsTestFile(pcAnalysis->GetIndex()->GetFileName(mpcBodies->GetBody(i)->uiFile)))
		{
			AddFragments((int32)i);
		}
	}
	FindGroups(&masPairs);
	FindGroups(&masSingles);
	ReportGroups();
	masTaken.Kill();
	for (i = 0; i < masGroups.NumElements(); i++)
	{
		masGroups.Get(i)->aiPlaces.Kill();
	}
	masGroups.Kill();
	masPairs.Kill();
	masSingles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A body's simple statements, and each two of them one after the other
// in a block, of REPEATED_EXPRESSION_MINIMUM_TOKENS or more.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedExpression::AddFragments(int32 iBody)
{
	SCPPIndexBody*			psBody;
	SCPPIndexStatement*		psStatement;
	SCPPIndexStatement*		psNext;
	size					i;

	psBody = mpcBodies->GetBody((size)iBody);
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if (!IsSimple(psStatement) || IsBoilerplate(psBody, psStatement))
		{
			continue;
		}
		if ((psStatement->iLast - psStatement->iFirst + 1 >= REPEATED_EXPRESSION_MINIMUM_TOKENS) && !IsCallOfVariables(psBody, psStatement))
		{
			AddFragment(&masSingles, iBody, (int32)i, 1);
		}
		if (i + 1 < psBody->masStatements.NumElements())
		{
			psNext = psBody->masStatements.Get(i + 1);
			if ((psNext->iBlock == psStatement->iBlock) && (psNext->iFirst == psStatement->iLast + 1) && IsSimple(psNext) && !IsBoilerplate(psBody, psNext))
			{
				if (psNext->iLast - psStatement->iFirst + 1 >= REPEATED_EXPRESSION_MINIMUM_TOKENS)
				{
					AddFragment(&masPairs, iBody, (int32)i, 2);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedExpression::AddFragment(CArrayRepeatedFragments* pasDest, int32 iBody, int32 iStatement, int32 iCount)
{
	SRepeatedFragment*		psFragment;
	SCPPIndexBody*			psBody;
	CArrayInt				aiTokens;
	size					i;
	uint64					ulHash;

	psBody = mpcBodies->GetBody((size)iBody);
	psFragment = pasDest->Add();
	psFragment->iBody = iBody;
	psFragment->iStatement = iStatement;
	psFragment->iCount = iCount;
	psFragment->iFirst = psBody->masStatements.Get((size)iStatement)->iFirst;
	psFragment->iLast = psBody->masStatements.Get((size)(iStatement + iCount - 1))->iLast;

	aiTokens.Init();
	Normalise(psFragment, &aiTokens);
	ulHash = 0xCBF29CE484222325ULL;
	for (i = 0; i < aiTokens.NumElements(); i++)
	{
		ulHash = MixRepeatedHash(ulHash, (uint64)(uint32)aiTokens.GetValue(i));
	}
	psFragment->ulHash = ulHash;
	aiTokens.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A statement with none inside it, and not one a macro wrote: a macro's
// use, however often it is written, is the name the check asks for.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedExpression::IsSimple(SCPPIndexStatement* psStatement)
{
	return (psStatement->iSize == 1) && !(psStatement->iFlags & CPPIS_MACRO);
}


//////////////////////////////////////////////////////////////////////////
//
// DuplicatedCode's boilerplate whatever the literals: a declaration that
// sets nothing, or a call with no arguments of a local's function
// (sz.Kill();; CDuplicatedCode::IsLocalBoilerplate).
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedExpression::IsBoilerplate(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	return CDuplicatedCode::IsLocalBoilerplate(mpcBodies, psBody, psStatement);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the statement is one call, of a function or through an object
// (a.F, p->F, C::F), whose arguments are all variables
// (AddPlaceFinding(this, psPlace, szMessage.Text())): written again, it
// is the call itself, with nothing to write once.  A literal or a
// constant among them (Init(false, true), AddAccess(IMAGE_OPACITY)) is
// a value written again, and is kept.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedExpression::IsCallOfVariables(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	CStatementTokens	cTokens;
	size				i;
	size				uiEnd;
	size				uiClose;
	bool				bCall;

	cTokens.Init(mpcBodies);
	cTokens.Gather(psBody, psStatement, false);
	uiEnd = cTokens.NumTokens();
	if ((uiEnd > 0) && cTokens.Is(uiEnd - 1, ";"))
	{
		uiEnd--;
	}
	bCall = false;
	if (cTokens.IsName(0))
	{
		i = 1;
		while ((cTokens.Is(i, ".") || cTokens.Is(i, "->") || cTokens.Is(i, "::")) && cTokens.IsName(i + 1))
		{
			i += 2;
		}
		if ((i < uiEnd) && cTokens.Is(i, "("))
		{
			uiClose = cTokens.FindClose(i);
			bCall = (uiClose == uiEnd - 1) && AreVariables(&cTokens, i + 1, uiClose);
		}
	}
	cTokens.Kill();
	return bCall;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the arguments from uiFirst to before uiEnd, a comma between
// each, are each a variable (IsVariable); false for none.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedExpression::AreVariables(CStatementTokens* pcTokens, size uiFirst, size uiEnd)
{
	size	uiComma;

	if (uiFirst >= uiEnd)
	{
		return false;
	}
	for (;;)
	{
		uiComma = pcTokens->FindTopLevel(uiFirst, uiEnd, ",");
		if (uiComma == uiEnd)
		{
			return IsVariable(pcTokens, uiFirst, uiEnd);
		}
		if (!IsVariable(pcTokens, uiFirst, uiComma))
		{
			return false;
		}
		uiFirst = uiComma + 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from uiFirst to before uiEnd are a variable: & or *
// or neither, a name the house gives a variable (a lower case letter
// first, not a keyword such as true, or this), then members (.x, ->x)
// each with an empty call or none (szMessage.Text()).  A constant's,
// an enumerator's or a macro's name starts with a capital.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedExpression::IsVariable(CStatementTokens* pcTokens, size uiFirst, size uiEnd)
{
	size		i;
	const char*	szName;

	i = uiFirst;
	if ((i < uiEnd) && (pcTokens->Is(i, "&") || pcTokens->Is(i, "*")))
	{
		i++;
	}
	if ((i >= uiEnd) || !pcTokens->IsName(i))
	{
		return false;
	}
	szName = pcTokens->GetText(i);
	if (!pcTokens->Is(i, "this") && ((szName[0] < 'a') || (szName[0] > 'z') || IsCPPKeyword(szName, strlen(szName), false)))
	{
		return false;
	}
	i++;
	while (i < uiEnd)
	{
		if (!(pcTokens->Is(i, ".") || pcTokens->Is(i, "->")) || (i + 1 >= uiEnd) || !pcTokens->IsName(i + 1))
		{
			return false;
		}
		i += 2;
		if ((i + 1 < uiEnd) && pcTokens->Is(i, "(") && pcTokens->Is(i + 1, ")"))
		{
			i += 2;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A fragment's tokens as compared: each local by the order it is first
// used in (a = b + a is c = d + c, not c = c + d), the rest as they are.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedExpression::Normalise(SRepeatedFragment* psFragment, CArrayInt* paiDest)
{
	SCPPIndexBody*	psBody;
	CArrayInt		aiLocals;
	int32			i;
	int32			iToken;
	size			uiLocal;

	psBody = mpcBodies->GetBody((size)psFragment->iBody);
	aiLocals.Init();
	for (i = psFragment->iFirst; i <= psFragment->iLast; i++)
	{
		iToken = psBody->maiTokens.GetValue((size)i);
		if ((iToken & CPP_BODY_TOKEN_KIND_MASK) == CPPBT_Local)
		{
			uiLocal = aiLocals.Find(iToken);
			if (uiLocal == ARRAY_ELEMENT_NOT_FOUND)
			{
				uiLocal = aiLocals.NumElements();
				aiLocals.Add(iToken);
			}
			iToken = (int32)((uiLocal << CPP_BODY_TOKEN_KIND_BITS) | CPPBT_Local);
		}
		paiDest->Add(iToken);
	}
	aiLocals.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The fragments sorted by hash, each run of one hash split into groups
// whose tokens are the same.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedExpression::FindGroups(CArrayRepeatedFragments* pasFragments)
{
	CArrayInt			aiGroup;
	CArrayInt			aiFirst;
	CArrayInt			aiOther;
	CArrayBit			abTaken;
	size				i;
	size				uiEnd;
	size				j;
	size				k;
	uint64				ulHash;

	pasFragments->TimSort(CompareRepeatedHashes);
	aiGroup.Init();
	aiFirst.Init();
	aiOther.Init();
	for (i = 0; i < pasFragments->NumElements(); i = uiEnd)
	{
		ulHash = pasFragments->Get(i)->ulHash;
		for (uiEnd = i; (uiEnd < pasFragments->NumElements()) && (pasFragments->Get(uiEnd)->ulHash == ulHash); uiEnd++)
		{
		}
		if (uiEnd - i < REPEATED_EXPRESSION_MINIMUM_PLACES)
		{
			continue;
		}

		abTaken.Init();
		abTaken.GrowTo(uiEnd - i);
		abTaken.Zero();
		for (j = i; j < uiEnd; j++)
		{
			if (abTaken.Get(j - i))
			{
				continue;
			}
			aiGroup.ReInit();
			aiGroup.Add((int)j);
			aiFirst.ReInit();
			Normalise(pasFragments->Get(j), &aiFirst);
			for (k = j + 1; k < uiEnd; k++)
			{
				if (abTaken.Get(k - i))
				{
					continue;
				}
				aiOther.ReInit();
				Normalise(pasFragments->Get(k), &aiOther);
				if ((aiOther.NumElements() == aiFirst.NumElements()) && (memcmp(aiOther.GetData(), aiFirst.GetData(), aiFirst.NumElements() * sizeof(int)) == 0))
				{
					aiGroup.Add((int)k);
					abTaken.Set(k - i, true);
				}
			}
			AddGroup(pasFragments, &aiGroup);
		}
		abTaken.Kill();
	}
	aiOther.Kill();
	aiFirst.Kill();
	aiGroup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A group of REPEATED_EXPRESSION_MINIMUM_PLACES places or more, kept to
// be reported, scored by its tokens times its places.  A place
// overlapping one already in it (two pairs of three statements alike)
// isn't another.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedExpression::AddGroup(CArrayRepeatedFragments* pasFragments, CArrayInt* paiGroup)
{
	CArrayInt			aiPlaces;
	size				i;
	SRepeatedFragment*	psFragment;
	SRepeatedGroup*		psGroup;

	aiPlaces.Init();
	for (i = 0; i < paiGroup->NumElements(); i++)
	{
		psFragment = pasFragments->Get((size)paiGroup->GetValue(i));
		if (!Overlaps(pasFragments, &aiPlaces, psFragment))
		{
			aiPlaces.Add(paiGroup->GetValue(i));
		}
	}
	if (aiPlaces.NumElements() >= REPEATED_EXPRESSION_MINIMUM_PLACES)
	{
		psFragment = pasFragments->Get((size)aiPlaces.GetValue(0));
		psGroup = masGroups.Add();
		psGroup->pasFragments = pasFragments;
		psGroup->aiPlaces.Init();
		psGroup->aiPlaces.Copy(&aiPlaces);
		psGroup->iScore = (psFragment->iLast - psFragment->iFirst + 1) * (int32)aiPlaces.NumElements();
	}
	aiPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The groups, most tokens times places first: a place beside or in one
// reported (the same copied block seen again through another of its
// statements) is left out, and what is left is reported when it is
// still REPEATED_EXPRESSION_MINIMUM_PLACES places in two bodies or more,
// and no more than REPEATED_EXPRESSION_MOST_PLACES (written so often it
// is how the house writes it: a Class()'s fields, a status message).
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedExpression::ReportGroups(void)
{
	size				i;
	size				j;
	SRepeatedGroup*		psGroup;
	SRepeatedFragment*	psFragment;
	SRepeatedFragment*	psTaken;
	CArrayInt			aiPlaces;
	bool				bBodies;

	masGroups.TimSort(CompareRepeatedGroups);
	aiPlaces.Init();
	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		if (psGroup->aiPlaces.NumElements() > REPEATED_EXPRESSION_MOST_PLACES)
		{
			continue;
		}
		aiPlaces.ReInit();
		bBodies = false;
		for (j = 0; j < psGroup->aiPlaces.NumElements(); j++)
		{
			psFragment = psGroup->pasFragments->Get((size)psGroup->aiPlaces.GetValue(j));
			if (!IsNearTaken(psFragment))
			{
				if ((aiPlaces.NumElements() > 0) && (psGroup->pasFragments->Get((size)aiPlaces.GetValue(0))->iBody != psFragment->iBody))
				{
					bBodies = true;
				}
				aiPlaces.Add(psGroup->aiPlaces.GetValue(j));
			}
		}
		if ((aiPlaces.NumElements() < REPEATED_EXPRESSION_MINIMUM_PLACES) || !bBodies)
		{
			continue;
		}
		Report(psGroup->pasFragments, &aiPlaces);
		for (j = 0; j < aiPlaces.NumElements(); j++)
		{
			psFragment = psGroup->pasFragments->Get((size)aiPlaces.GetValue(j));
			psTaken = masTaken.Add();
			memcpy(psTaken, psFragment, sizeof(SRepeatedFragment));
		}
	}
	aiPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a fragment is in a place reported, or a statement beside one.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedExpression::IsNearTaken(SRepeatedFragment* psFragment)
{
	size				i;
	SRepeatedFragment*	psTaken;

	for (i = 0; i < masTaken.NumElements(); i++)
	{
		psTaken = masTaken.Get(i);
		if ((psTaken->iBody == psFragment->iBody) && (psTaken->iStatement - 1 < psFragment->iStatement + psFragment->iCount) && (psFragment->iStatement < psTaken->iStatement + psTaken->iCount + 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a fragment shares a statement with one of the places taken.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedExpression::Overlaps(CArrayRepeatedFragments* pasFragments, CArrayInt* paiPlaces, SRepeatedFragment* psFragment)
{
	size				i;
	SRepeatedFragment*	psPlace;

	for (i = 0; i < paiPlaces->NumElements(); i++)
	{
		psPlace = pasFragments->Get((size)paiPlaces->GetValue(i));
		if ((psPlace->iBody == psFragment->iBody) && (psPlace->iStatement < psFragment->iStatement + psFragment->iCount) && (psFragment->iStatement < psPlace->iStatement + psPlace->iCount))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One finding, at the group's first place in file and line order, naming
// the next and how many more.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedExpression::Report(CArrayRepeatedFragments* pasFragments, CArrayInt* paiGroup)
{
	CCPPIndex*				pcIndex;
	SRepeatedFragment*		psFragment;
	SCPPIndexBody*			psBody;
	SCPPIndexStatement*		psStatement;
	SCPPIndexBody*			psFirstBody;
	SCPPIndexStatement*		psFirstStatement;
	SCPPIndexBody*			psSecondBody;
	SCPPIndexStatement*		psSecondStatement;
	CChars					szMessage;
	size					i;

	pcIndex = mpcAnalysis->GetIndex();
	psFirstBody = NULL;
	psFirstStatement = NULL;
	psSecondBody = NULL;
	psSecondStatement = NULL;
	for (i = 0; i < paiGroup->NumElements(); i++)
	{
		psFragment = pasFragments->Get((size)paiGroup->GetValue(i));
		psBody = mpcBodies->GetBody((size)psFragment->iBody);
		psStatement = psBody->masStatements.Get((size)psFragment->iStatement);
		if ((psFirstBody == NULL) || (CAnalysis::ComparePlaces(pcIndex->GetFileName(psBody->uiFile), psStatement->iLine, psStatement->iColumn, pcIndex->GetFileName(psFirstBody->uiFile), psFirstStatement->iLine, psFirstStatement->iColumn) < 0))
		{
			psSecondBody = psFirstBody;
			psSecondStatement = psFirstStatement;
			psFirstBody = psBody;
			psFirstStatement = psStatement;
		}
		else if ((psSecondBody == NULL) || (CAnalysis::ComparePlaces(pcIndex->GetFileName(psBody->uiFile), psStatement->iLine, psStatement->iColumn, pcIndex->GetFileName(psSecondBody->uiFile), psSecondStatement->iLine, psSecondStatement->iColumn) < 0))
		{
			psSecondBody = psBody;
			psSecondStatement = psStatement;
		}
	}

	psFragment = pasFragments->Get((size)paiGroup->GetValue(0));
	szMessage.Init();
	szMessage.Append(psFirstBody->szName.Text());
	szMessage.Append((psFragment->iCount == 2) ? "'s two statements (" : "'s statement (");
	szMessage.Append(psFragment->iLast - psFragment->iFirst + 1);
	szMessage.Append((psFragment->iCount == 2) ? " tokens) are written the same in " : " tokens) is written the same in ");
	szMessage.Append((int32)paiGroup->NumElements());
	szMessage.Append(" places, as in ");
	CAnalysis::AppendPlace(psSecondBody->szName.Text(), pcIndex->GetFileName(psSecondBody->uiFile), psSecondStatement->iLine, &szMessage);
	CAnalysis::AppendOtherPlaces(paiGroup->NumElements() - 2, &szMessage);
	szMessage.Append(": a function, or a value, not named.  Write it once and call it.");
	mpcAnalysis->AddFinding(this, pcIndex->GetFileName(psFirstBody->uiFile), psFirstStatement->iLine, psFirstStatement->iColumn, szMessage.Text());
	szMessage.Kill();
}

