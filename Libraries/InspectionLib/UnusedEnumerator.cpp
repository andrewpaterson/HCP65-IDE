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
#include "UnusedEnumerator.h"


//The words that start a bound's name, after its prefix: CPPUT_NumUsageTypes, EM_Max.
static const char*	gaszBoundNames[] = { "Num", "Max", "Count", "First", "Last", "End", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedEnumerator::GetName(void)
{
	return "UnusedEnumerator";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedEnumerator::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each enumerator nothing names, at its declaration.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedEnumerator::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcEnumerator;
	SCPPIndexLocation*	psDeclaration;
	size				i;
	CMapStringInt		cUnparsedNames;
	CChars				szEnum;
	SUnusedEnum*		psEnum;
	int32				iEnum;
	int32				iFirst;

	mpcIndex = pcAnalysis->GetIndex();
	FindFirsts();
	cUnparsedNames.Init();
	pcAnalysis->FindUnparsedNames(&cUnparsedNames);
	masEnums.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcEnumerator = mpcIndex->GetSymbol(i);
		if ((pcEnumerator->meKind != CPPSK_Enumerator) || IsUsed(pcEnumerator) || IsBound(CAnalysis::GetLocalName(pcEnumerator)) || (cUnparsedNames.Get(CAnalysis::GetLocalName(pcEnumerator), 0) == 1))
		{
			continue;
		}
		psDeclaration = pcEnumerator->GetDeclaration();
		if (psDeclaration == NULL)
		{
			psDeclaration = pcEnumerator->GetDefinition();
		}
		iEnum = FindEnumSymbol(pcEnumerator);
		if ((psDeclaration == NULL) || (psDeclaration->uiFlags & CPPIF_MACRO) || IsCastTo(iEnum))
		{
			continue;
		}
		szEnum.Init();
		GetEnumKey(iEnum, &szEnum);
		iFirst = mcFirsts.Get(szEnum.Text(), -1);
		szEnum.Kill();
		if ((iEnum >= 0) && (iFirst == (int32)i))
		{
			continue;
		}
		psEnum = FindEnum(iEnum);
		psEnum->aiUnused.Add((int32)i);
	}
	for (i = 0; i < masEnums.NumElements(); i++)
	{
		Report(pcAnalysis, masEnums.Get(i));
		masEnums.Get(i)->aiUnused.Kill();
	}
	masEnums.Kill();
	cUnparsedNames.Kill();
	mcFirsts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The unused enumerators of the enum iEnum (FindEnumSymbol): an
// enumerator whose enum isn't known (-1) is one of its own.
//
//////////////////////////////////////////////////////////////////////////
SUnusedEnum* CUnusedEnumerator::FindEnum(int32 iEnum)
{
	size			i;
	SUnusedEnum*	psEnum;

	for (i = 0; (iEnum >= 0) && (i < masEnums.NumElements()); i++)
	{
		psEnum = masEnums.Get(i);
		if (psEnum->iEnum == iEnum)
		{
			return psEnum;
		}
	}
	psEnum = masEnums.Add();
	psEnum->iEnum = iEnum;
	psEnum->aiUnused.Init();
	return psEnum;
}


//////////////////////////////////////////////////////////////////////////
//
// One enum's unused enumerators, at the first's declaration: each named,
// with how many the enum has.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedEnumerator::Report(CAnalysis* pcAnalysis, SUnusedEnum* psEnum)
{
	CCPPIndexSymbol*	pcFirst;
	SCPPIndexLocation*	psDeclaration;
	const char*			szFileName;
	size				i;
	size				uiUnused;
	CChars				szMessage;

	pcFirst = mpcIndex->GetSymbol((size)psEnum->aiUnused.GetValue(0));
	psDeclaration = pcFirst->GetDeclaration() ? pcFirst->GetDeclaration() : pcFirst->GetDefinition();
	szFileName = mpcIndex->GetFileName(psDeclaration->uiFile);
	if (!pcAnalysis->IsAnalysed(szFileName) || CAnalysis::IsTestFile(szFileName))
	{
		return;
	}
	uiUnused = psEnum->aiUnused.NumElements();
	szMessage.Init();
	if (uiUnused == 1)
	{
		szMessage.Append(pcFirst->mszKey);
		szMessage.Append(" is never used");
	}
	else
	{
		szMessage.Append(uiUnused);
		szMessage.Append(" of ");
		szMessage.Append(mpcIndex->GetSymbol((size)psEnum->iEnum)->mszKey);
		szMessage.Append("'s ");
		szMessage.Append(CountEnumerators(psEnum->iEnum));
		szMessage.Append(" enumerators are never used");
	}
	if (!pcAnalysis->IsProgramFile(szFileName))
	{
		szMessage.Append(" in this solution");
	}
	if (uiUnused > 1)
	{
		szMessage.Append(": ");
		for (i = 0; i < uiUnused; i++)
		{
			if (i > 0)
			{
				szMessage.Append(", ");
			}
			szMessage.Append(CAnalysis::GetLocalName(mpcIndex->GetSymbol((size)psEnum->aiUnused.GetValue(i))));
		}
	}
	szMessage.Append(".  Delete what isn't wanted (Safe Delete).");
	pcAnalysis->AddFinding(this, szFileName, psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many enumerators the enum iEnum has.
//
//////////////////////////////////////////////////////////////////////////
size CUnusedEnumerator::CountEnumerators(int32 iEnum)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;
	size				i;
	size				uiCount;

	uiCount = 0;
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		psDeclaration = (pcSymbol->meKind == CPPSK_Enumerator) ? pcSymbol->GetDeclaration() : NULL;
		if ((psDeclaration != NULL) && (FindEnumSymbol(pcSymbol) == iEnum))
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something names pcEnumerator (not a documentation page).
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedEnumerator::IsUsed(CCPPIndexSymbol* pcEnumerator)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	for (i = 0; i < pcEnumerator->NumLocations(); i++)
	{
		psLocation = pcEnumerator->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage != CPPUT_Documentation))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each enum's first enumerator, the one declared first, in mcFirsts.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedEnumerator::FindFirsts(void)
{
	CCPPIndexSymbol*	pcEnumerator;
	CCPPIndexSymbol*	pcFirst;
	SCPPIndexLocation*	psDeclaration;
	SCPPIndexLocation*	psFirst;
	size				i;
	int32				iFirst;
	CChars				szEnum;

	mcFirsts.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcEnumerator = mpcIndex->GetSymbol(i);
		psDeclaration = (pcEnumerator->meKind == CPPSK_Enumerator) ? pcEnumerator->GetDeclaration() : NULL;
		if (psDeclaration == NULL)
		{
			continue;
		}
		szEnum.Init();
		GetEnumKey(FindEnumSymbol(pcEnumerator), &szEnum);
		iFirst = mcFirsts.Get(szEnum.Text(), -1);
		psFirst = NULL;
		if (iFirst >= 0)
		{
			pcFirst = mpcIndex->GetSymbol((size)iFirst);
			psFirst = pcFirst->GetDeclaration();
		}
		if ((psFirst == NULL) || (psDeclaration->uiFile != psFirst->uiFile) || (psDeclaration->iLine < psFirst->iLine) || ((psDeclaration->iLine == psFirst->iLine) && (psDeclaration->iColumn < psFirst->iColumn)))
		{
			mcFirsts.Put(szEnum.Text(), (int32)i);
		}
		szEnum.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iEnum (FindEnumSymbol) is an enum something casts a value to.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedEnumerator::IsCastTo(int32 iEnum)
{
	CCPPIndexSymbol*	pcEnum;
	size				i;

	if (iEnum < 0)
	{
		return false;
	}
	pcEnum = mpcIndex->GetSymbol((size)iEnum);
	if (pcEnum->meKind != CPPSK_Enum)
	{
		return false;
	}
	for (i = 0; i < pcEnum->NumLocations(); i++)
	{
		if ((pcEnum->GetLocation(i)->uiRole == CPPIR_Reference) && (pcEnum->GetLocation(i)->uiUsage == CPPUT_TypeInExpression))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szName is a bound's: after its prefix (to its last _), it
// starts Num, Max, Count, First, Last or End.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedEnumerator::IsBound(const char* szName)
{
	const char*	szPart;
	size		i;

	szPart = strrchr(szName, '_');
	szPart = szPart ? szPart + 1 : szName;
	for (i = 0; gaszBoundNames[i] != NULL; i++)
	{
		if (strncmp(szPart, gaszBoundNames[i], strlen(gaszBoundNames[i])) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The key mcFirsts has for the enum iEnum: its index as text.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedEnumerator::GetEnumKey(int32 iEnum, CChars* pszDest)
{
	pszDest->Append(iEnum);
}


//////////////////////////////////////////////////////////////////////////
//
// pcEnumerator's enum, by symbol index, from its key ("EMode::M_Fast"):
// -1 if the index has no enum of that name.
//
//////////////////////////////////////////////////////////////////////////
int32 CUnusedEnumerator::FindEnumSymbol(CCPPIndexSymbol* pcEnumerator)
{
	const char*	szKey;
	size		uiScope;
	CChars		szEnum;
	int			iEnum;

	szKey = pcEnumerator->mszKey.Text();
	uiScope = (size)(CAnalysis::GetLocalName(pcEnumerator) - szKey);
	if (uiScope < 2)
	{
		return -1;
	}
	szEnum.Init(szKey, 0, uiScope - 2);
	iEnum = mpcIndex->FindSymbolIndex(szEnum.Text());
	szEnum.Kill();
	if ((iEnum < 0) || (mpcIndex->GetSymbol((size)iEnum)->meKind != CPPSK_Enum))
	{
		return -1;
	}
	return (int32)iEnum;
}
