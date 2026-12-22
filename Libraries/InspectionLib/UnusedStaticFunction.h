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
#ifndef __UNUSED_STATIC_FUNCTION_H__
#define __UNUSED_STATIC_FUNCTION_H__
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function with internal linkage (static, or in an unnamed namespace) defined in a .cpp or .c file that nothing in
//its unit uses (its file, or a header or .inl the unit includes): only its own unit could, so it is dead.  Its own recursive calls don't count.
class CUnusedStaticFunction : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			IsUsedInUnit(CCPPIndex* pcIndex, CCPPIndexSymbol* pcSymbol, int32 iSymbol, uint32 uiFile);
	bool			IsUnitFile(const char* szFileName);
};


#endif // __UNUSED_STATIC_FUNCTION_H__

