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
#ifndef __LAYER_VIOLATION_H__
#define __LAYER_VIOLATION_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "Inspection.h"


class CWorkspaceIndex;


//Every #include from one project's file of another project's (LayerViolation's edges): the first, and how many.
struct SLayerEdge
{
	size	uiFrom;			//The projects, as the workspace numbers them.
	size	uiTo;
	size	uiCount;		//Its #includes.
	CChars	szFile;			//The first: the file that writes it,
	int32	iLine;			//where,
	int32	iColumn;
	CChars	szIncluded;		//and the file it finds.
	bool	bBroken;		//Reported: no longer part of a cycle.
};


typedef CArrayTemplate<SLayerEdge>	CArrayLayerEdges;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The libraries' layers (question 24: no library's project references another, so the layers are where the #includes
//go): projects whose files #include each other's headers, through any others, have no order, neither below the other.
//Each cycle is broken where it has the fewest #includes (the edge from one project to another with the fewest, again
//until none is left in a cycle), reported at that edge's first #include.  Review.
class CLayerViolation : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CWorkspaceIndex*	mpcWorkspace;
	CArrayLayerEdges	masEdges;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindEdges(void);
	SLayerEdge*		FindEdge(size uiFrom, size uiTo);
	bool			FindPath(size uiFrom, size uiTo, CArrayInt* paiDest);
	void			Report(SLayerEdge* psEdge, CArrayInt* paiPath);
};


#endif // __LAYER_VIOLATION_H__

