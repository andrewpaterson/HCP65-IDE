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
#ifndef __UNINITIALISED_LOCAL_H__
#define __UNINITIALISED_LOCAL_H__
#include "Inspection.h"
#include "LocalFlow.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A local read where a path from its declaration reaches without anything setting it (one of the checks within a function):
//the first such read of each local.  Only a scalar (an integer, an enum, a float, a pointer) declared with no
//initialiser; assigning it, taking its address or passing it to a reference that isn't const sets it (as is passing
//it to a function the pass didn't resolve).  A read in the right of && or ||, or in an arm of ?:, isn't reported: the
//graph doesn't split them, and what decides whether it runs often sets the local (i == 0 || x < fMin).  A local set
//under a condition and read under it again isn't reported: the flow keeps its facts apart for each value of up to
//LOCAL_FLOW_CONDITIONS conditions (CFlowConditions), a flag set with a literal among them.  Review.
class CUninitialisedLocal : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
};


//The flow: a local's bit is set where it may not have been given a value yet (union: on some path).
class CUninitialisedLocalFlow : public CLocalFlow
{
public:
	void	Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport) override;

protected:
	bool	Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass) override;
	void	Call(CCPPSyntax* pcNode, uint32* puiState, bool bReport);
	void	Read(int iLocal, CCPPSyntax* pcName, uint32* puiState, bool bReport);
};


#endif // __UNINITIALISED_LOCAL_H__
