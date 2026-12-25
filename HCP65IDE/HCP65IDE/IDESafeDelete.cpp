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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPSyntaxLinkageSpecification.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "InspectionLib/UnusedEnumerator.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDEText.h"
#include "IDERenameAssembly.h"
#include "IDEConflicts.h"
#include "IDELayout.h"
#include "IDESafeDelete.h"
#include "IDEContextActions.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESafeDeletion::Init(void)
{
	szKey.Init();
	szName.Init();
	uiKind = 0;
	aszKeys.Init();
	asRanges.Init();
	aiStatements.Init();
	asUsages.Init();
	uiOverriders = 0;
	uiAssembly = 0;
	uiComments = 0;
	uiText = 0;
	uiPasted = 0;
	uiUnparsed = 0;
	szUnparsed.Init();
	uiInactive = 0;
	uiUndefs = 0;
	aszRowArrays.Init();
	aszLeftUnused.Init();
	aszLeftUnusedKeys.Init();
	aszAlsoDeleted.Init();
	uiOwnKeys = 0;
	uiOwnRanges = 0;
	aszKeptKeys.Init();
	bDeletable = false;
	szWhyNot.Init();
	aszFiles.Init();
	bDeleteFiles = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESafeDeletion::Kill(void)
{
	aszFiles.Kill();
	szWhyNot.Kill();
	szUnparsed.Kill();
	aszRowArrays.Kill();
	aszKeptKeys.Kill();
	aszAlsoDeleted.Kill();
	aszLeftUnusedKeys.Kill();
	aszLeftUnused.Kill();
	KillIDELocations(&asUsages);
	aiStatements.Kill();
	KillIDEFileRanges(&asRanges);
	aszKeys.Kill();
	szName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the line starting at uiLine is blank, or only a // comment
// (bComment); *puiNext is the start of the line after it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEBlankOrCommentLine(const char* szText, size uiLine, bool bComment, size* puiNext)
{
	size	i;
	bool	bIs;

	i = SkipIDEBlanksAndReturns(szText, uiLine);
	if (bComment)
	{
		bIs = (szText[i] == '/') && (szText[i + 1] == '/');
	}
	else
	{
		bIs = (szText[i] == '\n') || (szText[i] == '\0');
	}
	i = FindIDELineEnd(szText, i);
	*puiNext = (szText[i] == '\n') ? i + 1 : i;
	return bIs;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line before the one starting at uiLine (uiLine > 0).
//
//////////////////////////////////////////////////////////////////////////
static size FindIDEPreviousLine(const char* szText, size uiLine)
{
	size	i;

	i = FindSourceLineStart(szText, uiLine - 1);
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// What is taken out of szText with a declaration written from *puiStart
// to *puiEnd, so the text is left as if it had never been there.
//
// A whole declaration (bStatement): its semicolon, if that isn't in it.
// If nothing else is on its lines but white space and a comment after
// it, the lines go, with the lines of // comments directly above it (the
// house style's banner over a function) and, if a blank line or the
// start of the text is above that, the blank lines below (the gap above
// is the gap that is left).  At the end of the text the blank lines
// above go instead.
//
// A part of a declaration (a declarator with its comma, an enumerator
// with its): the same if it has its lines to itself; otherwise the
// spaces after it, so what follows closes up.
//
//////////////////////////////////////////////////////////////////////////
void ExtendIDEDeletion(const char* szText, size* puiStart, size* puiEnd, bool bStatement)
{
	size	uiStart;
	size	uiEnd;
	size	uiLineStart;
	size	uiAfter;
	size	uiNext;
	size	uiPrevious;
	bool	bLineStart;
	bool	bLineEnd;
	bool	bGapAbove;

	uiStart = *puiStart;
	uiEnd = *puiEnd;
	if (bStatement)
	{
		uiAfter = SkipSourceBlanks(szText, uiEnd);
		if (szText[uiAfter] == ';')
		{
			uiEnd = uiAfter + 1;
		}
	}

	uiLineStart = SkipIDEBlanksBack(szText, uiStart);
	bLineStart = (uiLineStart == 0) || (szText[uiLineStart - 1] == '\n');
	uiAfter = SkipIDEBlanksAndReturns(szText, uiEnd);
	bLineEnd = (szText[uiAfter] == '\n') || (szText[uiAfter] == '\0') || ((szText[uiAfter] == '/') && (szText[uiAfter + 1] == '/'));

	if (!bLineStart || !bLineEnd)
	{
		//Other things are on its lines: what follows closes up.  Not after the last of a list, taken out with the
		//comma before it: "{ 0, 4, 9 }" is left "{ 0, 4 }".
		uiEnd = (szText[uiStart] == ',') ? uiEnd : SkipSourceBlanks(szText, uiEnd);
		*puiStart = uiStart;
		*puiEnd = uiEnd;
		return;
	}

	uiStart = uiLineStart;
	uiEnd = FindIDELineEnd(szText, uiAfter);
	if (szText[uiEnd] == '\n')
	{
		uiEnd++;
	}

	//The comment lines directly above it.
	while (uiStart > 0)
	{
		uiPrevious = FindIDEPreviousLine(szText, uiStart);
		if (!IsIDEBlankOrCommentLine(szText, uiPrevious, true, &uiNext))
		{
			break;
		}
		uiStart = uiPrevious;
	}

	bGapAbove = (uiStart == 0);
	if (uiStart > 0)
	{
		uiPrevious = FindIDEPreviousLine(szText, uiStart);
		bGapAbove = IsIDEBlankOrCommentLine(szText, uiPrevious, false, &uiNext);
	}
	if (szText[uiEnd] == '\0')
	{
		//The last thing in the text: the blank lines above it go.
		while (uiStart > 0)
		{
			uiPrevious = FindIDEPreviousLine(szText, uiStart);
			if (!IsIDEBlankOrCommentLine(szText, uiPrevious, false, &uiNext))
			{
				break;
			}
			uiStart = uiPrevious;
		}
	}
	else if (bGapAbove)
	{
		while ((szText[uiEnd] != '\0') && IsIDEBlankOrCommentLine(szText, uiEnd, false, &uiNext))
		{
			uiEnd = uiNext;
		}
	}
	*puiStart = uiStart;
	*puiEnd = uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcUnits.Init(pcContent);
	mbComments = false;
	mbText = false;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	M_Pointer(mpCommentsBox);
	M_Pointer(mpFilesBox);
	M_Pointer(mpTextBox);
	U_Unknown(CIDERefactorUnits, mcUnits);
	U_Bool(mbComments);
	U_Bool(mbText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::Free(void)
{
	mcUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Safe Delete (Alt+Delete, as IntelliJ IDEA's), while a symbol is named
// at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.SafeDelete", "Safe Delete...", "Alt+Delete", Ptr<CImageCel>(), this, &CIDESafeDelete::ShowSafeDelete)->SetEnabledCheck(this, &CIDESafeDelete::CanSafeDelete);
}


//////////////////////////////////////////////////////////////////////////
//
// The editors' context menu's Refactor gets Safe Delete.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.SafeDelete"));
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: Safe Delete is for what is declared at the caret
// (a macro at its #define).
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AddContextActions(SIDECaretContext* psContext)
{
	bool	bDeletable;

	bDeletable = (psContext->uiKind != CPPSK_Parameter) && (psContext->uiKind != CPPSK_TypeParameter) && (psContext->uiKind != CPPSK_ValueParameter) && (psContext->uiKind != CPPSK_TemplateTemplateParameter) && (psContext->uiKind != CPPSK_Label) &&
				 (psContext->uiKind != CPPSK_Enumerator) && (psContext->uiKind != CPPSK_BuiltinType);
	if ((psContext->bSymbol || (psContext->bMacro && (psContext->uiKind == CPPSK_Macro))) && (psContext->uiRole != CPPIR_Reference) && bDeletable)
	{
		psContext->Offer("Refactor.SafeDelete");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::CanSafeDelete(void)
{
	return IsSymbolAtCaret();
}


//////////////////////////////////////////////////////////////////////////
//
// As IntelliJ's two searches: each is off until asked for.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::SetSearches(bool bComments, bool bText)
{
	mbComments = bComments;
	mbText = bText;
}


//////////////////////////////////////////////////////////////////////////
//
// What is taken out for the declaration or definition of a symbol named
// at psLocation, as the syntax tree has it:
//   - a function's definition, all of it;
//   - a declaration that declares only it (a function's, a variable's, a
//     field's, a typedef's), or its declarator and a comma if the
//     declaration has others ("int a, b;");
//   - a class's or an enum's definition, and a declaration of only its
//     name ("class CFoo;", which sets *pbForward);
//   - an enumerator, and a comma;
//   - an alias ("using T = ..."), a namespace's block;
// with the template<...> it is declared in and an extern "C" without
// braces in front of it, and as a statement if it is a local's.  *pbStatement is whether it is a whole declaration.
//
// False, with why in *pszWhyNot, if it can't be taken out: a macro made
// it or the configuration leaves it out (there is no token of it), it is
// a parameter, or it is declared with something that stays.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::FindDeclarationRange(SIDELocation* psLocation, SIDEFileRange* psDest, bool* pbStatement, bool* pbForward, const char** pszWhyNot)
{
	return FindIDEDeclarationRange(mcUnits.Get(psLocation->szFileName.Text()), psLocation, psDest, pbStatement, pbForward, pszWhyNot);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the comma after the tokens of one of several, or the one before them
// if it is the last.
//
//////////////////////////////////////////////////////////////////////////
static void TakeIDEComma(CIDERefactorUnit* pcUnit, int32* piFirst, int32* piLast)
{
	if (pcUnit->IsToken(*piLast + 1, ","))
	{
		(*piLast)++;
	}
	else if (pcUnit->IsToken(*piFirst - 1, ","))
	{
		(*piFirst)--;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// CIDESafeDelete::FindDeclarationRange's range, in pcUnit, the file of
// psLocation parsed (NULL if it couldn't be): Remove field takes a
// declaration out as Safe Delete does.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDEDeclarationRange(CIDERefactorUnit* pcUnit, SIDELocation* psLocation, SIDEFileRange* psDest, bool* pbStatement, bool* pbForward, const char** pszWhyNot)
{
	int32							iToken;
	int32							iFirst;
	int32							iLast;
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcDelete;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	SCPPSyntaxRange					sRange;
	bool							bPart;

	*pbStatement = true;
	*pbForward = false;
	if (!pcUnit)
	{
		*pszWhyNot = "a file it is declared in couldn't be parsed";
		return false;
	}
	iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
	pcNode = pcUnit->FindNodeOfTokens(iToken, iToken);
	if (!pcNode)
	{
		*pszWhyNot = "a declaration of it is made by a macro, or is left out by the configuration";
		return false;
	}

	pcDelete = NULL;
	bPart = false;
	iFirst = -1;
	iLast = -1;
	for (; pcNode && !pcDelete && !bPart; pcNode = pcNode->mpcParent)
	{
		switch (pcNode->GetKind())
		{
		case CPPS_Parameter:
		case CPPS_TypeParameter:
			*pszWhyNot = "a parameter is removed by changing its function's signature";
			return false;
		case CPPS_LabelStatement:
			*pszWhyNot = "it is a label";
			return false;
		case CPPS_Enumerator:
		case CPPS_InitDeclarator:
			pcSimple = (CCPPSyntaxSimpleDeclaration*)pcNode->mpcParent;
			if (pcNode->GetKind() == CPPS_InitDeclarator)
			{
				if (!pcSimple || (pcSimple->GetKind() != CPPS_SimpleDeclaration))
				{
					*pszWhyNot = "it is declared in a condition";
					return false;
				}
				*pbForward = pcSimple->mpcSpecifiers && (pcSimple->mpcSpecifiers->muiFlags & CPPDS_FRIEND);
				if (pcSimple->macpDeclarators.NumElements() == 1)
				{
					pcDelete = pcSimple;
					break;
				}
			}
			//One of several: it goes with the comma after it, or the one before it if it is the last.
			bPart = true;
			iFirst = pcNode->miFirstToken;
			iLast = pcNode->miLastToken;
			TakeIDEComma(pcUnit, &iFirst, &iLast);
			break;
		case CPPS_FunctionDefinition:
		case CPPS_AliasDeclaration:
		case CPPS_Namespace:
			pcDelete = pcNode;
			break;
		case CPPS_ClassSpecifier:
		case CPPS_EnumSpecifier:
		case CPPS_ElaboratedTypeSpecifier:
			pcSimple = (CCPPSyntaxSimpleDeclaration*)pcUnit->FindAncestor(pcNode, CPPS_SimpleDeclaration);
			if (!pcSimple || (pcSimple->macpDeclarators.NumElements() != 0))
			{
				*pszWhyNot = "it is declared with a variable of it, which would be left";
				return false;
			}
			*pbForward = (pcNode->GetKind() == CPPS_ElaboratedTypeSpecifier);
			pcDelete = pcSimple;
			break;
		default:
			break;
		}
	}

	if (pcDelete)
	{
		//With the template<...> it is declared in, its statement, and the extern "C" in front of it (not a braced one,
		//which holds others).
		while (pcDelete->mpcParent && ((pcDelete->mpcParent->GetKind() == CPPS_TemplateDeclaration) || (pcDelete->mpcParent->GetKind() == CPPS_DeclarationStatement) ||
				((pcDelete->mpcParent->GetKind() == CPPS_LinkageSpecification) && !((CCPPSyntaxLinkageSpecification*)pcDelete->mpcParent)->mbBraced)))
		{
			pcDelete = pcDelete->mpcParent;
		}
		iFirst = pcDelete->miFirstToken;
		iLast = pcDelete->miLastToken;
	}
	else if (!bPart)
	{
		*pszWhyNot = "what declares it isn't something Safe Delete takes out";
		return false;
	}
	if (!pcUnit->GetTokensRange(iFirst, iLast, &sRange))
	{
		*pszWhyNot = "a declaration of it is partly made by a macro";
		return false;
	}
	*pbStatement = !bPart;
	psDest->Init(psLocation->szFileName.Text(), sRange.iLine, sRange.iColumn, sRange.iEndLine, sRange.iEndColumn);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::IsInRanges(SIDESafeDeletion* psDeletion, SIDELocation* psLocation)
{
	size	i;

	for (i = 0; i < psDeletion->asRanges.NumElements(); i++)
	{
		if (psDeletion->asRanges.Get(i)->Has(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The declarations and definitions of the symbol szKey that aren't in
// what is taken out already, each added to it.  False, with why in the
// deletion, if one can't be taken out.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::AddDeclarations(SIDESafeDeletion* psDeletion, const char* szKey)
{
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	SIDEFileRange		sRange;
	uint8				uiKind;
	size				i;
	bool				bStatement;
	bool				bForward;
	bool				bResult;
	const char*			szWhyNot;

	asLocations.Init();
	bResult = true;
	mpcContent->GetCodeModel()->GetSymbolLocations(szKey, &asLocations, &uiKind);
	for (i = 0; bResult && (i < asLocations.NumElements()); i++)
	{
		psLocation = asLocations.Get(i);
		if ((psLocation->uiRole == CPPIR_Reference) || IsInRanges(psDeletion, psLocation))
		{
			continue;
		}
		if (mpcContent->GetCodeModel()->FindProjectOfFile(psLocation->szFileName.Text()) == WORKSPACE_NO_PROJECT)
		{
			psDeletion->szWhyNot.Set("it is declared in a file that isn't in the solution");
			bResult = false;
		}
		else if (psLocation->uiFlags & CPPIF_MACRO)
		{
			psDeletion->szWhyNot.Set("its name is made by a macro");
			bResult = false;
		}
		else if (!FindDeclarationRange(psLocation, &sRange, &bStatement, &bForward, &szWhyNot))
		{
			psDeletion->szWhyNot.Set(szWhyNot);
			bResult = false;
		}
		else
		{
			*psDeletion->asRanges.Add() = sRange;
			psDeletion->aiStatements.Add(bStatement ? 1 : 0);
		}
	}
	KillIDELocations(&asLocations);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// An enumerator's rows, added to what is taken out (the class's comment):
// for each later enumerator of its enum that is a bound by its name
// (CUnusedEnumerator::IsBound), each array that has it for its bound.
// Nothing if an enumerator of the enum is given a value: its place isn't
// its row then.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AddEnumeratorRows(SIDESafeDeletion* psDeletion)
{
	CIDECodeModel*				pcModel;
	CIDERefactorUnit*			pcUnit;
	CArrayIDELocations			asLocations;
	CArrayIDELocations			asBounds;
	SIDELocation*				psLocation;
	CCPPSyntax*					pcNode;
	CCPPSyntaxEnumSpecifier*	pcEnum;
	CCPPSyntaxEnumerator*		pcEnumerator;
	SCPPSyntaxRange				sRange;
	CChars						szName;
	CChars						szKey;
	size						i;
	size						j;
	size						uiRow;
	uint8						uiKind;
	bool						bBound;

	pcModel = mpcContent->GetCodeModel();
	asLocations.Init();
	pcModel->GetSymbolLocations(psDeletion->szKey.Text(), &asLocations, &uiKind);
	psLocation = NULL;
	for (i = 0; (i < asLocations.NumElements()) && !psLocation; i++)
	{
		psLocation = (asLocations.Get(i)->uiRole != CPPIR_Reference) ? asLocations.Get(i) : NULL;
	}
	pcUnit = psLocation ? mcUnits.Get(psLocation->szFileName.Text()) : NULL;
	pcNode = pcUnit ? pcUnit->FindNodeAt(psLocation->iLine, psLocation->iColumn) : NULL;
	pcNode = pcUnit ? pcUnit->FindAncestor(pcNode, CPPS_Enumerator) : NULL;
	pcEnum = (pcNode && pcNode->mpcParent && (pcNode->mpcParent->GetKind() == CPPS_EnumSpecifier)) ? (CCPPSyntaxEnumSpecifier*)pcNode->mpcParent : NULL;
	if (!pcEnum)
	{
		KillIDELocations(&asLocations);
		return;
	}

	uiRow = MAX_SIZE;
	for (i = 0; i < pcEnum->macpEnumerators.NumElements(); i++)
	{
		pcEnumerator = (CCPPSyntaxEnumerator*)pcEnum->macpEnumerators.GetPtr(i);
		if (pcEnumerator->mpcValue)
		{
			KillIDELocations(&asLocations);
			return;
		}
		if (pcEnumerator == pcNode)
		{
			uiRow = i;
		}
	}
	for (i = uiRow + 1; (uiRow != MAX_SIZE) && (i < pcEnum->macpEnumerators.NumElements()); i++)
	{
		pcEnumerator = (CCPPSyntaxEnumerator*)pcEnum->macpEnumerators.GetPtr(i);
		szName.Init();
		pcUnit->AppendTokens(pcEnumerator->miName, pcEnumerator->miName, &szName);
		bBound = CUnusedEnumerator::IsBound(szName.Text());
		szName.Kill();
		szKey.Init();
		if (bBound && pcUnit->GetTokensRange(pcEnumerator->miName, pcEnumerator->miName, &sRange) &&
			pcModel->GetSymbolAt(psLocation->szFileName.Text(), sRange.iLine, sRange.iColumn, &szKey, &uiKind))
		{
			asBounds.Init();
			pcModel->GetSymbolLocations(szKey.Text(), &asBounds, &uiKind);
			for (j = 0; j < asBounds.NumElements(); j++)
			{
				if (asBounds.Get(j)->uiRole == CPPIR_Reference)
				{
					AddEnumeratorRow(psDeletion, asBounds.Get(j), uiRow, i);
				}
			}
			KillIDELocations(&asBounds);
		}
		szKey.Kill();
	}
	KillIDELocations(&asLocations);
}


//////////////////////////////////////////////////////////////////////////
//
// The row uiRow of the array whose bound is written at psBound, added to
// what is taken out with its comma (the one after it, or the one before
// if it is the last): if that place is all of an array's bound, and the
// array is given a list of uiRows elements.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AddEnumeratorRow(SIDESafeDeletion* psDeletion, SIDELocation* psBound, size uiRow, size uiRows)
{
	CIDERefactorUnit*			pcUnit;
	CCPPSyntax*					pcNode;
	CCPPSyntaxArraySuffix*		pcSuffix;
	CCPPSyntaxInitDeclarator*	pcDeclarator;
	CCPPSyntaxInitializerList*	pcList;
	CCPPSyntax*					pcElement;
	SCPPSyntaxRange				sRange;
	CChars						szName;
	int32						iToken;
	int32						iFirst;
	int32						iLast;

	pcUnit = (psBound->uiFlags & CPPIF_MACRO) ? NULL : mcUnits.Get(psBound->szFileName.Text());
	if (!pcUnit)
	{
		return;
	}
	iToken = pcUnit->FindTokenAt(psBound->iLine, psBound->iColumn);
	pcNode = pcUnit->FindNodeOfTokens(iToken, iToken);
	pcSuffix = (CCPPSyntaxArraySuffix*)pcUnit->FindAncestor(pcNode, CPPS_ArraySuffix);
	if (!pcSuffix || !pcSuffix->mpcSize || (pcSuffix->mpcSize->miFirstToken != iToken) || (pcSuffix->mpcSize->miLastToken != iToken))
	{
		return;
	}
	pcDeclarator = (CCPPSyntaxInitDeclarator*)pcUnit->FindAncestor(pcSuffix, CPPS_InitDeclarator);
	pcList = (pcDeclarator && pcDeclarator->mpcInitializer && (pcDeclarator->mpcInitializer->GetKind() == CPPS_InitializerList)) ? (CCPPSyntaxInitializerList*)pcDeclarator->mpcInitializer : NULL;
	if (!pcList || (pcList->macpElements.NumElements() != uiRows) || !pcDeclarator->mpcDeclarator || !pcDeclarator->mpcDeclarator->mpcName)
	{
		return;
	}

	pcElement = pcList->macpElements.GetPtr(uiRow);
	iFirst = pcElement->miFirstToken;
	iLast = pcElement->miLastToken;
	TakeIDEComma(pcUnit, &iFirst, &iLast);
	if (!pcUnit->GetTokensRange(iFirst, iLast, &sRange))
	{
		return;
	}
	psDeletion->asRanges.Add()->Init(psBound->szFileName.Text(), sRange.iLine, sRange.iColumn, sRange.iEndLine, sRange.iEndColumn);
	psDeletion->aiStatements.Add(0);
	szName.Init();
	pcUnit->AppendTokens(pcDeclarator->mpcDeclarator->mpcName->miFirstToken, pcDeclarator->mpcDeclarator->mpcName->miLastToken, &szName);
	psDeletion->aszRowArrays.Add(szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the deletion leaves with nothing naming it (the class's comment):
// each symbol what is taken out names, without declaring it, that
//   - is a function, a field or a variable, with a name of one word that
//     isn't its class's (a constructor is made, not named);
//   - is declared static (a free function), private in its class, or, a
//     variable, only in files something is taken out of: nothing outside
//     the solution can name it;
//   - has no declaration a macro makes or outside the solution, and no
//     function overriding it;
//   - has a reference, and every one is in what is taken out.
// A macro's deletion leaves nothing: what its body names is the index's
// at its expansions.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::FindLeftUnused(SIDESafeDeletion* psDeletion)
{
	CIDECodeModel*		pcModel;
	CArrayChars			aszUsed;
	CArrayIDELocations	asLocations;
	CArrayIDELocations	asOverriders;
	SIDELocation*		psLocation;
	CChars				szName;
	CChars				szScoped;
	CChars				szTwice;
	const char*			szKey;
	size				i;
	size				j;
	size				k;
	size				uiReferences;
	uint8				uiKind;
	bool				bOwn;
	bool				bLeft;
	bool				bInFiles;
	bool				bInFile;

	psDeletion->aszLeftUnused.ReInit();
	psDeletion->aszLeftUnusedKeys.ReInit();
	if (psDeletion->uiKind == CPPSK_Macro)
	{
		return;
	}
	pcModel = mpcContent->GetCodeModel();
	aszUsed.Init();
	pcModel->FindSymbolsUsedIn(&psDeletion->asRanges, &aszUsed);
	for (i = 0; i < aszUsed.NumElements(); i++)
	{
		szKey = aszUsed.GetText(i);
		if ((szKey[0] == '@') || (szKey[0] == '#') || psDeletion->aszKeys.Contains(szKey))
		{
			continue;
		}
		asLocations.Init();
		pcModel->GetSymbolLocations(szKey, &asLocations, &uiKind);
		bLeft = IsCPPFunctionKind((ECPPSymbolKind)uiKind) || (uiKind == CPPSK_Field) || (uiKind == CPPSK_Variable);
		bOwn = false;
		bInFiles = true;
		uiReferences = 0;
		for (j = 0; bLeft && (j < asLocations.NumElements()); j++)
		{
			psLocation = asLocations.Get(j);
			if (psLocation->uiRole == CPPIR_Reference)
			{
				uiReferences++;
				bLeft = IsInRanges(psDeletion, psLocation);
				continue;
			}
			bLeft = !(psLocation->uiFlags & CPPIF_MACRO) && (pcModel->FindProjectOfFile(psLocation->szFileName.Text()) != WORKSPACE_NO_PROJECT);
			bOwn |= ((psLocation->uiFlags & (CPPIF_INTERNAL | CPPIF_PRIVATE)) != 0);
			bInFile = false;
			for (k = 0; (k < psDeletion->asRanges.NumElements()) && !bInFile; k++)
			{
				bInFile = (StringInsensitiveCompare(psDeletion->asRanges.Get(k)->szFileName.Text(), psLocation->szFileName.Text()) == 0);
			}
			bInFiles &= bInFile;
		}
		KillIDELocations(&asLocations);
		bLeft = bLeft && (uiReferences > 0) && (bOwn || ((uiKind == CPPSK_Variable) && bInFiles));
		if (bLeft && IsCPPFunctionKind((ECPPSymbolKind)uiKind))
		{
			asOverriders.Init();
			bLeft = (pcModel->FindOverriders(szKey, &asOverriders) == 0);
			KillIDELocations(&asOverriders);
		}
		if (bLeft)
		{
			//Not a constructor, a destructor or an operator.
			szName.Init();
			szScoped.Init();
			GetIDESymbolName(szKey, &szName);
			GetIDEScopedName(szKey, &szScoped);
			szTwice.Init(szName);
			szTwice.Append("::")->Append(szName);
			if (IsIDEIdentifier(szName.Text()) && !szScoped.EndsWith(szTwice.Text()))
			{
				psDeletion->aszLeftUnused.Add(szScoped.Text());
				psDeletion->aszLeftUnusedKeys.Add(szKey);
			}
			szTwice.Kill();
			szScoped.Kill();
			szName.Kill();
		}
	}
	aszUsed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the deletion leaves unused is deleted with it, for the keys given
// (some of aszLeftUnusedKeys): each one's declarations and definitions,
// and what is declared in them, are added to the deletion's own (Plan,
// as for a symbol of its own), so that Delete takes all of it out as one
// edit of each file and one undo.  One that can't be deleted (Plan says
// why not for a symbol at the caret; here it is only kept) is left.
// Then what is left unused is found again: what the added ones alone
// used.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AddLeftUnused(SIDESafeDeletion* psDeletion, CArrayChars* paszKeys)
{
	SIDESafeDeletion	sOther;
	CArrayIDELocations	asLocations;
	SIDEFileRange*		psRange;
	CChars				szWhyNot;
	size				i;
	size				j;

	if (psDeletion->aszAlsoDeleted.NumElements() == 0)
	{
		psDeletion->uiOwnKeys = psDeletion->aszKeys.NumElements();
		psDeletion->uiOwnRanges = psDeletion->asRanges.NumElements();
	}
	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		if (psDeletion->aszKeys.Contains(paszKeys->GetText(i)))
		{
			continue;
		}
		sOther.Init();
		sOther.szKey.Set(paszKeys->GetText(i));
		GetIDEScopedName(sOther.szKey.Text(), &sOther.szName);
		asLocations.Init();
		mpcContent->GetCodeModel()->GetSymbolLocations(sOther.szKey.Text(), &asLocations, &sOther.uiKind);
		KillIDELocations(&asLocations);
		if (Plan(&sOther))
		{
			for (j = 0; j < sOther.aszKeys.NumElements(); j++)
			{
				psDeletion->aszKeys.AddIfUnique(sOther.aszKeys.GetText(j));
			}
			for (j = 0; j < sOther.asRanges.NumElements(); j++)
			{
				psRange = psDeletion->asRanges.Add();
				psRange->Init(sOther.asRanges.Get(j)->szFileName.Text(), sOther.asRanges.Get(j)->iLine, sOther.asRanges.Get(j)->iColumn, sOther.asRanges.Get(j)->iEndLine, sOther.asRanges.Get(j)->iEndColumn);
				psRange->uiStart = sOther.asRanges.Get(j)->uiStart;
				psRange->uiEnd = sOther.asRanges.Get(j)->uiEnd;
				psDeletion->aiStatements.Add(sOther.aiStatements.GetValue(j));
			}
			psDeletion->aszAlsoDeleted.Add(sOther.szName.Text());
		}
		else
		{
			psDeletion->aszKeptKeys.AddIfUnique(paszKeys->GetText(i));
		}
		sOther.Kill();
	}
	//The deletion's own why-not is its own: a kept one's doesn't stop it.
	szWhyNot.Init(psDeletion->szWhyNot);
	FindLeftUnused(psDeletion);
	mcUnits.Clear();
	psDeletion->szWhyNot.Set(szWhyNot);
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As IntelliJ asks once a deletion leaves something unused: a dialog
// lists what only the deleted symbol used, each ticked, and those left
// ticked are deleted with it (AddLeftUnused).  Asked again for what they
// leave unused in turn, until there is nothing new or the user keeps
// them (Keep, or every tick taken off).  Asked before anything is
// changed, so that it is all one undo.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AskLeftUnused(SIDESafeDeletion* psDeletion)
{
	Ptr<CArray<CCheckBox>>	pBoxes;
	CArrayChars				aszAsked;
	CArrayChars				aszChosen;
	CChars					szMessage;
	size					i;
	bool					bDelete;

	for (;;)
	{
		aszAsked.Init();
		for (i = 0; i < psDeletion->aszLeftUnusedKeys.NumElements(); i++)
		{
			if (!psDeletion->aszKeptKeys.Contains(psDeletion->aszLeftUnusedKeys.GetText(i)))
			{
				aszAsked.Add(psDeletion->aszLeftUnusedKeys.GetText(i));
			}
		}
		if (aszAsked.NumElements() == 0)
		{
			aszAsked.Kill();
			return;
		}

		szMessage.Init("Nothing else uses ");
		szMessage.Append((aszAsked.NumElements() == 1) ? "this" : "these");
		szMessage.Append(" once '")->Append(psDeletion->szName)->Append("' is deleted");
		if (psDeletion->aszAlsoDeleted.NumElements() > 0)
		{
			szMessage.Append(" with what was chosen before");
		}
		szMessage.Append(".  Delete ")->Append((aszAsked.NumElements() == 1) ? "it" : "them")->Append(" too?");
		OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Unused Symbols");
		mpDialog->GetForm()->AddText(szMessage.Text(), false);
		szMessage.Kill();
		pBoxes = OTMalloc<CArray<CCheckBox>>();
		for (i = 0; i < aszAsked.NumElements(); i++)
		{
			szMessage.Init();
			GetIDEScopedName(aszAsked.GetText(i), &szMessage);
			pBoxes->Add(mpDialog->AddCheckBox(szMessage.Text(), true));
			szMessage.Kill();
		}
		mpDialog->SetOKCaption("Delete");
		mpDialog->SetCancelCaption("Keep");
		bDelete = mpDialog->Show(480);
		aszChosen.Init();
		for (i = 0; i < aszAsked.NumElements(); i++)
		{
			if (bDelete && pBoxes->Get(i)->IsTicked())
			{
				aszChosen.Add(aszAsked.GetText(i));
			}
			else
			{
				psDeletion->aszKeptKeys.AddIfUnique(aszAsked.GetText(i));
			}
		}
		pBoxes = NULL;
		mpDialog = NULL;
		if (aszChosen.NumElements() > 0)
		{
			AddLeftUnused(psDeletion, &aszChosen);
		}
		aszChosen.Kill();
		aszAsked.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "  Deleted with it: Scale and gaiLookups." if what it left unused was
// deleted too (AddLeftUnused).
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AppendAlsoDeleted(SIDESafeDeletion* psDeletion, CChars* pszDest)
{
	size	uiAlso;

	uiAlso = psDeletion->aszAlsoDeleted.NumElements();
	if (uiAlso == 0)
	{
		return;
	}
	pszDest->Append("  Deleted with it: ");
	psDeletion->aszAlsoDeleted.Join(pszDest, ", ", " and ");
	pszDest->Append(".");
}


//////////////////////////////////////////////////////////////////////////
//
// "Nothing else uses Helper and gaszNames." if the deletion leaves any
// unused (FindLeftUnused).
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AppendLeftUnused(SIDESafeDeletion* psDeletion, CChars* pszDest)
{
	size	uiLeft;

	uiLeft = psDeletion->aszLeftUnused.NumElements();
	if (uiLeft == 0)
	{
		return;
	}
	pszDest->Append("  Nothing else uses ");
	psDeletion->aszLeftUnused.Join(pszDest, ", ", " and ");
	pszDest->Append(".");
}


//////////////////////////////////////////////////////////////////////////
//
// ", with its row of gaszNames" (or "its rows of gaszNames and
// gaiSizes"), if an enumerator's rows go with it; "With its row of
// gaszNames" to start a sentence (bSentence).
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AppendRowArrays(SIDESafeDeletion* psDeletion, CChars* pszDest, bool bSentence)
{
	size	uiArrays;

	uiArrays = psDeletion->aszRowArrays.NumElements();
	if (uiArrays == 0)
	{
		return;
	}
	pszDest->Append(bSentence ? "With" : ", with")->Append((uiArrays == 1) ? " its row of " : " its rows of ");
	psDeletion->aszRowArrays.Join(pszDest, ", ", " and ");
}


//////////////////////////////////////////////////////////////////////////
//
// What is taken out with the deletion's symbol, until nothing more is
// found: its declarations and definitions, then those of every symbol
// declared in them (a class's members have their definitions elsewhere).
// A symbol only named in what is taken out, by a declaration of its name
// alone or as a friend ("class CBar;" in a function, "friend class CBar;"
// in a class), isn't declared there and stays.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::Plan(SIDESafeDeletion* psDeletion)
{
	CArrayChars			aszFound;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	SIDEFileRange		sRange;
	size				uiDone;
	size				i;
	size				j;
	uint8				uiKind;
	bool				bStatement;
	bool				bForward;
	bool				bOwned;
	const char*			szWhyNot;

	psDeletion->aszKeys.Add(psDeletion->szKey.Text());
	uiDone = 0;
	for (;;)
	{
		for (; uiDone < psDeletion->aszKeys.NumElements(); uiDone++)
		{
			if (!AddDeclarations(psDeletion, psDeletion->aszKeys.GetText(uiDone)))
			{
				return false;
			}
		}

		//What is declared in what is taken out goes with it.
		aszFound.Init();
		for (i = 0; i < psDeletion->aszKeys.NumElements(); i++)
		{
			aszFound.Add(psDeletion->aszKeys.GetText(i));
		}
		mpcContent->GetCodeModel()->FindSymbolsDeclaredIn(&psDeletion->asRanges, &aszFound);
		for (i = psDeletion->aszKeys.NumElements(); i < aszFound.NumElements(); i++)
		{
			asLocations.Init();
			mpcContent->GetCodeModel()->GetSymbolLocations(aszFound.GetText(i), &asLocations, &uiKind);
			bOwned = false;
			for (j = 0; (j < asLocations.NumElements()) && !bOwned; j++)
			{
				psLocation = asLocations.Get(j);
				if ((psLocation->uiRole != CPPIR_Reference) && IsInRanges(psDeletion, psLocation))
				{
					//A local's or a parameter's declaration is its only one; anything else is looked at.
					if (aszFound.GetText(i)[0] == '@')
					{
						bOwned = true;
					}
					else if (FindDeclarationRange(psLocation, &sRange, &bStatement, &bForward, &szWhyNot))
					{
						bOwned = !bForward;
						sRange.Kill();
					}
					else
					{
						bOwned = true;
					}
				}
			}
			KillIDELocations(&asLocations);
			if (bOwned)
			{
				psDeletion->aszKeys.Add(aszFound.GetText(i));
			}
		}
		aszFound.Kill();
		if (uiDone == psDeletion->aszKeys.NumElements())
		{
			return true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What is taken out for a macro: each #define of it and each #undef, the
// whole directive, a line ending with a \ going on to the next (a
// statement, so the comment lines above it go with it).  False, with
// why, if the configuration or the compiler defines it (it has no
// #define), or one is in a file that isn't in the solution.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::PlanMacro(SIDESafeDeletion* psDeletion)
{
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	CTextFile			cFile;
	const char*			szText;
	size				uiLength;
	size				uiLine;
	size				uiEnd;
	size				i;
	int32				iEndLine;
	uint8				uiKind;
	bool				bDefined;

	psDeletion->aszKeys.Add(psDeletion->szKey.Text());
	asLocations.Init();
	mpcContent->GetCodeModel()->GetSymbolLocations(psDeletion->szKey.Text(), &asLocations, &uiKind);
	bDefined = false;
	for (i = 0; (i < asLocations.NumElements()) && psDeletion->szWhyNot.Empty(); i++)
	{
		psLocation = asLocations.Get(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage != CPPUT_MacroUndef))
		{
			continue;
		}
		bDefined |= (psLocation->uiRole != CPPIR_Reference);
		cFile.Init();
		if (mpcContent->GetCodeModel()->FindProjectOfFile(psLocation->szFileName.Text()) == WORKSPACE_NO_PROJECT)
		{
			psDeletion->szWhyNot.Set("it is #defined or #undef'd in a file that isn't in the solution");
		}
		else if (!mpcContent->GetDocuments()->GetFileText(psLocation->szFileName.Text(), &cFile, &szText, &uiLength))
		{
			psDeletion->szWhyNot.Set("a file it is #defined in couldn't be read");
		}
		else
		{
			uiLine = FindIDETextOffset(szText, psLocation->iLine, 0);
			if (szText[SkipSourceBlanks(szText, uiLine)] != '#')
			{
				psDeletion->szWhyNot.Set("its name isn't on the line its # is on");
			}
			else
			{
				iEndLine = psLocation->iLine;
				uiEnd = FindIDELineEnd(szText, uiLine);
				while ((uiEnd > uiLine) && (szText[uiEnd - 1] == '\\') && (szText[uiEnd] == '\n'))
				{
					uiLine = uiEnd + 1;
					uiEnd = FindIDELineEnd(szText, uiLine);
					iEndLine++;
				}
				psDeletion->asRanges.Add()->Init(psLocation->szFileName.Text(), psLocation->iLine, 0, iEndLine, (int32)(uiEnd - uiLine));
				psDeletion->aiStatements.Add(1);
				if (psLocation->uiRole == CPPIR_Reference)
				{
					psDeletion->uiUndefs++;
				}
			}
		}
		cFile.Kill();
	}
	KillIDELocations(&asLocations);
	if (psDeletion->szWhyNot.Empty() && !bDefined)
	{
		psDeletion->szWhyNot.Set("it is defined by the configuration or the compiler, not by a #define");
	}
	return psDeletion->szWhyNot.Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// What would be left naming what is taken out: the references outside
// it, the functions in derived classes that override the symbol, and its
// labels in hand written assembly.  A macro's are its references alone,
// those ## pasting makes counted.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::FindUsages(SIDESafeDeletion* psDeletion)
{
	CIDECodeModel*			pcModel;
	CArrayIDELocations		asLocations;
	SIDELocation*			psLocation;
	uint8					uiKind;
	size					i;
	size					j;

	pcModel = mpcContent->GetCodeModel();
	for (i = 0; i < psDeletion->aszKeys.NumElements(); i++)
	{
		asLocations.Init();
		pcModel->GetSymbolLocations(psDeletion->aszKeys.GetText(i), &asLocations, &uiKind);
		for (j = 0; j < asLocations.NumElements(); j++)
		{
			psLocation = asLocations.Get(j);
			if (!IsInRanges(psDeletion, psLocation))
			{
				if ((uiKind == CPPSK_Macro) && (psLocation->uiFlags & CPPIF_MACRO))
				{
					psDeletion->uiPasted++;
				}
				MoveIDELocation(psDeletion->asUsages.Add(), psLocation);
			}
		}
		KillIDELocations(&asLocations);
	}
	if (psDeletion->uiKind == CPPSK_Macro)
	{
		return;
	}

	asLocations.Init();
	psDeletion->uiOverriders = pcModel->FindOverriders(psDeletion->szKey.Text(), &asLocations);
	for (j = 0; j < asLocations.NumElements(); j++)
	{
		psLocation = asLocations.Get(j);
		if (!IsInRanges(psDeletion, psLocation))
		{
			MoveIDELocation(psDeletion->asUsages.Add(), psLocation);
		}
	}
	KillIDELocations(&asLocations);

	psDeletion->uiAssembly += CountAssemblyUsages(psDeletion->szKey.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The places the solution's assembly names a function or variable by its
// labels: what a rename of it would change there.
//
//////////////////////////////////////////////////////////////////////////
size CIDESafeDelete::CountAssemblyUsages(const char* szKey)
{
	CIDECodeModel*			pcModel;
	SIDERenameTarget		sAssembly;
	SIDEAssemblyRename		sRename;
	CArrayIDEAssemblyEdits	asEdits;
	CTextFile				cFile;
	const char*				szText;
	size					uiLength;
	size					uiUsages;
	size					i;
	size					j;

	pcModel = mpcContent->GetCodeModel();
	uiUsages = 0;
	sAssembly.Init();
	if (pcModel->FindAssemblyTarget(szKey, &sAssembly) && (sAssembly.uiAssembly != IAR_None))
	{
		sRename.Init((EIDEAssemblyRename)sAssembly.uiAssembly, sAssembly.szName.Text(), sAssembly.szName.Text(), sAssembly.szScope.Text());
		if (sAssembly.bOverloaded)
		{
			sRename.szKey.Set(sAssembly.szKey);
			for (i = 0; i < sAssembly.aszOverloads.NumElements(); i++)
			{
				sRename.aszOverloads.Add(sAssembly.aszOverloads.GetText(i));
			}
		}
		for (i = 0; i < pcModel->NumProjectFiles(); i++)
		{
			if (!IsIDEAssemblyFile(pcModel->GetProjectFile(i)))
			{
				continue;
			}
			cFile.Init();
			asEdits.Init();
			if (mpcContent->GetDocuments()->GetFileText(pcModel->GetProjectFile(i), &cFile, &szText, &uiLength))
			{
				FindIDEAssemblyEdits(szText, uiLength, &sRename, false, &asEdits);
			}
			for (j = 0; j < asEdits.NumElements(); j++)
			{
				if (!asEdits.Get(j)->bLength)
				{
					uiUsages++;
				}
			}
			KillIDEAssemblyEdits(&asEdits);
			cFile.Kill();
		}
		uiUsages += sRename.uiUnsure;
		sRename.Kill();
	}
	sAssembly.Kill();
	return uiUsages;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name at uiName is what a #define on its line defines: only
// "#", "define" and blanks are before it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEDefineName(const char* szText, size uiName)
{
	size	uiLine;
	size	uiAt;

	for (uiLine = uiName; (uiLine > 0) && (szText[uiLine - 1] != '\n'); uiLine--)
	{
	}
	uiAt = SkipSourceBlanks(szText, uiLine);
	if (szText[uiAt] != '#')
	{
		return false;
	}
	uiAt = SkipSourceBlanks(szText, uiAt + 1);
	if (strncmp(&szText[uiAt], "define", 6) != 0)
	{
		return false;
	}
	uiAt += 6;
	return (uiAt < uiName) && (SkipSourceBlanks(szText, uiAt) == uiName);
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ's searches, counted: the symbol's name as a word in the
// solution's files' comments and strings (mbComments), and in their text
// files and in code the index doesn't have a name at (mbText).  What is
// in what is taken out isn't counted.  A macro's #defines in code the
// index doesn't have (inactive code) are always counted, apart.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::SearchFiles(SIDESafeDeletion* psDeletion)
{
	CIDECodeModel*				pcModel;
	CArrayIDENameOccurrences	asOccurrences;
	SIDENameOccurrence*			psOccurrence;
	SIDELineCounter				sLines;
	SIDELocation				sLocation;
	CTextFile					cFile;
	CChars						szName;
	const char*					szFileName;
	const char*					szText;
	size						uiLength;
	ESourceFileKind				eType;
	uint8						uiRole;
	size						i;
	size						j;
	bool						bMacro;

	bMacro = (psDeletion->uiKind == CPPSK_Macro);
	if (!mbComments && !mbText && !bMacro)
	{
		return;
	}
	pcModel = mpcContent->GetCodeModel();
	szName.Init();
	GetIDESymbolName(psDeletion->szKey.Text(), &szName);
	szText = NULL;
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFileName = pcModel->GetProjectFile(i);
		eType = FindSourceFileKind(szFileName);
		cFile.Init();
		asOccurrences.Init();
		sLocation.szFileName.Init(szFileName);
		if ((eType != SFK_Other) && mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
		{
			sLines.Init(szText);
			FindIDECppOccurrences(szText, uiLength, szName.Text(), mbText || bMacro, mbComments, &sLines, &asOccurrences);
		}
		else if (mbText && IsIDERenameTextFile(szFileName) && mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
		{
			sLines.Init(szText);
			FindIDEWords(szText, 0, uiLength, szName.Text(), szName.Length(), false, &sLines, &asOccurrences);
		}
		for (j = 0; j < asOccurrences.NumElements(); j++)
		{
			psOccurrence = asOccurrences.Get(j);
			sLocation.iLine = psOccurrence->iLine;
			sLocation.iColumn = psOccurrence->iColumn;
			if (IsInRanges(psDeletion, &sLocation))
			{
				continue;
			}
			if (psOccurrence->bComment)
			{
				psDeletion->uiComments++;
			}
			else if (!pcModel->FindRoleAt(szFileName, psOccurrence->iLine, psOccurrence->iColumn, &uiRole))
			{
				//A name the index has is this symbol's, counted already, or another's.
				if (bMacro && IsIDEDefineName(szText, FindIDETextOffset(szText, psOccurrence->iLine, psOccurrence->iColumn)))
				{
					psDeletion->uiInactive++;
				}
				else if (mbText)
				{
					psDeletion->uiText++;
				}
			}
		}
		sLocation.szFileName.Kill();
		asOccurrences.Kill();
		cFile.Kill();
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Safe Delete would do for the symbol at the caret: what is taken
// out, whether it can be, and what would be left using it.  False if no
// symbol is named there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::FindDeletion(SIDESafeDeletion* psDest)
{

	if (!HasActiveTab())
	{
		return false;
	}

	//The index is brought up to date with the editors first.
	if (!FindCaretSymbol(&psDest->szKey, &psDest->uiKind))
	{
		return false;
	}
	if (psDest->szKey.Text()[0] == '@')
	{
		psDest->szName.Clear();
		GetIDESymbolName(psDest->szKey.Text(), &psDest->szName);
	}
	else
	{
		GetIDEScopedName(psDest->szKey.Text(), &psDest->szName);
	}

	if (psDest->uiKind == CPPSK_BuiltinType)
	{
		psDest->szWhyNot.Set("it is the compiler's");
	}
	else if (psDest->uiKind == CPPSK_Macro)
	{
		psDest->bDeletable = PlanMacro(psDest);
	}
	else
	{
		psDest->bDeletable = Plan(psDest);
	}
	if (psDest->bDeletable && (psDest->uiKind == CPPSK_Enumerator))
	{
		AddEnumeratorRows(psDest);
	}
	if (psDest->bDeletable)
	{
		FindUsages(psDest);
		psDest->uiUnparsed = FindUnparsedOccurrences(psDest->szKey.Text(), &psDest->asUsages, &psDest->szUnparsed);
		SearchFiles(psDest);
		FindLeftUnused(psDest);
	}
	mcUnits.Clear();
	FindEmptiedFiles(psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a deletion found, for checking: each range taken out as
// "File.h 3:1-9:3" (from 1, as the editor shows them, with the lines and
// comments that go with it), then the usages.
//
//////////////////////////////////////////////////////////////////////////
char* CIDESafeDelete::PrintDeletion(SIDESafeDeletion* psDeletion, CChars* pszDest)
{
	CFileUtil		cFileUtil;
	CTextFile		cFile;
	CChars			szFile;
	SIDEFileRange*	psRange;
	SIDELocation*	psLocation;
	SIDELineCounter	sLines;
	const char*		szText;
	size			uiLength;
	size			uiStart;
	size			uiEnd;
	size			i;

	pszDest->Append("Safe Delete: ")->Append(psDeletion->szName)->Append(" [")->Append(psDeletion->szKey)->Append("]");
	if (!psDeletion->bDeletable)
	{
		pszDest->Append(" can't be deleted: ")->Append(psDeletion->szWhyNot)->AppendNewLine();
		return pszDest->Text();
	}
	AppendIDECount(pszDest->Append(", "), psDeletion->aszKeys.NumElements(), " symbol, ", " symbols, ");
	AppendUsages(psDeletion, pszDest);
	AppendRowArrays(psDeletion, pszDest, false);
	if (psDeletion->uiInactive > 0)
	{
		pszDest->Append(", ");
		AppendInactive(psDeletion, pszDest);
	}
	pszDest->AppendNewLine();
	for (i = 0; i < psDeletion->asRanges.NumElements(); i++)
	{
		psRange = psDeletion->asRanges.Get(i);
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(psRange->szFileName.Text(), &cFile, &szText, &uiLength))
		{
			uiStart = FindIDETextOffset(szText, psRange->iLine, psRange->iColumn);
			uiEnd = FindIDETextOffset(szText, psRange->iEndLine, psRange->iEndColumn);
			ExtendIDEDeletion(szText, &uiStart, &uiEnd, psDeletion->aiStatements.GetValue(i) != 0);
			szFile.Init();
			cFileUtil.GetFileName(&szFile, psRange->szFileName.Text());
			sLines.Init(szText);
			sLines.MoveTo(uiStart);
			pszDest->Append("  takes out ")->Append(szFile)->Append(' ')->Append(sLines.iLine + 1)->Append(':')->Append((int32)(uiStart - sLines.uiLineStart) + 1);
			sLines.MoveTo(uiEnd);
			pszDest->Append('-')->Append(sLines.iLine + 1)->Append(':')->Append((int32)(uiEnd - sLines.uiLineStart) + 1)->AppendNewLine();
			szFile.Kill();
		}
		cFile.Kill();
	}
	for (i = 0; i < psDeletion->aszFiles.NumElements(); i++)
	{
		pszDest->Append("  leaves nothing in ")->Append(FindPathFileName(psDeletion->aszFiles.GetText(i)))->AppendNewLine();
	}
	for (i = 0; i < psDeletion->aszLeftUnused.NumElements(); i++)
	{
		pszDest->Append("  leaves unused ")->Append(psDeletion->aszLeftUnused.GetText(i))->AppendNewLine();
	}
	for (i = 0; i < psDeletion->asUsages.NumElements(); i++)
	{
		psLocation = psDeletion->asUsages.Get(i);
		szFile.Init();
		cFileUtil.GetFileName(&szFile, psLocation->szFileName.Text());
		pszDest->Append("  used at ")->Append(szFile)->Append(' ')->Append(psLocation->iLine + 1)->Append(':')->Append(psLocation->iColumn + 1)->AppendNewLine();
		szFile.Kill();
	}
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// "1 #define in inactive code left": a macro's #defines in code the
// configuration leaves out, which Safe Delete doesn't see to take out.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AppendInactive(SIDESafeDeletion* psDeletion, CChars* pszDest)
{
	AppendIDECount(pszDest, psDeletion->uiInactive, " #define in inactive code left", " #defines in inactive code left");
}


//////////////////////////////////////////////////////////////////////////
//
// "3 usages (1 function overrides it), 2 in assembly, 1 in comments and
// strings, 1 text occurrence", each part only if there are any, or
// "no usages".  "(1 in Broken.cpp, which didn't parse)" after the usages
// says how many are its name in a unit the parser didn't read.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::AppendUsages(SIDESafeDeletion* psDeletion, CChars* pszDest)
{
	const char*	szSeparator;

	if (psDeletion->NumUsages() == 0)
	{
		pszDest->Append("no usages");
		return;
	}
	szSeparator = "";
	if (psDeletion->asUsages.NumElements() > 0)
	{
		AppendIDECount(pszDest, psDeletion->asUsages.NumElements(), " usage", " usages");
		if (psDeletion->uiOverriders > 0)
		{
			AppendIDECount(pszDest->Append(" ("), psDeletion->uiOverriders, " function overrides it)", " functions override it)");
		}
		if (psDeletion->uiPasted > 0)
		{
			pszDest->Append(" (")->Append((uint32)psDeletion->uiPasted)->Append(" made by ## pasting)");
		}
		if (psDeletion->uiUnparsed > 0)
		{
			pszDest->Append(" (")->Append((uint32)psDeletion->uiUnparsed)->Append(" in ")->Append(psDeletion->szUnparsed)->Append(", which didn't parse)");
		}
		szSeparator = ", ";
	}
	if (psDeletion->uiAssembly > 0)
	{
		pszDest->Append(szSeparator)->Append((uint32)psDeletion->uiAssembly)->Append(" in assembly");
		szSeparator = ", ";
	}
	if (psDeletion->uiComments > 0)
	{
		pszDest->Append(szSeparator)->Append((uint32)psDeletion->uiComments)->Append(" in comments and strings");
		szSeparator = ", ";
	}
	if (psDeletion->uiText > 0)
	{
		AppendIDECount(pszDest->Append(szSeparator), psDeletion->uiText, " text occurrence", " text occurrences");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ranges psDeletion takes out of szFileName, whose text is szText, in
// order, each with what it takes around it (ExtendIDEDeletion), one
// inside or against another joined to it, added to pasDest (Delete and
// FindEmptiedFiles each had this before).
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::FindFileRanges(SIDESafeDeletion* psDeletion, const char* szFileName, const char* szText, CArrayTextRange* pasDest)
{
	SIDEFileRange*		psRange;
	STextRange			sTextRange;
	STextRange*			psTextRange;
	size				i;
	size				j;

	for (i = 0; i < psDeletion->asRanges.NumElements(); i++)
	{
		psRange = psDeletion->asRanges.Get(i);
		if (StringInsensitiveCompare(psRange->szFileName.Text(), szFileName) != 0)
		{
			continue;
		}
		sTextRange.uiStart = FindIDETextOffset(szText, psRange->iLine, psRange->iColumn);
		sTextRange.uiEnd = FindIDETextOffset(szText, psRange->iEndLine, psRange->iEndColumn);
		ExtendIDEDeletion(szText, &sTextRange.uiStart, &sTextRange.uiEnd, psDeletion->aiStatements.GetValue(i) != 0);
		for (j = 0; (j < pasDest->NumElements()) && (pasDest->Get(j)->uiStart < sTextRange.uiStart); j++)
		{
		}
		pasDest->InsertAt(&sTextRange, j);
	}
	for (j = 1; j < pasDest->NumElements(); )
	{
		psTextRange = pasDest->Get(j - 1);
		if (pasDest->Get(j)->uiStart <= psTextRange->uiEnd)
		{
			if (pasDest->Get(j)->uiEnd > psTextRange->uiEnd)
			{
				psTextRange->uiEnd = pasDest->Get(j)->uiEnd;
			}
			pasDest->RemoveAt(j);
		}
		else
		{
			j++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The deletion made, whatever uses it: each file's ranges taken out of
// its editor (opened, not shown, if it isn't open) as one edit, and all
// the files' as one undo group.  Nothing is saved.  False if a file
// couldn't be opened; nothing is changed then.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::Delete(SIDESafeDeletion* psDeletion, CChars* pszStatus)
{
	CArrayChars			aszFiles;
	CArrayChars			aszUndeleted;
	CArrayTextRange		asTextRanges;
	SIDEFileRange*		psRange;
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	CChars				szMessage;
	const char*			szText;
	size				uiFile;
	size				uiDeleted;
	size				uiDefines;
	size				uiOwnKeys;
	size				uiOwnRanges;
	size				i;
	size				j;
	bool				bOpened;

	//What it left unused that goes with it is said apart: the counts are its own.
	uiOwnKeys = (psDeletion->aszAlsoDeleted.NumElements() > 0) ? psDeletion->uiOwnKeys : psDeletion->aszKeys.NumElements();
	uiOwnRanges = (psDeletion->aszAlsoDeleted.NumElements() > 0) ? psDeletion->uiOwnRanges : psDeletion->asRanges.NumElements();

	//Every file's editor first: nothing is changed unless all can be.
	aszFiles.Init();
	bOpened = true;
	for (i = 0; bOpened && (i < psDeletion->asRanges.NumElements()); i++)
	{
		psRange = psDeletion->asRanges.Get(i);
		if (aszFiles.ContainsIgnoreCase(psRange->szFileName.Text()) || (psDeletion->bDeleteFiles && (psDeletion->aszFiles.GetIndex(psRange->szFileName.Text()) != ARRAY_ELEMENT_NOT_FOUND)))
		{
			continue;
		}
		pTab = mpcContent->GetDocuments()->OpenFileTab(psRange->szFileName.Text(), false);
		bOpened = pTab.IsNotNull();
		if (bOpened)
		{
			aszFiles.Add(psRange->szFileName.Text());
		}
		else
		{
			szMessage.Init("Safe Delete stopped: ");
			szMessage.Append(psRange->szFileName);
			szMessage.Append(" couldn't be opened.");
			mpcContent->ShowStatus(szMessage.Text(), pszStatus);
			szMessage.Kill();
		}
	}

	if (bOpened)
	{
		mpcContent->GetEdit()->BeginUndoGroup();
		for (uiFile = 0; uiFile < aszFiles.NumElements(); uiFile++)
		{
			pEditor = mpcContent->GetDocuments()->FindTab(aszFiles.GetText(uiFile))->GetEditor();
			szText = pEditor->GetText();

			//The file's ranges in order, one inside or against another joined to it.
			asTextRanges.Init();
			FindFileRanges(psDeletion, aszFiles.GetText(uiFile), szText, &asTextRanges);
			pEditor->ReplaceRanges(asTextRanges.GetData(), asTextRanges.NumElements(), "");
			asTextRanges.Kill();
		}
		aszUndeleted.Init();
		uiDeleted = psDeletion->bDeleteFiles ? DeleteFiles(psDeletion, &aszUndeleted) : 0;
		mpcContent->GetEdit()->EndUndoGroup();

		szMessage.Init("Deleted ");
		szMessage.Append(psDeletion->szName);
		szMessage.Append(": ");
		if (psDeletion->uiKind == CPPSK_Macro)
		{
			//"2 #defines and 1 #undef in 2 files".
			uiDefines = uiOwnRanges - psDeletion->uiUndefs;
			AppendIDECount(&szMessage, uiDefines, " #define", " #defines");
			if (psDeletion->uiUndefs > 0)
			{
				AppendIDECount(szMessage.Append(" and "), psDeletion->uiUndefs, " #undef", " #undefs");
			}
			szMessage.Append(" in ");
		}
		else
		{
			uiDefines = uiOwnRanges - psDeletion->aszRowArrays.NumElements();
			szMessage.Append((uint32)uiDefines);
			szMessage.Append(uiDefines == 1 ? " declaration in " : " declarations and definitions in ");
		}
		szMessage.Append((uint32)aszFiles.NumElements());
		szMessage.Append(aszFiles.NumElements() == 1 ? " file" : " files");
		AppendRowArrays(psDeletion, &szMessage, false);
		if (uiDeleted > 0)
		{
			szMessage.Clear();
			szMessage.Append("Deleted ")->Append(psDeletion->szName)->Append(" and ");
			for (i = 0, j = 0; i < psDeletion->aszFiles.NumElements(); i++)
			{
				if (aszUndeleted.GetIndex(psDeletion->aszFiles.GetText(i)) == ARRAY_ELEMENT_NOT_FOUND)
				{
					szMessage.Append(GetListSeparator(j, uiDeleted))->Append(FindPathFileName(psDeletion->aszFiles.GetText(i)));
					j++;
				}
			}
			szMessage.Append(", which had nothing else");
		}
		if (uiOwnKeys > 1)
		{
			szMessage.Append(", with ");
			szMessage.Append((uint32)(uiOwnKeys - 1));
			szMessage.Append(uiOwnKeys == 2 ? " thing declared in it" : " things declared in it");
		}
		szMessage.Append(".");
		if (aszUndeleted.NumElements() > 0)
		{
			//Each is left as it was, with what was taken out of it, and the #includes of it.
			szMessage.Append("  ");
			for (i = 0; i < aszUndeleted.NumElements(); i++)
			{
				szMessage.Append(GetListSeparator(i, aszUndeleted.NumElements()))->Append(FindPathFileName(aszUndeleted.GetText(i)));
			}
			szMessage.Append(" couldn't be deleted.");
		}
		aszUndeleted.Kill();
		if (psDeletion->NumUsages() > 0)
		{
			szMessage.Append("  Left using it: ");
			AppendUsages(psDeletion, &szMessage);
			szMessage.Append(".");
		}
		if (psDeletion->uiInactive > 0)
		{
			szMessage.Append("  ");
			AppendInactive(psDeletion, &szMessage);
			szMessage.Append(".");
		}
		AppendAlsoDeleted(psDeletion, &szMessage);
		AppendLeftUnused(psDeletion, &szMessage);
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	aszFiles.Kill();
	return bOpened;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's text has nothing in it once the ranges (in order, not
// overlapping) are taken out: only comments, an include guard (#ifndef,
// a #define of a name alone, #endif), #pragma and #includes.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEFileEmptied(const char* szText, CArrayTextRange* pasRanges)
{
	CChars	szLeft;
	char*	sz;
	size	uiAt;
	size	i;
	bool	bEmpty;
	bool	bComment;

	szLeft.Init();
	uiAt = 0;
	for (i = 0; i < pasRanges->NumElements(); i++)
	{
		szLeft.AppendSubString(szText, uiAt, pasRanges->Get(i)->uiStart);
		szLeft.Append('\n');
		uiAt = pasRanges->Get(i)->uiEnd;
	}
	szLeft.Append(&szText[uiAt]);

	bEmpty = true;
	bComment = false;
	sz = szLeft.Text();
	while (bEmpty && (*sz != '\0'))
	{
		//A line: its start, after white space.
		for (; IsWhitespace(*sz); sz++)
		{
		}
		if (bComment)
		{
			for (; (*sz != '\0') && !((sz[0] == '*') && (sz[1] == '/')); sz++)
			{
			}
			sz += (*sz != '\0') ? 2 : 0;
			bComment = false;
			continue;
		}
		if (*sz == '\0')
		{
			break;
		}
		if ((sz[0] == '/') && (sz[1] == '*'))
		{
			bComment = true;
			sz += 2;
			continue;
		}
		if ((sz[0] == '/') && (sz[1] == '/'))
		{
		}
		else if (*sz == '#')
		{
			for (sz++; (*sz == ' ') || (*sz == '\t'); sz++)
			{
			}
			if (strncmp(sz, "define", 6) == 0)
			{
				//A guard's: a name and nothing after it.
				for (sz += 6; (*sz == ' ') || (*sz == '\t'); sz++)
				{
				}
				for (; IsAsciiNameCharacter(*sz); sz++)
				{
				}
				for (; IsLineWhitespace(*sz); sz++)
				{
				}
				bEmpty = (*sz == '\n') || (*sz == '\0') || ((sz[0] == '/') && (sz[1] == '/'));
			}
			else
			{
				bEmpty = (strncmp(sz, "include", 7) == 0) || (strncmp(sz, "ifndef", 6) == 0) || (strncmp(sz, "endif", 5) == 0) || (strncmp(sz, "pragma", 6) == 0);
			}
		}
		else
		{
			bEmpty = false;
		}
		for (; (*sz != '\0') && (*sz != '\n'); sz++)
		{
		}
	}
	szLeft.Kill();
	return bEmpty;
}


//////////////////////////////////////////////////////////////////////////
//
// The files a class's deletion leaves with nothing in them
// (psDeletion->aszFiles): its own header and source file, where nothing
// else is declared or defined in them.  They are deleted with it
// (bDeleteFiles) unless who asks says not.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::FindEmptiedFiles(SIDESafeDeletion* psDeletion)
{
	CArrayChars		aszFiles;
	CArrayTextRange	asTextRanges;
	CTextFile		cFile;
	const char*		szText;
	size			uiLength;
	size			uiFile;
	size			i;

	psDeletion->aszFiles.ReInit();
	psDeletion->bDeleteFiles = false;
	if (!psDeletion->bDeletable || (!IsCPPClassKind(psDeletion->uiKind)))
	{
		return;
	}
	aszFiles.Init();
	for (i = 0; i < psDeletion->asRanges.NumElements(); i++)
	{
		aszFiles.AddIfUnique(psDeletion->asRanges.Get(i)->szFileName.Text());
	}
	for (uiFile = 0; uiFile < aszFiles.NumElements(); uiFile++)
	{
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(aszFiles.GetText(uiFile), &cFile, &szText, &uiLength))
		{
			//The file's ranges in order, one inside or against another joined to it (as Delete takes them out).
			asTextRanges.Init();
			FindFileRanges(psDeletion, aszFiles.GetText(uiFile), szText, &asTextRanges);
			if (IsIDEFileEmptied(szText, &asTextRanges) && !HasIDEUnsafeFileChar(aszFiles.GetText(uiFile)))
			{
				//A file the projects can't name stays, emptied: its items couldn't be taken out.
				psDeletion->aszFiles.Add(aszFiles.GetText(uiFile));
			}
			asTextRanges.Kill();
		}
		cFile.Kill();
	}
	aszFiles.Kill();
	psDeletion->bDeleteFiles = psDeletion->aszFiles.NumElements() > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A file of the projects in the directory of szFileName that isn't one
// of those going, of its extension if there is one: what the file is
// made beside again if its deletion is undone.  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::FindFileBeside(SIDESafeDeletion* psDeletion, const char* szFileName, CChars* pszDest)
{
	CIDECodeModel*	pcModel;
	const char*		szFile;
	const char*		szExtension;
	const char*		szOther;
	size			uiDirectory;
	size			i;
	bool			bSame;

	pcModel = mpcContent->GetCodeModel();
	uiDirectory = (size)(FindPathFileName(szFileName) - szFileName);
	szExtension = FindPathExtension(szFileName);
	pszDest->Clear();
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFile = pcModel->GetProjectFile(i);
		if (((size)(FindPathFileName(szFile) - szFile) != uiDirectory) || (MemICmp(szFile, szFileName, uiDirectory) != 0) || (psDeletion->aszFiles.GetIndex(szFile) != ARRAY_ELEMENT_NOT_FOUND) ||
			(StringInsensitiveCompare(szFile, szFileName) == 0))
		{
			continue;
		}
		szOther = FindPathExtension(szFile);
		bSame = szExtension && szOther && (StringInsensitiveCompare(szExtension, szOther) == 0);
		if (pszDest->Empty() || bSame)
		{
			pszDest->Set(szFile);
			if (bSame)
			{
				break;
			}
		}
	}
	return !pszDest->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// The class's files that have nothing else are deleted outright, with
// their items in the projects and their lines in the CMakeLists.txt, and
// each #include of one of them is taken out of the file that has it.
// The deletions are steps of the undo log, in the group of the
// deletion's edits: undo makes the files again as they were.  What is
// edited is saved and the workspace indexed again, as Rename File does.
// How many were deleted; those that couldn't be are added to
// paszUndeleted, and nothing else of theirs changes.
//
//////////////////////////////////////////////////////////////////////////
size CIDESafeDelete::DeleteFiles(SIDESafeDeletion* psDeletion, CArrayChars* paszUndeleted)
{
	CIDECodeModel*			pcModel;
	CArrayIDELocations		asLocations;
	CArrayWorkspaceIncludes	asIncludes;
	CArrayTextRange			asTextRanges;
	CArrayTextRange			asUserRanges;
	CArrayInt				aiRangeUsers;
	CArrayChars				aszUsers;
	STextRange				sTextRange;
	Ptr<CIDEEditorTab>		pTab;
	CTextFile				cFile;
	CChars					szContent;
	CChars					szBeside;
	const char*				szFileName;
	const char*				szText;
	size					uiLength;
	size					uiDeleted;
	size					i;
	size					j;
	size					k;
	bool					bDeleted;

	pcModel = mpcContent->GetCodeModel();
	uiDeleted = 0;
	for (i = 0; i < psDeletion->aszFiles.NumElements(); i++)
	{
		szFileName = psDeletion->aszFiles.GetText(i);

		//The files that #include it and stay.
		asLocations.Init();
		aszUsers.Init();
		pcModel->FindIncludesOf(szFileName, &mpcContent->GetDocuments(), &asLocations);
		for (j = 0; j < asLocations.NumElements(); j++)
		{
			if (psDeletion->aszFiles.GetIndex(asLocations.Get(j)->szFileName.Text()) == ARRAY_ELEMENT_NOT_FOUND)
			{
				aszUsers.AddIfUnique(asLocations.Get(j)->szFileName.Text());
			}
		}
		KillIDELocations(&asLocations);

		//Where each of them #includes it, found while it is there to be found (an #include of a file that is gone names
		//nothing).
		asUserRanges.Init();
		aiRangeUsers.Init();
		for (j = 0; j < aszUsers.NumElements(); j++)
		{
			pTab = mpcContent->GetDocuments()->OpenFileTab(aszUsers.GetText(j), false);
			if (pTab.IsNull())
			{
				continue;
			}
			asIncludes.Init();
			pcModel->FindIncludesIn(aszUsers.GetText(j), pTab->GetEditor()->GetText(), &asIncludes);
			for (k = 0; k < asIncludes.NumElements(); k++)
			{
				if (StringInsensitiveCompare(asIncludes.Get(k)->szFileName.Text(), szFileName) == 0)
				{
					sTextRange.uiStart = asIncludes.Get(k)->uiLineStart;
					sTextRange.uiEnd = asIncludes.Get(k)->uiLineEnd;
					asUserRanges.Add(&sTextRange);
					aiRangeUsers.Add((int)j);
				}
			}
			KillWorkspaceIncludes(&asIncludes);
		}
		pTab = NULL;

		//The file: its text kept for an undo, then it taken away; only then its tab closed without asking (before,
		//the tab was closed and the #includes taken out first, so a file that couldn't be deleted lost its edits).
		szContent.Init();
		pTab = mpcContent->GetDocuments()->FindTab(szFileName);
		if (pTab.IsNotNull())
		{
			szContent.Set(pTab->GetEditor()->GetText());
		}
		else
		{
			cFile.Init();
			if (mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
			{
				szContent.Set(szText);
			}
			cFile.Kill();
		}
		pTab = NULL;
		szBeside.Init();
		FindFileBeside(psDeletion, szFileName, &szBeside);
		bDeleted = mpcContent->GetMoveClass()->RemoveCreatedFile(szFileName);
		if (bDeleted)
		{
			pTab = mpcContent->GetDocuments()->FindTab(szFileName);
			if (pTab.IsNotNull())
			{
				pTab->ForgetModified();
				pTab = NULL;
				mpcContent->GetDocuments()->CloseFile(szFileName);
			}
			mpcContent->GetEdit()->LogFileDeleted((char*)szFileName, szBeside.Text(), szContent.Text());
			uiDeleted++;
		}
		else
		{
			paszUndeleted->Add(szFileName);
		}
		szBeside.Kill();
		szContent.Kill();

		//Its #includes, out of the files that stay, once it is gone.
		for (j = 0; bDeleted && (j < aszUsers.NumElements()); j++)
		{
			asTextRanges.Init();
			for (k = 0; k < asUserRanges.NumElements(); k++)
			{
				if ((size)aiRangeUsers.GetValue(k) == j)
				{
					asTextRanges.Add(asUserRanges.Get(k));
				}
			}
			pTab = mpcContent->GetDocuments()->FindTab(aszUsers.GetText(j));
			if (pTab.IsNotNull() && (asTextRanges.NumElements() > 0))
			{
				pTab->GetEditor()->ReplaceRanges(asTextRanges.GetData(), asTextRanges.NumElements(), "");
			}
			asTextRanges.Kill();
		}
		aiRangeUsers.Kill();
		asUserRanges.Kill();
		aszUsers.Kill();
		pTab = NULL;
	}
	if (uiDeleted > 0)
	{
		mpcContent->GetDocuments()->SaveAllFiles();
		mpcContent->GetCodeModel()->Reset();
		mpcContent->GetSolutions()->WorkspaceChanged(true);
	}
	return uiDeleted;
}


//////////////////////////////////////////////////////////////////////////
//
// What taking out the fields among what is deleted changes without an
// error, where their class stays (FindIDELayoutConflicts), a line each in
// paszDest.
//
//////////////////////////////////////////////////////////////////////////
void CIDESafeDelete::FindLayoutConflicts(SIDESafeDeletion* psDeletion, CArrayChars* paszDest)
{
	CChars		szClass;
	const char*	szKey;
	uint8		uiKind;
	size		i;

	for (i = 0; i < psDeletion->aszKeys.NumElements(); i++)
	{
		szKey = psDeletion->aszKeys.GetText(i);
		if (mpcContent->GetCodeModel()->GetSymbolKind(szKey, &uiKind) && (uiKind == CPPSK_Field))
		{
			szClass.Init();
			GetIDESymbolScope(szKey, &szClass);
			if (!psDeletion->aszKeys.Contains(szClass.Text()))
			{
				FindIDELayoutConflicts(mpcContent, szKey, paszDest);
			}
			szClass.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ's Safe Delete for the symbol at the caret.  A dialog asks for
// the deletion, with the two searches; if nothing uses the symbol it is
// deleted.  If something does, a second dialog says how much, and
// offers the usages (View Usages: Find Usages of it, nothing deleted),
// Delete Anyway, or Cancel.  A field whose class's layout something
// depends on is asked about last (Problems Detected).  False if nothing
// was deleted.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESafeDelete::ShowSafeDelete(void)
{
	SIDESafeDeletion	sDeletion;
	CArrayChars			aszConflicts;
	CChars				szMessage;
	CChars				szFiles;
	size				i;
	bool				bResult;
	bool				bDelete;
	bool				bFiles;

	sDeletion.Init();
	if (!FindDeletion(&sDeletion))
	{
		mpcContent->ShowStatus("Nothing to delete at the caret.");
		sDeletion.Kill();
		return false;
	}
	if (!sDeletion.bDeletable)
	{
		mpcContent->ShowCannot("delete ", sDeletion.szName.Text(), sDeletion.szWhyNot.Text());
		sDeletion.Kill();
		return false;
	}

	szMessage.Init("Delete '");
	szMessage.Append(sDeletion.szName);
	szMessage.Append("'?");
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Safe Delete");
	mpDialog->GetForm()->AddText(szMessage.Text(), false);
	if (sDeletion.uiInactive > 0)
	{
		szMessage.Clear();
		AppendInactive(&sDeletion, &szMessage);
		szMessage.Append(".");
		mpDialog->GetForm()->AddText(szMessage.Text(), false);
	}
	if (sDeletion.aszRowArrays.NumElements() > 0)
	{
		//As a sentence: "With its row of gaszNames."
		szMessage.Clear();
		AppendRowArrays(&sDeletion, &szMessage, true);
		szMessage.Append(".");
		mpDialog->GetForm()->AddText(szMessage.Text(), false);
	}
	mpCommentsBox = mpDialog->AddCheckBox("Search in comments and strings", mbComments);
	mpTextBox = mpDialog->AddCheckBox("Search for text occurrences", mbText);
	mpFilesBox = NULL;
	if (sDeletion.aszFiles.NumElements() > 0)
	{
		//Its files have nothing else: they go with it, unless the tick is taken off.
		szFiles.Init("Delete files (");
		for (i = 0; i < sDeletion.aszFiles.NumElements(); i++)
		{
			szFiles.Append((i > 0) ? ", " : "")->Append(FindPathFileName(sDeletion.aszFiles.GetText(i)));
		}
		szFiles.Append(")");
		mpFilesBox = mpDialog->AddCheckBox(szFiles.Text(), true);
		szFiles.Kill();
	}
	mpDialog->SetOKCaption("Refactor");
	szMessage.Kill();

	bDelete = false;
	bFiles = true;
	if (mpDialog->Show(480))
	{
		bDelete = true;
		bFiles = mpFilesBox.IsNull() || mpFilesBox->IsTicked();
		if ((mbComments != mpCommentsBox->IsTicked()) || (mbText != mpTextBox->IsTicked()))
		{
			//The searches change what is found.
			mbComments = mpCommentsBox->IsTicked();
			mbText = mpTextBox->IsTicked();
			sDeletion.Kill();
			sDeletion.Init();
			bDelete = FindDeletion(&sDeletion) && sDeletion.bDeletable;
		}
	}
	mpCommentsBox = NULL;
	mpTextBox = NULL;
	mpFilesBox = NULL;
	mpDialog = NULL;
	sDeletion.bDeleteFiles = sDeletion.bDeleteFiles && bFiles;

	if (bDelete && (sDeletion.NumUsages() > 0))
	{
		//As IntelliJ's "Usages Detected".
		szMessage.Init("'");
		szMessage.Append(sDeletion.szName);
		szMessage.Append("' has ");
		AppendUsages(&sDeletion, &szMessage);
		szMessage.Append(".");
		OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Usages Detected");
		mpDialog->GetForm()->AddText(szMessage.Text(), false);
		mpDialog->AddExtraButton("View Usages");
		mpDialog->SetOKCaption("Delete Anyway");
		szMessage.Kill();
		bDelete = mpDialog->Show(480);
		if (!bDelete && (StringCompare(mpDialog->GetClicked(), "View Usages") == 0))
		{
			mpcContent->GetUsages()->FindUsages(false);
		}
		mpDialog = NULL;
	}

	if (bDelete)
	{
		AskLeftUnused(&sDeletion);
		aszConflicts.Init();
		FindLayoutConflicts(&sDeletion, &aszConflicts);
		bDelete = (aszConflicts.NumElements() == 0) || mpcContent->GetConflicts()->ShowConflicts(&aszConflicts);
		aszConflicts.Kill();
	}
	bResult = bDelete && Delete(&sDeletion);
	sDeletion.Kill();
	return bResult;
}


size SIDESafeDeletion::NumUsages(void) const { return asUsages.NumElements() + uiAssembly + uiComments + uiText; }
