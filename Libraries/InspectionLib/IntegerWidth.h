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
#ifndef __INTEGER_WIDTH_H__
#define __INTEGER_WIDTH_H__
#include "Inspection.h"


class CCPPTokeniser;
class CCPPSemanticPass;
class CCPPIndexUnit;
class CCPPIndexedFiles;
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The compiler's warnings of an integer's width (CCPPWarnings: a constant that doesn't fit, arithmetic widened after it
//may have wrapped, a shift by the width or more, a loop counter narrower than its bound, a comparison always true or
//false), as each unit's check gave them, kept by the index (CheckUnit, a CUnitInspections check).  Only a 65
//configuration's check gives them: the W65C816's int is 16 bits (the plan's B2; question 6, the selected configuration
//only).  Review until measured.
class CIntegerWidth : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

	static void		CheckUnit(CCPPTokeniser* pcTokeniser, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed);
};


#endif // __INTEGER_WIDTH_H__
