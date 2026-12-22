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
#ifndef __SINGLE_IMPLEMENTATION_H__
#define __SINGLE_IMPLEMENTATION_H__
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An abstract class (a virtual function of it is declared and never defined: pure) that one class derives from, and
//nothing from that: an interface with one implementation, speculative until a second comes.  Not when that class is a
//test's (the real implementations are elsewhere), nor a pure interface (no base, no field, every member pure: it
//breaks a dependency).
class CSingleImplementation : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindAbstractClasses(CCPPIndex* pcIndex, CMapStringInt* pcDest);
	bool			IsInterface(CCPPIndex* pcIndex, CCPPIndexSymbol* pcClass);
};


#endif // __SINGLE_IMPLEMENTATION_H__

