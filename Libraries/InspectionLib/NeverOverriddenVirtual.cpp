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
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "NeverOverriddenVirtual.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNeverOverriddenVirtual::GetName(void)
{
	return "NeverOverriddenVirtual";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNeverOverriddenVirtual::GetFinds(void)
{
	return "A virtual function, not a destructor, that overrides nothing and nothing overrides; a library's says "
		"\"in this solution\", as another solution may override it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNeverOverriddenVirtual::GetDo(void)
{
	return "Make it an ordinary function.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CNeverOverriddenVirtual::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each virtual function with no override either way, at its first
// declaration.  A library's is reported too, judged against this solution
// only: its other users can't all be known.
//
//////////////////////////////////////////////////////////////////////////
void CNeverOverriddenVirtual::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psPlace;
	const char*			szFileName;
	size				i;
	CArrayInt			aiOverrides;
	bool				bOverrides;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind) || !pcSymbol->mbVirtual || CAnalysis::IsSpecialMember(pcSymbol->mszKey.Text()))
		{
			continue;
		}
		psPlace = CAnalysis::GetDeclaredPlace(pcSymbol);
		if (psPlace == NULL)
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psPlace->uiFile);
		if (!pcAnalysis->IsAnalysedCode(szFileName))
		{
			continue;
		}
		aiOverrides.Init();
		bOverrides = pcIndex->FindOverrides(pcSymbol, &aiOverrides);
		aiOverrides.Kill();
		if (bOverrides)
		{
			continue;
		}
		szMessage.Init();
		szMessage.Append(pcSymbol->mszKey);
		if (pcAnalysis->IsProgramFile(szFileName))
		{
			szMessage.Append(" is virtual, but it overrides nothing and nothing overrides it.  Make it an ordinary function.");
		}
		else
		{
			szMessage.Append(" is a library's virtual, but in this solution it overrides nothing and nothing overrides it.  If no other solution overrides it, make it an ordinary function.");
		}
		pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, szMessage.Text());
		szMessage.Kill();
	}
}
