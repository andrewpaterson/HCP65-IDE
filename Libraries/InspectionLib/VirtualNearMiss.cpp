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
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "IndexLib/MethodCallers.h"
#include "Analysis.h"
#include "VirtualNearMiss.h"


//////////////////////////////////////////////////////////////////////////
//
// Two names a letter apart (one added, dropped or changed, or two next to
// each other swapped), or the same but for their letters' case; each
// VIRTUAL_NEAR_MISS_SHORTEST long or longer.
//
//////////////////////////////////////////////////////////////////////////
bool AreVirtualNamesNear(const char* szLeft, size uiLeft, const char* szRight, size uiRight)
{
	size	uiStart;
	size	uiLeftEnd;
	size	uiRightEnd;

	if ((uiLeft < VIRTUAL_NEAR_MISS_SHORTEST) || (uiRight < VIRTUAL_NEAR_MISS_SHORTEST))
	{
		return false;
	}
	if ((uiLeft == uiRight) && (MemICmp(szLeft, szRight, uiLeft) == 0))
	{
		return memcmp(szLeft, szRight, uiLeft) != 0;
	}
	if ((uiLeft > uiRight + 1) || (uiRight > uiLeft + 1))
	{
		return false;
	}

	//The common start and end; what is left between them must be one letter's change.
	uiStart = 0;
	while ((uiStart < uiLeft) && (uiStart < uiRight) && (szLeft[uiStart] == szRight[uiStart]))
	{
		uiStart++;
	}
	uiLeftEnd = uiLeft;
	uiRightEnd = uiRight;
	while ((uiLeftEnd > uiStart) && (uiRightEnd > uiStart) && (szLeft[uiLeftEnd - 1] == szRight[uiRightEnd - 1]))
	{
		uiLeftEnd--;
		uiRightEnd--;
	}
	if ((uiLeftEnd - uiStart <= 1) && (uiRightEnd - uiStart <= 1))
	{
		return true;
	}
	return (uiLeft == uiRight) && (uiLeftEnd - uiStart == 2) && (szLeft[uiStart] == szRight[uiStart + 1]) && (szLeft[uiStart + 1] == szRight[uiStart]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CVirtualNearMiss::GetName(void)
{
	return "VirtualNearMiss";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CVirtualNearMiss::GetFinds(void)
{
	return "A member function that overrides nothing, a letter from a virtual of a base class with the same "
		"parameters (a letter added, dropped, changed or two swapped) or the same but for its letters' case, "
		"where the class doesn't override that virtual.  Names of five letters or more.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CVirtualNearMiss::GetDo(void)
{
	return "Rename it to the virtual's name if it was meant to override it (add `override`), else further from it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CVirtualNearMiss::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every member function of a class with bases against its bases'
// virtuals.
//
//////////////////////////////////////////////////////////////////////////
void CVirtualNearMiss::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcClass;
	size				i;
	int32				j;
	int32				iFirst;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	GroupMembers();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		iFirst = maiClassFirst.GetValue(i);
		if (iFirst < 0)
		{
			continue;
		}
		pcClass = mpcIndex->GetSymbol(i);
		if (pcClass->maiBases.NumElements() == 0)
		{
			continue;
		}
		for (j = 0; j < maiClassCount.GetValue(i); j++)
		{
			InspectMember((int32)i, maiMembers.GetValue((size)(iFirst + j)));
		}
	}
	maiClassCount.Kill();
	maiClassFirst.Kill();
	maiMembers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each class's member functions, one after another in maiMembers.
//
//////////////////////////////////////////////////////////////////////////
void CVirtualNearMiss::GroupMembers(void)
{
	CArrayInt	aiClassOf;
	CArrayInt	aiNext;
	size		i;
	int32		iClass;

	aiClassOf.Init();
	aiClassOf.GrowToAtLeastNumElements(mpcIndex->NumSymbols(), true, -1);
	maiClassFirst.Init();
	maiClassFirst.GrowToAtLeastNumElements(mpcIndex->NumSymbols(), true, -1);
	maiClassCount.Init();
	maiClassCount.GrowToAtLeastNumElements(mpcIndex->NumSymbols(), true, 0);
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (IsCPPFunctionKind(mpcIndex->GetSymbol(i)->meKind))
		{
			iClass = FindClass(mpcIndex->GetSymbol(i));
			aiClassOf.SetValue(i, iClass);
			if (iClass >= 0)
			{
				maiClassCount.SetValue((size)iClass, maiClassCount.GetValue((size)iClass) + 1);
			}
		}
	}

	maiMembers.Init();
	aiNext.Init();
	aiNext.GrowToAtLeastNumElements(mpcIndex->NumSymbols(), true, 0);
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (maiClassCount.GetValue(i) > 0)
		{
			maiClassFirst.SetValue(i, (int32)maiMembers.NumElements());
			aiNext.SetValue(i, (int32)maiMembers.NumElements());
			maiMembers.AddNum((size)maiClassCount.GetValue(i));
		}
	}
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		iClass = aiClassOf.GetValue(i);
		if (iClass >= 0)
		{
			maiMembers.SetValue((size)aiNext.GetValue((size)iClass), (int32)i);
			aiNext.SetValue((size)iClass, aiNext.GetValue((size)iClass) + 1);
		}
	}
	aiNext.Kill();
	aiClassOf.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The class symbol a member function's key names before its name, -1 for
// none.
//
//////////////////////////////////////////////////////////////////////////
int32 CVirtualNearMiss::FindClass(CCPPIndexSymbol* pcFunction)
{
	size	uiName;
	size	uiOpen;

	uiName = CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
	if (pcFunction->mszKey.Text()[uiOpen] != '(')
	{
		return -1;
	}
	return FindScopeClass(mpcIndex, pcFunction->mszKey.Text(), uiName);
}


//////////////////////////////////////////////////////////////////////////
//
// A member that overrides nothing against every virtual of the class's
// bases with its parameters: one near its name the class doesn't
// override is reported, at the member's declaration.
//
//////////////////////////////////////////////////////////////////////////
void CVirtualNearMiss::InspectMember(int32 iClass, int32 iFunction)
{
	CCPPIndexSymbol*	pcFunction;
	CCPPIndexSymbol*	pcClass;
	CCPPIndexSymbol*	pcBase;
	CCPPIndexSymbol*	pcVirtual;
	SCPPIndexLocation*	psPlace;
	SCPPIndexLocation*	psVirtualPlace;
	CArrayInt			aiOverrides;
	CArrayInt			aiBases;
	CChars				szMessage;
	const char*			szKey;
	const char*			szVirtualKey;
	size				uiName;
	size				uiOpen;
	size				uiVirtualName;
	size				uiVirtualOpen;
	size				i;
	size				j;
	int32				iBase;
	int32				iFirst;
	bool				bOverrides;

	pcFunction = mpcIndex->GetSymbol((size)iFunction);
	szKey = pcFunction->mszKey.Text();
	if (CAnalysis::IsSpecialMember(szKey))
	{
		return;
	}
	psPlace = mpcAnalysis->GetAnalysedDeclaredPlace(pcFunction);
	if (psPlace == NULL)
	{
		return;
	}
	aiOverrides.Init();
	bOverrides = mpcIndex->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	if (bOverrides)
	{
		return;
	}
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);

	//The class's bases, all the way up.
	pcClass = mpcIndex->GetSymbol((size)iClass);
	aiBases.Init();
	for (i = 0; i < pcClass->maiBases.NumElements(); i++)
	{
		aiBases.Add(pcClass->maiBases.GetValue(i));
	}
	for (i = 0; i < aiBases.NumElements(); i++)
	{
		iBase = aiBases.GetValue(i);
		pcBase = mpcIndex->GetSymbol((size)iBase);
		for (j = 0; j < pcBase->maiBases.NumElements(); j++)
		{
			if ((aiBases.Find(pcBase->maiBases.GetValue(j)) == ARRAY_ELEMENT_NOT_FOUND) && (pcBase->maiBases.GetValue(j) != iClass))
			{
				aiBases.Add(pcBase->maiBases.GetValue(j));
			}
		}
	}

	for (i = 0; i < aiBases.NumElements(); i++)
	{
		iBase = aiBases.GetValue(i);
		iFirst = maiClassFirst.GetValue((size)iBase);
		if (iFirst < 0)
		{
			continue;
		}
		for (j = 0; j < (size)maiClassCount.GetValue((size)iBase); j++)
		{
			pcVirtual = mpcIndex->GetSymbol((size)maiMembers.GetValue((size)iFirst + j));
			if (!pcVirtual->mbVirtual)
			{
				continue;
			}
			szVirtualKey = pcVirtual->mszKey.Text();
			uiVirtualName = CAnalysis::FindFunctionName(szVirtualKey, &uiVirtualOpen);
			if ((StringCompare(&szKey[uiOpen], &szVirtualKey[uiVirtualOpen]) != 0) || !AreVirtualNamesNear(&szKey[uiName], uiOpen - uiName, &szVirtualKey[uiVirtualName], uiVirtualOpen - uiVirtualName))
			{
				continue;
			}
			if (HasMember(pcClass, &szVirtualKey[uiVirtualName]))
			{
				continue;
			}

			szMessage.Init(szKey);
			szMessage.Append(" is a letter from ");
			psVirtualPlace = pcVirtual->GetDeclaration();
			if (psVirtualPlace)
			{
				CAnalysis::AppendPlace(szVirtualKey, mpcIndex->GetFileName(psVirtualPlace->uiFile), psVirtualPlace->iLine, &szMessage);
			}
			else
			{
				szMessage.Append(szVirtualKey);
			}
			szMessage.Append(", a virtual it doesn't override: a misspelt override?  Rename it to the virtual's name, or further from it if it is another function.");
			mpcAnalysis->AddPlaceFinding(this, psPlace, szMessage.Text());
			szMessage.Kill();
			aiBases.Kill();
			return;
		}
	}
	aiBases.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class has a member of that name and those parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CVirtualNearMiss::HasMember(CCPPIndexSymbol* pcClass, const char* szNameAndParameters)
{
	return CAnalysis::FindScopedSymbolIndex(mpcIndex, pcClass->mszKey.Text(), pcClass->mszKey.Length(), szNameAndParameters) >= 0;
}
