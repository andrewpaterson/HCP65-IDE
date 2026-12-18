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
#include "CppCompilerLib/CPPSymbol.h"
#include "FlowGraph.h"
#include "LocalFlow.h"
#include "FlowConditions.h"


//Whether an operator assigns what it works out from the left (+=, <<=): not a value known.
static bool IsCompoundAssignment(ECppTokens eOperator)
{
	switch (eOperator)
	{
	case CT_AssignmentAdd:
	case CT_AssignmentSubtract:
	case CT_AssignmentMultiply:
	case CT_AssignmentDivide:
	case CT_AssignmentModulus:
	case CT_AssignmentBitwiseAnd:
	case CT_AssignmentBitwiseOr:
	case CT_AssignmentBitwiseXor:
	case CT_AssignmentLeftShift:
	case CT_AssignmentRightShift:
		return true;
	default:
		return false;
	}
}


//Every node under one, but in a lambda's body (what runs there isn't this function's flow).
class CFlowConditionNodes : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcNodes;

	void	Init(CCPPSyntax* pcNode)
	{
		apcNodes.Init();
		if (pcNode)
		{
			Visit(pcNode);
		}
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
// The atoms of pcGraph's conditions over papcLocals worth keeping, at
// most uiMaxAtoms; a world is uiWorldWords words.
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::Init(CFlowGraph* pcGraph, CCPPTokeniser* pcTokeniser, CArrayCPPSymbols* papcLocals, size uiMaxAtoms, size uiWorldWords)
{
	CArrayFlowAtoms			asCandidates;
	CArrayCPPSymbols	apcStepped;
	CFlowConditionNodes		cNodes;
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntaxUnaryExpression*	pcUnary;
	CCPPSyntaxInitDeclarator*	pcDeclarator;
	SFlowAtom*				psAtom;
	CCPPSymbol*				pcLocal;
	CCPPSyntax*				pcValue;
	CCPPSyntax*				pcNode;
	int64					lliValue;
	CCPPSymbol*				pcEnumerator;
	size					i;
	size					j;

	masAtoms.Init();
	mpcTokeniser = pcTokeniser;
	muiWorldWords = uiWorldWords;
	if ((uiMaxAtoms == 0) || (papcLocals->NumElements() == 0))
	{
		return;
	}

	asCandidates.Init();
	for (i = 0; i < pcGraph->NumBlocks(); i++)
	{
		if (pcGraph->GetBlock(i)->pcCondition)
		{
			AddLeaves(pcGraph->GetBlock(i)->pcCondition, papcLocals, &asCandidates);
		}
	}

	//A literal assigned makes a flag; ++, -- or += a counter, whose tests aren't worth a world.
	apcStepped.Init();
	cNodes.Init(pcGraph->GetFunction()->mpcBody);
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		pcNode = cNodes.apcNodes.GetPtr(i);
		pcLocal = NULL;
		pcValue = NULL;
		if (pcNode->GetKind() == CPPS_BinaryExpression)
		{
			pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
			pcLocal = CLocalFlow::NameSymbol(pcBinary->mpcLeft);
			if (pcBinary->meOperator == CT_Assignment)
			{
				pcValue = pcBinary->mpcRight;
			}
			else if (IsCompoundAssignment(pcBinary->meOperator))
			{
				apcStepped.Add(pcLocal);
				pcLocal = NULL;
			}
			else
			{
				pcLocal = NULL;
			}
		}
		else if (pcNode->GetKind() == CPPS_UnaryExpression)
		{
			pcUnary = (CCPPSyntaxUnaryExpression*)pcNode;
			if ((pcUnary->meOperator == CT_Increment) || (pcUnary->meOperator == CT_Decrement))
			{
				apcStepped.Add(CLocalFlow::NameSymbol(pcUnary->mpcOperand));
			}
		}
		else if (pcNode->GetKind() == CPPS_InitDeclarator)
		{
			pcDeclarator = (CCPPSyntaxInitDeclarator*)pcNode;
			pcLocal = pcDeclarator->mpcSymbol;
			pcValue = pcDeclarator->mpcInitializer;
		}
		if (pcLocal && pcValue && (ValueOf(pcValue, &lliValue, &pcEnumerator) != 0))
		{
			for (j = 0; j < asCandidates.NumElements(); j++)
			{
				psAtom = asCandidates.Get(j);
				if (psAtom->pcLocal == pcLocal)
				{
					psAtom->bFlag = true;
				}
			}
		}
	}
	cNodes.Kill();

	for (i = 0; (i < asCandidates.NumElements()) && (masAtoms.NumElements() < uiMaxAtoms); i++)
	{
		psAtom = asCandidates.Get(i);
		if ((apcStepped.Find(psAtom->pcLocal) == ARRAY_ELEMENT_NOT_FOUND) && ((psAtom->iUses >= 2) || psAtom->bFlag))
		{
			masAtoms.Add(psAtom);
		}
	}
	apcStepped.Kill();
	asCandidates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::Kill(void)
{
	masAtoms.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CFlowConditions::NumWorlds(void)
{
	return (size)1 << masAtoms.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The atoms a condition is made of, split at !, && and ||: each one new
// added to pasDest, each one there counted again.
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::AddLeaves(CCPPSyntax* pcCondition, CArrayCPPSymbols* papcLocals, CArrayFlowAtoms* pasDest)
{
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntaxUnaryExpression*	pcUnary;
	SFlowAtom					sAtom;
	SFlowAtom*					psAtom;
	bool						bNegated;
	size						i;

	pcCondition = CPPSkipParentheses(pcCondition);
	if (pcCondition == NULL)
	{
		return;
	}
	if (pcCondition->GetKind() == CPPS_UnaryExpression)
	{
		pcUnary = (CCPPSyntaxUnaryExpression*)pcCondition;
		if (pcUnary->meOperator == CT_LogicalNot)
		{
			AddLeaves(pcUnary->mpcOperand, papcLocals, pasDest);
			return;
		}
	}
	if (pcCondition->GetKind() == CPPS_BinaryExpression)
	{
		pcBinary = (CCPPSyntaxBinaryExpression*)pcCondition;
		if ((pcBinary->meOperator == CT_LogicalAnd) || (pcBinary->meOperator == CT_LogicalOr))
		{
			AddLeaves(pcBinary->mpcLeft, papcLocals, pasDest);
			AddLeaves(pcBinary->mpcRight, papcLocals, pasDest);
			return;
		}
	}
	if (!Match(pcCondition, papcLocals, &sAtom, &bNegated))
	{
		return;
	}
	for (i = 0; i < pasDest->NumElements(); i++)
	{
		psAtom = pasDest->Get(i);
		if ((psAtom->pcLocal == sAtom.pcLocal) && (psAtom->eTest == sAtom.eTest) && SameValue(psAtom->pcValue, sAtom.pcValue))
		{
			psAtom->iUses++;
			return;
		}
	}
	pasDest->Add(&sAtom);
}


//////////////////////////////////////////////////////////////////////////
//
// The atom a condition's leaf is, if it is one: a local (papcLocals',
// or any if it is NULL) tested for not 0, or compared with a literal or
// an enumerator.  1 if it is, its negation in pbNegated.
//
//////////////////////////////////////////////////////////////////////////
int CFlowConditions::Match(CCPPSyntax* pcLeaf, CArrayCPPSymbols* papcLocals, SFlowAtom* psDest, bool* pbNegated)
{
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSymbol*					pcLocal;
	CCPPSyntax*					pcValue;
	CCPPSymbol*					pcEnumerator;
	ECppTokens					eOperator;
	int64						lliValue;
	int							iKind;

	pcLeaf = CPPSkipParentheses(pcLeaf);
	if (pcLeaf == NULL)
	{
		return 0;
	}
	psDest->pcValue = NULL;
	psDest->iUses = 1;
	psDest->bFlag = false;
	*pbNegated = false;
	pcLocal = CLocalFlow::NameSymbol(pcLeaf);
	if (pcLocal)
	{
		if (papcLocals && (papcLocals->Find(pcLocal) == ARRAY_ELEMENT_NOT_FOUND))
		{
			return 0;
		}
		psDest->pcLocal = pcLocal;
		psDest->eTest = FAT_True;
		return 1;
	}
	if (pcLeaf->GetKind() != CPPS_BinaryExpression)
	{
		return 0;
	}
	pcBinary = (CCPPSyntaxBinaryExpression*)pcLeaf;
	eOperator = pcBinary->meOperator;
	if ((eOperator != CT_EqualTo) && (eOperator != CT_NotEqualTo) && (eOperator != CT_LessThan) && (eOperator != CT_LessThanEqualTo) && (eOperator != CT_GreaterThan) && (eOperator != CT_GreaterThanEqualTo))
	{
		return 0;
	}
	pcLocal = CLocalFlow::NameSymbol(pcBinary->mpcLeft);
	pcValue = pcBinary->mpcRight;
	if ((pcLocal == NULL) || (ValueOf(pcValue, &lliValue, &pcEnumerator) == 0))
	{
		//The value on the left: 0 < x is x > 0.
		pcLocal = CLocalFlow::NameSymbol(pcBinary->mpcRight);
		pcValue = pcBinary->mpcLeft;
		if ((pcLocal == NULL) || (ValueOf(pcValue, &lliValue, &pcEnumerator) == 0))
		{
			return 0;
		}
		if (eOperator == CT_LessThan)
		{
			eOperator = CT_GreaterThan;
		}
		else if (eOperator == CT_GreaterThan)
		{
			eOperator = CT_LessThan;
		}
		else if (eOperator == CT_LessThanEqualTo)
		{
			eOperator = CT_GreaterThanEqualTo;
		}
		else if (eOperator == CT_GreaterThanEqualTo)
		{
			eOperator = CT_LessThanEqualTo;
		}
	}
	if (papcLocals && (papcLocals->Find(pcLocal) == ARRAY_ELEMENT_NOT_FOUND))
	{
		return 0;
	}
	psDest->pcLocal = pcLocal;
	iKind = ValueOf(pcValue, &lliValue, &pcEnumerator);
	if (((eOperator == CT_EqualTo) || (eOperator == CT_NotEqualTo)) && (iKind == 1) && (lliValue == 0))
	{
		//x == 0, p != NULL: a test of the local itself.
		psDest->eTest = FAT_True;
		*pbNegated = eOperator == CT_EqualTo;
		return 1;
	}
	psDest->pcValue = pcValue;
	switch (eOperator)
	{
	case CT_EqualTo:
		psDest->eTest = FAT_Equal;
		break;
	case CT_NotEqualTo:
		psDest->eTest = FAT_Equal;
		*pbNegated = true;
		break;
	case CT_LessThan:
		psDest->eTest = FAT_Less;
		break;
	case CT_GreaterThanEqualTo:
		psDest->eTest = FAT_Less;
		*pbNegated = true;
		break;
	case CT_GreaterThan:
		psDest->eTest = FAT_More;
		break;
	default:
		psDest->eTest = FAT_More;
		*pbNegated = true;
		break;
	}
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// What a literal or an enumerator is, through parentheses, casts and a
// minus: 1 a number (true 1; false, nullptr and NULL 0) in plliDest, 2
// an enumerator in ppcEnumerator, 3 another literal (a float, a
// character, a string), 0 not a value.
//
//////////////////////////////////////////////////////////////////////////
int CFlowConditions::ValueOf(CCPPSyntax* pcValue, int64* plliDest, CCPPSymbol** ppcEnumerator)
{
	CChars		szText;
	CCPPSymbol*	pcSymbol;
	int64		lliSign;
	int			iKind;
	size		uiBase;
	size		i;
	char		c;
	int			iDigit;

	lliSign = 1;
	*plliDest = 0;
	*ppcEnumerator = NULL;
	for (;;)
	{
		pcValue = CPPSkipParentheses(pcValue);
		if (pcValue == NULL)
		{
			return 0;
		}
		if (pcValue->GetKind() == CPPS_CastExpression)
		{
			pcValue = ((CCPPSyntaxCastExpression*)pcValue)->mpcOperand;
		}
		else if (pcValue->GetKind() == CPPS_NamedCastExpression)
		{
			pcValue = ((CCPPSyntaxNamedCastExpression*)pcValue)->mpcOperand;
		}
		else if ((pcValue->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcValue)->meOperator == CT_Subtract))
		{
			lliSign = -lliSign;
			pcValue = ((CCPPSyntaxUnaryExpression*)pcValue)->mpcOperand;
		}
		else
		{
			break;
		}
	}
	if ((pcValue->GetKind() != CPPS_LiteralExpression) && (pcValue->GetKind() != CPPS_IdExpression))
	{
		return 0;
	}
	if (pcValue->miFirstToken != pcValue->miLastToken)
	{
		return 0;
	}
	if (pcValue->GetKind() == CPPS_IdExpression)
	{
		pcSymbol = CLocalFlow::NameSymbol(pcValue);
		if (pcSymbol && (pcSymbol->meKind == CPPSK_Enumerator))
		{
			*ppcEnumerator = pcSymbol;
			return 2;
		}
		if (pcSymbol)
		{
			return 0;
		}
	}
	szText.Init();
	CLocalFlow::AppendTokenText(mpcTokeniser, pcValue->miFirstToken, &szText);
	iKind = 3;
	if (szText.Equals("true"))
	{
		*plliDest = 1;
		iKind = 1;
	}
	else if (szText.Equals("false") || szText.Equals("nullptr") || szText.Equals("NULL") || szText.Equals("__null"))
	{
		iKind = 1;
	}
	else if (pcValue->GetKind() == CPPS_IdExpression)
	{
		iKind = 0;
	}
	else if (!szText.Empty() && (szText.GetChar(0) >= '0') && (szText.GetChar(0) <= '9'))
	{
		iKind = 1;
		uiBase = 10;
		i = 0;
		if ((szText.Length() > 2) && (szText.GetChar(0) == '0') && ((szText.GetChar(1) == 'x') || (szText.GetChar(1) == 'X')))
		{
			uiBase = 16;
			i = 2;
		}
		for (; i < szText.Length(); i++)
		{
			c = szText.GetChar(i);
			if ((c >= '0') && (c <= '9'))
			{
				iDigit = c - '0';
			}
			else if ((uiBase == 16) && (c >= 'a') && (c <= 'f'))
			{
				iDigit = c - 'a' + 10;
			}
			else if ((uiBase == 16) && (c >= 'A') && (c <= 'F'))
			{
				iDigit = c - 'A' + 10;
			}
			else if ((c == 'u') || (c == 'U') || (c == 'l') || (c == 'L') || (c == '\''))
			{
				continue;
			}
			else
			{
				//A float (64.0f), or something else written with digits.
				iKind = 3;
				break;
			}
			if (*plliDest > (MAX_INT64 / 16))
			{
				iKind = 3;
				break;
			}
			*plliDest = (*plliDest * (int64)uiBase) + iDigit;
		}
	}
	szText.Kill();
	if (iKind == 1)
	{
		*plliDest *= lliSign;
	}
	return iKind;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two of an atom's values are the same: the same number or
// enumerator, or else the same text.  Both NULL (an atom of FAT_True)
// are.
//
//////////////////////////////////////////////////////////////////////////
bool CFlowConditions::SameValue(CCPPSyntax* pcValue, CCPPSyntax* pcOther)
{
	CChars		szValue;
	CChars		szOther;
	CCPPSymbol*	pcEnumerator;
	CCPPSymbol*	pcOtherEnumerator;
	int64		lliValue;
	int64		lliOther;
	int			iKind;
	int			iToken;
	bool		bSame;

	if ((pcValue == NULL) || (pcOther == NULL))
	{
		return pcValue == pcOther;
	}
	iKind = ValueOf(pcValue, &lliValue, &pcEnumerator);
	if (iKind != ValueOf(pcOther, &lliOther, &pcOtherEnumerator))
	{
		return false;
	}
	if (iKind == 1)
	{
		return lliValue == lliOther;
	}
	if (iKind == 2)
	{
		return pcEnumerator == pcOtherEnumerator;
	}
	szValue.Init();
	szOther.Init();
	for (iToken = pcValue->miFirstToken; iToken <= pcValue->miLastToken; iToken++)
	{
		CLocalFlow::AppendTokenText(mpcTokeniser, iToken, &szValue);
	}
	for (iToken = pcOther->miFirstToken; iToken <= pcOther->miLastToken; iToken++)
	{
		CLocalFlow::AppendTokenText(mpcTokeniser, iToken, &szOther);
	}
	bSame = szValue.Equals(szOther);
	szOther.Kill();
	szValue.Kill();
	return bSame;
}


//////////////////////////////////////////////////////////////////////////
//
// The kept atom like psAtom, -1 if none is.
//
//////////////////////////////////////////////////////////////////////////
int CFlowConditions::FindAtom(SFlowAtom* psAtom)
{
	SFlowAtom*	psKept;
	size		i;

	for (i = 0; i < masAtoms.NumElements(); i++)
	{
		psKept = masAtoms.Get(i);
		if ((psKept->pcLocal == psAtom->pcLocal) && (psKept->eTest == psAtom->eTest) && SameValue(psKept->pcValue, psAtom->pcValue))
		{
			return (int)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// What a condition is in world uiWorld: 1 true, 0 false, -1 not known
// (it isn't made of kept atoms alone).
//
//////////////////////////////////////////////////////////////////////////
int CFlowConditions::Evaluate(CCPPSyntax* pcCondition, size uiWorld)
{
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntaxUnaryExpression*	pcUnary;
	SFlowAtom					sAtom;
	bool						bNegated;
	int							iLeft;
	int							iRight;
	int							iAtom;
	int							iValue;

	pcCondition = CPPSkipParentheses(pcCondition);
	if (pcCondition == NULL)
	{
		return -1;
	}
	if (pcCondition->GetKind() == CPPS_UnaryExpression)
	{
		pcUnary = (CCPPSyntaxUnaryExpression*)pcCondition;
		if (pcUnary->meOperator == CT_LogicalNot)
		{
			iValue = Evaluate(pcUnary->mpcOperand, uiWorld);
			return (iValue < 0) ? iValue : !iValue;
		}
	}
	if (pcCondition->GetKind() == CPPS_BinaryExpression)
	{
		pcBinary = (CCPPSyntaxBinaryExpression*)pcCondition;
		if (pcBinary->meOperator == CT_LogicalAnd)
		{
			iLeft = Evaluate(pcBinary->mpcLeft, uiWorld);
			iRight = Evaluate(pcBinary->mpcRight, uiWorld);
			if ((iLeft == 0) || (iRight == 0))
			{
				return 0;
			}
			return ((iLeft == 1) && (iRight == 1)) ? 1 : -1;
		}
		if (pcBinary->meOperator == CT_LogicalOr)
		{
			iLeft = Evaluate(pcBinary->mpcLeft, uiWorld);
			iRight = Evaluate(pcBinary->mpcRight, uiWorld);
			if ((iLeft == 1) || (iRight == 1))
			{
				return 1;
			}
			return ((iLeft == 0) && (iRight == 0)) ? 0 : -1;
		}
	}
	if (!Match(pcCondition, NULL, &sAtom, &bNegated))
	{
		return -1;
	}
	iAtom = FindAtom(&sAtom);
	if (iAtom < 0)
	{
		return -1;
	}
	iValue = (int)((uiWorld >> iAtom) & 1);
	return bNegated ? !iValue : iValue;
}


//////////////////////////////////////////////////////////////////////////
//
// The way out of a condition, bTrue: the worlds it can't be are dropped.
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::Edge(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState)
{
	size	uiWorld;
	int		iValue;

	if (masAtoms.NumElements() == 0)
	{
		return;
	}
	for (uiWorld = 0; uiWorld < NumWorlds(); uiWorld++)
	{
		iValue = Evaluate(pcCondition, uiWorld);
		if ((iValue >= 0) && ((iValue == 1) != bTrue))
		{
			ClearWorld(GetWorld(puiState, uiWorld));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What an element writes to the kept atoms' locals: an assignment or an
// initialiser of a value works the atoms out, anything else forgets them.
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::Written(CCPPSyntax* pcElement, uint32* puiState)
{
	CFlowConditionNodes			cNodes;
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntaxUnaryExpression*	pcUnary;
	CCPPSyntaxInitDeclarator*	pcDeclarator;
	CCPPSyntax*					pcNode;
	size						i;

	if (masAtoms.NumElements() == 0)
	{
		return;
	}
	cNodes.Init(pcElement);
	for (i = 0; i < cNodes.apcNodes.NumElements(); i++)
	{
		pcNode = cNodes.apcNodes.GetPtr(i);
		if (pcNode->GetKind() == CPPS_BinaryExpression)
		{
			pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
			if (pcBinary->meOperator == CT_Assignment)
			{
				Write(CLocalFlow::NameSymbol(pcBinary->mpcLeft), pcBinary->mpcRight, puiState);
			}
			else if (IsCompoundAssignment(pcBinary->meOperator))
			{
				Write(CLocalFlow::NameSymbol(pcBinary->mpcLeft), NULL, puiState);
			}
		}
		else if (pcNode->GetKind() == CPPS_UnaryExpression)
		{
			pcUnary = (CCPPSyntaxUnaryExpression*)pcNode;
			if ((pcUnary->meOperator == CT_Increment) || (pcUnary->meOperator == CT_Decrement))
			{
				Write(CLocalFlow::NameSymbol(pcUnary->mpcOperand), NULL, puiState);
			}
		}
		else if (pcNode->GetKind() == CPPS_InitDeclarator)
		{
			pcDeclarator = (CCPPSyntaxInitDeclarator*)pcNode;
			Write(pcDeclarator->mpcSymbol, pcDeclarator->mpcInitializer, puiState);
		}
	}
	cNodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcLocal given pcValue (NULL: something not known): each atom of it
// worked out, or forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::Write(CCPPSymbol* pcLocal, CCPPSyntax* pcValue, uint32* puiState)
{
	size	i;
	int		iValue;

	if (pcLocal == NULL)
	{
		return;
	}
	for (i = 0; i < masAtoms.NumElements(); i++)
	{
		if (masAtoms.Get(i)->pcLocal != pcLocal)
		{
			continue;
		}
		iValue = pcValue ? AtomGiven(masAtoms.Get(i), pcValue) : -1;
		if (iValue < 0)
		{
			Forget(i, puiState);
		}
		else
		{
			Assign(i, iValue == 1, puiState);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An atom once its local is given pcValue: 1 true, 0 false, -1 not
// known.
//
//////////////////////////////////////////////////////////////////////////
int CFlowConditions::AtomGiven(SFlowAtom* psAtom, CCPPSyntax* pcValue)
{
	CCPPSymbol*	pcEnumerator;
	CCPPSymbol*	pcAtomEnumerator;
	int64		lliValue;
	int64		lliAtom;
	int			iKind;
	int			iAtomKind;

	iKind = ValueOf(pcValue, &lliValue, &pcEnumerator);
	if (iKind == 0)
	{
		return -1;
	}
	if (psAtom->eTest == FAT_True)
	{
		return (iKind == 1) ? (lliValue != 0) : -1;
	}
	iAtomKind = ValueOf(psAtom->pcValue, &lliAtom, &pcAtomEnumerator);
	if ((iKind == 1) && (iAtomKind == 1))
	{
		if (psAtom->eTest == FAT_Equal)
		{
			return lliValue == lliAtom;
		}
		return (psAtom->eTest == FAT_Less) ? (lliValue < lliAtom) : (lliValue > lliAtom);
	}
	if ((iKind == 2) && (iAtomKind == 2) && (psAtom->eTest == FAT_Equal))
	{
		return pcEnumerator == pcAtomEnumerator;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Atom uiAtom isn't known any more: each world joined with the one that
// differs from it only in the atom.
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::Forget(size uiAtom, uint32* puiState)
{
	uint32*	puiFalse;
	uint32*	puiTrue;
	size	uiBit;
	size	uiWorld;
	size	i;

	uiBit = (size)1 << uiAtom;
	for (uiWorld = 0; uiWorld < NumWorlds(); uiWorld++)
	{
		if (uiWorld & uiBit)
		{
			continue;
		}
		puiFalse = GetWorld(puiState, uiWorld);
		puiTrue = GetWorld(puiState, uiWorld | uiBit);
		for (i = 0; i < muiWorldWords; i++)
		{
			puiFalse[i] |= puiTrue[i];
			puiTrue[i] = puiFalse[i];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Atom uiAtom is now bValue: each world moves to the one where it is.
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::Assign(size uiAtom, bool bValue, uint32* puiState)
{
	size	uiBit;
	size	uiWorld;

	uiBit = (size)1 << uiAtom;
	for (uiWorld = 0; uiWorld < NumWorlds(); uiWorld++)
	{
		if (((uiWorld & uiBit) != 0) != bValue)
		{
			JoinWorld(GetWorld(puiState, uiWorld ^ uiBit), GetWorld(puiState, uiWorld));
			ClearWorld(GetWorld(puiState, uiWorld));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::JoinWorld(uint32* puiDest, uint32* puiSource)
{
	size	i;

	for (i = 0; i < muiWorldWords; i++)
	{
		puiDest[i] |= puiSource[i];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No path is in the world: its reach bit and every fact cleared.
//
//////////////////////////////////////////////////////////////////////////
void CFlowConditions::ClearWorld(uint32* puiWorld)
{
	memset(puiWorld, 0, muiWorldWords * sizeof(uint32));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32* CFlowConditions::GetWorld(uint32* puiState, size uiWorld)
{
	return &puiState[uiWorld * muiWorldWords];
}
