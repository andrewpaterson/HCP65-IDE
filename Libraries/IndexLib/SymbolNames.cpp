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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "ReferenceResolver.h"
#include "SymbolNames.h"


//Deep enough for any real hierarchy, and stops bases that go round.
#define SYMBOL_NAMES_DEPTH	32


//////////////////////////////////////////////////////////////////////////
//
// The index is only read, and must stay as it is while a name is looked for.
//
//////////////////////////////////////////////////////////////////////////
void CSymbolNames::Init(CCPPIndex* pcIndex)
{
	mpcIndex = pcIndex;
	maiCalled.Init();
	maszScoped.Init();
	maszRests.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSymbolNames::Kill(void)
{
	maszRests.Kill();
	maszScoped.Kill();
	maiCalled.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What szName names, by their indices in the index, added to paiDest: for
// one thing its symbols, for several the first symbol of each.
//
//////////////////////////////////////////////////////////////////////////
ESymbolNameFound CSymbolNames::Find(const char* szName, CArrayInt* paiDest)
{
	CChars				szWanted;
	CChars				szRest;
	CChars				szClass;
	CChars				szMember;
	CArrayInt			aiFound;
	CCPPIndexSymbol*	pcClass;
	ESymbolNameFound	eFound;

	if ((szName[0] == ':') && (szName[1] == ':'))
	{
		szName += 2;
	}
	szWanted.Init();
	szRest.Init();
	CReferenceResolver::SplitName((szName[0] == '#') ? &szName[1] : szName, &szWanted, &szRest);
	if (szWanted.Empty())
	{
		szRest.Kill();
		szWanted.Kill();
		return SNF_None;
	}

	szClass.Init();
	szMember.Init();
	if (!CReferenceResolver::SplitMember(szWanted.Text(), &szClass, &szMember))
	{
		szClass.Clear();
		szMember.Set(szWanted);
	}
	Gather(szMember.Text());
	aiFound.Init();
	Select(szWanted.Text(), szRest.Text(), false, &aiFound);
	if ((aiFound.NumElements() == 0) && !szClass.Empty())
	{
		pcClass = FindClass(szClass.Text());
		if (pcClass)
		{
			SelectInherited(pcClass, szMember.Text(), szRest.Text(), 0, &aiFound);
		}
	}
	if (aiFound.NumElements() == 0)
	{
		Select(szWanted.Text(), szRest.Text(), true, &aiFound);
	}
	eFound = Choose(&aiFound, paiDest);
	aiFound.Kill();
	szMember.Kill();
	szClass.Kill();
	szRest.Kill();
	szWanted.Kill();
	return eFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols whose own name, without its scopes, is szOwnName: not a
// function's locals, which are keyed by where they are written (a local
// class's members have a name as any class's).
//
//////////////////////////////////////////////////////////////////////////
void CSymbolNames::Gather(const char* szOwnName)
{
	CCPPIndexSymbol*	pcSymbol;
	CChars				szName;
	CChars				szRest;
	CChars				szClass;
	CChars				szMember;
	const char*			szKey;
	const char*			szScoped;
	size				i;

	maiCalled.ReInit();
	maszScoped.ReInit();
	maszRests.ReInit();
	szName.Init();
	szRest.Init();
	szClass.Init();
	szMember.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		//noinspection RepeatedExpression: a symbol and its key, as each walk over the index starts.
		pcSymbol = mpcIndex->GetSymbol(i);
		szKey = pcSymbol->mszKey.Text();
		if ((strstr(szKey, szOwnName) == NULL) || (szKey[0] == '@') || !IsNamed(pcSymbol->meKind) || (pcSymbol->NumLocations() == 0))
		{
			continue;
		}
		CReferenceResolver::SplitName(szKey, &szName, &szRest);
		if (szRest.Contains(")::"))
		{
			continue;
		}
		szScoped = (szName.GetChar(0) == '#') ? szName.Text(1) : szName.Text();
		if (StringCompare(CReferenceResolver::SplitMember(szScoped, &szClass, &szMember) ? szMember.Text() : szScoped, szOwnName) == 0)
		{
			maiCalled.Add((int)i);
			maszScoped.Add(szScoped);
			maszRests.Add(szRest.Text());
		}
	}
	szMember.Kill();
	szClass.Kill();
	szRest.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those gathered that are called szWanted (with bEnd, whose names end with
// it) and have the parameters szRest, if it has any.
//
//////////////////////////////////////////////////////////////////////////
void CSymbolNames::Select(const char* szWanted, const char* szRest, bool bEnd, CArrayInt* paiFound)
{
	size	i;

	for (i = 0; i < maiCalled.NumElements(); i++)
	{
		if (IsCalled(i, szWanted, bEnd) && HasParameters(i, szRest))
		{
			paiFound->Add((int)i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that are the member szMember of the nearest base of pcClass to have
// one: each base in the order they are written, depth first.  A base that
// is a template's instance has its template's members.
//
//////////////////////////////////////////////////////////////////////////
void CSymbolNames::SelectInherited(CCPPIndexSymbol* pcClass, const char* szMember, const char* szRest, int iDepth, CArrayInt* paiFound)
{
	CCPPIndexSymbol*	pcBase;
	CCPPIndexSymbol*	pcTemplate;
	CChars				szBase;
	CChars				szWanted;
	size				uiAngle;
	size				i;

	for (i = 0; (i < pcClass->maiBases.NumElements()) && (paiFound->NumElements() == 0) && (iDepth < SYMBOL_NAMES_DEPTH); i++)
	{
		pcBase = mpcIndex->GetSymbol((size)pcClass->maiBases.GetValue(i));
		szBase.Init(pcBase->mszKey);
		uiAngle = szBase.Find('<');
		if (uiAngle != ARRAY_ELEMENT_NOT_FOUND)
		{
			szBase.SetLength(uiAngle);
			pcTemplate = mpcIndex->FindSymbol(szBase.Text());
			pcBase = pcTemplate ? pcTemplate : pcBase;
		}
		szWanted.Init(szBase);
		szWanted.Append("::")->Append(szMember);
		Select(szWanted.Text(), szRest, false, paiFound);
		if (paiFound->NumElements() == 0)
		{
			SelectInherited(pcBase, szMember, szRest, iDepth + 1, paiFound);
		}
		szWanted.Kill();
		szBase.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class szClass names, by its whole name or the end of it.  NULL if it
// names none, or more than one.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CSymbolNames::FindClass(const char* szClass)
{
	CSymbolNames		cNames;
	CCPPIndexSymbol*	pcClass;
	CArrayInt			aiFound;

	pcClass = mpcIndex->FindSymbol(szClass);
	if (pcClass == NULL)
	{
		aiFound.Init();
		cNames.Init(mpcIndex);
		if (cNames.Find(szClass, &aiFound) == SNF_One)
		{
			pcClass = mpcIndex->GetSymbol((size)aiFound.GetValue(0));
		}
		cNames.Kill();
		aiFound.Kill();
	}
	return (pcClass && IsCPPClassKind(pcClass->meKind)) ? pcClass : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of those gathered has the whole name szWanted, or with bEnd a
// name that ends with it.  An enumerator's name is also its name without
// its enum, as code that uses it is written.
//
//////////////////////////////////////////////////////////////////////////
bool CSymbolNames::IsCalled(size uiCalled, const char* szWanted, bool bEnd)
{
	CChars*	pszScoped;
	CChars	szEnd;
	CChars	szEnum;
	CChars	szName;
	size	uiScope;
	bool	bCalled;

	pszScoped = maszScoped.Get(uiCalled);
	if (pszScoped->Equals(szWanted))
	{
		return true;
	}

	if (bEnd)
	{
		szEnd.Init("::");
		szEnd.Append(szWanted);
		bCalled = pszScoped->EndsWith(szEnd.Text());
		szEnd.Kill();
		return bCalled;
	}

	bCalled = false;
	if (mpcIndex->GetSymbol((size)maiCalled.GetValue(uiCalled))->meKind == CPPSK_Enumerator)
	{
		szEnum.Init();
		szName.Init();
		if (CReferenceResolver::SplitMember(pszScoped->Text(), &szEnum, &szName))
		{
			uiScope = szEnum.FindFromEnd("::");
			szEnum.SetLength((uiScope == ARRAY_ELEMENT_NOT_FOUND) ? 0 : uiScope + 2);
			szEnum.Append(szName);
			bCalled = szEnum.Equals(szWanted);
		}
		szName.Kill();
		szEnum.Kill();
	}
	return bCalled;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of those gathered has the parameters szRest is written with:
// the same types, however they are spaced and wherever const is.  True if
// szRest has none written.
//
//////////////////////////////////////////////////////////////////////////
bool CSymbolNames::HasParameters(size uiCalled, const char* szRest)
{
	CArrayChars	aszWanted;
	CArrayChars	aszHas;
	CChars		szWantedAfter;
	CChars		szHasAfter;
	size		i;
	bool		bSame;

	if (szRest[0] == '\0')
	{
		return true;
	}
	aszWanted.Init();
	aszHas.Init();
	szWantedAfter.Init();
	szHasAfter.Init();
	bSame = CReferenceResolver::SplitParameters(szRest, &aszWanted, &szWantedAfter) &&
			CReferenceResolver::SplitParameters(maszRests.GetText(uiCalled), &aszHas, &szHasAfter) &&
			(aszWanted.NumElements() == aszHas.NumElements()) &&
			(szWantedAfter.Empty() || szWantedAfter.Equals(szHasAfter.Text()));
	for (i = 0; bSame && (i < aszWanted.NumElements()); i++)
	{
		bSame = aszWanted.Get(i)->Equals(aszHas.GetText(i));
	}
	szHasAfter.Kill();
	szWantedAfter.Kill();
	aszHas.Kill();
	aszWanted.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols found, given as Find gives them.  Functions of one whole name
// are one thing; any other symbol is a thing of its own.
//
//////////////////////////////////////////////////////////////////////////
ESymbolNameFound CSymbolNames::Choose(CArrayInt* paiFound, CArrayInt* paiDest)
{
	CArrayInt			aiThings;
	CArrayInt*			paiGiven;
	ESymbolNameFound	eFound;
	size				uiFound;
	size				uiThing;
	size				i;
	size				j;
	bool				bNew;

	if (paiFound->NumElements() == 0)
	{
		return SNF_None;
	}
	aiThings.Init();
	for (i = 0; i < paiFound->NumElements(); i++)
	{
		uiFound = (size)paiFound->GetValue(i);
		bNew = true;
		for (j = 0; bNew && (j < aiThings.NumElements()); j++)
		{
			uiThing = (size)aiThings.GetValue(j);
			bNew = !IsCPPFunctionKind(mpcIndex->GetSymbol((size)maiCalled.GetValue(uiFound))->meKind) ||
				   !IsCPPFunctionKind(mpcIndex->GetSymbol((size)maiCalled.GetValue(uiThing))->meKind) ||
				   !maszScoped.Get(uiFound)->Equals(maszScoped.GetText(uiThing));
		}
		if (bNew)
		{
			aiThings.Add((int)uiFound);
		}
	}

	eFound = (aiThings.NumElements() > 1) ? SNF_Several : SNF_One;
	paiGiven = (eFound == SNF_Several) ? &aiThings : paiFound;
	for (i = 0; i < paiGiven->NumElements(); i++)
	{
		paiDest->Add(maiCalled.GetValue((size)paiGiven->GetValue(i)));
	}
	aiThings.Kill();
	return eFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a symbol of the kind is asked for by its name: not a parameter, a
// label, a template's parameter or one of the compiler's own types.
//
//////////////////////////////////////////////////////////////////////////
bool CSymbolNames::IsNamed(ECPPSymbolKind eKind)
{
	switch (eKind)
	{
	case CPPSK_TypeParameter:
	case CPPSK_Parameter:
	case CPPSK_ValueParameter:
	case CPPSK_Label:
	case CPPSK_BuiltinType:
	case CPPSK_TemplateTemplateParameter:
		return false;
	default:
		return true;
	}
}

