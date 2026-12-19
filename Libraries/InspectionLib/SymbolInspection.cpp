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
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "SymbolInspection.h"


//////////////////////////////////////////////////////////////////////////
//
// Every symbol the index has of the kind the check inspects, each given
// to InspectSymbol.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: each check's walk over the index's symbols of one kind, its own state set up around it.
void CSymbolInspection::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mcLines.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (IsInspectedKind(pcSymbol->meKind))
		{
			InspectSymbol(pcSymbol);
		}
	}
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol szType names where pcField is declared: in the field's
// class's scope, then each scope out from it.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CSymbolInspection::FindType(CCPPIndex* pcIndex, CCPPIndexSymbol* pcField, const char* szType)
{
	return FindScopedType(pcIndex, pcField->mszKey.Text(), szType);
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol szType names where szKey (a field's, a function's) is: in
// each scope of szKey from the innermost out, then at file scope.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CSymbolInspection::FindScopedType(CCPPIndex* pcIndex, const char* szKey, const char* szType)
{
	size	uiScope;
	int		iType;

	for (uiScope = strlen(szKey); uiScope >= 2; uiScope--)
	{
		if ((szKey[uiScope - 1] == ':') && (szKey[uiScope - 2] == ':'))
		{
			uiScope -= 2;
			iType = CAnalysis::FindScopedSymbolIndex(pcIndex, szKey, uiScope, szType);
			if (iType >= 0)
			{
				return pcIndex->GetSymbol((size)iType);
			}
		}
	}
	return pcIndex->FindSymbol(szType);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass's key is pvKey.
//
//////////////////////////////////////////////////////////////////////////
bool CSymbolInspection::IsKey(CCPPIndexSymbol* pcClass, const void* pvKey)
{
	return pcClass->mszKey.Equals((const char*)pvKey);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass is the class szBase or derives from it.
//
//////////////////////////////////////////////////////////////////////////
bool CSymbolInspection::DerivesFrom(CCPPIndex* pcIndex, CCPPIndexSymbol* pcClass, const char* szBase)
{
	return pcIndex->AnyBase(pcClass, IsKey, szBase);
}


//////////////////////////////////////////////////////////////////////////
//
// The class szType names, written in pcField's declaration (its template
// arguments, if any, dropped), found from pcField's scope out, through
// typedefs and usings to what they name; NULL if it isn't a class the
// index has.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CSymbolInspection::FindDeclaredClass(CCPPIndex* pcIndex, CSourceLines* pcLines, CCPPIndexSymbol* pcField, const char* szType)
{
	CCPPIndexSymbol*	pcType;
	CChars				szName;
	const char*			szLine;
	int					iOpen;
	int					iFollowed;

	szName.Init(szType);
	pcType = NULL;
	for (iFollowed = 0; iFollowed < SYMBOL_INSPECTION_MOST_TYPEDEFS; iFollowed++)
	{
		iOpen = (int)szName.Find('<');
		if (iOpen >= 0)
		{
			szName.SetLength((size)iOpen);
		}
		pcType = FindType(pcIndex, pcField, szName.Text());
		if ((pcType == NULL) || (pcType->meKind != CPPSK_Typedef))
		{
			break;
		}
		szLine = pcLines->GetPlaceLine(pcIndex, CAnalysis::GetFirstPlace(pcType));
		szName.Clear();
		if ((szLine == NULL) || !ReadTypedefTarget(szLine, &szName))
		{
			pcType = NULL;
			break;
		}
		pcField = pcType;
	}
	szName.Kill();
	return ((pcType != NULL) && IsCPPClassKind(pcType->meKind)) ? pcType : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The type a typedef or a using on szLine names, appended to pszDest:
// "CArrayTemplate<SFoo>" of "typedef CArrayTemplate<SFoo> CArrayFoo;" and
// of "using CArrayFoo = CArrayTemplate<SFoo>;".  False if the line is
// neither.
//
//////////////////////////////////////////////////////////////////////////
bool CSymbolInspection::ReadTypedefTarget(const char* szLine, CChars* pszDest)
{
	const char*	szStart;
	const char*	szEnd;

	szStart = strstr(szLine, "typedef ");
	if (szStart != NULL)
	{
		szStart += strlen("typedef ");
	}
	else
	{
		szStart = strstr(szLine, "using ");
		szStart = (szStart != NULL) ? strchr(szStart, '=') : NULL;
		if (szStart == NULL)
		{
			return false;
		}
		szStart++;
	}
	szStart = SkipBlanks(szStart);
	if (StartsWithWholeWord(szStart, "const"))
	{
		szStart = SkipBlanks(szStart + strlen("const"));
	}
	for (szEnd = szStart; CTextNavigation::IsWordChar(*szEnd) || (*szEnd == ':') || (*szEnd == '<'); szEnd++)
	{
		if (*szEnd == '<')
		{
			break;
		}
	}
	if (szEnd == szStart)
	{
		return false;
	}
	pszDest->Append(szStart, (size)(szEnd - szStart));
	return true;
}
