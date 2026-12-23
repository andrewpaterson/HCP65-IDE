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
#include "BaseLib/FileUtil.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPP65Type.h"
#include "CppCompilerLib/CPPClass.h"
#include "CppCompilerLib/CPPFunction.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPSyntaxDeclarator.h"
#include "CppCompilerLib/CPPSyntaxMemberExpression.h"
#include "CppCompilerLib/CPPSyntaxEnums.h"
#include "WindowLib/ComboBox.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDESafeDelete.h"
#include "IDERefactorUnit.h"
#include "IDEMoveMembers.h"
#include "IDEInlineVariable.h"
#include "IDEIntroduceVariable.h"
#include "IDEIncludes.h"
#include "IDEUsedNames.h"
#include "IDEInlineFunction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEInlineCall::Init(void)
{
	szFileName.Init();
	iLine = 0;
	uiStart = 0;
	uiEnd = 0;
	aszArguments.Init();
	aiEffects.Init();
	aiAddresses.Init();
	szObject.Init();
	szThis.Init("this");
	bObjectEffects = false;
	bOutside = false;
	szInClass.Init();
	szObjectClass.Init();
	iContext = IDE_CALL_IN_EXPRESSION;
	uiStatement = 0;
	uiStatementEnd = 0;
	szIndent.Init();
	szAssigned.Init();
	bWrapped = false;
	bComposed = false;
	uiDeclarations = 0;
	bDeclarations = false;
	aszNames.Init();
	aszLocals.Init();
	aszInstance.Init();
	bSelected = false;
	szVariable.Init();
	aszOwnNames.Init();
	aszOwnVariables.Init();
	iEnds = IDE_ENDS_NOTHING;
	bNegated = false;
	bBranch = false;
	bBranchOf = false;
	bBranchCopied = false;
	bBranchLoop = false;
	szBranch.Init();
	bAssignedName = false;
	bAssignedLocal = false;
	iReturns = IDE_RETURNS_RESULT;
	szLeave = "";
	bOwnVariable = false;
	sPlan.Init();
	szWhyNot.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEInlineCall::Kill(void)
{
	szWhyNot.Kill();
	sPlan.Kill();
	szBranch.Kill();
	aszOwnVariables.Kill();
	aszOwnNames.Kill();
	szVariable.Kill();
	aszInstance.Kill();
	aszLocals.Kill();
	aszNames.Kill();
	szAssigned.Kill();
	szIndent.Kill();
	szObjectClass.Kill();
	szInClass.Kill();
	szThis.Kill();
	szObject.Kill();
	aiAddresses.Kill();
	aiEffects.Kill();
	aszArguments.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFunctionInlining::Init(void)
{
	bPossible = false;
	szWhyNot.Init();
	sSignature.Init();
	szFileName.Init();
	memset(&sBody, 0, sizeof(SCPPSyntaxRange));
	szClassKey.Init();
	szClassName.Init();
	bExpression = false;
	bExits = false;
	bBraces = false;
	cExit.Init();
	bVoid = false;
	uiValue = 0;
	uiValueEnd = 0;
	bValueEffects = false;
	uiStatements = 0;
	uiStatementsEnd = 0;
	szBodyIndent.Init();
	asDeclarations.Init();
	aszDeclared.Init();
	aszInner.Init();
	aszVariables.Init();
	aiRenamable.Init();
	aszBodyNames.Init();
	aszStatic.Init();
	asReplaces.Init();
	aiParameterUses.Init();
	aszTemplateParameters.Init();
	bNamesMembers = false;
	apsCalls.Init();
	bSelectedCall = false;
	aszOwnParameters.Init();
	asOwnTypes.Init();
	szReturnType.Init();
	sReturnType.Init("", 0, 0, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFunctionInlining::Kill(void)
{
	size	i;

	for (i = 0; i < apsCalls.NumElements(); i++)
	{
		apsCalls.GetPtr(i)->Kill();
		free(apsCalls.GetPtr(i));
	}
	apsCalls.Kill();
	sReturnType.Kill();
	szReturnType.Kill();
	KillIDEFileRanges(&asOwnTypes);
	aszOwnParameters.Kill();
	aszTemplateParameters.Kill();
	aiParameterUses.Kill();
	asReplaces.Kill();
	aszStatic.Kill();
	aszBodyNames.Kill();
	aiRenamable.Kill();
	aszVariables.Kill();
	aszInner.Kill();
	aszDeclared.Kill();
	asDeclarations.Kill();
	szBodyIndent.Kill();
	szClassName.Kill();
	cExit.Kill();
	szClassKey.Kill();
	szFileName.Kill();
	sSignature.Kill();
	szWhyNot.Kill();
}


static const char*	gaszIDEInlineSpecifiers[] = { "static ", "inline ", "virtual ", "extern ", "static\t", "inline\t", "virtual\t", "extern\t" };


//////////////////////////////////////////////////////////////////////////
//
// The statement a call inside a bigger expression can be taken out of,
// its statements written before it: one that always makes the call, and
// once.  NULL if there is none: the call is after && or ||, in an arm of
// ?:, after a comma, or in something that isn't an expression's
// statement, a return or an if's condition.
//
//////////////////////////////////////////////////////////////////////////
static CCPPSyntax* FindIDEHoistStatement(CIDERefactorUnit* pcUnit, CCPPSyntax* pcCall)
{
	CCPPSyntax*					pcNode;
	CCPPSyntax*					pcParent;
	CCPPSyntaxBinaryExpression*	pcBinary;

	pcNode = pcCall;
	for (pcParent = pcNode->mpcParent; pcParent && pcUnit->IsExpression(pcParent); pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_BinaryExpression)
		{
			pcBinary = (CCPPSyntaxBinaryExpression*)pcParent;
			if (((pcBinary->meOperator == CT_LogicalAnd) || (pcBinary->meOperator == CT_LogicalOr) || (pcBinary->meOperator == CT_Comma)) && (pcBinary->mpcRight == pcNode))
			{
				return NULL;
			}
		}
		else if ((pcParent->GetKind() == CPPS_ConditionalExpression) && (((CCPPSyntaxConditionalExpression*)pcParent)->mpcCondition != pcNode))
		{
			return NULL;
		}
		pcNode = pcParent;
	}
	if (pcParent && ((pcParent->GetKind() == CPPS_ExpressionStatement) || (pcParent->GetKind() == CPPS_ReturnStatement) ||
					 ((pcParent->GetKind() == CPPS_IfStatement) && (((CCPPSyntaxIfStatement*)pcParent)->mpcCondition == pcNode))))
	{
		return pcParent;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's text as its editor has it, or the disk (pcFile keeps it).
//
//////////////////////////////////////////////////////////////////////////
static const char* GetIDEInlineText(CIDEContent* pcContent, const char* szFileName, CTextFile* pcFile)
{
	CWorkspaceFileTexts*	pcTexts;
	const char*				szText;
	size					uiLength;

	pcTexts = &pcContent->GetDocuments();
	szText = NULL;
	return pcTexts->GetFileText(szFileName, pcFile, &szText, &uiLength) ? szText : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::Refuse(SIDEFunctionInlining* psDest, const char* szWhyNot)
{
	psDest->bPossible = false;
	psDest->szWhyNot.Set(szWhyNot);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::AddReplace(SIDEFunctionInlining* psDest, size uiStart, size uiEnd, int iKind, int iIndex, bool bOperand)
{
	SIDEInlineReplace	sReplace;
	size				uiAt;

	sReplace.uiStart = uiStart;
	sReplace.uiEnd = uiEnd;
	sReplace.iKind = iKind;
	sReplace.iIndex = iIndex;
	sReplace.bOperand = bOperand;
	for (uiAt = 0; (uiAt < psDest->asReplaces.NumElements()) && (psDest->asReplaces.Get(uiAt)->uiStart <= uiStart); uiAt++)
	{
		if ((psDest->asReplaces.Get(uiAt)->uiStart == uiStart) && (psDest->asReplaces.Get(uiAt)->uiEnd == uiEnd))
		{
			return;
		}
	}
	psDest->asReplaces.InsertAt(&sReplace, uiAt);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function's definition is written with an exception
// specification that stops what its body throws (noexcept, throw(),
// throw(A, B)): Microsoft's throw(...) stops nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsExceptionSpecified(CCPPSyntaxFunctionDefinition* pcFunction)
{
	CCPPSyntaxFunctionSuffix*			pcSuffix;
	CCPPSyntaxExceptionSpecification*	pcSpecification;

	pcSuffix = pcFunction->mpcDeclarator ? pcFunction->mpcDeclarator->GetFunctionSuffix() : NULL;
	if (!pcSuffix || !pcSuffix->mpcExceptionSpecification || (pcSuffix->mpcExceptionSpecification->GetKind() != CPPS_ExceptionSpecification))
	{
		return false;
	}
	pcSpecification = (CCPPSyntaxExceptionSpecification*)pcSuffix->mpcExceptionSpecification;
	return !pcSpecification->mbAnything;
}


//Whether szClass is the class szOf, or one inside it, which can name what it can.
static bool IsInIDEClass(const char* szClass, const char* szOf)
{
	size	uiLength;

	uiLength = strlen(szOf);
	return (strncmp(szClass, szOf, uiLength) == 0) && ((szClass[uiLength] == '\0') || (strncmp(&szClass[uiLength], "::", 2) == 0));
}


//What gives a name its access and its scope: itself, or for an enumerator its enum ("CRack::EShelf" for
//"CRack::EShelf::SHELF_Low"), whose class's scope it is in.
static void GetIDEScopedKey(CIDECodeModel* pcModel, const char* szKey, CChars* pszDest)
{
	CChars	szScope;
	uint8	uiKind;

	szScope.Init();
	GetIDESymbolScope(szKey, &szScope);
	pszDest->Set((!szScope.Empty() && pcModel->GetSymbolKind(szScope.Text(), &uiKind) && (uiKind == CPPSK_Enum)) ? szScope.Text() : szKey);
	szScope.Kill();
}


//The names a statement declares, at any depth.
class CIDEDeclaredNamesFinder : public CCPPSyntaxChildVisitor
{
public:
	CIDERefactorUnit*	mpcUnit;
	CArrayChars*		mpaszNames;

	void	Look(CCPPSyntax* pcNode)
	{
		CCPPSyntaxName*	pcName;
		CChars			szName;

		pcName = (pcNode->GetKind() == CPPS_Declarator) ? ((CCPPSyntaxDeclarator*)pcNode)->GetName() : NULL;
		if (pcName)
		{
			szName.Init();
			mpcUnit->AppendTokens(pcName->miFirstToken, pcName->miLastToken, &szName);
			mpaszNames->AddIfUnique(szName.Text());
			szName.Kill();
		}
		pcNode->VisitFields(this);
	}

	void	Visit(CCPPSyntax* pcChild) override	{ Look(pcChild); }
};


//The static variables' declarators in a statement, at any depth.
class CIDEStaticFinder : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax*	mpacpDeclarators;

	void	Look(CCPPSyntax* pcNode)
	{
		CCPPSyntaxSimpleDeclaration*	pcDeclaration;
		CCPPSyntax*						pcDeclarator;
		size							i;

		pcDeclaration = (pcNode->GetKind() == CPPS_SimpleDeclaration) ? (CCPPSyntaxSimpleDeclaration*)pcNode : NULL;
		if (pcDeclaration && pcDeclaration->mpcSpecifiers && ((pcDeclaration->mpcSpecifiers->muiFlags & (CPPDS_STATIC | CPPDS_CONSTEXPR)) == CPPDS_STATIC))
		{
			for (i = 0; i < pcDeclaration->macpDeclarators.NumElements(); i++)
			{
				pcDeclarator = pcDeclaration->macpDeclarators.GetPtr(i);
				mpacpDeclarators->Add((pcDeclarator->GetKind() == CPPS_InitDeclarator) ? ((CCPPSyntaxInitDeclarator*)pcDeclarator)->mpcDeclarator : pcDeclarator);
			}
		}
		pcNode->VisitFields(this);
	}

	void	Visit(CCPPSyntax* pcChild) override	{ Look(pcChild); }
};


//////////////////////////////////////////////////////////////////////////
//
// The body's static variables that keep a value from one call to the next:
// all but one that is declared const and nothing writes (a table), which
// is the same in every copy of the body.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ReadStatics(CIDERefactorUnit* pcUnit, CCPPSyntaxCompoundStatement* pcBody, const char* szText, SIDEFunctionInlining* psDest)
{
	CIDEStaticFinder		cStatics;
	CArraySyntax			acpDeclarators;
	CArrayIDELocations		asLocations;
	CCPPSyntaxDeclarator*	pcDeclarator;
	SCPPSyntaxRange			sRange;
	CChars					szName;
	CChars					szKey;
	CChars					szLine;
	size					uiAt;
	size					i;
	size					j;
	uint8					uiKind;
	bool					bKeeps;

	acpDeclarators.Init();
	cStatics.mpacpDeclarators = &acpDeclarators;
	cStatics.Look(pcBody);
	for (i = 0; i < acpDeclarators.NumElements(); i++)
	{
		pcDeclarator = (CCPPSyntaxDeclarator*)acpDeclarators.GetPtr(i);
		if (!pcDeclarator || !pcDeclarator->GetName())
		{
			continue;
		}
		szName.Init();
		szKey.Init();
		szLine.Init();
		asLocations.Init();
		pcUnit->AppendTokens(pcDeclarator->GetName()->miFirstToken, pcDeclarator->GetName()->miLastToken, &szName);
		bKeeps = true;
		if (pcUnit->GetTokensRange(pcDeclarator->GetName()->miFirstToken, pcDeclarator->GetName()->miFirstToken, &sRange))
		{
			uiAt = FindIDETextOffset(szText, sRange.iLine, 0);
			szLine.AppendSubString(szText, uiAt, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn));
			bKeeps = !ContainsWholeWord(szLine.Text(), "const") || !mpcContent->GetCodeModel()->GetSymbolAt(psDest->szFileName.Text(), sRange.iLine, sRange.iColumn, &szKey, &uiKind) ||
					 !mpcContent->GetCodeModel()->GetSymbolLocations(szKey.Text(), &asLocations, &uiKind);
		}
		for (j = 0; (j < asLocations.NumElements()) && !bKeeps; j++)
		{
			bKeeps = (asLocations.Get(j)->uiRole == CPPIR_Reference) && (asLocations.Get(j)->uiUsage == CPPUT_Write);
		}
		if (bKeeps)
		{
			psDest->aszStatic.Add(szName.Text());
		}
		KillIDELocations(&asLocations);
		szLine.Kill();
		szKey.Kill();
		szName.Kill();
	}
	acpDeclarators.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function's body, as its definition writes it: an expression it
// returns and nothing else, or its own variables' declarations, its
// statements, and what its last statement returns (or, if it returns
// before that too, what cExit makes of them).  False, with why in
// psDest, if it can't be inlined.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::ReadBody(CIDERefactorUnit* pcUnit, SIDESignatureSite* psSite, const char* szText, SIDEFunctionInlining* psDest, CCPPSyntax** ppcValue)
{
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPSyntaxCompoundStatement*	pcBody;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntax*						pcStatement;
	CCPPSyntax*						pcNode;
	CIDEExitFinder					cExits;
	CIDEDeclaredNamesFinder			cNames;
	CIDEEffectFinder				cEffects;
	CIDEThrowFinder					cThrows;
	SCPPSyntaxRange					sRange;
	SCPPSyntaxRange*				psRange;
	CChars							szLine;
	size							uiStatements;
	size							uiFirst;
	size							uiEnd;
	size							uiLast;
	size							i;
	size							j;
	bool							bPlain;

	*ppcValue = NULL;
	pcFunction = (CCPPSyntaxFunctionDefinition*)pcUnit->FindAncestor(pcUnit->FindNodeAt(psSite->iLine, psSite->iColumn), CPPS_FunctionDefinition);
	if (pcFunction && pcFunction->mpcBody && (pcFunction->mpcBody->GetKind() == CPPS_TryStatement))
	{
		return !Refuse(psDest, "its body is a function-try-block: its handlers can't be written where it is called");
	}
	if (!pcFunction || !pcFunction->mpcBody || (pcFunction->mpcBody->GetKind() != CPPS_CompoundStatement))
	{
		return !Refuse(psDest, "its body can't be read (a macro makes it)");
	}
	if (pcFunction->mpcDeclarator && pcFunction->mpcDeclarator->GetFunctionSuffix() && pcFunction->mpcDeclarator->GetFunctionSuffix()->mbVariadic)
	{
		return !Refuse(psDest, "it takes any number of arguments (...)");
	}
	if (pcUnit->IsExceptions() && IsExceptionSpecified(pcFunction))
	{
		cThrows.mbMayThrow = false;
		cThrows.Look(pcFunction->mpcBody);
		if (cThrows.mbMayThrow)
		{
			return !Refuse(psDest, "it has an exception specification (noexcept or throw()) and its body may throw: inlined, an exception would no longer stop at it");
		}
	}
	if (pcFunction->macpMemberInitializers.NumElements() > 0)
	{
		return !Refuse(psDest, "it is a constructor");
	}
	pcBody = (CCPPSyntaxCompoundStatement*)pcFunction->mpcBody;
	uiStatements = pcBody->macpStatements.NumElements();

	//What it returns, as a variable of it is declared: without static and the like, and a const that isn't a pointer's.
	if (psSite->bReturn)
	{
		szLine.Init();
		AppendIDERangeText(szText, &psSite->sReturn, &szLine);
		szLine.StripWhitespace(true);
		for (i = 0; i < sizeof(gaszIDEInlineSpecifiers) / sizeof(char*); i++)
		{
			if (szLine.StartsWith(gaszIDEInlineSpecifiers[i]))
			{
				szLine.RemoveFromStart(strlen(gaszIDEInlineSpecifiers[i]));
				szLine.StripWhitespace();
				i = (size)-1;
			}
		}
		if (szLine.StartsWith("const ") && !szLine.Contains("*"))
		{
			szLine.RemoveFromStart(6);
			szLine.StripWhitespace();
		}
		psDest->bVoid = szLine.Equals("void");
		if (!szLine.Empty() && (szLine.Text()[szLine.Length() - 1] != '&') && !psDest->bVoid)
		{
			//What was taken off was before it.
			psDest->szReturnType.Set(szLine);
			psRange = &psSite->sReturn;
			psDest->sReturnType.Kill();
			psDest->sReturnType.Init(psSite->szFileName.Text(), psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
			psDest->sReturnType.uiEnd = SkipIDEWhiteSpaceBack(szText, FindIDETextOffset(szText, psRange->iEndLine, psRange->iEndColumn));
			psDest->sReturnType.uiStart = psDest->sReturnType.uiEnd - szLine.Length();
		}
		szLine.Kill();
	}
	cExits.muiReturns = 0;
	cExits.mbLeaves = false;
	cExits.miLoops = 0;
	cExits.miSwitches = 0;
	for (i = 0; i < uiStatements; i++)
	{
		cExits.Look(pcBody->macpStatements.GetPtr(i));
	}
	if (cExits.mbLeaves)
	{
		return !Refuse(psDest, "its body has a goto or a label");
	}

	//Its own variables' declarations, where its body starts with them and they give no values.
	uiFirst = 0;
	for (i = 0; i < uiStatements; i++)
	{
		pcStatement = pcBody->macpStatements.GetPtr(i);
		pcDeclaration = (pcStatement->GetKind() == CPPS_DeclarationStatement) ? (CCPPSyntaxSimpleDeclaration*)((CCPPSyntaxDeclarationStatement*)pcStatement)->mpcDeclaration : NULL;
		bPlain = pcDeclaration && (pcDeclaration->GetKind() == CPPS_SimpleDeclaration) && (pcDeclaration->macpDeclarators.NumElements() > 0) && pcUnit->GetRange(pcStatement, &sRange);
		for (j = 0; bPlain && (j < pcDeclaration->macpDeclarators.NumElements()); j++)
		{
			pcNode = pcDeclaration->macpDeclarators.GetPtr(j);
			bPlain = (pcNode->GetKind() == CPPS_Declarator) || ((pcNode->GetKind() == CPPS_InitDeclarator) && (((CCPPSyntaxInitDeclarator*)pcNode)->meInitializer == CPPI_None));
		}
		if (!bPlain)
		{
			break;
		}
		FindIDERangeOffsets(szText, &sRange, &psDest->asDeclarations.Add()->uiStart, &uiEnd);
		psDest->asDeclarations.Tail()->uiEnd = uiEnd;
		for (j = 0; j < pcDeclaration->macpDeclarators.NumElements(); j++)
		{
			pcNode = pcDeclaration->macpDeclarators.GetPtr(j);
			pcDeclarator = (pcNode->GetKind() == CPPS_InitDeclarator) ? ((CCPPSyntaxInitDeclarator*)pcNode)->mpcDeclarator : (CCPPSyntaxDeclarator*)pcNode;
			if (pcDeclarator && pcDeclarator->GetName())
			{
				szLine.Init();
				pcUnit->AppendTokens(pcDeclarator->GetName()->miFirstToken, pcDeclarator->GetName()->miLastToken, &szLine);
				psDest->aszDeclared.Add(szLine.Text());
				szLine.Kill();
			}
		}
		uiFirst = i + 1;
	}

	//What else it declares.
	cNames.mpcUnit = pcUnit;
	cNames.mpaszNames = &psDest->aszInner;
	for (i = uiFirst; i < uiStatements; i++)
	{
		psDest->bBraces = psDest->bBraces || (pcBody->macpStatements.GetPtr(i)->GetKind() == CPPS_DeclarationStatement);
		cNames.Look(pcBody->macpStatements.GetPtr(i));
	}

	ReadStatics(pcUnit, pcBody, szText, psDest);

	//Whether it returns before its end: its body is then written by cExit, which reads what it needs.
	psDest->cExit.Read(pcUnit, pcBody, uiFirst, szText);
	psDest->bExits = psDest->cExit.IsEarly() || (psDest->bBraces && (psDest->cExit.GetWhyNot()[0] == '\0'));
	if (psDest->bExits)
	{
		return true;
	}

	//What it returns, at its end.
	pcStatement = (uiStatements > 0) ? pcBody->macpStatements.GetPtr(uiStatements - 1) : NULL;
	uiLast = uiStatements;
	if (pcStatement && (pcStatement->GetKind() == CPPS_ReturnStatement))
	{
		uiLast = uiStatements - 1;
		*ppcValue = ((CCPPSyntaxReturnStatement*)pcStatement)->mpcValue;
		if (*ppcValue)
		{
			if (!pcUnit->GetRange(*ppcValue, &sRange) && !pcUnit->GetEnclosedRange(*ppcValue, &sRange))
			{
				return !Refuse(psDest, "what it returns can't be read (a macro makes it)");
			}
			FindIDERangeOffsets(szText, &sRange, &psDest->uiValue, &psDest->uiValueEnd);
			cEffects.mbEffects = false;
			cEffects.Look(*ppcValue);
			psDest->bValueEffects = cEffects.mbEffects;
		}
	}
	psDest->bExpression = (uiStatements == 1) && (*ppcValue != NULL);

	//Its statements between those and its return.
	if (uiFirst < uiLast)
	{
		if (!pcUnit->GetTokensRange(pcBody->macpStatements.GetPtr(uiFirst)->miFirstToken, pcBody->macpStatements.GetPtr(uiLast - 1)->miLastToken, &sRange))
		{
			return !Refuse(psDest, "its statements can't be read (a macro makes them)");
		}
		psDest->uiStatements = FindIDETextOffset(szText, sRange.iLine, 0);
		psDest->uiStatementsEnd = FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn);
		psDest->szBodyIndent.AppendSubString(szText, psDest->uiStatements, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The places in the body that are written differently where it is
// inlined: its parameters, its class's members named alone, this, its
// class's types and constants, and its class template's parameters; and
// the last two in what a variable is declared as where it is inlined: the
// type it returns, and that of a parameter the body changes, which gets a
// variable of its own.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ReadReplaces(CIDERefactorUnit* pcUnit, SIDESignatureSite* psSite, const char* szText, SIDEFunctionInlining* psDest)
{
	CIDECodeModel*				pcModel;
	CArrayIDEFileRanges			asRanges;
	CArrayIDELocations			asLocations;
	CArrayChars					aszKeys;
	CArrayChars					aszBases;
	SIDELocation*				psLocation;
	CCPPSyntax*					pcNode;
	CCPPSyntax*					pcUse;
	CCPPSyntax*					pcParent;
	CCPPSyntaxBinaryExpression*	pcBinary;
	SPreprocessedToken*			psSource;
	SCPPSyntaxRange				sRange;
	SIDEFileRange*				psRange;
	CChars						szScope;
	CChars						szTemplate;
	CChars						szName;
	size						uiBody;
	size						uiBodyEnd;
	size						uiAt;
	size						uiBefore;
	size						uiUses;
	size						i;
	size						j;
	size						k;
	int32						iFirst;
	int32						iLast;
	int32						iToken;
	int							iKind;
	int							iWritten;
	uint8						uiKind;
	ECPPSyntax					eParent;
	SIDEWrittenParameter*		psParameter;
	bool						bOperand;
	bool						bArrow;
	bool						bChanged;

	pcModel = mpcContent->GetCodeModel();
	FindIDERangeOffsets(szText, &psSite->sBody, &uiBody, &uiBodyEnd);

	//Its parameters.
	for (i = 0; psDest->bPossible && (i < psSite->asParameters.NumElements()); i++)
	{
		uiUses = 0;
		bChanged = false;
		asLocations.Init();
		if (!psSite->asParameters.Get(i)->szKey.Empty())
		{
			pcModel->GetSymbolLocations(psSite->asParameters.Get(i)->szKey.Text(), &asLocations, &uiKind);
		}
		for (j = 0; psDest->bPossible && (j < asLocations.NumElements()); j++)
		{
			psLocation = asLocations.Get(j);
			uiAt = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
			if ((psLocation->uiRole != CPPIR_Reference) || (StringInsensitiveCompare(psLocation->szFileName.Text(), psDest->szFileName.Text()) != 0) || (uiAt < uiBody) || (uiAt >= uiBodyEnd))
			{
				continue;
			}
			iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
			pcNode = pcUnit->FindNodeOfTokens(iToken, iToken);
			pcUse = pcNode ? pcUnit->FindAncestor(pcNode, CPPS_IdExpression) : NULL;
			if (!pcUse)
			{
				Refuse(psDest, "a macro names one of its parameters");
				break;
			}
			while (pcUse->mpcParent && (pcUse->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
			{
				pcUse = pcUse->mpcParent;
			}
			pcParent = pcUse->mpcParent;
			eParent = pcParent ? pcParent->GetKind() : CPPS_TranslationUnit;
			pcBinary = (eParent == CPPS_BinaryExpression) ? (CCPPSyntaxBinaryExpression*)pcParent : NULL;
			if ((pcUnit->GetPass()->FindChanges(pcUse) != 0) || (pcBinary && (pcBinary->meOperator == CT_Assignment) && (pcBinary->mpcLeft == pcUse)))
			{
				bChanged = true;
			}
			bOperand = (eParent == CPPS_UnaryExpression) || (eParent == CPPS_CastExpression) || (eParent == CPPS_ConditionalExpression) || (eParent == CPPS_MemberExpression) ||
					   (eParent == CPPS_SubscriptExpression) || (pcBinary && !(((pcBinary->meOperator == CT_Assignment) || (pcBinary->meOperator == CT_Comma)) && (pcBinary->mpcRight == pcUse)));
			if (pcUse->miFirstToken != pcNode->miFirstToken)
			{
				//In parentheses of its own already.
				bOperand = false;
			}
			AddReplace(psDest, uiAt, uiAt + (size)psLocation->iLength, IDE_INLINE_PARAMETER, (int)i, bOperand);
			uiUses++;
		}
		KillIDELocations(&asLocations);

		//One the body changes gets a variable of its own where it is inlined, if its type can be written for one; a
		//reference is the argument itself.
		szScope.Init();
		szName.Init();
		psRange = psDest->asOwnTypes.Add();
		psRange->Init("", 0, 0, 0, 0);
		if (bChanged && psDest->bPossible)
		{
			psParameter = psSite->asParameters.Get(i);
			uiAt = FindIDETextOffset(szText, psParameter->sAll.iLine, psParameter->sAll.iColumn);
			uiBefore = FindIDETextOffset(szText, psParameter->sName.iLine, psParameter->sName.iColumn);
			if (psParameter->bName && (uiBefore > uiAt))
			{
				szScope.AppendSubString(szText, uiAt, uiBefore);
				szScope.StripWhitespace(true);
				psRange->Kill();
				psRange->Init(psDest->szFileName.Text(), psParameter->sAll.iLine, psParameter->sAll.iColumn, psParameter->sName.iLine, psParameter->sName.iColumn);
				psRange->uiStart = uiAt;
				psRange->uiEnd = SkipIDEWhiteSpaceBack(szText, uiBefore);
			}
			uiAt = FindIDETextOffset(szText, psParameter->sName.iEndLine, psParameter->sName.iEndColumn);
			uiBefore = psParameter->bDefault ? FindIDETextOffset(szText, psParameter->sDefault.iLine, psParameter->sDefault.iColumn) : FindIDETextOffset(szText, psParameter->sAll.iEndLine, psParameter->sAll.iEndColumn);
			szTemplate.Init();
			if (uiBefore > uiAt)
			{
				szTemplate.AppendSubString(szText, uiAt, uiBefore);
				szTemplate.StripWhitespace();
			}
			GetIDESymbolName(psParameter->szKey.Text(), &szName);
			if (szScope.Empty() || !szTemplate.Empty())
			{
				psDest->bPossible = false;
				psDest->szWhyNot.Set("it changes its parameter ");
				psDest->szWhyNot.Append(szName)->Append(", which a variable can't be made for (an array, or a pointer to a function)");
				szName.Clear();
			}
			else if (szScope.Text()[szScope.Length() - 1] == '&')
			{
				szName.Clear();
			}
			else
			{
				for (j = 0; j < psDest->asReplaces.NumElements(); j++)
				{
					if ((psDest->asReplaces.Get(j)->iKind == IDE_INLINE_PARAMETER) && (psDest->asReplaces.Get(j)->iIndex == (int)i))
					{
						psDest->asReplaces.Get(j)->iKind = IDE_INLINE_OWN_PARAMETER;
					}
				}
				uiUses = 1;
				psDest->bExpression = false;
			}
			szTemplate.Kill();
		}
		psDest->aszOwnParameters.Add(szName.Text());
		szName.Kill();
		szScope.Kill();
		psDest->aiParameterUses.Add((int)uiUses);
	}
	if (!psDest->bPossible)
	{
		return;
	}

	//Where the rest are looked for: the body, then the types.
	asRanges.Init();
	asRanges.Add()->Init(psDest->szFileName.Text(), psSite->sBody.iLine, psSite->sBody.iColumn, psSite->sBody.iEndLine, psSite->sBody.iEndColumn);
	for (i = 0; i <= psDest->asOwnTypes.NumElements(); i++)
	{
		psRange = (i < psDest->asOwnTypes.NumElements()) ? psDest->asOwnTypes.Get(i) : &psDest->sReturnType;
		if ((i == psDest->asOwnTypes.NumElements()) ? !psDest->szReturnType.Empty() : !psDest->aszOwnParameters.Get(i)->Empty())
		{
			asRanges.Add()->Init(psRange->szFileName.Text(), psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
		}
	}

	//Its class's members, types and constants, and its bases', where they are named alone.
	if (!psDest->szClassKey.Empty())
	{
		aszBases.Init();
		pcModel->FindClassBases(psDest->szClassKey.Text(), true, &aszBases);
		aszBases.Add(psDest->szClassKey.Text());
		aszKeys.Init();
		pcModel->FindSymbolsUsedIn(&asRanges, &aszKeys);
		for (i = 0; i < aszKeys.NumElements(); i++)
		{
			szScope.Init();
			szName.Init();
			GetIDEScopedKey(pcModel, aszKeys.GetText(i), &szName);
			GetIDESymbolScope(szName.Text(), &szScope);
			szName.Kill();
			asLocations.Init();
			if (aszBases.Contains(szScope.Text()) && pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiKind))
			{
				iKind = ((uiKind == CPPSK_Field) || IsCPPFunctionKind(uiKind) || (uiKind == CPPSK_Variable)) ? IDE_INLINE_MEMBER : IDE_INLINE_SCOPED;
				for (j = 0; j < asLocations.NumElements(); j++)
				{
					psLocation = asLocations.Get(j);
					uiAt = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
					for (k = 0; (k < asRanges.NumElements()) && !asRanges.Get(k)->Has(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn); k++)
					{
					}
					if ((psLocation->uiRole != CPPIR_Reference) || (k == asRanges.NumElements()))
					{
						continue;
					}
					uiBefore = SkipIDEBlanksBack(szText, uiAt);
					if ((uiBefore > 0) && ((szText[uiBefore - 1] == '.') || (szText[uiBefore - 1] == '~') || ((uiBefore > 1) && (szText[uiBefore - 1] == '>') && (szText[uiBefore - 2] == '-')) ||
						((uiBefore > 1) && (szText[uiBefore - 1] == ':') && (szText[uiBefore - 2] == ':'))))
					{
						continue;
					}
					//A type names a member (an array's length) by its class, not by an object.
					iWritten = (k == 0) ? iKind : IDE_INLINE_SCOPED;
					AddReplace(psDest, uiAt, uiAt, iWritten, 0, false);
					if (iWritten == IDE_INLINE_MEMBER)
					{
						psDest->bNamesMembers = true;
					}
				}
			}
			KillIDELocations(&asLocations);
			szScope.Kill();
		}
		aszKeys.Kill();
		aszBases.Kill();
	}

	//this, and its class template's parameters.
	szTemplate.Init(psSite->bInClass ? psSite->szClassTemplate.Text() : psSite->szOwnTemplate.Text());
	if (szTemplate.Contains("<") && !psDest->szClassKey.Empty())
	{
		//The class's are the first template<...>'s (a member template's follows it).
		FindSourceTemplateParameterNames(szTemplate.Text(), &psDest->aszTemplateParameters);
	}
	szTemplate.Kill();
	for (k = 0; k < asRanges.NumElements(); k++)
	{
		psRange = asRanges.Get(k);
		if (!pcUnit->FindTokensIn(psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn, &iFirst, &iLast))
		{
			continue;
		}
		for (iToken = iFirst; iToken <= iLast; iToken++)
		{
			iKind = pcUnit->IsToken(iToken, "this") ? IDE_INLINE_THIS_WORD : -1;
			for (i = 0; (iKind < 0) && (i < psDest->aszTemplateParameters.NumElements()); i++)
			{
				if (pcUnit->IsToken(iToken, psDest->aszTemplateParameters.GetText(i)) && !pcUnit->IsToken(iToken - 1, ".") && !pcUnit->IsToken(iToken - 1, "->") && !pcUnit->IsToken(iToken - 1, "::"))
				{
					iKind = IDE_INLINE_TEMPLATE;
					break;
				}
			}
			psSource = pcUnit->GetTokeniser()->GetSource(pcUnit->GetTokeniser()->Get((size)iToken));
			bArrow = (iKind == IDE_INLINE_THIS_WORD) && (iToken < iLast) && pcUnit->IsToken(iToken + 1, "->");
			psDest->bNamesMembers = psDest->bNamesMembers || (iKind == IDE_INLINE_THIS_WORD);
			if ((iKind >= 0) && (psSource->iExpansion == -1) && pcUnit->GetTokensRange(iToken, bArrow ? iToken + 1 : iToken, &sRange))
			{
				AddReplace(psDest, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn), FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn), bArrow ? IDE_INLINE_THIS_ARROW : iKind, (iKind == IDE_INLINE_TEMPLATE) ? (int)i : 0, false);
			}
		}
	}
	KillIDEFileRanges(&asRanges);
}


//////////////////////////////////////////////////////////////////////////
//
// The names of the variables its body declares, and the places it names
// each, which are written differently where the calling function has the
// name.  One that a macro names, or that isn't found everywhere the body
// has the word (it is a type's too, or an #if leaves text out), can't be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ReadVariables(CIDERefactorUnit* pcUnit, SIDESignatureSite* psSite, const char* szText, SIDEFunctionInlining* psDest)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	CArrayChars			aszKeys;
	SIDELocation*		psLocation;
	SPreprocessedToken*	psSource;
	SCPPSyntaxRange		sRange;
	CChars				szName;
	size				uiBody;
	size				uiBodyEnd;
	size				uiAt;
	size				i;
	size				j;
	size				k;
	int32				iFirst;
	int32				iLast;
	int32				iToken;
	uint8				uiKind;
	bool				bRenamable;
	bool				bDirectives;

	pcModel = mpcContent->GetCodeModel();
	FindIDERangeOffsets(szText, &psSite->sBody, &uiBody, &uiBodyEnd);
	bDirectives = false;
	for (uiAt = uiBody; (uiAt < uiBodyEnd) && !bDirectives; uiAt = FindIDELineEnd(szText, uiAt) + 1)
	{
		for (i = uiAt; (szText[i] == ' ') || (szText[i] == '\t'); i++)
		{
		}
		bDirectives = (szText[i] == '#');
	}
	for (i = 0; i < psDest->aszDeclared.NumElements(); i++)
	{
		psDest->aszVariables.AddIfUnique(psDest->aszDeclared.GetText(i));
	}
	for (i = 0; i < psDest->aszInner.NumElements(); i++)
	{
		psDest->aszVariables.AddIfUnique(psDest->aszInner.GetText(i));
	}

	//Where the index has each.
	for (i = 0; i < psDest->aszVariables.NumElements(); i++)
	{
		bRenamable = !bDirectives;
		aszKeys.Init();
		pcModel->FindLocals(psDest->sSignature.szKey.Text(), psDest->szFileName.Text(), psDest->aszVariables.GetText(i), &aszKeys);
		for (j = 0; j < aszKeys.NumElements(); j++)
		{
			asLocations.Init();
			pcModel->GetSymbolLocations(aszKeys.GetText(j), &asLocations, &uiKind);
			for (k = 0; k < asLocations.NumElements(); k++)
			{
				psLocation = asLocations.Get(k);
				uiAt = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
				if ((psLocation->uiFlags & (CPPIF_MACRO | CPPIF_MACRO_BODY)) || (StringInsensitiveCompare(psLocation->szFileName.Text(), psDest->szFileName.Text()) != 0) || (uiAt < uiBody) || (uiAt >= uiBodyEnd))
				{
					bRenamable = false;
				}
				else
				{
					AddReplace(psDest, uiAt, uiAt + (size)psLocation->iLength, IDE_INLINE_OWN_VARIABLE, (int)i, false);
				}
			}
			KillIDELocations(&asLocations);
		}
		aszKeys.Kill();
		psDest->aiRenamable.Add(bRenamable);
	}

	//Every name the body writes, and one that is a variable's word but not found above.
	if (pcUnit->FindTokensIn(psSite->sBody.iLine, psSite->sBody.iColumn, psSite->sBody.iEndLine, psSite->sBody.iEndColumn, &iFirst, &iLast))
	{
		for (iToken = iFirst; iToken <= iLast; iToken++)
		{
			if (!pcUnit->GetTokeniser()->Get((size)iToken)->IsIdentifier())
			{
				continue;
			}
			psSource = pcUnit->GetTokeniser()->GetSource(pcUnit->GetTokeniser()->Get((size)iToken));
			szName.Init();
			szName.Append(psSource->szText, psSource->uiLength);
			psDest->aszBodyNames.AddIfUnique(szName.Text());
			i = psDest->aszVariables.GetIndex(szName.Text());
			if ((i != ARRAY_ELEMENT_NOT_FOUND) && (psSource->iExpansion == -1) && !pcUnit->IsToken(iToken - 1, ".") && !pcUnit->IsToken(iToken - 1, "->") && !pcUnit->IsToken(iToken - 1, "::") && pcUnit->GetTokensRange(iToken, iToken, &sRange))
			{
				uiAt = FindIDETextOffset(szText, sRange.iLine, sRange.iColumn);
				bRenamable = false;
				for (j = 0; (j < psDest->asReplaces.NumElements()) && !bRenamable; j++)
				{
					bRenamable = (psDest->asReplaces.Get(j)->uiStart == uiAt) && (psDest->asReplaces.Get(j)->iKind == IDE_INLINE_OWN_VARIABLE);
				}
				if (!bRenamable)
				{
					psDest->aiRenamable.SetValue(i, false);
				}
			}
			szName.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A call of the function, read where it is written: what it is called
// on, its arguments, the statement it is in and what it is to it, and
// the function it is in.  False if it can't be read (a macro makes it).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::ReadCall(SIDESignatureCall* psCall, CCPPSyntax* pcValue, SIDEFunctionInlining* psDest, int iCaretLine, const char* szCaretFile)
{
	CIDERefactorUnit				cUnit;
	CArrayChars						aszDerived;
	CTextFile						cFile;
	SIDEInlineCall*					psInline;
	CCPPSyntax*						pcCallee;
	CCPPSyntaxCallExpression*		pcCall;
	CCPPSyntaxMemberExpression*		pcMember;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	SCPPSyntaxRange					sRange;
	const char*						szFile;
	size							i;
	bool							bChecked;
	bool							bResult;

	//Its types are asked for by a class template's arguments, and by what a derived class may name of another object's.
	bChecked = (psDest->aszTemplateParameters.NumElements() > 0);
	if (!bChecked && !psDest->szClassKey.Empty())
	{
		aszDerived.Init();
		bChecked = mpcContent->GetCodeModel()->FindClassDerived(psDest->szClassKey.Text(), false, &aszDerived) > 0;
		aszDerived.Kill();
	}
	cFile.Init();
	cUnit.Init();
	szFile = GetIDEInlineText(mpcContent, psCall->szFileName.Text(), &cFile);
	bResult = szFile && cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psCall->szFileName.Text(), bChecked);
	pcCall = NULL;
	pcCallee = NULL;
	if (bResult)
	{
		pcCall = FindCallNode(&cUnit, psCall, &pcCallee);
		bResult = pcCall && (pcCall->mpcCallee == pcCallee) && cUnit.GetRange(pcCall, &sRange);
	}
	if (bResult && !bChecked && (AsksAddress(pcCall, pcCallee) || AsksPointer(psDest, pcCallee)))
	{
		//Whether an "&" or a "->" is a class's own is asked of the types.
		cUnit.Kill();
		cUnit.Init();
		bResult = cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psCall->szFileName.Text(), true);
		pcCall = bResult ? FindCallNode(&cUnit, psCall, &pcCallee) : NULL;
		bResult = pcCall && cUnit.GetRange(pcCall, &sRange);
	}
	if (!bResult)
	{
		cUnit.Kill();
		cFile.Kill();
		return false;
	}

	psInline = NewInlineCall(psCall, szFile, &sRange, iCaretLine, szCaretFile);
	for (i = 0; i < psInline->aszArguments.NumElements(); i++)
	{
		psInline->aiAddresses.Add((i < pcCall->macpArguments.NumElements()) && IsObjectAddress(&cUnit, pcCall->macpArguments.GetPtr(i)));
	}
	pcMember = ReadCallObject(&cUnit, szFile, pcCallee, psInline);
	if (cUnit.IsChecked() && pcMember && pcMember->mpcObject && !psInline->szObject.Empty())
	{
		cUnit.AppendTypeKey(pcMember->mpcObject, &psInline->szObjectClass);
	}
	ReadCallContext(&cUnit, szFile, pcCall, pcValue, psInline);
	pcFunction = ReadCallingFunction(&cUnit, szFile, psCall, pcCall, psDest, psInline);
	if (psInline->iContext == IDE_CALL_HOISTED)
	{
		SuggestCallVariable(&cUnit, pcCall, pcFunction != NULL, psDest, psInline);
	}
	if (bChecked && cUnit.IsChecked() && pcMember && pcMember->mpcObject && psInline->bOutside)
	{
		ReadInstanceArguments(&cUnit, pcMember, psInline);
	}
	if (psDest->bExits)
	{
		ReadCallExits(&cUnit, szFile, pcCall, pcFunction, psDest, psInline);
		ChooseReturns(psDest, psInline);
	}

	psDest->apsCalls.Add(psInline);
	psDest->bSelectedCall = psDest->bSelectedCall || psInline->bSelected;
	cUnit.Kill();
	cFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The call whose callee is named at the call's place, and its callee
// (*ppcCallee).  NULL if the name isn't a callee's.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxCallExpression* CIDEInlineFunction::FindCallNode(CIDERefactorUnit* pcUnit, SIDESignatureCall* psCall, CCPPSyntax** ppcCallee)
{
	CCPPSyntax*	pcCallee;
	int32		iToken;
	int			iDepth;

	iToken = pcUnit->FindTokenAt(psCall->iLine, psCall->iColumn);
	pcCallee = pcUnit->FindNodeOfTokens(iToken, iToken);
	for (iDepth = 0; pcCallee && pcCallee->mpcParent && (pcCallee->mpcParent->GetKind() != CPPS_CallExpression) && (iDepth < 8); iDepth++)
	{
		pcCallee = pcCallee->mpcParent;
	}
	*ppcCallee = pcCallee;
	return (pcCallee && pcCallee->mpcParent && (pcCallee->mpcParent->GetKind() == CPPS_CallExpression)) ? (CCPPSyntaxCallExpression*)pcCallee->mpcParent : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The call's own record: where it is, whether it is the one at the caret,
// and its arguments with what each does.
//
//////////////////////////////////////////////////////////////////////////
SIDEInlineCall* CIDEInlineFunction::NewInlineCall(SIDESignatureCall* psCall, const char* szFile, SCPPSyntaxRange* psRange, int iCaretLine, const char* szCaretFile)
{
	SIDEInlineCall*	psInline;
	CChars			szText;
	size			i;

	psInline = NewMalloc<SIDEInlineCall>();
	psInline->Init();
	psInline->szFileName.Set(psCall->szFileName);
	psInline->iLine = psCall->iLine;
	FindIDERangeOffsets(szFile, psRange, &psInline->uiStart, &psInline->uiEnd);
	psInline->bSelected = (psCall->iLine == iCaretLine) && (StringInsensitiveCompare(psCall->szFileName.Text(), szCaretFile) == 0);
	for (i = 0; i < psCall->asArguments.NumElements(); i++)
	{
		szText.Init();
		AppendIDERangeText(szFile, psCall->asArguments.Get(i), &szText);
		psInline->aszArguments.Add(szText.Text());
		szText.Kill();
		psInline->aiEffects.Add(psCall->aiEffects.GetValue(i));
	}
	return psInline;
}


//////////////////////////////////////////////////////////////////////////
//
// What an expression takes the address of ("cOther" of "&cOther", brackets
// round it or not), NULL if it isn't an "&".
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CIDEInlineFunction::GetAddressed(CCPPSyntax* pcExpression)
{
	pcExpression = pcExpression->WithoutParentheses();
	if ((pcExpression->GetKind() != CPPS_UnaryExpression) || (((CCPPSyntaxUnaryExpression*)pcExpression)->meOperator != CT_BitwiseAnd))
	{
		return NULL;
	}
	return ((CCPPSyntaxUnaryExpression*)pcExpression)->mpcOperand;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an expression is the address of an object of a class, so that
// "->" on it is "." on the object.  An operator & of the class's own gives
// something else (a Ptr's, what it points to).  False if the types aren't
// known.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsObjectAddress(CIDERefactorUnit* pcUnit, CCPPSyntax* pcExpression)
{
	CCPPSyntax*	pcObject;
	CChars		szAddress;
	CChars		szObject;
	int32		iAddress;
	int32		iObject;
	bool		bResult;

	pcObject = GetAddressed(pcExpression);
	if (!pcObject || !pcUnit->IsChecked())
	{
		return false;
	}
	szAddress.Init();
	szObject.Init();
	bResult = pcUnit->AppendTypeKey(pcExpression->WithoutParentheses(), &szAddress, &iAddress) && pcUnit->AppendTypeKey(pcObject, &szObject, &iObject) &&
			  (iAddress == 1) && (iObject == 0) && szAddress.Equals(szObject);
	szObject.Kill();
	szAddress.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call has an address in its arguments, or is made on one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::AsksAddress(CCPPSyntaxCallExpression* pcCall, CCPPSyntax* pcCallee)
{
	CCPPSyntaxMemberExpression*	pcMember;
	size						i;

	for (i = 0; i < pcCall->macpArguments.NumElements(); i++)
	{
		if (GetAddressed(pcCall->macpArguments.GetPtr(i)))
		{
			return true;
		}
	}
	pcMember = (pcCallee->GetKind() == CPPS_MemberExpression) ? (CCPPSyntaxMemberExpression*)pcCallee : NULL;
	return pcMember && pcMember->mpcObject && pcMember->mbArrow && GetAddressed(pcMember->mpcObject);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body has a "this" that isn't before "->", and a call is made
// by "->" on something: if that is an object with an operator -> of its
// own (a Ptr), it isn't the pointer the body's "this" is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::AsksPointer(SIDEFunctionInlining* psInlining, CCPPSyntax* pcCallee)
{
	size	i;

	if ((pcCallee->GetKind() != CPPS_MemberExpression) || !((CCPPSyntaxMemberExpression*)pcCallee)->mbArrow)
	{
		return false;
	}
	for (i = 0; i < psInlining->asReplaces.NumElements(); i++)
	{
		if (psInlining->asReplaces.Get(i)->iKind == IDE_INLINE_THIS_WORD)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What an operator of a class's own that takes nothing gives, NULL if the
// class declares none.
//
//////////////////////////////////////////////////////////////////////////
static SCPP65Type* GetIDEOperatorResult(CCPPClass* pcClass, const char* szOperator)
{
	CCPPFunction*	pcFunction;
	SCPP65Type*		psResult;
	CChars			szName;
	size			i;

	psResult = NULL;
	for (i = 0; !psResult && (i < pcClass->mapcMembers.NumElements()); i++)
	{
		pcFunction = pcClass->mapcMembers.GetPtr(i);
		if (!pcFunction->mpcDeclarator || !pcFunction->mpcDeclarator->GetName() || (pcFunction->mapsParameters.NumElements() > 0))
		{
			continue;
		}
		szName.Init();
		pcFunction->mpcDeclarator->GetName()->PrettyPrint(&szName, 0);
		if (szName.Equals(szOperator))
		{
			psResult = pcFunction->mpsReturn;
		}
		szName.Kill();
	}
	return psResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether "&" on an object of a class gives the pointer its "->" goes
// through (a Ptr's), and not the object's own address or something else.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsAddressArrow(CCPPClass* pcClass)
{
	SCPP65Type*	psArrow;
	SCPP65Type*	psAddress;

	psArrow = GetIDEOperatorResult(pcClass, "operator ->");
	psAddress = GetIDEOperatorResult(pcClass, "operator &");
	return psArrow && psAddress && psArrow->IsPointer() && psAddress->Equals(psArrow);
}


//////////////////////////////////////////////////////////////////////////
//
// What it is called on (szObject, szThis, and whether working it out does
// anything).  Through an address taken there ("(&cOther)->Kind()") it is
// the object itself, by ".".  The member expression it is called through,
// NULL if none.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxMemberExpression* CIDEInlineFunction::ReadCallObject(CIDERefactorUnit* pcUnit, const char* szFile, CCPPSyntax* pcCallee, SIDEInlineCall* psInline)
{
	CCPPSyntaxMemberExpression*	pcMember;
	CCPPSyntax*					pcObject;
	CIDEEffectFinder			cEffects;
	SCPP65Type*					psType;
	SCPPSyntaxRange				sRange;
	CChars						szText;
	bool						bArrow;

	pcMember = (pcCallee->GetKind() == CPPS_MemberExpression) ? (CCPPSyntaxMemberExpression*)pcCallee : NULL;
	pcObject = pcMember ? pcMember->mpcObject : NULL;
	bArrow = pcMember && pcMember->mbArrow;
	if (pcObject && bArrow && IsObjectAddress(pcUnit, pcObject))
	{
		pcObject = GetAddressed(pcObject);
		bArrow = false;
	}
	if (pcObject && pcUnit->GetRange(pcObject, &sRange))
	{
		szText.Init();
		AppendIDERangeText(szFile, &sRange, &szText);
		if (!bArrow && IsIDECompoundText(szText.Text()))
		{
			szText.Insert(0, "(");
			szText.Append(')');
		}
		if (!szText.Equals("this"))
		{
			psInline->szObject.Set(szText);
			psInline->szObject.Append(bArrow ? "->" : ".");
			psInline->szThis.Set(bArrow ? "" : "&");
			psInline->szThis.Append(szText);
			psType = bArrow ? pcUnit->GetType(pcObject) : NULL;
			psType = (psType && psType->IsReference()) ? psType->psBase : psType;
			if (psType && psType->IsClass())
			{
				//Through a "->" of the class's own, what is called on is what that gives.
				if (IsAddressArrow(psType->pcClass))
				{
					psInline->szThis.Insert(0, "&");
				}
				else
				{
					psInline->szThis.Append(".operator->()");
				}
			}
			cEffects.mbEffects = false;
			cEffects.Look(pcMember->mpcObject);
			psInline->bObjectEffects = cEffects.mbEffects;
		}
		szText.Kill();
	}
	return pcMember;
}


//////////////////////////////////////////////////////////////////////////
//
// What it is to the statement it is in (iContext): the statement, a
// return, an assignment's value, or taken out of a bigger expression;
// the statement's place and indent; and whether a value wraps it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ReadCallContext(CIDERefactorUnit* pcUnit, const char* szFile, CCPPSyntaxCallExpression* pcCall, CCPPSyntax* pcValue, SIDEInlineCall* psInline)
{
	CCPPSyntax*						pcTop;
	CCPPSyntax*						pcParent;
	CCPPSyntax*						pcStatement;
	CCPPSyntaxBinaryExpression*		pcBinary;
	SCPPSyntaxRange					sRange;
	size							i;

	pcTop = pcCall;
	while (pcTop->mpcParent && (pcTop->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
	{
		pcTop = pcTop->mpcParent;
	}
	pcParent = pcTop->mpcParent;
	pcStatement = NULL;
	pcBinary = (pcParent && (pcParent->GetKind() == CPPS_BinaryExpression)) ? (CCPPSyntaxBinaryExpression*)pcParent : NULL;
	if (pcParent && (pcParent->GetKind() == CPPS_ExpressionStatement))
	{
		psInline->iContext = IDE_CALL_STATEMENT;
		pcStatement = pcParent;
	}
	else if (pcParent && (pcParent->GetKind() == CPPS_ReturnStatement))
	{
		psInline->iContext = IDE_CALL_RETURNED;
		pcStatement = pcParent;
	}
	else if (pcBinary && (pcBinary->meOperator == CT_Assignment) && (pcBinary->mpcRight == pcTop) && pcBinary->mpcParent && (pcBinary->mpcParent->GetKind() == CPPS_ExpressionStatement) &&
			 pcUnit->GetRange(pcBinary->mpcLeft, &sRange))
	{
		psInline->iContext = IDE_CALL_ASSIGNED;
		pcStatement = pcBinary->mpcParent;
		AppendIDERangeText(szFile, &sRange, &psInline->szAssigned);
	}
	else
	{
		//Inside a bigger expression: it may be taken out of it.
		pcStatement = FindIDEHoistStatement(pcUnit, pcTop);
		if (pcStatement)
		{
			psInline->iContext = IDE_CALL_HOISTED;
		}
	}
	if (pcStatement && !(pcStatement->mpcParent && ((pcStatement->mpcParent->GetKind() == CPPS_CompoundStatement) || (pcStatement->mpcParent->GetKind() == CPPS_CaseStatement))))
	{
		//Not in braces: more statements can't be written where it is.
		pcStatement = NULL;
	}
	if (pcStatement && pcUnit->GetRange(pcStatement, &sRange))
	{
		psInline->uiStatement = FindIDETextOffset(szFile, sRange.iLine, 0);
		psInline->uiStatementEnd = FindIDETextOffset(szFile, sRange.iEndLine, sRange.iEndColumn);
		psInline->szIndent.AppendSubString(szFile, psInline->uiStatement, FindIDETextOffset(szFile, sRange.iLine, sRange.iColumn));
		if (psInline->uiStatement + psInline->szIndent.Length() != FindIDETextOffset(szFile, sRange.iLine, sRange.iColumn))
		{
			psInline->iContext = IDE_CALL_IN_EXPRESSION;
		}
		for (i = 0; i < psInline->szIndent.Length(); i++)
		{
			if ((psInline->szIndent.Text()[i] != ' ') && (psInline->szIndent.Text()[i] != '\t'))
			{
				//Something is on its line before it ("if (x) Fill();"): it isn't a line of its own.
				psInline->iContext = IDE_CALL_IN_EXPRESSION;
			}
		}
	}
	else
	{
		psInline->iContext = IDE_CALL_IN_EXPRESSION;
	}
	psInline->bWrapped = pcValue && mpcContent->GetInlineVariable()->IsWrapped(pcValue, pcTop);
}


//////////////////////////////////////////////////////////////////////////
//
// The function it is in: whether that is one of the class's (bOutside),
// where its declarations are, and the names it writes.  The function's
// definition, NULL if it isn't in one.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxFunctionDefinition* CIDEInlineFunction::ReadCallingFunction(CIDERefactorUnit* pcUnit, const char* szFile, SIDESignatureCall* psCall, CCPPSyntaxCallExpression* pcCall, SIDEFunctionInlining* psDest, SIDEInlineCall* psInline)
{
	CIDECodeModel*					pcModel;
	CIDEDeclaredNamesFinder			cNames;
	CArrayChars						aszDerived;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPSyntaxCompoundStatement*	pcBody;
	CCPPSyntaxName*					pcName;
	SPreprocessedToken*				psSource;
	SCPPSyntaxRange					sRange;
	CChars							szText;
	CChars							szKey;
	CChars							szScope;
	size							uiAt;
	size							i;
	int32							iToken;
	uint8							uiKind;

	pcModel = mpcContent->GetCodeModel();
	pcFunction = (CCPPSyntaxFunctionDefinition*)pcUnit->FindAncestor(pcCall, CPPS_FunctionDefinition);
	psInline->bOutside = !psDest->szClassKey.Empty();
	if (pcFunction)
	{
		cNames.mpcUnit = pcUnit;
		cNames.mpaszNames = &psInline->aszLocals;
		if (pcFunction->mpcDeclarator && pcFunction->mpcDeclarator->GetFunctionSuffix())
		{
			cNames.Look(pcFunction->mpcDeclarator->GetFunctionSuffix());
		}
		if (pcFunction->mpcBody)
		{
			cNames.Look(pcFunction->mpcBody);
		}
		pcName = pcFunction->mpcDeclarator ? pcFunction->mpcDeclarator->GetName() : NULL;
		szKey.Init();
		if (pcName && pcName->GetLast() && pcUnit->GetTokensRange(pcName->GetLast()->miFirstToken, pcName->GetLast()->miFirstToken, &sRange) &&
			pcModel->GetSymbolAt(psCall->szFileName.Text(), sRange.iLine, sRange.iColumn, &szKey, &uiKind))
		{
			szScope.Init();
			GetIDESymbolScope(szKey.Text(), &szScope);
			aszDerived.Init();
			pcModel->FindClassDerived(psDest->szClassKey.Text(), true, &aszDerived);
			if (pcModel->IsClassKey(szScope.Text()))
			{
				psInline->szInClass.Set(szScope);
			}
			psInline->bOutside = psInline->bOutside && !szScope.Equals(psDest->szClassKey.Text()) && !aszDerived.Contains(szScope.Text());
			aszDerived.Kill();
			szScope.Kill();
		}
		szKey.Kill();
		pcBody = (pcFunction->mpcBody && (pcFunction->mpcBody->GetKind() == CPPS_CompoundStatement)) ? (CCPPSyntaxCompoundStatement*)pcFunction->mpcBody : NULL;
		if (pcBody && pcUnit->GetTokensRange(pcBody->miFirstToken, pcBody->miFirstToken, &sRange))
		{
			psInline->uiDeclarations = FindIDETextOffset(szFile, sRange.iLine, sRange.iColumn);
			for (i = 0; (i < pcBody->macpStatements.NumElements()) && (pcBody->macpStatements.GetPtr(i)->GetKind() == CPPS_DeclarationStatement) && pcUnit->GetRange(pcBody->macpStatements.GetPtr(i), &sRange); i++)
			{
				psInline->uiDeclarations = FindIDETextOffset(szFile, sRange.iEndLine, sRange.iEndColumn);
				psInline->bDeclarations = true;
			}
			uiAt = FindIDELineEnd(szFile, psInline->uiDeclarations);
			psInline->uiDeclarations = (szFile[uiAt] == '\n') ? uiAt + 1 : uiAt;
		}
		for (iToken = pcFunction->miFirstToken; iToken <= pcFunction->miLastToken; iToken++)
		{
			if (pcUnit->GetTokeniser()->Get((size)iToken)->IsIdentifier())
			{
				psSource = pcUnit->GetTokeniser()->GetSource(pcUnit->GetTokeniser()->Get((size)iToken));
				szText.Init();
				szText.Append(psSource->szText, psSource->uiLength);
				psInline->aszNames.AddIfUnique(szText.Text());
				szText.Kill();
			}
		}
	}
	return pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// The variable what it gives goes in, where it is taken out of an
// expression: named as Introduce Variable names one.  Without a function
// it is in, or a value it gives, it stays in its expression.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::SuggestCallVariable(CIDERefactorUnit* pcUnit, CCPPSyntaxCallExpression* pcCall, bool bInFunction, SIDEFunctionInlining* psDest, SIDEInlineCall* psInline)
{
	SIDEIntroduction	sIntroduction;
	size				i;

	if (!bInFunction || psDest->szReturnType.Empty())
	{
		psInline->iContext = (psInline->iContext == IDE_CALL_HOISTED) ? IDE_CALL_IN_EXPRESSION : psInline->iContext;
	}
	else
	{
		sIntroduction.Init();
		sIntroduction.szType.Set(psDest->szReturnType);
		for (i = 0; i < psInline->aszNames.NumElements(); i++)
		{
			sIntroduction.aszUsed.Add(psInline->aszNames.GetText(i));
		}
		for (i = 0; i < psDest->aszDeclared.NumElements(); i++)
		{
			sIntroduction.aszUsed.Add(psDest->aszDeclared.GetText(i));
		}
		for (i = 0; i < psDest->aszInner.NumElements(); i++)
		{
			sIntroduction.aszUsed.Add(psDest->aszInner.GetText(i));
		}
		for (i = 0; i < psDest->aszOwnParameters.NumElements(); i++)
		{
			sIntroduction.aszUsed.Add(psDest->aszOwnParameters.GetText(i));
		}
		mpcContent->GetIntroduceVariable()->SuggestName(pcUnit, pcCall, &sIntroduction);
		psInline->szVariable.Set(sIntroduction.szSuggested);
		sIntroduction.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How a call of a function that returns before its end may let its
// returns leave: what comes after it, the if it is the condition of, and
// what can be assigned as they are made.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ReadCallExits(CIDERefactorUnit* pcUnit, const char* szFile, CCPPSyntaxCallExpression* pcCall, CCPPSyntaxFunctionDefinition* pcFunction, SIDEFunctionInlining* psDest, SIDEInlineCall* psInline)
{
	CCPPSyntax*	pcTop;
	CCPPSyntax*	pcParent;

	pcTop = pcCall;
	while (pcTop->mpcParent && (pcTop->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
	{
		pcTop = pcTop->mpcParent;
	}
	pcParent = pcTop->mpcParent;
	if (!pcFunction || !pcParent)
	{
		return;
	}
	if (psInline->iContext == IDE_CALL_STATEMENT)
	{
		psInline->iEnds = FindCallEnds(pcUnit, pcParent, pcFunction);
	}
	else if (psInline->iContext == IDE_CALL_ASSIGNED)
	{
		psInline->bAssignedName = (((CCPPSyntaxBinaryExpression*)pcParent)->mpcLeft->GetKind() == CPPS_IdExpression);
		psInline->bAssignedLocal = psInline->bAssignedName && IsOwnVariable(pcUnit, pcFunction, psInline);
		SuggestCallVariable(pcUnit, pcCall, true, psDest, psInline);
	}
	else if (psInline->iContext == IDE_CALL_HOISTED)
	{
		ReadCallBranch(pcUnit, szFile, pcTop, psDest, psInline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What comes after a call that is a statement, if nothing does
// (IDE_ENDS_): it is the last of its function, or of a loop, going out
// through the ifs and the braces it is in.
//
//////////////////////////////////////////////////////////////////////////
int CIDEInlineFunction::FindCallEnds(CIDERefactorUnit* pcUnit, CCPPSyntax* pcStatement, CCPPSyntaxFunctionDefinition* pcFunction)
{
	CCPPSyntaxCompoundStatement*	pcBlock;
	CCPPSyntax*						pcParent;
	ECPPSyntax						eKind;

	for (pcParent = pcStatement->mpcParent; pcParent; pcParent = pcParent->mpcParent)
	{
		eKind = pcParent->GetKind();
		if (eKind == CPPS_CompoundStatement)
		{
			pcBlock = (CCPPSyntaxCompoundStatement*)pcParent;
			if (pcBlock->macpStatements.GetPtr(pcBlock->macpStatements.NumElements() - 1) != pcStatement)
			{
				return IDE_ENDS_NOTHING;
			}
		}
		else if ((eKind == CPPS_WhileStatement) || (eKind == CPPS_DoStatement) || (eKind == CPPS_ForStatement) || (eKind == CPPS_RangeForStatement))
		{
			return IDE_ENDS_LOOP;
		}
		else if (pcParent == pcFunction)
		{
			return (pcFunction->mpcDeclarator && pcUnit->IsToken(pcFunction->mpcDeclarator->miFirstToken - 1, "void")) ? IDE_ENDS_FUNCTION : IDE_ENDS_NOTHING;
		}
		else if (eKind != CPPS_IfStatement)
		{
			return IDE_ENDS_NOTHING;
		}
		pcStatement = pcParent;
	}
	return IDE_ENDS_NOTHING;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call in an expression is "return !Full();", or all of the
// condition of an if that has no else and only leaves ("if (!Full())
// { return false; }"), with what that does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ReadCallBranch(CIDERefactorUnit* pcUnit, const char* szFile, CCPPSyntax* pcCall, SIDEFunctionInlining* psDest, SIDEInlineCall* psInline)
{
	CCPPSyntaxCompoundStatement*	pcBlock;
	CCPPSyntaxIfStatement*			pcIf;
	CCPPSyntax*						pcParent;
	CCPPSyntax*						pcThen;
	CCPPSyntax*						pcValue;
	CIDEEffectFinder				cEffects;
	SCPPSyntaxRange					sRange;
	CChars							szThen;
	ECPPSyntax						eKind;
	bool							bNot;

	bNot = false;
	for (pcParent = pcCall->mpcParent; pcParent; pcParent = pcParent->mpcParent)
	{
		if ((pcParent->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcParent)->meOperator == CT_LogicalNot))
		{
			bNot = !bNot;
		}
		else if (pcParent->GetKind() != CPPS_ParenthesisedExpression)
		{
			break;
		}
		pcCall = pcParent;
	}
	if (pcParent && (pcParent->GetKind() == CPPS_ReturnStatement))
	{
		psInline->bNegated = bNot;
		return;
	}
	pcIf = (pcParent && (pcParent->GetKind() == CPPS_IfStatement)) ? (CCPPSyntaxIfStatement*)pcParent : NULL;
	if (!pcIf || (pcIf->mpcCondition != pcCall) || pcIf->mpcElse || !pcIf->mpcThen || !pcUnit->GetRange(pcIf->mpcThen, &sRange))
	{
		return;
	}
	szThen.Init();
	AppendIDERangeText(szFile, &sRange, &szThen);
	pcThen = pcIf->mpcThen;
	if (pcThen->GetKind() == CPPS_CompoundStatement)
	{
		pcBlock = (CCPPSyntaxCompoundStatement*)pcThen;
		pcThen = (pcBlock->macpStatements.NumElements() == 1) ? pcBlock->macpStatements.GetPtr(0) : NULL;
	}
	eKind = pcThen ? pcThen->GetKind() : CPPS_CompoundStatement;
	if (((eKind == CPPS_ReturnStatement) || (eKind == CPPS_BreakStatement) || (eKind == CPPS_ContinueStatement)) && !szThen.Contains("//") && !szThen.Contains("/*") && !szThen.Contains("#") &&
		!ContainsWholeWord(szThen.Text(), psDest->sSignature.szOldName.Text()) && pcUnit->GetRange(pcThen, &sRange))
	{
		psInline->bBranch = true;
		psInline->bBranchOf = !bNot;
		psInline->bBranchLoop = (eKind != CPPS_ReturnStatement);
		AppendIDERangeText(szFile, &sRange, &psInline->szBranch);
		psInline->szBranch.Replace("\r", "");
		pcValue = psInline->bBranchLoop ? NULL : ((CCPPSyntaxReturnStatement*)pcThen)->mpcValue;
		psInline->bBranchCopied = !pcValue;
		if (pcValue)
		{
			cEffects.mbEffects = false;
			cEffects.Look(pcValue);
			pcValue = pcValue->WithoutParentheses();
			eKind = pcValue->GetKind();
			psInline->bBranchCopied = !cEffects.mbEffects && ((eKind == CPPS_IdExpression) || (eKind == CPPS_LiteralExpression) || (eKind == CPPS_MemberExpression) || (eKind == CPPS_ThisExpression) || (eKind == CPPS_UnaryExpression));
		}
	}
	szThen.Kill();
}


//Finds whether a function declares a variable, not a reference, of a name.
class CIDEOwnVariableFinder : public CCPPSyntaxChildVisitor
{
public:
	CIDERefactorUnit*	mpcUnit;
	const char*			mszName;
	bool				mbFound;
	bool				mbReference;

	void	Look(CCPPSyntax* pcNode)
	{
		CCPPSyntaxDeclarator*	pcDeclarator;
		int32					iToken;

		if (pcNode->GetKind() == CPPS_Declarator)
		{
			pcDeclarator = (CCPPSyntaxDeclarator*)pcNode;
			if (pcDeclarator->GetName() && (pcDeclarator->GetName()->miFirstToken == pcDeclarator->GetName()->miLastToken) && mpcUnit->IsToken(pcDeclarator->GetName()->miFirstToken, mszName))
			{
				mbFound = true;
				for (iToken = pcDeclarator->miFirstToken; iToken < pcDeclarator->GetName()->miFirstToken; iToken++)
				{
					mbReference = mbReference || mpcUnit->IsToken(iToken, "&") || mpcUnit->IsToken(iToken, "&&");
				}
			}
		}
		pcNode->VisitFields(this);
	}

	void	Visit(CCPPSyntax* pcChild) override	{ Look(pcChild); }
};


//////////////////////////////////////////////////////////////////////////
//
// What a variable the body declares inside its statements would hide of a
// call's (one of its arguments, what it is on or assigned to, what its if
// does): "an argument", or NULL.  Where the body isn't written in braces,
// anything the function the call is in names.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEInlineFunction::FindHidden(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, size uiInner)
{
	const char*	szName;
	size		i;

	szName = psInlining->aszInner.GetText(uiInner);
	for (i = 0; i < psCall->aszArguments.NumElements(); i++)
	{
		if (ContainsWholeWord(psCall->aszArguments.GetText(i), szName))
		{
			return "an argument";
		}
	}
	if (ContainsWholeWord(psCall->szObject.Text(), szName))
	{
		return "what it is on";
	}
	if ((psCall->iContext == IDE_CALL_ASSIGNED) && ContainsWholeWord(psCall->szAssigned.Text(), szName))
	{
		return "what it is assigned to";
	}
	if (psCall->bBranch && ContainsWholeWord(psCall->szBranch.Text(), szName))
	{
		return "what its if does";
	}
	return (psInlining->bBraces && !psInlining->bExits && psCall->aszNames.Contains(szName)) ? "a name" : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name is taken where a call is inlined: the function it is in
// or the body has it, or something of the body's has been given it there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsDeclared(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, const char* szName)
{
	return psCall->aszNames.Contains(szName) || psInlining->aszDeclared.Contains(szName) || psInlining->aszInner.Contains(szName) ||
		   psCall->aszOwnNames.Contains(szName) || psCall->aszOwnVariables.Contains(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the body's variables can't keep its name at a call: the
// function there uses it, or it would hide something of the call's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsVariableTaken(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, size uiVariable)
{
	const char*	szName;
	size		i;

	szName = psInlining->aszVariables.GetText(uiVariable);
	if (!psInlining->bExpression && psInlining->aszDeclared.Contains(szName) && psCall->aszNames.Contains(szName))
	{
		return true;
	}
	i = psInlining->aszInner.GetIndex(szName);
	return (i != ARRAY_ELEMENT_NOT_FOUND) && (FindHidden(psInlining, psCall, i) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what a call is assigned to is a variable of its function's own
// that the inlined body can't be reading: no argument names it, nor what
// the call is on, and its address isn't taken.  It may be given a value
// before the body has finished.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsOwnVariable(CIDERefactorUnit* pcUnit, CCPPSyntaxFunctionDefinition* pcFunction, SIDEInlineCall* psInline)
{
	CIDEOwnVariableFinder	cFinder;
	size					i;
	int32					iToken;

	cFinder.mpcUnit = pcUnit;
	cFinder.mszName = psInline->szAssigned.Text();
	cFinder.mbFound = false;
	cFinder.mbReference = false;
	cFinder.Look(pcFunction);
	if (!cFinder.mbFound || cFinder.mbReference || ContainsWholeWord(psInline->szObject.Text(), cFinder.mszName))
	{
		return false;
	}
	for (i = 0; i < psInline->aszArguments.NumElements(); i++)
	{
		if (ContainsWholeWord(psInline->aszArguments.GetText(i), cFinder.mszName))
		{
			return false;
		}
	}
	for (iToken = pcFunction->miFirstToken + 1; iToken <= pcFunction->miLastToken; iToken++)
	{
		if (pcUnit->IsToken(iToken, cFinder.mszName) && pcUnit->IsToken(iToken - 1, "&"))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the returns of a function that returns before its end become where
// a call of it is inlined, as IntelliJ's Inline Method chooses: returns
// where the call's value is returned; what ends the call's function or
// its loop where that comes next; the branch of the if that asks what it
// gives; else one exit, each setting what the value goes in.  Why it stays
// a call, if none can be (szWhyNot).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ChooseReturns(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall)
{
	CIDESingleExit*	pcExit;
	size			uiBranches;

	pcExit = &psInlining->cExit;
	if (psCall->iContext == IDE_CALL_IN_EXPRESSION)
	{
		return;
	}
	if ((psCall->iContext == IDE_CALL_RETURNED) || ((psCall->iEnds == IDE_ENDS_FUNCTION) && psInlining->bVoid && (pcExit->GetWhyNot()[0] != '\0')))
	{
		psCall->iReturns = IDE_RETURNS_KEPT;
		return;
	}
	if (pcExit->GetWhyNot()[0] != '\0')
	{
		psCall->szWhyNot.Set(pcExit->GetWhyNot());
		return;
	}
	if (psCall->bNegated && pcExit->IsEarly() && pcExit->IsNegatable())
	{
		psCall->iReturns = IDE_RETURNS_NEGATED;
		return;
	}
	if (pcExit->IsEarly() && ((psCall->iEnds == IDE_ENDS_FUNCTION) || ((psCall->iEnds == IDE_ENDS_LOOP) && !pcExit->IsReturnInLoop(false))))
	{
		psCall->iReturns = IDE_RETURNS_ENDED;
		psCall->szLeave = (psCall->iEnds == IDE_ENDS_LOOP) ? "continue;" : "return;";
		return;
	}
	uiBranches = (psCall->bBranch && psInlining->szReturnType.Equals("bool")) ? pcExit->NumBranches(psCall->bBranchOf) : 0;
	if ((uiBranches > 0) && ((uiBranches == 1) || psCall->bBranchCopied) && !(psCall->bBranchLoop && pcExit->IsReturnInLoop(true)))
	{
		psCall->iReturns = IDE_RETURNS_BRANCH;
		return;
	}
	psCall->iReturns = IDE_RETURNS_RESULT;
	pcExit->Plan(psCall->iContext != IDE_CALL_STATEMENT, psInlining->szReturnType.Text(), &psCall->sPlan);
	psCall->bOwnVariable = (psCall->iContext == IDE_CALL_ASSIGNED) && (!psCall->bAssignedName || (psCall->sPlan.bStarts && !psCall->bAssignedLocal));
	if (psCall->bOwnVariable && psCall->szVariable.Empty())
	{
		psCall->szWhyNot.Set("there can be no variable of what it returns");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class template's instance: its arguments (aszInstance), from the
// type of what the call is on, as its declaration writes it
// ("CSlot<long>") or as the compiler has it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ReadInstanceArguments(CIDERefactorUnit* pcUnit, CCPPSyntaxMemberExpression* pcMember, SIDEInlineCall* psInline)
{
	SCPP65Type*	psType;
	CChars		szText;
	size		uiOpen;
	size		uiClose;

	psType = pcUnit->GetPass()->GetType(pcMember->mpcObject);
	if (psType && pcMember->mbArrow && psType->IsPointer())
	{
		psType = psType->psBase;
	}
	//As its declaration writes it ("CSlot<long>"), or as the compiler has it.
	szText.Init();
	if (!pcUnit->AppendDeclaredType(pcMember->mpcObject, &szText) || !szText.Contains("<"))
	{
		szText.Clear();
		if (psType)
		{
			pcUnit->GetPass()->AppendType(psType->Unqualified(), &szText);
		}
	}
	if (FindSourceAngleBrackets(szText.Text(), szText.Length(), &uiOpen, &uiClose))
	{
		SplitSourceTopLevel(&szText.Text()[uiOpen + 1], uiClose - uiOpen - 1, true, &psInline->aszInstance);
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What Inline Function has to work with, for the function named at the
// caret.  False if there is no function there; psDest->bPossible says
// whether it can be inlined, szWhyNot why not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::FindInlining(SIDEFunctionInlining* psDest)
{
	CIDECodeModel*		pcModel;
	CIDERefactorUnit	cUnit;
	CTextFile			cFile;
	CTextFile			cSiteFile;
	SIDESignature*		psSignature;
	SIDESignatureSite*	psSite;
	SIDESignatureSite*	psDefinition;
	CCPPSyntax*			pcValue;
	CChars				szScope;
	CChars				szText;
	const char*			szFile;
	const char*			szSite;
	size				uiBody;
	size				uiBodyEnd;
	size				uiAt;
	size				i;
	int					iLine;
	int					iColumn;
	uint8				uiRole;
	uint8				uiKind;

	pcModel = mpcContent->GetCodeModel();
	psSignature = &psDest->sSignature;
	if (!mpcContent->GetSignatures()->FindSignature(psSignature))
	{
		return false;
	}
	if (!psSignature->bChangeable)
	{
		return psSignature->szWhyNot.Equals("it isn't a function") ? false : Refuse(psDest, psSignature->szWhyNot.Text());
	}
	iLine = -1;
	iColumn = 0;
	mpcContent->GetDocuments()->FindSymbolPlace(&iLine, &iColumn, &uiRole);

	psDest->bPossible = true;
	psDefinition = NULL;
	cFile.Init();
	for (i = 0; psDest->bPossible && (i < psSignature->apsSites.NumElements()); i++)
	{
		psSite = psSignature->apsSites.GetPtr(i);
		if (psSite->bBody && !psDefinition && psSite->szKey.Equals(psSignature->szKey.Text()))
		{
			psDefinition = psSite;
		}
	}
	if (psSignature->uiOverrides > 0)
	{
		Refuse(psDest, "it is virtual: other functions override it, or it overrides one");
	}
	else if (!psDefinition)
	{
		Refuse(psDest, "it isn't defined in the solution");
	}
	else if (!psDefinition->bReturn || StartsWithWholeWord(psDefinition->szOwnName.Text(), "operator") || psDefinition->szOwnName.StartsWith("~"))
	{
		Refuse(psDest, "it is a constructor, a destructor or an operator");
	}
	szFile = psDefinition ? GetIDEInlineText(mpcContent, psDefinition->szFileName.Text(), &cFile) : NULL;
	cUnit.Init();
	if (psDest->bPossible && (!szFile || !cUnit.Parse(pcModel, &mpcContent->GetDocuments(), psDefinition->szFileName.Text(), true) || !cUnit.IsChecked()))
	{
		Refuse(psDest, "the file it is defined in doesn't compile as it is");
	}
	if (psDest->bPossible)
	{
		psDest->szFileName.Set(psDefinition->szFileName);
		psDest->sBody = psDefinition->sBody;

		//Virtual, by what its declarations say; and a function template has no one body.
		for (i = 0; psDest->bPossible && (i < psSignature->apsSites.NumElements()); i++)
		{
			psSite = psSignature->apsSites.GetPtr(i);
			cSiteFile.Init();
			szSite = GetIDEInlineText(mpcContent, psSite->szFileName.Text(), &cSiteFile);
			if (szSite)
			{
				szText.Init();
				AppendIDERangeText(szSite, &psSite->sAll, &szText);
				uiAt = szText.Find('(');
				szText.SetLength((uiAt < szText.Length()) ? uiAt : szText.Length());
				if (ContainsWholeWord(szText.Text(), "virtual"))
				{
					Refuse(psDest, "it is virtual");
				}
				szText.Kill();
			}
			cSiteFile.Kill();
		}
		if (pcModel->GetSymbolKind(psSignature->szKey.Text(), &uiKind) && (uiKind == CPPSK_FunctionTemplate))
		{
			Refuse(psDest, "it is a function template");
		}
	}
	if (psDest->bPossible)
	{
		szScope.Init();
		GetIDESymbolScope(psSignature->szKey.Text(), &szScope);
		if (!szScope.Empty() && pcModel->GetSymbolKind(szScope.Text(), &uiKind) && (IsCPPClassKind(uiKind)))
		{
			psDest->szClassKey.Set(szScope);
			psDest->szClassName.Set(szScope);
		}
		szScope.Kill();
	}
	pcValue = NULL;
	if (psDest->bPossible && ReadBody(&cUnit, psDefinition, szFile, psDest, &pcValue))
	{
		ReadReplaces(&cUnit, psDefinition, szFile, psDest);
		ReadVariables(&cUnit, psDefinition, szFile, psDest);
	}
	if (psDest->bPossible)
	{
		//Its calls: one in its own body makes it recursive.
		FindIDERangeOffsets(szFile, &psDefinition->sBody, &uiBody, &uiBodyEnd);
		for (i = 0; psDest->bPossible && (i < psSignature->apsCalls.NumElements()); i++)
		{
			if (StringInsensitiveCompare(psSignature->apsCalls.GetPtr(i)->szFileName.Text(), psDefinition->szFileName.Text()) == 0)
			{
				uiAt = FindIDETextOffset(szFile, psSignature->apsCalls.GetPtr(i)->iLine, psSignature->apsCalls.GetPtr(i)->iColumn);
				if ((uiAt >= uiBody) && (uiAt < uiBodyEnd))
				{
					Refuse(psDest, "it is recursive: it calls itself");
					break;
				}
			}
			if (!ReadCall(psSignature->apsCalls.GetPtr(i), pcValue, psDest, iLine, mpcContent->GetDocuments()->GetActiveTab()->GetFileName()))
			{
				Refuse(psDest, "a call of it can't be read (a macro makes it)");
			}
		}
		KeepNestedCalls(psDest);
	}
	cUnit.Kill();
	cFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call is one that is inlined: every one, or the one at the
// caret; and, for a function with statements, only where the call is a
// statement, or all a statement assigns or returns.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsInlined(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, int iMode)
{
	if ((iMode == IDE_INLINE_THIS) && !psCall->bSelected)
	{
		return false;
	}
	if (psInlining->bExpression)
	{
		return true;
	}
	if (psInlining->bExits)
	{
		return (psCall->iContext != IDE_CALL_IN_EXPRESSION) && psCall->szWhyNot.Empty();
	}
	if (psCall->iContext == IDE_CALL_HOISTED)
	{
		return (psInlining->uiValueEnd > psInlining->uiValue) && !psInlining->szReturnType.Empty() && !psCall->szVariable.Empty();
	}
	return psCall->iContext != IDE_CALL_IN_EXPRESSION;
}


//////////////////////////////////////////////////////////////////////////
//
// A call written in another's arguments stays a call where the function
// has statements: the other is written with it, and can't be if the
// call is taken out of what the other's statement was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::KeepNestedCalls(SIDEFunctionInlining* psDest)
{
	SIDEInlineCall*	psCall;
	SIDEInlineCall*	psOther;
	size			i;
	size			j;

	for (i = 0; !psDest->bExpression && (i < psDest->apsCalls.NumElements()); i++)
	{
		psCall = psDest->apsCalls.GetPtr(i);
		for (j = 0; (psCall->iContext == IDE_CALL_HOISTED) && (j < psDest->apsCalls.NumElements()); j++)
		{
			psOther = psDest->apsCalls.GetPtr(j);
			if ((i != j) && (psOther->uiStart <= psCall->uiStart) && (psCall->uiEnd <= psOther->uiEnd) && (StringInsensitiveCompare(psOther->szFileName.Text(), psCall->szFileName.Text()) == 0))
			{
				psCall->iContext = IDE_CALL_IN_EXPRESSION;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A function that is one expression, called in the arguments of another
// call of it that is inlined too (Min(Min(a, b), c)): the inner call's
// expression is written in the outer's argument, innermost first, and
// the inner call has no edit of its own; two would overlap (CleanupPlan3
// R4).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ComposeNestedCalls(SIDEFunctionInlining* psInlining, int iMode, CIDEFileEdits* pcFiles, const char* szDefinition)
{
	SIDEInlineCall*	psCall;
	SIDEInlineCall*	psOther;
	SIDEInlineCall*	psOuter;
	CArrayInt		aiOrder;
	CChars			szValue;
	CChars			szWritten;
	CChars*			pszArgument;
	const char*		szFile;
	size			uiAt;
	size			i;
	size			j;
	size			k;

	if (!psInlining->bExpression || !szDefinition)
	{
		return;
	}

	//Shortest first: a call is written in its outer after its own inner calls are written in it.
	aiOrder.Init();
	for (i = 0; i < psInlining->apsCalls.NumElements(); i++)
	{
		psCall = psInlining->apsCalls.GetPtr(i);
		psCall->bComposed = false;
		for (j = 0; (j < aiOrder.NumElements()) && ((psInlining->apsCalls.GetPtr((size)aiOrder.GetValue(j))->uiEnd - psInlining->apsCalls.GetPtr((size)aiOrder.GetValue(j))->uiStart) <= (psCall->uiEnd - psCall->uiStart)); j++)
		{
		}
		aiOrder.InsertAt((int)i, j);
	}
	for (i = 0; i < aiOrder.NumElements(); i++)
	{
		psCall = psInlining->apsCalls.GetPtr((size)aiOrder.GetValue(i));
		if (!IsInlined(psInlining, psCall, iMode))
		{
			continue;
		}
		szFile = pcFiles->GetText(psCall->szFileName.Text());

		//The smallest call inlined that it is inside.
		psOuter = NULL;
		for (j = 0; szFile && (j < psInlining->apsCalls.NumElements()); j++)
		{
			psOther = psInlining->apsCalls.GetPtr(j);
			if ((psOther != psCall) && (psOther->uiStart <= psCall->uiStart) && (psCall->uiEnd <= psOther->uiEnd) && ((psOther->uiEnd - psOther->uiStart) > (psCall->uiEnd - psCall->uiStart)) &&
				(StringInsensitiveCompare(psOther->szFileName.Text(), psCall->szFileName.Text()) == 0) && IsInlined(psInlining, psOther, iMode) &&
				(!psOuter || ((psOther->uiEnd - psOther->uiStart) < (psOuter->uiEnd - psOuter->uiStart))))
			{
				psOuter = psOther;
			}
		}
		if (!psOuter)
		{
			continue;
		}

		//Its expression, bracketed, in place of the call where the outer's argument has it as it is written.
		szWritten.Init();
		szWritten.AppendSubString(szFile, psCall->uiStart, psCall->uiEnd);
		for (k = 0; k < psOuter->aszArguments.NumElements(); k++)
		{
			pszArgument = psOuter->aszArguments.Get(k);
			uiAt = (size)pszArgument->Find(szWritten.Text());
			if (uiAt < pszArgument->Length())
			{
				szValue.Init();
				AppendBody(psInlining, psCall, szDefinition, psInlining->uiValue, psInlining->uiValueEnd, &szValue);
				szValue.Insert(0, "(");
				szValue.Append(')');
				pszArgument->Remove(uiAt, uiAt + szWritten.Length());
				pszArgument->Insert(uiAt, szValue.Text());
				szValue.Kill();
				psCall->bComposed = true;
				break;
			}
		}
		szWritten.Kill();
	}
	aiOrder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "Tank.cpp line 12".
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::AppendPlace(SIDEInlineCall* psCall, CChars* pszDest)
{
	pszDest->Append(FindPathFileName(psCall->szFileName.Text()));
	pszDest->Append(" line ");
	pszDest->Append((int32)(psCall->iLine + 1));
}


//////////////////////////////////////////////////////////////////////////
//
// What stands in the way of inlining the calls a mode inlines, a line
// each.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::FindConflicts(SIDEFunctionInlining* psInlining, int iMode, CArrayChars* paszDest)
{
	CIDEUsedNames	cNames;
	CIDEUsedNames	cTypes;
	SIDEUsedName*	psNotPublic;
	SIDEInlineCall*	psCall;
	CChars			szLine;
	const char*		szHidden;
	size			uiStay;
	size			i;
	size			j;
	size			k;
	bool			bAlone;
	bool			bType;

	FindBodyNames(psInlining, &cNames);
	uiStay = 0;
	for (i = 0; i < psInlining->apsCalls.NumElements(); i++)
	{
		psCall = psInlining->apsCalls.GetPtr(i);
		if ((iMode == IDE_INLINE_THIS) && !psCall->bSelected)
		{
			continue;
		}
		if (!IsInlined(psInlining, psCall, iMode))
		{
			szLine.Init("The call at ");
			AppendPlace(psCall, &szLine);
			if (!psCall->szWhyNot.Empty())
			{
				szLine.Append(" stays a call: ")->Append(psInlining->sSignature.szOldName)->Append(psInlining->cExit.IsEarly() ? " returns before its end, and " : " declares something after its first statements, and ")->Append(psCall->szWhyNot)->Append('.');
				paszDest->Add(szLine.Text());
				szLine.Kill();
				uiStay++;
				continue;
			}
			szLine.Append(" is part of an expression it can't be taken out of, and ")->Append(psInlining->sSignature.szOldName)->Append(" has statements: it stays a call.");
			paszDest->Add(szLine.Text());
			szLine.Kill();
			uiStay++;
			continue;
		}
		for (j = 0; j < psInlining->aiParameterUses.NumElements(); j++)
		{
			if ((j < psCall->aiEffects.NumElements()) && (psCall->aiEffects.GetValue(j) != 0) && (psInlining->aiParameterUses.GetValue(j) != 1))
			{
				szLine.Init("Argument ");
				szLine.Append((uint32)(j + 1));
				szLine.Append(" of the call at ");
				AppendPlace(psCall, &szLine);
				szLine.Append(" does something, and would be written ");
				szLine.Append((uint32)psInlining->aiParameterUses.GetValue(j));
				szLine.Append(" times.");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
			else if (psInlining->cExit.IsEarly() && (j < psCall->aiEffects.NumElements()) && (psCall->aiEffects.GetValue(j) != 0))
			{
				for (k = 0; k < psInlining->asReplaces.NumElements(); k++)
				{
					if ((psInlining->asReplaces.Get(k)->iKind == IDE_INLINE_PARAMETER) && (psInlining->asReplaces.Get(k)->iIndex == (int)j) && (psInlining->asReplaces.Get(k)->uiStart > psInlining->cExit.GetFirstReturn()))
					{
						szLine.Init("Argument ");
						szLine.Append((uint32)(j + 1));
						szLine.Append(" of the call at ");
						AppendPlace(psCall, &szLine);
						szLine.Append(" does something, and wouldn't be run if the function returned before it uses it.");
						paszDest->Add(szLine.Text());
						szLine.Kill();
					}
				}
			}
		}
		if (psCall->bObjectEffects && psInlining->bNamesMembers)
		{
			szLine.Init("What the call at ");
			AppendPlace(psCall, &szLine);
			szLine.Append(" is made on does something, and would be written before each member the body names.");
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
		FindTypeNames(psInlining, psCall, &cTypes);
		psNotPublic = FindNotPublic(psInlining, &cNames, psCall);
		bType = !psNotPublic;
		psNotPublic = bType ? FindNotPublic(psInlining, &cTypes, psCall) : psNotPublic;
		if (psNotPublic)
		{
			szLine.Init(bType ? "The type of a variable it needs names " : "The body names ");
			GetIDESymbolName(psNotPublic->szKey.Text(), &szLine);
			szLine.Append((psNotPublic->iAccess == IDE_ACCESS_PRIVATE) ? ", which is private: the call at " : ", which isn't public: the call at ");
			AppendPlace(psCall, &szLine);
			szLine.Append(" is outside the class.");
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
		cTypes.Kill();
		FindCaptured(psInlining, &cNames, psCall, paszDest);
		if (IsInstanceNamed(psInlining, psCall) && (psCall->aszInstance.NumElements() < psInlining->aszTemplateParameters.NumElements()))
		{
			szLine.Init("It names its class template's parameters, and what they are at the call at ");
			AppendPlace(psCall, &szLine);
			szLine.Append(" isn't known.");
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
		for (j = 0; !psInlining->bExpression && (j < psInlining->aszDeclared.NumElements()); j++)
		{
			if (psCall->aszNames.Contains(psInlining->aszDeclared.GetText(j)) && !psInlining->aiRenamable.GetValue(psInlining->aszVariables.GetIndex(psInlining->aszDeclared.GetText(j))))
			{
				szLine.Init("Its variable ");
				szLine.Append(psInlining->aszDeclared.GetText(j))->Append(" has a name the function at ");
				AppendPlace(psCall, &szLine);
				szLine.Append(" uses, and can't be renamed.");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
		}
		for (j = 0; j < psInlining->aszInner.NumElements(); j++)
		{
			szHidden = FindHidden(psInlining, psCall, j);
			if (szHidden && !psInlining->aiRenamable.GetValue(psInlining->aszVariables.GetIndex(psInlining->aszInner.GetText(j))))
			{
				szLine.Init("Its variable ");
				szLine.Append(psInlining->aszInner.GetText(j))->Append(" would hide ")->Append(szHidden)->Append(" of the call at ");
				AppendPlace(psCall, &szLine);
				szLine.Append(", and can't be renamed.");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
		}
	}
	FindFileConflicts(psInlining, &cNames, iMode, paszDest);
	cNames.Kill();
	bAlone = (iMode == IDE_INLINE_ALL_AND_DELETE) && (uiStay == 0) && (psInlining->apsCalls.NumElements() == 1) && (psInlining->sSignature.asOtherUses.NumElements() == 0);
	for (i = 0; !bAlone && (i < psInlining->aszStatic.NumElements()); i++)
	{
		//The function's one variable would be several.
		szLine.Init("Its variable ");
		szLine.Append(psInlining->aszStatic.GetText(i))->Append(" is static, and keeps its value from one call to the next: each copy of the body would have its own.");
		paszDest->Add(szLine.Text());
		szLine.Kill();
	}
	if (iMode == IDE_INLINE_ALL_AND_DELETE)
	{
		for (i = 0; i < psInlining->sSignature.asOtherUses.NumElements(); i++)
		{
			szLine.Init("It is named without being called in ");
			szLine.Append(FindPathFileName(psInlining->sSignature.asOtherUses.Get(i)->szFileName.Text()))->Append(" at line ");
			szLine.Append((int32)(psInlining->sSignature.asOtherUses.Get(i)->iLine + 1));
			szLine.Append(": it isn't taken out.");
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class's name as it goes before a type or constant of it at a call
// outside it: "CRack::", or a class template's instance's, "CSlot<long>::".
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::AppendClassName(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, CChars* pszDest)
{
	size	i;

	pszDest->Append(psInlining->szClassName);
	if (psInlining->aszTemplateParameters.NumElements() > 0)
	{
		for (i = 0; i < psCall->aszInstance.NumElements(); i++)
		{
			pszDest->Append((i == 0) ? "<" : ", ")->Append(psCall->aszInstance.GetText(i));
		}
		pszDest->Append((i > 0) ? ">" : "");
	}
	pszDest->Append("::");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what a call returned goes in a variable that is declared for it,
// as the type the function returns.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsReturnDeclared(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall)
{
	return !psInlining->bExpression && !psInlining->szReturnType.Empty() && (!psInlining->bExits || (psCall->iReturns == IDE_RETURNS_RESULT)) && ((psCall->iContext == IDE_CALL_HOISTED) || psCall->bOwnVariable);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is written at a call outside the class names its class
// template's parameters, or its class, which has the instance's arguments
// there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::IsInstanceNamed(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall)
{
	SIDEInlineReplace*	psReplace;
	size				i;
	bool				bNames;

	for (i = 0; psCall->bOutside && (i < psInlining->asReplaces.NumElements()); i++)
	{
		psReplace = psInlining->asReplaces.Get(i);
		bNames = (psReplace->iKind == IDE_INLINE_TEMPLATE) || (psReplace->iKind == IDE_INLINE_SCOPED) || ((psReplace->iKind == IDE_INLINE_MEMBER) && psCall->szObject.Empty());
		if (bNames && ((psReplace->uiStart < psInlining->sReturnType.uiStart) || (psReplace->uiStart >= psInlining->sReturnType.uiEnd) || IsReturnDeclared(psInlining, psCall)))
		{
			return psInlining->aszTemplateParameters.NumElements() > 0;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A part of the function's body (of its definition's file's text) as it
// is written at a call: each parameter the call's argument, and so on
// (see the class's comment).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::AppendBody(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, const char* szText, size uiStart, size uiEnd, CChars* pszDest)
{
	SIDEInlineReplace*	psReplace;
	const char*			szArgument;
	size				uiAt;
	size				uiArrow;
	size				i;

	uiAt = uiStart;
	for (i = 0; i < psInlining->asReplaces.NumElements(); i++)
	{
		psReplace = psInlining->asReplaces.Get(i);
		if ((psReplace->uiStart < uiAt) || (psReplace->uiEnd > uiEnd) || (psReplace->uiStart >= uiEnd))
		{
			continue;
		}
		pszDest->AppendSubString(szText, uiAt, psReplace->uiStart);
		uiAt = psReplace->uiEnd;
		if (psReplace->iKind == IDE_INLINE_PARAMETER)
		{
			//The argument, or the parameter's default value where the call leaves it out.
			szArgument = ((size)psReplace->iIndex < psCall->aszArguments.NumElements()) ? psCall->aszArguments.GetText((size)psReplace->iIndex) :
						 (((size)psReplace->iIndex < psInlining->sSignature.aszOldDefaults.NumElements()) ? psInlining->sSignature.aszOldDefaults.GetText((size)psReplace->iIndex) : "");
			for (uiArrow = psReplace->uiEnd; (uiArrow < uiEnd) && ((szText[uiArrow] == ' ') || (szText[uiArrow] == '\t')); uiArrow++)
			{
			}
			if ((szArgument[0] == '&') && ((size)psReplace->iIndex < psCall->aiAddresses.NumElements()) && psCall->aiAddresses.GetValue((size)psReplace->iIndex) && !IsIDECompoundText(&szArgument[1]) && (uiArrow + 1 < uiEnd) && (szText[uiArrow] == '-') && (szText[uiArrow + 1] == '>'))
			{
				//A pointer given as an object's address, used through ->: the object, by "." ("cOther.Kind()", not
				//"(&cOther)->Kind()").
				pszDest->Append(&szArgument[1])->Append('.');
				uiAt = uiArrow + 2;
			}
			else if (psReplace->bOperand && IsIDECompoundText(szArgument))
			{
				pszDest->Append('(')->Append(szArgument)->Append(')');
			}
			else
			{
				pszDest->Append(szArgument);
			}
		}
		else if (psReplace->iKind == IDE_INLINE_MEMBER)
		{
			if (psCall->szObject.Empty() && psCall->bOutside)
			{
				//Called on nothing outside the class, so static, as what it names of the class is.
				AppendClassName(psInlining, psCall, pszDest);
			}
			else
			{
				pszDest->Append(psCall->szObject);
			}
		}
		else if (psReplace->iKind == IDE_INLINE_THIS_WORD)
		{
			pszDest->Append(psCall->szThis);
		}
		else if (psReplace->iKind == IDE_INLINE_THIS_ARROW)
		{
			pszDest->Append(psCall->szObject.Empty() ? "this->" : psCall->szObject.Text());
		}
		else if (psReplace->iKind == IDE_INLINE_SCOPED)
		{
			if (psCall->bOutside)
			{
				AppendClassName(psInlining, psCall, pszDest);
			}
		}
		else if (psReplace->iKind == IDE_INLINE_OWN_VARIABLE)
		{
			if (((size)psReplace->iIndex < psCall->aszOwnVariables.NumElements()) && !psCall->aszOwnVariables.Get((size)psReplace->iIndex)->Empty())
			{
				pszDest->Append(psCall->aszOwnVariables.GetText((size)psReplace->iIndex));
			}
			else
			{
				pszDest->AppendSubString(szText, psReplace->uiStart, psReplace->uiEnd);
			}
		}
		else if (psReplace->iKind == IDE_INLINE_OWN_PARAMETER)
		{
			pszDest->Append(psCall->aszOwnNames.GetText((size)psReplace->iIndex));
		}
		else if (psCall->bOutside && ((size)psReplace->iIndex < psCall->aszInstance.NumElements()))
		{
			pszDest->Append(psCall->aszInstance.GetText((size)psReplace->iIndex));
		}
		else
		{
			pszDest->AppendSubString(szText, psReplace->uiStart, psReplace->uiEnd);
		}
	}
	pszDest->AppendSubString(szText, uiAt, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration ("int	iNext;") to go with the declarations of the
// function a call is in, lined up with them: once, however many calls in
// that function ask for it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::AddDeclaration(CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts, SIDEInlineCall* psCall, const char* szFile, const char* szDeclaration)
{
	CChars	szLine;
	size	uiInsert;

	for (uiInsert = 0; uiInsert < pasInserts->NumElements(); uiInsert++)
	{
		if ((pasInserts->Get(uiInsert)->uiStart == psCall->uiDeclarations) && (StringInsensitiveCompare(pasInserts->Get(uiInsert)->szFileName.Text(), psCall->szFileName.Text()) == 0))
		{
			break;
		}
	}
	if (uiInsert == pasInserts->NumElements())
	{
		pasInserts->Add()->Init(psCall->szFileName.Text(), 0, 0, 0, 0);
		pasInserts->Get(uiInsert)->uiStart = psCall->uiDeclarations;
		pasInserts->Get(uiInsert)->uiEnd = psCall->bDeclarations ? 0 : 1;
		paszTexts->Add("");
	}
	szLine.Init("\t");
	szLine.Append(szDeclaration);
	szLine.Append('\n');
	if (psCall->bDeclarations)
	{
		RealignIDEDeclaration(&szLine, FindIDENameColumn(szFile, psCall->uiDeclarations));
	}
	if (!paszTexts->Get(uiInsert)->Contains(szLine.Text()))
	{
		paszTexts->Get(uiInsert)->Append(szLine);
	}
	szLine.Kill();
}


//An Inline Function as it is made: its edits, what goes before statements and at the top of functions, and the counts.
struct SIDEInlineEditing
{
	SIDEFunctionInlining*	psInlining;
	CIDEFileEdits			cFiles;
	CArrayIDEFileRanges		asInserts;			//Declarations at the top of the functions calls are in,
	CArrayChars				aszInsertTexts;
	CArrayIDEFileRanges		asHoists;			//and statements before the statements calls are taken out of.
	CArrayChars				aszHoistTexts;
	CArrayChars				aszHoisted;			//The variables taken out calls' results go in, "<file>|<function>|<name>".
	const char*				szDefinition;		//The text of the file that defines the function.
	size					uiInlined;			//The calls inlined,
	size					uiStayed;			//and those left.

	void	Init(CIDEContent* pcContent, SIDEFunctionInlining* psInlining);
	void	Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEInlineEditing::Init(CIDEContent* pcContent, SIDEFunctionInlining* psInlining)
{
	this->psInlining = psInlining;
	cFiles.Init(pcContent);
	asInserts.Init();
	aszInsertTexts.Init();
	asHoists.Init();
	aszHoistTexts.Init();
	aszHoisted.Init();
	szDefinition = cFiles.GetText(psInlining->szFileName.Text());
	uiInlined = 0;
	uiStayed = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEInlineEditing::Kill(void)
{
	aszHoisted.Kill();
	aszHoistTexts.Kill();
	KillIDEFileRanges(&asHoists);
	aszInsertTexts.Kill();
	KillIDEFileRanges(&asInserts);
	cFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first call in each file other than the function's own that a mode
// writes the body in, added to papsCalls: the number of those files.  The
// calls stay psInlining's.
//
//////////////////////////////////////////////////////////////////////////
size CIDEInlineFunction::FindOtherFiles(SIDEFunctionInlining* psInlining, int iMode, CArrayIDEInlineCalls* papsCalls)
{
	SIDEInlineCall*	psCall;
	size			i;
	size			j;
	bool			bFound;

	for (i = 0; i < psInlining->apsCalls.NumElements(); i++)
	{
		psCall = psInlining->apsCalls.GetPtr(i);
		if (((iMode == IDE_INLINE_THIS) && !psCall->bSelected) || !IsInlined(psInlining, psCall, iMode) || (StringInsensitiveCompare(psCall->szFileName.Text(), psInlining->szFileName.Text()) == 0))
		{
			continue;
		}
		bFound = false;
		for (j = 0; (j < papsCalls->NumElements()) && !bFound; j++)
		{
			bFound = StringInsensitiveCompare(papsCalls->GetPtr(j)->szFileName.Text(), psCall->szFileName.Text()) == 0;
		}
		if (!bFound)
		{
			papsCalls->Add(psCall);
		}
	}
	return papsCalls->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// What the function's body names that is declared outside it, macros too,
// added to pcNames (initialised here).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::FindBodyNames(SIDEFunctionInlining* psInlining, CIDEUsedNames* pcNames)
{
	SIDEFileRange		sBody;
	SCPPSyntaxRange*	psBody;

	psBody = &psInlining->sBody;
	sBody.Init(psInlining->szFileName.Text(), psBody->iLine, psBody->iColumn, psBody->iEndLine, psBody->iEndColumn);
	pcNames->Init(mpcContent->GetCodeModel());
	pcNames->Find(&sBody);
	pcNames->FindMacros(&sBody, &mpcContent->GetDocuments());
	sBody.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the types of the variables declared for a call name (its changed
// parameters', and what it returned where that goes in one), added to
// pcNames (initialised here).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::FindTypeNames(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, CIDEUsedNames* pcNames)
{
	size	i;

	pcNames->Init(mpcContent->GetCodeModel());
	for (i = 0; i < psInlining->asOwnTypes.NumElements(); i++)
	{
		if (!psInlining->aszOwnParameters.Get(i)->Empty())
		{
			pcNames->Find(psInlining->asOwnTypes.Get(i));
		}
	}
	if (IsReturnDeclared(psInlining, psCall))
	{
		pcNames->Find(&psInlining->sReturnType);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What stands in the way of the body being written where the calls are, a
// line each: what it names that its own file declares after a call there;
// and, for other files, what is its own source file's, and what no
// #include can give a file that the thing's header #includes, once for
// each name and file, at the first call there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::FindFileConflicts(SIDEFunctionInlining* psInlining, CIDEUsedNames* pcNames, int iMode, CArrayChars* paszDest)
{
	CArrayIDEInlineCalls	apsCalls;
	CIncludeGraph			cGraph;
	CArrayChars				aszHeaders;
	CArrayChars				aszNames;
	CArrayChars				aszFiles;
	SIDEInlineCall*			psCall;
	CChars					szLine;
	size					i;
	size					j;

	cGraph.Init(mpcContent->GetCodeModel(), &mpcContent->GetDocuments());
	for (i = 0; i < psInlining->apsCalls.NumElements(); i++)
	{
		psCall = psInlining->apsCalls.GetPtr(i);
		if (((iMode == IDE_INLINE_THIS) && !psCall->bSelected) || !IsInlined(psInlining, psCall, iMode) || (StringInsensitiveCompare(psCall->szFileName.Text(), psInlining->szFileName.Text()) != 0))
		{
			continue;
		}
		aszNames.Init();
		pcNames->FindLater(psCall->iLine, psCall->szInClass.Text(), &cGraph, &aszNames);
		for (j = 0; j < aszNames.NumElements(); j++)
		{
			szLine.Init("The body names ");
			szLine.Append(aszNames.GetText(j))->Append(", which is declared after the call at ");
			AppendPlace(psCall, &szLine);
			szLine.Append('.');
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
		aszNames.Kill();
	}

	apsCalls.Init();
	FindOtherFiles(psInlining, iMode, &apsCalls);
	for (i = 0; i < apsCalls.NumElements(); i++)
	{
		psCall = apsCalls.GetPtr(i);
		aszHeaders.Init();
		aszNames.Init();
		aszFiles.Init();
		pcNames->FindMissing(psCall->szFileName.Text(), &cGraph, &aszHeaders, &aszNames, &aszFiles);
		for (j = 0; j < aszNames.NumElements(); j++)
		{
			szLine.Init("The body names ");
			szLine.Append(aszNames.GetText(j));
			if (StringInsensitiveCompare(aszFiles.GetText(j), psInlining->szFileName.Text()) == 0)
			{
				szLine.Append(", which is ")->Append(FindPathFileName(aszFiles.GetText(j)))->Append("'s own: the call at ");
				AppendPlace(psCall, &szLine);
				szLine.Append(" is in another file.");
			}
			else
			{
				szLine.Append(", whose header, ")->Append(FindPathFileName(aszFiles.GetText(j)))->Append(", #includes ")->Append(FindPathFileName(psCall->szFileName.Text()))->Append(": the call at ");
				AppendPlace(psCall, &szLine);
				szLine.Append(" can't have it.");
			}
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
		aszFiles.Kill();
		aszNames.Kill();
		aszHeaders.Kill();
	}
	cGraph.Kill();
	apsCalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A member the body names that the function a call is in can't, NULL if
// there is none:
//   - one that is private, but in its own class or one inside it;
//   - one that is protected, but in those and in a class that derives from
//     it, and there only of an object of that class;
//   - one the body's class inherits with less than public access, in the
//     same way.
//
//////////////////////////////////////////////////////////////////////////
SIDEUsedName* CIDEInlineFunction::FindNotPublic(SIDEFunctionInlining* psInlining, CIDEUsedNames* pcNames, SIDEInlineCall* psCall)
{
	CIDECodeModel*	pcModel;
	SIDEUsedName*	psName;
	CChars			szScope;
	CChars			szKey;
	const char*		szIn;
	size			i;
	size			j;
	bool			bInside;
	bool			bDerived;

	pcModel = mpcContent->GetCodeModel();
	szIn = psCall->szInClass.Text();
	for (i = 0; i < pcNames->NumNames(); i++)
	{
		psName = pcNames->Get(i);
		szScope.Init();
		szKey.Init();
		GetIDEScopedKey(pcModel, psName->szKey.Text(), &szKey);
		GetIDESymbolScope(szKey.Text(), &szScope);
		bInside = szScope.Empty() || !pcModel->IsClassKey(szScope.Text()) || IsInIDEClass(szIn, szScope.Text());
		for (j = 0; (j < psName->asDeclared.NumElements()) && !bInside; j++)
		{
			if (psName->asDeclared.Get(j)->uiFlags & CPPIF_PRIVATE)
			{
				psName->iAccess = IDE_ACCESS_PRIVATE;
			}
		}
		if (!bInside && (psName->iAccess == -1))
		{
			psName->iAccess = mpcContent->GetMoveMembers()->FindMemberAccess(szKey.Text());
		}
		szKey.Kill();
		if (!bInside && (psName->iAccess != IDE_ACCESS_PUBLIC))
		{
			bDerived = (psName->iAccess == IDE_ACCESS_PROTECTED) && mpcContent->GetCodeModel()->IsClassOrDerived(szIn, szScope.Text()) && (psCall->szObjectClass.Empty() || mpcContent->GetCodeModel()->IsClassOrDerived(psCall->szObjectClass.Text(), szIn));
			if (!bDerived)
			{
				szScope.Kill();
				return psName;
			}
		}
		if (!szScope.Empty() && !psInlining->szClassKey.Empty() && !szScope.Equals(psInlining->szClassKey) && !IsInIDEClass(szIn, psInlining->szClassKey.Text()) && mpcContent->GetCodeModel()->IsClassOrDerived(psInlining->szClassKey.Text(), szScope.Text()))
		{
			if (psName->iInherited == -1)
			{
				psName->iInherited = mpcContent->GetMoveMembers()->FindBaseAccess(psInlining->szClassKey.Text(), szScope.Text());
			}
			if ((psName->iInherited == IDE_ACCESS_PRIVATE) || ((psName->iInherited == IDE_ACCESS_PROTECTED) && !mpcContent->GetCodeModel()->IsClassOrDerived(szIn, psInlining->szClassKey.Text())))
			{
				szScope.Kill();
				return psName;
			}
		}
		szScope.Kill();
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the body names alone that would be something else where the call is,
// a line each: what a variable of the function it is in has the name of,
// or a member of the class that is in; and what a class that derives from
// the body's, which the call is in or its object is of, has another of.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::FindCaptured(SIDEFunctionInlining* psInlining, CIDEUsedNames* pcNames, SIDEInlineCall* psCall, CArrayChars* paszDest)
{
	SIDEUsedName*	psName;
	CArrayChars		aszMembers;
	CArrayChars		aszFree;
	CChars			szScope;
	CChars			szName;
	CChars			szLine;
	CChars			szHidden;
	CChars			szHides;
	const char*		szFrom;
	size			i;
	bool			bMember;
	bool			bHidden;

	aszMembers.Init();
	aszFree.Init();
	for (i = 0; i < pcNames->NumNames(); i++)
	{
		psName = pcNames->Get(i);
		if ((psName->uiKind == CPPSK_Macro) || (psName->uiKind == CPPSK_Namespace))
		{
			continue;
		}
		szScope.Init();
		szName.Init();
		GetIDESymbolScope(psName->szKey.Text(), &szScope);
		GetIDESymbolName(psName->szKey.Text(), &szName);
		bMember = !szScope.Empty() && !psInlining->szClassKey.Empty() && mpcContent->GetCodeModel()->IsClassOrDerived(psInlining->szClassKey.Text(), szScope.Text());
		if (bMember)
		{
			aszMembers.Add(psName->szKey.Text());
		}
		else if (szScope.Empty())
		{
			aszFree.Add(psName->szKey.Text());
		}
		if (((bMember && psCall->szObject.Empty() && !psCall->bOutside) || szScope.Empty()) && psCall->aszLocals.Contains(szName.Text()))
		{
			szLine.Init("The body names ");
			GetIDEScopedName(psName->szKey.Text(), &szLine);
			szLine.Append(", and the function at ");
			AppendPlace(psCall, &szLine);
			szLine.Append(" has a variable of that name.");
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
		szName.Kill();
		szScope.Kill();
	}

	szHidden.Init();
	szHides.Init();
	szFrom = psCall->szObject.Empty() ? psCall->szInClass.Text() : psCall->szObjectClass.Text();
	bHidden = (aszMembers.NumElements() > 0) && (szFrom[0] != '\0') && !psInlining->szClassKey.Equals(szFrom) && mpcContent->GetCodeModel()->IsClassOrDerived(szFrom, psInlining->szClassKey.Text()) &&
			  mpcContent->GetCodeModel()->FindHiding(&aszMembers, szFrom, &szHidden, &szHides);
	if (!bHidden && (aszFree.NumElements() > 0) && !psCall->szInClass.Empty() && !psInlining->szClassKey.Equals(psCall->szInClass))
	{
		bHidden = mpcContent->GetCodeModel()->FindHiding(&aszFree, psCall->szInClass.Text(), &szHidden, &szHides);
	}
	if (bHidden)
	{
		szLine.Init("The body names ");
		GetIDEScopedName(szHidden.Text(), &szLine);
		szLine.Append(", and ")->Append(szHides)->Append(" has one of its own, which the call at ");
		AppendPlace(psCall, &szLine);
		szLine.Append(" would use.");
		paszDest->Add(szLine.Text());
		szLine.Kill();
	}
	szHides.Kill();
	szHidden.Kill();
	aszFree.Kill();
	aszMembers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each file other than the function's own that its body was written in
// given the #includes the body needs there, in the edits the inlining
// makes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::AddNeededIncludes(SIDEInlineEditing* psEditing, int iMode)
{
	CArrayIDEInlineCalls	apsCalls;
	CIDEUsedNames			cNames;
	CIncludeGraph			cGraph;
	CArrayChars				aszSystem;
	CArrayChars				aszHeaders;
	CArrayChars				aszNames;
	CArrayChars				aszFiles;
	const char*				szFileName;
	const char*				szText;
	size					i;
	size					j;

	apsCalls.Init();
	if ((psEditing->uiInlined == 0) || (FindOtherFiles(psEditing->psInlining, iMode, &apsCalls) == 0))
	{
		apsCalls.Kill();
		return;
	}
	FindBodyNames(psEditing->psInlining, &cNames);
	cGraph.Init(mpcContent->GetCodeModel(), &mpcContent->GetDocuments());
	cGraph.FollowSystem();
	for (i = 0; i < apsCalls.NumElements(); i++)
	{
		szFileName = apsCalls.GetPtr(i)->szFileName.Text();
		szText = psEditing->cFiles.GetText(szFileName);
		aszHeaders.Init();
		aszNames.Init();
		aszFiles.Init();
		cNames.FindMissing(szFileName, &cGraph, &aszHeaders, &aszNames, &aszFiles);
		for (j = 0; j < aszHeaders.NumElements(); j++)
		{
			cGraph.AddInclude(cGraph.Get(szFileName), cGraph.Get(aszHeaders.GetText(j)));
		}
		if (szText)
		{
			aszSystem.Init();
			cNames.FindMissingSystem(szFileName, &cGraph, &aszSystem);
			mpcContent->GetIncludes()->AddSystemIncludes(szFileName, szText, &aszSystem, psEditing->cFiles.GetEdits(szFileName));
			aszSystem.Kill();
		}
		if (szText && (aszHeaders.NumElements() > 0))
		{
			mpcContent->GetIncludes()->AddIncludes(szFileName, szText, &aszHeaders, psEditing->cFiles.GetEdits(szFileName));
		}
		aszFiles.Kill();
		aszNames.Kill();
		aszHeaders.Kill();
	}
	cGraph.Kill();
	cNames.Kill();
	apsCalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function inlined where a mode says, and taken out if it says so
// and nothing is left that names it.  One undo across the files.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::Inline(SIDEFunctionInlining* psInlining, int iMode, CChars* pszStatus)
{
	SIDEInlineEditing	sEditing;
	size				i;
	bool				bDeleted;
	bool				bOverlap;
	bool				bResult;

	if (!psInlining->bPossible)
	{
		return false;
	}
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	sEditing.Init(mpcContent, psInlining);
	ComposeNestedCalls(psInlining, iMode, &sEditing.cFiles, sEditing.szDefinition);
	for (i = 0; sEditing.szDefinition && (i < psInlining->apsCalls.NumElements()); i++)
	{
		InlineCall(&sEditing, psInlining->apsCalls.GetPtr(i), iMode);
	}
	PlaceHoistsAndDeclarations(&sEditing);
	AddNeededIncludes(&sEditing, iMode);
	bDeleted = TakeOutFunction(&sEditing, iMode);
	bOverlap = false;
	if (sEditing.szDefinition && ((sEditing.uiInlined > 0) || bDeleted))
	{
		bOverlap = !sEditing.cFiles.Apply();
	}
	ShowInlinedStatus(&sEditing, bDeleted, bOverlap, pszStatus);
	bResult = !bOverlap && ((sEditing.uiInlined > 0) || bDeleted);
	sEditing.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A call inlined, if the mode says so (counted as left if not, or if
// its file can't be read): its value in place of it, for an expression;
// else its statements in place of its statement, with what becomes of
// what it returned.  One written in another's arguments is counted
// only: it is written in that one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::InlineCall(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, int iMode)
{
	SIDEFunctionInlining*	psInlining;
	CChars					szText;
	CChars					szValue;
	const char*				szFile;

	psInlining = psEditing->psInlining;
	if ((iMode == IDE_INLINE_THIS) && !psCall->bSelected)
	{
		return;
	}
	if (!IsInlined(psInlining, psCall, iMode))
	{
		psEditing->uiStayed++;
		return;
	}
	if (psCall->bComposed)
	{
		//Written in the call whose arguments it is in.
		psEditing->uiInlined++;
		return;
	}
	szFile = psEditing->cFiles.GetText(psCall->szFileName.Text());
	if (!szFile)
	{
		psEditing->uiStayed++;
		return;
	}
	NameOwnVariables(psInlining, psCall);
	szValue.Init();
	if (psInlining->uiValueEnd > psInlining->uiValue)
	{
		AppendBody(psInlining, psCall, psEditing->szDefinition, psInlining->uiValue, psInlining->uiValueEnd, &szValue);
	}
	if (psInlining->bExits)
	{
		InlineExits(psEditing, psCall, szFile);
	}
	else if (psInlining->bExpression)
	{
		szText.Init();
		if (psCall->bWrapped)
		{
			szText.Append('(')->Append(szValue)->Append(')');
		}
		else
		{
			szText.Append(szValue);
		}
		psEditing->cFiles.GetEdits(psCall->szFileName.Text())->Replace(psCall->uiStart, psCall->uiEnd, szText.Text());
		szText.Kill();
	}
	else
	{
		InlineStatements(psEditing, psCall, szFile, &szValue);
	}
	szValue.Kill();
	psEditing->uiInlined++;
}


//////////////////////////////////////////////////////////////////////////
//
// The variables its changed parameters get here, and its own variables:
// their own names, numbered where the function it goes into has them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::NameOwnVariables(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall)
{
	CChars	szLine;
	size	j;
	size	k;

	psCall->aszOwnNames.ReInit();
	psCall->aszOwnVariables.ReInit();
	for (j = 0; j < psInlining->aszOwnParameters.NumElements(); j++)
	{
		szLine.Init(psInlining->aszOwnParameters.GetText(j));
		for (k = 2; !szLine.Empty() && (IsDeclared(psInlining, psCall, szLine.Text()) || ((k > 2) && psInlining->aszBodyNames.Contains(szLine.Text()))); k++)
		{
			szLine.Set(psInlining->aszOwnParameters.GetText(j));
			szLine.Append((uint32)k);
		}
		psCall->aszOwnNames.Add(szLine.Text());
		szLine.Kill();
	}
	for (j = 0; j < psInlining->aszVariables.NumElements(); j++)
	{
		szLine.Init();
		if (psInlining->aiRenamable.GetValue(j) && IsVariableTaken(psInlining, psCall, j))
		{
			for (k = 2; szLine.Empty() || IsDeclared(psInlining, psCall, szLine.Text()) || psInlining->aszBodyNames.Contains(szLine.Text()) || psCall->szVariable.Equals(szLine); k++)
			{
				szLine.Set(psInlining->aszVariables.GetText(j));
				szLine.Append((uint32)k);
			}
		}
		psCall->aszOwnVariables.Add(szLine.Text());
		szLine.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A call that is a statement's inlined: its changed parameters'
// variables given the arguments (or the default values the call leaves
// out), its statements at the call's statement's indentation, then what
// becomes of what it returned (szValue); and the declarations it needs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::InlineStatements(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile, CChars* pszValue)
{
	SIDEFunctionInlining*	psInlining;
	CChars					szText;
	CChars					szVariable;

	psInlining = psEditing->psInlining;
	szText.Init();
	AppendOwnParameters(psInlining, psCall, &szText);
	AppendInlinedStatements(psInlining, psCall, psEditing->szDefinition, &szText);
	szVariable.Init();
	if (psCall->iContext == IDE_CALL_HOISTED)
	{
		NameReturned(psEditing, psCall, &szVariable);
		szText.Append(psCall->szIndent)->Append(szVariable)->Append(" = ")->Append(*pszValue)->Append(";\n");
		PlaceHoisted(psEditing, psCall, &szText, &szVariable);
	}
	else
	{
		PlaceReturned(psEditing, psCall, szFile, pszValue, &szText);
	}
	szText.Kill();
	DeclareInlineVariables(psEditing, psCall, szFile, szVariable.Text());
	szVariable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its changed parameters' variables given the arguments, or the default
// values the call leaves out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::AppendOwnParameters(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, CChars* pszText)
{
	const char*	szArgument;
	size		j;

	for (j = 0; j < psInlining->aszOwnParameters.NumElements(); j++)
	{
		if (!psCall->aszOwnNames.Get(j)->Empty())
		{
			szArgument = (j < psCall->aszArguments.NumElements()) ? psCall->aszArguments.GetText(j) : ((j < psInlining->sSignature.aszOldDefaults.NumElements()) ? psInlining->sSignature.aszOldDefaults.GetText(j) : "");
			pszText->Append(psCall->szIndent)->Append(psCall->aszOwnNames.GetText(j))->Append(" = ")->Append(szArgument)->Append(";\n");
		}
	}
}


//The body's text as it is written at a call.
class CIDEInlineExitText : public CIDEExitText
{
public:
	CIDEInlineFunction*		mpcInline;
	SIDEFunctionInlining*	mpsInlining;
	SIDEInlineCall*			mpsCall;
	const char*				mszDefinition;

	void	AppendText(size uiStart, size uiEnd, CChars* pszDest) override
	{
		mpcInline->AppendBody(mpsInlining, mpsCall, mszDefinition, uiStart, uiEnd, pszDest);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A call of a function that returns before its end inlined, its returns
// as ChooseReturns has them: the body in place of the call's statement,
// or before it with a variable where the call was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::InlineExits(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile)
{
	SIDEFunctionInlining*	psInlining;
	CIDEInlineExitText		cText;
	SIDEExitWriting			sWriting;
	CArrayChars				aszLines;
	CChars					szText;
	CChars					szBody;
	CChars					szVariable;
	CChars					szFlag;
	size					i;
	bool					bResult;

	psInlining = psEditing->psInlining;
	bResult = (psCall->iReturns == IDE_RETURNS_RESULT);
	szVariable.Init();
	if (bResult && ((psCall->iContext == IDE_CALL_HOISTED) || psCall->bOwnVariable))
	{
		NameReturned(psEditing, psCall, &szVariable);
	}
	szFlag.Init("bFinished");
	for (i = 2; IsDeclared(psInlining, psCall, szFlag.Text()); i++)
	{
		szFlag.Set("bFinished");
		szFlag.Append((uint32)i);
	}

	cText.mpcInline = this;
	cText.mpsInlining = psInlining;
	cText.mpsCall = psCall;
	cText.mszDefinition = psEditing->szDefinition;
	sWriting.iReturns = psCall->iReturns;
	sWriting.szLeave = psCall->szLeave;
	sWriting.szBranch = psCall->szBranch.Text();
	sWriting.bBranch = psCall->bBranchOf;
	sWriting.szResult = !szVariable.Empty() ? szVariable.Text() : (bResult && (psCall->iContext == IDE_CALL_ASSIGNED) ? psCall->szAssigned.Text() : "");
	sWriting.szFlag = szFlag.Text();
	sWriting.psPlan = &psCall->sPlan;
	szBody.Init();
	psInlining->cExit.Write(&sWriting, &cText, &szBody);
	if (psInlining->bBraces)
	{
		aszLines.Init();
		szBody.Split(&aszLines, '\n');
		szBody.Set("{\n");
		for (i = 0; i < aszLines.NumElements(); i++)
		{
			if ((i + 1 < aszLines.NumElements()) || !aszLines.Get(i)->Empty())
			{
				szBody.Append((aszLines.Get(i)->Empty() || aszLines.Get(i)->StartsWith('#')) ? "" : "\t")->Append(*aszLines.Get(i))->Append('\n');
			}
		}
		szBody.Append("}\n");
		aszLines.Kill();
	}
	if (psCall->bOwnVariable)
	{
		szBody.Append(psCall->szAssigned)->Append(" = ")->Append(szVariable)->Append(";\n");
	}
	if ((psCall->iContext == IDE_CALL_RETURNED) && psInlining->bVoid && !psInlining->cExit.IsLeaving())
	{
		szBody.Append("return;\n");
	}

	//At the call's statement's indentation.
	szText.Init();
	AppendOwnParameters(psInlining, psCall, &szText);
	aszLines.Init();
	szBody.Split(&aszLines, '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if ((i + 1 < aszLines.NumElements()) || !aszLines.Get(i)->Empty())
		{
			szText.Append((aszLines.Get(i)->Empty() || aszLines.Get(i)->StartsWith('#')) ? "" : psCall->szIndent.Text());
			szText.Append(*aszLines.Get(i))->Append('\n');
		}
	}
	aszLines.Kill();
	if (bResult && (psCall->iContext == IDE_CALL_HOISTED))
	{
		PlaceHoisted(psEditing, psCall, &szText, &szVariable);
	}
	else
	{
		PlaceStatements(psEditing, psCall, szFile, &szText);
	}
	DeclareInlineVariables(psEditing, psCall, szFile, szVariable.Text());
	if (bResult && (psCall->sPlan.iTest == IDE_EXIT_TEST_FLAG))
	{
		szBody.Set("bool\t");
		szBody.Append(szFlag)->Append(';');
		AddDeclaration(&psEditing->asInserts, &psEditing->aszInsertTexts, psCall, szFile, szBody.Text());
	}
	szBody.Kill();
	szText.Kill();
	szFlag.Kill();
	szVariable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function's statements at the call's statement's indentation.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::AppendInlinedStatements(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, const char* szDefinition, CChars* pszText)
{
	CArrayChars	aszLines;
	CChars		szStatements;
	CChars		szLine;
	size		j;

	szStatements.Init();
	if (psInlining->uiStatementsEnd > psInlining->uiStatements)
	{
		AppendBody(psInlining, psCall, szDefinition, psInlining->uiStatements, psInlining->uiStatementsEnd, &szStatements);
		szStatements.Replace("\r", "");
		aszLines.Init();
		szStatements.Split(&aszLines, '\n');
		for (j = 0; j < aszLines.NumElements(); j++)
		{
			szLine.Init(aszLines.GetText(j));
			if (szLine.StartsWith(psInlining->szBodyIndent.Text()))
			{
				pszText->Append(psCall->szIndent);
				pszText->Append(&szLine.Text()[psInlining->szBodyIndent.Length()]);
			}
			else
			{
				szLine.StripWhitespace();
				pszText->Append(szLine.Empty() ? "" : psCall->szIndent.Text());
				pszText->Append(szLine);
			}
			pszText->Append('\n');
			szLine.Kill();
		}
		aszLines.Kill();
	}
	szStatements.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The variable what a call returned goes in: its name, numbered where
// another call taken out in this function has it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::NameReturned(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, CChars* pszVariable)
{
	SIDEFunctionInlining*	psInlining;
	CChars					szLine;
	size					k;
	bool					bFound;

	psInlining = psEditing->psInlining;
	pszVariable->Set(psCall->szVariable);
	for (k = 2; ; k++)
	{
		szLine.Init(psCall->szFileName);
		szLine.Append('|')->Append((uint32)psCall->uiDeclarations)->Append('|')->Append(*pszVariable);
		bFound = psEditing->aszHoisted.Contains(szLine.Text()) || ((k > 2) && IsDeclared(psInlining, psCall, pszVariable->Text()));
		if (!bFound)
		{
			psEditing->aszHoisted.Add(szLine.Text());
		}
		szLine.Kill();
		if (!bFound)
		{
			break;
		}
		pszVariable->Set(psCall->szVariable);
		pszVariable->Append((uint32)k);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A call taken out of a statement: its statements (pszText) go before the
// statement, and the variable what it returned is in where the call was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::PlaceHoisted(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, CChars* pszText, CChars* pszVariable)
{
	size	k;
	bool	bFound;

	bFound = false;
	for (k = 0; k < psEditing->asHoists.NumElements(); k++)
	{
		if ((psEditing->asHoists.Get(k)->uiStart == psCall->uiStatement) && (StringInsensitiveCompare(psEditing->asHoists.Get(k)->szFileName.Text(), psCall->szFileName.Text()) == 0))
		{
			psEditing->aszHoistTexts.Get(k)->Append(*pszText);
			bFound = true;
		}
	}
	if (!bFound)
	{
		psEditing->asHoists.Add()->Init(psCall->szFileName.Text(), 0, 0, 0, 0);
		psEditing->asHoists.Get(psEditing->asHoists.NumElements() - 1)->uiStart = psCall->uiStatement;
		psEditing->asHoists.Get(psEditing->asHoists.NumElements() - 1)->uiEnd = psCall->uiStatement + psCall->szIndent.Length();
		psEditing->aszHoistTexts.Add(pszText->Text());
	}
	psEditing->cFiles.GetEdits(psCall->szFileName.Text())->Replace(psCall->uiStart, psCall->uiEnd, pszVariable->Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The call's statement replaced by its statements (szText) and what
// becomes of what it returned: assigned, returned, or a statement of its
// own if working it out does something; or, if nothing is left of it,
// the statement's line taken out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::PlaceReturned(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile, CChars* pszValue, CChars* pszText)
{
	if (psCall->iContext == IDE_CALL_ASSIGNED)
	{
		pszText->Append(psCall->szIndent)->Append(psCall->szAssigned)->Append(" = ")->Append(*pszValue)->Append(";\n");
	}
	else if (psCall->iContext == IDE_CALL_RETURNED)
	{
		pszText->Append(psCall->szIndent)->Append(pszValue->Empty() ? "return" : "return ")->Append(*pszValue)->Append(";\n");
	}
	else if (!pszValue->Empty() && psEditing->psInlining->bValueEffects)
	{
		pszText->Append(psCall->szIndent)->Append(*pszValue)->Append(";\n");
	}
	PlaceStatements(psEditing, psCall, szFile, pszText);
}


//////////////////////////////////////////////////////////////////////////
//
// The call's statement replaced by pszText, or its line taken out if that
// is empty.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::PlaceStatements(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile, CChars* pszText)
{
	size	uiStart;
	size	uiEnd;

	if (pszText->Empty())
	{
		//Nothing is left of it: its line goes.
		uiStart = psCall->uiStatement + psCall->szIndent.Length();
		uiEnd = psCall->uiStatementEnd;
		ExtendIDEDeletion(szFile, &uiStart, &uiEnd, true);
		psEditing->cFiles.GetEdits(psCall->szFileName.Text())->Replace(uiStart, uiEnd, "");
	}
	else
	{
		pszText->SetLength(pszText->Length() - 1);
		psEditing->cFiles.GetEdits(psCall->szFileName.Text())->Replace(psCall->uiStatement, psCall->uiStatementEnd, pszText->Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its own variables' declarations, with the declarations of the
// function the call is in, once for each; and those of its changed
// parameters' variables and of the one what it returned goes in
// (szVariable, empty for none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::DeclareInlineVariables(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile, const char* szVariable)
{
	SIDEFunctionInlining*	psInlining;
	CChars					szLine;
	size					j;

	psInlining = psEditing->psInlining;
	for (j = 0; j < psInlining->asDeclarations.NumElements(); j++)
	{
		szLine.Init();
		AppendBody(psInlining, psCall, psEditing->szDefinition, psInlining->asDeclarations.Get(j)->uiStart, psInlining->asDeclarations.Get(j)->uiEnd, &szLine);
		szLine.StripWhitespace();
		AddDeclaration(&psEditing->asInserts, &psEditing->aszInsertTexts, psCall, szFile, szLine.Text());
		szLine.Kill();
	}
	for (j = 0; j < psInlining->aszOwnParameters.NumElements(); j++)
	{
		if (!psCall->aszOwnNames.Get(j)->Empty())
		{
			szLine.Init();
			AppendBody(psInlining, psCall, psEditing->szDefinition, psInlining->asOwnTypes.Get(j)->uiStart, psInlining->asOwnTypes.Get(j)->uiEnd, &szLine);
			szLine.Append('\t')->Append(psCall->aszOwnNames.GetText(j))->Append(';');
			AddDeclaration(&psEditing->asInserts, &psEditing->aszInsertTexts, psCall, szFile, szLine.Text());
			szLine.Kill();
		}
	}
	if (szVariable[0] != '\0')
	{
		szLine.Init();
		AppendBody(psInlining, psCall, psEditing->szDefinition, psInlining->sReturnType.uiStart, psInlining->sReturnType.uiEnd, &szLine);
		szLine.Append('\t')->Append(szVariable)->Append(';');
		AddDeclaration(&psEditing->asInserts, &psEditing->aszInsertTexts, psCall, szFile, szLine.Text());
		szLine.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The statements taken out of a statement, before it (its indentation
// follows them); and the declarations at the top of the functions, with
// a blank line after them where the function had none (its end says
// so).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::PlaceHoistsAndDeclarations(SIDEInlineEditing* psEditing)
{
	const char*	szFile;
	size		i;

	for (i = 0; i < psEditing->asHoists.NumElements(); i++)
	{
		szFile = psEditing->cFiles.GetText(psEditing->asHoists.Get(i)->szFileName.Text());
		psEditing->aszHoistTexts.Get(i)->AppendSubString(szFile, psEditing->asHoists.Get(i)->uiStart, psEditing->asHoists.Get(i)->uiEnd);
		psEditing->cFiles.GetEdits(psEditing->asHoists.Get(i)->szFileName.Text())->Replace(psEditing->asHoists.Get(i)->uiStart, psEditing->asHoists.Get(i)->uiEnd, psEditing->aszHoistTexts.GetText(i));
	}
	for (i = 0; i < psEditing->asInserts.NumElements(); i++)
	{
		if (psEditing->asInserts.Get(i)->uiEnd != 0)
		{
			psEditing->aszInsertTexts.Get(i)->Append('\n');
		}
		psEditing->cFiles.GetEdits(psEditing->asInserts.Get(i)->szFileName.Text())->Insert(psEditing->asInserts.Get(i)->uiStart, psEditing->aszInsertTexts.GetText(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function, taken out: every declaration and definition of it, with
// the comments over them.  Only for Inline All and Delete, when no call
// was left and nothing else names it.  Whether it is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::TakeOutFunction(SIDEInlineEditing* psEditing, int iMode)
{
	SIDEFunctionInlining*	psInlining;
	SIDESignatureSite*		psSite;
	const char*				szFile;
	size					uiStart;
	size					uiEnd;
	size					i;
	bool					bDeleted;

	psInlining = psEditing->psInlining;
	bDeleted = psEditing->szDefinition && (iMode == IDE_INLINE_ALL_AND_DELETE) && (psEditing->uiStayed == 0) && (psInlining->sSignature.asOtherUses.NumElements() == 0);
	for (i = 0; bDeleted && (i < psInlining->sSignature.apsSites.NumElements()); i++)
	{
		psSite = psInlining->sSignature.apsSites.GetPtr(i);
		szFile = psEditing->cFiles.GetText(psSite->szFileName.Text());
		if (szFile)
		{
			FindIDERangeOffsets(szFile, &psSite->sAll, &uiStart, &uiEnd);
			ExtendIDEDeletion(szFile, &uiStart, &uiEnd, true);
			psEditing->cFiles.GetEdits(psSite->szFileName.Text())->Replace(uiStart, uiEnd, "");
		}
	}
	return bDeleted;
}


//////////////////////////////////////////////////////////////////////////
//
// What was done said: the calls inlined and left, and whether the
// function was taken out; or that the edits overlapped.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInlineFunction::ShowInlinedStatus(SIDEInlineEditing* psEditing, bool bDeleted, bool bOverlap, CChars* pszStatus)
{
	SIDEFunctionInlining*	psInlining;
	CChars					szMessage;

	psInlining = psEditing->psInlining;
	if (bOverlap)
	{
		szMessage.Init();
		AppendIDECannot(&szMessage, "inline ", psInlining->sSignature.szName.Text(), IDE_EDITS_OVERLAP);
	}
	else
	{
		szMessage.Init("Inlined ");
		szMessage.Append(psInlining->sSignature.szName);
		szMessage.Append(": ");
		AppendIDECount(&szMessage, psEditing->uiInlined, " call", " calls");
		if (psEditing->uiStayed > 0)
		{
			szMessage.Append(", ");
			szMessage.Append((uint32)psEditing->uiStayed);
			szMessage.Append(" left as they were");
		}
		szMessage.Append(bDeleted ? "; the function is taken out." : ".");
	}
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What was found, for the checks.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEInlineFunction::PrintInlining(SIDEFunctionInlining* psInlining, CChars* pszDest)
{
	static const char*	aszContexts[] = { "in an expression", "a statement", "assigned", "returned", "taken out of an expression" };
	static const char*	aszReturns[] = { "kept", "negated", "leaving", "the branch", "one exit" };
	SIDEInlineCall*		psCall;
	size				i;

	pszDest->Append("Inline Function: ")->Append(psInlining->sSignature.szName);
	if (!psInlining->bPossible)
	{
		pszDest->Append(" can't be inlined: ")->Append(psInlining->szWhyNot)->Append('\n');
		return pszDest->Text();
	}
	pszDest->Append(psInlining->bExpression ? ", an expression, " : (psInlining->cExit.IsEarly() ? ", returns before its end, " : ", statements, "));
	AppendIDECount(pszDest, psInlining->apsCalls.NumElements(), " call\n", " calls\n");
	for (i = 0; i < psInlining->aszOwnParameters.NumElements(); i++)
	{
		if (!psInlining->aszOwnParameters.Get(i)->Empty())
		{
			pszDest->Append("  its parameter ")->Append(psInlining->aszOwnParameters.GetText(i))->Append(" is changed: it gets a variable\n");
		}
	}
	for (i = 0; i < psInlining->apsCalls.NumElements(); i++)
	{
		psCall = psInlining->apsCalls.GetPtr(i);
		pszDest->Append("  ");
		AppendPlace(psCall, pszDest);
		pszDest->Append(": ")->Append(aszContexts[(psCall->iContext == IDE_CALL_HOISTED) && psInlining->bExpression ? IDE_CALL_IN_EXPRESSION : psCall->iContext]);
		if (!psCall->szObject.Empty())
		{
			pszDest->Append(", on ")->Append(psCall->szObject);
		}
		pszDest->Append(psCall->bOutside ? ", outside the class" : "");
		if (psInlining->bExits && (psCall->iContext != IDE_CALL_IN_EXPRESSION))
		{
			pszDest->Append(", its returns ")->Append(psCall->szWhyNot.Empty() ? aszReturns[psCall->iReturns] : "not written")->Append((psCall->sPlan.iTest == IDE_EXIT_TEST_FLAG) ? " and a flag" : "");
		}
		pszDest->Append(psCall->bSelected ? ", at the caret\n" : "\n");
	}
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ's Inline Method for the function at the caret: its dialog
// (which calls, and whether the function goes), Problems Detected if
// anything stands in the way, then the inlining.  False if nothing
// changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInlineFunction::ShowInline(void)
{
	SIDEFunctionInlining	sInlining;
	CArrayChars				aszConflicts;
	Ptr<CComboBox>			pMode;
	CChars					szMessage;
	const char*				aszModes[3];
	int						iMode;
	bool					bResult;

	sInlining.Init();
	if (!FindInlining(&sInlining))
	{
		mpcContent->ShowStatus("There is no variable or function at the caret to inline.");
		sInlining.Kill();
		return false;
	}
	if (!sInlining.bPossible)
	{
		mpcContent->ShowCannot("inline ", sInlining.sSignature.szName.Text(), sInlining.szWhyNot.Text());
		sInlining.Kill();
		return false;
	}

	szMessage.Init("Inline ");
	szMessage.Append(sInlining.sSignature.szName);
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szMessage.Text());
	szMessage.Kill();
	aszModes[0] = "All calls, and take the function out";
	aszModes[1] = "All calls, and keep the function";
	aszModes[2] = "This call only";
	pMode = mpDialog->AddComboBox("Inline:", aszModes, sInlining.bSelectedCall ? 3 : 2, sInlining.bSelectedCall ? IDE_INLINE_THIS : IDE_INLINE_ALL_AND_DELETE);
	mpDialog->SetOKCaption("Refactor");
	bResult = mpDialog->Show(480);
	iMode = bResult ? pMode->GetSelected() : IDE_INLINE_ALL;
	pMode = NULL;
	mpDialog = NULL;
	if (bResult)
	{
		aszConflicts.Init();
		FindConflicts(&sInlining, iMode, &aszConflicts);
		bResult = (aszConflicts.NumElements() == 0) || mpcContent->GetConflicts()->ShowConflicts(&aszConflicts);
		aszConflicts.Kill();
		bResult = bResult && Inline(&sInlining, iMode);
	}
	sInlining.Kill();
	return bResult;
}
