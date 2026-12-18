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
#include "KillPaths.h"


class CInspection;
class CAnalysis;
class CSourceFile;
class CCPPSyntaxFunctionDefinition;
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The checks that need a unit's syntax tree or its check, which the index doesn't keep: made on each unit as the index
//gathers it, their findings kept in the index (CCPPIndexUnit::AddFinding) for their CInspection to report
//(CIntegerWidth; the flows within a function, CUninitialisedLocal and CKillPaths, over each function's CFlowGraph).
//Give one to the workspace index (CWorkspaceIndex::SetUnitChecks) before it starts, or to CCPPIndex::AddUnit.  It
//keeps nothing, so the gathering threads share it.
class CUnitInspections : public CCPPIndexUnitChecks
{
public:
	void			CheckUnit(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed) override;

	static bool		FindPlace(CCPPTokeniser* pcTokeniser, int iToken, CSourceFile** ppcFile, int32* piLine, int32* piColumn);
	static void		AddFindingAt(CCPPTokeniser* pcTokeniser, int iToken, const char* szCheck, const char* szMessage, CCPPIndexUnit* pcDest);
	static void		ReportFindings(CInspection* pcInspection, CAnalysis* pcAnalysis);
	static void		CheckFunction(CCPPSyntaxFunctionDefinition* pcFunction, CCPPTokeniser* pcTokeniser, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CArrayKillBodies* pasBodies);
};


CUnitInspections*	GetUnitInspections(void);


#endif // __UNIT_INSPECTIONS_H__
