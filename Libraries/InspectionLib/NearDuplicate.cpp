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
#include "BaseLib/ArrayBit.h"
#include "Analysis.h"
#include "NearDuplicate.h"
#include "NearDuplicates.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNearDuplicate::GetName(void)
{
	return "NearDuplicate";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNearDuplicate::GetFinds(void)
{
	return "A function whose body is 70% the same as another's or more, token for token in order (a local any "
		"local, a literal any of its kind), each of 30 tokens and six statements or more; the finding names the "
		"body most like it and how many more there are.  Not two the same but for their locals and literals "
		"(DuplicatedCode's), a test's, nor one of a family: bodies of one shape that differ mostly in the names "
		"they use (wrappers each calling another function, lists of fields).  Nor a pair alike only in shape: "
		"two that are each one switch, or tests and a return, calling nothing and sharing no constant (two "
		"tables of different things), or two in different folders, under 90% the same, naming nothing in common "
		"but their own locals.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNearDuplicate::GetDo(void)
{
	return "Keep one, and pass it what differs.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CNearDuplicate::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each body of a near pair: a finding at its definition naming the body
// most like it, and how many others are near it.  A body in a family's
// pair (one of a set of the same shape, differing in the names it uses)
// isn't reported: its readers judged no family worth merging, and its
// other pairs are the family's shape again.
//
//////////////////////////////////////////////////////////////////////////
void CNearDuplicate::Inspect(CAnalysis* pcAnalysis)
{
	CNearDuplicates	cNear;
	CArrayInt		aiBest;		//By body: the pair most like it, -1 for none.
	CArrayInt		aiCount;	//By body: how many pairs it is in.
	CArrayBit		abFamily;	//By body: whether it is in a family's pair (SNearPair::IsFamily).
	size			i;
	size			uiBodies;
	SNearPair*		psPair;
	SCPPIndexBody*	psBody;
	SCPPIndexBody*	psOther;
	SInspectionFinding*	psFinding;
	int32			iBest;
	CChars			szMessage;
	CCPPIndex*		pcIndex;

	pcIndex = pcAnalysis->GetIndex();
	cNear.Init(pcIndex);
	cNear.Find();

	uiBodies = pcIndex->GetBodies()->NumBodies();
	aiBest.Init();
	aiCount.Init();
	abFamily.Init();
	abFamily.GrowTo(uiBodies);
	abFamily.Zero();
	for (i = 0; i < uiBodies; i++)
	{
		aiBest.Add(-1);
		aiCount.Add(0);
	}
	for (i = 0; i < cNear.NumPairs(); i++)
	{
		psPair = cNear.GetPair(i);
		if (psPair->IsFamily())
		{
			abFamily.Set((size)psPair->iLeft, true);
			abFamily.Set((size)psPair->iRight, true);
			continue;
		}
		if (cNear.IsShapeOnly(psPair))
		{
			continue;
		}
		cNear.CountPair(i, psPair->iLeft, &aiBest, &aiCount);
		cNear.CountPair(i, psPair->iRight, &aiBest, &aiCount);
	}

	for (i = 0; i < uiBodies; i++)
	{
		iBest = aiBest.GetValue(i);
		if ((iBest < 0) || abFamily.Get(i))
		{
			continue;
		}
		psBody = cNear.GetBody((int32)i);
		szMessage.Init();
		cNear.AppendBodyNear((int32)i, (size)iBest, " the same as ", (size)(aiCount.GetValue(i) - 1), &szMessage);
		szMessage.Append(": copied and changed.  Keep one, what differs passed to it.");
		psFinding = pcAnalysis->AddBodyFinding(this, psBody, psBody->iLine, psBody->iColumn, szMessage.Text());
		if (aiCount.GetValue(i) == 1)
		{
			psPair = cNear.GetPair((size)iBest);
			psOther = cNear.GetBody((psPair->iLeft == (int32)i) ? psPair->iRight : psPair->iLeft);
			CAnalysis::SetFindingPair(psFinding, psOther, psOther->iLine, psOther->iColumn);
		}
		szMessage.Kill();
	}
	abFamily.Kill();
	aiCount.Kill();
	aiBest.Kill();
	cNear.Kill();
}
