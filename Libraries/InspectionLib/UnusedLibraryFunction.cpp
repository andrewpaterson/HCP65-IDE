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
#include "Analysis.h"
#include "UnusedLibraryFunction.h"


//The words of a function's name that say a type: functions whose names differ only in them, and in digits, are one
//family (PutKeyShort and PutKeyInt, Float4x4Identity and Double4x4Identity).
static const char*	gaszFamilyTypeWords[] = { "Int", "Uint", "Short", "Long", "Char", "Chars", "Byte", "Bool", "Float", "Double", "Size", "String", "Ptr", "Pointer", "Vec", "Signed", "Unsigned", "Word", "Half", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedLibraryFunction::GetName(void)
{
	return "UnusedLibraryFunction";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedLibraryFunction::GetFinds(void)
{
	return "The same, in a library's files: nothing in the open solution calls it, but another solution may.  A "
		"family's (one class's functions whose names differ only in type words and digits, as `PutKeyShort` and "
		"`PutKeyLong`, or overloads) are one finding naming them.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedLibraryFunction::GetDo(void)
{
	return "If no other solution calls it, delete it.";
}


//////////////////////////////////////////////////////////////////////////
//
// Another solution may call it.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedLibraryFunction::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedLibraryFunction::IsProgramCheck(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLibraryFunction::AppendMessage(CCPPIndexSymbol* pcFunction, CChars* pszDest)
{
	pszDest->Append(pcFunction->mszKey);
	pszDest->Append(" is a library's and nothing in this solution calls it.  If no other solution does, delete it (Safe Delete).");
}


//////////////////////////////////////////////////////////////////////////
//
// A finding for each function found, but one for each family with two or
// more found, at its first place, naming them.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLibraryFunction::Report(CAnalysis* pcAnalysis, CArrayInt* paiFound)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psPlace;
	CMapStringInt		cFamilies;	//A family's name to its count of functions found, then -1 once reported.
	CChars				szFamily;
	CChars				szMessage;
	size				i;
	int					iCount;

	pcIndex = pcAnalysis->GetIndex();
	cFamilies.Init();
	for (i = 0; i < paiFound->NumElements(); i++)
	{
		GetFamily(pcIndex->GetSymbol((size)paiFound->GetValue(i))->mszKey.Text(), &szFamily);
		cFamilies.Put(szFamily.Text(), cFamilies.Get(szFamily.Text(), 0) + 1);
		szFamily.Kill();
	}
	for (i = 0; i < paiFound->NumElements(); i++)
	{
		pcSymbol = pcIndex->GetSymbol((size)paiFound->GetValue(i));
		GetFamily(pcSymbol->mszKey.Text(), &szFamily);
		iCount = cFamilies.Get(szFamily.Text(), 0);
		szFamily.Kill();
		if (iCount > 1)
		{
			ReportFamily(pcAnalysis, paiFound, i, &cFamilies);
		}
		else if (iCount == 1)
		{
			IsCandidate(pcIndex, pcSymbol, &psPlace);
			szMessage.Init();
			AppendMessage(pcSymbol, &szMessage);
			CAnalysis::AppendPages(pcIndex, pcSymbol, "It", &szMessage);
			pcAnalysis->AddFinding(this, pcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, psPlace->iColumn, szMessage.Text(), IF_SafeDelete, pcSymbol->mszKey.Text());
			szMessage.Kill();
		}
	}
	cFamilies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The one finding of the family of the function found at uiFirst: at the
// first place of its functions found, naming each.  The family is marked
// reported (-1 in pcFamilies).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLibraryFunction::ReportFamily(CAnalysis* pcAnalysis, CArrayInt* paiFound, size uiFirst, CMapStringInt* pcFamilies)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psPlace;
	SCPPIndexLocation*	psFirst;
	CChars				szFamily;
	CChars				szOther;
	CChars				szMessage;
	CChars				szKeys;
	size				i;
	size				uiCount;
	size				uiNamed;

	pcIndex = pcAnalysis->GetIndex();
	GetFamily(pcIndex->GetSymbol((size)paiFound->GetValue(uiFirst))->mszKey.Text(), &szFamily);
	uiCount = (size)pcFamilies->Get(szFamily.Text(), 0);
	pcFamilies->Put(szFamily.Text(), -1);

	psFirst = NULL;
	uiNamed = 0;
	szMessage.Init();
	szKeys.Init();
	for (i = uiFirst; i < paiFound->NumElements(); i++)
	{
		pcSymbol = pcIndex->GetSymbol((size)paiFound->GetValue(i));
		GetFamily(pcSymbol->mszKey.Text(), &szOther);
		if (szOther.Equals(szFamily.Text()))
		{
			IsCandidate(pcIndex, pcSymbol, &psPlace);
			if ((psFirst == NULL) || (CAnalysis::ComparePlaces(pcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, psPlace->iColumn, pcIndex->GetFileName(psFirst->uiFile), psFirst->iLine, psFirst->iColumn) < 0))
			{
				psFirst = psPlace;
			}
			if (uiNamed > 0)
			{
				szMessage.Append((uiNamed + 1 == uiCount) ? " and " : ", ");
			}
			szMessage.Append(pcSymbol->mszKey);
			if (uiNamed > 0)
			{
				szKeys.Append('\n');
			}
			szKeys.Append(pcSymbol->mszKey);
			uiNamed++;
		}
		szOther.Kill();
	}
	szMessage.Append(" are a library's family and nothing in this solution calls them.  If no other solution does, delete them (Safe Delete).");
	for (i = uiFirst; i < paiFound->NumElements(); i++)
	{
		pcSymbol = pcIndex->GetSymbol((size)paiFound->GetValue(i));
		GetFamily(pcSymbol->mszKey.Text(), &szOther);
		if (szOther.Equals(szFamily.Text()))
		{
			CAnalysis::AppendPages(pcIndex, pcSymbol, pcSymbol->mszKey.Text(), &szMessage);
		}
		szOther.Kill();
	}
	pcAnalysis->AddFinding(this, pcIndex->GetFileName(psFirst->uiFile), psFirst->iLine, psFirst->iColumn, szMessage.Text(), IF_SafeDelete, szKeys.Text());
	szKeys.Kill();
	szMessage.Kill();
	szFamily.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function's family in pszDest (initialised): its scope and its name's
// words but its type words and digits ("CFile::PutKey" for
// CFile::PutKeyShort(short)).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLibraryFunction::GetFamily(const char* szKey, CChars* pszDest)
{
	size	uiName;
	size	uiOpen;
	size	uiStart;
	size	uiEnd;

	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	pszDest->Init();
	pszDest->Append(szKey, (int)uiName);
	uiStart = uiName;
	while (uiStart < uiOpen)
	{
		uiEnd = uiStart + 1;
		if ((szKey[uiStart] >= '0') && (szKey[uiStart] <= '9'))
		{
			while ((uiEnd < uiOpen) && (szKey[uiEnd] >= '0') && (szKey[uiEnd] <= '9'))
			{
				uiEnd++;
			}
			uiStart = uiEnd;
			continue;
		}
		while ((uiEnd < uiOpen) && !((szKey[uiEnd] >= 'A') && (szKey[uiEnd] <= 'Z')) && !((szKey[uiEnd] >= '0') && (szKey[uiEnd] <= '9')))
		{
			uiEnd++;
		}
		if (!IsStringInList(&szKey[uiStart], uiEnd - uiStart, gaszFamilyTypeWords))
		{
			pszDest->Append(&szKey[uiStart], (int)(uiEnd - uiStart));
		}
		uiStart = uiEnd;
	}
}
