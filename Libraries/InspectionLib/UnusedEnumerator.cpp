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
#include "BaseLib/StringHelper.h"
#include "BaseLib/Chars.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "SourceLines.h"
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
const char* CUnusedEnumerator::GetFinds(void)
{
	return "The enumerators nothing names, an enum's in one finding that names them; a library's says \"in this "
		"solution\".  Not an enum's first, a bound (Num, Max, Count, First, Last, End), nor any of an enum "
		"something casts to.  It names the arrays the enum's count sizes.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedEnumerator::GetDo(void)
{
	return "Delete what isn't wanted: Safe Delete takes an enumerator's row out of those arrays too.";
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
	CChars				szEnum;
	SUnusedEnum*		psEnum;
	int32				iEnum;
	int32				iFirst;

	mpcIndex = pcAnalysis->GetIndex();
	FindFirsts();
	masEnums.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcEnumerator = mpcIndex->GetSymbol(i);
		if ((pcEnumerator->meKind != CPPSK_Enumerator) || IsUsed(pcEnumerator) || IsBound(CAnalysis::GetLocalName(pcEnumerator)))
		{
			continue;
		}
		psDeclaration = CAnalysis::GetFirstPlace(pcEnumerator);
		iEnum = FindEnumSymbol(pcEnumerator);
		if ((psDeclaration == NULL) || (psDeclaration->uiFlags & CPPIF_MACRO) || IsCastTo(iEnum))
		{
			continue;
		}
		szEnum.Init();
		GetEnumKey(iEnum, &szEnum);
		iFirst = mcFirsts.Get(szEnum.Text(), -1);
		szEnum.Kill();
		if (((iEnum >= 0) && (iFirst == (int32)i)) || pcAnalysis->IsNamedUnseen(pcEnumerator))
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
	CChars				szKeys;

	pcFirst = mpcIndex->GetSymbol((size)psEnum->aiUnused.GetValue(0));
	psDeclaration = pcFirst->GetDeclarationOrDefinition();
	szFileName = mpcIndex->GetFileName(psDeclaration->uiFile);
	if (!pcAnalysis->IsAnalysedCode(szFileName))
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
	for (i = 0; i < uiUnused; i++)
	{
		CAnalysis::AppendPages(mpcIndex, mpcIndex->GetSymbol((size)psEnum->aiUnused.GetValue(i)), (uiUnused == 1) ? "It" : CAnalysis::GetLocalName(mpcIndex->GetSymbol((size)psEnum->aiUnused.GetValue(i))), &szMessage);
	}
	AppendSizedArrays(psEnum->iEnum, &szMessage);
	szKeys.Init();
	for (i = 0; i < uiUnused; i++)
	{
		if (i > 0)
		{
			szKeys.Append('\n');
		}
		szKeys.Append(mpcIndex->GetSymbol((size)psEnum->aiUnused.GetValue(i))->mszKey);
	}
	pcAnalysis->AddFinding(this, szFileName, psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text(), IF_SafeDelete, szKeys.Text());
	szKeys.Kill();
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "  gaszNames is sized by C_NumColours: Safe Delete takes an
// enumerator's row out of it too.", for the arrays that have a bound of
// the enum iEnum (IsBound) as theirs and are given their values there:
// the bound's reference is written "Name[Bound]" with = or { after it.
// Read from the file's line, as the index doesn't keep what a reference
// is part of.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedEnumerator::AppendSizedArrays(int32 iEnum, CChars* pszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CArrayChars			aszLines;
	CArrayChars			aszArrays;
	CChars				szArray;
	const char*			szBound;
	const char*			szLine;
	size				i;
	size				j;
	size				uiName;
	size				uiAfter;

	if (iEnum < 0)
	{
		return;
	}
	aszArrays.Init();
	szBound = NULL;
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if ((pcSymbol->meKind != CPPSK_Enumerator) || !IsBound(CAnalysis::GetLocalName(pcSymbol)) || (FindEnumSymbol(pcSymbol) != iEnum))
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiFlags & CPPIF_MACRO) || (psLocation->iColumn < 2))
			{
				continue;
			}
			aszLines.Init();
			if (CSourceLines::Read(mpcIndex->GetFileName(psLocation->uiFile), &aszLines) && ((size)psLocation->iLine < aszLines.NumElements()) &&
				((size)(psLocation->iColumn + psLocation->iLength) < aszLines.Get((size)psLocation->iLine)->Length()))
			{
				szLine = aszLines.GetText((size)psLocation->iLine);
				uiName = (size)psLocation->iColumn - 1;
				uiAfter = (size)(psLocation->iColumn + psLocation->iLength);
				if ((szLine[uiName] == '[') && (szLine[uiAfter] == ']'))
				{
					for (uiAfter++; (szLine[uiAfter] == ' ') || (szLine[uiAfter] == '\t'); uiAfter++)
					{
					}
					for (; (uiName > 0) && CTextNavigation::IsWordChar(szLine[uiName - 1]); uiName--)
					{
					}
					if ((uiName < (size)psLocation->iColumn - 1) && ((szLine[uiAfter] == '{') || ((szLine[uiAfter] == '=') && (szLine[uiAfter + 1] != '='))))
					{
						szArray.Init(szLine, uiName, (size)psLocation->iColumn - 1);
						if (!aszArrays.Contains(szArray.Text()))
						{
							aszArrays.Add(szArray.Text());
							szBound = CAnalysis::GetLocalName(pcSymbol);
						}
						szArray.Kill();
					}
				}
			}
			aszLines.Kill();
		}
	}
	if (aszArrays.NumElements() > 0)
	{
		pszDest->Append("  ");
		aszArrays.Join(pszDest, ", ", " and ");
		pszDest->Append((aszArrays.NumElements() == 1) ? " is sized by " : " are sized by ")->Append(szBound);
		pszDest->Append((aszArrays.NumElements() == 1) ? ": Safe Delete takes an enumerator's row out of it too." : ": Safe Delete takes an enumerator's row out of each too.");
	}
	aszArrays.Kill();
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

	szPart = strrchr(szName, '_');
	szPart = szPart ? szPart + 1 : szName;
	return FindPrefixInList(szPart, gaszBoundNames) != ARRAY_ELEMENT_NOT_FOUND;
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
