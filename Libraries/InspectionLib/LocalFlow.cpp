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
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPP65Type.h"
#include "UnitInspections.h"
#include "LocalFlow.h"


//A walk over a node's children, each given to its flow's Walk.
class CLocalFlowChildren : public CCPPSyntaxChildVisitor
{
public:
	CLocalFlow*	mpcFlow;
	uint32*		mpuiState;
	bool		mbReport;

	void	Visit(CCPPSyntax* pcChild) override
	{
		mpcFlow->Walk(pcChild, mpuiState, mbReport);
	}
};


//Every declarator a body declares, at any depth (but in a lambda's body).
class CLocalFlowFinder : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax		apcDeclarators;

	void	Visit(CCPPSyntax* pcChild) override
	{
		if (pcChild->GetKind() == CPPS_LambdaExpression)
		{
			return;
		}
		if (pcChild->GetKind() == CPPS_InitDeclarator)
		{
			apcDeclarators.Add(pcChild);
		}
		pcChild->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The locals of pcGraph's function the check keeps, uiBitsALocal bits
// each; its findings named szCheck go to pcDest.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Init(CFlowGraph* pcGraph, SLocalFlowUnit* psUnit, const char* szCheck, size uiBitsALocal, bool bMay, bool bBackward)
{
	mpcTokeniser = psUnit->pcTokeniser;
	mpcPass = psUnit->pcPass;
	mpcDest = psUnit->pcDest;
	mszCheck = szCheck;
	mapcLocals.Init();
	maiReported.Init();
	mpcGraph = pcGraph;
	FindParameters(pcGraph->GetFunction());
	FindLocals(pcGraph->GetFunction()->mpcBody);
	CFlowAnalysis::Init(pcGraph, mapcLocals.NumElements() * uiBitsALocal, bMay, bBackward);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Kill(void)
{
	maiReported.Kill();
	mapcLocals.Kill();
	CFlowAnalysis::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CLocalFlow::NumLocals(void)
{
	return mapcLocals.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The variables pcBody declares that the check keeps.  A static, extern
// or thread_local one isn't a local's value.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::FindLocals(CCPPSyntax* pcBody)
{
	CLocalFlowFinder				cFinder;
	CCPPSyntaxInitDeclarator*		pcDeclarator;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSymbol*						pcSymbol;
	CCPPSymbol*						pcClass;
	ELocalFlowKind					eKind;
	size							i;

	if (pcBody == NULL)
	{
		return;
	}
	cFinder.apcDeclarators.Init();
	cFinder.Visit(pcBody);
	for (i = 0; i < cFinder.apcDeclarators.NumElements(); i++)
	{
		pcDeclarator = (CCPPSyntaxInitDeclarator*)cFinder.apcDeclarators.GetPtr(i);
		pcSymbol = pcDeclarator->mpcSymbol;
		if ((pcSymbol == NULL) || (pcSymbol->meKind != CPPSK_Variable))
		{
			continue;
		}
		pcDeclaration = pcDeclarator->GetDeclaration();
		if ((pcDeclaration == NULL) || (pcDeclaration->mpcSpecifiers == NULL) || (pcDeclaration->mpcSpecifiers->muiFlags & (CPPDS_STATIC | CPPDS_EXTERN | CPPDS_THREAD_LOCAL | CPPDS_TYPEDEF)))
		{
			continue;
		}
		pcClass = NULL;
		eKind = DeclaredKind(pcDeclaration->mpcSpecifiers, pcDeclarator->mpcDeclarator, &pcClass, 0);
		if (Keeps(pcDeclarator, eKind, pcClass))
		{
			mapcLocals.Add(pcSymbol);
		}
	}
	cFinder.apcDeclarators.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function's parameters a flow keeps (KeepsParameter), as locals.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::FindParameters(CCPPSyntaxFunctionDefinition* pcFunction)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	CCPPSymbol*					pcClass;
	ELocalFlowKind				eKind;
	size						i;

	pcSuffix = pcFunction->mpcDeclarator ? pcFunction->mpcDeclarator->GetFunctionSuffix() : NULL;
	if (pcSuffix == NULL)
	{
		return;
	}
	for (i = 0; i < pcSuffix->macpParameters.NumElements(); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		if ((pcParameter->mpcSymbol == NULL) || (pcParameter->mpcSpecifiers == NULL))
		{
			continue;
		}
		pcClass = NULL;
		eKind = DeclaredKind(pcParameter->mpcSpecifiers, pcParameter->mpcDeclarator, &pcClass, 0);
		if (KeepsParameter(pcParameter, i, eKind))
		{
			mapcLocals.Add(pcParameter->mpcSymbol);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter is followed: none, unless a flow says so.
//
//////////////////////////////////////////////////////////////////////////
bool CLocalFlow::KeepsParameter(CCPPSyntaxParameter* pcParameter, size uiIndex, ELocalFlowKind eKind)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What a declaration with these specifiers and declarator declares: a
// reference or an array by its declarator, a pointer by its first
// pointer operator, else by its type, a typedef's followed to what it
// names (ppcClass, a class's symbol).
//
//////////////////////////////////////////////////////////////////////////
ELocalFlowKind CLocalFlow::DeclaredKind(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSymbol** ppcClass, int iDepth)
{
	CCPPSyntax*					pcSuffix;
	CCPPSymbol*					pcType;
	CCPPSyntaxInitDeclarator*	pcTypedef;
	size						i;
	bool						bPointer;

	if (iDepth > 8)
	{
		return LFK_Unknown;
	}
	bPointer = false;
	if (pcDeclarator)
	{
		if (pcDeclarator->mpcNested)
		{
			return LFK_Unknown;
		}
		for (i = 0; i < pcDeclarator->macpSuffixes.NumElements(); i++)
		{
			pcSuffix = pcDeclarator->macpSuffixes.GetPtr(i);
			if (pcSuffix->GetKind() == CPPS_ArraySuffix)
			{
				return LFK_Array;
			}
			return LFK_Unknown;
		}
		for (i = 0; i < pcDeclarator->NumPointers(); i++)
		{
			switch (pcDeclarator->GetPointer(i)->meKind)
			{
			case CPPP_Reference:
			case CPPP_RValueReference:
				return LFK_Reference;
			default:
				bPointer = true;
				break;
			}
		}
		if (bPointer)
		{
			return LFK_Scalar;
		}
	}

	if (pcSpecifiers == NULL)
	{
		return LFK_Unknown;
	}
	if (pcSpecifiers->mpcType == NULL)
	{
		return (pcSpecifiers->muiTypeKeywords != 0) ? LFK_Scalar : LFK_Unknown;
	}
	pcType = TypeSymbol(pcSpecifiers->mpcType);
	if (pcType == NULL)
	{
		return (pcSpecifiers->mpcType->GetKind() == CPPS_KeywordSpecifier) ? LFK_Scalar : LFK_Unknown;
	}
	switch (pcType->meKind)
	{
	case CPPSK_Enum:
		return LFK_Scalar;
	case CPPSK_Class:
	case CPPSK_ClassTemplate:
		*ppcClass = pcType;
		return LFK_Class;
	case CPPSK_Typedef:
		pcTypedef = (CCPPSyntaxInitDeclarator*)pcType->mpcDeclaration;
		if ((pcTypedef == NULL) || (pcTypedef->GetKind() != CPPS_InitDeclarator) || (pcTypedef->GetDeclaration() == NULL))
		{
			return LFK_Unknown;
		}
		return DeclaredKind(pcTypedef->GetDeclaration()->mpcSpecifiers, pcTypedef->mpcDeclarator, ppcClass, iDepth + 1);
	default:
		return LFK_Unknown;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol a type specifier names (CFoo, struct SFoo, CArray<int>),
// NULL for another.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CLocalFlow::TypeSymbol(CCPPSyntax* pcType)
{
	CCPPSyntaxName*	pcName;

	if (pcType->GetKind() == CPPS_NamedTypeSpecifier)
	{
		pcName = ((CCPPSyntaxNamedTypeSpecifier*)pcType)->mpcName;
	}
	else if (pcType->GetKind() == CPPS_ElaboratedTypeSpecifier)
	{
		pcName = ((CCPPSyntaxElaboratedTypeSpecifier*)pcType)->mpcName;
	}
	else
	{
		return NULL;
	}
	return ComponentSymbol(pcName, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol an id-expression's name was resolved to, NULL for another
// expression.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CLocalFlow::NameSymbol(CCPPSyntax* pcExpression)
{
	CCPPSyntaxName*		pcName;

	if (pcExpression == NULL)
	{
		return NULL;
	}
	pcExpression = pcExpression->WithoutParentheses();
	if (pcExpression->GetKind() != CPPS_IdExpression)
	{
		return NULL;
	}
	pcName = ((CCPPSyntaxIdExpression*)pcExpression)->mpcName;
	return ComponentSymbol(pcName, false);
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol the parser resolved a name to: its own, or its component's
// (the last one's if bQualified, else only a name of one component's).
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CLocalFlow::ComponentSymbol(CCPPSyntaxName* pcName, bool bQualified)
{
	size	uiComponents;

	if (pcName == NULL)
	{
		return NULL;
	}
	if (pcName->mpcSymbol)
	{
		return pcName->mpcSymbol;
	}
	uiComponents = pcName->macpComponents.NumElements();
	if ((uiComponents == 1) || (bQualified && (uiComponents > 0)))
	{
		return ((CCPPSyntaxNameComponent*)pcName->macpComponents.GetPtr(uiComponents - 1))->mpcSymbol;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The local an expression names (its parentheses taken off), -1 if it
// names none the check keeps.
//
//////////////////////////////////////////////////////////////////////////
int CLocalFlow::FindLocal(CCPPSyntax* pcExpression)
{
	CCPPSymbol*	pcSymbol;
	size		uiLocal;

	pcSymbol = NameSymbol(pcExpression);
	if (pcSymbol == NULL)
	{
		return -1;
	}
	uiLocal = mapcLocals.Find(pcSymbol);
	return (uiLocal == ARRAY_ELEMENT_NOT_FOUND) ? -1 : (int)uiLocal;
}


//////////////////////////////////////////////////////////////////////////
//
// The local a declarator declares, -1 if the check doesn't keep it.
//
//////////////////////////////////////////////////////////////////////////
int CLocalFlow::DeclaredLocal(CCPPSyntaxInitDeclarator* pcDeclarator)
{
	size	uiLocal;

	if (pcDeclarator->mpcSymbol == NULL)
	{
		return -1;
	}
	uiLocal = mapcLocals.Find(pcDeclarator->mpcSymbol);
	return (uiLocal == ARRAY_ELEMENT_NOT_FOUND) ? -1 : (int)uiLocal;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is known at the start: a local's bits are set where it is
// declared.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Entry(uint32* puiState)
{
	memset(puiState, 0, muiWords * sizeof(uint32));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Transfer(CCPPSyntax* pcElement, uint32* puiState, bool bReport)
{
	Walk(pcElement, puiState, bReport);
}


//////////////////////////////////////////////////////////////////////////
//
// A node's children in order; an operand that isn't run isn't walked.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::WalkChildren(CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	CLocalFlowChildren	cChildren;

	switch (pcNode->GetKind())
	{
	case CPPS_SizeofExpression:
	case CPPS_TypeidExpression:
	case CPPS_NoexceptExpression:
	case CPPS_DecltypeSpecifier:
	case CPPS_LambdaExpression:
	case CPPS_TypeId:
		return;
	default:
		break;
	}
	cChildren.mpcFlow = this;
	cChildren.mpuiState = puiState;
	cChildren.mbReport = bReport;
	pcNode->VisitFields(&cChildren);
}


//////////////////////////////////////////////////////////////////////////
//
// What a node does to the locals: its children's, by default.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	WalkChildren(pcNode, puiState, bReport);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::TokenText(int iToken, CChars* pszDest)
{
	AppendTokenText(mpcTokeniser, iToken, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A token's text as written.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::AppendTokenText(CCPPTokeniser* pcTokeniser, int iToken, CChars* pszDest)
{
	SPreprocessedToken*	psToken;

	if (iToken < 0)
	{
		return;
	}
	psToken = pcTokeniser->GetSource(pcTokeniser->Get((size)iToken));
	if (psToken)
	{
		pszDest->Append(psToken->szText, (size)psToken->uiLength);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::LocalName(size uiLocal, CChars* pszDest)
{
	CCPPSymbol*					pcSymbol;
	CCPPSyntax*					pcDeclaration;
	CCPPSyntaxDeclarator*		pcInner;

	pcSymbol = mapcLocals.GetPtr(uiLocal);
	pcDeclaration = pcSymbol->mpcDeclaration;
	pcInner = NULL;
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_InitDeclarator))
	{
		pcInner = ((CCPPSyntaxInitDeclarator*)pcDeclaration)->mpcDeclarator;
	}
	else if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_Parameter))
	{
		pcInner = ((CCPPSyntaxParameter*)pcDeclaration)->mpcDeclarator;
	}
	if (pcInner && pcInner->mpcName)
	{
		TokenText(pcInner->mpcName->miLastToken, pszDest);
		return;
	}
	pszDest->Append("the local");
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at iToken, once.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Found(int iToken, const char* szMessage)
{
	if (maiReported.Find(iToken) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}
	maiReported.Add(iToken);
	CUnitInspections::AddFindingAt(mpcTokeniser, iToken, mszCheck, szMessage, mpcDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at iToken naming a local: szBefore, its name, szAfter.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::FoundLocal(size uiLocal, int iToken, const char* szBefore, const char* szAfter)
{
	CChars	szMessage;

	szMessage.Init(szBefore);
	LocalName(uiLocal, &szMessage);
	szMessage.Append(szAfter);
	Found(iToken, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a call's callee resolved to, a function's overload; NULL if it
// isn't one.
//
//////////////////////////////////////////////////////////////////////////
SCPPResolvedName* CLocalFlow::ResolveCall(CCPPSemanticPass* pcPass, CCPPSyntax* pcCall)
{
	CCPPSyntax*			pcCallee;
	CCPPSyntaxName*		pcName;
	SCPPResolvedName*	psResolved;

	pcCallee = CPPSkipParentheses(((CCPPSyntaxCallExpression*)pcCall)->mpcCallee);
	pcName = NULL;
	if (pcCallee && (pcCallee->GetKind() == CPPS_IdExpression))
	{
		pcName = ((CCPPSyntaxIdExpression*)pcCallee)->mpcName;
	}
	else if (pcCallee && (pcCallee->GetKind() == CPPS_MemberExpression))
	{
		pcName = ((CCPPSyntaxMemberExpression*)pcCallee)->mpcName;
	}
	if (pcName == NULL)
	{
		return NULL;
	}
	psResolved = pcPass->GetResolved(pcName->miLastToken);
	if ((psResolved == NULL) || (psResolved->pcDeclarator == NULL))
	{
		return NULL;
	}
	return psResolved;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call may set what it is passed as argument uiArgument: true
// for a reference that isn't const, or a callee not resolved.
//
//////////////////////////////////////////////////////////////////////////
bool CLocalFlow::ArgumentSets(CCPPSyntax* pcCall, size uiArgument)
{
	SCPPResolvedName*			psResolved;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	CCPPSymbol*					pcClass;

	psResolved = ResolveCall(mpcPass, pcCall);
	if (psResolved == NULL)
	{
		return true;
	}
	pcSuffix = psResolved->pcDeclarator->GetFunctionSuffix();
	if (pcSuffix == NULL)
	{
		return true;
	}
	if (uiArgument >= pcSuffix->macpParameters.NumElements())
	{
		//A variadic argument is passed by value.
		return false;
	}
	pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(uiArgument);
	pcClass = NULL;
	if (DeclaredKind(pcParameter->mpcSpecifiers, pcParameter->mpcDeclarator, &pcClass, 0) != LFK_Reference)
	{
		return false;
	}
	return (pcParameter->mpcSpecifiers == NULL) || !(pcParameter->mpcSpecifiers->muiFlags & CPPDS_CONST);
}
