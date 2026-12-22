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
#ifndef __FORWARDING_FUNCTION_H__
#define __FORWARDING_FUNCTION_H__
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function whose body only passes its parameters on to another function, "{ return Other(a, b); }", that only one
//place calls: a layer that adds nothing, to inline.  Not a callback (its address is taken: its signature is fixed),
//a member called from outside its class (the class's interface), a virtual function or an override (its signature is its base's), a constructor, destructor or operator, one with C
//linkage or a macro wrote, an overload (the body's name is then several functions'), nor one whose name several
//bodies have (the index may miss a call).  Not one inside an #if or with one in its body: under another configuration
//it may do more (CAnalysis::IsConditional).
class CForwardingFunction : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			IsForwarding(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, size uiParameters, CChars* pszCallee);
	int32			FindOnlyCaller(CCPPIndexSymbol* pcFunction, int32 iFunction);
	bool			IsNamedInSeveral(CMapStringInt* pcNamed, CCPPIndexSymbol* pcFunction);
	bool			IsInClassOf(CCPPIndexSymbol* pcFunction, CCPPIndexSymbol* pcCaller);
};


#endif // __FORWARDING_FUNCTION_H__

