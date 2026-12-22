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
#include "UnusedFunction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedFunction::GetName(void)
{
	return "UnusedFunction";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedFunction::GetFinds(void)
{
	return "A function in one of a program's files (a project that isn't a library) that nothing in the solution "
		"calls but itself, and whose name no other function's body has.  Not a static or private one (the checks "
		"above); a virtual function or an override; a constructor, destructor or operator; an `extern \"C\"` "
		"one; one a macro writes; or `main`.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedFunction::GetDo(void)
{
	return "Delete it, with [Safe Delete](refactoring/safe-delete.md).";
}


//////////////////////////////////////////////////////////////////////////
//
// Review: of 15 read (2026-12-07), 9 real; the rest were kept on purpose
// (a test unit compiled as data, a disabled test, one of a family of
// handlers), called under another configuration's #if, or taken by a
// global's initialiser a macro wrote, which the index misses.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedFunction::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function with no reference outside itself, declared in a file
// analysed: a program's here, a library's in CUnusedLibraryFunction.  The
// index misses some calls (through a Ptr, a getter's result, a macro), so
// a function whose name another body has is taken as used.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedFunction::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psPlace;
	const char*			szFileName;
	size				i;
	CMapStringInt		cNamed;
	CArrayInt			aiFound;

	pcIndex = pcAnalysis->GetIndex();
	aiFound.Init();
	cNamed.Init();
	CAnalysis::FindNamesInBodies(pcIndex->GetBodies(), -1, &cNamed);
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind) || !IsCandidate(pcIndex, pcSymbol, &psPlace))
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psPlace->uiFile);
		if (!pcAnalysis->IsAnalysed(szFileName) || (pcAnalysis->IsProgramFile(szFileName) != IsProgramCheck()) || (CAnalysis::GetUses(pcSymbol, (int32)i) & ANALYSIS_USE_READ))
		{
			continue;
		}
		if (pcSymbol->mbVirtual || CAnalysis::IsSpecialMember(pcSymbol->mszKey.Text()) || CAnalysis::IsNamedElsewhere(pcIndex->GetBodies(), &cNamed, pcSymbol) || IsOverride(pcIndex, pcSymbol))
		{
			continue;
		}
		if (pcAnalysis->IsNamedUnseen(pcSymbol))
		{
			continue;
		}
		aiFound.Add((int)i);
	}
	cNamed.Kill();
	Report(pcAnalysis, &aiFound);
	aiFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A finding for each function found (paiFound, their symbols).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedFunction::Report(CAnalysis* pcAnalysis, CArrayInt* paiFound)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psPlace;
	size				i;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < paiFound->NumElements(); i++)
	{
		pcSymbol = pcIndex->GetSymbol((size)paiFound->GetValue(i));
		IsCandidate(pcIndex, pcSymbol, &psPlace);
		szMessage.Init();
		AppendMessage(pcSymbol, &szMessage);
		CAnalysis::AppendPages(pcIndex, pcSymbol, "It", &szMessage);
		pcAnalysis->AddFinding(this, pcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, psPlace->iColumn, szMessage.Text(), IF_SafeDelete, pcSymbol->mszKey.Text());
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A program's own check.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedFunction::IsProgramCheck(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnusedFunction::AppendMessage(CCPPIndexSymbol* pcFunction, CChars* pszDest)
{
	pszDest->Append(pcFunction->mszKey);
	pszDest->Append(" is never called.  Delete it (Safe Delete).");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction is this check's to judge, and where it is reported
// (*ppsPlace): its first declaration, or its definition if it has none.
// Not a static or private one (the other checks'), one with C linkage,
// one a macro wrote, nor main.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedFunction::IsCandidate(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction, SCPPIndexLocation** ppsPlace)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	if (pcFunction->mszKey.StartsWith("main("))
	{
		return false;
	}
	*ppsPlace = NULL;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Declaration) && (psLocation->uiRole != CPPIR_Definition))
		{
			continue;
		}
		if (psLocation->uiFlags & (CPPIF_INTERNAL | CPPIF_PRIVATE | CPPIF_C_LINKAGE | CPPIF_MACRO))
		{
			return false;
		}
		if ((*ppsPlace == NULL) || ((psLocation->uiRole == CPPIR_Declaration) && ((*ppsPlace)->uiRole == CPPIR_Definition)))
		{
			*ppsPlace = psLocation;
		}
	}
	return *ppsPlace != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction overrides or is overridden: a call through its base
// is a call of it.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedFunction::IsOverride(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	CArrayInt	aiOverrides;
	bool		bOverrides;

	aiOverrides.Init();
	bOverrides = pcIndex->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	return bOverrides;
}

