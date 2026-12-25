/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/NameMatcher.h"
#include "IDECodeModel.h"


//A symbol FindMatching matched, and how well.
struct SIDEMatchedSymbol
{
	int32	iScore;
	size	uiLength;		//Its key's.
	size	uiSymbol;		//The index's.
};


typedef CArrayTemplate<SIDEMatchedSymbol>	CArrayIDEMatchedSymbols;


//////////////////////////////////////////////////////////////////////////
//
// The best first; of those as good the shortest, then as the index has
// them.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEMatchedSymbols(const void* pv1, const void* pv2)
{
	SIDEMatchedSymbol*	ps1;
	SIDEMatchedSymbol*	ps2;

	ps1 = (SIDEMatchedSymbol*)pv1;
	ps2 = (SIDEMatchedSymbol*)pv2;
	if (ps1->iScore != ps2->iScore)
	{
		return (ps1->iScore > ps2->iScore) ? -1 : 1;
	}
	if (ps1->uiLength != ps2->uiLength)
	{
		return (ps1->uiLength < ps2->uiLength) ? -1 : 1;
	}
	return (ps1->uiSymbol < ps2->uiSymbol) ? -1 : ((ps1->uiSymbol > ps2->uiSymbol) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The keys of the symbols a name names, as a page's reference names them
// (CSymbolNames), appended to paszKeys: one thing's, or one of each thing
// it could be.
//
//////////////////////////////////////////////////////////////////////////
ESymbolNameFound CIDECodeModel::FindNamed(const char* szName, CArrayChars* paszKeys)
{
	CSymbolNames		cNames;
	CArrayInt			aiSymbols;
	ESymbolNameFound	eFound;
	size				i;

	aiSymbols.Init();
	mcIndexMutex.LockShared();
	cNames.Init(&mcIndex);
	eFound = cNames.Find(szName, &aiSymbols);
	cNames.Kill();
	for (i = 0; i < aiSymbols.NumElements(); i++)
	{
		paszKeys->Add(mcIndex.GetSymbol((size)aiSymbols.GetValue(i))->mszKey.Text());
	}
	mcIndexMutex.UnlockShared();
	aiSymbols.Kill();
	return eFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols Go to Symbol lists whose names match szPattern, the best first
// and no more than uiMaximum of them.  What is before a "::" in the pattern
// is matched with the scope a symbol is in: "CTA::Repl".  How many match.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindMatching(const char* szPattern, size uiMaximum, CArrayIDETargets* pasDest)
{
	CArrayIDEMatchedSymbols	asMatched;
	SIDEMatchedSymbol*		psMatched;
	CCPPIndexSymbol*		pcSymbol;
	CNameMatcher			cMatcher;
	CChars					szWanted;
	CChars					szWantedScope;
	CChars					szScope;
	CChars					szName;
	CChars					szParameters;
	SNameMatch				sMatch;
	SNameMatch				sScopeMatch;
	size					uiScope;
	size					uiFound;
	size					i;

	szWanted.Init(szPattern);
	szWantedScope.Init();
	uiScope = szWanted.FindFromEnd("::");
	if (uiScope != ARRAY_ELEMENT_NOT_FOUND)
	{
		szWantedScope.AppendSubString(szPattern, uiScope);
		szWanted.Set(&szPattern[uiScope + 2]);
	}

	cMatcher.Init(szWanted.Text());
	asMatched.Init();
	FindProjectFiles();
	mcIndexMutex.LockShared();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if (GetGoToPlace(pcSymbol, false) == NULL)
		{
			continue;
		}
		SplitIDESymbolKey(pcSymbol->mszKey.Text(), &szScope, &szName, &szParameters);
		if (!szName.Empty() && cMatcher.Match(szName.Text(), &sMatch) &&
			(szWantedScope.Empty() || (!szScope.Empty() && cMatcher.Match(szScope.Text(), szScope.Length(), szWantedScope.Text(), szWantedScope.Length(), &sScopeMatch))))
		{
			psMatched = asMatched.Add();
			psMatched->iScore = sMatch.iScore + (szWantedScope.Empty() ? 0 : sScopeMatch.iScore);
			psMatched->uiLength = pcSymbol->mszKey.Length();
			psMatched->uiSymbol = i;
		}
		szParameters.Kill();
		szName.Kill();
		szScope.Kill();
	}
	asMatched.QuickSort(&CompareIDEMatchedSymbols);
	uiFound = asMatched.NumElements();
	for (i = 0; (i < uiFound) && (i < uiMaximum); i++)
	{
		AddTarget(mcIndex.GetSymbol(asMatched.Get(i)->uiSymbol), pasDest);
	}
	mcIndexMutex.UnlockShared();
	asMatched.Kill();
	cMatcher.Kill();
	szWantedScope.Kill();
	szWanted.Kill();
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a use is as one before it on its line is: of the same symbol, in
// the same way and function.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEUseRepeated(CArrayMemberUsages* pasUsages, size uiUsage)
{
	SMemberUsage*	psUsage;
	SMemberUsage*	psBefore;
	size			i;

	psUsage = pasUsages->Get(uiUsage);
	for (i = uiUsage; i > 0; i--)
	{
		psBefore = pasUsages->Get(i - 1);
		if ((psBefore->iLine != psUsage->iLine) || !psBefore->szFile.Equals(psUsage->szFile))
		{
			return false;
		}
		if ((psBefore->uiUsage == psUsage->uiUsage) && psBefore->szSymbol.Equals(psUsage->szSymbol) && psBefore->szContainer.Equals(psUsage->szContainer))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The uses of the symbols with the keys, by file and line, with those of the
// functions that override them and that they override, whose keys are
// appended to paszOverrides (NULL for without them).  A line that uses one
// twice in the same way has it once.  How many there are.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindUses(CArrayChars* paszKeys, CArrayChars* paszOverrides, CArrayMemberUsages* pasDest)
{
	CArrayMemberUsages	asUsages;
	CArrayInt			aiSymbols;
	CArrayInt			aiRepeated;
	size				uiNamed;
	size				i;
	int					iSymbol;

	aiSymbols.Init();
	mcIndexMutex.LockShared();
	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		iSymbol = mcIndex.FindSymbolIndex(paszKeys->GetText(i));
		if (iSymbol >= 0)
		{
			aiSymbols.AddIfUnique(iSymbol);
		}
	}
	uiNamed = aiSymbols.NumElements();
	if (paszOverrides)
	{
		AddMemberOverrides(&mcIndex, &aiSymbols);
	}
	for (i = uiNamed; i < aiSymbols.NumElements(); i++)
	{
		paszOverrides->Add(mcIndex.GetSymbol((size)aiSymbols.GetValue(i))->mszKey.Text());
	}
	asUsages.Init();
	FindMemberUsages(&mcIndex, &aiSymbols, &asUsages);
	mcIndexMutex.UnlockShared();
	aiSymbols.Kill();

	//Each is compared with those before it, so they are all kept until every one has been.
	aiRepeated.Init();
	for (i = 0; i < asUsages.NumElements(); i++)
	{
		aiRepeated.Add(IsIDEUseRepeated(&asUsages, i) ? 1 : 0);
	}
	for (i = 0; i < asUsages.NumElements(); i++)
	{
		if (aiRepeated.GetValue(i))
		{
			asUsages.Get(i)->Kill();
		}
		else
		{
			pasDest->Add(asUsages.Get(i));
		}
	}
	aiRepeated.Kill();
	asUsages.Kill();
	return pasDest->NumElements();
}

