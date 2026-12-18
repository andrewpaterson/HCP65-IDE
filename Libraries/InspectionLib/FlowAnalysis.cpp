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
#include "FlowAnalysis.h"


//////////////////////////////////////////////////////////////////////////
//
// uiBits facts over pcGraph; bMay joins paths by union, else by
// intersection.
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::Init(CFlowGraph* pcGraph, size uiBits, bool bMay, bool bBackward)
{
	size	i;

	mpcGraph = pcGraph;
	muiBits = uiBits;
	muiWords = (uiBits + 31) / 32;
	if (muiWords == 0)
	{
		muiWords = 1;
	}
	mbMay = bMay;
	mbBackward = bBackward;
	mauiStarts.Init();
	mauiStarts.Resize(muiWords * pcGraph->NumBlocks());
	memset(mauiStarts.GetData(), 0, muiWords * pcGraph->NumBlocks() * sizeof(uint32));
	maiReached.Init();
	maiEntered.Init();
	for (i = 0; i < pcGraph->NumBlocks(); i++)
	{
		maiReached.Add(0);
		maiEntered.Add(mbBackward ? 0 : 1);
	}
	if (mbBackward)
	{
		FindEntered();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Backward: the blocks a path from the entry reaches, the only ones it
// reports from.
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::FindEntered(void)
{
	CArrayInt		aiWork;
	SFlowBlock*		psBlock;
	size			uiBlock;
	size			i;
	int				iNext;

	if (mpcGraph->NumBlocks() == 0)
	{
		return;
	}
	aiWork.Init();
	aiWork.Add(0);
	maiEntered.SetValue(0, 1);
	while (aiWork.NumElements() > 0)
	{
		uiBlock = (size)aiWork.GetValue(aiWork.NumElements() - 1);
		aiWork.RemoveTail();
		psBlock = mpcGraph->GetBlock(uiBlock);
		for (i = 0; i < psBlock->aiSuccessors.NumElements(); i++)
		{
			iNext = psBlock->aiSuccessors.GetValue(i);
			if (maiEntered.GetValue((size)iNext) == 0)
			{
				maiEntered.SetValue((size)iNext, 1);
				aiWork.Add(iNext);
			}
		}
	}
	aiWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::Kill(void)
{
	maiReached.Kill();
	maiEntered.Kill();
	mauiStarts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32* CFlowAnalysis::GetStart(size uiBlock)
{
	return mauiStarts.Get(uiBlock * muiWords);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFlowAnalysis::Get(uint32* puiState, size uiBit)
{
	return (puiState[uiBit / 32] & (1u << (uiBit % 32))) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::Set(uint32* puiState, size uiBit, bool bValue)
{
	if (bValue)
	{
		puiState[uiBit / 32] |= (1u << (uiBit % 32));
	}
	else
	{
		puiState[uiBit / 32] &= ~(1u << (uiBit % 32));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// puiSource joined into puiDest; true if puiDest changed.
//
//////////////////////////////////////////////////////////////////////////
bool CFlowAnalysis::Meet(uint32* puiDest, uint32* puiSource)
{
	size	i;
	uint32	uiJoined;
	bool	bChanged;

	bChanged = false;
	for (i = 0; i < muiWords; i++)
	{
		uiJoined = mbMay ? (puiDest[i] | puiSource[i]) : (puiDest[i] & puiSource[i]);
		if (uiJoined != puiDest[i])
		{
			puiDest[i] = uiJoined;
			bChanged = true;
		}
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// A block's elements in order, from puiState (its start) to its end.
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::RunBlock(size uiBlock, uint32* puiState, bool bReport)
{
	SFlowBlock*	psBlock;
	size		i;

	psBlock = mpcGraph->GetBlock(uiBlock);
	for (i = 0; i < psBlock->apcElements.NumElements(); i++)
	{
		Transfer(psBlock->apcElements.GetPtr(mbBackward ? psBlock->apcElements.NumElements() - 1 - i : i), puiState, bReport);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every reached block's start, until none changes.  A block is first
// given its first predecessor's end; the rest are joined into it.  The
// transfers only set and clear bits, each the same whatever the others
// are, so the starts only grow (may) or shrink (must) and it ends.
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::Solve(void)
{
	CArrayInt		aiWork;
	CArrayFlowWords	auiState;
	uint32*			puiState;
	uint32*			puiStart;
	uint32*			puiEdge;
	SFlowBlock*		psBlock;
	CArrayInt*		paiNext;
	size			uiBlock;
	size			i;
	int				iNext;

	if (mpcGraph->NumBlocks() == 0)
	{
		return;
	}
	auiState.Init();
	auiState.Resize(muiWords * 2);
	puiState = auiState.Get(0);
	puiEdge = auiState.Get(muiWords);

	uiBlock = mbBackward ? 1 : 0;
	Entry(GetStart(uiBlock));
	maiReached.SetValue(uiBlock, 1);
	aiWork.Init();
	aiWork.Add((int)uiBlock);
	while (aiWork.NumElements() > 0)
	{
		uiBlock = (size)aiWork.GetValue(aiWork.NumElements() - 1);
		aiWork.RemoveTail();
		memcpy(puiState, GetStart(uiBlock), muiWords * sizeof(uint32));
		RunBlock(uiBlock, puiState, false);

		psBlock = mpcGraph->GetBlock(uiBlock);
		paiNext = mbBackward ? &psBlock->aiPredecessors : &psBlock->aiSuccessors;
		for (i = 0; i < paiNext->NumElements(); i++)
		{
			iNext = paiNext->GetValue(i);
			puiStart = GetStart((size)iNext);
			memcpy(puiEdge, puiState, muiWords * sizeof(uint32));
			if (!mbBackward && psBlock->pcCondition && ((iNext == psBlock->iTrue) || (iNext == psBlock->iFalse)))
			{
				Edge(psBlock->pcCondition, iNext == psBlock->iTrue, puiEdge);
			}
			if (maiReached.GetValue((size)iNext) == 0)
			{
				memcpy(puiStart, puiEdge, muiWords * sizeof(uint32));
				maiReached.SetValue((size)iNext, 1);
				aiWork.Add(iNext);
			}
			else if (Meet(puiStart, puiEdge))
			{
				if (aiWork.Find(iNext) == ARRAY_ELEMENT_NOT_FOUND)
				{
					aiWork.Add(iNext);
				}
			}
		}
	}
	aiWork.Kill();
	auiState.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each reached block run once more from its final start, reporting, and
// End given the state where the body ends, if a path reaches it.
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::Report(void)
{
	CArrayFlowWords	auiState;
	uint32*			puiState;
	size			i;

	auiState.Init();
	auiState.Resize(muiWords);
	puiState = auiState.Get(0);
	for (i = 0; i < mpcGraph->NumBlocks(); i++)
	{
		if ((maiReached.GetValue(i) == 0) || (maiEntered.GetValue(i) == 0))
		{
			continue;
		}
		memcpy(puiState, GetStart(i), muiWords * sizeof(uint32));
		RunBlock(i, puiState, true);
		if (!mbBackward && ((int)i == mpcGraph->GetFallsOff()))
		{
			End(puiState);
		}
	}
	auiState.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The state where the body ends without a return: nothing by default.
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::End(uint32* puiState)
{
	(void)puiState;
}


//////////////////////////////////////////////////////////////////////////
//
// The way out of a block ending in pcCondition, when it was bTrue:
// nothing more is known by default.
//
//////////////////////////////////////////////////////////////////////////
void CFlowAnalysis::Edge(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState)
{
	(void)pcCondition;
	(void)bTrue;
	(void)puiState;
}
