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


//pcSymbol taken out of papcLocals if it is there.
static void RemoveConditionLocal(CArrayCPPSymbols* papcLocals, CCPPSymbol* pcSymbol)
{
	size	uiIndex;

	uiIndex = papcLocals->Find(pcSymbol);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		papcLocals->RemoveAt(uiIndex);
	}
}


//Every node a body has, at any depth, and those in a lambda's body apart.
class CLocalFlowNodes : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcNodes;
	CArraySyntax	apcInLambdas;
	int				iLambdas;

	void	Visit(CCPPSyntax* pcChild) override
	{
		if (pcChild->GetKind() == CPPS_LambdaExpression)
		{
			iLambdas++;
			pcChild->VisitFields(this);
			iLambdas--;
			return;
		}
		if (iLambdas > 0)
		{
			apcInLambdas.Add(pcChild);
		}
		else
		{
			apcNodes.Add(pcChild);
		}
		pcChild->VisitFields(this);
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
void CLocalFlow::Init(CFlowGraph* pcGraph, SLocalFlowUnit* psUnit, const char* szCheck, size uiBitsALocal, bool bMay, bool bBackward, size uiConditions)
{
	mpcTokeniser = psUnit->pcTokeniser;
	mpcPass = psUnit->pcPass;
	mpcDest = psUnit->pcDest;
	mszCheck = szCheck;
	mapcLocals.Init();
	maiReported.Init();
	mapcConditionLocals.Init();
	mpcGraph = pcGraph;
	FindParameters(pcGraph->GetFunction());
	FindLocals(pcGraph->GetFunction()->mpcBody);
	muiReachBit = mapcLocals.NumElements() * uiBitsALocal;
	muiWorldWords = (muiReachBit + 1 + 31) / 32;

	//Worlds only for a may flow forward: an empty world, all 0, is then nothing on every path, as union wants.
	if (!bMay || bBackward || (mapcLocals.NumElements() == 0))
	{
		uiConditions = 0;
	}
	if (uiConditions > 0)
	{
		FindConditionLocals(pcGraph->GetFunction()->mpcBody);
	}
	mcConditions.Init(pcGraph, mpcTokeniser, &mapcConditionLocals, uiConditions, muiWorldWords);
	CFlowAnalysis::Init(pcGraph, mcConditions.NumWorlds() * muiWorldWords * 32, bMay, bBackward);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Kill(void)
{
	mcConditions.Kill();
	mapcConditionLocals.Kill();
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
		if ((eKind == LFK_Scalar) && !(pcDeclaration->mpcSpecifiers->muiFlags & CPPDS_VOLATILE))
		{
			mapcConditionLocals.Add(pcSymbol);
		}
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
		if ((eKind == LFK_Scalar) && !(pcParameter->mpcSpecifiers->muiFlags & CPPDS_VOLATILE))
		{
			mapcConditionLocals.Add(pcParameter->mpcSymbol);
		}
		if (KeepsParameter(pcParameter, i, eKind))
		{
			mapcLocals.Add(pcParameter->mpcSymbol);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the scalars, those a condition's atom may test: none whose address
// is taken, that is passed to a reference a call may set, or that a
// lambda names (what is done through those isn't followed).
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::FindConditionLocals(CCPPSyntax* pcBody)
{
	CLocalFlowNodes				cNodes;
	CCPPSyntax*					pcNode;
	CCPPSyntaxUnaryExpression*	pcUnary;
	CCPPSyntaxCallExpression*	pcCall;
	CCPPSymbol*					pcSymbol;
	size						i;
	size						j;

	if (pcBody == NULL)
	{
		mapcConditionLocals.Kill();
		mapcConditionLocals.Init();
		return;
	}
	cNodes.apcNodes.Init();
	cNodes.apcInLambdas.Init();
	cNodes.iLambdas = 0;
	cNodes.Visit(pcBody);
	for (i = 0; i < cNodes.apcInLambdas.NumElements(); i++)
	{
		RemoveConditionLocal(&mapcConditionLocals, NameSymbol(cNodes.apcInLambdas.GetPtr(i)));
	}
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		pcNode = cNodes.apcNodes.GetPtr(i);
		if (pcNode->GetKind() == CPPS_UnaryExpression)
		{
			pcUnary = (CCPPSyntaxUnaryExpression*)pcNode;
			if (pcUnary->meOperator == CT_BitwiseAnd)
			{
				RemoveConditionLocal(&mapcConditionLocals, NameSymbol(pcUnary->mpcOperand));
			}
		}
		else if (pcNode->GetKind() == CPPS_CallExpression)
		{
			pcCall = (CCPPSyntaxCallExpression*)pcNode;
			for (j = 0; j < pcCall->macpArguments.NumElements(); j++)
			{
				pcSymbol = NameSymbol(pcCall->macpArguments.GetPtr(j));
				if (pcSymbol && (mapcConditionLocals.Find(pcSymbol) != ARRAY_ELEMENT_NOT_FOUND) && ArgumentSets(pcNode, j))
				{
					RemoveConditionLocal(&mapcConditionLocals, pcSymbol);
				}
			}
		}
	}
	cNodes.apcInLambdas.Kill();
	cNodes.apcNodes.Kill();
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
	uint32*	puiWorld;
	size	uiWorld;

	memset(puiState, 0, muiWords * sizeof(uint32));
	for (uiWorld = 0; uiWorld < mcConditions.NumWorlds(); uiWorld++)
	{
		puiWorld = GetWorld(puiState, uiWorld);
		EntryWorld(puiWorld);
		Set(puiWorld, muiReachBit, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The way out of a condition: each world a path is in given it, then
// the worlds it can't be dropped.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Edge(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState)
{
	RunWorlds(LFWS_Edge, pcCondition, bTrue, puiState);
	mcConditions.Edge(pcCondition, bTrue, puiState);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::End(uint32* puiState)
{
	RunWorlds(LFWS_End, NULL, false, puiState);
}


//////////////////////////////////////////////////////////////////////////
//
// eStep given each world a path is in: pcNode is the element walked or
// the condition, bFlag whether to report or the condition's way.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::RunWorlds(ELocalFlowWorldStep eStep, CCPPSyntax* pcNode, bool bFlag, uint32* puiState)
{
	uint32*	puiWorld;
	size	uiWorld;

	for (uiWorld = 0; uiWorld < mcConditions.NumWorlds(); uiWorld++)
	{
		puiWorld = GetWorld(puiState, uiWorld);
		if (!Get(puiWorld, muiReachBit))
		{
			continue;
		}
		switch (eStep)
		{
		case LFWS_Walk:
			Walk(pcNode, puiWorld, bFlag);
			break;
		case LFWS_Edge:
			EdgeWorld(pcNode, bFlag, puiWorld);
			break;
		case LFWS_End:
			EndWorld(puiWorld);
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A world's state at the entry, every bit 0 before it: none set here.
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::EntryWorld(uint32* puiState)
{
	(void)puiState;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::EdgeWorld(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState)
{
	(void)pcCondition;
	(void)bTrue;
	(void)puiState;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::EndWorld(uint32* puiState)
{
	(void)puiState;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32* CLocalFlow::GetWorld(uint32* puiState, size uiWorld)
{
	return &puiState[uiWorld * muiWorldWords];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLocalFlow::Transfer(CCPPSyntax* pcElement, uint32* puiState, bool bReport)
{
	RunWorlds(LFWS_Walk, pcElement, bReport, puiState);
	mcConditions.Written(pcElement, puiState);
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
