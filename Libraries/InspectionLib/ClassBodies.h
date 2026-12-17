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
#ifndef __CLASS_BODIES_H__
#define __CLASS_BODIES_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPIndexBodies.h"


class CAnalysis;
class CInspection;


//A class's member functions defined in the analysed code: their bodies, in the bodies' order.
struct SClassBodies
{
	CCPPIndexSymbol*	pcClass;
	CChars				szClass;
	CArrayInt			aiBodies;
	CCPPIndexBodies*	pcBodies;

	size			NumBodies(void) { return aiBodies.NumElements(); }
	SCPPIndexBody*	GetBody(size uiIndex) { return pcBodies->GetBody((size)aiBodies.GetValue(uiIndex)); }
};


typedef CArrayTemplate<SClassBodies>	CArrayClassBodies;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The analysed bodies grouped by their class, for the checks that look at a class's member functions as a whole
//(LargeClass, ClassCohesion).  A body's class is its name less its own ("CApp::Run" is CApp's), kept when the index
//has a class of that name: a namespace's functions aren't a class's.
class CClassBodies
{
protected:
	CArrayClassBodies	masClasses;

public:
	void			Init(CAnalysis* pcAnalysis);
	void			Kill(void);

	size			NumClasses(void);
	SClassBodies*	GetClass(size uiIndex);

	static const char*	GetLocalName(SCPPIndexBody* psBody);
	static void		AddFinding(CAnalysis* pcAnalysis, CInspection* pcInspection, SClassBodies* psClass, const char* szMessage);
};


#endif // __CLASS_BODIES_H__

