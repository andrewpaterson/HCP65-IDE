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
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/CharHelper.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IndexLib/SourceText.h"
#include "IndexLib/WorkspaceIncludes.h"
#include "InspectionLib/Analysis.h"
#include "InspectionLib/DuplicatedCode.h"
#include "IDEContent.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "IDEDuplicateMatcher.h"
#include "IDEIncludes.h"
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
	aszUsed.Init();
	asLiterals.Init();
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
	KillRecords(&asLiterals);
	aszUsed.Kill();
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
	asLiterals.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMergePair::Kill(void)
{
	KillRecords(&asLiterals);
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
	mcChecked.Init(pcContent, true);
	mpDialog = NULL;
	mpKept = NULL;
	mpCopies = NULL;
	mpLiterals = NULL;
	mpError = NULL;
	mpsShown = NULL;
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
	U_Unknown(CIDERefactorUnits, mcChecked);
	M_Pointer(mpDialog);
	M_Pointer(mpKept);
	M_Pointer(mpCopies);
	M_Pointer(mpLiterals);
	M_Pointer(mpError);
	U_Unknown(SIDEMerging*, mpsShown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::Free(void)
{
	mcChecked.Kill();
	mcUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The functions with these keys compared, each with each, and the one to
// keep chosen.  One the index no longer has is left out.  Copies whose
// literals differ can be merged with bLiterals.  False, with nothing found,
// if fewer than two are left.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::FindMerging(CArrayChars* paszKeys, SIDEMerging* psDest, bool bLiterals)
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
				ComparePair(psDest->apsCopies.GetPtr(i), psDest->apsCopies.GetPtr(j), &cGraph, bLiterals, psPair);
			}
		}
	}
	cGraph.Kill();
	mcChecked.Clear();
	mcUnits.Clear();
	ChooseLiterals(psDest);
	ChooseKept(psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters each copy would be given in place of its literals if it
// were the one kept.  A copy it would take too many of them for isn't merged
// into it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::ChooseLiterals(SIDEMerging* psMerging)
{
	CArrayIDELiteralCopies	apasCopies;
	CArrayInt				aiLeft;
	SIDEMergeCopy*			psKept;
	size					i;
	size					j;

	for (i = 0; i < psMerging->apsCopies.NumElements(); i++)
	{
		psKept = psMerging->apsCopies.GetPtr(i);
		apasCopies.Init();
		aiLeft.Init();
		for (j = 0; j < psMerging->apsCopies.NumElements(); j++)
		{
			apasCopies.Add(&psMerging->GetPair(i, j)->asLiterals);
		}
		ChooseIDELiteralParameters(&apasCopies, &psKept->aszUsed, &psKept->asLiterals, &aiLeft);
		for (j = 0; j < aiLeft.NumElements(); j++)
		{
			if (aiLeft.GetValue(j) > 0)
			{
				psMerging->GetPair(i, j)->szWhyNot.Append("with its literals ")->Append(psKept->sSignature.szName)->Append(" would take ")->Append((int32)aiLeft.GetValue(j))->Append(" more parameters");
			}
		}
		aiLeft.Kill();
		apasCopies.Kill();
	}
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
	FindCPPFunctionLocals(pcUnit->GetTokeniser(), pcFunction, &psCopy->aszLocals);
	psCopy->aszUsed.Copy(&psCopy->aszLocals);
	cMatcher.Init(pcUnit, &psCopy->aszLocals, false);
	for (i = 0; i < psCopy->iTokens; i++)
	{
		if (pcUnit->IsToken(psCopy->iFirst + i, "static") || pcUnit->IsToken(psCopy->iFirst + i, "thread_local"))
		{
			psCopy->szWhyNot.Set("it has a static variable, which each copy has one of");
		}
		if (pcUnit->GetTokeniser()->Get((size)(psCopy->iFirst + i))->IsIdentifier())
		{
			szKey.Init();
			pcUnit->AppendTokens(psCopy->iFirst + i, psCopy->iFirst + i, &szKey);
			psCopy->aszUsed.AddIfUnique(szKey.Text());
			szKey.Kill();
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
void CIDEMergeDuplicates::ComparePair(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CIncludeGraph* pcGraph, bool bLiterals, SIDEMergePair* psPair)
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
	if (CompareBodies(psKept, psCopy, &aszNames, bLiterals, psPair) && PairParameters(psKept, psCopy, &aszNames, psPair))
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
	if (!psPair->szWhyNot.Empty())
	{
		//Its literals are no reason for a parameter of the kept one.
		KillRecords(&psPair->asLiterals);
		psPair->asLiterals.Init();
	}
	aszHeaders.Kill();
	aszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a copy's body is the kept one's but for its locals' names, which
// paszNames is given (the copy's for each of the kept one's), and its
// literals, where they can be parameters (CompareLiterals), and every other
// name in it is the same thing.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::CompareBodies(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CArrayChars* paszNames, bool bLiterals, SIDEMergePair* psPair)
{
	CIDERefactorUnit*		pcKept;
	CIDERefactorUnit*		pcCopy;
	CIDEDuplicateMatcher	cMatcher;
	CChars*					pszWhyNot;
	const char*				szKept;
	const char*				szCopy;
	int32					i;
	bool					bSame;

	pszWhyNot = &psPair->szWhyNot;
	pcKept = mcUnits.Get(psKept->psDefinition->szFileName.Text());
	pcCopy = mcUnits.Get(psCopy->psDefinition->szFileName.Text());
	bSame = pcKept && pcCopy && (psKept->iTokens == psCopy->iTokens);
	if (bSame)
	{
		cMatcher.Init(pcKept, &psKept->aszLocals, true);
		cMatcher.StartNames(paszNames);
		bSame = cMatcher.Match(psKept->iFirst, psKept->iTokens, pcCopy, psCopy->iFirst, &psCopy->aszLocals, paszNames);
		cMatcher.Kill();
	}
	if (!bSame)
	{
		pszWhyNot->Append("its body isn't the same as ")->Append(psKept->sSignature.szName)->Append("'s");
		return false;
	}

	for (i = 0; i < psKept->iTokens; i++)
	{
		szKept = psKept->aszSymbols.GetText((size)i);
		szCopy = psCopy->aszSymbols.GetText((size)i);
		if (StringCompare(szKept, szCopy) != 0)
		{
			pcKept->AppendTokens(psKept->iFirst + i, psKept->iFirst + i, pszWhyNot);
			pszWhyNot->Append(" is ")->Append((szCopy[0] != '\0') ? szCopy : "something else")->Append(" in it and ")->Append((szKept[0] != '\0') ? szKept : "something else")->Append(" in ")->Append(psKept->sSignature.szName);
			return false;
		}
	}
	return CompareLiterals(psKept, psCopy, bLiterals, psPair);
}


//////////////////////////////////////////////////////////////////////////
//
// The literals that differ between two bodies the same but for them, which
// the pair is given.  False, and its szWhyNot, if the kept one can't take a
// parameter in place of them, or (bLiterals false) isn't to.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::CompareLiterals(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, bool bLiterals, SIDEMergePair* psPair)
{
	CIDERefactorUnit*	pcKept;
	CIDERefactorUnit*	pcCopy;
	CChars				szDiffer;
	CChars				szCannot;
	size				i;

	szDiffer.Init();
	AppendLiterals(psKept, psCopy, &szDiffer);
	if (szDiffer.Empty())
	{
		szDiffer.Kill();
		return true;
	}

	szCannot.Init();
	if (!bLiterals)
	{
		szCannot.Append("a parameter for them needs a name, which its fix from the finding asks for");
	}
	else if (!psKept->szWhyStays.Empty())
	{
		szCannot.Append(psKept->sSignature.szName)->Append(" can't be given a parameter for them: ")->Append(psKept->szWhyStays);
	}
	for (i = 0; (i < psKept->sSignature.aszOldDefaults.NumElements()) && szCannot.Empty(); i++)
	{
		if (!psKept->sSignature.aszOldDefaults.Get(i)->Empty())
		{
			szCannot.Append(psKept->sSignature.szName)->Append(" can't be given a parameter for them after one with a default value");
		}
	}
	for (i = 1; (i <= DUPLICATED_CODE_MAXIMUM_LITERALS) && szCannot.Empty(); i++)
	{
		if (HasOverload(psKept, psCopy, i))
		{
			szCannot.Append("with a parameter for them ")->Append(psKept->sSignature.szName)->Append(" could be taken for another function of its name");
		}
	}
	if (!szCannot.Empty())
	{
		psPair->szWhyNot.Append(szDiffer)->Append("; ")->Append(szCannot);
	}
	else
	{
		pcKept = mcChecked.Get(psKept->psDefinition->szFileName.Text());
		pcCopy = mcChecked.Get(psCopy->psDefinition->szFileName.Text());
		if (pcKept && pcCopy)
		{
			FindIDELiteralDifferences(mpcContent, pcKept, psKept->iFirst, psKept->iTokens, pcCopy, psCopy->iFirst, &psPair->asLiterals, &psPair->szWhyNot);
		}
		else
		{
			psPair->szWhyNot.Append(szDiffer)->Append("; their types can't be worked out");
		}
	}
	szCannot.Kill();
	szDiffer.Kill();
	return psPair->szWhyNot.Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// "its literals differ: 3, and 2 in Sum": the first that does, of two
// bodies the same but for them; nothing if none does.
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
	bInside = psCopy->bClass && mpcContent->GetCodeModel()->IsClassOrDerived(psCopy->szScope.Text(), psKept->szScope.Text());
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
// Makes the copies chosen one with the kept function (SIDEMerging::
// IsMerged): those that can be are deleted and their callers changed, the
// rest call it.  Every file is compiled as it would be first; if one
// wouldn't, all of them are made calls, and if that wouldn't either,
// nothing is changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::Merge(SIDEMerging* psMerging, CChars* pszStatus)
{
	CIDEFileEdits	cFiles;
	CChars			szWhyNot;
	const char*		szProblem;
	size			uiMerged;
	size			uiDeleted;
	size			i;
	bool			bResult;

	uiMerged = 0;
	for (i = 0; i < psMerging->apsCopies.NumElements(); i++)
	{
		uiMerged += psMerging->IsMerged(i) ? 1 : 0;
	}
	if (uiMerged == 0)
	{
		mpcContent->ShowStatus("No copy is ticked that can be merged: nothing was changed.", pszStatus);
		return false;
	}
	FindNeeded(psMerging);
	szProblem = GetIDELiteralNameProblem(&psMerging->GetKept()->asLiterals, &psMerging->GetKept()->aszUsed);
	if (szProblem)
	{
		mpcContent->ShowStatus(szProblem, pszStatus);
		return false;
	}

	szWhyNot.Init();
	do
	{
		uiDeleted = 0;
		for (i = 0; i < psMerging->apsCopies.NumElements(); i++)
		{
			uiDeleted += psMerging->IsDeleted(i) ? 1 : 0;
		}
		szWhyNot.Clear();
		cFiles.Init(mpcContent);
		bResult = MakeEdits(psMerging, &cFiles, &szWhyNot);
		if (bResult && cFiles.HasOverlap())
		{
			szWhyNot.Set(IDE_EDITS_OVERLAP);
			bResult = false;
		}
		if (bResult && (cFiles.CountNewErrors() > 0))
		{
			szWhyNot.Set("the code wouldn't compile");
			bResult = false;
		}
		if (bResult)
		{
			bResult = cFiles.Apply();
		}
		cFiles.Kill();
		for (i = 0; !bResult && (i < psMerging->apsCopies.NumElements()); i++)
		{
			if (psMerging->IsDeleted(i))
			{
				psMerging->GetPair(psMerging->uiKept, i)->szWhyStays.Append("its callers couldn't be changed: ")->Append(szWhyNot);
			}
		}
	}
	while (!bResult && (uiDeleted > 0));
	mcUnits.Clear();

	if (bResult)
	{
		mpcContent->GetBuilding()->GetFixes()->ForgetMerged(psMerging);
		ShowMergedStatus(psMerging, pszStatus);
	}
	else
	{
		mpcContent->ShowCannot("merge the copies of ", psMerging->GetKept()->sSignature.szName.Text(), szWhyNot.Text(), pszStatus);
	}
	szWhyNot.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The kept one's new parameters, each merged copy's edits, and the
// #includes of the kept one's header they need.  False, and why, if a
// declaration can't be changed or taken out.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::MakeEdits(SIDEMerging* psMerging, CIDEFileEdits* pcFiles, CChars* pszWhyNot)
{
	SIDEMergeCopy*	psCopy;
	CArrayChars		aszFiles;
	size			i;
	bool			bResult;

	aszFiles.Init();
	bResult = AddLiterals(psMerging, pcFiles, pszWhyNot);
	for (i = 0; (i < psMerging->apsCopies.NumElements()) && bResult; i++)
	{
		psCopy = psMerging->apsCopies.GetPtr(i);
		if (psMerging->IsDeleted(i))
		{
			bResult = TakeOutCopy(psCopy, pcFiles, pszWhyNot);
			ChangeCalls(psMerging, i, pcFiles, &aszFiles, pszWhyNot);
			bResult = bResult && pszWhyNot->Empty();
		}
		else if (psMerging->IsMerged(i))
		{
			MakeBodyCall(psMerging, i, pcFiles);
			aszFiles.AddIfUnique(psCopy->psDefinition->szFileName.Text());
		}
	}
	bResult = bResult && AddHeaders(psMerging->GetKept(), pcFiles, &aszFiles, pszWhyNot);
	aszFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the kept one's new parameters the copies that are merged need.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::FindNeeded(SIDEMerging* psMerging)
{
	CArrayInt	aiMerged;
	size		i;

	aiMerged.Init();
	for (i = 0; i < psMerging->apsCopies.NumElements(); i++)
	{
		if (psMerging->IsMerged(i))
		{
			aiMerged.Add((int)i);
		}
	}
	FindIDELiteralsNeeded(&psMerging->GetKept()->asLiterals, &aiMerged);
	aiMerged.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The kept one given a parameter in place of each literal that differs: in
// every declaration of it, in its body, and what it had there in each call of
// it that is left.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::AddLiterals(SIDEMerging* psMerging, CIDEFileEdits* pcFiles, CChars* pszWhyNot)
{
	SIDEMergeCopy*		psKept;
	SIDESignatureSite*	psSite;
	SIDESignatureCall*	psCall;
	const char*			szText;
	CChars				szAdded;
	size				uiStart;
	size				uiEnd;
	size				i;
	bool				bNone;

	psKept = psMerging->GetKept();
	szAdded.Init();
	if (AppendIDELiteralDeclarations(&psKept->asLiterals, true, &szAdded) == 0)
	{
		szAdded.Kill();
		return true;
	}
	szAdded.Kill();

	for (i = 0; (i < psKept->sSignature.apsSites.NumElements()) && pszWhyNot->Empty(); i++)
	{
		psSite = psKept->sSignature.apsSites.GetPtr(i);
		szText = pcFiles->GetText(psSite->szFileName.Text());
		if (!szText)
		{
			pszWhyNot->Append(FindPathFileName(psSite->szFileName.Text()))->Append(" can't be opened");
			continue;
		}
		FindIDERangeOffsets(szText, &psSite->sParameters, &uiStart, &uiEnd);
		for (; (uiEnd > uiStart) && IsWhitespace(szText[uiEnd - 1]); uiEnd--);
		bNone = psKept->aszTypes.NumElements() == 0;
		szAdded.Init();
		AppendIDELiteralDeclarations(&psKept->asLiterals, bNone, &szAdded);
		pcFiles->GetEdits(psSite->szFileName.Text())->Replace(bNone ? uiStart : uiEnd, uiEnd, szAdded.Text());
		szAdded.Kill();
	}
	szText = pcFiles->GetText(psKept->psDefinition->szFileName.Text());
	if (szText && pszWhyNot->Empty())
	{
		ReplaceIDELiterals(&psKept->asLiterals, szText, pcFiles->GetEdits(psKept->psDefinition->szFileName.Text()));
	}
	for (i = 0; (i < psKept->sSignature.apsCalls.NumElements()) && pszWhyNot->Empty(); i++)
	{
		psCall = psKept->sSignature.apsCalls.GetPtr(i);
		szText = pcFiles->GetText(psCall->szFileName.Text());
		if (!szText)
		{
			pszWhyNot->Append(FindPathFileName(psCall->szFileName.Text()))->Append(" can't be opened");
		}
		else if (!IsInMergedBody(psMerging, psCall))
		{
			InsertLiterals(psKept, MAX_SIZE, psCall, szText, pcFiles->GetEdits(psCall->szFileName.Text()));
		}
	}
	return pszWhyNot->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// A call given the kept one's new parameters' values after its other
// arguments: a copy's, or the kept one's own (uiCopy MAX_SIZE).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::InsertLiterals(SIDEMergeCopy* psKept, size uiCopy, SIDESignatureCall* psCall, const char* szText, CIDETextEdits* pcEdits)
{
	CChars	szAdded;
	size	uiStart;
	size	uiEnd;

	szAdded.Init();
	if (AppendIDELiteralArguments(&psKept->asLiterals, uiCopy, psCall->asArguments.NumElements() == 0, &szAdded) > 0)
	{
		FindIDERangeOffsets(szText, &psCall->sArguments, &uiStart, &uiEnd);
		for (; (uiEnd > uiStart) && IsWhitespace(szText[uiEnd - 1]); uiEnd--);
		pcEdits->Insert(uiEnd, szAdded.Text());
	}
	szAdded.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every declaration of a copy, and its definition, taken out as Safe Delete
// takes them out: with the comment lines above each, or one of several in a
// declaration with its comma.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::TakeOutCopy(SIDEMergeCopy* psCopy, CIDEFileEdits* pcFiles, CChars* pszWhyNot)
{
	SIDESignatureSite*	psSite;
	SIDELocation		sLocation;
	SIDEFileRange		sRange;
	const char*			szText;
	const char*			szWhyNot;
	size				uiStart;
	size				uiEnd;
	size				i;
	bool				bStatement;
	bool				bForward;

	for (i = 0; (i < psCopy->sSignature.apsSites.NumElements()) && pszWhyNot->Empty(); i++)
	{
		psSite = psCopy->sSignature.apsSites.GetPtr(i);
		szText = pcFiles->GetText(psSite->szFileName.Text());
		sLocation.Init(psSite->szFileName.Text());
		sLocation.iLine = psSite->iLine;
		sLocation.iColumn = psSite->iColumn;
		if (!szText)
		{
			pszWhyNot->Append(FindPathFileName(psSite->szFileName.Text()))->Append(" can't be opened");
		}
		else if (!FindIDEDeclarationRange(mcUnits.Get(psSite->szFileName.Text()), &sLocation, &sRange, &bStatement, &bForward, &szWhyNot))
		{
			pszWhyNot->Append(szWhyNot);
		}
		else
		{
			uiStart = FindIDETextOffset(szText, sRange.iLine, sRange.iColumn);
			uiEnd = FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn);
			ExtendIDEDeletion(szText, &uiStart, &uiEnd, bStatement);
			pcFiles->GetEdits(psSite->szFileName.Text())->Replace(uiStart, uiEnd, "");
			sRange.Kill();
		}
		sLocation.Kill();
	}
	return pszWhyNot->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// Every call of a deleted copy made one of the kept function; one in a
// body that goes itself, or becomes a call, is left to that.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::ChangeCalls(SIDEMerging* psMerging, size uiCopy, CIDEFileEdits* pcFiles, CArrayChars* paszFiles, CChars* pszWhyNot)
{
	SIDEMergeCopy*		psCopy;
	SIDESignatureCall*	psCall;
	SIDEMergeCall		sChanged;
	CIDETextEdits*		pcEdits;
	const char*			szText;
	size				i;

	psCopy = psMerging->apsCopies.GetPtr(uiCopy);
	for (i = 0; (i < psCopy->sSignature.apsCalls.NumElements()) && pszWhyNot->Empty(); i++)
	{
		psCall = psCopy->sSignature.apsCalls.GetPtr(i);
		if (IsInMergedBody(psMerging, psCall))
		{
			continue;
		}
		szText = pcFiles->GetText(psCall->szFileName.Text());
		sChanged.Init();
		if (!szText)
		{
			pszWhyNot->Append(FindPathFileName(psCall->szFileName.Text()))->Append(" can't be opened");
		}
		else if (ChangeCall(psMerging->GetKept(), psCopy, psMerging->GetPair(psMerging->uiKept, uiCopy), psCall, szText, &sChanged, pszWhyNot))
		{
			pcEdits = pcFiles->GetEdits(psCall->szFileName.Text());
			pcEdits->Replace(sChanged.uiStart, sChanged.uiEnd, sChanged.szName.Text());
			if (!sChanged.bArguments)
			{
				InsertLiterals(psMerging->GetKept(), uiCopy, psCall, szText, pcEdits);
			}
			else
			{
				AppendIDELiteralArguments(&psMerging->GetKept()->asLiterals, uiCopy, sChanged.szArguments.Empty(), &sChanged.szArguments);
				pcEdits->Replace(sChanged.uiArguments, sChanged.uiArgumentsEnd, sChanged.szArguments.Text());
			}
			paszFiles->AddIfUnique(psCall->szFileName.Text());
		}
		sChanged.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call is in the body of a copy that is merged.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::IsInMergedBody(SIDEMerging* psMerging, SIDESignatureCall* psCall)
{
	SIDESignatureSite*	psSite;
	SIDEFileRange		sBody;
	size				i;
	bool				bIn;

	bIn = false;
	for (i = 0; (i < psMerging->apsCopies.NumElements()) && !bIn; i++)
	{
		if (psMerging->IsMerged(i))
		{
			psSite = psMerging->apsCopies.GetPtr(i)->psDefinition;
			sBody.Init(psSite->szFileName.Text(), psSite->sBody.iLine, psSite->sBody.iColumn, psSite->sBody.iEndLine, psSite->sBody.iEndColumn);
			bIn = sBody.Has(psCall->szFileName.Text(), psCall->iLine, psCall->iColumn);
			sBody.Kill();
		}
	}
	return bIn;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy's body made a call of the kept function, returned if it returns
// anything: on a line of its own, unless the body was all on one line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::MakeBodyCall(SIDEMerging* psMerging, size uiCopy, CIDEFileEdits* pcFiles)
{
	SIDEMergeCopy*		psKept;
	SIDEMergeCopy*		psCopy;
	SIDEMergePair*		psPair;
	SCPPSyntaxRange*	psBody;
	const char*			szText;
	CChars				szBody;
	CChars				szIndent;
	size				uiStart;
	size				uiEnd;
	size				uiLine;
	size				i;
	bool				bLines;

	psKept = psMerging->GetKept();
	psCopy = psMerging->apsCopies.GetPtr(uiCopy);
	psPair = psMerging->GetPair(psMerging->uiKept, uiCopy);
	psBody = &psCopy->psDefinition->sBody;
	szText = pcFiles->GetText(psCopy->psDefinition->szFileName.Text());
	if (!szText)
	{
		return;
	}
	FindIDERangeOffsets(szText, psBody, &uiStart, &uiEnd);
	bLines = psBody->iLine != psBody->iEndLine;
	szIndent.Init();
	uiLine = FindIDETextOffset(szText, psBody->iEndLine, 0);
	szIndent.AppendSubString(szText, uiLine, SkipSourceBlanks(szText, uiLine));

	szBody.Init(bLines ? "{\n" : "{ ");
	if (bLines)
	{
		szBody.Append(szIndent)->Append('\t');
	}
	szBody.Append(psKept->sSignature.szOldReturn.Equals("void") ? "" : "return ");
	AppendKeptName(psKept, psCopy, &szBody);
	szBody.Append('(');
	for (i = 0; i < psPair->aiArguments.NumElements(); i++)
	{
		szBody.Append((i > 0) ? ", " : "")->Append(psCopy->aszParameters.GetText((size)psPair->aiArguments.GetValue(i)));
	}
	AppendIDELiteralArguments(&psKept->asLiterals, uiCopy, psPair->aiArguments.NumElements() == 0, &szBody);
	szBody.Append(bLines ? ");\n" : "); }");
	if (bLines)
	{
		szBody.Append(szIndent)->Append('}');
	}
	pcFiles->GetEdits(psCopy->psDefinition->szFileName.Text())->Replace(uiStart, uiEnd, szBody.Text());
	szIndent.Kill();
	szBody.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The files that now call the kept function given its header, those that
// don't have it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::AddHeaders(SIDEMergeCopy* psKept, CIDEFileEdits* pcFiles, CArrayChars* paszFiles, CChars* pszWhyNot)
{
	CIncludeGraph	cGraph;
	CArrayChars		aszHeaders;
	const char*		szFile;
	size			i;

	cGraph.Init(mpcContent->GetCodeModel(), &mpcContent->GetDocuments());
	for (i = 0; (i < paszFiles->NumElements()) && pszWhyNot->Empty(); i++)
	{
		szFile = paszFiles->GetText(i);
		aszHeaders.Init();
		if ((StringInsensitiveCompare(szFile, psKept->psDefinition->szFileName.Text()) != 0) && CanSee(psKept, szFile, 0, "", &cGraph, &aszHeaders, pszWhyNot) && (aszHeaders.NumElements() > 0))
		{
			mpcContent->GetIncludes()->AddIncludes(szFile, pcFiles->GetText(szFile), &aszHeaders, pcFiles->GetEdits(szFile));
		}
		aszHeaders.Kill();
	}
	cGraph.Kill();
	return pszWhyNot->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// "Merged Total into Sum: deleted, and its 2 calls changed.", or of more
// than one "Merged 3 functions into Sum: 2 deleted, and their 5 calls
// changed, and 1 made a call of it.  1 was left."
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::ShowMergedStatus(SIDEMerging* psMerging, CChars* pszStatus)
{
	SIDELiteralParameter*	psParameter;
	CChars					szMessage;
	CChars					szNames;
	size					uiNames;
	size					uiMerged;
	size					uiDeleted;
	size					uiCalls;
	size					uiLeft;
	size					uiLast;
	size					i;

	uiMerged = 0;
	uiDeleted = 0;
	uiCalls = 0;
	uiLeft = 0;
	uiLast = 0;
	for (i = 0; i < psMerging->apsCopies.NumElements(); i++)
	{
		if (psMerging->IsMerged(i))
		{
			uiMerged++;
			uiLast = i;
			if (psMerging->IsDeleted(i))
			{
				uiDeleted++;
				uiCalls += psMerging->apsCopies.GetPtr(i)->sSignature.apsCalls.NumElements();
			}
		}
		else
		{
			uiLeft += (i != psMerging->uiKept) ? 1 : 0;
		}
	}

	szMessage.Init("Merged ");
	if (uiMerged == 1)
	{
		szMessage.Append(psMerging->apsCopies.GetPtr(uiLast)->sSignature.szName);
	}
	else
	{
		szMessage.Append((uint32)uiMerged)->Append(" functions");
	}
	szMessage.Append(" into ")->Append(psMerging->GetKept()->sSignature.szName);
	szNames.Init();
	uiNames = 0;
	for (i = 0; i < psMerging->GetKept()->asLiterals.NumElements(); i++)
	{
		psParameter = psMerging->GetKept()->asLiterals.Get(i);
		if (psParameter->bNeeded)
		{
			szNames.Append((uiNames > 0) ? " and " : "")->Append(psParameter->szName);
			uiNames++;
		}
	}
	if (uiNames > 0)
	{
		szMessage.Append((uiNames == 1) ? ", with a new parameter " : ", with new parameters ")->Append(szNames);
	}
	szNames.Kill();
	szMessage.Append(": ");
	if (uiDeleted > 0)
	{
		if (uiMerged > 1)
		{
			szMessage.Append((uint32)uiDeleted)->Append(' ');
		}
		AppendDeleted(uiCalls, &szMessage);
	}
	if (uiMerged > uiDeleted)
	{
		szMessage.Append((uiDeleted > 0) ? ", and " : "");
		if (uiMerged > 1)
		{
			szMessage.Append((uint32)(uiMerged - uiDeleted))->Append(' ');
		}
		szMessage.Append("made a call of it");
		if (uiMerged == 1)
		{
			szMessage.Append(" (")->Append(psMerging->GetPair(psMerging->uiKept, uiLast)->szWhyStays)->Append(')');
		}
	}
	szMessage.Append('.');
	if (uiLeft > 0)
	{
		AppendIDECount(szMessage.Append("  "), uiLeft, " copy was left.", " copies were left.");
	}
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.MergeDuplicates", "Merge Duplicates...", "", Ptr<CImageCel>(), this, &CIDEMergeDuplicates::ShowAtCaret)->SetEnabledCheck(this, &CIDEMergeDuplicates::CanMerge);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.MergeDuplicates"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::CanMerge(void)
{
	int		iLine;
	int		iColumn;
	uint8	uiRole;

	return HasActiveTab() && mpcContent->GetDocuments()->FindSymbolPlace(&iLine, &iColumn, &uiRole);
}


//////////////////////////////////////////////////////////////////////////
//
// Merge Duplicates: the function at the caret, and every other whose body
// is the same.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::ShowAtCaret(void)
{
	SIDEMerging	sMerging;
	CArrayChars	aszKeys;
	CChars		szKey;
	CChars		szName;
	uint8		uiKind;
	bool		bResult;

	szKey.Init();
	if (!FindCaretSymbol(&szKey, &uiKind) || (uiKind != CPPSK_Function))
	{
		mpcContent->ShowStatus("There is no function at the caret to merge the duplicates of.");
		szKey.Kill();
		return false;
	}
	aszKeys.Init();
	szName.Init();
	GetIDEScopedName(szKey.Text(), &szName);
	bResult = false;
	if (mpcContent->GetCodeModel()->FindSameBodies(szKey.Text(), &aszKeys) == 0)
	{
		mpcContent->ShowCannot("merge the duplicates of ", szName.Text(), "no other function's body is the same");
	}
	else
	{
		sMerging.Init();
		FindMerging(&aszKeys, &sMerging);
		bResult = ShowMerging(&sMerging);
		sMerging.Kill();
	}
	szName.Kill();
	aszKeys.Kill();
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog: which copy to keep, and for each of the others whether it is
// merged and what becomes of it.  Then merged, unless it is cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::ShowMerging(SIDEMerging* psMerging)
{
	CArrayChars		aszCopies;
	const char**	aszItems;
	CChars			szText;
	size			i;
	bool			bResult;

	if (!psMerging->bPossible)
	{
		if (psMerging->apsCopies.NumElements() > 0)
		{
			mpcContent->ShowCannot("merge the duplicates of ", psMerging->apsCopies.GetPtr(0)->sSignature.szName.Text(), psMerging->szWhyNot.Text());
		}
		else
		{
			mpcContent->ShowCannot("merge ", "the duplicates", psMerging->szWhyNot.Text());
		}
		return false;
	}

	aszCopies.Init();
	for (i = 0; i < psMerging->apsCopies.NumElements(); i++)
	{
		szText.Init();
		AppendCopy(psMerging->apsCopies.GetPtr(i), &szText);
		aszCopies.Add(szText.Text());
		szText.Kill();
	}
	aszItems = (const char**)malloc(sizeof(const char*) * aszCopies.NumElements());
	for (i = 0; i < aszCopies.NumElements(); i++)
	{
		aszItems[i] = aszCopies.GetText(i);
	}

	mpsShown = psMerging;
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Merge Duplicates");
	mpKept = mpDialog->AddComboBox("Keep:", aszItems, aszCopies.NumElements(), (int)psMerging->uiKept);
	mpCopies = mpDialog->CreateTable();
	mpCopies->AddColumn("Merge", TCK_Tick, 0);
	mpCopies->AddColumn("Function", TCK_Text, 2);
	mpCopies->AddColumn("What becomes of it", TCK_Text, 3);
	mpCopies->SetColumnEditable(1, false);
	mpCopies->SetColumnEditable(2, false);
	for (i = 0; i < aszCopies.NumElements(); i++)
	{
		mpCopies->AddRow();
		mpCopies->SetCellText((int32)i, 1, aszCopies.GetText(i));
	}
	mpCopies->SetVisibleRows((aszCopies.NumElements() < 10) ? (int32)aszCopies.NumElements() : 10);
	mpCopies->SetAlignment(CSH_Stretch, CSV_Top);
	mpDialog->AddEditor(NULL, mpCopies);
	for (i = 0; (i < psMerging->apsCopies.NumElements()) && mpLiterals.IsNull(); i++)
	{
		if (psMerging->apsCopies.GetPtr(i)->asLiterals.NumElements() > 0)
		{
			mpDialog->GetForm()->AddText("Its new parameters, in place of literals that differ:", false);
			mpLiterals = AddIDELiteralsTable(mpDialog);
			mpError = mpDialog->GetForm()->AddText("", true);
			mpDialog->SetApprover(this, &CIDEMergeDuplicates::ApproveNames);
		}
	}
	ShowPlans();
	mpCopies->SelectCell(0, 0);
	mpKept->GetSelectionEvent()->Add(this, &CIDEMergeDuplicates::KeptChanged);
	mpDialog->SetOKCaption("Refactor");
	bResult = mpDialog->Show(860);
	if (bResult)
	{
		ReadTicks();
	}
	mpDialog->ClearApprover();
	mpKept->GetSelectionEvent()->Remove(this);
	mpError = NULL;
	mpLiterals = NULL;
	mpCopies = NULL;
	mpKept = NULL;
	mpDialog = NULL;
	mpsShown = NULL;
	free(aszItems);
	aszCopies.Kill();
	return bResult && Merge(psMerging);
}


//////////////////////////////////////////////////////////////////////////
//
// Another copy is to be kept: what becomes of the others changes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::KeptChanged(CComboBox* pcKept)
{
	if (pcKept->GetSelected() >= 0)
	{
		if (mpLiterals.IsNotNull())
		{
			//The names written stay with the one they were written for.
			mpLiterals->EndEdit(true);
			ReadIDELiterals(mpLiterals, &mpsShown->GetKept()->asLiterals);
		}
		mpsShown->uiKept = (size)pcKept->GetSelected();
		ShowPlans();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What becomes of each copy, in the dialog's rows, and the kept one's new
// parameters; one that can be merged is ticked, and one that can't be has a
// tick that can't be made.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::ShowPlans(void)
{
	CChars	szPlan;
	size	i;
	bool	bMerged;

	for (i = 0; i < mpsShown->apsCopies.NumElements(); i++)
	{
		szPlan.Init();
		AppendPlan(mpsShown, i, &szPlan);
		mpCopies->SetCellText((int32)i, 2, szPlan.Text());
		szPlan.Kill();
		mpsShown->apsCopies.GetPtr(i)->bChosen = true;
		bMerged = mpsShown->IsMerged(i);
		mpCopies->SetCellTicked((int32)i, 0, bMerged);
		mpCopies->SetCellEditable((int32)i, 0, bMerged);
	}
	if (mpLiterals.IsNotNull())
	{
		ShowIDELiterals(mpLiterals, &mpsShown->GetKept()->asLiterals);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which copies the dialog has ticked, and its names for the parameters.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::ReadTicks(void)
{
	size	i;

	for (i = 0; i < mpsShown->apsCopies.NumElements(); i++)
	{
		mpsShown->apsCopies.GetPtr(i)->bChosen = mpCopies->IsCellTicked((int32)i, 0);
	}
	if (mpLiterals.IsNotNull())
	{
		mpLiterals->EndEdit(true);
		ReadIDELiterals(mpLiterals, &mpsShown->GetKept()->asLiterals);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// OK closes the dialog only if the parameters can have the names written.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::ApproveNames(void)
{
	const char*	szProblem;

	ReadTicks();
	FindNeeded(mpsShown);
	szProblem = GetIDELiteralNameProblem(&mpsShown->GetKept()->asLiterals, &mpsShown->GetKept()->aszUsed);
	mpError->SetText(szProblem ? szProblem : "");
	return szProblem == NULL;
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
// many arguments (and uiMore new ones): a call of the copy whose arguments
// are converted could choose it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::HasOverload(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, size uiMore)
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
			bFound = aszTypes.NumElements() == psKept->aszTypes.NumElements() + uiMore;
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
	bool	bHidden;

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
	bHidden = bHidden || (psCopy->bClass && IsHiddenIn(psKept, psCopy->szScope.Text()));
	pszDest->Append(bHidden ? "::" : "")->Append(psKept->sSignature.szOldName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the kept one, a function of no class, is hidden in a class's
// functions by a member of its name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::IsHiddenIn(SIDEMergeCopy* psKept, const char* szClass)
{
	CArrayChars	aszKeys;
	CChars		szHidden;
	CChars		szHides;
	bool		bHidden;

	aszKeys.Init();
	aszKeys.Add(psKept->szKey.Text());
	szHidden.Init();
	szHides.Init();
	bHidden = mpcContent->GetCodeModel()->FindHiding(&aszKeys, szClass, &szHidden, &szHides);
	szHides.Kill();
	szHidden.Kill();
	aszKeys.Kill();
	return bHidden;
}


//////////////////////////////////////////////////////////////////////////
//
// The class whose function a call is in: false if it is in none's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeDuplicates::FindCallClass(SIDESignatureCall* psCall, CIDERefactorUnit* pcUnit, CChars* pszClass)
{
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPSyntaxName*					pcName;
	SCPPSyntaxRange					sRange;
	CChars							szKey;
	int32							iToken;
	uint8							uiKind;

	iToken = pcUnit->FindTokenAt(psCall->iLine, psCall->iColumn);
	pcFunction = (CCPPSyntaxFunctionDefinition*)pcUnit->FindAncestor(pcUnit->FindNodeOfTokens(iToken, iToken), CPPS_FunctionDefinition);
	pcName = (pcFunction && pcFunction->mpcDeclarator) ? pcFunction->mpcDeclarator->GetName() : NULL;
	szKey.Init();
	if (pcName && pcName->GetLast() && pcUnit->GetTokensRange(pcName->GetLast()->miFirstToken, pcName->GetLast()->miFirstToken, &sRange) &&
		mpcContent->GetCodeModel()->GetSymbolAt(psCall->szFileName.Text(), sRange.iLine, sRange.iColumn, &szKey, &uiKind))
	{
		GetIDESymbolScope(szKey.Text(), pszClass);
	}
	szKey.Kill();
	return !pszClass->Empty() && mpcContent->GetCodeModel()->IsClassKey(pszClass->Text());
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
	CChars				szClass;
	int32				iFirst;
	int32				iLast;

	psDest->uiStart = FindIDETextOffset(szText, psCall->iLine, psCall->iColumn);
	psDest->uiEnd = psDest->uiStart + psCopy->sSignature.szOldName.Length();
	psDest->szName.Set(psKept->sSignature.szOldName);
	pcUnit = mcUnits.Get(psCall->szFileName.Text());
	if (!psKept->szScope.Equals(psCopy->szScope) && (psKept->bStatic || !psKept->bClass))
	{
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
	if (pcUnit && psKept->szScope.Empty() && ((psDest->uiStart < 2) || (strncmp(&szText[psDest->uiStart - 2], "::", 2) != 0)))
	{
		szClass.Init();
		if (FindCallClass(psCall, pcUnit, &szClass) && IsHiddenIn(psKept, szClass.Text()))
		{
			psDest->szName.Insert(0, "::");
		}
		szClass.Kill();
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
// "deleted, 2 calls changed".
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeDuplicates::AppendDeleted(size uiCalls, CChars* pszDest)
{
	if (uiCalls == 0)
	{
		pszDest->Append("deleted, nothing called it");
		return;
	}
	AppendIDECount(pszDest->Append("deleted, "), uiCalls, " call changed", " calls changed");
}


//////////////////////////////////////////////////////////////////////////
//
// What becomes of a copy: "kept", "deleted, 2 calls changed, given 3",
// "made a call: it is virtual", or "left: its literals differ...".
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
		AppendDeleted(psMerging->apsCopies.GetPtr(uiCopy)->sSignature.apsCalls.NumElements(), pszDest);
		AppendIDELiteralsGiven(&psMerging->GetKept()->asLiterals, uiCopy, pszDest);
	}
	else
	{
		pszDest->Append("made a call");
		AppendIDELiteralsGiven(&psMerging->GetKept()->asLiterals, uiCopy, pszDest);
		pszDest->Append(": ")->Append(psPair->szWhyStays);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What FindMerging found, as a script prints it.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEMergeDuplicates::PrintMerging(SIDEMerging* psMerging, CChars* pszDest)
{
	SIDELiteralParameter*	psParameter;
	size					i;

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
	for (i = 0; psMerging->bPossible && (i < psMerging->GetKept()->asLiterals.NumElements()); i++)
	{
		psParameter = psMerging->GetKept()->asLiterals.Get(i);
		pszDest->Append("  a new parameter ")->Append(psParameter->szType)->Append(' ')->Append(psParameter->szName)->Append(" in place of ");
		AppendIDELiteralValues(psParameter, pszDest);
		pszDest->Append('\n');
	}
	return pszDest->Text();
}

