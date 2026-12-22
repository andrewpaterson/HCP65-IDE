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
#include "VariableTypes.h"
#include "UnusedPrivateMember.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedPrivateMember::GetName(void)
{
	return "UnusedPrivateMember";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedPrivateMember::GetFinds(void)
{
	return "A class's private member function that nothing calls but itself, or private field that nothing reads "
		"(never used, or only assigned).  Not a constructor, destructor, operator or virtual function: those are "
		"made private to forbid them or to be overridden.  Nor a field whose writes do something though nothing "
		"reads it: see UnusedLocal, and a union's field, which another of its fields reads; but a [`Ptr`] is "
		"reported, with no fix, as it may be there to keep its object alive.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedPrivateMember::GetDo(void)
{
	return "Delete it, with [Safe Delete](refactoring/safe-delete.md); a field that is only assigned, with [Remove "
		"field](refactoring/safe-delete.md#remove-field-and-remove-variable), which takes its assignments out "
		"too, keeping any calls in them.";
}


//////////////////////////////////////////////////////////////////////////
//
// All 11 of its findings in CommonLibraries and HCP65-IDE were read real
// (2026-12-07): the index answers it but for a use under another
// configuration's #if.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedPrivateMember::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Each private member, declared in a file analysed: a function with no
// call outside its own body, a field with no reference that reads it (but
// one whose writes do something all the same: CVariableTypes).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedPrivateMember::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;
	const char*			szFileName;
	size				i;
	int					iUses;
	bool				bFunction;
	CArrayInt			aiOverrides;
	bool				bOverrides;
	CArrayInt			aiMembers;
	CArrayInt			aiUses;
	CArrayInt			aiReports;
	CSourceLines		cLines;

	pcIndex = pcAnalysis->GetIndex();
	aiMembers.Init();
	aiUses.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		bFunction = IsCPPFunctionKind(pcSymbol->meKind);
		if ((!bFunction && (pcSymbol->meKind != CPPSK_Field) && (pcSymbol->meKind != CPPSK_Variable)) || !IsPrivate(pcSymbol, &psDeclaration))
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psDeclaration->uiFile);
		if (!pcAnalysis->IsAnalysed(szFileName))
		{
			continue;
		}
		iUses = bFunction ? CAnalysis::GetUses(pcSymbol, (int32)i) : CVariableTypes::GetUses(pcIndex, pcSymbol);
		if (iUses & ANALYSIS_USE_READ)
		{
			continue;
		}
		if (bFunction)
		{
			if (pcSymbol->mbVirtual || CAnalysis::IsSpecialMember(pcSymbol->mszKey.Text()))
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
		}
		if (pcAnalysis->IsNamedUnseen(pcSymbol))
		{
			continue;
		}

		aiMembers.Add((int)i);
		aiUses.Add(iUses);
	}

	aiReports.Init();
	cLines.Init();
	CVariableTypes::FindReports(pcIndex, &cLines, &aiMembers, &aiUses, &aiReports);
	for (i = 0; i < aiMembers.NumElements(); i++)
	{
		if (aiReports.GetValue(i) != VR_LeftOut)
		{
			AddFinding(pcAnalysis, pcIndex->GetSymbol((size)aiMembers.GetValue(i)), aiUses.GetValue(i), aiReports.GetValue(i) != VR_NoFix);
		}
	}
	cLines.Kill();
	aiReports.Kill();
	aiUses.Kill();
	aiMembers.Kill();
}


//////////////////////////////////////////////////////////////////////////
// bFix is false for a field a person has to look at: a Ptr (VR_NoFix).
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: what the two share is CVariableTypes::AppendRemedy; each says its own findings.
void CUnusedPrivateMember::AddFinding(CAnalysis* pcAnalysis, CCPPIndexSymbol* pcSymbol, int iUses, bool bFix)
{
	CCPPIndex*			pcIndex;
	SCPPIndexLocation*	psDeclaration;
	const char*			szFileName;
	bool				bFunction;
	CChars				szMessage;
	EInspectionFix		eFix;

	pcIndex = pcAnalysis->GetIndex();
	bFunction = IsCPPFunctionKind(pcSymbol->meKind);
	IsPrivate(pcSymbol, &psDeclaration);
	szFileName = pcIndex->GetFileName(psDeclaration->uiFile);
	szMessage.Init(pcSymbol->mszKey);
	if (bFunction)
	{
		szMessage.Append(" is private and nothing calls it");
	}
	else
	{
		szMessage.Append((iUses & ANALYSIS_USE_WRITE) ? " is private and written but never read" : " is private and never used");
	}
	eFix = CVariableTypes::AppendRemedy(bFunction ? 0 : iUses, bFix, &szMessage);
	CAnalysis::AppendPages(pcIndex, pcSymbol, "It", &szMessage);
	pcAnalysis->AddFinding(this, szFileName, psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text(), eFix, bFix ? pcSymbol->mszKey.Text() : NULL);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class declares pcSymbol private (CPPIF_PRIVATE), and where.
// A macro's declaration isn't judged.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedPrivateMember::IsPrivate(CCPPIndexSymbol* pcSymbol, SCPPIndexLocation** ppsDeclaration)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if ((psLocation->uiFlags & CPPIF_PRIVATE) && !(psLocation->uiFlags & CPPIF_MACRO))
		{
			*ppsDeclaration = psLocation;
			return true;
		}
	}
	return false;
}
