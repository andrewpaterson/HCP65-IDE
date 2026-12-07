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
#ifndef __DEAD_CLUSTER_H__
#define __DEAD_CLUSTER_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A program's function called only by functions that are never run: a group of dead functions that call each other,
//or the helpers of one nothing calls (Chen's reachability).  The function nothing calls is UnusedFunction's (or
//UnusedStaticFunction's, UnusedPrivateMember's); this check reports the ones it keeps alive.  A library's function
//may be called by another solution, so it counts as run, as do the functions UnusedFunction leaves out (virtuals,
//overrides, constructors, destructors, operators, C linkage, main).
class CDeadCluster : public CInspection
{
protected:
	CArrayInt		maiState;		//Each symbol's DEAD_CLUSTER_* state.
	CArrayInt		maiCalls;		//Pairs: the caller, then the function it calls; both candidates.
	CMapStringInt	mcBodyNames;	//A function's name without its parameters ("CApp::Run") to its symbol, -1 if several have it.

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			IsCandidate(CAnalysis* pcAnalysis, CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction);
	void			FindCalls(CCPPIndex* pcIndex, CMapStringInt* pcNamed);
	void			AddCall(int32 iCaller, int32 iCalled);
	void			MarkRun(void);
	void			Report(CAnalysis* pcAnalysis, CCPPIndex* pcIndex, int32 iFunction);
	void			AddBodyName(CCPPIndexSymbol* pcFunction, int32 iSymbol);
};


#endif // __DEAD_CLUSTER_H__

