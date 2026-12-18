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
#include "UnitInspections.h"
#include "UninitialisedLocal.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUninitialisedLocal::GetName(void)
{
	return "UninitialisedLocal";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUninitialisedLocal::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// What each unit's flow found (CUnitInspections::CheckFunction).
//
//////////////////////////////////////////////////////////////////////////
void CUninitialisedLocal::Inspect(CAnalysis* pcAnalysis)
{
	CUnitInspections::ReportFindings(this, pcAnalysis);
}


//////////////////////////////////////////////////////////////////////////
//
// A scalar declared with nothing to start it.
//
//////////////////////////////////////////////////////////////////////////
bool CUninitialisedLocalFlow::Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass)
{
	(void)pcClass;
	return (pcDeclarator->mpcInitializer == NULL) && (eKind == LFK_Scalar);
}


//////////////////////////////////////////////////////////////////////////
//
// A read of a local that may not be set: the first is found, and the
// local is taken as set after it, so its other reads aren't.
//
//////////////////////////////////////////////////////////////////////////
void CUninitialisedLocalFlow::Read(int iLocal, CCPPSyntax* pcName, uint32* puiState, bool bReport)
{
	CChars	szMessage;

	if (!Get(puiState, (size)iLocal))
	{
		return;
	}
	if (bReport)
	{
		szMessage.Init();
		LocalName((size)iLocal, &szMessage);
		szMessage.Append(" may be read before it is set: a path from its declaration reaches here with nothing assigning it.  Initialise it where it is declared, or set it on every path.");
		Found(pcName->miFirstToken, szMessage.Text());
		szMessage.Kill();
	}
	Set(puiState, (size)iLocal, false);
}


//////////////////////////////////////////////////////////////////////////
//
// The call's argument uiArgument is set by the function: its parameter
// is a reference that isn't const, in the declaration the pass resolved
// the call to.  A call it didn't resolve (through a pointer, in a
// template) is taken to set it.
//
//////////////////////////////////////////////////////////////////////////
bool CUninitialisedLocalFlow::ArgumentSets(CCPPSyntax* pcCall, size uiArgument)
{
	CCPPSyntax*					pcCallee;
	CCPPSyntaxName*				pcName;
	SCPPResolvedName*			psResolved;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxParameter*		pcParameter;
	CCPPSymbol*					pcClass;

	pcCallee = ((CCPPSyntaxCallExpression*)pcCall)->mpcCallee;
	pcCallee = pcCallee ? pcCallee->WithoutParentheses() : NULL;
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
		return true;
	}
	psResolved = mpcPass->GetResolved(pcName->miLastToken);
	if ((psResolved == NULL) || (psResolved->pcDeclarator == NULL))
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


//////////////////////////////////////////////////////////////////////////
//
// A call's callee, then its arguments in order: a local passed to a
// reference that isn't const is set by it, not read (ArgumentSets).
//
//////////////////////////////////////////////////////////////////////////
void CUninitialisedLocalFlow::Call(CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	CCPPSyntaxCallExpression*	pcCall;
	CCPPSyntax*					pcArgument;
	size						i;
	int							iLocal;

	pcCall = (CCPPSyntaxCallExpression*)pcNode;
	Walk(pcCall->mpcCallee, puiState, bReport);
	for (i = 0; i < pcCall->macpArguments.NumElements(); i++)
	{
		pcArgument = pcCall->macpArguments.GetPtr(i);
		iLocal = FindLocal(pcArgument);
		if (iLocal < 0)
		{
			Walk(pcArgument, puiState, bReport);
		}
		else if (ArgumentSets(pcNode, i))
		{
			Set(puiState, (size)iLocal, false);
		}
		else
		{
			Read(iLocal, pcArgument, puiState, bReport);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUninitialisedLocalFlow::Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	CCPPSyntaxBinaryExpression*			pcBinary;
	CCPPSyntaxConditionalExpression*	pcConditional;
	CCPPSyntaxUnaryExpression*			pcUnary;
	CCPPSyntaxInitDeclarator*			pcDeclarator;
	int									iLocal;

	if (pcNode == NULL)
	{
		return;
	}
	switch (pcNode->GetKind())
	{
	case CPPS_InitDeclarator:
		pcDeclarator = (CCPPSyntaxInitDeclarator*)pcNode;
		iLocal = DeclaredLocal(pcDeclarator);
		if (iLocal >= 0)
		{
			Set(puiState, (size)iLocal, true);
			return;
		}
		Walk(pcDeclarator->mpcInitializer, puiState, bReport);
		return;

	case CPPS_IdExpression:
		iLocal = FindLocal(pcNode);
		if (iLocal >= 0)
		{
			Read(iLocal, pcNode, puiState, bReport);
		}
		return;

	case CPPS_BinaryExpression:
		pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
		iLocal = (pcBinary->meOperator == CT_Assignment) ? FindLocal(pcBinary->mpcLeft) : -1;
		if (iLocal >= 0)
		{
			Walk(pcBinary->mpcRight, puiState, bReport);
			Set(puiState, (size)iLocal, false);
			return;
		}
			if ((pcBinary->meOperator == CT_LogicalAnd) || (pcBinary->meOperator == CT_LogicalOr))
		{
			//The right runs only on some paths, as the left says: often one that sets the local first (i == 0 ||
			//x < fMin).  The graph doesn't split it, so a read there isn't reported.
			Walk(pcBinary->mpcLeft, puiState, bReport);
			Walk(pcBinary->mpcRight, puiState, false);
			return;
		}
		break;

	case CPPS_ConditionalExpression:
		pcConditional = (CCPPSyntaxConditionalExpression*)pcNode;
		Walk(pcConditional->mpcCondition, puiState, bReport);
		Walk(pcConditional->mpcTrue, puiState, false);
		Walk(pcConditional->mpcFalse, puiState, false);
		return;

	case CPPS_UnaryExpression:
		pcUnary = (CCPPSyntaxUnaryExpression*)pcNode;
		iLocal = (pcUnary->meOperator == CT_BitwiseAnd) ? FindLocal(pcUnary->mpcOperand) : -1;
		if (iLocal >= 0)
		{
			//Its address is taken: what is done through it isn't followed, so it is taken as set.
			Set(puiState, (size)iLocal, false);
			return;
		}
		break;

	case CPPS_CallExpression:
		Call(pcNode, puiState, bReport);
		return;

	default:
		break;
	}
	WalkChildren(pcNode, puiState, bReport);
}
