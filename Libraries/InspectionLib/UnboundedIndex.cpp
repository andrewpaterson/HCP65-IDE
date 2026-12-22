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
#include <stdlib.h>
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "LocalFlow.h"
#include "UnitInspections.h"
#include "UnboundedIndex.h"


//The nodes of a body or an expression (not a lambda's).
class CUnboundedIndexNodes : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcNodes;

	void	Init(CCPPSyntax* pcNode)
	{
		apcNodes.Init();
		Visit(pcNode);
	}

	void	Kill(void)
	{
		apcNodes.Kill();
	}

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
//
//////////////////////////////////////////////////////////////////////////
const char* CUnboundedIndex::GetName(void)
{
	return "UnboundedIndex";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnboundedIndex::GetFinds(void)
{
	return "In a for loop counting up (`#!text i < n`), an index `#!text i - k` where the loop starts below k "
		"(before any array's start), or `#!text a[i + k]` or `#!text a.Get(i + k)` where the condition counts a "
		"itself (`#!text i < a.NumElements()`), doesn't stop k sooner (`#!text n - 1`) and the loop steps by k "
		"or less: on the last pass it reads past the end.  An array the condition doesn't count isn't reported "
		"(a sentinel's, a copy shifted by one, a string's terminator), nor `#!text &a[i + 1]`, nor an access a "
		"condition on the counter tests, round it or before it in the body.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnboundedIndex::GetDo(void)
{
	return "Stop the loop sooner (or start it later), or test the index first.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnboundedIndex::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// What each unit's functions were found to do (CheckFunction).
//
//////////////////////////////////////////////////////////////////////////
void CUnboundedIndex::Inspect(CAnalysis* pcAnalysis)
{
	CUnitInspections::ReportFindings(this, pcAnalysis);
}


//////////////////////////////////////////////////////////////////////////
//
// Each for loop of the function's body.
//
//////////////////////////////////////////////////////////////////////////
void CUnboundedIndex::CheckFunction(CCPPSyntaxFunctionDefinition* pcFunction, CCPPTokeniser* pcTokeniser, CCPPIndexUnit* pcDest)
{
	CUnboundedIndexNodes	cNodes;
	CCPPSyntax*				pcNode;
	size					i;

	if (pcFunction->mpcBody == NULL)
	{
		return;
	}
	cNodes.Init(pcFunction->mpcBody);
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		pcNode = cNodes.apcNodes.GetPtr(i);
		if (pcNode->GetKind() == CPPS_ForStatement)
		{
			CheckLoop((CCPPSyntaxForStatement*)pcNode, pcTokeniser, pcDest);
		}
	}
	cNodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The loop's counter's a[i + k], a.F(i + k) and a[i - k] in its body.
//
//////////////////////////////////////////////////////////////////////////
void CUnboundedIndex::CheckLoop(CCPPSyntaxForStatement* pcFor, CCPPTokeniser* pcTokeniser, CCPPIndexUnit* pcDest)
{
	CUnboundedIndexNodes			cNodes;
	CArraySyntax					apcAddressed;
	SUnboundedLoop					sLoop;
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcCallee;
	CCPPSyntaxCallExpression*		pcCall;
	CChars							szName;
	size							i;
	size							j;

	sLoop.pcCounter = FindCounter(pcFor, &sLoop.pcBound, &sLoop.bStopsSooner);
	if ((sLoop.pcCounter == NULL) || (pcFor->mpcBody == NULL))
	{
		return;
	}
	sLoop.iStart = FindStart(pcFor->mpcInitialiser, sLoop.pcCounter, pcTokeniser);
	sLoop.iStep = FindStep(pcFor->mpcIncrement, sLoop.pcCounter, pcTokeniser);
	cNodes.Init(pcFor->mpcBody);
	apcAddressed.Init();
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		pcNode = cNodes.apcNodes.GetPtr(i);
		if ((pcNode->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcNode)->meOperator == CT_BitwiseAnd))
		{
			apcAddressed.Add(CPPSkipParentheses(((CCPPSyntaxUnaryExpression*)pcNode)->mpcOperand));
		}
	}
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		pcNode = cNodes.apcNodes.GetPtr(i);
		if ((pcNode->GetKind() == CPPS_SubscriptExpression) && (apcAddressed.Find(pcNode) == ARRAY_ELEMENT_NOT_FOUND))
		{
			CheckAccess(((CCPPSyntaxSubscriptExpression*)pcNode)->mpcArray, ((CCPPSyntaxSubscriptExpression*)pcNode)->mpcIndex, &sLoop, &cNodes.apcNodes, pcTokeniser, pcDest);
		}
		else if (pcNode->GetKind() == CPPS_CallExpression)
		{
			pcCall = (CCPPSyntaxCallExpression*)pcNode;
			pcCallee = CPPSkipParentheses(pcCall->mpcCallee);
			if (pcCallee && (pcCallee->GetKind() == CPPS_MemberExpression) && ((CCPPSyntaxMemberExpression*)pcCallee)->mpcName)
			{
				szName.Init();
				CLocalFlow::AppendTokenText(pcTokeniser, ((CCPPSyntaxMemberExpression*)pcCallee)->mpcName->miLastToken, &szName);
				for (j = 0; szName.StartsWith("Get") && (j < pcCall->macpArguments.NumElements()); j++)
				{
					if (Offset(pcCall->macpArguments.GetPtr(j), sLoop.pcCounter, pcTokeniser) > 0)
					{
						CheckAccess(((CCPPSyntaxMemberExpression*)pcCallee)->mpcObject, pcCall->macpArguments.GetPtr(j), &sLoop, &cNodes.apcNodes, pcTokeniser, pcDest);
					}
				}
				szName.Kill();
			}
		}
	}
	apcAddressed.Kill();
	cNodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcObject indexed by pcIndex: kept if it is i + k past the bound that
// counts pcObject, or i - k before i's start, and nothing tests i.
//
//////////////////////////////////////////////////////////////////////////
void CUnboundedIndex::CheckAccess(CCPPSyntax* pcObject, CCPPSyntax* pcIndex, SUnboundedLoop* psLoop, CArraySyntax* papcNodes, CCPPTokeniser* pcTokeniser, CCPPIndexUnit* pcDest)
{
	CCPPSymbol*	pcObjectSymbol;
	CChars		szMessage;
	int			iOffset;

	iOffset = Offset(pcIndex, psLoop->pcCounter, pcTokeniser);
	if (iOffset > 0)
	{
		pcObjectSymbol = CLocalFlow::NameSymbol(pcObject);
		if (psLoop->bStopsSooner || (psLoop->iStep < 1) || (psLoop->iStep > iOffset) || (pcObjectSymbol == NULL) || !Names(psLoop->pcBound, pcObjectSymbol))
		{
			return;
		}
	}
	else if ((iOffset == 0) || (psLoop->iStart < 0) || (psLoop->iStart >= -iOffset))
	{
		return;
	}
	if (IsTested(papcNodes, psLoop->pcCounter, pcIndex->miFirstToken))
	{
		return;
	}
	szMessage.Init("This index is ");
	if (iOffset > 0)
	{
		szMessage.Append("the loop's counter + ")->Append(iOffset)->Append(", and the loop runs the counter to the last of what it indexes: on that pass it reads past the end.  Stop the loop sooner, or test the index first.");
	}
	else
	{
		szMessage.Append("the loop's counter - ")->Append(-iOffset)->Append(", and the loop starts the counter at ")->Append(psLoop->iStart)->Append(": on its first pass it reads before the start.  Start the loop later, or test the index first.");
	}
	CUnitInspections::AddFindingAt(pcTokeniser, pcIndex->miFirstToken, "UnboundedIndex", szMessage.Text(), pcDest);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The counter of a loop counting up: i < n or i <= n, ppcBound n.
// pbStopsSooner if n takes something off (n - 1), which bounds i + 1.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CUnboundedIndex::FindCounter(CCPPSyntaxForStatement* pcFor, CCPPSyntax** ppcBound, bool* pbStopsSooner)
{
	CCPPSyntax*					pcCondition;
	CCPPSyntaxBinaryExpression*	pcBinary;
	CUnboundedIndexNodes		cNodes;
	size						i;
	CCPPSymbol*					pcCounter;

	pcCondition = CPPSkipParentheses(pcFor->mpcCondition);
	if ((pcCondition == NULL) || (pcCondition->GetKind() != CPPS_BinaryExpression))
	{
		return NULL;
	}
	pcBinary = (CCPPSyntaxBinaryExpression*)pcCondition;
	if ((pcBinary->meOperator != CT_LessThan) && (pcBinary->meOperator != CT_LessThanEqualTo))
	{
		return NULL;
	}
	pcCounter = CLocalFlow::NameSymbol(pcBinary->mpcLeft);
	if (pcCounter == NULL)
	{
		return NULL;
	}
	*pbStopsSooner = false;
	*ppcBound = pcBinary->mpcRight;
	cNodes.Init(pcBinary->mpcRight);
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		if ((cNodes.apcNodes.GetPtr(i)->GetKind() == CPPS_BinaryExpression) && (((CCPPSyntaxBinaryExpression*)cNodes.apcNodes.GetPtr(i))->meOperator == CT_Subtract))
		{
			*pbStopsSooner = true;
		}
	}
	cNodes.Kill();
	return pcCounter;
}


//////////////////////////////////////////////////////////////////////////
//
// The literal the initialiser sets the counter to (i = 1, int i = 1), -1
// if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
int CUnboundedIndex::FindStart(CCPPSyntax* pcInitialiser, CCPPSymbol* pcCounter, CCPPTokeniser* pcTokeniser)
{
	CUnboundedIndexNodes		cNodes;
	CCPPSyntax*					pcNode;
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntaxInitDeclarator*	pcDeclarator;
	size						i;
	int							iStart;

	if (pcInitialiser == NULL)
	{
		return -1;
	}
	iStart = -1;
	cNodes.Init(pcInitialiser);
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		pcNode = cNodes.apcNodes.GetPtr(i);
		if (pcNode->GetKind() == CPPS_BinaryExpression)
		{
			pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
			if ((pcBinary->meOperator == CT_Assignment) && (CLocalFlow::NameSymbol(pcBinary->mpcLeft) == pcCounter))
			{
				iStart = LiteralValue(pcBinary->mpcRight, pcTokeniser);
			}
		}
		else if (pcNode->GetKind() == CPPS_InitDeclarator)
		{
			pcDeclarator = (CCPPSyntaxInitDeclarator*)pcNode;
			if ((pcDeclarator->mpcSymbol == pcCounter) && pcDeclarator->mpcInitializer)
			{
				iStart = LiteralValue(pcDeclarator->mpcInitializer, pcTokeniser);
			}
		}
	}
	cNodes.Kill();
	return iStart;
}


//////////////////////////////////////////////////////////////////////////
//
// How much the increment adds to the counter: 1 for i++ and ++i, k for
// i += k; -1 for anything else.
//
//////////////////////////////////////////////////////////////////////////
int CUnboundedIndex::FindStep(CCPPSyntax* pcIncrement, CCPPSymbol* pcCounter, CCPPTokeniser* pcTokeniser)
{
	CCPPSyntaxUnaryExpression*	pcUnary;
	CCPPSyntaxBinaryExpression*	pcBinary;

	pcIncrement = CPPSkipParentheses(pcIncrement);
	if (pcIncrement == NULL)
	{
		return -1;
	}
	if (pcIncrement->GetKind() == CPPS_UnaryExpression)
	{
		pcUnary = (CCPPSyntaxUnaryExpression*)pcIncrement;
		return ((pcUnary->meOperator == CT_Increment) && (CLocalFlow::NameSymbol(pcUnary->mpcOperand) == pcCounter)) ? 1 : -1;
	}
	if (pcIncrement->GetKind() == CPPS_BinaryExpression)
	{
		pcBinary = (CCPPSyntaxBinaryExpression*)pcIncrement;
		if ((pcBinary->meOperator == CT_AssignmentAdd) && (CLocalFlow::NameSymbol(pcBinary->mpcLeft) == pcCounter))
		{
			return LiteralValue(pcBinary->mpcRight, pcTokeniser);
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// k for an index i + k or k + i, -k for i - k; 0 for another.
//
//////////////////////////////////////////////////////////////////////////
int CUnboundedIndex::Offset(CCPPSyntax* pcIndex, CCPPSymbol* pcCounter, CCPPTokeniser* pcTokeniser)
{
	CCPPSyntaxBinaryExpression*	pcBinary;
	int							iValue;

	pcIndex = CPPSkipParentheses(pcIndex);
	if ((pcIndex == NULL) || (pcIndex->GetKind() != CPPS_BinaryExpression))
	{
		return 0;
	}
	pcBinary = (CCPPSyntaxBinaryExpression*)pcIndex;
	if (pcBinary->meOperator == CT_Add)
	{
		if (CLocalFlow::NameSymbol(pcBinary->mpcLeft) == pcCounter)
		{
			iValue = LiteralValue(pcBinary->mpcRight, pcTokeniser);
		}
		else if (CLocalFlow::NameSymbol(pcBinary->mpcRight) == pcCounter)
		{
			iValue = LiteralValue(pcBinary->mpcLeft, pcTokeniser);
		}
		else
		{
			return 0;
		}
		return (iValue > 0) ? iValue : 0;
	}
	if ((pcBinary->meOperator == CT_Subtract) && (CLocalFlow::NameSymbol(pcBinary->mpcLeft) == pcCounter))
	{
		iValue = LiteralValue(pcBinary->mpcRight, pcTokeniser);
		return (iValue > 0) ? -iValue : 0;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A decimal number written alone (an initialiser's = 1 too), -1 if not.
//
//////////////////////////////////////////////////////////////////////////
int CUnboundedIndex::LiteralValue(CCPPSyntax* pcExpression, CCPPTokeniser* pcTokeniser)
{
	CChars	szText;
	int		iValue;
	size	i;

	if (pcExpression == NULL)
	{
		return -1;
	}
	szText.Init();
	CLocalFlow::AppendTokenText(pcTokeniser, pcExpression->miLastToken, &szText);
	iValue = -1;
	if (!szText.Empty() && (pcExpression->miLastToken - pcExpression->miFirstToken <= 1))
	{
		iValue = 0;
		for (i = 0; i < szText.Length(); i++)
		{
			if ((szText.GetChar(i) < '0') || (szText.GetChar(i) > '9') || (iValue > 100000))
			{
				iValue = -1;
				break;
			}
			iValue = (iValue * 10) + (szText.GetChar(i) - '0');
		}
	}
	szText.Kill();
	return iValue;
}


//////////////////////////////////////////////////////////////////////////
//
// A condition in the body naming the counter controls the token: an if's
// branches, a loop's body, the right of && and ||, a ?:'s arms.
//
//////////////////////////////////////////////////////////////////////////
bool CUnboundedIndex::IsTested(CArraySyntax* papcNodes, CCPPSymbol* pcCounter, int iToken)
{
	CCPPSyntax*		pcNode;
	CCPPSyntax*		pcCondition;
	size			i;
	bool			bRound;

	for (i = 0; i < papcNodes->NumElements(); i++)
	{
		pcNode = papcNodes->GetPtr(i);
		pcCondition = ConditionOf(pcNode);
		if (pcCondition == NULL)
		{
			continue;
		}
		bRound = (pcNode->miFirstToken <= iToken) && (iToken <= pcNode->miLastToken) && !((pcCondition->miFirstToken <= iToken) && (iToken <= pcCondition->miLastToken));
		if ((bRound || (pcCondition->miLastToken < iToken)) && Names(pcCondition, pcCounter))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The condition of an if, a while, a for, a ?:, or the left of && and ||.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CUnboundedIndex::ConditionOf(CCPPSyntax* pcNode)
{
	CCPPSyntaxBinaryExpression*	pcBinary;

	switch (pcNode->GetKind())
	{
	case CPPS_IfStatement:
		return ((CCPPSyntaxIfStatement*)pcNode)->mpcCondition;
	case CPPS_WhileStatement:
		return ((CCPPSyntaxWhileStatement*)pcNode)->mpcCondition;
	case CPPS_ForStatement:
		return ((CCPPSyntaxForStatement*)pcNode)->mpcCondition;
	case CPPS_ConditionalExpression:
		return ((CCPPSyntaxConditionalExpression*)pcNode)->mpcCondition;
	case CPPS_BinaryExpression:
		pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
		if ((pcBinary->meOperator == CT_LogicalAnd) || (pcBinary->meOperator == CT_LogicalOr))
		{
			return pcBinary->mpcLeft;
		}
		return NULL;
	default:
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnboundedIndex::Names(CCPPSyntax* pcExpression, CCPPSymbol* pcSymbol)
{
	CUnboundedIndexNodes	cNodes;
	size					i;
	bool					bNames;

	cNodes.Init(pcExpression);
	bNames = false;
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		if ((cNodes.apcNodes.GetPtr(i)->GetKind() == CPPS_IdExpression) && (CLocalFlow::NameSymbol(cNodes.apcNodes.GetPtr(i)) == pcSymbol))
		{
			bNames = true;
			break;
		}
	}
	cNodes.Kill();
	return bNames;
}
