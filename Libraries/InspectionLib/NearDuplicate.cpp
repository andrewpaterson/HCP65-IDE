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
	SNearPair*		psBest;
	SCPPIndexBody*	psBody;
	SCPPIndexBody*	psOther;
	int32			iBest;
	int32			iBody;
	int32			iOther;
	int32			iSide;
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
		for (iSide = 0; iSide < 2; iSide++)
		{
			iBody = (iSide == 0) ? psPair->iLeft : psPair->iRight;
			aiCount.SetValue((size)iBody, aiCount.GetValue((size)iBody) + 1);
			iBest = aiBest.GetValue((size)iBody);
			if ((iBest < 0) || (cNear.GetPair((size)iBest)->iPercent < psPair->iPercent))
			{
				aiBest.SetValue((size)iBody, (int)i);
			}
		}
	}

	for (i = 0; i < uiBodies; i++)
	{
		iBest = aiBest.GetValue(i);
		if ((iBest < 0) || abFamily.Get(i))
		{
			continue;
		}
		psBest = cNear.GetPair((size)iBest);
		iOther = (psBest->iLeft == (int32)i) ? psBest->iRight : psBest->iLeft;
		psBody = cNear.GetBody((int32)i);
		psOther = cNear.GetBody(iOther);

		szMessage.Init();
		szMessage.Append(psBody->szName.Text());
		szMessage.Append("'s body is ");
		szMessage.Append(psBest->iPercent);
		szMessage.Append("% the same as ");
		CAnalysis::AppendPlace(psOther->szName.Text(), pcIndex->GetFileName(psOther->uiFile), psOther->iLine, &szMessage);
		CAnalysis::AppendOtherPlaces((size)(aiCount.GetValue(i) - 1), &szMessage);
		szMessage.Append(": copied and changed.  Keep one, what differs passed to it.");
		pcAnalysis->AddFinding(this, pcIndex->GetFileName(psBody->uiFile), psBody->iLine, psBody->iColumn, szMessage.Text());
		szMessage.Kill();
	}
	abFamily.Kill();
	aiCount.Kill();
	aiBest.Kill();
	cNear.Kill();
}
