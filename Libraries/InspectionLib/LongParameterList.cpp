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
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "LongParameterList.h"


//////////////////////////////////////////////////////////////////////////
//
// Each top-level parameter's text in a function's key, as pairs of its
// start and end (paiDest).
//
//////////////////////////////////////////////////////////////////////////
static void FindParameterSpans(const char* szKey, CArrayInt* paiDest)
{
	size	uiOpen;
	size	ui;
	size	uiStart;
	int		iDepth;

	CAnalysis::FindFunctionName(szKey, &uiOpen);
	if ((szKey[uiOpen] != '(') || (szKey[uiOpen + 1] == ')'))
	{
		return;
	}
	iDepth = 0;
	uiStart = uiOpen + 1;
	for (ui = uiStart; szKey[ui] != '\0'; ui++)
	{
		if ((szKey[ui] == '<') || (szKey[ui] == '('))
		{
			iDepth++;
		}
		else if ((szKey[ui] == '>') || (szKey[ui] == ')'))
		{
			if (iDepth == 0)
			{
				paiDest->Add((int)uiStart);
				paiDest->Add((int)ui);
				return;
			}
			iDepth--;
		}
		else if ((szKey[ui] == ',') && (iDepth == 0))
		{
			paiDest->Add((int)uiStart);
			paiDest->Add((int)ui);
			uiStart = ui + 1;
			while (szKey[uiStart] == ' ')
			{
				uiStart++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLongParameterList::GetName(void)
{
	return "LongParameterList";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLongParameterList::GetFinds(void)
{
	return "A function taking eight parameters or more; a virtual one once, at its base.  Not one whose parameters "
		"are all of one type, each named with a final digit (a matrix's elements).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLongParameterList::GetDo(void)
{
	return "Group the parameters that go together into a struct, or split the function.";
}


//////////////////////////////////////////////////////////////////////////
//
// Some long lists are deliberate (a rasteriser's, a printer's): Review.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CLongParameterList::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function of LONG_PARAMETER_LIST_MINIMUM parameters or more, in a
// file analysed, at its first declaration, naming how many and how many
// are bools.
//
//////////////////////////////////////////////////////////////////////////
void CLongParameterList::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*					pcIndex;
	CCPPIndexSymbol*			pcSymbol;
	SCPPIndexLocation*			psPlace;
	SLongParameterList*			psFound;
	CArrayLongParameterLists	asFound;
	CChars						szMessage;
	size						i;
	size						uiOpen;
	size						uiParameters;
	size						uiBools;

	pcIndex = pcAnalysis->GetIndex();
	asFound.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		CAnalysis::FindFunctionName(pcSymbol->mszKey.Text(), &uiOpen);
		if (CAnalysis::CountParameters(pcSymbol->mszKey.Text(), uiOpen) < LONG_PARAMETER_LIST_MINIMUM)
		{
			continue;
		}
		if (!IsCandidate(pcIndex, pcSymbol, &psPlace) || !pcAnalysis->IsAnalysed(pcIndex->GetFileName(psPlace->uiFile)) || IsOverride(pcIndex, pcSymbol))
		{
			continue;
		}
		psFound = asFound.Add();
		psFound->iFunction = (int32)i;
		psFound->iNamed = 0;
		psFound->bIndexed = true;
	}
	FindNames(pcIndex, &asFound);

	for (i = 0; i < asFound.NumElements(); i++)
	{
		psFound = asFound.Get(i);
		pcSymbol = pcIndex->GetSymbol((size)psFound->iFunction);
		if (psFound->bIndexed && (psFound->iNamed > 0) && IsOneType(pcSymbol->mszKey.Text()))
		{
			continue;
		}
		IsCandidate(pcIndex, pcSymbol, &psPlace);
		CAnalysis::FindFunctionName(pcSymbol->mszKey.Text(), &uiOpen);
		uiParameters = CAnalysis::CountParameters(pcSymbol->mszKey.Text(), uiOpen);
		uiBools = CountType(pcSymbol->mszKey.Text(), "bool");
		szMessage.Init();
		szMessage.Append(pcSymbol->mszKey);
		szMessage.Append(" takes ");
		szMessage.Append((int)uiParameters);
		szMessage.Append(" parameters");
		if (uiBools > 1)
		{
			szMessage.Append(", ");
			szMessage.Append((int)uiBools);
			szMessage.Append(" of them bools");
		}
		szMessage.Append(".  Group those that go together into a struct (Introduce Parameter Object), or split the function.");
		pcAnalysis->AddFinding(this, pcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, psPlace->iColumn, szMessage.Text());
		szMessage.Kill();
	}
	asFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction is this check's, and where it is reported
// (*ppsPlace): its first declaration, or its definition if it has none.
// Not one a macro wrote.
//
//////////////////////////////////////////////////////////////////////////
bool CLongParameterList::IsCandidate(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction, SCPPIndexLocation** ppsPlace)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	*ppsPlace = NULL;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Declaration) && (psLocation->uiRole != CPPIR_Definition))
		{
			continue;
		}
		if (psLocation->uiFlags & CPPIF_MACRO)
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
// Whether pcFunction overrides another of its family: a class of the
// family's has pcFunction's class among its derived classes.  The family's
// base is reported for it.
//
//////////////////////////////////////////////////////////////////////////
bool CLongParameterList::IsOverride(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	CArrayInt			aiFamily;
	CCPPIndexSymbol*	pcOther;
	CCPPIndexSymbol*	pcClass;
	int32				iClass;
	int32				iOtherClass;
	size				i;
	bool				bOverride;

	aiFamily.Init();
	bOverride = false;
	iClass = FindClass(pcIndex, pcFunction);
	if ((iClass >= 0) && pcIndex->FindOverrides(pcFunction, &aiFamily))
	{
		for (i = 0; !bOverride && (i < aiFamily.NumElements()); i++)
		{
			pcOther = pcIndex->GetSymbol((size)aiFamily.GetValue(i));
			iOtherClass = FindClass(pcIndex, pcOther);
			if ((pcOther == pcFunction) || (iOtherClass < 0) || (iOtherClass == iClass))
			{
				continue;
			}
			pcClass = pcIndex->GetSymbol((size)iOtherClass);
			bOverride = pcClass->maiDerived.Find(iClass) != ARRAY_ELEMENT_NOT_FOUND;
		}
	}
	aiFamily.Kill();
	return bOverride;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol of a member function's class, -1 for a free function or one
// whose class isn't indexed.
//
//////////////////////////////////////////////////////////////////////////
int32 CLongParameterList::FindClass(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	size	uiName;
	size	uiOpen;
	CChars	szClass;
	int32	iClass;

	uiName = CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
	if (uiName < 2)
	{
		return -1;
	}
	szClass.Init();
	szClass.Append(pcFunction->mszKey.Text(), (int)(uiName - 2));
	iClass = pcIndex->FindSymbolIndex(szClass.Text());
	szClass.Kill();
	return iClass;
}


//////////////////////////////////////////////////////////////////////////
//
// Each found function's parameters' names, from its definition's
// parameter symbols: whether each ends in a digit (f11, a1).
//
//////////////////////////////////////////////////////////////////////////
void CLongParameterList::FindNames(CCPPIndex* pcIndex, CArrayLongParameterLists* pasFound)
{
	CArrayInt			aiSlots;	//Each symbol's place in pasFound, -1 for none.
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;
	SLongParameterList*	psFound;
	size				i;
	int32				iSlot;
	const char*			szName;
	size				uiLength;

	if (pasFound->NumElements() == 0)
	{
		return;
	}
	aiSlots.Init();
	aiSlots.Resize(pcIndex->NumSymbols());
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		aiSlots.SetValue(i, -1);
	}
	for (i = 0; i < pasFound->NumElements(); i++)
	{
		aiSlots.SetValue((size)pasFound->Get(i)->iFunction, (int)i);
	}
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		psDeclaration = CAnalysis::GetDefinitionParameter(pcIndex, i, &pcSymbol);
		if (!psDeclaration)
		{
			continue;
		}
		iSlot = aiSlots.GetValue((size)psDeclaration->iContainer);
		if (iSlot < 0)
		{
			continue;
		}
		psFound = pasFound->Get((size)iSlot);
		szName = CAnalysis::GetLocalName(pcSymbol);
		uiLength = strlen(szName);
		if ((uiLength == 0) || (szName[uiLength - 1] < '0') || (szName[uiLength - 1] > '9'))
		{
			psFound->bIndexed = false;
		}
		psFound->iNamed++;
	}
	aiSlots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all of a function's parameters are of one type (its key's).
//
//////////////////////////////////////////////////////////////////////////
bool CLongParameterList::IsOneType(const char* szKey)
{
	CArrayInt	aiSpans;
	size		i;
	bool		bOne;
	int			iLength;

	aiSpans.Init();
	FindParameterSpans(szKey, &aiSpans);
	bOne = aiSpans.NumElements() > 0;
	iLength = bOne ? aiSpans.GetValue(1) - aiSpans.GetValue(0) : 0;
	for (i = 2; bOne && (i < aiSpans.NumElements()); i += 2)
	{
		bOne = ((aiSpans.GetValue(i + 1) - aiSpans.GetValue(i)) == iLength) && (strncmp(&szKey[aiSpans.GetValue(0)], &szKey[aiSpans.GetValue(i)], (size)iLength) == 0);
	}
	aiSpans.Kill();
	return bOne;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a function's parameters are of type szType (its key's).
//
//////////////////////////////////////////////////////////////////////////
size CLongParameterList::CountType(const char* szKey, const char* szType)
{
	CArrayInt	aiSpans;
	size		i;
	size		uiCount;
	size		uiLength;

	aiSpans.Init();
	FindParameterSpans(szKey, &aiSpans);
	uiLength = strlen(szType);
	uiCount = 0;
	for (i = 0; i < aiSpans.NumElements(); i += 2)
	{
		if (((size)(aiSpans.GetValue(i + 1) - aiSpans.GetValue(i)) == uiLength) && (strncmp(&szKey[aiSpans.GetValue(i)], szType, uiLength) == 0))
		{
			uiCount++;
		}
	}
	aiSpans.Kill();
	return uiCount;
}
