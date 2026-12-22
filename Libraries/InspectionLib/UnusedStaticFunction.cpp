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
#include "UnusedStaticFunction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedStaticFunction::GetName(void)
{
	return "UnusedStaticFunction";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedStaticFunction::GetFinds(void)
{
	return "A function declared `static` (or in an unnamed namespace) in a `.cpp` or `.c` file that nothing in its "
		"file, or in a header or `.inl` file it includes, calls.  Nothing else can call it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedStaticFunction::GetDo(void)
{
	return "Delete it, with [Safe Delete](refactoring/safe-delete.md).";
}


//////////////////////////////////////////////////////////////////////////
//
// The index answers it exactly, but for a use the configuration leaves
// out (#if).
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedStaticFunction::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Each internal function's definition in a unit's file, unused there
// and in the files it includes.  Not one a macro defines, nor one whose
// name another function's body in its file has (a call the index misses,
// through a macro or an #include in the body).
// Static functions of one name in different files share a key, so each
// definition is judged by its own file's references.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedStaticFunction::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	const char*			szFileName;
	size				i;
	size				j;
	CChars				szMessage;
	CMapStringInt		cNamed;
	bool				bNamed;

	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Definition) || !(psLocation->uiFlags & CPPIF_INTERNAL))
			{
				continue;
			}
			szFileName = pcIndex->GetFileName(psLocation->uiFile);
			if (!IsUnitFile(szFileName) || !pcAnalysis->IsAnalysed(szFileName))
			{
				continue;
			}
			if ((psLocation->uiFlags & CPPIF_MACRO) || IsUsedInUnit(pcIndex, pcSymbol, (int32)i, psLocation->uiFile))
			{
				continue;
			}
			cNamed.Init();
			CAnalysis::FindNamesInBodies(pcIndex->GetBodies(), psLocation->uiFile, &cNamed);
			bNamed = CAnalysis::IsNamedElsewhere(pcIndex->GetBodies(), &cNamed, pcSymbol);
			cNamed.Kill();
			if (bNamed)
			{
				continue;
			}
			szMessage.Init(pcSymbol->mszKey.Text());
			szMessage.Append(" is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).");
			CAnalysis::AppendPages(pcIndex, pcSymbol, "It", &szMessage);
			pcAnalysis->AddFinding(this, szFileName, psLocation->iLine, psLocation->iColumn, szMessage.Text(), IF_SafeDelete, pcSymbol->mszKey.Text());
			szMessage.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a reference outside the function itself names it, in uiFile or
// in a file that isn't a unit: a .inl or a header the unit includes may
// call it (TimSort.cpp includes TimSort.inl, which calls its static
// functions).  Another unit's reference names its own function of the
// name.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedStaticFunction::IsUsedInUnit(CCPPIndex* pcIndex, CCPPIndexSymbol* pcSymbol, int32 iSymbol, uint32 uiFile)
{
	size				i;
	SCPPIndexLocation*	psLocation;

	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->iContainer != iSymbol) && ((psLocation->uiFile == uiFile) || !IsUnitFile(pcIndex->GetFileName(psLocation->uiFile))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A .cpp or .c file: a function a header defines static is in every unit
// that includes it, and most of them don't call it.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedStaticFunction::IsUnitFile(const char* szFileName)
{
	CChars	szName;
	bool	bUnit;

	szName.Fake(szFileName);
	bUnit = szName.EndsWithIgnoreCase(".cpp") || szName.EndsWithIgnoreCase(".c");
	return bUnit;
}

