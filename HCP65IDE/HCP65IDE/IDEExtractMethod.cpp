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
#include "BaseLib/ConstructorCall.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPSyntaxEnums.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDESafeDelete.h"
#include "IDEIntroduceVariable.h"
#include "IDEDefinitions.h"
#include "IDEMoveMembers.h"
#include "WindowLib/Table.h"
#include "IDEExtractMethod.h"
#include "IDEDuplicateMatcher.h"
#include "IDEContextActions.h"


#define IDE_EXTRACT_NO_TOKEN	0x7fffffff
#define IDE_EXTRACT_TOO_MANY	"The places ticked would take more than two parameters."


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExtractVariable::Init(void)
{
	szKey.Init();
	szName.Init();
	szBefore.Init();
	szAfter.Init();
	iDeclaredToken = 0;
	bObject = false;
	bArray = false;
	bDeclaredInside = false;
	bHasValue = false;
	bReadInside = false;
	bWrittenInside = false;
	bUsedInside = false;
	bUsedBefore = false;
	bUsedAfter = false;
	bAlone = false;
	uiDeclaration = 0;
	uiDeclarationEnd = 0;
	uiName = 0;
	szDeclaration.Init();
	bConstructed = false;
	bDeclaredBefore = false;
	iRole = IDE_EXTRACT_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExtractVariable::Kill(void)
{
	szDeclaration.Kill();
	szAfter.Kill();
	szBefore.Kill();
	szName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExtraction::Init(void)
{
	bPossible = false;
	szWhyNot.Init();
	szFileName.Init();
	bExpression = false;
	szType.Init();
	uiStart = 0;
	uiEnd = 0;
	szIndent.Init();
	asVariables.Init();
	bReturns = false;
	szFunctionReturn.Init();
	sFunction.Init();
	szClassKey.Init();
	szQualifier.Init();
	szTemplateArguments.Init();
	bBefore = false;
	aszUsed.Init();
	szSuggested.Init();
	bCanBeStatic = false;
	bPointers = false;
	bStatic = false;
	bCompiled = false;
	asLiterals.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExtraction::Kill(void)
{
	size	i;

	KillRecords(&asLiterals);
	szSuggested.Kill();
	aszUsed.Kill();
	szTemplateArguments.Kill();
	szQualifier.Kill();
	szClassKey.Kill();
	sFunction.Kill();
	szFunctionReturn.Kill();
	for (i = 0; i < asVariables.NumElements(); i++)
	{
		asVariables.Get(i)->Kill();
	}
	asVariables.Kill();
	szIndent.Kill();
	szType.Kill();
	szFileName.Kill();
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpLiterals = NULL;
	mpDuplicates = NULL;
	mpsShown = NULL;
	mpapsShown = NULL;
	mszShown = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	M_Pointer(mpNameField);
	M_Pointer(mpSignature);
	M_Pointer(mpError);
	M_Pointer(mpLiterals);
	M_Pointer(mpPointersBox);
	M_Pointer(mpStaticBox);
	M_Pointer(mpDuplicates);
	U_Pointer(mpsShown);
	U_Pointer(mpapsShown);
	U_Pointer(mszShown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Ctrl+Alt+M, as IntelliJ IDEA's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.ExtractMethod", "Extract Method...", "Control+Alt+M", Ptr<CImageCel>(), this, &CIDEExtractMethod::ShowExtract)->SetEnabledCheck(this, &CIDEExtractMethod::CanExtract);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.ExtractMethod"));
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: Extract Method is for an expression or whole
// statements selected in a function's body.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AddContextActions(SIDECaretContext* psContext)
{
	if (psContext->bSelection && psContext->bInFunction && (psContext->bExpression || psContext->bStatements))
	{
		psContext->Offer("Refactor.ExtractMethod");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::CanExtract(void)
{
	size	uiStart;
	size	uiEnd;

	return HasActiveTab() && mpcContent->GetDocuments()->GetEditor()->GetSelection(&uiStart, &uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::Refuse(SIDEExtraction* psDest, const char* szWhyNot)
{
	psDest->bPossible = false;
	psDest->szWhyNot.Set(szWhyNot);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function the selection is in, as its definition is written: what
// it returns, its class, what its name is written after, and, for a
// function template, its parameters as a call names them.  False if it
// can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::FindFunction(CIDERefactorUnit* pcUnit, CCPPSyntaxFunctionDefinition* pcFunction, const char* szText, SIDEExtraction* psDest)
{
	CIDECodeModel*					pcModel;
	CCPPSyntaxName*					pcName;
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntax*						pcParent;
	SCPPSyntaxRange					sRange;
	SIDELocation					sLocation;
	CChars							szKey;
	CChars							szScope;
	CChars							szName;
	const char*						szWhyNot;
	size							uiTemplates;
	size							i;
	int32							iToken;
	uint8							uiKind;
	bool							bRead;

	pcModel = mpcContent->GetCodeModel();
	pcName = pcFunction->mpcDeclarator ? pcFunction->mpcDeclarator->GetName() : NULL;
	if (!pcName || !pcName->GetLast() || !pcUnit->GetTokensRange(pcName->GetLast()->miFirstToken, pcName->GetLast()->miFirstToken, &sRange))
	{
		return false;
	}
	szKey.Init();
	pcModel->GetSymbolAt(psDest->szFileName.Text(), sRange.iLine, sRange.iColumn, &szKey, &uiKind);
	sLocation.Init(psDest->szFileName.Text());
	sLocation.iLine = sRange.iLine;
	sLocation.iColumn = sRange.iColumn;
	sLocation.iLength = sRange.iEndColumn - sRange.iColumn;
	sLocation.uiRole = CPPIR_Definition;
	bRead = mpcContent->GetSignatures()->ReadSite(pcUnit, &sLocation, szKey.Text(), &psDest->sFunction, &szWhyNot);
	sLocation.szFileName.Kill();
	if (!bRead)
	{
		szKey.Kill();
		return false;
	}

	if (psDest->sFunction.bReturn)
	{
		AppendIDERangeText(szText, &psDest->sFunction.sReturn, &psDest->szFunctionReturn);
		psDest->szFunctionReturn.StripWhitespace();
	}
	szScope.Init();
	GetIDESymbolScope(szKey.Text(), &szScope);
	if (!szScope.Empty() && pcModel->GetSymbolKind(szScope.Text(), &uiKind) && (IsCPPClassKind(uiKind)))
	{
		psDest->szClassKey.Set(szScope);
	}
	szScope.Kill();
	szKey.Kill();

	//What its name is written after: its name's text without its own name.
	AppendIDERangeText(szText, &psDest->sFunction.sName, &psDest->szQualifier);
	if (psDest->szQualifier.EndsWith(psDest->sFunction.szOwnName.Text()))
	{
		psDest->szQualifier.SetLength(psDest->szQualifier.Length() - psDest->sFunction.szOwnName.Length());
	}
	else
	{
		psDest->szQualifier.Clear();
	}
	psDest->bBefore = psDest->szClassKey.Empty();

	//A template<...> of its own (not its class template's, which its qualifier's <...> is for): the call names its
	//parameters.
	uiTemplates = 0;
	pcTemplate = NULL;
	for (pcParent = pcFunction->mpcParent; pcParent && (pcParent->GetKind() == CPPS_TemplateDeclaration); pcParent = pcParent->mpcParent)
	{
		pcTemplate = pcTemplate ? pcTemplate : (CCPPSyntaxTemplateDeclaration*)pcParent;
		uiTemplates++;
	}
	if (pcTemplate && (uiTemplates > (psDest->szQualifier.Contains("<") ? (size)1 : (size)0)))
	{
		psDest->szTemplateArguments.Append('<');
		for (i = 0; i < pcTemplate->macpParameters.NumElements(); i++)
		{
			iToken = -1;
			if (pcTemplate->macpParameters.GetPtr(i)->GetKind() == CPPS_TypeParameter)
			{
				iToken = ((CCPPSyntaxTypeParameter*)pcTemplate->macpParameters.GetPtr(i))->miName;
			}
			else if ((pcTemplate->macpParameters.GetPtr(i)->GetKind() == CPPS_Parameter) && ((CCPPSyntaxParameter*)pcTemplate->macpParameters.GetPtr(i))->mpcDeclarator &&
					 ((CCPPSyntaxParameter*)pcTemplate->macpParameters.GetPtr(i))->mpcDeclarator->GetName())
			{
				iToken = ((CCPPSyntaxParameter*)pcTemplate->macpParameters.GetPtr(i))->mpcDeclarator->GetName()->miFirstToken;
			}
			szName.Init();
			if (iToken >= 0)
			{
				pcUnit->AppendTokens(iToken, iToken, &szName);
			}
			psDest->szTemplateArguments.Append((i > 0) ? ", " : "");
			psDest->szTemplateArguments.Append(szName);
			szName.Kill();
		}
		psDest->szTemplateArguments.Append('>');
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function's variables and parameters that the selection (the tokens
// iFirst to iLast, statements of pcBlock; pcBlock is NULL for an
// expression) names or declares, each with how it is used in the
// selection, before it and after it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::FindVariables(CIDERefactorUnit* pcUnit, CCPPSyntaxFunctionDefinition* pcFunction, CCPPSyntax* pcBlock, int32 iFirst, int32 iLast, const char* szText, SIDEExtraction* psDest)
{
	CIDECodeModel*					pcModel;
	CArrayIDEFileRanges				asRanges;
	CArrayIDELocations				asLocations;
	CArrayChars						aszKeys;
	SIDEExtractVariable				sVariable;
	SIDELocation*					psLocation;
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcUse;
	CCPPSyntax*						pcParent;
	CCPPSyntax*						pcLoop;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxBinaryExpression*		pcBinary;
	CCPPSyntaxName*					pcName;
	SPreprocessedToken*				psSource;
	SCPPSyntaxRange					sRange;
	CChars							szType;
	size							uiAt;
	size							i;
	size							j;
	int32							iToken;
	int32							iFirstRead;
	int32							iFirstAssignEnd;
	int32							iLoopFirst;
	int32							iLoopLast;
	uint8							uiKind;
	uint8							uiChanges;
	bool							bPure;

	pcModel = mpcContent->GetCodeModel();

	//The outermost loop the selection is in: what is in it comes after the selection too.
	pcLoop = NULL;
	for (pcParent = pcUnit->FindNodeOfTokens(iFirst, iFirst); pcParent && (pcParent != pcFunction); pcParent = pcParent->mpcParent)
	{
		if (((pcParent->GetKind() == CPPS_WhileStatement) || (pcParent->GetKind() == CPPS_ForStatement) || (pcParent->GetKind() == CPPS_DoStatement) || (pcParent->GetKind() == CPPS_RangeForStatement)) &&
			!((pcParent->miFirstToken >= iFirst) && (pcParent->miLastToken <= iLast)))
		{
			pcLoop = pcParent;
		}
	}
	iLoopFirst = pcLoop ? pcLoop->miFirstToken : -1;
	iLoopLast = pcLoop ? pcLoop->miLastToken : -1;

	asRanges.Init();
	asRanges.Add()->Init(psDest->szFileName.Text(), psDest->sFunction.sAll.iLine, psDest->sFunction.sAll.iColumn, psDest->sFunction.sAll.iEndLine, psDest->sFunction.sAll.iEndColumn);
	aszKeys.Init();
	pcModel->FindSymbolsDeclaredIn(&asRanges, &aszKeys);
	KillIDEFileRanges(&asRanges);
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		asLocations.Init();
		if ((aszKeys.GetText(i)[0] != '@') || !pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiKind) || ((uiKind != CPPSK_Variable) && (uiKind != CPPSK_Parameter)))
		{
			KillIDELocations(&asLocations);
			continue;
		}
		sVariable.Init();
		sVariable.szKey.Set(aszKeys.GetText(i));
		GetIDESymbolName(aszKeys.GetText(i), &sVariable.szName);
		iFirstRead = IDE_EXTRACT_NO_TOKEN;
		iFirstAssignEnd = IDE_EXTRACT_NO_TOKEN;
		for (j = 0; j < asLocations.NumElements(); j++)
		{
			psLocation = asLocations.Get(j);
			if (StringInsensitiveCompare(psLocation->szFileName.Text(), psDest->szFileName.Text()) != 0)
			{
				continue;
			}
			iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
			pcNode = pcUnit->FindNodeOfTokens(iToken, iToken);
			if (!pcNode)
			{
				continue;
			}
			if (psLocation->uiRole != CPPIR_Reference)
			{
				//Its declaration: what is written before its name and after it, and whether it is an object.
				sVariable.iDeclaredToken = iToken;
				sVariable.bDeclaredInside = (iToken >= iFirst) && (iToken <= iLast);
				pcDeclarator = pcUnit->FindOutermostDeclarator(pcNode);
				pcName = pcDeclarator ? pcDeclarator->GetName() : NULL;
				pcParent = pcUnit->FindDeclarationOf(pcDeclarator, &pcInit);
				pcSpecifiers = NULL;
				pcDeclaration = NULL;
				if (pcParent && (pcParent->GetKind() == CPPS_SimpleDeclaration))
				{
					pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcParent;
					pcSpecifiers = pcDeclaration->mpcSpecifiers;
					sVariable.bHasValue = pcInit && (pcInit->meInitializer != CPPI_None);
				}
				else if (pcParent && (pcParent->GetKind() == CPPS_Parameter))
				{
					pcSpecifiers = ((CCPPSyntaxParameter*)pcParent)->mpcSpecifiers;
					sVariable.bHasValue = true;
				}
				if (!pcName || !pcSpecifiers || (pcSpecifiers->miFirstToken < 0) || !pcUnit->GetTokensRange(pcSpecifiers->miFirstToken, pcName->miFirstToken - 1, &sRange))
				{
					continue;
				}
				if (pcDeclaration && (pcDeclaration->macpDeclarators.NumElements() > 1) && (pcDeclaration->macpDeclarators.GetPtr(0) != pcInit) &&
					pcUnit->GetTokensRange(pcSpecifiers->miFirstToken, pcSpecifiers->miLastToken, &sRange))
				{
					//Not the first of its declaration (int iX, iY;): the specifiers and its own * or &, not the
					//declarators before it (before, iY's type was "int iX,").
					AppendIDERangeText(szText, &sRange, &sVariable.szBefore);
					if ((pcDeclarator->miFirstToken < pcName->miFirstToken) && pcUnit->GetTokensRange(pcDeclarator->miFirstToken, pcName->miFirstToken - 1, &sRange))
					{
						AppendIDERangeText(szText, &sRange, &sVariable.szBefore);
					}
				}
				else
				{
					AppendIDERangeText(szText, &sRange, &sVariable.szBefore);
				}
				sVariable.szBefore.StripWhitespace();
				if ((pcDeclarator->miLastToken > pcName->miLastToken) && pcUnit->GetTokensRange(pcName->miLastToken + 1, pcDeclarator->miLastToken, &sRange))
				{
					AppendIDERangeText(szText, &sRange, &sVariable.szAfter);
					sVariable.bArray = true;
				}
				if (pcSpecifiers->mpcType && (pcDeclarator->macpPrefix.NumElements() == 0) && !sVariable.bArray)
				{
					for (iToken = pcSpecifiers->mpcType->miFirstToken; (iToken <= pcSpecifiers->mpcType->miLastToken) && (pcUnit->IsToken(iToken, "struct") || pcUnit->IsToken(iToken, "class")); iToken++)
					{
					}
					psSource = pcUnit->GetTokeniser()->GetSource(pcUnit->GetTokeniser()->Get((size)iToken));
					szType.Init();
					sVariable.bObject = pcModel->GetSymbolAt(psDest->szFileName.Text(), psSource->iLine, psSource->iColumn, &szType, &uiKind) && (IsCPPClassKind(uiKind));
					szType.Kill();
				}
				pcParent = (pcDeclaration && pcDeclaration->mpcParent && (pcDeclaration->mpcParent->GetKind() == CPPS_DeclarationStatement)) ? pcDeclaration->mpcParent : NULL;
				if (pcParent && (pcDeclaration->macpDeclarators.NumElements() == 1) && pcUnit->GetRange(pcParent, &sRange))
				{
					sVariable.bAlone = true;
					sVariable.uiDeclaration = FindIDETextOffset(szText, sRange.iLine, sRange.iColumn);
					sVariable.uiDeclarationEnd = FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn);
					sVariable.bConstructed = pcInit && (pcInit->meInitializer != CPPI_None) && ((pcInit->meInitializer != CPPI_Equals) || sVariable.bObject || sVariable.bArray);
					if (pcUnit->GetTokensRange(pcName->miFirstToken, pcDeclarator->miLastToken, &sRange))
					{
						sVariable.uiName = FindIDETextOffset(szText, sRange.iLine, sRange.iColumn);
						sVariable.szDeclaration.AppendSubString(szText, sVariable.uiDeclaration, FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn));
					}
				}
				continue;
			}

			if ((iToken < iFirst) || (iToken > iLast))
			{
				sVariable.bUsedBefore = sVariable.bUsedBefore || (iToken < iFirst);
				sVariable.bUsedAfter = sVariable.bUsedAfter || (iToken > iLast) || ((iToken >= iLoopFirst) && (iToken <= iLoopLast));
				continue;
			}

			//In the selection: read, or changed (the compiler says how), or only given a value.
			sVariable.bUsedInside = true;
			pcUse = pcUnit->FindAncestor(pcNode, CPPS_IdExpression);
			if (!pcUse)
			{
				sVariable.bWrittenInside = true;
				iFirstRead = (iToken < iFirstRead) ? iToken : iFirstRead;
				continue;
			}
			while (pcUse->mpcParent && (pcUse->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
			{
				pcUse = pcUse->mpcParent;
			}
			uiChanges = pcUnit->GetPass()->FindChanges(pcUse);
			pcBinary = (pcUse->mpcParent && (pcUse->mpcParent->GetKind() == CPPS_BinaryExpression)) ? (CCPPSyntaxBinaryExpression*)pcUse->mpcParent : NULL;
			bPure = pcBinary && (pcBinary->meOperator == CT_Assignment) && (pcBinary->mpcLeft == pcUse);
			sVariable.bWrittenInside = sVariable.bWrittenInside || bPure || (uiChanges != 0);
			if (!bPure)
			{
				iFirstRead = (iToken < iFirstRead) ? iToken : iFirstRead;
			}
			else if (pcBlock && pcBinary->mpcParent && (pcBinary->mpcParent->GetKind() == CPPS_ExpressionStatement) && (pcBinary->mpcParent->mpcParent == pcBlock))
			{
				//A statement of the selection itself gives it its value: what reads it after that statement reads that.
				iFirstAssignEnd = (pcBinary->mpcParent->miLastToken < iFirstAssignEnd) ? pcBinary->mpcParent->miLastToken : iFirstAssignEnd;
			}
		}
		KillIDELocations(&asLocations);
		//Read by the selection: unless a statement of the selection gives it a value first, or nothing before the
		//selection could have given it one (then what the selection reads is what the selection wrote).
		sVariable.bReadInside = (iFirstRead != IDE_EXTRACT_NO_TOKEN) && !((iFirstAssignEnd != IDE_EXTRACT_NO_TOKEN) && (iFirstRead > iFirstAssignEnd)) &&
								(sVariable.bHasValue || sVariable.bUsedBefore || sVariable.bDeclaredInside);
		if ((sVariable.bUsedInside || sVariable.bDeclaredInside) && !sVariable.szBefore.Empty())
		{
			for (uiAt = 0; (uiAt < psDest->asVariables.NumElements()) && (psDest->asVariables.Get(uiAt)->iDeclaredToken < sVariable.iDeclaredToken); uiAt++)
			{
			}
			psDest->asVariables.InsertAt(&sVariable, uiAt);
		}
		else
		{
			sVariable.Kill();
		}
	}
	aszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Why a variable the selection declares can't be declared before the call
// instead, NULL if it can: the new function can only assign to it.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEExtractMethod::FindDeclaredBeforeRefusal(SIDEExtractVariable* psVariable)
{
	const char*	szStar;

	if (psVariable->bConstructed)
	{
		return "it is made with a value the new function couldn't assign to it";
	}
	if (!psVariable->bAlone)
	{
		return "it is declared with others";
	}
	if (psVariable->szBefore.EndsWith("&"))
	{
		return "it is a reference";
	}
	if (ContainsWholeWord(psVariable->szBefore.Text(), "static"))
	{
		return "it is static";
	}
	if (ContainsWholeWord(psVariable->szBefore.Text(), "auto"))
	{
		return "its type is what its value has";
	}
	szStar = strrchr(psVariable->szBefore.Text(), '*');
	if (psVariable->bHasValue && ContainsWholeWord(szStar ? szStar : psVariable->szBefore.Text(), "const"))
	{
		return "it is const";
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What each variable is to the new function (see the class's comment).
// It is refused if one the selection declares is used after it, isn't the
// one thing returned, and can't be declared before the call.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::ChooseRoles(SIDEExtraction* psDest)
{
	SIDEExtractVariable*	psVariable;
	size					uiOutputs;
	const char*				szWhyNot;
	size					i;
	bool					bOutput;

	uiOutputs = 0;
	for (i = 0; i < psDest->asVariables.NumElements(); i++)
	{
		psVariable = psDest->asVariables.Get(i);
		uiOutputs += ((psVariable->bWrittenInside || psVariable->bDeclaredInside) && psVariable->bUsedAfter) ? 1 : 0;
	}
	for (i = 0; i < psDest->asVariables.NumElements(); i++)
	{
		psVariable = psDest->asVariables.Get(i);
		bOutput = (psVariable->bWrittenInside || psVariable->bDeclaredInside) && psVariable->bUsedAfter;
		if (bOutput && (uiOutputs == 1) && !psVariable->bObject && !psVariable->bArray && !psDest->bExpression && !psDest->bReturns)
		{
			psVariable->iRole = IDE_EXTRACT_RETURNED;
		}
		else if (bOutput && psVariable->bDeclaredInside)
		{
			szWhyNot = FindDeclaredBeforeRefusal(psVariable);
			if (szWhyNot)
			{
				psDest->bPossible = false;
				psDest->szWhyNot.Set(psVariable->szName);
				psDest->szWhyNot.Append(" is declared in the selection and used after it, it isn't the one thing the new function could return, and it can't be declared before the call: ")->Append(szWhyNot);
				return;
			}
			//Its class may have no constructor it can be declared by alone.
			psVariable->iRole = IDE_EXTRACT_REFERENCE;
			psVariable->bDeclaredBefore = true;
			psDest->bCompiled = true;
		}
		else if (bOutput)
		{
			psVariable->iRole = IDE_EXTRACT_REFERENCE;
		}
		else if (psVariable->bDeclaredInside)
		{
			psVariable->iRole = IDE_EXTRACT_NONE;
		}
		else if (psVariable->bReadInside || psVariable->bArray)
		{
			psVariable->iRole = psVariable->bObject ? IDE_EXTRACT_REFERENCE : IDE_EXTRACT_VALUE;
		}
		else if (psVariable->bObject)
		{
			//An object the selection only changes: it may be read through a call the syntax can't see into.
			psVariable->iRole = (psVariable->bUsedBefore || psVariable->bUsedAfter || !psVariable->bAlone) ? IDE_EXTRACT_REFERENCE : IDE_EXTRACT_MOVED;
		}
		else
		{
			psVariable->iRole = (!psVariable->bUsedBefore && !psVariable->bUsedAfter && psVariable->bAlone) ? IDE_EXTRACT_MOVED : IDE_EXTRACT_DECLARED;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What Extract Method has to work with, for the active editor's
// selection.  False if nothing is selected; psDest->bPossible says
// whether it can be a function, szWhyNot why not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::FindExtraction(SIDEExtraction* psDest)
{
	Ptr<CIDEEditorTab>	pTab;
	size				uiStart;
	size				uiEnd;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !pTab->GetEditor()->GetSelection(&uiStart, &uiEnd))
	{
		return false;
	}
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	return FindExtractionIn(pTab->GetFileName(), pTab->GetEditor()->GetText(), uiStart, uiEnd, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// What Extract Method finds for a range of a file's text.  An expression
// has to be the active editor's selection (its type is what Introduce
// Variable finds for that).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::FindExtractionIn(const char* szFileName, const char* szText, size uiStart, size uiEnd, SIDEExtraction* psDest)
{
	CIDERefactorUnit				cUnit;
	SIDEIntroduction				sIntroduction;
	CCPPSyntax*						pcStart;
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcParent;
	CCPPSyntaxCompoundStatement*	pcBlock;
	CCPPSyntaxCompoundStatement*	pcCandidate;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CIDEExitFinder					cExits;
	SPreprocessedToken*				psSource;
	SCPPSyntaxRange					sRange;
	CChars							szName;
	size							uiFirstStatement;
	size							uiLastStatement;
	size							i;
	size							j;
	int32							iLine;
	int32							iColumn;
	int32							iEndLine;
	int32							iEndColumn;
	int32							iFirst;
	int32							iLast;
	int32							iToken;

	psDest->szFileName.Set(szFileName);
	cUnit.Init();
	if (!cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), szFileName, true) || !cUnit.IsChecked())
	{
		cUnit.Kill();
		return Refuse(psDest, "the file doesn't compile as it is: the compiler has to say how the selection uses its variables");
	}
	FindIDELineColumn(szText, uiStart, &iLine, &iColumn);
	FindIDELineColumn(szText, uiEnd, &iEndLine, &iEndColumn);
	if (!cUnit.FindTokensIn(iLine, iColumn, iEndLine, iEndColumn, &iFirst, &iLast))
	{
		cUnit.Kill();
		return Refuse(psDest, "nothing of the file's is selected");
	}
	pcStart = cUnit.FindNodeOfTokens(iFirst, iFirst);
	pcFunction = pcStart ? (CCPPSyntaxFunctionDefinition*)cUnit.FindAncestor(pcStart, CPPS_FunctionDefinition) : NULL;
	if (!pcFunction || !pcFunction->mpcBody || (pcFunction->mpcBody->GetKind() != CPPS_CompoundStatement) || (iFirst <= pcFunction->mpcBody->miFirstToken) || (iLast >= pcFunction->mpcBody->miLastToken))
	{
		cUnit.Kill();
		return Refuse(psDest, "the selection isn't in a function's body");
	}

	//An expression, or statements of one block.
	pcNode = cUnit.FindNodeOfTokens(iFirst, iLast);
	while (pcNode && !cUnit.IsExpression(pcNode) && pcNode->mpcParent && (pcNode->mpcParent->miFirstToken == iFirst) && (pcNode->mpcParent->miLastToken == iLast))
	{
		pcNode = pcNode->mpcParent;
	}
	pcBlock = NULL;
	uiFirstStatement = 0;
	uiLastStatement = 0;
	psDest->bPossible = true;
	if (pcNode && cUnit.IsExpression(pcNode) && (pcNode->miFirstToken == iFirst) && (pcNode->miLastToken == iLast))
	{
		psDest->bExpression = true;
		sIntroduction.Init();
		if (!mpcContent->GetIntroduceVariable()->FindIntroduction(&sIntroduction) || !sIntroduction.bPossible)
		{
			Refuse(psDest, sIntroduction.szWhyNot.Empty() ? "the expression's type can't be had" : sIntroduction.szWhyNot.Text());
		}
		else
		{
			psDest->szType.Set(sIntroduction.szType);
			cUnit.GetRange(pcNode, &sRange);
			FindIDERangeOffsets(szText, &sRange, &psDest->uiStart, &psDest->uiEnd);
		}
		sIntroduction.Kill();
	}
	else
	{
		for (pcParent = pcStart; pcParent && !pcBlock && (pcParent != pcFunction->mpcParent); pcParent = pcParent->mpcParent)
		{
			if (pcParent->GetKind() != CPPS_CompoundStatement)
			{
				continue;
			}
			pcCandidate = (CCPPSyntaxCompoundStatement*)pcParent;
			for (i = 0; !pcBlock && (i < pcCandidate->macpStatements.NumElements()); i++)
			{
				if (pcCandidate->macpStatements.GetPtr(i)->miFirstToken != iFirst)
				{
					continue;
				}
				for (j = i; !pcBlock && (j < pcCandidate->macpStatements.NumElements()); j++)
				{
					if (pcCandidate->macpStatements.GetPtr(j)->miLastToken == iLast)
					{
						pcBlock = pcCandidate;
						uiFirstStatement = i;
						uiLastStatement = j;
					}
				}
			}
		}
		if (!pcBlock || !cUnit.GetTokensRange(iFirst, iLast, &sRange))
		{
			Refuse(psDest, "the selection isn't an expression, or whole statements of one block");
		}
		else if (SkipSourceBlanks(szText, FindIDETextOffset(szText, sRange.iLine, 0)) < FindIDETextOffset(szText, sRange.iLine, sRange.iColumn))
		{
			//The line's code before it would be written again with the call.
			Refuse(psDest, "the statements start after other code on their line");
		}
		else
		{
			psDest->uiStart = FindIDETextOffset(szText, sRange.iLine, 0);
			psDest->uiEnd = FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn);
			psDest->szIndent.AppendSubString(szText, psDest->uiStart, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn));

			//How it leaves.
			cExits.muiReturns = 0;
			cExits.mbLeaves = false;
			cExits.miLoops = 0;
			cExits.miSwitches = 0;
			for (i = uiFirstStatement; i <= uiLastStatement; i++)
			{
				cExits.Look(pcBlock->macpStatements.GetPtr(i));
			}
			if (cExits.mbLeaves)
			{
				Refuse(psDest, "it leaves by a break, a continue or a goto that a function of it couldn't make (or has a label)");
			}
			else if ((cExits.muiReturns > 0) && !CIDEExitFinder::EndsLeaving(pcBlock->macpStatements.GetPtr(uiLastStatement)))
			{
				Refuse(psDest, "it returns from the function part of the way through: a selection that returns must end with a return (or a throw)");
			}
			psDest->bReturns = (cExits.muiReturns > 0);
		}
	}

	if (psDest->bPossible && !FindFunction(&cUnit, pcFunction, szText, psDest))
	{
		Refuse(psDest, "the function it is in can't be read (a macro makes it)");
	}
	if (psDest->bPossible)
	{
		FindVariables(&cUnit, pcFunction, pcBlock, iFirst, iLast, szText, psDest);
		ChooseRoles(psDest);
	}
	if (psDest->bPossible)
	{
		psDest->bCanBeStatic = !psDest->szClassKey.Empty() && !FindObjectUse(psDest, szText);
	}
	if (psDest->bPossible)
	{
		for (iToken = 0; (size)iToken < cUnit.GetTokeniser()->NumTokens(); iToken++)
		{
			psSource = cUnit.GetTokeniser()->GetSource(cUnit.GetTokeniser()->Get((size)iToken));
			if ((psSource->pcFile == cUnit.GetFile()) && cUnit.GetTokeniser()->Get((size)iToken)->IsIdentifier())
			{
				szName.Init();
				szName.Append(psSource->szText, psSource->uiLength);
				psDest->aszUsed.AddIfUnique(szName.Text());
				szName.Kill();
			}
		}
		SuggestName(&cUnit, psDest->bExpression ? pcNode : NULL, pcBlock, uiFirstStatement, uiLastStatement, psDest);
	}
	cUnit.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The calls in the code to extract, but for those of a lambda in it.
//
//////////////////////////////////////////////////////////////////////////
class CIDECallFinder : public CCPPSyntaxChildVisitor
{
public:
	CCPPSyntax*	mpcCall;
	size		muiCalls;

	void	Visit(CCPPSyntax* pcChild) override	{ Look(pcChild); }

	void	Look(CCPPSyntax* pcNode)
	{
		if (pcNode->GetKind() == CPPS_LambdaExpression)
		{
			return;
		}
		if (pcNode->GetKind() == CPPS_CallExpression)
		{
			mpcCall = pcNode;
			muiCalls++;
		}
		pcNode->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A name without its own prefix, an m and lower case letters before a
// capital: "miLevel" is "Level".  Nothing for one that has no capital
// after it ("i", "level"), which says too little.
//
//////////////////////////////////////////////////////////////////////////
static void AppendIDEBareName(const char* szName, CChars* pszDest)
{
	while ((*szName >= 'a') && (*szName <= 'z'))
	{
		szName++;
	}
	if ((*szName >= 'A') && (*szName <= 'Z'))
	{
		pszDest->Append(szName);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The name a call gives: its function's, and what it is called on, which
// goes after the function's first word if there is more of it
// ("mcGauge.Fill(3)" gives FillGauge, "mcGauge.GetLevel()" GetGaugeLevel).
// False if its function isn't named by a name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::AppendCallName(CIDERefactorUnit* pcUnit, CCPPSyntax* pcCall, CChars* pszDest)
{
	CCPPSyntax*	pcCallee;
	CChars		szFunction;
	CChars		szObject;
	CChars		szBare;
	size		uiWord;
	bool		bResult;

	pcCallee = ((CCPPSyntaxCallExpression*)pcCall)->mpcCallee->WithoutParentheses();
	if ((pcCallee->GetKind() != CPPS_IdExpression) && (pcCallee->GetKind() != CPPS_MemberExpression))
	{
		return false;
	}
	szFunction.Init();
	pcUnit->AppendTokens(pcCallee->miLastToken, pcCallee->miLastToken, &szFunction);
	bResult = IsIDEName(szFunction.Text());
	if (bResult)
	{
		szObject.Init();
		szBare.Init();
		if ((pcCallee->GetKind() == CPPS_MemberExpression) && (pcCallee->miLastToken - pcCallee->miFirstToken >= 2))
		{
			pcUnit->AppendTokens(pcCallee->miLastToken - 2, pcCallee->miLastToken - 2, &szObject);
			AppendIDEBareName(szObject.Text(), &szBare);
		}
		for (uiWord = 1; (uiWord < szFunction.Length()) && !((szFunction.Text()[uiWord] >= 'A') && (szFunction.Text()[uiWord] <= 'Z')); uiWord++)
		{
		}
		pszDest->AppendSubString(szFunction.Text(), 0, uiWord);
		pszDest->Append(szBare);
		pszDest->Append(&szFunction.Text()[uiWord]);
		szBare.Kill();
		szObject.Kill();
	}
	szFunction.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A name for the new function, which nothing in the file has: from what it
// returns (a variable, or an expression, as Introduce Variable names one),
// or else from the one call it makes.  None if neither says one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::SuggestName(CIDERefactorUnit* pcUnit, CCPPSyntax* pcExpression, CCPPSyntaxCompoundStatement* pcBlock, size uiFirst, size uiLast, SIDEExtraction* psDest)
{
	CIDECallFinder	cCalls;
	CCPPSyntax*		pcReturned;
	CCPPSyntax*		pcLast;
	CChars			szReturned;
	CChars			szType;
	CChars			szBase;
	size			i;
	int				iNumber;

	//What it returns.
	szReturned.Init();
	szType.Init();
	pcReturned = pcExpression;
	if (psDest->bReturns)
	{
		pcLast = pcBlock->macpStatements.GetPtr(uiLast);
		pcReturned = (pcLast->GetKind() == CPPS_ReturnStatement) ? ((CCPPSyntaxReturnStatement*)pcLast)->mpcValue : NULL;
	}
	if (pcReturned)
	{
		pcReturned = pcReturned->WithoutParentheses();
		if ((pcReturned->GetKind() == CPPS_IdExpression) || (pcReturned->GetKind() == CPPS_MemberExpression))
		{
			pcUnit->AppendTokens(pcReturned->miLastToken, pcReturned->miLastToken, &szReturned);
			szType.Set(psDest->bReturns ? psDest->szFunctionReturn : psDest->szType);
		}
	}
	for (i = 0; !pcReturned && (i < psDest->asVariables.NumElements()); i++)
	{
		if (psDest->asVariables.Get(i)->iRole == IDE_EXTRACT_RETURNED)
		{
			szReturned.Set(psDest->asVariables.Get(i)->szName);
			szType.Set(psDest->asVariables.Get(i)->szBefore);
		}
	}
	szBase.Init();
	AppendIDEBareName(szReturned.Text(), &szBase);
	if (!szBase.Empty())
	{
		psDest->szSuggested.Append(szType.Equals("bool") ? "Is" : "Get")->Append(szBase);
	}
	else
	{
		cCalls.mpcCall = NULL;
		cCalls.muiCalls = 0;
		if (pcExpression)
		{
			cCalls.Look(pcExpression);
		}
		for (i = uiFirst; pcBlock && (i <= uiLast); i++)
		{
			cCalls.Look(pcBlock->macpStatements.GetPtr(i));
		}
		if (cCalls.muiCalls == 1)
		{
			AppendCallName(pcUnit, cCalls.mpcCall, &psDest->szSuggested);
		}
	}

	//The file may have the name already: the call's own function has, where it is called on nothing.
	szBase.Set(psDest->szSuggested);
	for (iNumber = 2; !szBase.Empty() && GetNameProblem(psDest, psDest->szSuggested.Text()); iNumber++)
	{
		psDest->szSuggested.Set(szBase);
		psDest->szSuggested.Append(iNumber);
	}
	szBase.Kill();
	szType.Kill();
	szReturned.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Why the new function can't have a name, NULL if it can.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEExtractMethod::GetNameProblem(SIDEExtraction* psExtraction, const char* szName)
{
	if (!IsIDEName(szName))
	{
		return "It isn't a name.";
	}
	if (psExtraction->aszUsed.Contains(szName))
	{
		return "The file uses that name already.";
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a variable is given to the new function by pointer: pointers
// are asked for, it would be given by reference (it isn't an array,
// which is a pointer already), statements are selected (an expression's
// uses stay as they are written), and "p" before its name isn't a name
// the file has.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::IsPointer(SIDEExtraction* psExtraction, SIDEExtractVariable* psVariable)
{
	CChars	szName;
	bool	bFree;

	if (!psExtraction->bPointers || psExtraction->bExpression || (psVariable->iRole != IDE_EXTRACT_REFERENCE) || psVariable->bArray)
	{
		return false;
	}
	szName.Init("p");
	szName.Append(psVariable->szName);
	bFree = psExtraction->aszUsed.GetIndex(szName.Text()) == ARRAY_ELEMENT_NOT_FOUND;
	szName.Kill();
	return bFree;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the new function is given anything by pointer; or, bIfAsked,
// whether it would be if pointers were asked for (the dialog's tick is
// for those).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::HasPointers(SIDEExtraction* psExtraction, bool bIfAsked)
{
	size	i;
	bool	bAsked;
	bool	bHas;

	bAsked = psExtraction->bPointers;
	psExtraction->bPointers = bAsked || bIfAsked;
	bHas = false;
	for (i = 0; !bHas && (i < psExtraction->asVariables.NumElements()); i++)
	{
		bHas = IsPointer(psExtraction, psExtraction->asVariables.Get(i));
	}
	psExtraction->bPointers = bAsked;
	return bHas;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anything the selection declares is declared before the call.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::HasDeclaredBefore(SIDEExtraction* psExtraction)
{
	size	i;

	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		if (psExtraction->asVariables.Get(i)->bDeclaredBefore)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The declarations written before the call, a line each and a blank one,
// without the values they had.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendDeclaredBefore(SIDEExtraction* psExtraction, CChars* pszDest)
{
	size	i;

	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		if (psExtraction->asVariables.Get(i)->bDeclaredBefore)
		{
			pszDest->Append(psExtraction->szIndent)->Append(psExtraction->asVariables.Get(i)->szDeclaration)->Append(";\n");
		}
	}
	if (HasDeclaredBefore(psExtraction))
	{
		pszDest->Append('\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the selection uses the object of the function it is in: it
// names this, or a field or a member function of its class (or of a base
// class) that isn't static.  A function that doesn't can be static.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::FindObjectUse(SIDEExtraction* psDest, const char* szText)
{
	CIDECodeModel*		pcModel;
	CArrayIDEFileRanges	asRanges;
	CArrayChars			aszKeys;
	CArrayChars			aszClasses;
	CChars				szScope;
	CChars				szName;
	CChars				szScopeName;
	const char*			szFound;
	size				i;
	int32				iLine;
	int32				iColumn;
	int32				iEndLine;
	int32				iEndColumn;
	uint8				uiKind;
	bool				bUses;

	//this, as a word of the selection.
	bUses = false;
	for (szFound = strstr(&szText[psDest->uiStart], "this"); szFound && ((size)(szFound - szText) + 4 <= psDest->uiEnd) && !bUses; szFound = strstr(szFound + 1, "this"))
	{
		bUses = ((szFound == szText) || !IsAsciiNameCharacter(szFound[-1])) && !IsAsciiNameCharacter(szFound[4]);
	}
	if (bUses)
	{
		return true;
	}

	//The selection's lines and columns, for the index.
	FindIDELineColumn(szText, psDest->uiStart, &iLine, &iColumn);
	FindIDELineColumn(szText, psDest->uiEnd, &iEndLine, &iEndColumn);

	pcModel = mpcContent->GetCodeModel();
	aszClasses.Init();
	aszClasses.Add(psDest->szClassKey.Text());
	pcModel->FindClassBases(psDest->szClassKey.Text(), true, &aszClasses);
	asRanges.Init();
	asRanges.Add()->Init(psDest->szFileName.Text(), iLine, iColumn, iEndLine, iEndColumn);
	aszKeys.Init();
	pcModel->FindSymbolsUsedIn(&asRanges, &aszKeys);
	for (i = 0; !bUses && (i < aszKeys.NumElements()); i++)
	{
		szScope.Init();
		szName.Init();
		szScopeName.Init();
		GetIDESymbolScope(aszKeys.GetText(i), &szScope);
		GetIDESymbolName(aszKeys.GetText(i), &szName);
		GetIDESymbolName(szScope.Text(), &szScopeName);
		if ((aszClasses.GetIndex(szScope.Text()) != ARRAY_ELEMENT_NOT_FOUND) && !szName.Equals(szScopeName.Text()) && pcModel->GetSymbolKind(aszKeys.GetText(i), &uiKind) &&
			((uiKind == CPPSK_Field) || IsCPPFunctionKind(uiKind)))
		{
			bUses = !mpcContent->GetMemberQualifier()->IsDeclaredWith(aszKeys.GetText(i), "static");
		}
		szScopeName.Kill();
		szName.Kill();
		szScope.Kill();
	}
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);
	aszClasses.Kill();
	return bUses;
}


//////////////////////////////////////////////////////////////////////////
//
// A word of a text made another, where it stands alone and isn't a
// member's name (after . or -> or ::), nor in a comment or a string.
//
//////////////////////////////////////////////////////////////////////////
static void RenameIDEWord(CChars* pszText, const char* szOld, const char* szNew)
{
	CChars		szResult;
	const char*	szText;
	size		uiOld;
	size		uiFrom;
	size		uiAt;
	size		uiNext;
	size		uiBefore;
	size		uiLength;

	uiOld = strlen(szOld);
	szText = pszText->Text();
	uiLength = pszText->Length();
	szResult.Init();
	uiFrom = 0;
	for (uiAt = 0; uiAt < uiLength; uiAt = uiNext)
	{
		uiNext = uiAt;
		if (SkipSourceNonCode(szText, uiLength, &uiNext) != SOURCE_SKIPPED_NOTHING)
		{
			continue;
		}
		if (!IsAsciiNameCharacter(szText[uiAt]))
		{
			uiNext = uiAt + 1;
			continue;
		}
		uiNext = FindIDENameEnd(szText, uiAt);
		if ((uiNext - uiAt != uiOld) || (strncmp(&szText[uiAt], szOld, uiOld) != 0))
		{
			continue;
		}
		uiBefore = SkipIDEBlanksBack(szText, uiAt);
		if (((uiBefore > 0) && (szText[uiBefore - 1] == '.')) || ((uiBefore > 1) && (szText[uiBefore - 1] == '>') && (szText[uiBefore - 2] == '-')) ||
			((uiBefore > 1) && (szText[uiBefore - 1] == ':') && (szText[uiBefore - 2] == ':')))
		{
			continue;
		}
		szResult.AppendSubString(szText, uiFrom, uiAt);
		szResult.Append(szNew);
		uiFrom = uiAt + uiOld;
	}
	szResult.Append(&szText[uiFrom]);
	pszText->Set(szResult.Text());
	szResult.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The selected statements as the new function has them where they change:
// a literal that is another in a copy is its parameter's name, the
// declaration of one declared before the call is gone ("int iLow = 0;" is
// "iLow = 0;"), and where it
// is given variables by pointer each use of one is rewritten as a
// pointer's is (CIDEConvertPointer::ConvertUsesIn: "iLow = 0" is "*piLow = 0",
// "sOther.iAt" is "psOther->iAt", "&sOther" is "psOther") and named by
// the pointer's name.  False, with why, if a use can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::AppendChangedBody(SIDEExtraction* psExtraction, CChars* pszSelected, CChars* pszWhyNot)
{
	CIDEFileEdits			cScratch;
	CIDETextEdits*			pcEdits;
	SIDEExtractVariable*	psVariable;
	CChars					szConverted;
	CChars					szPointer;
	const char*				szText;
	size					uiStart;
	size					uiEnd;
	size					i;
	bool					bResult;

	cScratch.Init(mpcContent);
	szText = cScratch.GetText(psExtraction->szFileName.Text());
	bResult = (szText != NULL);
	for (i = 0; bResult && (i < psExtraction->asVariables.NumElements()); i++)
	{
		psVariable = psExtraction->asVariables.Get(i);
		if (IsPointer(psExtraction, psVariable))
		{
			bResult = mpcContent->GetConvertPointer()->ConvertUsesIn(psVariable->szKey.Text(), psExtraction->szFileName.Text(), psExtraction->uiStart, psExtraction->uiEnd, false, &cScratch, pszWhyNot);
			if (!bResult)
			{
				pszWhyNot->Insert(0, " can't be given by pointer: ");
				pszWhyNot->Insert(0, psVariable->szName.Text());
			}
		}
	}
	if (bResult)
	{
		pcEdits = cScratch.GetEdits(psExtraction->szFileName.Text());
		ReplaceIDELiterals(&psExtraction->asLiterals, szText, pcEdits);
		for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
		{
			psVariable = psExtraction->asVariables.Get(i);
			if (psVariable->bDeclaredBefore && psVariable->bHasValue)
			{
				pcEdits->Replace(psVariable->uiDeclaration, psVariable->uiName, IsPointer(psExtraction, psVariable) ? "*" : "");
			}
			else if (psVariable->bDeclaredBefore)
			{
				uiStart = psVariable->uiDeclaration;
				uiEnd = psVariable->uiDeclarationEnd;
				ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
				pcEdits->Replace(uiStart, uiEnd, "");
			}
		}
		szConverted.Init();
		pcEdits->ApplyTo(szText, &szConverted);
		pszSelected->Clear();
		pszSelected->AppendSubString(szConverted.Text(), pcEdits->AdjustPosition(psExtraction->uiStart), pcEdits->AdjustPosition(psExtraction->uiEnd));
		szConverted.Kill();
		if (HasDeclaredBefore(psExtraction))
		{
			//The blank line that kept the declarations from the statements.
			uiStart = SkipIDEWhiteSpace(pszSelected->Text(), 0);
			pszSelected->RemoveFromStart(SkipIDEBlanksBack(pszSelected->Text(), uiStart));
		}
		for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
		{
			psVariable = psExtraction->asVariables.Get(i);
			if (IsPointer(psExtraction, psVariable))
			{
				szPointer.Init("p");
				szPointer.Append(psVariable->szName);
				RenameIDEWord(pszSelected, psVariable->szName.Text(), szPointer.Text());
				szPointer.Kill();
			}
		}
	}
	cScratch.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What the new function returns: the expression's type, what the
// function it is in returns (a selection that returns), the returned
// variable's type, or void.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendReturnType(SIDEExtraction* psExtraction, CChars* pszDest)
{
	size	i;

	if (psExtraction->bExpression)
	{
		pszDest->Append(psExtraction->szType);
		return;
	}
	if (psExtraction->bReturns)
	{
		pszDest->Append(psExtraction->szFunctionReturn.Empty() ? "void" : psExtraction->szFunctionReturn.Text());
		return;
	}
	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		if (psExtraction->asVariables.Get(i)->iRole == IDE_EXTRACT_RETURNED)
		{
			pszDest->Append(psExtraction->asVariables.Get(i)->szBefore);
			return;
		}
	}
	pszDest->Append("void");
}


//////////////////////////////////////////////////////////////////////////
//
// The new function's parameters as it declares them ("int iA, CChars&
// sz"; void for none), or, bNamesOnly, as a call gives them ("iA, sz"):
// those in place of literals last, which the call gives the literals.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendParameters(SIDEExtraction* psExtraction, bool bNamesOnly, CChars* pszDest)
{
	SIDEExtractVariable*	psVariable;
	size					uiParameters;
	size					i;

	uiParameters = 0;
	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		psVariable = psExtraction->asVariables.Get(i);
		if ((psVariable->iRole != IDE_EXTRACT_VALUE) && (psVariable->iRole != IDE_EXTRACT_REFERENCE) && !((psVariable->iRole == IDE_EXTRACT_RETURNED) && psVariable->bReadInside && !psVariable->bDeclaredInside))
		{
			continue;
		}
		pszDest->Append((uiParameters > 0) ? ", " : "");
		if (IsPointer(psExtraction, psVariable))
		{
			//Given by pointer: declared "int* piLow", and the call gives its address.
			if (bNamesOnly)
			{
				pszDest->Append('&')->Append(psVariable->szName);
			}
			else
			{
				pszDest->Append(psVariable->szBefore)->Append("* p")->Append(psVariable->szName);
			}
			uiParameters++;
			continue;
		}
		if (!bNamesOnly)
		{
			pszDest->Append(psVariable->szBefore);
			pszDest->Append(((psVariable->iRole == IDE_EXTRACT_REFERENCE) && !psVariable->bArray) ? "& " : " ");
		}
		pszDest->Append(psVariable->szName);
		if (!bNamesOnly)
		{
			pszDest->Append(psVariable->szAfter);
		}
		uiParameters++;
	}
	if (bNamesOnly)
	{
		AppendIDELiteralArguments(&psExtraction->asLiterals, MAX_SIZE, uiParameters == 0, pszDest);
	}
	else
	{
		uiParameters += AppendIDELiteralDeclarations(&psExtraction->asLiterals, uiParameters == 0, pszDest);
	}
	if ((uiParameters == 0) && !bNamesOnly)
	{
		pszDest->Append("void");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The new function as it is declared: "int Sum(int iA, int iB) const",
// with its class's name before its own if bQualified.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendSignature(SIDEExtraction* psExtraction, const char* szName, bool bQualified, CChars* pszDest)
{
	AppendReturnType(psExtraction, pszDest);
	pszDest->Append(' ');
	if (bQualified)
	{
		pszDest->Append(psExtraction->szQualifier);
	}
	pszDest->Append(szName);
	pszDest->Append('(');
	AppendParameters(psExtraction, false, pszDest);
	pszDest->Append(')');
	pszDest->Append((psExtraction->bStatic && psExtraction->bCanBeStatic) ? "" : psExtraction->sFunction.szQualifiers.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// A call of the new function: "Sum(iA, iB)".
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendCall(SIDEExtraction* psExtraction, const char* szName, CChars* pszDest)
{
	pszDest->Append(szName);
	pszDest->Append(psExtraction->szTemplateArguments);
	pszDest->Append('(');
	AppendParameters(psExtraction, true, pszDest);
	pszDest->Append(')');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExtractDuplicate::Init(void)
{
	sExtraction.Init();
	aszNames.Init();
	iLine = 0;
	bChosen = true;
	uiPlace = 0;
	asLiterals.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExtractRuns::Init(void)
{
	sExtraction.Init();
	apsDuplicates.Init();
	aszLeft.Init();
	szFrom.Init();
	uiPlace = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExtractRuns::Kill(void)
{
	size	i;

	for (i = 0; i < apsDuplicates.NumElements(); i++)
	{
		apsDuplicates.GetPtr(i)->Kill();
		free(apsDuplicates.GetPtr(i));
	}
	szFrom.Kill();
	aszLeft.Kill();
	apsDuplicates.Kill();
	sExtraction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExtractDuplicate::Kill(void)
{
	KillRecords(&asLiterals);
	aszNames.Kill();
	sExtraction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The other places in the file the selection is written again, for
// Extract Method to make calls of the new function too: the same tokens,
// but for the names of the selection's variables, which may be others
// there (each always the same other; CIDEDuplicateMatcher, with the
// variables as its free names), and its literals, where they can be
// parameters: those are the ones not chosen to begin with.  What Extract Method finds for
// each, where it is, must be what it found for the selection: the same
// variables given and returned, of the same types, in a function of the
// same class that can call the new one.  How many.
//
// The editor's selection is moved to each in turn (FindExtraction works
// on what is selected) and put back.
//
//////////////////////////////////////////////////////////////////////////
size CIDEExtractMethod::FindDuplicates(SIDEExtraction* psExtraction, CArrayIDEExtractDuplicates* papsDest)
{
	CIDERefactorUnit			cUnit;
	CIDEDuplicatePlaceFinder	cFinder;
	CIDEDuplicateMatcher		cMatcher;
	Ptr<CIDEEditorTab>			pTab;
	Ptr<CTextArea>				pEditor;
	SIDEExtractDuplicate*		psDuplicate;
	SCPPSyntaxRange				sRange;
	CArrayInt					aiFirsts;
	CArrayInt					aiStarts;
	CArrayInt					aiEnds;
	CArrayInt					aiPlaces;
	CArrayChars					aszVariables;
	const char*					szText;
	size						uiSelectionStart;
	size						uiSelectionEnd;
	size						uiLine;
	size						uiEndLine;
	size						i;
	int32						iFirst;
	int32						iLast;
	int32						iTokens;
	int32						iAt;
	char						cKind;
	bool						bSelected;
	bool						bLiterals;

	pTab = mpcContent->GetDocuments()->FindTab(psExtraction->szFileName.Text());
	if (pTab.IsNull() || !psExtraction->bPossible)
	{
		return 0;
	}
	pEditor = pTab->GetEditor();
	szText = pEditor->GetText();
	cUnit.Init();
	uiLine = pEditor->FindLine(psExtraction->uiStart);
	uiEndLine = pEditor->FindLine(psExtraction->uiEnd);
	if (!cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psExtraction->szFileName.Text(), false) || !cUnit.GetTree()->GetRoot() ||
		!cUnit.FindTokensIn((int)uiLine, (int)(psExtraction->uiStart - pEditor->GetLineStart(uiLine)), (int)uiEndLine, (int)(psExtraction->uiEnd - pEditor->GetLineStart(uiEndLine)), &iFirst, &iLast))
	{
		cUnit.Kill();
		return 0;
	}
	iTokens = iLast - iFirst + 1;
	aiFirsts.Init();
	cFinder.mpcUnit = &cUnit;
	cFinder.mpaiFirsts = &aiFirsts;
	cFinder.miTokens = iTokens;
	cFinder.mbExpression = psExtraction->bExpression;
	cUnit.GetTree()->GetRoot()->VisitFields(&cFinder);

	//Those written as the selection is.
	aszVariables.Init();
	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		aszVariables.Add(psExtraction->asVariables.Get(i)->szName.Text());
	}
	//A literal by itself, or a number and its -, is written the same as every other.
	bLiterals = !psExtraction->bExpression || (iTokens > 2) || !CIDEDuplicateMatcher::IsLiteral(&cUnit, iLast, &cKind);
	cMatcher.Init(&cUnit, &aszVariables, bLiterals);
	aiStarts.Init();
	aiEnds.Init();
	aiPlaces.Init();
	for (i = 0; i < aiFirsts.NumElements(); i++)
	{
		iAt = aiFirsts.GetValue(i);
		if (((iAt <= iLast) && (iAt + iTokens - 1 >= iFirst)) || !cUnit.GetTokensRange(iAt, iAt + iTokens - 1, &sRange))
		{
			continue;
		}
		psDuplicate = NewMalloc<SIDEExtractDuplicate>();
		psDuplicate->Init();
		cMatcher.StartNames(&psDuplicate->aszNames);
		if (cMatcher.Match(iFirst, iTokens, &cUnit, iAt, NULL, &psDuplicate->aszNames))
		{
			psDuplicate->iLine = sRange.iLine;
			psDuplicate->bChosen = !IsIDELiteralDifferent(&cUnit, iFirst, iTokens, &cUnit, iAt);
			papsDest->Add(psDuplicate);
			aiPlaces.Add(iAt);
			aiStarts.Add((int)FindIDETextOffset(szText, sRange.iLine, sRange.iColumn));
			aiEnds.Add((int)FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn));
		}
		else
		{
			psDuplicate->Kill();
			free(psDuplicate);
		}
	}
	cMatcher.Kill();
	aszVariables.Kill();
	aiFirsts.Kill();
	cUnit.Kill();

	//What Extract Method finds for each, where it is.
	bSelected = pEditor->GetSelection(&uiSelectionStart, &uiSelectionEnd);
	for (i = papsDest->NumElements(); i > 0; i--)
	{
		psDuplicate = papsDest->GetPtr(i - 1);
		pEditor->Select((size)aiStarts.GetValue(i - 1), (size)aiEnds.GetValue(i - 1));
		if (!FindExtraction(&psDuplicate->sExtraction) || !IsDuplicate(psExtraction, psDuplicate, NULL))
		{
			DropDuplicate(papsDest, &aiPlaces, i - 1);
		}
	}
	if (bSelected)
	{
		pEditor->Select(uiSelectionStart, uiSelectionEnd);
	}
	FindDuplicateLiterals(psExtraction, papsDest, iFirst, iTokens, &aiPlaces);
	for (i = 0; i < papsDest->NumElements(); i++)
	{
		papsDest->GetPtr(i)->uiPlace = i;
	}
	aiPlaces.Kill();
	aiEnds.Kill();
	aiStarts.Kill();
	return papsDest->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The literals that differ at each of the places found whose aren't the
// selection's (those not chosen), which paiFirsts has the first tokens of.
// One where they can't be parameters is dropped, and so is one that overlaps
// another place: only one of the two could be a call.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::FindDuplicateLiterals(SIDEExtraction* psExtraction, CArrayIDEExtractDuplicates* papsDuplicates, int32 iFirst, int32 iTokens, CArrayInt* paiFirsts)
{
	CIDERefactorUnits		cChecked;
	CIDERefactorUnit*		pcUnit;
	SIDEExtractDuplicate*	psDuplicate;
	CChars					szWhyNot;
	size					i;
	size					j;
	bool					bDropped;

	cChecked.Init(mpcContent, true);
	i = 0;
	while (i < papsDuplicates->NumElements())
	{
		psDuplicate = papsDuplicates->GetPtr(i);
		bDropped = false;
		for (j = 0; !psDuplicate->bChosen && (j < papsDuplicates->NumElements()) && !bDropped; j++)
		{
			bDropped = ((j < i) || papsDuplicates->GetPtr(j)->bChosen) && (abs(paiFirsts->GetValue(i) - paiFirsts->GetValue(j)) < iTokens);
		}
		if (!psDuplicate->bChosen && !bDropped)
		{
			pcUnit = cChecked.Get(psExtraction->szFileName.Text());
			szWhyNot.Init();
			if (pcUnit)
			{
				FindIDELiteralDifferences(mpcContent, pcUnit, iFirst, iTokens, pcUnit, paiFirsts->GetValue(i), &psDuplicate->asLiterals, &szWhyNot);
			}
			bDropped = !pcUnit || !szWhyNot.Empty();
			szWhyNot.Kill();
		}
		if (bDropped)
		{
			DropDuplicate(papsDuplicates, paiFirsts, i);
		}
		else
		{
			i++;
		}
	}
	cChecked.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A place found that can't be a call after all, and its first token.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::DropDuplicate(CArrayIDEExtractDuplicates* papsDuplicates, CArrayInt* paiFirsts, size uiIndex)
{
	papsDuplicates->GetPtr(uiIndex)->Kill();
	free(papsDuplicates->GetPtr(uiIndex));
	papsDuplicates->RemoveAt(uiIndex, true);
	paiFirsts->RemoveAt(uiIndex, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::KillDuplicates(CArrayIDEExtractDuplicates* papsDuplicates)
{
	size	i;

	for (i = 0; i < papsDuplicates->NumElements(); i++)
	{
		papsDuplicates->GetPtr(i)->Kill();
		free(papsDuplicates->GetPtr(i));
	}
	papsDuplicates->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what Extract Method finds at a duplicate can be the function
// extracted: the same class's, giving back and given the same.  Why not
// otherwise (pszWhyNot, if it is asked for).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::IsDuplicate(SIDEExtraction* psExtraction, SIDEExtractDuplicate* psDuplicate, CChars* pszWhyNot)
{
	SIDEExtraction*			psOther;
	SIDEExtractVariable*	psVariable;
	SIDEExtractVariable*	psThere;
	CChars					szWhyNot;
	size					i;
	size					j;
	bool					bGiven;
	bool					bGivenThere;
	bool					bSameFile;
	bool					bResult;

	psOther = &psDuplicate->sExtraction;
	bSameFile = psOther->szFileName.EqualsIgnoreCase(psExtraction->szFileName.Text());
	szWhyNot.Init();
	if (!psOther->bPossible)
	{
		szWhyNot.Set(psOther->szWhyNot);
	}
	else if (!psOther->szClassKey.Equals(psExtraction->szClassKey.Text()))
	{
		szWhyNot.Set("it is in another class");
	}
	else if (psExtraction->szClassKey.Empty() && !bSameFile)
	{
		szWhyNot.Set("it is in another file, which can't see a function of no class declared in the first");
	}
	else if (psExtraction->szClassKey.Empty() && (psOther->uiStart < psExtraction->uiStart))
	{
		szWhyNot.Set("it is before the function would be");
	}
	else if ((psOther->bExpression != psExtraction->bExpression) || (psOther->bReturns != psExtraction->bReturns) || !psOther->szType.Equals(psExtraction->szType.Text()) ||
			 (psOther->bReturns && !psOther->szFunctionReturn.Equals(psExtraction->szFunctionReturn.Text())))
	{
		szWhyNot.Set("what it returns is different");
	}
	else if (!psOther->szTemplateArguments.Equals(psExtraction->szTemplateArguments.Text()))
	{
		szWhyNot.Set("it is in a function of another template");
	}
	else if (!(psExtraction->bStatic && psExtraction->bCanBeStatic) && ContainsWholeWord(psOther->sFunction.szQualifiers.Text(), "const") && !ContainsWholeWord(psExtraction->sFunction.szQualifiers.Text(), "const"))
	{
		szWhyNot.Set("it is in a const function");
	}
	else if (!bSameFile && !IsSameUse(psExtraction, psOther))
	{
		szWhyNot.Set("it names something of its own file's");
	}

	for (i = 0; (i < psExtraction->asVariables.NumElements()) && szWhyNot.Empty(); i++)
	{
		psVariable = psExtraction->asVariables.Get(i);
		bGiven = (psVariable->iRole == IDE_EXTRACT_VALUE) || (psVariable->iRole == IDE_EXTRACT_REFERENCE) || (psVariable->iRole == IDE_EXTRACT_RETURNED);
		if (psDuplicate->aszNames.Get(i)->Empty())
		{
			if (bGiven)
			{
				szWhyNot.Append(psVariable->szName)->Append(" has nothing for it there");
			}
			continue;
		}
		psThere = NULL;
		for (j = 0; (j < psOther->asVariables.NumElements()) && !psThere; j++)
		{
			if (psOther->asVariables.Get(j)->szName.Equals(psDuplicate->aszNames.GetText(i)))
			{
				psThere = psOther->asVariables.Get(j);
			}
		}
		if (!psThere)
		{
			szWhyNot.Append(psDuplicate->aszNames.GetText(i))->Append(" isn't a variable of its function");
			continue;
		}
		bGivenThere = (psThere->iRole == IDE_EXTRACT_VALUE) || (psThere->iRole == IDE_EXTRACT_REFERENCE) || (psThere->iRole == IDE_EXTRACT_RETURNED);
		if (bGiven && bGivenThere && (!psThere->szBefore.Equals(psVariable->szBefore.Text()) || !psThere->szAfter.Equals(psVariable->szAfter.Text()) || (psThere->bArray != psVariable->bArray)))
		{
			szWhyNot.Append(psThere->szName)->Append(" is ")->Append(psThere->szBefore)->Append(psThere->szAfter)->Append(", and ")->Append(psVariable->szBefore)->Append(psVariable->szAfter)->Append(" in the first");
		}
		else if ((bGiven != bGivenThere) || (bGiven && ((psThere->iRole != psVariable->iRole) || (psThere->bReadInside != psVariable->bReadInside) || (psThere->bDeclaredInside != psVariable->bDeclaredInside))))
		{
			szWhyNot.Append(psThere->szName)->Append(" is used otherwise around it");
		}
	}
	bResult = szWhyNot.Empty();
	if (pszWhyNot)
	{
		pszWhyNot->Append(szWhyNot);
	}
	szWhyNot.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two ranges of code in different files, written the same, name
// the same symbols: a static function or a macro of the one's file may be
// another of the name in the other's.  Their locals apart.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::IsSameUse(SIDEExtraction* psExtraction, SIDEExtraction* psOther)
{
	CArrayChars	aszKeys;
	CArrayChars	aszOther;
	size		i;
	bool		bSame;

	aszKeys.Init();
	aszOther.Init();
	FindUsed(psExtraction, &aszKeys);
	FindUsed(psOther, &aszOther);
	bSame = aszKeys.NumElements() == aszOther.NumElements();
	for (i = 0; (i < aszKeys.NumElements()) && bSame; i++)
	{
		bSame = aszOther.Contains(aszKeys.GetText(i));
	}
	aszOther.Kill();
	aszKeys.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols the code to extract names, but for its function's locals.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::FindUsed(SIDEExtraction* psExtraction, CArrayChars* paszKeys)
{
	CArrayIDEFileRanges	asRanges;
	CArrayChars			aszFound;
	CTextFile			cFile;
	const char*			szText;
	size				uiLength;
	size				i;
	int32				iLine;
	int32				iColumn;
	int32				iEndLine;
	int32				iEndColumn;

	cFile.Init();
	if (mpcContent->GetDocuments()->GetFileText(psExtraction->szFileName.Text(), &cFile, &szText, &uiLength))
	{
		FindIDELineColumn(szText, psExtraction->uiStart, &iLine, &iColumn);
		FindIDELineColumn(szText, psExtraction->uiEnd, &iEndLine, &iEndColumn);
		asRanges.Init();
		asRanges.Add()->Init(psExtraction->szFileName.Text(), iLine, iColumn, iEndLine, iEndColumn);
		aszFound.Init();
		mpcContent->GetCodeModel()->FindSymbolsUsedIn(&asRanges, &aszFound);
		for (i = 0; i < aszFound.NumElements(); i++)
		{
			if (!aszFound.Get(i)->StartsWith("@"))
			{
				paszKeys->AddIfUnique(aszFound.GetText(i));
			}
		}
		aszFound.Kill();
		KillIDEFileRanges(&asRanges);
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Extract Method for statements written in several places, which are given
// (a finding's): the one the function is made from is the one that most of
// the others can be calls of, and of those the first in its file.  Why each
// that can't be is left (aszLeft).  False if no two can be one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::FindRuns(CArrayIDEFileRanges* pasPlaces, SIDEExtractRuns* psDest)
{
	CArrayIDEExtractDuplicates	apsFound;
	SIDEExtractDuplicate*		psFound;
	CIDERefactorUnits			cUnits;
	CIDERefactorUnits			cChecked;
	CArrayIDELiteralParameters	asLiterals;
	CArrayInt					aiMatched;
	CArrayInt					aiLeft;
	CArrayChars					aszWhyNot;
	SIDEFileRange*				psPlace;
	SCPPSyntaxRange				sRange;
	CTextFile					cFile;
	const char*					szText;
	size						uiLength;
	size						uiStart;
	size						uiEnd;
	size						uiMatched;
	size						uiMost;
	size						uiBest;
	size						i;
	size						j;
	bool						bSooner;
	bool						bMatched;

	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	apsFound.Init();
	aiMatched.Init();
	aiLeft.Init();
	for (i = 0; i < pasPlaces->NumElements(); i++)
	{
		psPlace = pasPlaces->Get(i);
		psFound = NewMalloc<SIDEExtractDuplicate>();
		psFound->Init();
		psFound->iLine = psPlace->iLine;
		psFound->uiPlace = i;
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(psPlace->szFileName.Text(), &cFile, &szText, &uiLength))
		{
			sRange.iLine = psPlace->iLine;
			sRange.iColumn = psPlace->iColumn;
			sRange.iEndLine = psPlace->iEndLine;
			sRange.iEndColumn = psPlace->iEndColumn;
			FindIDERangeOffsets(szText, &sRange, &uiStart, &uiEnd);
			FindExtractionIn(psPlace->szFileName.Text(), szText, uiStart, uiEnd, &psFound->sExtraction);
		}
		cFile.Kill();
		apsFound.Add(psFound);
		aiMatched.Add(0);
	}

	cUnits.Init(mpcContent);
	cChecked.Init(mpcContent, true);
	uiBest = 0;
	uiMost = 0;
	for (i = 0; i < apsFound.NumElements(); i++)
	{
		for (j = 0; j < apsFound.NumElements(); j++)
		{
			bMatched = (j != i) && MatchRuns(pasPlaces, apsFound.GetPtr(i), apsFound.GetPtr(j), &cUnits, &cChecked, NULL);
			aiMatched.SetValue(j, bMatched ? 1 : 0);
		}
		asLiterals.Init();
		ChooseLiterals(&apsFound, i, &apsFound.GetPtr(i)->sExtraction.aszUsed, &asLiterals, &aiLeft);
		KillRecords(&asLiterals);
		uiMatched = 0;
		for (j = 0; j < apsFound.NumElements(); j++)
		{
			uiMatched += ((aiMatched.GetValue(j) != 0) && (aiLeft.GetValue(j) == 0)) ? 1 : 0;
		}
		bSooner = apsFound.GetPtr(i)->sExtraction.szFileName.EqualsIgnoreCase(apsFound.GetPtr(uiBest)->sExtraction.szFileName.Text()) && (apsFound.GetPtr(i)->iLine < apsFound.GetPtr(uiBest)->iLine);
		if ((uiMatched > uiMost) || ((uiMatched == uiMost) && (uiMatched > 0) && bSooner))
		{
			uiMost = uiMatched;
			uiBest = i;
		}
	}

	//Those of the best one, and why each of the others isn't.
	aszWhyNot.Init();
	for (j = 0; j < apsFound.NumElements(); j++)
	{
		aszWhyNot.Add("");
		if (j != uiBest)
		{
			MatchRuns(pasPlaces, apsFound.GetPtr(uiBest), apsFound.GetPtr(j), &cUnits, &cChecked, aszWhyNot.Get(j));
		}
	}
	asLiterals.Init();
	ChooseLiterals(&apsFound, uiBest, (apsFound.NumElements() > 0) ? &apsFound.GetPtr(uiBest)->sExtraction.aszUsed : NULL, &asLiterals, &aiLeft);
	for (j = 0; j < apsFound.NumElements(); j++)
	{
		psFound = apsFound.GetPtr(j);
		if (j == uiBest)
		{
			continue;
		}
		if (aszWhyNot.Get(j)->Empty() && (aiLeft.GetValue(j) > 0))
		{
			aszWhyNot.Get(j)->Append("with its literals the function would take ")->Append((int32)aiLeft.GetValue(j))->Append(" more parameters");
		}
		if (aszWhyNot.Get(j)->Empty())
		{
			psDest->apsDuplicates.Add(psFound);
			for (i = 0; i < psFound->sExtraction.aszUsed.NumElements(); i++)
			{
				//The function's name can't be one of any file it is called in.
				apsFound.GetPtr(uiBest)->sExtraction.aszUsed.AddIfUnique(psFound->sExtraction.aszUsed.GetText(i));
			}
		}
		else
		{
			AppendDuplicatePlace(psFound, pasPlaces->Get(j)->szFileName.Text(), psDest->aszLeft.Add(""));
			psDest->aszLeft.Get(psDest->aszLeft.NumElements() - 1)->Append(": ")->Append(aszWhyNot.GetText(j));
			psFound->Kill();
			free(psFound);
		}
	}
	aszWhyNot.Kill();
	if (apsFound.NumElements() > 0)
	{
		psFound = apsFound.GetPtr(uiBest);
		psDest->uiPlace = psFound->uiPlace;
		AppendDuplicatePlace(psFound, psFound->sExtraction.szFileName.Text(), &psDest->szFrom);
		psDest->sExtraction.Kill();
		psDest->sExtraction = psFound->sExtraction;
		psDest->sExtraction.bCompiled = true;
		KillRecords(&psDest->sExtraction.asLiterals);
		psDest->sExtraction.asLiterals = asLiterals;
		KillRecords(&psFound->asLiterals);
		psFound->aszNames.Kill();
		free(psFound);
	}
	else
	{
		KillRecords(&asLiterals);
	}
	aiLeft.Kill();
	aiMatched.Kill();
	cChecked.Kill();
	cUnits.Kill();
	apsFound.Kill();
	return uiMost > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters the function made from one of the places (uiFrom, or
// MAX_SIZE for one that isn't among them) would have in place of the literals
// that are others at those chosen, their names not in paszUsed; paiLeft is
// given how many it would take for one that would make too many.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::ChooseLiterals(CArrayIDEExtractDuplicates* papsFound, size uiFrom, CArrayChars* paszUsed, CArrayIDELiteralParameters* pasDest, CArrayInt* paiLeft)
{
	CArrayIDELiteralCopies		apasCopies;
	CArrayIDELiteralDifferences	asNone;
	size						i;

	asNone.Init();
	apasCopies.Init();
	for (i = 0; i < papsFound->NumElements(); i++)
	{
		apasCopies.Add(((i == uiFrom) || !papsFound->GetPtr(i)->bChosen) ? &asNone : &papsFound->GetPtr(i)->asLiterals);
	}
	ChooseIDELiteralParameters(&apasCopies, paszUsed, pasDest, paiLeft);
	apasCopies.Kill();
	asNone.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is extracted from a selection is given a parameter in place of each
// literal that is another at a duplicate chosen (FindDuplicates'), and no
// others: a parameter it had for the same place keeps the name typed for it.
// False if they would take more than there may be, when it can't be extracted.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::GiveLiterals(SIDEExtraction* psExtraction, CArrayIDEExtractDuplicates* papsDuplicates)
{
	CArrayIDELiteralParameters	asLiterals;
	SIDELiteralParameter*		psLiteral;
	SIDELiteralParameter*		psHad;
	CArrayChars					aszUsed;
	CArrayInt					aiLeft;
	size						i;
	size						j;
	bool						bGiven;

	//The names typed are used too, so a suggested one is none of them.
	aszUsed.Init();
	for (i = 0; i < psExtraction->aszUsed.NumElements(); i++)
	{
		aszUsed.Add(psExtraction->aszUsed.GetText(i));
	}
	for (i = 0; i < psExtraction->asLiterals.NumElements(); i++)
	{
		if (psExtraction->asLiterals.Get(i)->bNamed)
		{
			aszUsed.Add(psExtraction->asLiterals.Get(i)->szName.Text());
		}
	}
	asLiterals.Init();
	aiLeft.Init();
	ChooseLiterals(papsDuplicates, MAX_SIZE, &aszUsed, &asLiterals, &aiLeft);
	for (i = 0; i < asLiterals.NumElements(); i++)
	{
		psLiteral = asLiterals.Get(i);
		for (j = 0; j < psExtraction->asLiterals.NumElements(); j++)
		{
			psHad = psExtraction->asLiterals.Get(j);
			if (psHad->bNamed && (psHad->aiStarts.GetValue(0) == psLiteral->aiStarts.GetValue(0)))
			{
				psLiteral->szName.Set(psHad->szName);
				psLiteral->bNamed = true;
			}
		}
	}
	bGiven = true;
	for (i = 0; i < aiLeft.NumElements(); i++)
	{
		bGiven = bGiven && (aiLeft.GetValue(i) == 0);
	}
	KillRecords(&psExtraction->asLiterals);
	psExtraction->asLiterals = asLiterals;
	psExtraction->bCompiled = (asLiterals.NumElements() > 0) || HasDeclaredBefore(psExtraction);
	aiLeft.Kill();
	aszUsed.Kill();
	return bGiven;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the code at one place is written at another, its variables' names
// apart, and can be a call of what is extracted from the first: what the
// other calls each of its variables is put in its aszNames, and those of its
// literals that differ, where they can be parameters, in its asLiterals.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::MatchRuns(CArrayIDEFileRanges* pasPlaces, SIDEExtractDuplicate* psFrom, SIDEExtractDuplicate* psOther, CIDERefactorUnits* pcUnits, CIDERefactorUnits* pcChecked, CChars* pszWhyNot)
{
	CIDEDuplicateMatcher	cMatcher;
	CIDERefactorUnit*		pcFrom;
	CIDERefactorUnit*		pcOther;
	SIDEFileRange*			psRange;
	SIDEFileRange*			psThere;
	CArrayChars				aszVariables;
	CChars					szWhyNot;
	size					i;
	int32					iFirst;
	int32					iLast;
	int32					iThere;
	int32					iLastThere;
	bool					bMatch;

	KillRecords(&psOther->asLiterals);
	psOther->asLiterals.Init();
	if (!psFrom->sExtraction.bPossible)
	{
		if (pszWhyNot)
		{
			pszWhyNot->Append(psFrom->sExtraction.szWhyNot);
		}
		return false;
	}
	psRange = pasPlaces->Get(psFrom->uiPlace);
	psThere = pasPlaces->Get(psOther->uiPlace);
	pcFrom = pcUnits->Get(psRange->szFileName.Text());
	pcOther = pcUnits->Get(psThere->szFileName.Text());
	aszVariables.Init();
	for (i = 0; i < psFrom->sExtraction.asVariables.NumElements(); i++)
	{
		aszVariables.Add(psFrom->sExtraction.asVariables.Get(i)->szName.Text());
	}
	bMatch = pcFrom && pcOther && pcFrom->FindTokensIn(psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn, &iFirst, &iLast) &&
			 pcOther->FindTokensIn(psThere->iLine, psThere->iColumn, psThere->iEndLine, psThere->iEndColumn, &iThere, &iLastThere) && (iLast - iFirst == iLastThere - iThere);
	if (bMatch)
	{
		cMatcher.Init(pcFrom, &aszVariables, true);
		cMatcher.StartNames(&psOther->aszNames);
		bMatch = cMatcher.Match(iFirst, iLast - iFirst + 1, pcOther, iThere, NULL, &psOther->aszNames);
		cMatcher.Kill();
	}
	if (!bMatch && pszWhyNot)
	{
		pszWhyNot->Append("it isn't written the same");
	}
	bMatch = bMatch && IsDuplicate(&psFrom->sExtraction, psOther, pszWhyNot);
	if (bMatch && IsIDELiteralDifferent(pcFrom, iFirst, iLast - iFirst + 1, pcOther, iThere))
	{
		pcFrom = pcChecked->Get(psRange->szFileName.Text());
		pcOther = pcChecked->Get(psThere->szFileName.Text());
		szWhyNot.Init((pcFrom && pcOther) ? "" : "its literals differ, and their types can't be worked out");
		if (szWhyNot.Empty())
		{
			FindIDELiteralDifferences(mpcContent, pcFrom, iFirst, iLast - iFirst + 1, pcOther, iThere, &psOther->asLiterals, &szWhyNot);
		}
		bMatch = szWhyNot.Empty();
		if (!bMatch)
		{
			KillRecords(&psOther->asLiterals);
			psOther->asLiterals.Init();
		}
		if (pszWhyNot)
		{
			pszWhyNot->Append(szWhyNot);
		}
		szWhyNot.Kill();
	}
	aszVariables.Kill();
	return bMatch;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a duplicate is: "Line 144, in CMix::Second", and its file if it
// isn't the one the function is made in (szFile).
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendDuplicatePlace(SIDEExtractDuplicate* psDuplicate, const char* szFile, CChars* pszDest)
{
	pszDest->Append("Line ")->Append((int32)(psDuplicate->iLine + 1));
	if (szFile)
	{
		pszDest->Append(" of ")->Append(FindPathFileName(szFile));
	}
	if (!psDuplicate->sExtraction.sFunction.szOwnName.Empty())
	{
		pszDest->Append(", in ")->Append(psDuplicate->sExtraction.szQualifier)->Append(psDuplicate->sExtraction.sFunction.szOwnName);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The call a duplicate becomes: the selection's call, with the
// duplicate's names for the variables and its literals.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendDuplicateCall(SIDEExtraction* psExtraction, SIDEExtractDuplicate* psDuplicate, const char* szName, CChars* pszDest)
{
	SIDEExtractVariable*	psVariable;
	size					uiParameters;
	size					i;
	bool					bValue;

	bValue = !psExtraction->szFunctionReturn.Empty() && !psExtraction->szFunctionReturn.Equals("void");
	if (!psExtraction->bExpression)
	{
		AppendDeclaredBefore(&psDuplicate->sExtraction, pszDest);
		pszDest->Append(psDuplicate->sExtraction.szIndent);
		for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
		{
			psVariable = psExtraction->asVariables.Get(i);
			if (psVariable->iRole == IDE_EXTRACT_RETURNED)
			{
				if (psVariable->bDeclaredInside)
				{
					pszDest->Append(psVariable->szBefore)->Append(' ');
				}
				pszDest->Append(psDuplicate->aszNames.GetText(i))->Append(" = ");
			}
		}
		if (psExtraction->bReturns && bValue)
		{
			pszDest->Append("return ");
		}
	}
	pszDest->Append(szName)->Append(psExtraction->szTemplateArguments)->Append('(');
	uiParameters = 0;
	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		psVariable = psExtraction->asVariables.Get(i);
		if ((psVariable->iRole != IDE_EXTRACT_VALUE) && (psVariable->iRole != IDE_EXTRACT_REFERENCE) && !((psVariable->iRole == IDE_EXTRACT_RETURNED) && psVariable->bReadInside && !psVariable->bDeclaredInside))
		{
			continue;
		}
		pszDest->Append((uiParameters > 0) ? ", " : "")->Append(IsPointer(psExtraction, psVariable) ? "&" : "")->Append(psDuplicate->aszNames.GetText(i));
		uiParameters++;
	}
	AppendIDELiteralArguments(&psExtraction->asLiterals, psDuplicate->uiPlace, uiParameters == 0, pszDest);
	pszDest->Append(')');
	if (!psExtraction->bExpression)
	{
		pszDest->Append(';');
		if (psExtraction->bReturns && !bValue)
		{
			pszDest->Append('\n')->Append(psDuplicate->sExtraction.szIndent)->Append("return;");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The other places the selection is written are shown, each with a tick:
// those left ticked are made calls of the new function too.  One whose
// literals are others isn't ticked to begin with, as the function takes a
// parameter for each it needs once it is: they are in a table with their
// names, and the signature has them.  False if the dialog is cancelled, or
// what is ticked can't be, when nothing is extracted.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::ChooseDuplicates(SIDEExtraction* psExtraction, const char* szName, CArrayIDEExtractDuplicates* papsDuplicates)
{
	Ptr<CTable>	pTable;
	CChars		szText;
	CChars		szQuestion;
	size		uiLiterals;
	size		i;
	bool		bOK;

	uiLiterals = 0;
	for (i = 0; i < papsDuplicates->NumElements(); i++)
	{
		uiLiterals += (papsDuplicates->GetPtr(i)->asLiterals.NumElements() > 0) ? 1 : 0;
	}
	mpsShown = psExtraction;
	mpapsShown = papsDuplicates;
	mszShown = szName;
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Duplicates Detected");
	szText.Init();
	AppendDuplicatesFound(papsDuplicates->NumElements() - uiLiterals, uiLiterals, &szText);
	szQuestion.Init((papsDuplicates->NumElements() == 1) ? "Make it a call too?" : "Make them calls too?");
	if (uiLiterals == 0)
	{
		szText.Append("  ")->Append(szQuestion);
	}
	mpDialog->GetForm()->AddText(szText.Text(), false);
	if (uiLiterals > 0)
	{
		mpDialog->GetForm()->AddText(szQuestion.Text(), false);
	}
	szQuestion.Kill();
	szText.Kill();
	pTable = AddDuplicatesTable(papsDuplicates, NULL);
	if (uiLiterals > 0)
	{
		mpDuplicates = pTable;
		mpDuplicates->GetChangeEvent()->Add(this, &CIDEExtractMethod::DuplicatesChanged);
		mpSignature = mpDialog->GetForm()->CreateLabel("", true);
		mpDialog->AddEditor("Signature:", mpSignature);
		mpDialog->GetForm()->AddText("Its parameters in place of literals that differ:", false);
		mpLiterals = AddIDELiteralsTable(mpDialog);
		mpLiterals->GetChangeEvent()->Add(this, &CIDEExtractMethod::LiteralsChanged);
		mpError = mpDialog->GetForm()->AddText("", true);
		mpDialog->SetApprover(this, &CIDEExtractMethod::ApproveDuplicates);
		ShowSignature();
	}
	mpDialog->SetOKCaption("Refactor");
	bOK = mpDialog->Show((uiLiterals > 0) ? 640 : 560);
	if (bOK)
	{
		ReadDuplicatesTable(pTable, papsDuplicates);
	}
	if (uiLiterals > 0)
	{
		mpDialog->ClearApprover();
		if (bOK)
		{
			mpLiterals->EndEdit(true);
			ReadIDELiterals(mpLiterals, &psExtraction->asLiterals);
			if (!GiveLiterals(psExtraction, papsDuplicates))
			{
				ShowMethodProblem(IDE_EXTRACT_TOO_MANY, "", NULL);
				bOK = false;
			}
		}
		mpLiterals->GetChangeEvent()->Remove(this);
		mpDuplicates->GetChangeEvent()->Remove(this);
	}
	mpLiterals = NULL;
	mpDuplicates = NULL;
	mpSignature = NULL;
	mpError = NULL;
	pTable = NULL;
	mpDialog = NULL;
	mszShown = NULL;
	mpapsShown = NULL;
	mpsShown = NULL;
	return bOK;
}


//////////////////////////////////////////////////////////////////////////
//
// What Duplicates Detected says it found: how many places are written the
// same, and how many the same but for their literals.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendDuplicatesFound(size uiSame, size uiLiterals, CChars* pszDest)
{
	if (uiSame > 0)
	{
		AppendIDECount(pszDest, uiSame, " other place in the file is written the same", " other places in the file are written the same");
	}
	if ((uiSame > 0) && (uiLiterals > 0))
	{
		AppendIDECount(pszDest->Append(", and "), uiLiterals, " the same but for its literals", " the same but for their literals");
	}
	else if (uiLiterals > 0)
	{
		AppendIDECount(pszDest, uiLiterals, " other place in the file is written the same but for its literals", " other places in the file are written the same but for their literals");
	}
	pszDest->Append('.');
}


//////////////////////////////////////////////////////////////////////////
//
// A place was ticked or unticked: the function has the parameters that those
// ticked need.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::DuplicatesChanged(CTable* pcTable)
{
	if (!mpsShown || !mpapsShown || mpLiterals.IsNull())
	{
		return;
	}
	ReadDuplicatesTable(mpDuplicates, mpapsShown);
	mpError->SetText(GiveLiterals(mpsShown, mpapsShown) ? "" : IDE_EXTRACT_TOO_MANY);
	ShowIDELiterals(mpLiterals, &mpsShown->asLiterals);
	ShowSignature();
}


//////////////////////////////////////////////////////////////////////////
//
// OK in Duplicates Detected, which isn't closed while what is ticked would
// take too many parameters or one's name can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::ApproveDuplicates(void)
{
	const char*	szProblem;

	//What is being typed in a cell is the cell's.
	mpLiterals->EndEdit(true);
	ReadIDELiterals(mpLiterals, &mpsShown->asLiterals);
	szProblem = GiveLiterals(mpsShown, mpapsShown) ? GetIDELiteralNameProblem(&mpsShown->asLiterals, &mpsShown->aszUsed) : IDE_EXTRACT_TOO_MANY;
	mpError->SetText(szProblem ? szProblem : "");
	return szProblem == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The places with a tick each, in the dialog; each says its file if one is
// given and it is in another.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTable> CIDEExtractMethod::AddDuplicatesTable(CArrayIDEExtractDuplicates* papsDuplicates, const char* szFile)
{
	Ptr<CTable>				pTable;
	SIDEExtractDuplicate*	psDuplicate;
	CChars					szText;
	size					i;
	bool					bOther;

	pTable = mpDialog->CreateTable();
	pTable->AddColumn("Replace", TCK_Tick, 0);
	pTable->AddColumn("Where", TCK_Text, 1);
	pTable->SetColumnEditable(1, false);
	for (i = 0; i < papsDuplicates->NumElements(); i++)
	{
		psDuplicate = papsDuplicates->GetPtr(i);
		bOther = szFile && !psDuplicate->sExtraction.szFileName.EqualsIgnoreCase(szFile);
		szText.Init();
		AppendDuplicatePlace(psDuplicate, bOther ? psDuplicate->sExtraction.szFileName.Text() : NULL, &szText);
		if (mpapsShown)
		{
			AppendIDELiteralsThere(&psDuplicate->asLiterals, &szText);
		}
		else
		{
			AppendIDELiteralsGiven(&mpsShown->asLiterals, psDuplicate->uiPlace, &szText);
		}
		pTable->AddRow();
		pTable->SetCellTicked((int32)i, 0, psDuplicate->bChosen);
		pTable->SetCellText((int32)i, 1, szText.Text());
		szText.Kill();
	}
	pTable->SetVisibleRows((papsDuplicates->NumElements() < 10) ? (int32)papsDuplicates->NumElements() : 10);
	pTable->SetAlignment(CSH_Stretch, CSV_Top);
	pTable->SelectCell(0, 0);
	mpDialog->AddEditor(NULL, pTable);
	return pTable;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::ReadDuplicatesTable(Ptr<CTable> pTable, CArrayIDEExtractDuplicates* papsDuplicates)
{
	size	i;

	for (i = 0; i < papsDuplicates->NumElements(); i++)
	{
		papsDuplicates->GetPtr(i)->bChosen = pTable->IsCellTicked((int32)i, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The selection made a function of a name, and a call of it written
// where it was: see the class's comment.  The duplicates given that are
// chosen (FindDuplicates, GiveLiterals) are made calls of it too.  One undo
// across the files.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::Extract(SIDEExtraction* psExtraction, const char* szName, CChars* pszStatus, CArrayIDEExtractDuplicates* papsDuplicates)
{
	CIDEFileEdits	cFiles;
	CArrayInt		aiChosen;
	CIDETextEdits*	pcEdits;
	CChars			szBody;
	CChars			szBanner;
	CChars			szDefinition;
	CChars			szCall;
	CChars			szMessage;
	const char*		szProblem;
	const char*		szText;
	size			uiDuplicates;
	size			i;
	bool			bStatic;
	bool			bResult;

	aiChosen.Init();
	for (i = 0; papsDuplicates && (i < papsDuplicates->NumElements()); i++)
	{
		if (papsDuplicates->GetPtr(i)->bChosen)
		{
			aiChosen.Add((int)papsDuplicates->GetPtr(i)->uiPlace);
		}
	}
	FindIDELiteralsNeeded(&psExtraction->asLiterals, &aiChosen);
	aiChosen.Kill();
	szProblem = psExtraction->bPossible ? GetNameProblem(psExtraction, szName) : "It can't be extracted.";
	if (!szProblem)
	{
		szProblem = GetIDELiteralNameProblem(&psExtraction->asLiterals, &psExtraction->aszUsed);
	}
	if (szProblem)
	{
		ShowMethodProblem(szProblem, "", pszStatus);
		return false;
	}
	cFiles.Init(mpcContent);
	szText = cFiles.GetText(psExtraction->szFileName.Text());
	pcEdits = cFiles.GetEdits(psExtraction->szFileName.Text());
	bStatic = psExtraction->bStatic && psExtraction->bCanBeStatic;
	szBody.Init();
	szBanner.Init();
	bResult = MakeMethodBody(psExtraction, szText, pcEdits, &szBody, pszStatus) && ApplyBodyTemplate(psExtraction, szName, &szBody, &szBanner, pszStatus);
	if (bResult)
	{
		szDefinition.Init();
		MakeMethodDefinition(psExtraction, szName, szText, szBody.Text(), szBanner.Text(), bStatic, &szDefinition);
		InsertMethodDefinition(psExtraction, szText, pcEdits, &szDefinition);
		szDefinition.Kill();
		if (!psExtraction->szClassKey.Empty() && !psExtraction->sFunction.bInClass)
		{
			DeclareMethod(psExtraction, szName, bStatic, &cFiles);
		}

		//The call, where the selection was.
		szCall.Init();
		MakeMethodCall(psExtraction, szName, &szCall);
		pcEdits->Replace(psExtraction->uiStart, psExtraction->uiEnd, szCall.Text());
		szCall.Kill();
		uiDuplicates = ReplaceDuplicates(psExtraction, szName, &cFiles, papsDuplicates);

		szProblem = IDE_EDITS_OVERLAP;
		if (psExtraction->bCompiled && !cFiles.HasOverlap() && (cFiles.CountNewErrors() > 0))
		{
			szProblem = "the code wouldn't compile";
			bResult = false;
		}
		bResult = bResult && cFiles.Apply();
		szMessage.Init(bResult ? "Extracted " : "Can't extract ");
		AppendSignature(psExtraction, szName, true, &szMessage);
		if (!bResult)
		{
			szMessage.Append(": ")->Append(szProblem)->Append('.');
		}
		else
		{
			szMessage.Append(".");
			if (uiDuplicates > 0)
			{
				AppendIDECount(szMessage.Append("  "), uiDuplicates, " other place it was written is a call of it too.", " other places it was written are calls of it too.");
			}
		}
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	szBanner.Kill();
	szBody.Kill();
	cFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Why Extract Method can't be done, said: "Extract Method: " then szWhy
// and szEnd.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::ShowMethodProblem(const char* szWhy, const char* szEnd, CChars* pszStatus)
{
	CChars	szMessage;

	szMessage.Init("Extract Method: ");
	szMessage.Append(szWhy)->Append(szEnd);
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its body: its own variables' declarations (those moved into it taken
// from where they were), the statements one tab in, and what it returns.
// False, said, if what it is given through pointers can't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::MakeMethodBody(SIDEExtraction* psExtraction, const char* szText, CIDETextEdits* pcEdits, CChars* pszBody, CChars* pszStatus)
{
	SIDEExtractVariable*	psVariable;
	CChars					szSelected;
	CChars					szWhyNot;
	size					uiDeclared;
	size					uiStart;
	size					uiEnd;
	size					i;

	uiDeclared = 0;
	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		psVariable = psExtraction->asVariables.Get(i);
		if ((psVariable->iRole == IDE_EXTRACT_MOVED) || (psVariable->iRole == IDE_EXTRACT_DECLARED) || ((psVariable->iRole == IDE_EXTRACT_RETURNED) && !psVariable->bReadInside && !psVariable->bDeclaredInside))
		{
			pszBody->Append('\t')->Append(psVariable->szBefore)->Append('\t')->Append(psVariable->szName)->Append(psVariable->szAfter)->Append(";\n");
			uiDeclared++;
		}
		if (psVariable->iRole == IDE_EXTRACT_MOVED)
		{
			uiStart = psVariable->uiDeclaration;
			uiEnd = psVariable->uiDeclarationEnd;
			ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
			pcEdits->Replace(uiStart, uiEnd, "");
		}
	}
	if (uiDeclared > 0)
	{
		pszBody->Append('\n');
	}
	szSelected.Init();
	szSelected.AppendSubString(szText, psExtraction->uiStart, psExtraction->uiEnd);
	szWhyNot.Init();
	if ((HasPointers(psExtraction, false) || (psExtraction->asLiterals.NumElements() > 0) || HasDeclaredBefore(psExtraction)) && !AppendChangedBody(psExtraction, &szSelected, &szWhyNot))
	{
		ShowMethodProblem(szWhyNot.Text(), ".", pszStatus);
		szWhyNot.Kill();
		szSelected.Kill();
		return false;
	}
	szWhyNot.Kill();
	if (psExtraction->bExpression)
	{
		pszBody->Append("\treturn ")->Append(szSelected)->Append(";\n");
	}
	else
	{
		AppendBodyStatements(psExtraction, &szSelected, pszBody);
	}
	szSelected.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The statements selected (pszSelected), each line one tab in from the
// selection's indent, then a return of the variable it gives back.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendBodyStatements(SIDEExtraction* psExtraction, CChars* pszSelected, CChars* pszBody)
{
	CArrayChars	aszLines;
	CChars		szLine;
	size		i;

	pszSelected->Replace("\r", "");
	aszLines.Init();
	pszSelected->Split(&aszLines, '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if (aszLines.Get(i)->StartsWith(psExtraction->szIndent.Text()))
		{
			pszBody->Append('\t');
			pszBody->Append(&aszLines.GetText(i)[psExtraction->szIndent.Length()]);
		}
		else
		{
			szLine.Init(aszLines.GetText(i));
			szLine.StripWhitespace();
			pszBody->Append(szLine.Empty() ? "" : "\t");
			pszBody->Append(szLine);
			szLine.Kill();
		}
		pszBody->Append('\n');
	}
	aszLines.Kill();
	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		if (psExtraction->asVariables.Get(i)->iRole == IDE_EXTRACT_RETURNED)
		{
			pszBody->Append("\treturn ")->Append(psExtraction->asVariables.Get(i)->szName)->Append(";\n");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The body as the New Function Body template has it, and the banner over
// a definition outside the class.  False, said, if a template can't be
// applied.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::ApplyBodyTemplate(SIDEExtraction* psExtraction, const char* szName, CChars* pszBody, CChars* pszBanner, CChars* pszStatus)
{
	CChars	szApplied;

	szApplied.Init();
	if (!mpcContent->GetFileTemplates()->ApplyCode(IDE_TEMPLATE_NEW_FUNCTION_BODY, &szApplied, "FUNCTION_NAME", szName, "BODY", pszBody->Text(), NULL) ||
		(!psExtraction->sFunction.bInClass && !mpcContent->GetFileTemplates()->ApplyCode(IDE_TEMPLATE_DEFINITION_BANNER, pszBanner, NULL)))
	{
		ShowMethodProblem(mpcContent->GetFileTemplates()->GetError(), ".", pszStatus);
		szApplied.Kill();
		return false;
	}
	pszBody->Set(szApplied);
	szApplied.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Its definition: in the class if the function it came from is defined
// there, otherwise outside with the banner and what that one writes
// before its name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::MakeMethodDefinition(SIDEExtraction* psExtraction, const char* szName, const char* szText, const char* szBody, const char* szBanner, bool bStatic, CChars* pszDest)
{
	if (psExtraction->sFunction.bInClass)
	{
		AppendDefinitionInClass(psExtraction, szName, szText, szBody, bStatic, pszDest);
	}
	else
	{
		pszDest->Append(szBanner);
		if (!psExtraction->sFunction.szOwnTemplate.Empty())
		{
			pszDest->Append(psExtraction->sFunction.szOwnTemplate)->Append('\n');
		}
		AppendSignature(psExtraction, szName, true, pszDest);
		pszDest->Append("\n{\n");
		pszDest->Append(szBody);
		pszDest->Append("}\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its definition in the class, as its members are written there: its
// name in the column the function it came from has its name in, and one
// statement on its line (CIDEDefinitions::AppendBodyInClass).
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::AppendDefinitionInClass(SIDEExtraction* psExtraction, const char* szName, const char* szText, const char* szBody, bool bStatic, CChars* pszDest)
{
	CChars	szMemberIndent;
	CChars	szLine;
	size	uiAt;
	size	uiColumn;
	size	uiNameColumn;

	uiAt = FindIDETextOffset(szText, psExtraction->sFunction.sAll.iLine, 0);
	szMemberIndent.Init();
	szMemberIndent.AppendSubString(szText, uiAt, SkipSourceBlanks(szText, uiAt));
	pszDest->Append(szMemberIndent);
	szLine.Init(bStatic ? "static " : "");
	AppendReturnType(psExtraction, &szLine);
	uiColumn = FindIDEVisualColumn(szMemberIndent.Text(), 0, szMemberIndent.Length(), IDE_TAB_WIDTH) + szLine.Length();
	uiNameColumn = FindIDEVisualColumn(szText, uiAt, FindIDETextOffset(szText, psExtraction->sFunction.sName.iLine, psExtraction->sFunction.sName.iColumn), IDE_TAB_WIDTH);
	if (uiNameColumn > uiColumn)
	{
		AppendIDETabsTo(&szLine, uiColumn, uiNameColumn, IDE_TAB_WIDTH);
	}
	else
	{
		szLine.Append('\t');
	}
	pszDest->Append(szLine);
	szLine.Kill();
	pszDest->Append(szName);
	pszDest->Append('(');
	AppendParameters(psExtraction, false, pszDest);
	pszDest->Append(')');
	pszDest->Append(bStatic ? "" : psExtraction->sFunction.szQualifiers.Text());
	szLine.Init("{\n");
	szLine.Append(szBody);
	szLine.Append("}");
	mpcContent->GetDefinitions()->AppendBodyInClass(szLine.Text(), szMemberIndent.Text(), pszDest);
	szLine.Kill();
	pszDest->Append('\n');
	szMemberIndent.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The definition put in: in the class after the function it came from,
// otherwise two lines before or after it as chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::InsertMethodDefinition(SIDEExtraction* psExtraction, const char* szText, CIDETextEdits* pcEdits, CChars* pszDefinition)
{
	size	uiStart;
	size	uiEnd;

	FindIDERangeOffsets(szText, &psExtraction->sFunction.sAll, &uiStart, &uiEnd);
	uiEnd = FindIDELineEnd(szText, uiEnd);
	uiEnd = (szText[uiEnd] == '\n') ? uiEnd + 1 : uiEnd;
	if (psExtraction->sFunction.bInClass)
	{
		pcEdits->Insert(uiEnd, pszDefinition->Text());
	}
	else if (psExtraction->bBefore)
	{
		pszDefinition->Append("\n\n");
		pcEdits->Insert(FindSourceCommentStart(szText, uiStart), pszDefinition->Text());
	}
	else
	{
		pszDefinition->Insert(0, "\n\n");
		pcEdits->Insert(uiEnd, pszDefinition->Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its declaration in the class, protected, where the function it came
// from is defined outside it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::DeclareMethod(SIDEExtraction* psExtraction, const char* szName, bool bStatic, CIDEFileEdits* pcFiles)
{
	CChars	szLine;

	szLine.Init(bStatic ? "\tstatic " : "\t");
	AppendReturnType(psExtraction, &szLine);
	szLine.Append('\t');
	szLine.Append(szName);
	szLine.Append('(');
	AppendParameters(psExtraction, false, &szLine);
	szLine.Append(')');
	szLine.Append(bStatic ? "" : psExtraction->sFunction.szQualifiers.Text());
	szLine.Append(";\n");
	mpcContent->GetMoveMembers()->AddMember(psExtraction->szClassKey.Text(), IDE_ACCESS_PROTECTED, szLine.Text(), pcFiles, true);
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The call that replaces the selection: an expression's by itself,
// statements' at their indent, assigning what it gives back and
// returning where they did.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::MakeMethodCall(SIDEExtraction* psExtraction, const char* szName, CChars* pszCall)
{
	SIDEExtractVariable*	psVariable;
	size					i;

	if (psExtraction->bExpression)
	{
		AppendCall(psExtraction, szName, pszCall);
		return;
	}
	AppendDeclaredBefore(psExtraction, pszCall);
	pszCall->Append(psExtraction->szIndent);
	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		psVariable = psExtraction->asVariables.Get(i);
		if (psVariable->iRole == IDE_EXTRACT_RETURNED)
		{
			if (psVariable->bDeclaredInside)
			{
				pszCall->Append(psVariable->szBefore)->Append(' ');
			}
			pszCall->Append(psVariable->szName)->Append(" = ");
		}
	}
	if (psExtraction->bReturns && !psExtraction->szFunctionReturn.Empty() && !psExtraction->szFunctionReturn.Equals("void"))
	{
		pszCall->Append("return ");
	}
	AppendCall(psExtraction, szName, pszCall);
	pszCall->Append(';');
	if (psExtraction->bReturns && (psExtraction->szFunctionReturn.Empty() || psExtraction->szFunctionReturn.Equals("void")))
	{
		pszCall->Append('\n')->Append(psExtraction->szIndent)->Append("return;");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The duplicates chosen: each a call, with its own variables that only
// it used taken out as the selection's are.  How many.
//
//////////////////////////////////////////////////////////////////////////
size CIDEExtractMethod::ReplaceDuplicates(SIDEExtraction* psExtraction, const char* szName, CIDEFileEdits* pcFiles, CArrayIDEExtractDuplicates* papsDuplicates)
{
	SIDEExtractDuplicate*	psDuplicate;
	SIDEExtractVariable*	psVariable;
	CArrayChars				aszTaken;
	CIDETextEdits*			pcEdits;
	const char*				szText;
	CChars					szLine;
	size					uiDuplicates;
	size					uiStart;
	size					uiEnd;
	size					i;
	size					j;

	uiDuplicates = 0;
	aszTaken.Init();
	for (i = 0; papsDuplicates && (i < papsDuplicates->NumElements()); i++)
	{
		psDuplicate = papsDuplicates->GetPtr(i);
		if (!psDuplicate->bChosen)
		{
			continue;
		}
		szText = pcFiles->GetText(psDuplicate->sExtraction.szFileName.Text());
		pcEdits = pcFiles->GetEdits(psDuplicate->sExtraction.szFileName.Text());
		for (j = 0; j < psDuplicate->sExtraction.asVariables.NumElements(); j++)
		{
			psVariable = psDuplicate->sExtraction.asVariables.Get(j);
			if ((psVariable->iRole == IDE_EXTRACT_MOVED) && !aszTaken.Contains(psVariable->szKey.Text()))
			{
				aszTaken.Add(psVariable->szKey.Text());
				uiStart = psVariable->uiDeclaration;
				uiEnd = psVariable->uiDeclarationEnd;
				ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
				pcEdits->Replace(uiStart, uiEnd, "");
			}
		}
		szLine.Init();
		AppendDuplicateCall(psExtraction, psDuplicate, szName, &szLine);
		pcEdits->Replace(psDuplicate->sExtraction.uiStart, psDuplicate->sExtraction.uiEnd, szLine.Text());
		szLine.Kill();
		uiDuplicates++;
	}
	aszTaken.Kill();
	return uiDuplicates;
}


//////////////////////////////////////////////////////////////////////////
//
// What was found, for the checks: the function it would be (named X),
// the call, and each variable's part.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEExtractMethod::PrintExtraction(SIDEExtraction* psExtraction, CChars* pszDest)
{
	static const char*		aszRoles[] = { "its own", "a parameter", "a reference parameter", "returned", "moved in", "declared again" };
	SIDEExtractVariable*	psVariable;
	size					i;

	pszDest->Append("Extract Method: ");
	if (!psExtraction->bPossible)
	{
		pszDest->Append("can't be: ")->Append(psExtraction->szWhyNot)->Append('\n');
		return pszDest->Text();
	}
	pszDest->Append(psExtraction->bExpression ? "an expression, [" : (psExtraction->bReturns ? "statements that return, [" : "statements, ["));
	AppendSignature(psExtraction, "X", true, pszDest);
	pszDest->Append("], called [");
	AppendCall(psExtraction, "X", pszDest);
	pszDest->Append("]\n");
	for (i = 0; i < psExtraction->asVariables.NumElements(); i++)
	{
		psVariable = psExtraction->asVariables.Get(i);
		pszDest->Append("  ")->Append(psVariable->szName)->Append(": ")->Append(aszRoles[psVariable->iRole])->Append(psVariable->bDeclaredBefore ? ", declared before the call" : "")->Append('\n');
	}
	if (psExtraction->bCanBeStatic)
	{
		pszDest->Append("  it can be static\n");
	}
	if (!psExtraction->szSuggested.Empty())
	{
		pszDest->Append("  suggested: ")->Append(psExtraction->szSuggested)->Append('\n');
	}
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::ApproveName(void)
{
	const char*	szProblem;

	if (mpLiterals.IsNotNull())
	{
		//What is being typed in a cell is the cell's.
		mpLiterals->EndEdit(true);
		ReadIDELiterals(mpLiterals, &mpsShown->asLiterals);
	}
	szProblem = GetNameProblem(mpsShown, mpNameField->GetText());
	if (!szProblem)
	{
		szProblem = GetIDELiteralNameProblem(&mpsShown->asLiterals, &mpsShown->aszUsed);
	}
	mpError->SetText(szProblem ? szProblem : "");
	return szProblem == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of the dialog changed (or it is being made): what is asked for
// is the ticks', and the signature shown is what it will be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::TickChanged(CCheckBox* pcBox)
{
	if (!mpsShown)
	{
		return;
	}
	mpsShown->bPointers = mpPointersBox.IsNotNull() && mpPointersBox->IsTicked();
	mpsShown->bStatic = mpStaticBox.IsNotNull() && mpStaticBox->IsTicked();
	ShowSignature();
}


//////////////////////////////////////////////////////////////////////////
//
// The function as it will be declared, in the dialog.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::ShowSignature(void)
{
	CChars	szText;

	szText.Init((mpsShown->bStatic && mpsShown->bCanBeStatic) ? "static " : "");
	AppendSignature(mpsShown, mszShown, true, &szText);
	mpSignature->SetText(szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's name was written: the signature has it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractMethod::LiteralsChanged(CTable* pcTable)
{
	if (mpsShown && mpLiterals.IsNotNull())
	{
		ReadIDELiterals(mpLiterals, &mpsShown->asLiterals);
		ShowSignature();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ's Extract Method for the selection: its dialog (the name, and
// the function as it will be declared), then the extraction.  False if
// nothing changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::ShowExtract(void)
{
	SIDEExtraction	sExtraction;
	CChars			szText;
	bool			bResult;

	sExtraction.Init();
	if (!FindExtraction(&sExtraction))
	{
		mpcContent->ShowStatus("Select statements or an expression to extract a method from.");
		sExtraction.Kill();
		return false;
	}
	if (!sExtraction.bPossible)
	{
		szText.Init("Can't extract a method: ");
		szText.Append(sExtraction.szWhyNot);
		szText.Append(".");
		mpcContent->ShowStatus(szText.Text());
		szText.Kill();
		sExtraction.Kill();
		return false;
	}

	bResult = ShowExtraction(&sExtraction, NULL);
	sExtraction.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog for what Extract Method found, and the function extracted.  The
// places found with it (psRuns) are in it, a tick each; with none, the
// others in the file are looked for, and Duplicates Detected shows them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractMethod::ShowExtraction(SIDEExtraction* psExtraction, SIDEExtractRuns* psRuns)
{
	CArrayIDEExtractDuplicates	apsDuplicates;
	Ptr<CTable>					pTable;
	CChars						szText;
	size						i;
	bool						bResult;

	mpsShown = psExtraction;
	mszShown = "...";
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Extract Method");
	mpNameField = mpDialog->AddTextField("Name:", psExtraction->szSuggested.Text());
	mpNameField->SelectAll();
	szText.Init();
	AppendSignature(psExtraction, "...", true, &szText);
	mpSignature = mpDialog->GetForm()->CreateLabel(szText.Text(), true);
	mpDialog->AddEditor("Signature:", mpSignature);
	szText.Kill();

	//Its options, as IntelliJ's dialog has them: pointers for what it would be given by reference, ticked; and
	//static, for a class's function, where the selection uses nothing of the object.
	mpPointersBox = NULL;
	mpStaticBox = NULL;
	if (HasPointers(psExtraction, true))
	{
		mpPointersBox = mpDialog->AddCheckBox("Pass what it changes by pointer", true);
		mpPointersBox->GetChangeEvent()->Add(this, &CIDEExtractMethod::TickChanged);
	}
	if (psExtraction->bCanBeStatic)
	{
		mpStaticBox = mpDialog->AddCheckBox("Static", false);
		mpStaticBox->GetChangeEvent()->Add(this, &CIDEExtractMethod::TickChanged);
	}
	else if (!psExtraction->szClassKey.Empty())
	{
		//A check box can't be shown that can't be ticked: it says why there is none.
		mpDialog->GetForm()->AddText("It can't be static: it uses its object.", true);
	}
	TickChanged(NULL);
	pTable = NULL;
	mpLiterals = NULL;
	if (psExtraction->asLiterals.NumElements() > 0)
	{
		mpDialog->GetForm()->AddText("Its parameters in place of literals that differ:", false);
		mpLiterals = AddIDELiteralsTable(mpDialog);
		ShowIDELiterals(mpLiterals, &psExtraction->asLiterals);
		mpLiterals->GetChangeEvent()->Add(this, &CIDEExtractMethod::LiteralsChanged);
	}
	if (psRuns)
	{
		szText.Init("From: ");
		szText.Append(psRuns->szFrom)->Append(".  Made calls of it too:");
		mpDialog->GetForm()->AddText(szText.Text(), false);
		szText.Kill();
		pTable = AddDuplicatesTable(&psRuns->apsDuplicates, psExtraction->szFileName.Text());
		for (i = 0; i < psRuns->aszLeft.NumElements(); i++)
		{
			szText.Init("Left: ");
			szText.Append(psRuns->aszLeft.GetText(i))->Append('.');
			mpDialog->GetForm()->AddText(szText.Text(), true);
			szText.Kill();
		}
	}
	mpError = mpDialog->GetForm()->AddText("", true);
	mpDialog->SetOKCaption("Refactor");
	mpDialog->SetApprover(this, &CIDEExtractMethod::ApproveName);
	bResult = mpDialog->Show(640);
	szText.Init(bResult ? mpNameField->GetText() : "");
	mpDialog->ClearApprover();
	if (mpLiterals.IsNotNull())
	{
		if (bResult)
		{
			mpLiterals->EndEdit(true);
			ReadIDELiterals(mpLiterals, &psExtraction->asLiterals);
		}
		mpLiterals->GetChangeEvent()->Remove(this);
		mpLiterals = NULL;
	}
	if (bResult && psRuns)
	{
		ReadDuplicatesTable(pTable, &psRuns->apsDuplicates);
	}
	pTable = NULL;
	if (mpPointersBox.IsNotNull())
	{
		mpPointersBox->GetChangeEvent()->Remove(this);
	}
	if (mpStaticBox.IsNotNull())
	{
		mpStaticBox->GetChangeEvent()->Remove(this);
	}
	mpPointersBox = NULL;
	mpStaticBox = NULL;
	mpNameField = NULL;
	mpSignature = NULL;
	mpError = NULL;
	mpDialog = NULL;
	mszShown = NULL;
	mpsShown = NULL;

	//The other places it is written, to be made calls too: shown with a tick each.
	apsDuplicates.Init();
	if (bResult && !psRuns && (FindDuplicates(psExtraction, &apsDuplicates) > 0))
	{
		bResult = ChooseDuplicates(psExtraction, szText.Text(), &apsDuplicates);
	}
	bResult = bResult && Extract(psExtraction, szText.Text(), NULL, psRuns ? &psRuns->apsDuplicates : &apsDuplicates);
	KillDuplicates(&apsDuplicates);
	szText.Kill();
	return bResult;
}
