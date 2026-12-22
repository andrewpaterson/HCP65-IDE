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
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "SingleImplementation.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSingleImplementation::GetName(void)
{
	return "SingleImplementation";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSingleImplementation::GetFinds(void)
{
	return "An abstract class that only one class derives from; a library's says \"in this solution\".  Not a pure "
		"interface (no base, no field, every member pure), nor one a test derives from.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSingleImplementation::GetDo(void)
{
	return "Push its members down into the derived class, with [Push Members "
		"Down](refactoring/members.md#push-members-down), until a second one comes.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CSingleImplementation::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each abstract class with one derived class, which has none, at the
// class's definition.  A library's is reported too, judged against this
// solution only: its other users can't all be known.
//
//////////////////////////////////////////////////////////////////////////
void CSingleImplementation::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcClass;
	CCPPIndexSymbol*	pcDerived;
	SCPPIndexLocation*	psPlace;
	const char*			szFileName;
	size				i;
	CMapStringInt		cAbstract;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	cAbstract.Init();
	FindAbstractClasses(pcIndex, &cAbstract);
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcClass = pcIndex->GetSymbol(i);
		if (!IsCPPClassKind(pcClass->meKind) || (pcClass->maiDerived.NumElements() != 1) || (cAbstract.Get(pcClass->mszKey.Text(), 0) == 0))
		{
			continue;
		}
		pcDerived = pcIndex->GetSymbol((size)pcClass->maiDerived.GetValue(0));
		if ((pcDerived->maiDerived.NumElements() != 0) || CAnalysis::IsTestSymbol(pcIndex, pcDerived) || IsInterface(pcIndex, pcClass))
		{
			continue;
		}
		psPlace = pcClass->GetDefinition();
		if ((psPlace == NULL) || (psPlace->uiFlags & CPPIF_MACRO))
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psPlace->uiFile);
		if (!pcAnalysis->IsAnalysed(szFileName))
		{
			continue;
		}
		szMessage.Init();
		szMessage.Append(pcClass->mszKey);
		if (pcAnalysis->IsProgramFile(szFileName))
		{
			szMessage.Append(" is abstract and only ");
			szMessage.Append(pcDerived->mszKey);
			szMessage.Append(" derives from it.  Until a second class does, push its members down into ");
		}
		else
		{
			szMessage.Append(" is a library's abstract class and in this solution only ");
			szMessage.Append(pcDerived->mszKey);
			szMessage.Append(" derives from it.  If no other solution derives from it, push its members down into ");
		}
		szMessage.Append(pcDerived->mszKey);
		szMessage.Append(" and use that (Push Members Down).");
		pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, szMessage.Text());
		szMessage.Kill();
	}
	cAbstract.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The classes (their keys, to 1) with a virtual function that is declared
// and nowhere defined: a pure one.
//
//////////////////////////////////////////////////////////////////////////
void CSingleImplementation::FindAbstractClasses(CCPPIndex* pcIndex, CMapStringInt* pcDest)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;
	const char*			szKey;
	size				uiName;
	size				uiOpen;
	CChars				szClass;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind) || !pcSymbol->mbVirtual || (pcSymbol->GetDefinition() != NULL) || (pcSymbol->GetDeclaration() == NULL))
		{
			continue;
		}
		szKey = pcSymbol->mszKey.Text();
		uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
		if (uiName < 2)
		{
			continue;
		}
		szClass.Init(szKey, 0, uiName - 2);
		pcDest->Put(szClass.Text(), 1);
		szClass.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass is a pure interface: no base, no field, and every
// member function (but a destructor) pure.  One breaks a dependency (a
// library calling back into another, a callback's type), and stays.
//
//////////////////////////////////////////////////////////////////////////
bool CSingleImplementation::IsInterface(CCPPIndex* pcIndex, CCPPIndexSymbol* pcClass)
{
	CCPPIndexSymbol*	pcMember;
	size				i;
	size				uiLength;
	const char*			szKey;

	if (pcClass->maiBases.NumElements() != 0)
	{
		return false;
	}
	uiLength = pcClass->mszKey.Length();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcMember = pcIndex->GetSymbol(i);
		szKey = pcMember->mszKey.Text();
		if ((strncmp(szKey, pcClass->mszKey.Text(), uiLength) != 0) || (szKey[uiLength] != ':') || (szKey[uiLength + 1] != ':'))
		{
			continue;
		}
		if (pcMember->meKind == CPPSK_Field)
		{
			return false;
		}
		if (IsCPPFunctionKind(pcMember->meKind) && !CAnalysis::IsSpecialMember(szKey) && (!pcMember->mbVirtual || (pcMember->GetDefinition() != NULL)))
		{
			return false;
		}
	}
	return true;
}
