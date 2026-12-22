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
#include "UnusedLocal.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedLocal::GetName(void)
{
	return "UnusedLocal";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedLocal::GetFinds(void)
{
	return "A local variable that is never used again, or only assigned (`i++` in a test such as `if (i++ > 3)` "
		"reads it).  Not one whose writes do something though nothing reads it: one of a class with a "
		"destructor, its own or a base's (a guard or a holder, [`Ptr`], does its work as it is made and "
		"destroyed), a reference that is written, or a volatile one.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedLocal::GetDo(void)
{
	return "Delete it and its assignments, keeping any calls they make: [Remove "
		"variable](refactoring/safe-delete.md#remove-field-and-remove-variable).";
}


//////////////////////////////////////////////////////////////////////////
//
// New: Review until a sample of its findings has been read.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedLocal::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Each local, in a file analysed, whose references are none or only
// writes.  A local a macro declares isn't judged, nor one whose writes do
// something though nothing reads it (CVariableTypes): one of a class with
// a destructor (CMutexGuard cGuard(&mcLock), Ptr<CWindow> pHeld = this), a
// reference it writes or a volatile one.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLocal::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;
	CArrayInt			aiLocals;
	CArrayInt			aiUses;
	CArrayInt			aiReports;
	CSourceLines		cLines;
	size				i;
	int					iUses;

	pcIndex = pcAnalysis->GetIndex();
	aiLocals.Init();
	aiUses.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if ((pcSymbol->meKind != CPPSK_Variable) || (pcSymbol->mszKey.Text()[0] != '@'))
		{
			continue;
		}
		psDeclaration = pcSymbol->GetDeclaration();
		if (!psDeclaration || (psDeclaration->uiFlags & CPPIF_MACRO) || (psDeclaration->iContainer < 0) || !pcAnalysis->IsAnalysed(pcIndex->GetFileName(psDeclaration->uiFile)))
		{
			continue;
		}
		iUses = CAnalysis::GetUses(pcSymbol, -1);
		if (!(iUses & ANALYSIS_USE_READ))
		{
			aiLocals.Add((int)i);
			aiUses.Add(iUses);
		}
	}

	aiReports.Init();
	cLines.Init();
	CVariableTypes::FindReports(pcIndex, &cLines, &aiLocals, &aiUses, &aiReports);
	for (i = 0; i < aiLocals.NumElements(); i++)
	{
		if (aiReports.GetValue(i) != VR_LeftOut)
		{
			AddFinding(pcAnalysis, pcIndex->GetSymbol((size)aiLocals.GetValue(i)), aiUses.GetValue(i));
		}
	}
	cLines.Kill();
	aiReports.Kill();
	aiUses.Kill();
	aiLocals.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLocal::AddFinding(CAnalysis* pcAnalysis, CCPPIndexSymbol* pcLocal, int iUses)
{
	CCPPIndex*			pcIndex;
	SCPPIndexLocation*	psDeclaration;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	psDeclaration = pcLocal->GetDeclaration();
	szMessage.Init("Local ");
	szMessage.Append(CAnalysis::GetLocalName(pcLocal));
	szMessage.Append(" in ");
	szMessage.Append(pcIndex->GetSymbol((size)psDeclaration->iContainer)->mszKey);
	if (iUses & ANALYSIS_USE_WRITE)
	{
		szMessage.Append(" is assigned but never read.  Remove it and its assignments (Remove variable), keeping any calls in them.");
	}
	else
	{
		//Remove variable, not Safe Delete: it keeps a call its initialiser makes, as IntelliJ's fix for it does.
		szMessage.Append(" is never used.  Remove it (Remove variable), keeping any call in its initialiser.");
	}
	pcAnalysis->AddFinding(this, pcIndex->GetFileName(psDeclaration->uiFile), psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text(), IF_RemoveVariable, pcLocal->mszKey.Text());
	szMessage.Kill();
}

