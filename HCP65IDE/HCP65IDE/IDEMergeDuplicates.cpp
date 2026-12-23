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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IndexLib/SourceText.h"
#include "IndexLib/WorkspaceIncludes.h"
#include "InspectionLib/Analysis.h"
#include "IDEContent.h"
#include "IDEDuplicateMatcher.h"
#include "IDEMoveMembers.h"
#include "IDESafeDelete.h"
#include "IDEText.h"
#include "IDEUsedNames.h"
#include "IDEMergeDuplicates.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMergeCopy::Init(const char* szSymbol)
{
	szKey.Init(szSymbol);
	sSignature.Init();
	psDefinition = NULL;
	szScope.Init();
	bClass = false;
	bStatic = false;
	bVirtual = false;
	bConst = false;
	iAccess = IDE_ACCESS_PUBLIC;
	aszTypes.Init();
	aszParameters.Init();
	aszLocals.Init();
	iFirst = 0;
	iTokens = 0;
	aszSymbols.Init();
	szWhyNot.Init();
	szWhyStays.Init();
	bChosen = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMergeCopy::Kill(void)
{
	szWhyStays.Kill();
	szWhyNot.Kill();
	aszSymbols.Kill();
	aszLocals.Kill();
	aszParameters.Kill();
	aszTypes.Kill();
	szScope.Kill();
	sSignature.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMergePair::Init(void)
{
	szWhyNot.Init();
	szWhyStays.Init();
	aiArguments.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMergePair::Kill(void)
{
	aiArguments.Kill();
	szWhyStays.Kill();
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMergeCall::Init(void)
{
	uiStart = 0;
	uiEnd = 0;
	szName.Init();
	uiArguments = 0;
	uiArgumentsEnd = 0;
	bArguments = false;
	szArguments.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMergeCall::Kill(void)
{
	szArguments.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMerging::Init(void)
{
	bPossible = false;
	szWhyNot.Init();
	apsCopies.Init();
	apsPairs.Init();
	uiKept = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMerging::Kill(void)
{
	size	i;

	for (i = 0; i < apsPairs.NumElements(); i++)
	{
		apsPairs.GetPtr(i)->Kill();
		free(apsPairs.GetPtr(i));
	}
	apsPairs.Kill();
	for (i = 0; i < apsCopies.NumElements(); i++)
	{
		apsCopies.GetPtr(i)->Kill();
		free(apsCopies.GetPtr(i));
	}
	apsCopies.Kill();
	szWhyNot.Kill();
}


SIDEMergeCopy* SIDEMerging::GetKept(void) { return apsCopies.GetPtr(uiKept); }
SIDEMergePair* SIDEMerging::GetPair(size uiKeep, size uiCopy) { return apsPairs.GetPtr(uiKeep * apsCopies.NumElements() + uiCopy); }
bool SIDEMerging::IsMerged(size uiCopy) { return (uiCopy != uiKept) && apsCopies.GetPtr(uiCopy)->bChosen && GetPair(uiKept, uiCopy)->szWhyNot.Empty(); }
bool SIDEMerging::IsDeleted(size uiCopy) { return IsMerged(uiCopy) && GetPair(uiKept, uiCopy)->szWhyStays.Empty(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcUnits.Init(pcContent);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CIDERefactorUnits, mcUnits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::Free(void)
{
	mcUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The functions with these keys compared, each with each, and the one to
// keep chosen.  One the index no longer has is left out.  False, with
// nothing found, if fewer than two are left.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::FindMerging(CArrayChars* paszKeys, SIDEMerging* psDest)
{
	CIncludeGraph	cGraph;
	SIDEMergeCopy*	psCopy;
	SIDEMergePair*	psPair;
	size			uiCopies;
	size			i;
	size			j;

	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		psCopy = NewMalloc<SIDEMergeCopy>();
		psCopy->Init(paszKeys->GetText(i));
		if (ReadCopy(paszKeys->GetText(i), psCopy))
		{
			psDest->apsCopies.Add(psCopy);
		}
		else
		{
			psCopy->Kill();
			free(psCopy);
		}
	}
	uiCopies = psDest->apsCopies.NumElements();
	if (uiCopies < 2)
	{
		mcUnits.Clear();
		psDest->szWhyNot.Set("the copies are no longer in the code: they were merged or changed since Analyse Solution ran");
		return false;
	}

	cGraph.Init(mpcContent->GetCodeModel(), &mpcContent->GetDocuments());
	for (i = 0; i < uiCopies; i++)
	{
		for (j = 0; j < uiCopies; j++)
		{
			psPair = NewMalloc<SIDEMergePair>();
			psPair->Init();
			psDest->apsPairs.Add(psPair);
			if (i != j)
			{
				ComparePair(psDest->apsCopies.GetPtr(i), psDest->apsCopies.GetPtr(j), &cGraph, psPair);
			}
		}
	}
	cGraph.Kill();
	mcUnits.Clear();
	ChooseKept(psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The copy that most of the others can be merged into, then the one most
// of those are deleted for, then the one with the most calls, then the
// first.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::ChooseKept(SIDEMerging* psMerging)
{
	size	uiCopies;
	size	uiMerged;
	size	uiDeleted;
	size	uiCalls;
	size	uiMostMerged;
	size	uiMostDeleted;
	size	uiMostCalls;
	size	uiBest;
	size	i;
	size	j;

	uiCopies = psMerging->apsCopies.NumElements();
	uiMostMerged = 0;
	uiMostDeleted = 0;
	uiMostCalls = 0;
	uiBest = 0;
	for (i = 0; i < uiCopies; i++)
	{
		psMerging->uiKept = i;
		uiMerged = 0;
		uiDeleted = 0;
		for (j = 0; j < uiCopies; j++)
		{
			uiMerged += psMerging->IsMerged(j) ? 1 : 0;
			uiDeleted += psMerging->IsDeleted(j) ? 1 : 0;
		}
		uiCalls = psMerging->GetKept()->sSignature.apsCalls.NumElements();
		if ((uiMerged > uiMostMerged) || ((uiMerged == uiMostMerged) && ((uiDeleted > uiMostDeleted) || ((uiDeleted == uiMostDeleted) && (uiCalls > uiMostCalls)))))
		{
			uiMostMerged = uiMerged;
			uiMostDeleted = uiDeleted;
			uiMostCalls = uiCalls;
			uiBest = i;
		}
	}
	psMerging->uiKept = uiBest;
	psMerging->bPossible = uiMostMerged > 0;
	if (!psMerging->bPossible)
	{
		//Why the first two aren't one.
		psMerging->szWhyNot.Set(psMerging->GetPair(0, 1)->szWhyNot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A function's declarations, calls and body; false if the index hasn't a
// definition of it.  What keeps it from being merged at all is its
// szWhyNot.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::ReadCopy(const char* szKey, SIDEMergeCopy* psCopy)
{
	SIDELocation		sLocation;
	SIDESignatureSite*	psSite;
	CChars				szName;
	CChars				szClassName;
	size				uiOpen;
	size				uiClose;
	size				i;
	bool				bFound;

	if (!mpcContent->GetCodeModel()->FindDefinition(szKey, &sLocation, false))
	{
		return false;
	}
	bFound = mpcContent->GetSignatures()->FindSignature(&psCopy->sSignature, sLocation.szFileName.Text(), sLocation.iLine, sLocation.iColumn);
	sLocation.Kill();
	if (!bFound)
	{
		return false;
	}
	GetIDESymbolScope(szKey, &psCopy->szScope);
	psCopy->bClass = !psCopy->szScope.Empty() && mpcContent->GetCodeModel()->IsClassKey(psCopy->szScope.Text());
	for (i = 0; (i < psCopy->sSignature.apsSites.NumElements()) && !psCopy->psDefinition; i++)
	{
		psSite = psCopy->sSignature.apsSites.GetPtr(i);
		psCopy->psDefinition = (psSite->bDefinition && psSite->bBody && psSite->szKey.Equals(szKey)) ? psSite : NULL;
	}

	szName.Init();
	GetIDESymbolName(szKey, &szName);
	szClassName.Init();
	GetIDESymbolName(psCopy->szScope.Text(), &szClassName);
	CAnalysis::FindFunctionName(szKey, &uiOpen);
	uiClose = CAnalysis::FindParametersClose(szKey, uiOpen);
	if (uiClose > uiOpen + 1)
	{
		SplitSourceTopLevel(&szKey[uiOpen + 1], uiClose - uiOpen - 1, true, &psCopy->aszTypes);
	}
	psCopy->bConst = (uiClose > 0) && ContainsWholeWord(&szKey[uiClose], "const");

	if (!psCopy->sSignature.bChangeable)
	{
		psCopy->szWhyNot.Set(psCopy->sSignature.szWhyNot);
	}
	else if (!psCopy->psDefinition)
	{
		psCopy->szWhyNot.Set("its body can't be read (a macro makes it)");
	}
	else if (szName.StartsWith("~") || (psCopy->bClass && szName.Equals(szClassName)))
	{
		psCopy->szWhyNot.Set("it is a constructor or a destructor");
	}
	else if (szName.StartsWith("operator") && !IsIDEIdentifier(szName.Text()))
	{
		psCopy->szWhyNot.Set("it is an operator");
	}
	else if (!psCopy->psDefinition->szOwnTemplate.Empty() || !psCopy->psDefinition->szClassTemplate.Empty() || strchr(psCopy->szScope.Text(), '<'))
	{
		psCopy->szWhyNot.Set("it is a template's");
	}
	else if ((psCopy->aszTypes.NumElements() > 0) && psCopy->aszTypes.Get(psCopy->aszTypes.NumElements() - 1)->Equals("..."))
	{
		psCopy->szWhyNot.Set("it takes any number of arguments");
	}
	else if (ReadBody(psCopy))
	{
		ReadDeclarations(psCopy);
		FindWhyStays(psCopy);
	}
	szClassName.Kill();
	szName.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is static or virtual, as its declarations write it, its
// access, and its parameters' names in its definition.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::ReadDeclarations(SIDEMergeCopy* psCopy)
{
	SIDESignatureSite*	psSite;
	SCPPSyntaxRange		sRange;
	CTextFile			cFile;
	CChars				szText;
	const char*			szFile;
	size				uiLength;
	size				i;
	size				j;

	psCopy->bVirtual = psCopy->sSignature.uiOverrides > 0;
	for (i = 0; i < psCopy->sSignature.apsSites.NumElements(); i++)
	{
		psSite = psCopy->sSignature.apsSites.GetPtr(i);
		cFile.Init();
		if (psSite->szKey.Equals(psCopy->szKey) && mpcContent->GetDocuments()->GetFileText(psSite->szFileName.Text(), &cFile, &szFile, &uiLength))
		{
			sRange = psSite->sAll;
			sRange.iEndLine = psSite->sName.iLine;
			sRange.iEndColumn = psSite->sName.iColumn;
			szText.Init();
			AppendIDERangeText(szFile, &sRange, &szText);
			psCopy->bStatic |= ContainsWholeWord(szText.Text(), "static");
			psCopy->bVirtual |= ContainsWholeWord(szText.Text(), "virtual");
			szText.Kill();
			szText.Init();
			AppendIDERangeText(szFile, &psSite->sAfter, &szText);
			psCopy->bVirtual |= ContainsWholeWord(szText.Text(), "override") || ContainsWholeWord(szText.Text(), "final");
			szText.Kill();
			for (j = 0; (psSite == psCopy->psDefinition) && (j < psSite->asParameters.NumElements()); j++)
			{
				szText.Init();
				AppendIDERangeText(szFile, &psSite->asParameters.Get(j)->sName, &szText);
				psCopy->aszParameters.Add(szText.Text());
				szText.Kill();
			}
		}
		cFile.Kill();
	}
	psCopy->iAccess = psCopy->bClass ? mpcContent->GetMoveMembers()->FindMemberAccess(psCopy->szKey.Text()) : IDE_ACCESS_PUBLIC;
}


//////////////////////////////////////////////////////////////////////////
//
// Where its body's tokens are in its file's unit, its locals and what
// each other name in it is; false, and its szWhyNot, if a body like it
// can't be merged.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::ReadBody(SIDEMergeCopy* psCopy)
{
	CIDERefactorUnit*				pcUnit;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPSyntax*						pcNode;
	SCPPSyntaxRange*				psBody;
	SCPPSyntaxRange					sRange;
	CIDEDuplicateMatcher			cMatcher;
	CTextFile						cFile;
	CChars							szKey;
	const char*						szText;
	size							uiLength;
	size							uiStart;
	size							uiEnd;
	int32							i;
	uint8							uiKind;

	psBody = &psCopy->psDefinition->sBody;
	cFile.Init();
	if (mpcContent->GetDocuments()->GetFileText(psCopy->psDefinition->szFileName.Text(), &cFile, &szText, &uiLength))
	{
		FindIDERangeOffsets(szText, psBody, &uiStart, &uiEnd);
		for (; uiStart < uiEnd; uiStart = FindIDELineEnd(szText, uiStart) + 1)
		{
			if (szText[SkipSourceBlanks(szText, uiStart)] == '#')
			{
				psCopy->szWhyNot.Set("its body has an #if or another directive in it");
			}
		}
	}
	cFile.Kill();
	pcUnit = mcUnits.Get(psCopy->psDefinition->szFileName.Text());
	pcNode = pcUnit ? pcUnit->FindNodeOfTokens(pcUnit->FindTokenAt(psBody->iLine, psBody->iColumn), pcUnit->FindTokenAt(psBody->iLine, psBody->iColumn)) : NULL;
	pcFunction = pcNode ? (CCPPSyntaxFunctionDefinition*)pcUnit->FindAncestor(pcNode, CPPS_FunctionDefinition) : NULL;
	if (!pcFunction || !pcFunction->mpcBody || (pcFunction->mpcBody->GetKind() != CPPS_CompoundStatement))
	{
		psCopy->szWhyNot.Set("its body can't be read (its file doesn't parse, or a macro makes it)");
	}
	if (!psCopy->szWhyNot.Empty())
	{
		return false;
	}

	psCopy->iFirst = pcFunction->mpcBody->miFirstToken;
	psCopy->iTokens = pcFunction->mpcBody->miLastToken - pcFunction->mpcBody->miFirstToken + 1;
	FindIDEFunctionLocals(pcUnit, pcFunction, &psCopy->aszLocals);
	cMatcher.Init(pcUnit, &psCopy->aszLocals, false);
	for (i = 0; i < psCopy->iTokens; i++)
	{
		if (pcUnit->IsToken(psCopy->iFirst + i, "static") || pcUnit->IsToken(psCopy->iFirst + i, "thread_local"))
		{
			psCopy->szWhyNot.Set("it has a static variable, which each copy has one of");
		}
		szKey.Init();
		if (cMatcher.IsFixedIdentifier(psCopy->iFirst + i) && pcUnit->GetTokensRange(psCopy->iFirst + i, psCopy->iFirst + i, &sRange))
		{
			mpcContent->GetCodeModel()->GetSymbolAt(psCopy->psDefinition->szFileName.Text(), sRange.iLine, sRange.iColumn, &szKey, &uiKind);
		}
		psCopy->aszSymbols.Add(szKey.Text());
		szKey.Kill();
	}
	cMatcher.Kill();
	return psCopy->szWhyNot.Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// Why a copy can't be deleted whatever is kept: something other than a
// call that can be changed names it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::FindWhyStays(SIDEMergeCopy* psCopy)
{
	SIDESignature*		psSignature;
	SIDELocation*		psUse;
	CArrayIDELocations	asUnparsed;
	CChars				szUnits;

	psSignature = &psCopy->sSignature;
	if (psCopy->bVirtual)
	{
		psCopy->szWhyStays.Set("it is virtual");
	}
	else if (psSignature->uiFamily > 0)
	{
		psCopy->szWhyStays.Set("a template calls it by its name");
	}
	else if (psSignature->szOldName.Equals("main") || psSignature->szOldName.Equals("WinMain"))
	{
		psCopy->szWhyStays.Set("the program starts in it");
	}
	else if (psSignature->asOtherUses.NumElements() > 0)
	{
		psUse = psSignature->asOtherUses.Get(0);
		psCopy->szWhyStays.Append((psUse->uiUsage == CPPUT_Documentation) ? "a page names it (" : "it is named without being called (");
		AppendIDEPlace(psUse->szFileName.Text(), psUse->iLine, &psCopy->szWhyStays);
		psCopy->szWhyStays.Append(')');
	}
	else if (mpcContent->GetSafeDelete()->CountAssemblyUsages(psCopy->szKey.Text()) > 0)
	{
		psCopy->szWhyStays.Set("assembly names it");
	}
	else
	{
		asUnparsed.Init();
		szUnits.Init();
		if (FindUnparsedOccurrences(psCopy->szKey.Text(), &asUnparsed, &szUnits) > 0)
		{
			psCopy->szWhyStays.Append(szUnits)->Append(" names it and doesn't parse");
		}
		szUnits.Kill();
		KillIDELocations(&asUnparsed);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What merging a copy into a kept one would take: their bodies, their
// parameters and results, and whether the copy, and then its callers, can
// call the kept one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::ComparePair(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CIncludeGraph* pcGraph, SIDEMergePair* psPair)
{
	CArrayChars		aszNames;
	CArrayChars		aszHeaders;
	SIDEMergeCopy*	psRefused;

	psRefused = !psCopy->szWhyNot.Empty() ? psCopy : (!psKept->szWhyNot.Empty() ? psKept : NULL);
	if (psRefused)
	{
		if (psRefused == psKept)
		{
			psPair->szWhyNot.Append(psKept->sSignature.szName)->Append(": ");
		}
		psPair->szWhyNot.Append(psRefused->szWhyNot);
		return;
	}
	aszNames.Init();
	aszHeaders.Init();
	if (CompareBodies(psKept, psCopy, &aszNames, &psPair->szWhyNot) && PairParameters(psKept, psCopy, &aszNames, psPair))
	{
		if (!IsSameReturn(psKept, psCopy))
		{
			psPair->szWhyNot.Append("it returns ")->Append(psCopy->sSignature.szOldReturn)->Append(" and ")->Append(psKept->sSignature.szName)->Append(' ')->Append(psKept->sSignature.szOldReturn);
		}
		else if (CanCall(psKept, psCopy, &psPair->szWhyNot))
		{
			CanSee(psKept, psCopy->psDefinition->szFileName.Text(), psCopy->psDefinition->iLine, psCopy->szScope.Text(), pcGraph, &aszHeaders, &psPair->szWhyNot);
		}
	}
	psPair->szWhyStays.Set(psCopy->szWhyStays);
	if (psPair->szWhyNot.Empty() && psPair->szWhyStays.Empty())
	{
		FindPairStays(psKept, psCopy, pcGraph, psPair);
	}
	aszHeaders.Kill();
	aszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a copy's body is the kept one's but for its locals' names, which
// paszNames is given (the copy's for each of the kept one's), and every
// other name in it is the same thing.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::CompareBodies(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CArrayChars* paszNames, CChars* pszWhyNot)
{
	CIDERefactorUnit*		pcKept;
	CIDERefactorUnit*		pcCopy;
	CIDEDuplicateMatcher	cMatcher;
	CArrayChars				aszAgain;
	const char*				szKept;
	const char*				szCopy;
	int32					i;
	bool					bSame;
	bool					bLiterals;

	pcKept = mcUnits.Get(psKept->psDefinition->szFileName.Text());
	pcCopy = mcUnits.Get(psCopy->psDefinition->szFileName.Text());
	bSame = pcKept && pcCopy && (psKept->iTokens == psCopy->iTokens);
	bLiterals = false;
	if (bSame)
	{
		cMatcher.Init(pcKept, &psKept->aszLocals, false);
		cMatcher.StartNames(paszNames);
		bSame = cMatcher.Match(psKept->iFirst, psKept->iTokens, pcCopy, psCopy->iFirst, &psCopy->aszLocals, paszNames);
		cMatcher.Kill();
		if (!bSame)
		{
			cMatcher.Init(pcKept, &psKept->aszLocals, true);
			aszAgain.Init();
			cMatcher.StartNames(&aszAgain);
			bLiterals = cMatcher.Match(psKept->iFirst, psKept->iTokens, pcCopy, psCopy->iFirst, &psCopy->aszLocals, &aszAgain);
			aszAgain.Kill();
			cMatcher.Kill();
		}
	}
	if (!bSame)
	{
		if (bLiterals)
		{
			AppendLiterals(psKept, psCopy, pszWhyNot);
		}
		else
		{
			pszWhyNot->Append("its body isn't the same as ")->Append(psKept->sSignature.szName)->Append("'s");
		}
		return false;
	}

	for (i = 0; i < psKept->iTokens; i++)
	{
		szKept = psKept->aszSymbols.GetText((size)i);
		szCopy = psCopy->aszSymbols.GetText((size)i);
		if (strcmp(szKept, szCopy) != 0)
		{
			pcKept->AppendTokens(psKept->iFirst + i, psKept->iFirst + i, pszWhyNot);
			pszWhyNot->Append(" is ")->Append((szCopy[0] != '\0') ? szCopy : "something else")->Append(" in it and ")->Append((szKept[0] != '\0') ? szKept : "something else")->Append(" in ")->Append(psKept->sSignature.szName);
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// "its literals differ: 3 and 2 in Sum": the first that does, of two
// bodies the same but for them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::AppendLiterals(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CChars* pszDest)
{
	CIDERefactorUnit*	pcKept;
	CIDERefactorUnit*	pcCopy;
	CChars				szKept;
	CChars				szCopy;
	int32				i;
	char				cKind;
	bool				bFound;

	pcKept = mcUnits.Get(psKept->psDefinition->szFileName.Text());
	pcCopy = mcUnits.Get(psCopy->psDefinition->szFileName.Text());
	bFound = false;
	for (i = 0; (i < psKept->iTokens) && !bFound; i++)
	{
		szKept.Init();
		szCopy.Init();
		pcKept->AppendTokens(psKept->iFirst + i, psKept->iFirst + i, &szKept);
		pcCopy->AppendTokens(psCopy->iFirst + i, psCopy->iFirst + i, &szCopy);
		if (CIDEDuplicateMatcher::IsLiteral(pcKept, psKept->iFirst + i, &cKind) && !szKept.Equals(szCopy))
		{
			pszDest->Append("its literals differ: ")->Append(szCopy)->Append(", and ")->Append(szKept)->Append(" in ")->Append(psKept->sSignature.szName);
			bFound = true;
		}
		szCopy.Kill();
		szKept.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the copy's parameters is given for each of the kept one's: the
// one with its place in the body, or for one the body doesn't name, one
// of its type that is left, its own place's first.  False, and the pair's
// szWhyNot, if there is none or its type is another.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::PairParameters(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CArrayChars* paszNames, SIDEMergePair* psPair)
{
	CArrayInt	aiTaken;
	const char*	szName;
	const char*	szThere;
	size		uiParameters;
	size		uiThere;
	size		uiLocal;
	size		i;
	size		j;
	bool		bSame;

	//A local of one that is a parameter of the other holds nothing yet.
	for (i = 0; i < psKept->aszLocals.NumElements(); i++)
	{
		szThere = paszNames->GetText(i);
		if ((szThere[0] != '\0') && (psKept->aszParameters.Contains(psKept->aszLocals.GetText(i)) != psCopy->aszParameters.Contains(szThere)))
		{
			bSame = psCopy->aszParameters.Contains(szThere);
			psPair->szWhyNot.Append(szThere)->Append(bSame ? " is a parameter of it and " : " is its own variable and ")->Append(psKept->aszLocals.GetText(i));
			psPair->szWhyNot.Append(bSame ? " only a variable of " : " a parameter of ")->Append(psKept->sSignature.szName);
			return false;
		}
	}

	uiParameters = psKept->aszParameters.NumElements();
	uiThere = psCopy->aszParameters.NumElements();
	bSame = (uiParameters == psKept->aszTypes.NumElements()) && (uiThere == psCopy->aszTypes.NumElements());
	if (!bSame)
	{
		psPair->szWhyNot.Append("their parameters can't be read");
		return false;
	}
	aiTaken.Init();
	for (i = 0; i < uiParameters; i++)
	{
		szName = psKept->aszParameters.GetText(i);
		uiLocal = (szName[0] != '\0') ? psKept->aszLocals.GetIndex(szName) : ARRAY_ELEMENT_NOT_FOUND;
		szThere = (uiLocal != ARRAY_ELEMENT_NOT_FOUND) ? paszNames->GetText(uiLocal) : "";
		j = (szThere[0] != '\0') ? psCopy->aszParameters.GetIndex(szThere) : ARRAY_ELEMENT_NOT_FOUND;
		psPair->aiArguments.Add((j != ARRAY_ELEMENT_NOT_FOUND) ? (int)j : -1);
		aiTaken.Add((int)((j != ARRAY_ELEMENT_NOT_FOUND) ? (int)j : -1));
	}
	for (i = 0; (i < uiParameters) && bSame; i++)
	{
		if (psPair->aiArguments.GetValue(i) == -1)
		{
			if ((i < uiThere) && (aiTaken.Find((int)i) == ARRAY_ELEMENT_NOT_FOUND) && psCopy->aszTypes.Get(i)->Equals(psKept->aszTypes.GetText(i)))
			{
				psPair->aiArguments.SetValue(i, (int)i);
			}
			for (j = 0; (j < uiThere) && (psPair->aiArguments.GetValue(i) == -1); j++)
			{
				if ((aiTaken.Find((int)j) == ARRAY_ELEMENT_NOT_FOUND) && psCopy->aszTypes.Get(j)->Equals(psKept->aszTypes.GetText(i)))
				{
					psPair->aiArguments.SetValue(i, (int)j);
				}
			}
			aiTaken.Add(psPair->aiArguments.GetValue(i));
		}
		if (psPair->aiArguments.GetValue(i) == -1)
		{
			psPair->szWhyNot.Append(psKept->sSignature.szName)->Append(" takes ")->Append(psKept->aszTypes.GetText(i))->Append(" too, which it isn't given");
			bSame = false;
		}
		else if (!psCopy->aszTypes.Get((size)psPair->aiArguments.GetValue(i))->Equals(psKept->aszTypes.GetText(i)))
		{
			j = (size)psPair->aiArguments.GetValue(i);
			psPair->szWhyNot.Append(psCopy->aszParameters.GetText(j))->Append(" is ")->Append(psCopy->aszTypes.GetText(j))->Append(", and ")->Append(psKept->aszTypes.GetText(i))->Append(" in ")->Append(psKept->sSignature.szName);
			bSame = false;
		}
	}
	for (i = 0; (i < psPair->aiArguments.NumElements()) && bSame; i++)
	{
		if (psCopy->aszParameters.Get((size)psPair->aiArguments.GetValue(i))->Empty())
		{
			psPair->szWhyNot.Append("one of its parameters has no name to give ")->Append(psKept->sSignature.szName);
			bSame = false;
		}
	}
	aiTaken.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two return the same type: written the same, and its names the
// same things.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::IsSameReturn(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy)
{
	SIDEMergeCopy*		apsBoth[2];
	CArrayIDEFileRanges	asRanges;
	CArrayChars			aaszKeys[2];
	CChars				aszReturn[2];
	SCPPSyntaxRange*	psReturn;
	size				i;
	size				j;
	bool				bSame;

	apsBoth[0] = psKept;
	apsBoth[1] = psCopy;
	for (i = 0; i < 2; i++)
	{
		psReturn = &apsBoth[i]->psDefinition->sReturn;
		asRanges.Init();
		asRanges.Add()->Init(apsBoth[i]->psDefinition->szFileName.Text(), psReturn->iLine, psReturn->iColumn, psReturn->iEndLine, psReturn->iEndColumn);
		aaszKeys[i].Init();
		mpcContent->GetCodeModel()->FindSymbolsUsedIn(&asRanges, &aaszKeys[i]);
		KillIDEFileRanges(&asRanges);
		aszReturn[i].Init(apsBoth[i]->sSignature.szOldReturn);
		aszReturn[i].Replace(" ", "");
		aszReturn[i].Replace("\t", "");
	}
	bSame = aszReturn[0].Equals(aszReturn[1]) && (aaszKeys[0].NumElements() == aaszKeys[1].NumElements());
	for (j = 0; bSame && (j < aaszKeys[0].NumElements()); j++)
	{
		bSame = aaszKeys[1].Contains(aaszKeys[0].GetText(j));
	}
	for (i = 0; i < 2; i++)
	{
		aszReturn[i].Kill();
		aaszKeys[i].Kill();
	}
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a copy's body, as it is a member of its class or of none, may
// call the kept one: an object to call it on, const if it is, and access.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::CanCall(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CChars* pszWhyNot)
{
	bool	bInside;

	if (!psKept->bClass)
	{
		return true;
	}
	bInside = psCopy->bClass && IsClassOrDerived(psCopy->szScope.Text(), psKept->szScope.Text());
	if (!psKept->bStatic && (!bInside || psCopy->bStatic))
	{
		pszWhyNot->Append("it has no ")->Append(psKept->szScope)->Append(" to call ")->Append(psKept->sSignature.szName)->Append(" on");
		return false;
	}
	if (!psKept->bStatic && psCopy->bConst && !psKept->bConst)
	{
		pszWhyNot->Append("it is const and ")->Append(psKept->sSignature.szName)->Append(" isn't");
		return false;
	}
	if ((psKept->iAccess == IDE_ACCESS_PUBLIC) || psKept->szScope.Equals(psCopy->szScope) || (bInside && (psKept->iAccess == IDE_ACCESS_PROTECTED)))
	{
		return true;
	}
	pszWhyNot->Append(psKept->sSignature.szName)->Append(" is ")->Append((psKept->iAccess == IDE_ACCESS_PRIVATE) ? "private" : "protected");
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether code in a file, at a line of it, has the kept one declared, or
// can be given it by the headers paszHeaders is given.  Not a header of a
// library that the file's project uses nothing of.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::CanSee(SIDEMergeCopy* psKept, const char* szFileName, int32 iLine, const char* szInClass, CIncludeGraph* pcGraph, CArrayChars* paszHeaders, CChars* pszWhyNot)
{
	CIDEUsedNames	cNames;
	CArrayChars		aszNames;
	CArrayChars		aszFiles;
	const char*		szKeptFile;
	size			i;
	bool			bSame;

	szKeptFile = psKept->psDefinition->szFileName.Text();
	bSame = StringInsensitiveCompare(szFileName, szKeptFile) == 0;
	cNames.Init(mpcContent->GetCodeModel());
	cNames.AddFunction(psKept->szKey.Text(), szKeptFile);
	aszNames.Init();
	aszFiles.Init();
	if (bSame)
	{
		cNames.FindLater(iLine, szInClass, pcGraph, &aszNames);
	}
	else
	{
		cNames.FindMissing(szFileName, pcGraph, paszHeaders, &aszNames, &aszFiles);
	}
	if (aszNames.NumElements() > 0)
	{
		pszWhyNot->Append(psKept->sSignature.szName);
		if (bSame)
		{
			pszWhyNot->Append(" is declared after it");
		}
		else if (StringInsensitiveCompare(aszFiles.GetText(0), szKeptFile) == 0)
		{
			pszWhyNot->Append(" is ")->Append(FindPathFileName(szKeptFile))->Append("'s own");
		}
		else
		{
			pszWhyNot->Append("'s header, ")->Append(FindPathFileName(aszFiles.GetText(0)))->Append(", #includes ")->Append(FindPathFileName(szFileName));
		}
	}
	for (i = 0; (i < paszHeaders->NumElements()) && pszWhyNot->Empty(); i++)
	{
		if (!IsProjectUsed(szFileName, paszHeaders->GetText(i), pcGraph))
		{
			pszWhyNot->Append(psKept->sSignature.szName)->Append(" is in a library its project doesn't use (")->Append(FindPathFileName(paszHeaders->GetText(i)))->Append(')');
		}
	}
	aszFiles.Kill();
	aszNames.Kill();
	cNames.Kill();
	return pszWhyNot->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's project already #includes something of a header's: a
// library under it isn't made to depend on one over it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::IsProjectUsed(const char* szFileName, const char* szHeader, CIncludeGraph* pcGraph)
{
	CIDECodeModel*	pcModel;
	size			uiProject;
	size			uiHeaders;
	size			i;
	size			j;
	int				iFile;

	pcModel = mpcContent->GetCodeModel();
	uiProject = pcModel->FindProjectOfFile(szFileName);
	uiHeaders = pcModel->FindProjectOfFile(szHeader);
	if (uiProject == uiHeaders)
	{
		return true;
	}
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		if (pcModel->FindProjectOfFile(pcModel->GetProjectFile(i)) != uiProject)
		{
			continue;
		}
		iFile = pcGraph->Get(pcModel->GetProjectFile(i));
		for (j = 0; j < pcGraph->NumIncludes(iFile); j++)
		{
			if (pcModel->FindProjectOfFile(pcGraph->GetFileName(pcGraph->GetInclude(iFile, j))) == uiHeaders)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::IsClassOrDerived(const char* szClass, const char* szOf)
{
	CArrayChars	aszBases;
	bool		bResult;

	if (strcmp(szClass, szOf) == 0)
	{
		return true;
	}
	aszBases.Init();
	mpcContent->GetCodeModel()->FindClassBases(szClass, true, &aszBases);
	bResult = aszBases.Contains(szOf);
	aszBases.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// "Total (Copied.cpp:17)".
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::AppendCopy(SIDEMergeCopy* psCopy, CChars* pszDest)
{
	pszDest->Append(psCopy->sSignature.szName);
	if (psCopy->psDefinition)
	{
		pszDest->Append(" (");
		AppendIDEPlace(psCopy->psDefinition->szFileName.Text(), psCopy->psDefinition->iLine, pszDest);
		pszDest->Append(')');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Why a copy that can be made a call of the kept one can't be deleted:
// each of its callers has to be able to call the kept one instead, as it
// is written, and be sure to get it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::FindPairStays(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CIncludeGraph* pcGraph, SIDEMergePair* psPair)
{
	SIDESignatureCall*	psCall;
	SIDEMergeCall		sChanged;
	CArrayChars			aszHeaders;
	CTextFile			cFile;
	const char*			szText;
	size				uiLength;
	size				i;

	if (psKept->bVirtual)
	{
		psPair->szWhyStays.Append(psKept->sSignature.szName)->Append(" is virtual, so a call of it could run what overrides it");
	}
	else if (psKept->iAccess > psCopy->iAccess)
	{
		psPair->szWhyStays.Append(psKept->sSignature.szName)->Append(" is ")->Append((psKept->iAccess == IDE_ACCESS_PRIVATE) ? "private" : "protected")->Append(" and it isn't");
	}
	else if ((psCopy->sSignature.apsCalls.NumElements() > 0) && HasOverload(psKept, psCopy))
	{
		psPair->szWhyStays.Append("its callers could get another ")->Append(psKept->sSignature.szName)->Append(" instead");
	}
	else if ((psCopy->sSignature.apsCalls.NumElements() > 0) && IsHiddenBelow(psKept))
	{
		psPair->szWhyStays.Append("a class derived from ")->Append(psKept->szScope)->Append(" has another ")->Append(psKept->sSignature.szOldName);
	}
	for (i = 0; (i < psCopy->sSignature.apsCalls.NumElements()) && psPair->szWhyStays.Empty(); i++)
	{
		psCall = psCopy->sSignature.apsCalls.GetPtr(i);
		aszHeaders.Init();
		cFile.Init();
		sChanged.Init();
		if (!mpcContent->GetDocuments()->GetFileText(psCall->szFileName.Text(), &cFile, &szText, &uiLength))
		{
			psPair->szWhyStays.Append(FindPathFileName(psCall->szFileName.Text()))->Append(" can't be read");
		}
		else if (CanSee(psKept, psCall->szFileName.Text(), psCall->iLine, psKept->bClass ? psKept->szScope.Text() : "", pcGraph, &aszHeaders, &psPair->szWhyStays))
		{
			ChangeCall(psKept, psCopy, psPair, psCall, szText, &sChanged, &psPair->szWhyStays);
		}
		if (!psPair->szWhyStays.Empty())
		{
			psPair->szWhyStays.Append(", for the call at ");
			AppendIDEPlace(psCall->szFileName.Text(), psCall->iLine, &psPair->szWhyStays);
		}
		sChanged.Kill();
		cFile.Kill();
		aszHeaders.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the kept one has an overload, other than the copy, that takes as
// many arguments: a call of the copy whose arguments are converted could
// choose it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::HasOverload(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy)
{
	CArrayChars	aszTypes;
	const char*	szKey;
	size		uiOpen;
	size		uiClose;
	size		i;
	bool		bFound;

	bFound = false;
	for (i = 0; (i < psKept->sSignature.aszOverloads.NumElements()) && !bFound; i++)
	{
		szKey = psKept->sSignature.aszOverloads.GetText(i);
		if (!psKept->szKey.Equals(szKey) && !psCopy->szKey.Equals(szKey))
		{
			aszTypes.Init();
			CAnalysis::FindFunctionName(szKey, &uiOpen);
			uiClose = CAnalysis::FindParametersClose(szKey, uiOpen);
			if (uiClose > uiOpen + 1)
			{
				SplitSourceTopLevel(&szKey[uiOpen + 1], uiClose - uiOpen - 1, true, &aszTypes);
			}
			bFound = aszTypes.NumElements() == psKept->aszTypes.NumElements();
			aszTypes.Kill();
		}
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class derived from the kept one's has a member of its name,
// which a call on an object of that class would get.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::IsHiddenBelow(SIDEMergeCopy* psKept)
{
	CArrayChars	aszDerived;
	size		i;
	bool		bFound;

	bFound = false;
	aszDerived.Init();
	if (psKept->bClass)
	{
		mpcContent->GetCodeModel()->FindClassDerived(psKept->szScope.Text(), true, &aszDerived);
	}
	for (i = 0; (i < aszDerived.NumElements()) && !bFound; i++)
	{
		bFound = IsNamedIn(aszDerived.GetText(i), psKept->sSignature.szOldName.Text());
	}
	aszDerived.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class (or namespace) declares something of a name itself.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::IsNamedIn(const char* szScope, const char* szName)
{
	SIDEScopeQuery			sQuery;
	CArrayChars				aszScopes;
	CArrayIDEScopeSymbols	asSymbols;
	bool					bFound;

	aszScopes.Init();
	aszScopes.Add(szScope);
	sQuery.Init(&aszScopes);
	sQuery.szName = szName;
	sQuery.uiNameLength = strlen(szName);
	asSymbols.Init();
	mpcContent->GetCodeModel()->FindScopeSymbols(&sQuery, &asSymbols);
	bFound = asSymbols.NumElements() > 0;
	KillIDEScopeSymbols(&asSymbols);
	aszScopes.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The kept one's name as the copy's body writes it: with its scope where
// the copy is in another, or where it is virtual (the body the copy had is
// the kept one's own, not what overrides it).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::AppendKeptName(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CChars* pszDest)
{
	CArrayChars	aszScopes;
	size		i;
	bool		bHidden;

	bHidden = psCopy->aszParameters.Contains(psKept->sSignature.szOldName.Text());
	if (psKept->szScope.Equals(psCopy->szScope) && !psKept->bVirtual && !bHidden)
	{
		pszDest->Append(psKept->sSignature.szOldName);
		return;
	}
	if (!psKept->szScope.Empty())
	{
		pszDest->Append(psKept->sSignature.szName);
		return;
	}
	aszScopes.Init();
	if (psCopy->bClass)
	{
		aszScopes.Add(psCopy->szScope.Text());
		mpcContent->GetCodeModel()->FindClassBases(psCopy->szScope.Text(), true, &aszScopes);
	}
	for (i = 0; (i < aszScopes.NumElements()) && !bHidden; i++)
	{
		bHidden = IsNamedIn(aszScopes.GetText(i), psKept->sSignature.szOldName.Text());
	}
	aszScopes.Kill();
	pszDest->Append(bHidden ? "::" : "")->Append(psKept->sSignature.szOldName);
}


//////////////////////////////////////////////////////////////////////////
//
// What a call of the copy becomes: the kept one's name for the copy's, and
// its arguments in the kept one's order.  False, and why, if it can't be
// one: it is called on an object and the kept one is another class's or
// none's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::ChangeCall(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, SIDEMergePair* psPair, SIDESignatureCall* psCall, const char* szText, SIDEMergeCall* psDest, CChars* pszWhyNot)
{
	CIDERefactorUnit*	pcUnit;
	SCPPSyntaxRange		sRange;
	int32				iFirst;
	int32				iLast;

	psDest->uiStart = FindIDETextOffset(szText, psCall->iLine, psCall->iColumn);
	psDest->uiEnd = psDest->uiStart + psCopy->sSignature.szOldName.Length();
	psDest->szName.Set(psKept->sSignature.szOldName);
	if (!psKept->szScope.Equals(psCopy->szScope) && (psKept->bStatic || !psKept->bClass))
	{
		pcUnit = mcUnits.Get(psCall->szFileName.Text());
		iLast = pcUnit ? pcUnit->FindTokenAt(psCall->iLine, psCall->iColumn) : -1;
		for (iFirst = iLast; (iFirst > 0) && pcUnit->IsToken(iFirst - 1, "::");)
		{
			iFirst--;
			iFirst -= pcUnit->GetTokeniser()->Get((size)(iFirst - 1))->IsIdentifier() ? 1 : 0;
		}
		if ((iFirst <= 0) || pcUnit->IsToken(iFirst - 1, ".") || pcUnit->IsToken(iFirst - 1, "->") || pcUnit->IsToken(iFirst, "::") || !pcUnit->GetTokensRange(iFirst, iLast, &sRange))
		{
			pszWhyNot->Append("it is called on an object, and ")->Append(psKept->sSignature.szName)->Append(" can't be");
			return false;
		}
		FindIDERangeOffsets(szText, &sRange, &psDest->uiStart, &psDest->uiEnd);
		psDest->szName.Set(psKept->sSignature.szName);
	}
	return ChangeArguments(psKept, psCopy, psPair, psCall, szText, psDest, pszWhyNot);
}


//////////////////////////////////////////////////////////////////////////
//
// A call's arguments in the kept one's order.  One the call leaves out for
// its default value is written, unless the kept one has the same default in
// the same place.  Refused: an argument the kept one isn't given that does
// something, and a call written inside another whose arguments move.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::ChangeArguments(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, SIDEMergePair* psPair, SIDESignatureCall* psCall, const char* szText, SIDEMergeCall* psDest, CChars* pszWhyNot)
{
	CArrayChars			aszArguments;
	CArrayInt			aiDefaults;
	SIDESignatureCall*	psOther;
	CChars				szArgument;
	size				uiGiven;
	size				uiLast;
	size				uiStart;
	size				uiEnd;
	size				uiAt;
	size				i;
	size				j;

	uiGiven = psCall->asArguments.NumElements();
	for (i = 0; i < uiGiven; i++)
	{
		if ((psPair->aiArguments.Find((int)i) == ARRAY_ELEMENT_NOT_FOUND) && (psCall->aiEffects.GetValue(i) != 0))
		{
			pszWhyNot->Append("an argument that ")->Append(psKept->sSignature.szName)->Append(" isn't given does something");
			return false;
		}
	}

	aszArguments.Init();
	aiDefaults.Init();
	psDest->bArguments = false;
	for (i = 0; (i < psPair->aiArguments.NumElements()) && pszWhyNot->Empty(); i++)
	{
		j = (size)psPair->aiArguments.GetValue(i);
		szArgument.Init();
		if (j < uiGiven)
		{
			AppendIDERangeText(szText, psCall->asArguments.Get(j), &szArgument);
		}
		else if (j < psCopy->sSignature.aszOldDefaults.NumElements())
		{
			szArgument.Append(psCopy->sSignature.aszOldDefaults.GetText(j));
		}
		if (szArgument.Empty())
		{
			pszWhyNot->Append("its arguments can't be read");
		}
		aszArguments.Add(szArgument.Text());
		aiDefaults.Add((j < uiGiven) ? 0 : 1);
		psDest->bArguments |= (j != i);
		szArgument.Kill();
	}
	uiLast = aszArguments.NumElements();
	while ((uiLast > 0) && (aiDefaults.GetValue(uiLast - 1) != 0) && (uiLast <= psKept->sSignature.aszOldDefaults.NumElements()) && aszArguments.Get(uiLast - 1)->Equals(psKept->sSignature.aszOldDefaults.GetText(uiLast - 1)))
	{
		uiLast--;
	}
	psDest->bArguments |= (uiLast != uiGiven);
	for (i = 0; i < uiLast; i++)
	{
		psDest->szArguments.Append((i > 0) ? ", " : "")->Append(aszArguments.GetText(i));
	}
	FindIDERangeOffsets(szText, &psCall->sArguments, &psDest->uiArguments, &psDest->uiArgumentsEnd);
	for (i = 0; (i < psCopy->sSignature.apsCalls.NumElements()) && psDest->bArguments && pszWhyNot->Empty(); i++)
	{
		psOther = psCopy->sSignature.apsCalls.GetPtr(i);
		if ((psOther != psCall) && psOther->szFileName.Equals(psCall->szFileName))
		{
			FindIDERangeOffsets(szText, &psOther->sArguments, &uiStart, &uiEnd);
			uiAt = FindIDETextOffset(szText, psOther->iLine, psOther->iColumn);
			if (((uiAt >= psDest->uiArguments) && (uiAt < psDest->uiArgumentsEnd)) || ((psDest->uiStart >= uiStart) && (psDest->uiStart < uiEnd)))
			{
				pszWhyNot->Append("its calls are in one another's arguments, whose order changes");
			}
		}
	}
	aiDefaults.Kill();
	aszArguments.Kill();
	return pszWhyNot->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// What becomes of a copy: "kept", "deleted, 2 calls changed", "made a
// call: it is virtual", or "left: its literals differ...".
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::AppendPlan(SIDEMerging* psMerging, size uiCopy, CChars* pszDest)
{
	SIDEMergePair*	psPair;

	psPair = psMerging->GetPair(psMerging->uiKept, uiCopy);
	if (uiCopy == psMerging->uiKept)
	{
		pszDest->Append("kept");
	}
	else if (!psPair->szWhyNot.Empty())
	{
		pszDest->Append("left: ")->Append(psPair->szWhyNot);
	}
	else if (psPair->szWhyStays.Empty())
	{
		AppendIDECount(pszDest->Append("deleted, "), psMerging->apsCopies.GetPtr(uiCopy)->sSignature.apsCalls.NumElements(), " call changed", " calls changed");
	}
	else
	{
		pszDest->Append("made a call: ")->Append(psPair->szWhyStays);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What FindMerging found, as a script prints it.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEMergeDuplicates::PrintMerging(SIDEMerging* psMerging, CChars* pszDest)
{
	size	i;

	pszDest->Append("Merge Duplicates:");
	if (!psMerging->bPossible)
	{
		pszDest->Append(" can't be: ")->Append(psMerging->szWhyNot)->Append(".\n");
	}
	else
	{
		AppendIDECount(pszDest->Append(' '), psMerging->apsCopies.NumElements(), " copy\n", " copies\n");
	}
	for (i = 0; psMerging->bPossible && (i < psMerging->apsCopies.NumElements()); i++)
	{
		pszDest->Append("  ");
		AppendCopy(psMerging->apsCopies.GetPtr(i), pszDest);
		pszDest->Append(": ");
		AppendPlan(psMerging, i, pszDest);
		pszDest->Append('\n');
	}
	return pszDest->Text();
}

