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
#ifndef __NAME_VARIANT_PAIR_H__
#define __NAME_VARIANT_PAIR_H__
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function nothing calls whose name is a variant of a used one's in the same scope (ParseOld beside Parse, DrawV2 beside
//Draw, CopyOld beside CopyNew): old code kept beside its replacement (Ebrahimi).  Not one whose signature isn't its
//own (a virtual, an override), nor one whose name another body has (the index may miss a call).
class CNameVariantPair : public CInspection
{
protected:
	CCPPIndex*			mpcIndex;
	CMapStringInt		mcFunctions;	//A function's name without parameters ("CApp::Draw") to 1 if one of that name is used, else 0.
	CMapStringInt		mcNamed;		//CAnalysis::FindNamesInBodies.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			IsUsed(CCPPIndexSymbol* pcFunction, int32 iFunction);
	bool			FindUsedVariant(const char* szName, CChars* pszDest);
	bool			IsUsedName(const char* szScope, const char* szName, CChars* pszDest);
};


#endif // __NAME_VARIANT_PAIR_H__

