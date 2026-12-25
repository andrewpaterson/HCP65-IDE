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
#include "ReferenceResolver.h"
#include "MemberUsages.h"


//How each ECPPUsageType is printed.
static const char*	gaszMemberUsageNames[] =
{
	"use",					//CPPUT_Other
	"call",					//CPPUT_Call
	"read",					//CPPUT_Read
	"write",				//CPPUT_Write
	"type",					//CPPUT_TypeInExpression
	"template argument",	//CPPUT_TemplateArgument
	"base class",			//CPPUT_BaseClass
	"field type",			//CPPUT_Field
	"local type",			//CPPUT_Local
	"global type",			//CPPUT_Global
	"parameter type",		//CPPUT_Parameter
	"function type",		//CPPUT_Function
	"alias",				//CPPUT_Alias
	"documentation",		//CPPUT_Documentation
	"macro use",			//CPPUT_MacroUse
	"macro test",			//CPPUT_MacroTest
	"macro undef",			//CPPUT_MacroUndef
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMemberUsage::Init(void)
{
	szFile.Init();
	iLine = 0;
	iColumn = 0;
	uiUsage = CPPUT_Other;
	szContainer.Init();
	szSymbol.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMemberUsage::Kill(void)
{
	szSymbol.Kill();
	szContainer.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The uses in the order of their files' names, then their lines and
// columns.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a use's place ordered as CompareIDELocations orders the IDE's SIDELocation, which IndexLib can't reach; the fields are each struct's own.
static int CompareMemberUsages(const void* pv1, const void* pv2)
{
	SMemberUsage*	ps1;
	SMemberUsage*	ps2;
	int				iResult;

	ps1 = (SMemberUsage*)pv1;
	ps2 = (SMemberUsage*)pv2;
	iResult = StringCompare(ps1->szFile.Text(), ps2->szFile.Text());
	if (iResult != 0)
	{
		return iResult;
	}
	if (ps1->iLine != ps2->iLine)
	{
		return (ps1->iLine < ps2->iLine) ? -1 : 1;
	}
	if (ps1->iColumn != ps2->iColumn)
	{
		return (ps1->iColumn < ps2->iColumn) ? -1 : 1;
	}
	return StringCompare(ps1->szSymbol.Text(), ps2->szSymbol.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The functions that override those paiSymbols has, and that they override,
// added to it, each once: a call through one of them may be a call of any.
//
//////////////////////////////////////////////////////////////////////////
void AddMemberOverrides(CCPPIndex* pcIndex, CArrayInt* paiSymbols)
{
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt			aiOverrides;
	size				uiNamed;
	size				i;
	size				j;

	uiNamed = paiSymbols->NumElements();
	aiOverrides.Init();
	for (i = 0; i < uiNamed; i++)
	{
		//noinspection RepeatedExpression: a symbol by its index in an array of them, as CCPPIndex hands symbols out (FindOverrides' indices).
		pcSymbol = pcIndex->GetSymbol((size)paiSymbols->GetValue(i));
		aiOverrides.ReInit();
		if ((pcSymbol->meKind == CPPSK_Function) && pcIndex->FindOverrides(pcSymbol, &aiOverrides))
		{
			for (j = 0; j < aiOverrides.NumElements(); j++)
			{
				paiSymbols->AddIfUnique(aiOverrides.GetValue(j));
			}
		}
	}
	aiOverrides.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols szName names, as a page's reference names them, added to
// paiDest by their indices in the index: a function named without its
// parameters is every overload of it in the class that declares the one
// the reference resolves to.  A function's overrides, and the functions
// it overrides, are added too.  How many symbols szName itself names
// (its overloads), 0 if it names nothing.
//
//////////////////////////////////////////////////////////////////////////
size FindMemberSymbols(CCPPIndex* pcIndex, CReferenceResolver* pcResolver, const char* szName, CArrayInt* paiDest)
{
	SSymbolTableEntry*	psEntry;
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt			aiNamed;
	const char*			szKey;
	const char*			szBracket;
	int					iSymbol;
	size				uiPrefix;
	size				i;
	size				uiNamed;

	psEntry = pcResolver->ResolveSymbol(szName);
	if (psEntry == NULL)
	{
		return 0;
	}
	iSymbol = pcIndex->FindSymbolIndex(psEntry->szKey.Text());
	if (iSymbol < 0)
	{
		return 0;
	}

	//A function named without its parameters is each function whose key is its key up to the parameters.
	aiNamed.Init();
	szKey = psEntry->szKey.Text();
	szBracket = strchr(szKey, '(');
	if ((psEntry->eKind == CPPSK_Function) && (strchr(szName, '(') == NULL) && (szBracket != NULL))
	{
		uiPrefix = (size)(szBracket - szKey) + 1;
		for (i = 0; i < pcIndex->NumSymbols(); i++)
		{
			pcSymbol = pcIndex->GetSymbol(i);
			if ((pcSymbol->meKind == CPPSK_Function) && (pcSymbol->mszKey.Length() > uiPrefix) && (memcmp(pcSymbol->mszKey.Text(), szKey, uiPrefix) == 0))
			{
				aiNamed.Add((int)i);
			}
		}
	}
	else
	{
		aiNamed.Add(iSymbol);
	}
	uiNamed = aiNamed.NumElements();

	for (i = 0; i < uiNamed; i++)
	{
		paiDest->AddIfUnique(aiNamed.GetValue(i));
	}
	AddMemberOverrides(pcIndex, paiDest);
	aiNamed.Kill();
	return uiNamed;
}


//////////////////////////////////////////////////////////////////////////
//
// The uses of the symbols paiSymbols has (indices in the index), added
// to pasDest in the order of their files, lines and columns: the places
// that name them but don't declare or define them.
//
//////////////////////////////////////////////////////////////////////////
void FindMemberUsages(CCPPIndex* pcIndex, CArrayInt* paiSymbols, CArrayMemberUsages* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SMemberUsage*		psUsage;
	size				i;
	size				j;

	for (i = 0; i < paiSymbols->NumElements(); i++)
	{
		pcSymbol = pcIndex->GetSymbol((size)paiSymbols->GetValue(i));
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if (psLocation->uiRole != CPPIR_Reference)
			{
				continue;
			}
			psUsage = pasDest->Add();
			psUsage->Init();
			psUsage->szFile.Append(pcIndex->GetFileName(psLocation->uiFile));
			psUsage->iLine = psLocation->iLine;
			psUsage->iColumn = psLocation->iColumn;
			psUsage->uiUsage = psLocation->uiUsage;
			psUsage->szSymbol.Append(pcSymbol->mszKey);
			if ((psLocation->iContainer >= 0) && ((size)psLocation->iContainer < pcIndex->NumSymbols()))
			{
				psUsage->szContainer.Append(pcIndex->GetSymbol((size)psLocation->iContainer)->mszKey);
			}
		}
	}
	pasDest->QuickSort(&CompareMemberUsages);
}


//////////////////////////////////////////////////////////////////////////
//
// How a use is printed: "call", "read", "write", "use" for one nothing
// more is known of.
//
//////////////////////////////////////////////////////////////////////////
const char* GetMemberUsageName(uint8 uiUsage)
{
	if (uiUsage < sizeof(gaszMemberUsageNames) / sizeof(gaszMemberUsageNames[0]))
	{
		return gaszMemberUsageNames[uiUsage];
	}
	return "use";
}


//////////////////////////////////////////////////////////////////////////
//
// The ECPPUsageType GetMemberUsageName calls szName.  False if it calls none
// that.
//
//////////////////////////////////////////////////////////////////////////
bool FindMemberUsageName(const char* szName, uint8* puiUsage)
{
	size	i;

	i = FindStringInList(szName, gaszMemberUsageNames, sizeof(gaszMemberUsageNames) / sizeof(gaszMemberUsageNames[0]));
	if (i == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	*puiUsage = (uint8)i;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szNames split at its commas, but not those inside a name's parameters:
// "CShape::Init(int,int),CShape::miSides" is two names.  White space
// around each is left out, and empty ones aren't added.
//
//////////////////////////////////////////////////////////////////////////
void SplitMemberNames(const char* szNames, CArrayChars* paszDest)
{
	const char*	szStart;
	const char*	sz;
	CChars		szName;
	int			iDepth;

	szStart = szNames;
	iDepth = 0;
	for (sz = szNames;; sz++)
	{
		if ((*sz == '(') || (*sz == '<'))
		{
			iDepth++;
		}
		else if (((*sz == ')') || (*sz == '>')) && (iDepth > 0))
		{
			iDepth--;
		}
		else if (((*sz == ',') && (iDepth == 0)) || (*sz == '\0'))
		{
			szName.Init();
			szName.AppendSubString(szStart, sz);
			szName.StripWhitespace();
			if (!szName.Empty())
			{
				paszDest->Add(szName.Text());
			}
			szName.Kill();
			if (*sz == '\0')
			{
				break;
			}
			szStart = sz + 1;
		}
	}
}

