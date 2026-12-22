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
#include "UnitInspections.h"
#include "DeadStore.h"


//The nodes of a body that may alias a local: an address taken, a call (whose arguments may be references), and a name
//a lambda uses.
class CDeadStoreAliases : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcAddresses;
	CArraySyntax	apcCalls;
	CArraySyntax	apcLambdaNames;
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
		if ((pcChild->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcChild)->meOperator == CT_BitwiseAnd))
		{
			apcAddresses.Add(pcChild);
		}
		else if (pcChild->GetKind() == CPPS_CallExpression)
		{
			apcCalls.Add(pcChild);
		}
		else if ((pcChild->GetKind() == CPPS_IdExpression) && (iLambdas > 0))
		{
			apcLambdaNames.Add(pcChild);
		}
		pcChild->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDeadStore::GetName(void)
{
	return "DeadStore";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDeadStore::GetFinds(void)
{
	return "A value stored to a local number or pointer that nothing reads: every path from the store sets it again "
		"or leaves the function first.  Not a reset to a literal (0, NULL, false), nor a local whose address is "
		"taken or that is passed to a reference.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDeadStore::GetDo(void)
{
	return "Remove the store, or use what it holds: often a result that was meant to be tested.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CDeadStore::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// What each unit's flow found (CUnitInspections::CheckFunction).
//
//////////////////////////////////////////////////////////////////////////
void CDeadStore::Inspect(CAnalysis* pcAnalysis)
{
	CUnitInspections::ReportFindings(this, pcAnalysis);
}


//////////////////////////////////////////////////////////////////////////
//
// The function's scalar locals, backward, and which of them are aliased.
//
//////////////////////////////////////////////////////////////////////////
void CDeadStoreFlow::Init(CFlowGraph* pcGraph, SLocalFlowUnit* psUnit)
{
	size	i;

	masSets.Init();
	maiReads.Init();
	maiEscaped.Init();
	CLocalFlow::Init(pcGraph, psUnit, "DeadStore", 1, true, true);
	for (i = 0; i < NumLocals(); i++)
	{
		maiEscaped.Add(0);
	}
	if (NumLocals() > 0)
	{
		FindEscaped(pcGraph->GetFunction()->mpcBody);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDeadStoreFlow::Kill(void)
{
	maiEscaped.Kill();
	maiReads.Kill();
	masSets.Kill();
	CLocalFlow::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A number or a pointer, as UninitialisedLocal's.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadStoreFlow::Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass)
{
	(void)pcDeclarator;
	(void)pcClass;
	return eKind == LFK_Scalar;
}


//////////////////////////////////////////////////////////////////////////
//
// The locals a store to may be read through something else: an address
// taken, a reference a call may set (CLocalFlow::ArgumentSets), a name a
// lambda uses.
//
//////////////////////////////////////////////////////////////////////////
void CDeadStoreFlow::FindEscaped(CCPPSyntax* pcNode)
{
	CDeadStoreAliases			cAliases;
	CCPPSyntaxCallExpression*	pcCall;
	size						i;
	size						j;
	int							iLocal;

	cAliases.apcAddresses.Init();
	cAliases.apcCalls.Init();
	cAliases.apcLambdaNames.Init();
	cAliases.iLambdas = 0;
	cAliases.Visit(pcNode);
	for (i = 0; i < cAliases.apcAddresses.NumElements(); i++)
	{
		iLocal = FindLocal(((CCPPSyntaxUnaryExpression*)cAliases.apcAddresses.GetPtr(i))->mpcOperand);
		if (iLocal >= 0)
		{
			maiEscaped.SetValue((size)iLocal, 1);
		}
	}
	for (i = 0; i < cAliases.apcCalls.NumElements(); i++)
	{
		pcCall = (CCPPSyntaxCallExpression*)cAliases.apcCalls.GetPtr(i);
		for (j = 0; j < pcCall->macpArguments.NumElements(); j++)
		{
			iLocal = FindLocal(pcCall->macpArguments.GetPtr(j));
			if ((iLocal >= 0) && ArgumentSets(pcCall, j))
			{
				maiEscaped.SetValue((size)iLocal, 1);
			}
		}
	}
	for (i = 0; i < cAliases.apcLambdaNames.NumElements(); i++)
	{
		iLocal = FindLocal(cAliases.apcLambdaNames.GetPtr(i));
		if (iLocal >= 0)
		{
			maiEscaped.SetValue((size)iLocal, 1);
		}
	}
	cAliases.apcLambdaNames.Kill();
	cAliases.apcCalls.Kill();
	cAliases.apcAddresses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An element, last first: what it stores is not live before it (a store
// to a local no path reads after it is reported, if it is the element
// itself, not one nested in it), then what it reads is.
//
//////////////////////////////////////////////////////////////////////////
void CDeadStoreFlow::Transfer(CCPPSyntax* pcElement, uint32* puiState, bool bReport)
{
	SDeadStoreSet*	psSet;
	size			i;

	masSets.ReInit();
	maiReads.ReInit();
	Walk(pcElement, puiState, false);

	for (i = masSets.NumElements(); i > 0; i--)
	{
		psSet = masSets.Get(i - 1);
		if (bReport && psSet->pcValue && (psSet->pcNode == pcElement) && !Get(puiState, (size)psSet->iLocal) && (maiEscaped.GetValue((size)psSet->iLocal) == 0) && !IsLiteral(psSet->pcValue) && !ReadOutside(psSet->iLocal, psSet->pcValue))
		{
			FoundLocal((size)psSet->iLocal, psSet->pcNode->miFirstToken, "The value stored to ", " here is never read: every path from here sets it again or leaves the function first.  Remove the store, or use what it holds.");
		}
		Set(puiState, (size)psSet->iLocal, false);
	}
	for (i = 0; i < maiReads.NumElements(); i += 2)
	{
		Set(puiState, (size)maiReads.GetValue(i), true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The element's stores and reads, kept for Transfer to apply.
//
//////////////////////////////////////////////////////////////////////////
void CDeadStoreFlow::Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	CCPPSyntaxInitDeclarator*	pcDeclarator;
	CCPPSyntaxBinaryExpression*	pcBinary;
	SDeadStoreSet*				psSet;
	int							iLocal;

	if (pcNode == NULL)
	{
		return;
	}
	switch (pcNode->GetKind())
	{
	case CPPS_InitDeclarator:
		pcDeclarator = (CCPPSyntaxInitDeclarator*)pcNode;
		Walk(pcDeclarator->mpcInitializer, puiState, bReport);
		iLocal = DeclaredLocal(pcDeclarator);
		if (iLocal >= 0)
		{
			//A declaration with no initialiser stores nothing, but the local isn't live before it.
			psSet = masSets.Add();
			psSet->iLocal = iLocal;
			psSet->pcNode = pcNode;
			psSet->pcValue = pcDeclarator->mpcInitializer;
		}
		return;

	case CPPS_BinaryExpression:
		pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
		iLocal = (pcBinary->meOperator == CT_Assignment) ? FindLocal(pcBinary->mpcLeft) : -1;
		if (iLocal >= 0)
		{
			Walk(pcBinary->mpcRight, puiState, bReport);
			psSet = masSets.Add();
			psSet->iLocal = iLocal;
			psSet->pcNode = pcNode;
			psSet->pcValue = pcBinary->mpcRight;
			return;
		}
		break;

	case CPPS_IdExpression:
		iLocal = FindLocal(pcNode);
		if (iLocal >= 0)
		{
			maiReads.Add(iLocal);
			maiReads.Add(pcNode->miFirstToken);
		}
		return;

	default:
		break;
	}
	WalkChildren(pcNode, puiState, bReport);
}


//////////////////////////////////////////////////////////////////////////
//
// The element reads the local outside the value stored (whose own reads
// are of what it held before).
//
//////////////////////////////////////////////////////////////////////////
bool CDeadStoreFlow::ReadOutside(int iLocal, CCPPSyntax* pcValue)
{
	size	i;
	int		iToken;

	for (i = 0; i < maiReads.NumElements(); i += 2)
	{
		if (maiReads.GetValue(i) != iLocal)
		{
			continue;
		}
		iToken = maiReads.GetValue(i + 1);
		if ((iToken < pcValue->miFirstToken) || (iToken > pcValue->miLastToken))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A literal, cast or negated, or an enumerator: a reset (0, NULL, false,
// FR_OK), not a value worked out.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadStoreFlow::IsLiteral(CCPPSyntax* pcValue)
{
	CCPPSymbol*	pcSymbol;

	for (;;)
	{
		pcValue = CPPSkipParentheses(pcValue);
		if (pcValue == NULL)
		{
			return false;
		}
		switch (pcValue->GetKind())
		{
		case CPPS_LiteralExpression:
			return true;
		case CPPS_CastExpression:
			pcValue = ((CCPPSyntaxCastExpression*)pcValue)->mpcOperand;
			break;
		case CPPS_NamedCastExpression:
			pcValue = ((CCPPSyntaxNamedCastExpression*)pcValue)->mpcOperand;
			break;
		case CPPS_UnaryExpression:
			if (((CCPPSyntaxUnaryExpression*)pcValue)->meOperator != CT_Subtract)
			{
				return false;
			}
			pcValue = ((CCPPSyntaxUnaryExpression*)pcValue)->mpcOperand;
			break;
		case CPPS_IdExpression:
			pcSymbol = NameSymbol(pcValue);
			return (pcSymbol != NULL) && (pcSymbol->meKind == CPPSK_Enumerator);
		default:
			return false;
		}
	}
}
