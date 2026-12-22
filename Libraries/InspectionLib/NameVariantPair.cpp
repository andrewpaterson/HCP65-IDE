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
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "NameVariantPair.h"


//The markers a variant's name has, at its end or its start, after the scope.  Not digits (Min and Min3, GetInt2), Prev
//(ClearPrev) or Copy: in this code they name what the function does more often than a replaced version.
static const char*	gaszVariantMarkers[] = { "Old", "New", "Orig", "Original", "Backup", "Legacy", "V1", "V2", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNameVariantPair::GetName(void)
{
	return "NameVariantPair";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNameVariantPair::GetFinds(void)
{
	return "A function nothing calls whose name, in the same scope, is a used one's with `Old`, `#!text New`, "
		"`Orig`, `Original`, `Backup`, `Legacy`, `V1` or `V2` taken off, put on or changed (`ParseOld` beside "
		"`Parse`).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNameVariantPair::GetDo(void)
{
	return "Delete it with Safe Delete, or call it instead and delete the other.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CNameVariantPair::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each unused function with a used variant, at its first declaration.
//
//////////////////////////////////////////////////////////////////////////
void CNameVariantPair::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psPlace;
	size				i;
	const char*			szKey;
	size				uiOpen;
	CChars				szName;
	CChars				szVariant;
	CChars				szMessage;
	const char*			szFileName;

	mpcIndex = pcAnalysis->GetIndex();
	mcFunctions.Init();
	mcNamed.Init();
	CAnalysis::FindNamesInBodies(mpcIndex->GetBodies(), -1, &mcNamed);
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		szKey = pcSymbol->mszKey.Text();
		CAnalysis::FindFunctionName(szKey, &uiOpen);
		szName.Init(szKey, 0, uiOpen);
		if (IsUsed(pcSymbol, (int32)i))
		{
			mcFunctions.Put(szName.Text(), 1);
		}
		else if (mcFunctions.Get(szName.Text(), -1) == -1)
		{
			mcFunctions.Put(szName.Text(), 0);
		}
		szName.Kill();
	}

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind) || IsUsed(pcSymbol, (int32)i) || !CAnalysis::IsOwnSignature(mpcIndex, pcSymbol))
		{
			continue;
		}
		psPlace = CAnalysis::GetFirstPlace(pcSymbol);
		szFileName = psPlace ? mpcIndex->GetFileName(psPlace->uiFile) : NULL;
		if ((szFileName == NULL) || !pcAnalysis->IsAnalysed(szFileName))
		{
			continue;
		}
		szKey = pcSymbol->mszKey.Text();
		CAnalysis::FindFunctionName(szKey, &uiOpen);
		szName.Init(szKey, 0, uiOpen);
		szVariant.Init();
		if (mcFunctions.Get(szName.Text(), 0) == 0 && FindUsedVariant(szName.Text(), &szVariant))
		{
			szMessage.Init();
			szMessage.Append(pcSymbol->mszKey);
			szMessage.Append(" is never called, and ");
			szMessage.Append(szVariant);
			szMessage.Append(", a variant of its name, is: kept beside its replacement?  Delete it (Safe Delete).");
			pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, szMessage.Text());
			szMessage.Kill();
		}
		szVariant.Kill();
		szName.Kill();
	}
	mcNamed.Kill();
	mcFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something but itself calls pcFunction, or a body other than its
// own has its name (the index misses some calls).
//
//////////////////////////////////////////////////////////////////////////
bool CNameVariantPair::IsUsed(CCPPIndexSymbol* pcFunction, int32 iFunction)
{
	if (CAnalysis::GetUses(pcFunction, iFunction) & ANALYSIS_USE_READ)
	{
		return true;
	}
	return CAnalysis::IsNamedElsewhere(mpcIndex->GetBodies(), &mcNamed, pcFunction);
}


//////////////////////////////////////////////////////////////////////////
//
// A used function's name in szName's scope that is szName with a variant
// marker taken off, put on, or changed for another, in pszDest.
//
//////////////////////////////////////////////////////////////////////////
bool CNameVariantPair::FindUsedVariant(const char* szName, CChars* pszDest)
{
	const char*	szLocal;
	CChars		szScope;
	CChars		szBase;
	size		uiLength;
	size		uiMarker;
	size		i;
	size		j;
	bool		bFound;

	szLocal = strrchr(szName, ':');
	szLocal = szLocal ? szLocal + 1 : szName;
	szScope.Init(szName, 0, (size)(szLocal - szName));
	uiLength = strlen(szLocal);
	bFound = false;
	for (i = 0; gaszVariantMarkers[i] && !bFound; i++)
	{
		uiMarker = strlen(gaszVariantMarkers[i]);
		szBase.Init();
		if ((uiLength > uiMarker) && (StringCompare(szLocal + uiLength - uiMarker, gaszVariantMarkers[i]) == 0))
		{
			szBase.Append(szLocal, uiLength - uiMarker);
		}
		else if ((uiLength > uiMarker) && (strncmp(szLocal, gaszVariantMarkers[i], uiMarker) == 0) && (szLocal[uiMarker] >= 'A') && (szLocal[uiMarker] <= 'Z'))
		{
			szBase.Append(szLocal + uiMarker);
		}
		if (!szBase.Empty())
		{
			bFound = IsUsedName(szScope.Text(), szBase.Text(), pszDest);
			for (j = 0; gaszVariantMarkers[j] && !bFound; j++)
			{
				if (j != i)
				{
					szBase.Append(gaszVariantMarkers[j]);
					bFound = IsUsedName(szScope.Text(), szBase.Text(), pszDest);
					szBase.SetLength(szBase.Length() - strlen(gaszVariantMarkers[j]));
				}
			}
		}
		szBase.Kill();
	}
	for (i = 0; gaszVariantMarkers[i] && !bFound; i++)
	{
		szBase.Init(szLocal);
		szBase.Append(gaszVariantMarkers[i]);
		bFound = IsUsedName(szScope.Text(), szBase.Text(), pszDest);
		szBase.Kill();
	}
	szScope.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szScope's function szName is used; its name in pszDest if it is.
//
//////////////////////////////////////////////////////////////////////////
bool CNameVariantPair::IsUsedName(const char* szScope, const char* szName, CChars* pszDest)
{
	CChars	szFull;
	bool	bUsed;

	szFull.Init(szScope);
	szFull.Append(szName);
	bUsed = mcFunctions.Get(szFull.Text(), 0) == 1;
	if (bUsed)
	{
		pszDest->Append(szFull);
	}
	szFull.Kill();
	return bUsed;
}
