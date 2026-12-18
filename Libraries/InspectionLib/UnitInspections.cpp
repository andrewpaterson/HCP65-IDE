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
#include "IntegerWidth.h"
#include "UnitInspections.h"


//The one the indexes are given: it keeps nothing.
static CUnitInspections	gcUnitInspections;


//////////////////////////////////////////////////////////////////////////
//
// The checks of a unit gathered into pcDest (CCPPIndexUnitChecks).
//
//////////////////////////////////////////////////////////////////////////
void CUnitInspections::CheckUnit(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed)
{
	(void)pcTree;
	CIntegerWidth::CheckUnit(pcTokeniser, pcPass, pcDest, pcIndexed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnitInspections* GetUnitInspections(void)
{
	return &gcUnitInspections;
}
