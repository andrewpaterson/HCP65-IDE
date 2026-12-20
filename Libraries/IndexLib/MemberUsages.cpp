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
	CArrayInt			aiOverrides;
	const char*			szKey;
	const char*			szBracket;
	int					iSymbol;
	size				uiPrefix;
	size				i;
	size				j;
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

	aiOverrides.Init();
	for (i = 0; i < uiNamed; i++)
	{
		paiDest->AddIfUnique(aiNamed.GetValue(i));
		pcSymbol = pcIndex->GetSymbol((size)aiNamed.GetValue(i));
		aiOverrides.ReInit();
		if ((pcSymbol->meKind == CPPSK_Function) && pcIndex->FindOverrides(pcSymbol, &aiOverrides))
		{
			for (j = 0; j < aiOverrides.NumElements(); j++)
			{
				paiDest->AddIfUnique(aiOverrides.GetValue(j));
			}
		}
	}
	aiOverrides.Kill();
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
//
//////////////////////////////////////////////////////////////////////////
void KillMemberUsages(CArrayMemberUsages* pasUsages)
{
	size	i;

	for (i = 0; i < pasUsages->NumElements(); i++)
	{
		pasUsages->Get(i)->Kill();
	}
	pasUsages->Kill();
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
// szNames split at its commas, but not those inside a name's parameters:
// "CShape::Init(int,int),CShape::miSides" is two names.  White space
// around each is left out, and empty ones aren't added.
//
//////////////////////////////////////////////////////////////////////////
void SplitMemberNames(const char* szNames, CArrayChars* paszDest)
{
	const char*	szStart;
	const char*	szEnd;
	const char*	sz;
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
			szEnd = sz;
			while ((szStart < szEnd) && ((*szStart == ' ') || (*szStart == '\t')))
			{
				szStart++;
			}
			while ((szEnd > szStart) && ((szEnd[-1] == ' ') || (szEnd[-1] == '\t')))
			{
				szEnd--;
			}
			if (szEnd > szStart)
			{
				paszDest->Add(szStart, 0, (size)(szEnd - szStart));
			}
			if (*sz == '\0')
			{
				break;
			}
			szStart = sz + 1;
		}
	}
}

