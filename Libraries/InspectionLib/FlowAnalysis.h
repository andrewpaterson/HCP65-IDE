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
#ifndef __FLOW_ANALYSIS_H__
#define __FLOW_ANALYSIS_H__
#include "BaseLib/ArrayTemplate.h"
#include "FlowGraph.h"


typedef CArrayTemplate<uint32>	CArrayFlowWords;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A forward data-flow analysis over a CFlowGraph: a fact a bit (a lattice of sets, Møller and Schwartzbach's), its
//state at each block's start the union of its predecessors' ends (may: on some path) or their intersection (must: on
//every path).  Solve runs the blocks until no start changes; Report runs each block reached once more with bReport
//true, for the check to report from its final states.  A block nothing reaches is never run.  A backward analysis
//(liveness) starts at the exit and goes against the edges, each block's elements last first; it reports only from the
//blocks the entry reaches, and has no End or Edge.  A derived check gives
//the start (Entry) and what each element does (Transfer), and End for the end of the body; Edge, what is known on the
//way out of a block that ends in a condition when it was true or false.
//BaseLib's CArrayBit holds bits but has no union or intersection, so the states are words of their own.
class CFlowAnalysis
{
protected:
	CFlowGraph*			mpcGraph;
	size				muiBits;
	size				muiWords;
	bool				mbMay;
	bool				mbBackward;		//Each block's start is its end: the state its successors give it, its elements run last first.
	CArrayFlowWords		mauiStarts;		//Each block's start, muiWords words a block.
	CArrayInt			maiReached;		//Each block: 1 if a path reaches it (backward: from it to the exit).
	CArrayInt			maiEntered;		//Backward: each block, 1 if a path from the entry reaches it.

public:
			void	Init(CFlowGraph* pcGraph, size uiBits, bool bMay, bool bBackward = false);
	virtual	void	Kill(void);

			void	Solve(void);
			void	Report(void);

	virtual	void	Entry(uint32* puiState) =0;
	virtual	void	Transfer(CCPPSyntax* pcElement, uint32* puiState, bool bReport) =0;
	virtual	void	End(uint32* puiState);
	virtual	void	Edge(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState);

	static	bool	Get(uint32* puiState, size uiBit);
	static	void	Set(uint32* puiState, size uiBit, bool bValue);

protected:
			uint32*	GetStart(size uiBlock);
			void	RunBlock(size uiBlock, uint32* puiState, bool bReport);
			void	FindEntered(void);
			bool	Meet(uint32* puiDest, uint32* puiSource);
};


#endif // __FLOW_ANALYSIS_H__
