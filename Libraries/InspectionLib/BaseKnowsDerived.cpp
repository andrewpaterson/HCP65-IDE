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
#include "BaseKnowsDerived.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBaseKnowsDerived::GetName(void)
{
	return "BaseKnowsDerived";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBaseKnowsDerived::GetFinds(void)
{
	return "A virtual member function returning a pointer or reference to a class derived from its own, at any "
		"depth: the base knows one of the classes below it, and its callers ask it what an object is (a function "
		"returning NULL but in the one class that returns itself).  The finding counts its calls, its overrides' "
		"included.  Not a test's.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBaseKnowsDerived::GetDo(void)
{
	return "Make what the callers do with the result a virtual of the base, or keep the derived class where its "
		"type is known.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CBaseKnowsDerived::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every virtual member function declared in the analysed code.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: each check's walk over the index's functions, its own state set up around it.
void CBaseKnowsDerived::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mcLines.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (IsCPPFunctionKind(pcSymbol->meKind) && pcSymbol->mbVirtual)
		{
			InspectFunction(pcSymbol);
		}
	}
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcFunction reported at its declaration if the type it returns, read
// from the declaration's line, is a pointer or reference to a class
// derived from its own.
//
//////////////////////////////////////////////////////////////////////////
void CBaseKnowsDerived::InspectFunction(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psPlace;
	const char*			szLine;
	const char*			szKey;
	size				uiName;
	size				uiOpen;
	CChars				szClass;
	CChars				szType;
	bool				bIndirect;
	CCPPIndexSymbol*	pcClass;
	CCPPIndexSymbol*	pcDerived;
	CChars				szMessage;

	psPlace = mpcAnalysis->GetAnalysedDeclaredPlace(pcFunction);
	if (psPlace == NULL)
	{
		return;
	}
	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (uiName < 2)
	{
		return;
	}
	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine == NULL) || !CSourceLines::ReadTypeBefore(szLine, psPlace->iColumn, &szType, &bIndirect))
	{
		return;
	}
	szClass.Init(szKey, 0, uiName - 2);
	pcClass = mpcIndex->FindSymbol(szClass.Text());
	pcDerived = NULL;
	if (bIndirect && (pcClass != NULL) && IsCPPClassKind(pcClass->meKind))
	{
		pcDerived = CAnalysis::FindDerivedClass(mpcIndex, pcClass, szType.Text(), 0);
	}
	if (pcDerived != NULL)
	{
		szMessage.Init(szKey);
		szMessage.Append(" returns a ");
		szMessage.Append(szType);
		szMessage.Append(", a class derived from ");
		szMessage.Append(szClass);
		szMessage.Append(": the base knows one of the classes derived from it, and its callers ask it what an object is (");
		szMessage.Append((int32)CountCalls(pcFunction));
		szMessage.Append(" calls in this solution).  Make what they do with it a virtual of ");
		szMessage.Append(szClass);
		szMessage.Append(", or keep the derived class where its type is known.");
		mpcAnalysis->AddPlaceFinding(this, psPlace, szMessage.Text());
		szMessage.Kill();
	}
	szClass.Kill();
	szType.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The calls of pcFunction and of the functions overriding it.
//
//////////////////////////////////////////////////////////////////////////
size CBaseKnowsDerived::CountCalls(CCPPIndexSymbol* pcFunction)
{
	CArrayInt			aiFamily;
	CCPPIndexSymbol*	pcMember;
	size				uiCalls;
	size				i;
	size				j;

	aiFamily.Init();
	if (!mpcIndex->FindOverrides(pcFunction, &aiFamily))
	{
		aiFamily.Add(mpcIndex->FindSymbolIndex(pcFunction->mszKey.Text()));
	}
	uiCalls = 0;
	for (i = 0; i < aiFamily.NumElements(); i++)
	{
		pcMember = mpcIndex->GetSymbol((size)aiFamily.GetValue(i));
		for (j = 0; j < pcMember->NumLocations(); j++)
		{
			if (pcMember->GetLocation(j)->uiUsage == CPPUT_Call)
			{
				uiCalls++;
			}
		}
	}
	aiFamily.Kill();
	return uiCalls;
}
