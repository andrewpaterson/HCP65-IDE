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
CCPPIndexSymbol* CSymbolInspection::FindType(CCPPIndexSymbol* pcField, const char* szType)
{
	const char*	szKey;
	size		uiScope;
	int			iType;

	szKey = pcField->mszKey.Text();
	for (uiScope = strlen(szKey); uiScope >= 2; uiScope--)
	{
		if ((szKey[uiScope - 1] == ':') && (szKey[uiScope - 2] == ':'))
		{
			uiScope -= 2;
			iType = CAnalysis::FindScopedSymbolIndex(mpcIndex, szKey, uiScope, szType);
			if (iType >= 0)
			{
				return mpcIndex->GetSymbol((size)iType);
			}
		}
	}
	return mpcIndex->FindSymbol(szType);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass's key is szKey.
//
//////////////////////////////////////////////////////////////////////////
bool CSymbolInspection::IsKey(CCPPIndexSymbol* pcClass, const void* szKey)
{
	return pcClass->mszKey.Equals((const char*)szKey);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass is the class szBase or derives from it.
//
//////////////////////////////////////////////////////////////////////////
bool CSymbolInspection::DerivesFrom(CCPPIndexSymbol* pcClass, const char* szBase)
{
	return mpcIndex->AnyBase(pcClass, IsKey, szBase);
}

