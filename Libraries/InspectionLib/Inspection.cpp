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
#include "CppCompilerLib/CPPIndex.h"
#include "Analysis.h"
#include "Inspection.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillInspectionFindings(CArrayInspectionFindings* pasFindings)
{
	size	i;

	for (i = 0; i < pasFindings->NumElements(); i++)
	{
		pasFindings->Get(i)->szFile.Kill();
		pasFindings->Get(i)->szMessage.Kill();
		pasFindings->Get(i)->szSymbol.Kill();
		pasFindings->Get(i)->szStatements.Kill();
		pasFindings->Get(i)->szNewName.Kill();
	}
	pasFindings->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInspection::Init(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInspection::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// A finding a unit kept under this inspection's name, in a file analysed
// (CUnitInspections::ReportFindings): added as it is.
//
//////////////////////////////////////////////////////////////////////////
void CInspection::AddUnitFinding(CAnalysis* pcAnalysis, SCPPIndexFinding* psFinding, const char* szFileName)
{
	pcAnalysis->AddFinding(this, szFileName, psFinding->iLine, psFinding->iColumn, psFinding->szMessage.Text());
}
