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
#ifndef __UNIT_INSPECTIONS_H__
#define __UNIT_INSPECTIONS_H__
#include "CppCompilerLib/CPPIndex.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The checks that need a unit's syntax tree or its check, which the index doesn't keep: made on each unit as the index
//gathers it, their findings kept in the index (CCPPIndexUnit::AddFinding) for their CInspection to report
//(CIntegerWidth).  Give one to the workspace index (CWorkspaceIndex::SetUnitChecks) before it starts, or to
//CCPPIndex::AddUnit.  It keeps nothing, so the gathering threads share it.
class CUnitInspections : public CCPPIndexUnitChecks
{
public:
	void	CheckUnit(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed) override;
};


CUnitInspections*	GetUnitInspections(void);


#endif // __UNIT_INSPECTIONS_H__
