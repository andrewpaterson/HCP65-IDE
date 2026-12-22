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
#ifndef __BASE_KNOWS_DERIVED_H__
#define __BASE_KNOWS_DERIVED_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "SourceLines.h"
#include "Inspection.h"


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A virtual function of a class that returns a pointer or reference to a class derived from it: the base knows one of
//its derived classes, and its callers ask it what an object is (CHCP65Device::AsCoprocessorBoard, NULL but in the
//Coprocessor Board).  Review.
class CBaseKnowsDerived : public CInspection
{
protected:
	CAnalysis*		mpcAnalysis;
	CCPPIndex*		mpcIndex;
	CSourceLines	mcLines;

public:
	const char*			GetName(void) override;
	const char*			GetFinds(void) override;
	const char*			GetDo(void) override;
	EInspectionTier		GetTier(void) override;
	void				Inspect(CAnalysis* pcAnalysis) override;

protected:
	void				InspectFunction(CCPPIndexSymbol* pcFunction);
	size				CountCalls(CCPPIndexSymbol* pcFunction);
};


#endif // __BASE_KNOWS_DERIVED_H__

