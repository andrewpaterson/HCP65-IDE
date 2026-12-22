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
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "Analysis.h"
#include "CppCompilerLib/SourceFile.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "UnitInspections.h"
#include "UnguardedParameter.h"


//The parameters a condition names, which it tests (not a lambda's).
class CUnguardedParameterNames : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcNames;

	void	Visit(CCPPSyntax* pcChild) override
	{
		if (pcChild->GetKind() == CPPS_LambdaExpression)
		{
			return;
		}
		if (pcChild->GetKind() == CPPS_IdExpression)
		{
			apcNames.Add(pcChild);
			return;
		}
		pcChild->VisitFields(this);
	}
};


//Every node of a body (not a lambda's).
class CUnguardedParameterNodes : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcNodes;

	void	Visit(CCPPSyntax* pcChild) override
	{
		if (pcChild->GetKind() == CPPS_LambdaExpression)
		{
			return;
		}
		apcNodes.Add(pcChild);
		pcChild->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The pointer and integer parameters of the graph's function, untested
// at its entry.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::Init(CFlowGraph* pcGraph, SLocalFlowUnit* psUnit)
{
	maiPointers.Init();
	maiIndices.Init();
	maiFound.Init();
	mszFunction.Init();
	mapcParameters.Init();
	masControls.Init();
	masCopies.Init();
	CLocalFlow::Init(pcGraph, psUnit, "UnguardedParameter", 1, true);
	if (NumLocals() > 0)
	{
		FindControls(pcGraph->GetFunction()->mpcBody);
	}
	FunctionKey(mpcTokeniser, ComponentSymbol(pcGraph->GetFunction()->mpcDeclarator ? pcGraph->GetFunction()->mpcDeclarator->mpcName : NULL, true), pcGraph->GetFunction()->mpcDeclarator, &mszFunction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::Kill(void)
{
	masCopies.Kill();
	masControls.Kill();
	mapcParameters.Kill();
	mszFunction.Kill();
	maiFound.Kill();
	maiIndices.Kill();
	maiPointers.Kill();
	CLocalFlow::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No local of the body is followed: only parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CUnguardedParameterFlow::Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer, or an integer (a number that isn't a float), declared as a
// pointer or a number here, not through a typedef of a pointer.
//
//////////////////////////////////////////////////////////////////////////
bool CUnguardedParameterFlow::KeepsParameter(CCPPSyntaxParameter* pcParameter, size uiIndex, ELocalFlowKind eKind)
{
	bool	bPointer;

	mapcParameters.Add(pcParameter->mpcSymbol);
	if ((eKind != LFK_Scalar) || (pcParameter->mpcDeclarator == NULL))
	{
		return false;
	}
	bPointer = pcParameter->mpcDeclarator->NumPointers() > 0;
	if (!bPointer && (pcParameter->mpcSpecifiers->muiTypeKeywords & (CPPTK_FLOAT | CPPTK_DOUBLE)))
	{
		return false;
	}
	maiPointers.Add(bPointer ? 1 : 0);
	maiIndices.Add((int)uiIndex);
	maiFound.Add(0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each parameter kept is untested at the entry.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::EntryWorld(uint32* puiState)
{
	size	i;

	for (i = 0; i < mapcLocals.NumElements(); i++)
	{
		Set(puiState, i, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Uses (*p, p->m, p[i], / d, % d), tests (the left of && and ||, a ?:'s
// condition) and stores (p = , &p).
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	CCPPSyntaxUnaryExpression*			pcUnary;
	CCPPSyntaxBinaryExpression*			pcBinary;
	CCPPSyntaxConditionalExpression*	pcConditional;
	int									iLocal;

	if (pcNode == NULL)
	{
		return;
	}
	switch (pcNode->GetKind())
	{
	case CPPS_UnaryExpression:
		pcUnary = (CCPPSyntaxUnaryExpression*)pcNode;
		if (pcUnary->meOperator == CT_Multiply)
		{
			Used(pcUnary->mpcOperand, true, puiState, bReport);
		}
		else if (pcUnary->meOperator == CT_BitwiseAnd)
		{
			iLocal = FindLocal(pcUnary->mpcOperand);
			if (iLocal >= 0)
			{
				Set(puiState, (size)iLocal, false);
				return;
			}
		}
		break;

	case CPPS_MemberExpression:
		if (((CCPPSyntaxMemberExpression*)pcNode)->mbArrow)
		{
			Used(((CCPPSyntaxMemberExpression*)pcNode)->mpcObject, true, puiState, bReport);
		}
		break;

	case CPPS_SubscriptExpression:
		Used(((CCPPSyntaxSubscriptExpression*)pcNode)->mpcArray, true, puiState, bReport);
		break;

	case CPPS_BinaryExpression:
		pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
		switch (pcBinary->meOperator)
		{
		case CT_LogicalAnd:
		case CT_LogicalOr:
			Walk(pcBinary->mpcLeft, puiState, bReport);
			Tested(pcBinary->mpcLeft, puiState);
			Walk(pcBinary->mpcRight, puiState, bReport);
			return;
		case CT_Assignment:
			iLocal = FindLocal(pcBinary->mpcLeft);
			if (iLocal >= 0)
			{
				Walk(pcBinary->mpcRight, puiState, bReport);
				Set(puiState, (size)iLocal, false);
				return;
			}
			break;
		case CT_Divide:
		case CT_Modulus:
		case CT_AssignmentDivide:
		case CT_AssignmentModulus:
			Used(pcBinary->mpcRight, false, puiState, bReport);
			break;
		default:
			break;
		}
		break;

	case CPPS_ConditionalExpression:
		pcConditional = (CCPPSyntaxConditionalExpression*)pcNode;
		Walk(pcConditional->mpcCondition, puiState, bReport);
		Tested(pcConditional->mpcCondition, puiState);
		Walk(pcConditional->mpcTrue, puiState, bReport);
		Walk(pcConditional->mpcFalse, puiState, bReport);
		return;

	default:
		break;
	}
	WalkChildren(pcNode, puiState, bReport);
}


//////////////////////////////////////////////////////////////////////////
//
// A branch's condition tests each parameter it names, either way.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::EdgeWorld(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState)
{
	Tested(pcCondition, puiState);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::Tested(CCPPSyntax* pcCondition, uint32* puiState)
{
	CArrayCPPSymbols	apcParameters;
	size				i;
	size				uiLocal;

	apcParameters.Init();
	NamedParameters(pcCondition, true, &apcParameters);
	for (i = 0; i < apcParameters.NumElements(); i++)
	{
		uiLocal = mapcLocals.Find(apcParameters.GetPtr(i));
		if (uiLocal != ARRAY_ELEMENT_NOT_FOUND)
		{
			Set(puiState, uiLocal, false);
		}
	}
	apcParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens each condition naming a parameter controls, in the body.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::FindControls(CCPPSyntax* pcNode)
{
	CUnguardedParameterNodes	cNodes;
	CCPPSyntax*					pcChild;
	CCPPSyntaxBinaryExpression*	pcBinary;
	size						i;

	if (pcNode == NULL)
	{
		return;
	}
	cNodes.apcNodes.Init();
	cNodes.Visit(pcNode);
	FindCopies(&cNodes.apcNodes);
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		pcChild = cNodes.apcNodes.GetPtr(i);
		switch (pcChild->GetKind())
		{
		case CPPS_IfStatement:
			AddControls(((CCPPSyntaxIfStatement*)pcChild)->mpcCondition, ((CCPPSyntaxIfStatement*)pcChild)->mpcThen);
			AddControls(((CCPPSyntaxIfStatement*)pcChild)->mpcCondition, ((CCPPSyntaxIfStatement*)pcChild)->mpcElse);
			break;
		case CPPS_WhileStatement:
			AddControls(((CCPPSyntaxWhileStatement*)pcChild)->mpcCondition, ((CCPPSyntaxWhileStatement*)pcChild)->mpcBody);
			break;
		case CPPS_ForStatement:
			AddControls(((CCPPSyntaxForStatement*)pcChild)->mpcCondition, ((CCPPSyntaxForStatement*)pcChild)->mpcBody);
			break;
		case CPPS_ConditionalExpression:
			AddControls(((CCPPSyntaxConditionalExpression*)pcChild)->mpcCondition, ((CCPPSyntaxConditionalExpression*)pcChild)->mpcTrue);
			AddControls(((CCPPSyntaxConditionalExpression*)pcChild)->mpcCondition, ((CCPPSyntaxConditionalExpression*)pcChild)->mpcFalse);
			break;
		case CPPS_BinaryExpression:
			pcBinary = (CCPPSyntaxBinaryExpression*)pcChild;
			if ((pcBinary->meOperator == CT_LogicalAnd) || (pcBinary->meOperator == CT_LogicalOr))
			{
				AddControls(pcBinary->mpcLeft, pcBinary->mpcRight);
			}
			break;
		default:
			break;
		}
	}
	cNodes.apcNodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names the body assigns or initialises from parameters.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::FindCopies(CArraySyntax* papcNodes)
{
	CCPPSyntax*					pcNode;
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntaxInitDeclarator*	pcDeclarator;
	size						i;

	for (i = 0; i < papcNodes->NumElements(); i++)
	{
		pcNode = papcNodes->GetPtr(i);
		if (pcNode->GetKind() == CPPS_BinaryExpression)
		{
			pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
			if (pcBinary->meOperator == CT_Assignment)
			{
				AddCopies(NameSymbol(pcBinary->mpcLeft), pcBinary->mpcRight);
			}
		}
		else if (pcNode->GetKind() == CPPS_InitDeclarator)
		{
			pcDeclarator = (CCPPSyntaxInitDeclarator*)pcNode;
			AddCopies(pcDeclarator->mpcSymbol, pcDeclarator->mpcInitializer);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcName copies each parameter pcValue names (but itself).
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::AddCopies(CCPPSymbol* pcName, CCPPSyntax* pcValue)
{
	CArrayCPPSymbols	apcParameters;
	SUnguardedCopy*		psCopy;
	size				i;

	if ((pcName == NULL) || (mapcParameters.Find(pcName) != ARRAY_ELEMENT_NOT_FOUND))
	{
		return;
	}
	apcParameters.Init();
	NamedParameters(pcValue, false, &apcParameters);
	for (i = 0; i < apcParameters.NumElements(); i++)
	{
		psCopy = masCopies.Add();
		psCopy->pcName = pcName;
		psCopy->pcParameter = apcParameters.GetPtr(i);
	}
	apcParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters an expression names, itself or (bCopies) through a copy.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::NamedParameters(CCPPSyntax* pcExpression, bool bCopies, CArrayCPPSymbols* papcDest)
{
	CUnguardedParameterNames	cNames;
	SUnguardedCopy*				psCopy;
	CCPPSymbol*					pcSymbol;
	size						i;
	size						j;

	if (pcExpression == NULL)
	{
		return;
	}
	cNames.apcNames.Init();
	cNames.Visit(pcExpression);
	for (i = 0; i < cNames.apcNames.NumElements(); i++)
	{
		pcSymbol = NameSymbol(cNames.apcNames.GetPtr(i));
		if (pcSymbol == NULL)
		{
			continue;
		}
		if (mapcParameters.Find(pcSymbol) != ARRAY_ELEMENT_NOT_FOUND)
		{
			papcDest->Add(pcSymbol);
		}
		for (j = 0; bCopies && (j < masCopies.NumElements()); j++)
		{
			psCopy = masCopies.Get(j);
			if (psCopy->pcName == pcSymbol)
			{
				papcDest->Add(psCopy->pcParameter);
			}
		}
	}
	cNames.apcNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcControlled's tokens, controlled by each parameter pcCondition names.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::AddControls(CCPPSyntax* pcCondition, CCPPSyntax* pcControlled)
{
	CArrayCPPSymbols	apcParameters;
	SUnguardedControl*	psControl;
	size				i;

	if (pcControlled == NULL)
	{
		return;
	}
	apcParameters.Init();
	NamedParameters(pcCondition, true, &apcParameters);
	for (i = 0; i < apcParameters.NumElements(); i++)
	{
		psControl = masControls.Add();
		psControl->iFirst = pcControlled->miFirstToken;
		psControl->iLast = pcControlled->miLastToken;
		psControl->pcParameter = apcParameters.GetPtr(i);
	}
	apcParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A condition on another parameter controls the token.
//
//////////////////////////////////////////////////////////////////////////
bool CUnguardedParameterFlow::IsControlled(int iToken, CCPPSymbol* pcParameter)
{
	SUnguardedControl*	psControl;
	size				i;

	for (i = 0; i < masControls.NumElements(); i++)
	{
		psControl = masControls.Get(i);
		if ((psControl->pcParameter != pcParameter) && (psControl->iFirst <= iToken) && (iToken <= psControl->iLast))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// pcExpression dereferenced (bPointer) or divided by: a parameter of that
// kind untested on a path to here is kept, latent, the first time.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::Used(CCPPSyntax* pcExpression, bool bPointer, uint32* puiState, bool bReport)
{
	int		iLocal;
	CChars	szMessage;

	iLocal = FindLocal(pcExpression);
	if ((iLocal < 0) || ((maiPointers.GetValue(iLocal) == 1) != bPointer) || !Get(puiState, (size)iLocal) || !bReport || (maiFound.GetValue(iLocal) == 1) || mszFunction.Empty())
	{
		return;
	}
	if (IsControlled(pcExpression->miFirstToken, mapcLocals.GetPtr((size)iLocal)))
	{
		return;
	}
	maiFound.SetValue(iLocal, 1);
	szMessage.Init("use\t");
	szMessage.Append(mszFunction);
	szMessage.Append('/')->Append(maiIndices.GetValue(iLocal))->Append('\t');
	FoundLocal((size)iLocal, pcExpression->miFirstToken, szMessage.Text(), bPointer ? "\tis dereferenced" : "\tis divided by");
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function as calls of it are matched across units: its first
// declaration's file, line and column, and how many parameters the
// overload has (f(void) none).  False for one not declared in a file.
//
//////////////////////////////////////////////////////////////////////////
bool CUnguardedParameterFlow::FunctionKey(CCPPTokeniser* pcTokeniser, CCPPSymbol* pcFunction, CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest)
{
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	CSourceFile*				pcFile;
	int32						iLine;
	int32						iColumn;
	size						uiParameters;

	pcSuffix = pcDeclarator ? pcDeclarator->GetFunctionSuffix() : NULL;
	if ((pcFunction == NULL) || (pcFunction->mpcDeclaration == NULL) || (pcSuffix == NULL))
	{
		return false;
	}
	if (!CUnitInspections::FindPlace(pcTokeniser, pcFunction->mpcDeclaration->miFirstToken, &pcFile, &iLine, &iColumn))
	{
		return false;
	}
	uiParameters = pcSuffix->macpParameters.NumElements();
	if (uiParameters == 1)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(0);
		if (pcParameter->mpcSpecifiers && (pcParameter->mpcSpecifiers->muiTypeKeywords == CPPTK_VOID) && ((pcParameter->mpcDeclarator == NULL) || (pcParameter->mpcDeclarator->NumPointers() == 0)))
		{
			uiParameters = 0;
		}
	}
	pszDest->Append(pcFile->FullName())->Append(':')->Append(iLine)->Append(':')->Append(iColumn)->Append('/')->Append(uiParameters);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An argument that is NULL (nullptr, GCC's __null) or 0, through
// parentheses and casts.
//
//////////////////////////////////////////////////////////////////////////
bool CUnguardedParameterFlow::IsPassedLiteral(CCPPTokeniser* pcTokeniser, CCPPSyntax* pcArgument, bool* pbNull)
{
	CChars	szText;
	bool	bPassed;

	for (;;)
	{
		pcArgument = CPPSkipParentheses(pcArgument);
		if (pcArgument && (pcArgument->GetKind() == CPPS_CastExpression))
		{
			pcArgument = ((CCPPSyntaxCastExpression*)pcArgument)->mpcOperand;
		}
		else if (pcArgument && (pcArgument->GetKind() == CPPS_NamedCastExpression))
		{
			pcArgument = ((CCPPSyntaxNamedCastExpression*)pcArgument)->mpcOperand;
		}
		else
		{
			break;
		}
	}
	if ((pcArgument == NULL) || (pcArgument->miFirstToken != pcArgument->miLastToken) || ((pcArgument->GetKind() != CPPS_LiteralExpression) && (pcArgument->GetKind() != CPPS_IdExpression)))
	{
		return false;
	}
	szText.Init();
	AppendTokenText(pcTokeniser, pcArgument->miFirstToken, &szText);
	*pbNull = szText.Equals("NULL") || szText.Equals("nullptr") || szText.Equals("__null");
	bPassed = *pbNull || szText.Equals("0");
	szText.Kill();
	return bPassed;
}


//The calls of a body (lambdas' too: a call in one passes NULL all the same).
class CUnguardedParameterCalls : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcCalls;

	void	Visit(CCPPSyntax* pcChild) override
	{
		if (pcChild->GetKind() == CPPS_CallExpression)
		{
			apcCalls.Add(pcChild);
		}
		pcChild->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Each call of the function's body passing NULL or 0 to a function the
// pass resolved it to, kept in the unit's findings as "pass".
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameterFlow::FindPasses(CCPPSyntaxFunctionDefinition* pcFunction, SLocalFlowUnit* psUnit)
{
	CUnguardedParameterCalls	cCalls;
	CCPPSyntaxCallExpression*	pcCall;
	SCPPResolvedName*			psResolved;
	CCPPSyntax*					pcArgument;
	CChars						szKey;
	CChars						szMessage;
	size						i;
	size						j;
	bool						bNull;

	if (pcFunction->mpcBody == NULL)
	{
		return;
	}
	cCalls.apcCalls.Init();
	cCalls.Visit(pcFunction->mpcBody);
	for (i = 0; i < cCalls.apcCalls.NumElements(); i++)
	{
		pcCall = (CCPPSyntaxCallExpression*)cCalls.apcCalls.GetPtr(i);
		psResolved = ResolveCall(psUnit->pcPass, pcCall);
		if (psResolved == NULL)
		{
			continue;
		}
		szKey.Init();
		if (FunctionKey(psUnit->pcTokeniser, psResolved->pcSymbol, psResolved->pcDeclarator, &szKey))
		{
			for (j = 0; j < pcCall->macpArguments.NumElements(); j++)
			{
				pcArgument = pcCall->macpArguments.GetPtr(j);
				if (IsPassedLiteral(psUnit->pcTokeniser, pcArgument, &bNull))
				{
					szMessage.Init("pass\t");
					szMessage.Append(szKey)->Append('/')->Append(j)->Append('\t')->Append(bNull ? "NULL" : "0");
					CUnitInspections::AddFindingAt(psUnit->pcTokeniser, pcArgument->miFirstToken, "UnguardedParameter", szMessage.Text(), psUnit->pcDest);
					szMessage.Kill();
				}
			}
		}
		szKey.Kill();
	}
	cCalls.apcCalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnguardedParameter::GetName(void)
{
	return "UnguardedParameter";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnguardedParameter::GetFinds(void)
{
	return "A pointer parameter dereferenced (`#!text *p`, `#!text p->m`, `#!text p[i]`), or a number parameter "
		"divided by, where on some path nothing tested it first, and a call in the solution passes it NULL (or "
		"0).  A condition naming the parameter, or a name copied from it, tests it; a use inside another "
		"parameter's condition (`#!text if (bTextured) psUVs[i]`) isn't reported, as the calls passing NULL pass "
		"that condition false.  The message names the call.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnguardedParameter::GetDo(void)
{
	return "Test the parameter first, or make the caller pass something it can use.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnguardedParameter::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each latent use whose parameter a call passes NULL or 0: the units'
// "pass" findings first, then their "use".
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameter::Inspect(CAnalysis* pcAnalysis)
{
	mcPasses.Init();
	FindPasses(pcAnalysis->GetIndex());
	CUnitInspections::ReportFindings(this, pcAnalysis);
	mcPasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first call passing NULL and the first passing 0 to each function's
// parameter (key/argument).
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameter::FindPasses(CCPPIndex* pcIndex)
{
	SCPPIndexFinding*	psFinding;
	SUnguardedPass*		psPass;
	const char*			szKey;
	const char*			szLiteral;
	CChars				szPassKey;
	size				i;

	for (i = 0; i < pcIndex->NumFindings(); i++)
	{
		psFinding = pcIndex->GetFinding(i);
		if (!psFinding->szCheck.Equals(GetName()) || !psFinding->szMessage.StartsWith("pass\t"))
		{
			continue;
		}
		szKey = psFinding->szMessage.Text() + 5;
		szLiteral = strchr(szKey, '\t');
		if (szLiteral == NULL)
		{
			continue;
		}
		szPassKey.Init(szKey, 0, (size)(szLiteral - szKey));
		psPass = mcPasses.Get(szPassKey.Text());
		if (psPass == NULL)
		{
			psPass = mcPasses.Put(szPassKey.Text());
			psPass->iNullFile = -1;
			psPass->iNullLine = -1;
			psPass->iZeroFile = -1;
			psPass->iZeroLine = -1;
		}
		szPassKey.Kill();
		if ((StringCompare(szLiteral + 1, "NULL") == 0) && (psPass->iNullFile < 0))
		{
			psPass->iNullFile = (int32)psFinding->uiFile;
			psPass->iNullLine = psFinding->iLine;
		}
		else if ((StringCompare(szLiteral + 1, "0") == 0) && (psPass->iZeroFile < 0))
		{
			psPass->iZeroFile = (int32)psFinding->uiFile;
			psPass->iZeroLine = psFinding->iLine;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A use ("use", key/argument, name, what was done): reported if a call
// passes its parameter NULL (a pointer's) or 0.  A "pass" isn't.
//
//////////////////////////////////////////////////////////////////////////
void CUnguardedParameter::AddUnitFinding(CAnalysis* pcAnalysis, SCPPIndexFinding* psFinding, const char* szFileName)
{
	SUnguardedPass*		psPass;
	const char*			szKey;
	const char*			szName;
	const char*			szDone;
	const char*			szPassFile;
	CChars				szPassKey;
	CChars				szMessage;
	bool				bPointer;
	int32				iFile;
	int32				iLine;

	if (!psFinding->szMessage.StartsWith("use\t"))
	{
		return;
	}
	szKey = psFinding->szMessage.Text() + 4;
	szName = strchr(szKey, '\t');
	szDone = szName ? strchr(szName + 1, '\t') : NULL;
	if (szDone == NULL)
	{
		return;
	}
	szPassKey.Init(szKey, 0, (size)(szName - szKey));
	psPass = mcPasses.Get(szPassKey.Text());
	szPassKey.Kill();
	if (psPass == NULL)
	{
		return;
	}
	bPointer = StringCompare(szDone + 1, "is dereferenced") == 0;
	iFile = psPass->iZeroFile;
	iLine = psPass->iZeroLine;
	if (bPointer && (psPass->iNullFile >= 0))
	{
		iFile = psPass->iNullFile;
		iLine = psPass->iNullLine;
	}
	szPassFile = (iFile >= 0) ? pcAnalysis->GetIndex()->GetFileName((size)iFile) : NULL;
	if (szPassFile == NULL)
	{
		return;
	}
	szMessage.Init(szName + 1, 0, (size)(szDone - szName - 1));
	szMessage.Append(' ')->Append(szDone + 1)->Append(" here with nothing testing it first, and a call passes it ")->Append(bPointer ? "NULL" : "0");
	szMessage.Append(" (")->Append(szPassFile)->Append(':')->Append(iLine + 1)->Append(").  Test it first, or make the caller pass something it can use.");
	pcAnalysis->AddFinding(this, szFileName, psFinding->iLine, psFinding->iColumn, szMessage.Text());
	szMessage.Kill();
}
