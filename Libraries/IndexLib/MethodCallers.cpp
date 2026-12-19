/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "ClassQuery.h"
#include "SourceText.h"
#include "MethodCallers.h"


//The access labels a member's is read from, by the order their words are tried in.
static const char* gaszMemberAccess[] = { "public", "protected", "private", NULL };


//The house's methods every class has, which callers say nothing of (IsHouseMethod).
static const char* gaszHouseMethods[] = { "Init", "Kill", "Free", "Class", "Save", "Load", NULL };


//////////////////////////////////////////////////////////////////////////
//
// The class a key names before the member name at uiName and its ::
// (CMap in CMap::Add(int), uiName 6), by its symbol's index; -1 if it
// names no class.
//
//////////////////////////////////////////////////////////////////////////
int32 FindScopeClass(CCPPIndex* pcIndex, const char* szKey, size uiName)
{
	CChars	szScope;
	int32	iScope;

	if (uiName < 2)
	{
		return -1;
	}
	szScope.Init();
	szScope.AppendSubString(szKey, 0, uiName - 2);
	iScope = (int32)pcIndex->FindSymbolIndex(szScope.Text());
	szScope.Kill();
	if ((iScope < 0) || !IsCPPClassKind(pcIndex->GetSymbol(iScope)->meKind))
	{
		return -1;
	}
	return iScope;
}


//////////////////////////////////////////////////////////////////////////
//
// A member function's class: its key's scope (CMap::Add(int) is CMap's),
// by its symbol's index, if that is a class; else -1 (and for -1).
//
//////////////////////////////////////////////////////////////////////////
int32 FindMethodClass(CCPPIndex* pcIndex, int32 iFunction)
{
	CCPPIndexSymbol*	pcSymbol;

	if (iFunction < 0)
	{
		return -1;
	}
	pcSymbol = pcIndex->GetSymbol(iFunction);
	if (!IsCPPFunctionKind(pcSymbol->meKind))
	{
		return -1;
	}
	return FindScopeClass(pcIndex, pcSymbol->mszKey.Text(), FindCPPMemberNameStart(pcSymbol->mszKey.Text()));
}


//////////////////////////////////////////////////////////////////////////
//
// The member function and every ancestor's function of its name and
// parameters it overrides, by their symbols' indices, added to paiDest,
// nearest first.  An ancestor's function is overridden if it is virtual,
// or if a class above it declares one of them virtual (so it is virtual
// without saying so, as a function overriding a virtual one is when a
// class below overrides it in turn).
//
//////////////////////////////////////////////////////////////////////////
void GatherOverridden(CCPPIndex* pcIndex, int32 iFunction, CArrayInt* paiDest)
{
	CArrayInt			aiAncestors;
	CArrayInt			aiFound;
	CArrayInt			aiFoundClasses;
	CCPPIndexSymbol*	pcMember;
	CCPPIndexSymbol*	pcClass;
	const char*			szKey;
	CChars				szMember;
	size				uiName;
	size				i;
	size				j;
	int32				iClass;
	bool				bOverridden;

	paiDest->Add(iFunction);
	iClass = FindMethodClass(pcIndex, iFunction);
	if (iClass < 0)
	{
		return;
	}
	szKey = pcIndex->GetSymbol(iFunction)->mszKey.Text();
	uiName = FindCPPMemberNameStart(szKey);
	aiAncestors.Init();
	aiFound.Init();
	aiFoundClasses.Init();
	aiAncestors.Add(iClass);
	for (i = 0; i < aiAncestors.NumElements(); i++)
	{
		pcClass = pcIndex->GetSymbol(aiAncestors.GetValue(i));
		for (j = 0; j < pcClass->maiBases.NumElements(); j++)
		{
			aiAncestors.AddIfUnique(pcClass->maiBases.GetValue(j));
		}
		if (i == 0)
		{
			continue;
		}
		szMember.Init(pcClass->mszKey);
		szMember.Append(&szKey[uiName - 2]);
		if (pcIndex->FindSymbol(szMember.Text()) != NULL)
		{
			aiFound.Add((int)pcIndex->FindSymbolIndex(szMember.Text()));
			aiFoundClasses.Add(aiAncestors.GetValue(i));
		}
		szMember.Kill();
	}
	for (i = 0; i < aiFound.NumElements(); i++)
	{
		pcMember = pcIndex->GetSymbol(aiFound.GetValue(i));
		bOverridden = pcMember->mbVirtual;
		for (j = 0; (j < aiFound.NumElements()) && !bOverridden; j++)
		{
			bOverridden = (j != i) && pcIndex->GetSymbol(aiFound.GetValue(j))->mbVirtual &&
						  pcIndex->IsDerivedFrom(pcIndex->GetSymbol(aiFoundClasses.GetValue(i)), pcIndex->GetSymbol(aiFoundClasses.GetValue(j)));
		}
		if (bOverridden)
		{
			paiDest->Add(aiFound.GetValue(i));
		}
	}
	aiFoundClasses.Kill();
	aiFound.Kill();
	aiAncestors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The class a call is from, by its symbol's index: the class whose member
// function's body it is in, or whose own body; -1 for a free function's.
//
//////////////////////////////////////////////////////////////////////////
int32 FindCallerClass(CCPPIndex* pcIndex, SCPPIndexLocation* psLocation)
{
	if (psLocation->iContainer < 0)
	{
		return -1;
	}
	if (IsCPPClassKind(pcIndex->GetSymbol(psLocation->iContainer)->meKind))
	{
		return psLocation->iContainer;
	}
	return FindMethodClass(pcIndex, psLocation->iContainer);
}


//////////////////////////////////////////////////////////////////////////
//
// How many classes other than its own call a member function, or what
// it overrides; 0 for -1.
//
//////////////////////////////////////////////////////////////////////////
size CountOtherCallerClasses(CCPPIndex* pcIndex, int32 iFunction)
{
	CArrayInt			aiFunctions;
	CArrayInt			aiCallers;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	size				j;
	int32				iClass;
	int32				iCaller;
	size				uiCount;

	if (iFunction < 0)
	{
		return 0;
	}
	iClass = FindMethodClass(pcIndex, iFunction);
	aiFunctions.Init();
	GatherOverridden(pcIndex, iFunction, &aiFunctions);
	aiCallers.Init();
	for (i = 0; i < aiFunctions.NumElements(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(aiFunctions.GetValue(i));
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if (psLocation->uiUsage != CPPUT_Call)
			{
				continue;
			}
			iCaller = FindCallerClass(pcIndex, psLocation);
			if ((iCaller >= 0) && (iCaller != iClass) && (aiCallers.Find(iCaller) == ARRAY_ELEMENT_NOT_FOUND))
			{
				aiCallers.Add(iCaller);
			}
		}
	}
	uiCount = aiCallers.NumElements();
	aiCallers.Kill();
	aiFunctions.Kill();
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the member function szKey names is one of the house's methods
// every class has: Init, Kill, Free, Class, Save, Load, a constructor or
// the destructor.
//
//////////////////////////////////////////////////////////////////////////
bool IsHouseMethod(const char* szKey)
{
	size		uiName;
	size		uiLength;
	size		uiScope;
	size		i;

	uiName = FindCPPMemberNameStart(szKey);
	if (uiName < 2)
	{
		return false;
	}
	if (szKey[uiName] == '~')
	{
		return true;
	}
	uiLength = FindCPPKeyNameEnd(szKey, uiName) - uiName;
	uiScope = uiName - 2;
	while ((uiScope > 0) && (szKey[uiScope - 1] != ':'))
	{
		uiScope--;
	}
	if ((uiName - 2 - uiScope == uiLength) && (strncmp(&szKey[uiScope], &szKey[uiName], uiLength) == 0))
	{
		return true;
	}
	for (i = 0; gaszHouseMethods[i] != NULL; i++)
	{
		if ((strlen(gaszHouseMethods[i]) == uiLength) && (strncmp(gaszHouseMethods[i], &szKey[uiName], uiLength) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where line iLine's text starts (from 0), its blanks skipped.
//
//////////////////////////////////////////////////////////////////////////
size FindMemberLineText(const char* szText, int32 iLine)
{
	return SkipSourceBlanks(szText, CClassQuery::FindLine(szText, iLine));
}


//////////////////////////////////////////////////////////////////////////
//
// The access of the member declared on line iLine of the class declared
// on iClassLine: the last label between them, else the class's default
// (a struct's members are public).
//
//////////////////////////////////////////////////////////////////////////
const char* FindMemberAccess(const char* szText, int32 iClassLine, int32 iLine)
{
	const char*	szAccess;
	size		uiAt;
	size		uiWord;
	int32		i;

	uiAt = FindMemberLineText(szText, iClassLine);
	szAccess = StringStartsWith(&szText[uiAt], "struct") ? gaszMemberAccess[0] : gaszMemberAccess[2];
	for (i = iClassLine + 1; i < iLine; i++)
	{
		uiAt = FindMemberLineText(szText, i);
		for (uiWord = 0; gaszMemberAccess[uiWord] != NULL; uiWord++)
		{
			if (StringStartsWith(&szText[uiAt], gaszMemberAccess[uiWord]) && (szText[SkipSourceBlanks(szText, uiAt + strlen(gaszMemberAccess[uiWord]))] == ':'))
			{
				szAccess = gaszMemberAccess[uiWord];
			}
		}
	}
	return szAccess;
}

