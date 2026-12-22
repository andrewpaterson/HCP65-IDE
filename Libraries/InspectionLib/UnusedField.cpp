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
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "VariableTypes.h"
#include "UnusedField.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedField::GetName(void)
{
	return "UnusedField";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedField::GetFinds(void)
{
	return "A public or protected field nothing reads, written or not; a library's says \"in this solution\".  Not "
		"a static one, a layout's (padding, `#pragma pack`, a hash's key), nor one of a class whose member "
		"functions aren't all defined in the solution.  Nor one whose writes do something though nothing reads "
		"it, a [`Ptr`] reported with no fix, as UnusedPrivateMember.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedField::GetDo(void)
{
	return "Delete it: one never used with Safe Delete, one written with [Remove "
		"field](refactoring/safe-delete.md#remove-field-and-remove-variable), which takes its assignments out "
		"too, keeping any calls in them.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedField::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each public or protected field nothing reads, at its declaration, but
// those whose writes do something all the same (CVariableTypes).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedField::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcField;
	SCPPIndexLocation*	psDeclaration;
	const char*			szFileName;
	size				i;
	int					iUses;
	CArrayInt			aiFields;
	CArrayInt			aiUses;
	CArrayInt			aiReports;

	mpcIndex = pcAnalysis->GetIndex();
	aiFields.Init();
	aiUses.Init();
	mcLines.Init();
	FindLeftOutClasses();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcField = mpcIndex->GetSymbol(i);
		if (!IsCandidate(pcField, &psDeclaration))
		{
			continue;
		}
		szFileName = mpcIndex->GetFileName(psDeclaration->uiFile);
		if (!pcAnalysis->IsAnalysedCode(szFileName) || IsLeftOut(pcField, psDeclaration))
		{
			continue;
		}
		iUses = CVariableTypes::GetUses(mpcIndex, pcField);
		if ((iUses & ANALYSIS_USE_READ) || pcAnalysis->IsNamedUnseen(pcField))
		{
			continue;
		}

		aiFields.Add((int)i);
		aiUses.Add(iUses);
	}

	aiReports.Init();
	CVariableTypes::FindReports(mpcIndex, &mcLines, &aiFields, &aiUses, &aiReports);
	for (i = 0; i < aiFields.NumElements(); i++)
	{
		if (aiReports.GetValue(i) != VR_LeftOut)
		{
			AddFinding(pcAnalysis, mpcIndex->GetSymbol((size)aiFields.GetValue(i)), aiUses.GetValue(i), aiReports.GetValue(i) != VR_NoFix);
		}
	}
	aiReports.Kill();
	aiUses.Kill();
	aiFields.Kill();
	mcLeftOut.Kill();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
// bFix is false for a field a person has to look at: a Ptr (VR_NoFix).
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: what the two share is CVariableTypes::AppendRemedy; each says its own findings.
void CUnusedField::AddFinding(CAnalysis* pcAnalysis, CCPPIndexSymbol* pcField, int iUses, bool bFix)
{
	SCPPIndexLocation*	psDeclaration;
	const char*			szFileName;
	CChars				szMessage;
	EInspectionFix		eFix;

	IsCandidate(pcField, &psDeclaration);
	szFileName = mpcIndex->GetFileName(psDeclaration->uiFile);
	szMessage.Init(pcField->mszKey);
	if (iUses & ANALYSIS_USE_WRITE)
	{
		szMessage.Append(" is written but never read");
	}
	else
	{
		szMessage.Append(" is never used");
	}
	if (!pcAnalysis->IsProgramFile(szFileName))
	{
		szMessage.Append(" in this solution");
	}
	eFix = CVariableTypes::AppendRemedy(iUses, bFix, &szMessage);
	CAnalysis::AppendPages(mpcIndex, pcField, "It", &szMessage);
	pcAnalysis->AddFinding(this, szFileName, psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text(), eFix, bFix ? pcField->mszKey.Text() : NULL);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcField is a field no class declares private, nor a macro, and
// where it is declared.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedField::IsCandidate(CCPPIndexSymbol* pcField, SCPPIndexLocation** ppsDeclaration)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	if (pcField->meKind != CPPSK_Field)
	{
		return false;
	}
	*ppsDeclaration = NULL;
	for (i = 0; i < pcField->NumLocations(); i++)
	{
		psLocation = pcField->GetLocation(i);
		if (psLocation->uiFlags & (CPPIF_PRIVATE | CPPIF_MACRO))
		{
			return false;
		}
		if ((*ppsDeclaration == NULL) && ((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)))
		{
			*ppsDeclaration = psLocation;
		}
	}
	return *ppsDeclaration != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The classes whose fields aren't judged, in mcLeftOut: one with a member
// function declared and not defined (not a virtual: it may be pure), so
// its code isn't all in the solution; a layout, one with a field named for
// padding; and a hash's key, whose fields are hashed and compared whole.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedField::FindLeftOutClasses(void)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;
	CChars				szClass;
	CChars				szName;
	bool				bLeftOut;

	mcLeftOut.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		bLeftOut = false;
		if (IsCPPFunctionKind(pcSymbol->meKind))
		{
			bLeftOut = !pcSymbol->mbVirtual && (pcSymbol->GetDefinition() == NULL) && (pcSymbol->GetDeclaration() != NULL);
		}
		else if (pcSymbol->meKind == CPPSK_Field)
		{
			szName.Init(CAnalysis::GetLocalName(pcSymbol));
			bLeftOut = szName.ContainsIgnoreCase("pad") || szName.ContainsIgnoreCase("reserved") || szName.ContainsIgnoreCase("unused") || szName.ContainsIgnoreCase("spare");
			szName.Kill();
		}
		else if (IsCPPClassKind(pcSymbol->meKind) && IsHashKey(pcSymbol))
		{
			mcLeftOut.Put(pcSymbol->mszKey.Text(), 1);
		}
		if (bLeftOut)
		{
			szClass.Init();
			GetClass(pcSymbol, &szClass);
			if (!szClass.Empty())
			{
				mcLeftOut.Put(szClass.Text(), 1);
			}
			szClass.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcField isn't judged: its class is left out (FindLeftOutClasses),
// its declaration says static, or its file has #pragma pack.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedField::IsLeftOut(CCPPIndexSymbol* pcField, SCPPIndexLocation* psDeclaration)
{
	CChars			szClass;
	bool			bLeftOut;
	CArrayChars*	paszLines;
	const char*		szLine;
	const char*		szStatic;
	size			i;

	szClass.Init();
	GetClass(pcField, &szClass);
	bLeftOut = mcLeftOut.Get(szClass.Text(), 0) == 1;
	szClass.Kill();
	if (bLeftOut)
	{
		return true;
	}
	paszLines = mcLines.Get(mpcIndex->GetFileName(psDeclaration->uiFile));
	if ((paszLines == NULL) || (psDeclaration->iLine < 0) || ((size)psDeclaration->iLine >= paszLines->NumElements()))
	{
		return true;
	}
	szLine = paszLines->GetText((size)psDeclaration->iLine);
	szStatic = strstr(szLine, "static");
	if ((szStatic != NULL) && (szStatic - szLine < psDeclaration->iColumn) && ((szStatic == szLine) || !CTextNavigation::IsWordChar(szStatic[-1])) && !CTextNavigation::IsWordChar(szStatic[6]))
	{
		return true;
	}
	for (i = 0; i < paszLines->NumElements(); i++)
	{
		if (strstr(paszLines->GetText(i), "#pragma pack") != NULL)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// pcMember's class: its key before its name ("CFoo" of "CFoo::miSize").
//
//////////////////////////////////////////////////////////////////////////
void CUnusedField::GetClass(CCPPIndexSymbol* pcMember, CChars* pszDest)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;

	szKey = pcMember->mszKey.Text();
	if (IsCPPFunctionKind(pcMember->meKind))
	{
		uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	}
	else
	{
		uiName = (size)(CAnalysis::GetLocalName(pcMember) - szKey);
	}
	if (uiName >= 2)
	{
		pszDest->Append(szKey, uiName - 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass is a template argument of a hash map's or set's, read
// from the line ("CHashMapTemplate<SCPPHeaderPlace, int32>").
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedField::IsHashKey(CCPPIndexSymbol* pcClass)
{
	SCPPIndexLocation*	psLocation;
	CArrayChars*		paszLines;
	const char*			szLine;
	const char*			szHash;
	size				i;

	for (i = 0; i < pcClass->NumLocations(); i++)
	{
		psLocation = pcClass->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage != CPPUT_TemplateArgument))
		{
			continue;
		}
		paszLines = mcLines.Get(mpcIndex->GetFileName(psLocation->uiFile));
		if ((paszLines == NULL) || (psLocation->iLine < 0) || ((size)psLocation->iLine >= paszLines->NumElements()))
		{
			continue;
		}
		szLine = paszLines->GetText((size)psLocation->iLine);
		szHash = strstr(szLine, "Hash");
		if ((szHash != NULL) && (szHash - szLine < psLocation->iColumn))
		{
			return true;
		}
	}
	return false;
}
