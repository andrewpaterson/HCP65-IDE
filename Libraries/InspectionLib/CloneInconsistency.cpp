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
#include "CppCompilerLib/CppTokeniser.h"
#include "Analysis.h"
#include "CloneInconsistency.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareCloneRenames(const void* pvLeft, const void* pvRight)
{
	SCloneRename*	psLeft;
	SCloneRename*	psRight;

	psLeft = (SCloneRename*)pvLeft;
	psRight = (SCloneRename*)pvRight;
	if (psLeft->iFrom != psRight->iFrom)
	{
		return (psLeft->iFrom < psRight->iFrom) ? -1 : 1;
	}
	if (psLeft->iTo != psRight->iTo)
	{
		return (psLeft->iTo < psRight->iTo) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCloneInconsistency::GetName(void)
{
	return "CloneInconsistency";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CCloneInconsistency::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every near pair, families' too: a family's members are where a name
// left as it was is likeliest (Kill's list of fields, a wrapper calling
// its neighbour's function).
//
//////////////////////////////////////////////////////////////////////////
void CCloneInconsistency::Inspect(CAnalysis* pcAnalysis)
{
	size	i;

	mpcAnalysis = pcAnalysis;
	mcNear.Init(pcAnalysis->GetIndex());
	mcNear.Find();
	maiReported.Init();
	for (i = 0; i < mcNear.NumPairs(); i++)
	{
		if (mpcAnalysis->IsCancelled())
		{
			break;
		}
		InspectPair(mcNear.GetPair(i));
	}
	maiReported.Kill();
	mcNear.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pair aligned, its renames read each way: a slip may be in either.
//
//////////////////////////////////////////////////////////////////////////
void CCloneInconsistency::InspectPair(SNearPair* psPair)
{
	CArrayInt			aiMatched;
	CArrayCloneRenames	asRenames;
	SCloneRename*		psRename;
	size				i;
	int32				iSwap;

	aiMatched.Init();
	asRenames.Init();
	mcNear.Align(psPair->iLeft, psPair->iRight, &aiMatched);
	AddRenames(mcNear.GetBody(psPair->iLeft), mcNear.GetBody(psPair->iRight), &aiMatched, &asRenames);
	InspectRenames(psPair->iLeft, psPair->iRight, &asRenames);
	for (i = 0; i < asRenames.NumElements(); i++)
	{
		psRename = asRenames.Get(i);
		iSwap = psRename->iFrom;
		psRename->iFrom = psRename->iTo;
		psRename->iTo = iSwap;
		iSwap = psRename->iFromToken;
		psRename->iFromToken = psRename->iToToken;
		psRename->iToToken = iSwap;
	}
	InspectRenames(psPair->iRight, psPair->iLeft, &asRenames);
	asRenames.Kill();
	aiMatched.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each name of the left matched to the right's (the same name), and each
// gap of one name on each side (a name renamed).
//
//////////////////////////////////////////////////////////////////////////
void CCloneInconsistency::AddRenames(SCPPIndexBody* psLeft, SCPPIndexBody* psRight, CArrayInt* paiMatched, CArrayCloneRenames* pasRenames)
{
	size			i;
	int32			iLeftGap;
	int32			iRightGap;
	int32			iPrevious;
	int32			iMatched;
	int32			iRightCount;
	int*			piLeft;
	int*			piRight;
	SCloneRename*	psRename;

	piLeft = psLeft->maiTokens.GetData() + 1;
	piRight = psRight->maiTokens.GetData() + 1;
	iRightCount = (int32)psRight->maiTokens.NumElements() - 2;
	iLeftGap = 0;
	iPrevious = -1;
	for (i = 0; i <= paiMatched->NumElements(); i++)
	{
		iMatched = (i < paiMatched->NumElements()) ? paiMatched->GetValue(i) : iRightCount;
		if (iMatched < 0)
		{
			iLeftGap++;
			continue;
		}
		iRightGap = iMatched - iPrevious - 1;
		if ((iLeftGap == 1) && (iRightGap == 1) && IsRenameable(piLeft, (int32)i - 1) && IsRenameable(piRight, iMatched - 1))
		{
			psRename = pasRenames->Add();
			psRename->iFrom = piLeft[i - 1];
			psRename->iTo = piRight[iMatched - 1];
			psRename->iFromToken = (int32)i - 1;
			psRename->iToToken = iMatched - 1;
		}
		if ((i < paiMatched->NumElements()) && IsRenameable(piLeft, (int32)i))
		{
			psRename = pasRenames->Add();
			psRename->iFrom = piLeft[i];
			psRename->iTo = piLeft[i];
			psRename->iFromToken = (int32)i;
			psRename->iToToken = iMatched;
		}
		iLeftGap = 0;
		iPrevious = iMatched;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each name of the From body renamed to one other name in the To body in
// CLONE_INCONSISTENCY_MINIMUM_RENAMES places or more, and left as it was
// in exactly one: that one is reported, in the To body.  Not when the
// two names are swapped (IsMirrored), nor when the To body has the name
// anywhere else: then it is a name of its own there, not one left from
// the copy.
//
//////////////////////////////////////////////////////////////////////////
void CCloneInconsistency::InspectRenames(int32 iFrom, int32 iTo, CArrayCloneRenames* pasRenames)
{
	size				i;
	size				uiEnd;
	SCloneRename*		psFirst;
	SCloneRename*		psRename;
	SCloneRename*		psKept;
	int32				iRenamedTo;
	int32				iRenames;
	int32				iKept;
	bool				bOthers;
	CCPPIndexBodies*	pcBodies;

	pcBodies = mpcAnalysis->GetIndex()->GetBodies();
	pasRenames->QuickSort(CompareCloneRenames);
	for (i = 0; i < pasRenames->NumElements(); i = uiEnd)
	{
		psFirst = pasRenames->Get(i);
		iRenamedTo = -1;
		iRenames = 0;
		iKept = 0;
		psKept = NULL;
		bOthers = false;
		for (uiEnd = i; uiEnd < pasRenames->NumElements(); uiEnd++)
		{
			psRename = pasRenames->Get(uiEnd);
			if (psRename->iFrom != psFirst->iFrom)
			{
				break;
			}
			if (psRename->iTo == psRename->iFrom)
			{
				iKept++;
				psKept = psRename;
			}
			else if ((iRenamedTo < 0) || (psRename->iTo == iRenamedTo))
			{
				iRenamedTo = psRename->iTo;
				iRenames++;
			}
			else
			{
				bOthers = true;
			}
		}
		if ((iKept == 1) && (iRenames >= CLONE_INCONSISTENCY_MINIMUM_RENAMES) && !bOthers && !IsMirrored(psFirst->iFrom, iRenamedTo, pasRenames) && (CountToken(mcNear.GetBody(iTo), psFirst->iFrom) == 1))
		{
			Report(iTo, psKept->iToToken, iFrom, pcBodies->GetText(psFirst->iFrom), pcBodies->GetText(iRenamedTo), iRenames);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a body's tokens are iToken.
//
//////////////////////////////////////////////////////////////////////////
int32 CCloneInconsistency::CountToken(SCPPIndexBody* psBody, int32 iToken)
{
	size	i;
	int32	iCount;

	iCount = 0;
	for (i = 0; i < psBody->maiTokens.NumElements(); i++)
	{
		if (psBody->maiTokens.GetValue(i) == iToken)
		{
			iCount++;
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the To body also has iFrom where the From body has iTo: the two
// names swapped, a mirror of the function (Up and Across, red and blue),
// not a copy renamed.
//
//////////////////////////////////////////////////////////////////////////
bool CCloneInconsistency::IsMirrored(int32 iFrom, int32 iTo, CArrayCloneRenames* pasRenames)
{
	size			i;
	SCloneRename*	psRename;

	for (i = 0; i < pasRenames->NumElements(); i++)
	{
		psRename = pasRenames->Get(i);
		if ((psRename->iFrom == iTo) && (psRename->iTo == iFrom))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An identifier not a keyword nor called: a type, a field or a constant
// a copy renames.  Not a local: one left as it was in a copy is a
// parameter or variable of the copy's own, in another role (its readers
// judged 19 of 21 so), and a function called may be another for a
// reason (Clear where the other calls Init again).
//
//////////////////////////////////////////////////////////////////////////
bool CCloneInconsistency::IsRenameable(int* piTokens, int32 iIndex)
{
	int32				iKind;
	int32				iToken;
	const char*			szText;
	char				c;
	CCPPIndexBodies*	pcBodies;

	pcBodies = mpcAnalysis->GetIndex()->GetBodies();
	iToken = piTokens[iIndex];
	iKind = iToken & CPP_BODY_TOKEN_KIND_MASK;
	if (iKind != CPPBT_Fixed)
	{
		return false;
	}
	szText = pcBodies->GetText(iToken);
	c = szText[0];
	if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_')))
	{
		return false;
	}
	if (IsCPPKeyword(szText, strlen(szText), false))
	{
		return false;
	}
	iToken = piTokens[iIndex + 1];
	return ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed) || (StringCompare(pcBodies->GetText(iToken), "(") != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at the statement holding the name left as it was, once
// however many of its body's pairs find it.
//
//////////////////////////////////////////////////////////////////////////
void CCloneInconsistency::Report(int32 iBody, int32 iToken, int32 iOther, const char* szName, const char* szRenamed, int32 iRenames)
{
	SCPPIndexBody*			psBody;
	SCPPIndexBody*			psOther;
	SCPPIndexStatement*		psInnermost;
	CCPPIndex*				pcIndex;
	CChars					szMessage;
	size					i;

	for (i = 0; i < maiReported.NumElements(); i += 2)
	{
		if ((maiReported.GetValue(i) == iBody) && (maiReported.GetValue(i + 1) == iToken))
		{
			return;
		}
	}
	maiReported.Add(iBody);
	maiReported.Add(iToken);

	pcIndex = mpcAnalysis->GetIndex();
	psBody = mcNear.GetBody(iBody);
	psOther = mcNear.GetBody(iOther);
	psInnermost = FindStatement(psBody, iToken + 1);

	szMessage.Init();
	szMessage.Append(psBody->szName.Text());
	szMessage.Append(" has ");
	szMessage.Append(szName);
	szMessage.Append(" here, as ");
	CAnalysis::AppendPlace(psOther->szName.Text(), pcIndex->GetFileName(psOther->uiFile), psOther->iLine, &szMessage);
	szMessage.Append(" does, but ");
	szMessage.Append(szRenamed);
	szMessage.Append(" in the ");
	szMessage.Append(iRenames);
	szMessage.Append(" other places it has ");
	szMessage.Append(szName);
	szMessage.Append(": a rename missed when copying?  Check what it should be.");
	if (psInnermost)
	{
		mpcAnalysis->AddFinding(this, pcIndex->GetFileName(psBody->uiFile), psInnermost->iLine, psInnermost->iColumn, szMessage.Text());
	}
	else
	{
		mpcAnalysis->AddFinding(this, pcIndex->GetFileName(psBody->uiFile), psBody->iLine, psBody->iColumn, szMessage.Text());
	}
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost statement holding a token (its index in the body's
// tokens, the { being 0), or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexStatement* CCloneInconsistency::FindStatement(SCPPIndexBody* psBody, int32 iBodyToken)
{
	size					i;
	SCPPIndexStatement*		psStatement;
	SCPPIndexStatement*		psInnermost;

	psInnermost = NULL;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if ((psStatement->iFirst <= iBodyToken) && (iBodyToken <= psStatement->iLast))
		{
			if ((psInnermost == NULL) || (psStatement->iLast - psStatement->iFirst < psInnermost->iLast - psInnermost->iFirst))
			{
				psInnermost = psStatement;
			}
		}
	}
	return psInnermost;
}

