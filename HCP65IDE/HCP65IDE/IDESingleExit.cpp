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
#include "BaseLib/StringHelper.h"
#include "BaseLib/ConstructorCall.h"
#include "CppCompilerLib/CPP65Type.h"
#include "IDEText.h"
#include "IDERefactorUnit.h"
#include "IDESingleExit.h"


//One writing of the body, or the planning of it, which writes nothing.
struct SIDEExitPass
{
	SIDEExitWriting*		psWriting;
	CIDEExitText*			pcText;		//NULL while it is planned.
	bool					bResult;	//What is returned is wanted.
	int						iTest;		//IDE_EXIT_TEST_: planned, or as the plan has it.
	bool					bTested;	//Planning: something asks whether a return was made,
	CArrayIDEExitStatements	apsFlagged;	//which these are asked about.
	CArrayChars				aszStarts;	//Planning: what the result starts as before a loop or an if.
	CChars					szStarted;	//What the result is known to be where the writing has got to; empty for not known.
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExitStatement::Init(void)
{
	iKind = IDE_EXIT_PLAIN;
	uiStart = 0;
	uiEnd = 0;
	szIndent.Init();
	bOwnLine = false;
	bInBlock = false;
	bReturns = false;
	bLeaves = false;
	bInLoop = false;
	bInSwitch = false;
	uiInside = 0;
	uiInsideEnd = 0;
	uiValue = 0;
	uiValueEnd = 0;
	bEffects = false;
	szConstant.Init();
	bObject = false;
	memset(&sNegation, 0, sizeof(SIDEExitNegation));
	apsChildren.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExitStatement::Kill(void)
{
	size	i;

	for (i = 0; i < apsChildren.NumElements(); i++)
	{
		apsChildren.GetPtr(i)->Kill();
		free(apsChildren.GetPtr(i));
	}
	apsChildren.Kill();
	szConstant.Kill();
	szIndent.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExitPlan::Init(void)
{
	iTest = IDE_EXIT_TEST_NONE;
	szStart.Init();
	bStarts = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEExitPlan::Kill(void)
{
	szStart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is written is a number: "12", "-1", "0x40".
//
//////////////////////////////////////////////////////////////////////////
bool IsIDENumberText(const char* szText)
{
	size	i;

	i = (szText[0] == '-') ? 1 : 0;
	if ((szText[i] < '0') || (szText[i] > '9'))
	{
		return false;
	}
	for (; szText[i] != '\0'; i++)
	{
		if (!IsAsciiNameCharacter(szText[i]) && (szText[i] != '.'))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is written is the same wherever it is worked out, by its
// look: a number, true, false, NULL, nullptr, a character, a string, or a
// name in capitals (a #define or an enumerator).
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEConstantText(const char* szText)
{
	size	uiLength;
	size	uiEnd;
	size	i;

	if (IsIDENumberText(szText) || (StringCompare(szText, "true") == 0) || (StringCompare(szText, "false") == 0) || (StringCompare(szText, "nullptr") == 0))
	{
		return true;
	}
	uiLength = strlen(szText);
	if ((szText[0] == '"') || (szText[0] == '\''))
	{
		uiEnd = 0;
		return (SkipSourceNonCode(szText, uiLength, &uiEnd) != SOURCE_SKIPPED_NOTHING) && (uiEnd == uiLength);
	}
	for (i = 0; i < uiLength; i++)
	{
		if (!(((szText[i] >= 'A') && (szText[i] <= 'Z')) || (szText[i] == '_') || ((i > 0) && (szText[i] >= '0') && (szText[i] <= '9'))))
		{
			return false;
		}
	}
	return uiLength > 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::Init(void)
{
	mapsStatements.Init();
	muiStart = 0;
	muiEnd = 0;
	muiReturns = 0;
	muiFirstReturn = 0;
	mszWhyNot.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::Kill(void)
{
	size	i;

	for (i = 0; i < mapsStatements.NumElements(); i++)
	{
		mapsStatements.GetPtr(i)->Kill();
		free(mapsStatements.GetPtr(i));
	}
	mapsStatements.Kill();
	mszWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function's body read, from its statement uiFirst on (those before are
// declarations written elsewhere).  A return of a lambda's, or of a
// function of a class declared in it, isn't one of its own.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::Read(CIDERefactorUnit* pcUnit, CCPPSyntaxCompoundStatement* pcBody, size uiFirst, const char* szText)
{
	SIDEExitStatement*	psStatement;
	SCPPSyntaxRange		sRange;
	size				uiStart;
	size				uiEnd;
	size				uiAt;
	size				i;

	if (!pcUnit->GetTokensOffsets(szText, pcBody->miFirstToken, pcBody->miFirstToken, &uiStart, &muiStart) || !pcUnit->GetTokensOffsets(szText, pcBody->miLastToken, pcBody->miLastToken, &muiEnd, &uiEnd))
	{
		mszWhyNot.Set("a macro makes its body");
		return;
	}
	muiFirstReturn = muiEnd;
	if ((uiFirst > 0) && pcUnit->GetRange(pcBody->macpStatements.GetPtr(uiFirst - 1), &sRange))
	{
		muiStart = FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn);
	}
	for (i = uiFirst; i < pcBody->macpStatements.NumElements(); i++)
	{
		psStatement = ReadStatement(pcUnit, pcBody->macpStatements.GetPtr(i), szText, true, false, false);
		if (psStatement)
		{
			mapsStatements.Add(psStatement);
		}
	}

	//A part an #if leaves out isn't in the syntax: a return there would stay one.
	for (uiAt = muiStart; mszWhyNot.Empty() && (uiAt < muiEnd); uiAt = FindIDENextLine(szText, uiAt))
	{
		uiStart = SkipIDEWhiteSpace(szText, uiAt);
		if ((uiStart < muiEnd) && (szText[uiStart] == '#') && ((strncmp(&szText[uiStart], "#if", 3) == 0) || (strncmp(&szText[uiStart], "#el", 3) == 0)))
		{
			mszWhyNot.Set("its body has an #if");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A statement, and those in it.  NULL, with why in mszWhyNot, if where it
// is written can't be read.
//
//////////////////////////////////////////////////////////////////////////
SIDEExitStatement* CIDESingleExit::ReadStatement(CIDERefactorUnit* pcUnit, CCPPSyntax* pcStatement, const char* szText, bool bInBlock, bool bInLoop, bool bInSwitch)
{
	CArrayTemplatePtr<CCPPSyntax>	apcInside;
	CCPPSyntaxTryStatement*			pcTry;
	SIDEExitStatement*				psStatement;
	SIDEExitStatement*				psChild;
	CIDEEffectFinder				cEffects;
	SCPPSyntaxRange					sRange;
	CCPPSyntax*						pcCondition;
	ECPPSyntax						eKind;
	size							uiLine;
	size							uiAt;
	size							i;
	bool							bRead;

	eKind = pcStatement->GetKind();
	psStatement = NewMalloc<SIDEExitStatement>();
	psStatement->Init();
	psStatement->bInBlock = bInBlock;
	psStatement->bInLoop = bInLoop;
	psStatement->bInSwitch = bInSwitch;
	bRead = (pcUnit->GetRange(pcStatement, &sRange) || pcUnit->GetEnclosedRange(pcStatement, &sRange));
	if (bRead)
	{
		FindIDERangeOffsets(szText, &sRange, &psStatement->uiStart, &psStatement->uiEnd);
		uiLine = FindIDETextOffset(szText, sRange.iLine, 0);
		uiAt = SkipIDEWhiteSpace(szText, uiLine);
		uiAt = (uiAt > psStatement->uiStart) ? psStatement->uiStart : uiAt;
		psStatement->bOwnLine = (uiAt == psStatement->uiStart);
		psStatement->szIndent.AppendSubString(szText, uiLine, uiAt);
	}

	//What is in it.
	apcInside.Init();
	pcCondition = NULL;
	if (eKind == CPPS_ReturnStatement)
	{
		psStatement->iKind = IDE_EXIT_RETURN;
		psStatement->bReturns = true;
		psStatement->bLeaves = true;
		muiReturns++;
		if (!bRead || !pcUnit->GetRange(pcStatement, &sRange) || (strncmp(&szText[psStatement->uiStart], "return", 6) != 0))
		{
			ReadReturnMacro(pcUnit, pcStatement, szText);
		}
		else
		{
			muiFirstReturn = (psStatement->uiStart < muiFirstReturn) ? psStatement->uiStart : muiFirstReturn;
			ReadReturn(pcUnit, (CCPPSyntaxReturnStatement*)pcStatement, szText, psStatement);
		}
	}
	else if (eKind == CPPS_CompoundStatement)
	{
		psStatement->iKind = IDE_EXIT_BLOCK;
		bRead = bRead && pcUnit->GetTokensOffsets(szText, pcStatement->miFirstToken, pcStatement->miFirstToken, &uiAt, &psStatement->uiInside) &&
				pcUnit->GetTokensOffsets(szText, pcStatement->miLastToken, pcStatement->miLastToken, &psStatement->uiInsideEnd, &uiAt);
		for (i = 0; i < ((CCPPSyntaxCompoundStatement*)pcStatement)->macpStatements.NumElements(); i++)
		{
			apcInside.Add(((CCPPSyntaxCompoundStatement*)pcStatement)->macpStatements.GetPtr(i));
		}
	}
	else if (eKind == CPPS_IfStatement)
	{
		psStatement->iKind = IDE_EXIT_IF;
		pcCondition = ((CCPPSyntaxIfStatement*)pcStatement)->mpcCondition;
		apcInside.Add(((CCPPSyntaxIfStatement*)pcStatement)->mpcThen);
		if (((CCPPSyntaxIfStatement*)pcStatement)->mpcElse)
		{
			apcInside.Add(((CCPPSyntaxIfStatement*)pcStatement)->mpcElse);
		}
	}
	else if ((eKind == CPPS_WhileStatement) || (eKind == CPPS_DoStatement) || (eKind == CPPS_ForStatement) || (eKind == CPPS_RangeForStatement))
	{
		psStatement->iKind = IDE_EXIT_LOOP;
		apcInside.Add((eKind == CPPS_WhileStatement) ? ((CCPPSyntaxWhileStatement*)pcStatement)->mpcBody : ((eKind == CPPS_DoStatement) ? ((CCPPSyntaxDoStatement*)pcStatement)->mpcBody :
					  ((eKind == CPPS_ForStatement) ? ((CCPPSyntaxForStatement*)pcStatement)->mpcBody : ((CCPPSyntaxRangeForStatement*)pcStatement)->mpcBody)));
	}
	else if (eKind == CPPS_SwitchStatement)
	{
		psStatement->iKind = IDE_EXIT_SWITCH;
		apcInside.Add(((CCPPSyntaxSwitchStatement*)pcStatement)->mpcBody);
	}
	else if (eKind == CPPS_CaseStatement)
	{
		psStatement->iKind = IDE_EXIT_CASE;
		apcInside.Add(((CCPPSyntaxCaseStatement*)pcStatement)->mpcStatement);
	}
	else if (eKind == CPPS_AttributedStatement)
	{
		apcInside.Add(((CCPPSyntaxAttributedStatement*)pcStatement)->mpcStatement);
	}
	else if (eKind == CPPS_TryStatement)
	{
		pcTry = (CCPPSyntaxTryStatement*)pcStatement;
		apcInside.Add(pcTry->mpcBlock);
		for (i = 0; i < pcTry->macpHandlers.NumElements(); i++)
		{
			apcInside.Add(((CCPPSyntaxCatchHandler*)pcTry->macpHandlers.GetPtr(i))->mpcBlock);
		}
	}
	else
	{
		psStatement->bLeaves = CIDEExitFinder::EndsLeaving(pcStatement);
	}
	if (pcCondition)
	{
		if (pcUnit->GetRange(pcCondition, &sRange) || pcUnit->GetEnclosedRange(pcCondition, &sRange))
		{
			FindIDERangeOffsets(szText, &sRange, &psStatement->uiValue, &psStatement->uiValueEnd);
		}
		cEffects.mbEffects = false;
		cEffects.Look(pcCondition);
		psStatement->bEffects = cEffects.mbEffects;
		ReadNegation(pcUnit, pcCondition, szText, &psStatement->sNegation);
	}

	uiAt = 0;
	for (i = 0; i < apcInside.NumElements(); i++)
	{
		if (!apcInside.GetPtr(i))
		{
			continue;
		}
		psChild = ReadStatement(pcUnit, apcInside.GetPtr(i), szText, (psStatement->iKind == IDE_EXIT_BLOCK) || (psStatement->iKind == IDE_EXIT_CASE), bInLoop || (psStatement->iKind == IDE_EXIT_LOOP),
								bInSwitch || (psStatement->iKind == IDE_EXIT_SWITCH));
		if (!psChild)
		{
			continue;
		}
		psStatement->bReturns = psStatement->bReturns || psChild->bReturns;
		psStatement->bLeaves = (psStatement->iKind == IDE_EXIT_BLOCK) ? (psStatement->bLeaves || psChild->bLeaves) :
							   ((psStatement->iKind == IDE_EXIT_IF) ? (psChild->bLeaves && ((i == 0) ? (apcInside.NumElements() == 2) : psStatement->bLeaves)) : false);
		if (mszWhyNot.Empty() && psChild->bReturns && ((psStatement->iKind == IDE_EXIT_PLAIN) || (psChild->uiStart < uiAt)))
		{
			mszWhyNot.Set((eKind == CPPS_TryStatement) ? "one of its returns is in a try" : "one of its returns can't be read");
		}
		if (mszWhyNot.Empty() && psChild->bReturns && !psChild->bInBlock && (bInLoop || bInSwitch || (psStatement->iKind == IDE_EXIT_LOOP)) && ((psChild->iKind == IDE_EXIT_LOOP) || (psChild->iKind == IDE_EXIT_SWITCH)))
		{
			mszWhyNot.Set("one of its returns is in a loop in another without braces between them");
		}
		uiAt = psChild->uiEnd;
		psStatement->apsChildren.Add(psChild);
	}
	apcInside.Kill();
	if (!bRead)
	{
		if (mszWhyNot.Empty())
		{
			mszWhyNot.Set("a macro makes one of its statements");
		}
		psStatement->Kill();
		free(psStatement);
		return NULL;
	}
	return psStatement;
}


//////////////////////////////////////////////////////////////////////////
//
// What a return returns, and what is known of it.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::ReadReturn(CIDERefactorUnit* pcUnit, CCPPSyntaxReturnStatement* pcReturn, const char* szText, SIDEExitStatement* psDest)
{
	CIDEEffectFinder	cEffects;
	SCPPSyntaxRange		sRange;
	CCPPSyntax*			pcValue;
	CChars				szValue;

	if (!pcReturn->mpcValue)
	{
		return;
	}
	if (!pcUnit->GetRange(pcReturn->mpcValue, &sRange) && !pcUnit->GetEnclosedRange(pcReturn->mpcValue, &sRange))
	{
		mszWhyNot.Set("a macro makes what one of its returns returns");
		return;
	}
	FindIDERangeOffsets(szText, &sRange, &psDest->uiValue, &psDest->uiValueEnd);
	cEffects.mbEffects = false;
	cEffects.Look(pcReturn->mpcValue);
	psDest->bEffects = cEffects.mbEffects;
	szValue.Init();
	szValue.AppendSubString(szText, psDest->uiValue, psDest->uiValueEnd);
	if (IsIDEConstantText(szValue.Text()))
	{
		psDest->szConstant.Set(szValue);
	}
	szValue.Kill();
	pcValue = pcReturn->mpcValue->WithoutParentheses();
	psDest->bObject = (pcValue->GetKind() == CPPS_ThisExpression) || (pcValue->GetKind() == CPPS_NewExpression) ||
					  ((pcValue->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcValue)->meOperator == CT_BitwiseAnd));
	ReadNegation(pcUnit, pcReturn->mpcValue, szText, &psDest->sNegation);
}


//////////////////////////////////////////////////////////////////////////
//
// How an expression is written negated.  == and != are swapped for numbers
// and pointers; < and the like for all but floating point, as neither is
// true of a NaN.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::ReadNegation(CIDERefactorUnit* pcUnit, CCPPSyntax* pcExpression, const char* szText, SIDEExitNegation* psDest)
{
	static const ECppTokens		aeOperators[] = { CT_EqualTo, CT_NotEqualTo, CT_LessThan, CT_GreaterThanEqualTo, CT_GreaterThan, CT_LessThanEqualTo };
	static const char*			aszOperators[] = { "==", "!=", "<", ">=", ">", "<=" };
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntax*					pcNode;
	SCPP65Type*					psLeft;
	SCPP65Type*					psRight;
	SCPP65Type*					psType;
	SCPPSyntaxRange				sRange;
	CChars						szType;
	size						i;

	if (!pcUnit->IsExpression(pcExpression) || (!pcUnit->GetRange(pcExpression, &sRange) && !pcUnit->GetEnclosedRange(pcExpression, &sRange)))
	{
		return;
	}
	FindIDERangeOffsets(szText, &sRange, &psDest->uiStart, &psDest->uiEnd);
	psDest->iKind = IDE_NEGATE_WHOLE;
	pcNode = pcExpression->WithoutParentheses();
	if ((pcNode->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcNode)->meOperator == CT_LogicalNot) && ((CCPPSyntaxUnaryExpression*)pcNode)->mpcOperand)
	{
		pcNode = ((CCPPSyntaxUnaryExpression*)pcNode)->mpcOperand->WithoutParentheses();
		if (pcUnit->GetRange(pcNode, &sRange) || pcUnit->GetEnclosedRange(pcNode, &sRange))
		{
			FindIDERangeOffsets(szText, &sRange, &psDest->uiStart, &psDest->uiEnd);
			psDest->iKind = IDE_NEGATE_STRIP;
			psType = pcUnit->IsChecked() ? pcUnit->GetPass()->GetType(pcNode) : NULL;
			if (psType)
			{
				szType.Init();
				pcUnit->GetPass()->AppendType(psType->WithoutReference()->Unqualified(), &szType);
				psDest->bBool = szType.Equals("bool");
				szType.Kill();
			}
		}
	}
	else if ((pcNode->GetKind() == CPPS_BinaryExpression) && pcUnit->IsChecked())
	{
		pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
		psLeft = pcUnit->GetPass()->GetType(pcBinary->mpcLeft);
		psRight = pcUnit->GetPass()->GetType(pcBinary->mpcRight);
		psLeft = psLeft ? psLeft->WithoutReference()->Unqualified() : NULL;
		psRight = psRight ? psRight->WithoutReference()->Unqualified() : NULL;
		for (i = 0; psLeft && psRight && psLeft->IsScalar() && psRight->IsScalar() && (i < sizeof(aeOperators) / sizeof(ECppTokens)); i++)
		{
			if ((pcBinary->meOperator == aeOperators[i]) && ((i < 2) || (!psLeft->IsFloat() && !psRight->IsFloat())) && pcUnit->GetRange(pcNode, &sRange) &&
				pcUnit->IsToken(pcBinary->mpcLeft->miLastToken + 1, aszOperators[i]) &&
				pcUnit->GetTokensOffsets(szText, pcBinary->mpcLeft->miLastToken + 1, pcBinary->mpcLeft->miLastToken + 1, &psDest->uiOperator, &psDest->uiOperatorEnd))
			{
				FindIDERangeOffsets(szText, &sRange, &psDest->uiStart, &psDest->uiEnd);
				psDest->iKind = IDE_NEGATE_FLIP;
				psDest->szOperator = aszOperators[i ^ 1];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A return isn't written in the file: a macro makes it, whose name is what
// stands in the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::ReadReturnMacro(CIDERefactorUnit* pcUnit, CCPPSyntax* pcReturn, const char* szText)
{
	int32	iLine;
	int32	iColumn;
	int32	iBy;
	size	uiAt;

	if (!mszWhyNot.Empty())
	{
		return;
	}
	mszWhyNot.Set("a macro makes one of its returns");
	if (pcUnit->IsTokenFrom(pcReturn->miFirstToken, 0, 0, 0x7fffffff, 0, &iLine, &iColumn, &iBy) && (iBy != -1))
	{
		uiAt = FindIDETextOffset(szText, iLine, iColumn);
		muiFirstReturn = (uiAt < muiFirstReturn) ? uiAt : muiFirstReturn;
		mszWhyNot.Append(" (");
		mszWhyNot.AppendSubString(szText, uiAt, FindIDENameEnd(szText, uiAt));
		mszWhyNot.Append(')');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it returns anywhere but once, at its end.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESingleExit::IsEarly(void)
{
	SIDEExitStatement*	psLast;

	psLast = (mapsStatements.NumElements() > 0) ? mapsStatements.GetPtr(mapsStatements.NumElements() - 1) : NULL;
	return (muiReturns > 1) || ((muiReturns == 1) && !(psLast && (psLast->iKind == IDE_EXIT_RETURN)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is after it is never reached with its returns kept.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESingleExit::IsLeaving(void)
{
	size	i;

	for (i = 0; i < mapsStatements.NumElements(); i++)
	{
		if (mapsStatements.GetPtr(i)->bLeaves)
		{
			return true;
		}
	}
	return false;
}


static bool HasIDEReturnInLoop(CArrayIDEExitStatements* papsStatements, bool bSwitches)
{
	SIDEExitStatement*	psStatement;
	size				i;

	for (i = 0; i < papsStatements->NumElements(); i++)
	{
		psStatement = papsStatements->GetPtr(i);
		if (psStatement->bReturns && (((psStatement->iKind == IDE_EXIT_RETURN) && (psStatement->bInLoop || (bSwitches && psStatement->bInSwitch))) || HasIDEReturnInLoop(&psStatement->apsChildren, bSwitches)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of its returns is in a loop of its own (or, asked for, a
// switch): a continue (or a break) there would be of that one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESingleExit::IsReturnInLoop(bool bSwitches)
{
	return HasIDEReturnInLoop(&mapsStatements, bSwitches);
}


static bool AreIDEReturnsNegatable(CArrayIDEExitStatements* papsStatements)
{
	SIDEExitStatement*	psStatement;
	size				i;

	for (i = 0; i < papsStatements->NumElements(); i++)
	{
		psStatement = papsStatements->GetPtr(i);
		if ((psStatement->iKind == IDE_EXIT_RETURN) ? (psStatement->sNegation.iKind == IDE_NEGATE_NONE) : !AreIDEReturnsNegatable(&psStatement->apsChildren))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each of its returns returns something that can be written
// negated.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESingleExit::IsNegatable(void)
{
	return AreIDEReturnsNegatable(&mapsStatements);
}


static size CountIDEReturnsOf(CArrayIDEExitStatements* papsStatements, const char* szConstant)
{
	SIDEExitStatement*	psStatement;
	size				uiCount;
	size				i;

	uiCount = 0;
	for (i = 0; i < papsStatements->NumElements(); i++)
	{
		psStatement = papsStatements->GetPtr(i);
		uiCount += (psStatement->iKind == IDE_EXIT_RETURN) ? (psStatement->szConstant.Equals(szConstant) ? 1 : 0) : CountIDEReturnsOf(&psStatement->apsChildren, szConstant);
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// How many times a branch run where it returns bBranch would be written
// (IDE_RETURNS_BRANCH): once for each return that gives it, and once for a
// last return whose value isn't known.  0 if it can't be: a return before
// the last gives something else, or the last is part of another statement.
//
//////////////////////////////////////////////////////////////////////////
size CIDESingleExit::NumBranches(bool bBranch)
{
	SIDEExitStatement*	psLast;
	size				uiGiving;

	psLast = (mapsStatements.NumElements() > 0) ? mapsStatements.GetPtr(mapsStatements.NumElements() - 1) : NULL;
	if (!psLast || (psLast->iKind != IDE_EXIT_RETURN) || (psLast->uiValueEnd == psLast->uiValue))
	{
		return 0;
	}
	uiGiving = CountIDEReturnsOf(&mapsStatements, bBranch ? "true" : "false");
	if (psLast->szConstant.Equals(bBranch ? "true" : "false"))
	{
		return (uiGiving == muiReturns) ? uiGiving : 0;
	}
	if (uiGiving + 1 != muiReturns)
	{
		return 0;
	}
	if (psLast->szConstant.Equals(bBranch ? "false" : "true"))
	{
		return uiGiving;
	}
	return (bBranch || (psLast->sNegation.iKind != IDE_NEGATE_NONE)) ? uiGiving + 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether none of the returns that are asked about gives a number, so it can
// be what the result starts as.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESingleExit::IsNumberStart(SIDEExitPass* psPass, const char* szNumber)
{
	size	i;

	for (i = 0; i < psPass->apsFlagged.NumElements(); i++)
	{
		if (!IsIDENumberText(psPass->apsFlagged.GetPtr(i)->szConstant.Text()) || psPass->apsFlagged.GetPtr(i)->szConstant.Equals(szNumber))
		{
			return false;
		}
	}
	return IsIDENumberText(szNumber);
}


//////////////////////////////////////////////////////////////////////////
//
// What one exit needs: whether anything after a return has to be asked
// about, and what is asked.  bResult: what it returns is wanted, of type
// szType.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::Plan(bool bResult, const char* szType, SIDEExitPlan* psDest)
{
	SIDEExitPass		sPass;
	SIDEExitWriting		sWriting;
	SIDEExitStatement*	psReturn;
	CChars				szWritten;
	size				uiLength;
	size				i;
	bool				bTrue;
	bool				bFalse;
	bool				bObjects;

	memset(&sWriting, 0, sizeof(SIDEExitWriting));
	sWriting.iReturns = IDE_RETURNS_RESULT;
	sWriting.psPlan = psDest;
	sPass.psWriting = &sWriting;
	sPass.pcText = NULL;
	sPass.bResult = bResult;
	sPass.iTest = IDE_EXIT_TEST_NONE;
	sPass.bTested = false;
	sPass.apsFlagged.Init();
	sPass.aszStarts.Init();
	sPass.szStarted.Init();
	szWritten.Init();
	Write(&sWriting, NULL, &szWritten, &sPass);
	szWritten.Kill();

	if (sPass.bTested)
	{
		bTrue = true;
		bFalse = true;
		bObjects = true;
		for (i = 0; i < sPass.apsFlagged.NumElements(); i++)
		{
			psReturn = sPass.apsFlagged.GetPtr(i);
			bTrue = bTrue && psReturn->szConstant.Equals("true");
			bFalse = bFalse && psReturn->szConstant.Equals("false");
			bObjects = bObjects && psReturn->bObject;
		}
		uiLength = strlen(szType);
		psDest->iTest = IDE_EXIT_TEST_FLAG;
		if (bResult && (bTrue || bFalse) && (StringCompare(szType, "bool") == 0))
		{
			psDest->iTest = bTrue ? IDE_EXIT_TEST_TRUE : IDE_EXIT_TEST_FALSE;
			psDest->szStart.Set(bTrue ? "false" : "true");
		}
		else if (bResult && bObjects && (uiLength > 0) && (szType[uiLength - 1] == '*'))
		{
			psDest->iTest = IDE_EXIT_TEST_POINTER;
			psDest->szStart.Set(((sPass.aszStarts.NumElements() > 0) && sPass.aszStarts.Get(0)->Equals("nullptr")) ? "nullptr" : "NULL");
		}
		else if (bResult && (uiLength > 0) && (szType[uiLength - 1] != '*'))
		{
			if ((sPass.aszStarts.NumElements() > 0) && IsNumberStart(&sPass, sPass.aszStarts.GetText(0)))
			{
				psDest->iTest = IDE_EXIT_TEST_NUMBER;
				psDest->szStart.Set(sPass.aszStarts.GetText(0));
			}
			else if (IsNumberStart(&sPass, "0"))
			{
				psDest->iTest = IDE_EXIT_TEST_NUMBER;
				psDest->szStart.Set("0");
			}
		}
		for (i = 0; i < sPass.aszStarts.NumElements(); i++)
		{
			if (!sPass.aszStarts.Get(i)->Equals(psDest->szStart))
			{
				//It would start as something else in one place, which would answer for it.
				psDest->iTest = IDE_EXIT_TEST_FLAG;
			}
		}
		if (psDest->iTest == IDE_EXIT_TEST_FLAG)
		{
			psDest->szStart.Clear();
		}
	}
	psDest->bStarts = (sPass.aszStarts.NumElements() > 0) || !psDest->szStart.Empty();
	sPass.szStarted.Kill();
	sPass.aszStarts.Kill();
	sPass.apsFlagged.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The body written, a line for each of its lines, as psWriting has its
// returns.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::Write(SIDEExitWriting* psWriting, CIDEExitText* pcText, CChars* pszDest)
{
	SIDEExitPass	sPass;
	CChars			szBody;

	sPass.psWriting = psWriting;
	sPass.pcText = pcText;
	sPass.bResult = psWriting->szResult && (psWriting->szResult[0] != '\0');
	sPass.iTest = psWriting->psPlan ? psWriting->psPlan->iTest : IDE_EXIT_TEST_NONE;
	sPass.bTested = false;
	sPass.apsFlagged.Init();
	sPass.aszStarts.Init();
	sPass.szStarted.Init();
	if ((psWriting->iReturns == IDE_RETURNS_RESULT) && (sPass.iTest == IDE_EXIT_TEST_FLAG))
	{
		pszDest->Append(psWriting->szFlag)->Append(" = false;\n");
	}
	else if ((psWriting->iReturns == IDE_RETURNS_RESULT) && !psWriting->psPlan->szStart.Empty())
	{
		pszDest->Append(psWriting->szResult)->Append(" = ")->Append(psWriting->psPlan->szStart)->Append(";\n");
		sPass.szStarted.Set(psWriting->psPlan->szStart);
	}
	szBody.Init();
	Write(psWriting, pcText, &szBody, &sPass);
	pszDest->Append(szBody);
	szBody.Kill();
	sPass.szStarted.Kill();
	sPass.aszStarts.Kill();
	sPass.apsFlagged.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::Write(SIDEExitWriting* psWriting, CIDEExitText* pcText, CChars* pszDest, SIDEExitPass* psPass)
{
	CArrayIDEExitItems	asItems;
	SIDEExitItem		sItem;
	CChars				szText;
	size				i;

	if ((psWriting->iReturns == IDE_RETURNS_KEPT) && (mapsStatements.NumElements() > 0))
	{
		//As it is written, whatever makes its statements.
		szText.Init();
		AppendText(psPass, muiStart, muiEnd, &szText);
		szText.StripWhitespace(true);
		AppendIndented(szText.Text(), mapsStatements.GetPtr(0)->szIndent.Text(), 0, pszDest);
		szText.Kill();
		return;
	}
	asItems.Init();
	sItem.uiLead = muiStart;
	for (i = 0; i < mapsStatements.NumElements(); i++)
	{
		sItem.psStatement = mapsStatements.GetPtr(i);
		sItem.uiLeadEnd = sItem.psStatement->uiStart;
		asItems.Add(&sItem);
		sItem.uiLead = sItem.psStatement->uiEnd;
	}
	sItem.psStatement = NULL;
	sItem.uiLeadEnd = muiEnd;
	asItems.Add(&sItem);
	WriteItems(psPass, &asItems, 0, 0, false, pszDest);
	asItems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A branch's statements: those in its braces, or itself if it has none.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AddItems(SIDEExitStatement* psStatement, CArrayIDEExitItems* pasDest)
{
	SIDEExitItem	sItem;
	size			i;

	if (psStatement->iKind != IDE_EXIT_BLOCK)
	{
		sItem.psStatement = psStatement;
		sItem.uiLead = psStatement->uiStart;
		sItem.uiLeadEnd = psStatement->uiStart;
		pasDest->Add(&sItem);
		return;
	}
	sItem.uiLead = psStatement->uiInside;
	for (i = 0; i < psStatement->apsChildren.NumElements(); i++)
	{
		sItem.psStatement = psStatement->apsChildren.GetPtr(i);
		sItem.uiLeadEnd = sItem.psStatement->uiStart;
		pasDest->Add(&sItem);
		sItem.uiLead = sItem.psStatement->uiEnd;
	}
	sItem.psStatement = NULL;
	sItem.uiLeadEnd = psStatement->uiInsideEnd;
	pasDest->Add(&sItem);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there are statements from uiFrom on that have to be kept from being
// run once a return is made.  A last return whose value isn't wanted isn't
// one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESingleExit::HasMore(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiFrom, bool bOnward)
{
	SIDEExitStatement*	psStatement;
	size				i;

	for (i = uiFrom; i < pasItems->NumElements(); i++)
	{
		psStatement = pasItems->Get(i)->psStatement;
		if (psStatement)
		{
			return bOnward || psPass->bResult || (psStatement->iKind != IDE_EXIT_RETURN) || psStatement->bEffects;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The return that is all there is from uiFrom on, if it returns a constant
// the result can start as instead.  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
SIDEExitStatement* CIDESingleExit::FindConstantEnd(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiFrom, bool bOnward)
{
	SIDEExitStatement*	psStatement;
	size				i;

	for (i = uiFrom; !bOnward && psPass->bResult && (i < pasItems->NumElements()); i++)
	{
		psStatement = pasItems->Get(i)->psStatement;
		if (psStatement)
		{
			return ((psStatement->iKind == IDE_EXIT_RETURN) && !psStatement->szConstant.Empty()) ? psStatement : NULL;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Statements written in order.  bOnward: something after them isn't to be
// run once one of them has returned.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::WriteItems(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiFrom, int iDepth, bool bOnward, CChars* pszDest)
{
	SIDEExitStatement*	psStatement;
	size				i;

	for (i = uiFrom; i < pasItems->NumElements(); i++)
	{
		psStatement = pasItems->Get(i)->psStatement;
		if (!psStatement)
		{
			AppendLead(psPass, pasItems->Get(i), iDepth, pszDest);
		}
		else if (!psStatement->bReturns || (psPass->psWriting->iReturns != IDE_RETURNS_RESULT))
		{
			WriteAsIs(psPass, pasItems, i, iDepth, pszDest);
		}
		else if (psStatement->iKind == IDE_EXIT_RETURN)
		{
			WriteReturn(psPass, pasItems, i, iDepth, bOnward, pszDest);
			return;
		}
		else if (psStatement->iKind == IDE_EXIT_IF)
		{
			WriteIf(psPass, pasItems, i, iDepth, bOnward, pszDest);
			return;
		}
		else
		{
			WriteRegion(psPass, pasItems, i, iDepth, bOnward, pszDest);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A statement written with its returns where they are.  The body's last, a
// return, is left out where what it does is what comes after anyway.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::WriteAsIs(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiAt, int iDepth, CChars* pszDest)
{
	SIDEExitStatement*	psStatement;
	SIDEExitWriting*	psWriting;
	SIDEExitItem		sLead;
	CChars				szText;
	CChars				szBranch;
	CChars				szNewLine;
	bool				bLast;

	psStatement = pasItems->Get(uiAt)->psStatement;
	psWriting = psPass->psWriting;
	bLast = (psStatement->iKind == IDE_EXIT_RETURN) && (uiAt + 2 == pasItems->NumElements());
	szText.Init();
	if (bLast && (psWriting->iReturns == IDE_RETURNS_ENDED))
	{
		if (psStatement->bEffects)
		{
			AppendText(psPass, psStatement->uiValue, psStatement->uiValueEnd, &szText);
			szText.Append(';');
		}
	}
	else if (bLast && (psWriting->iReturns == IDE_RETURNS_BRANCH) && !psStatement->szConstant.Equals(psWriting->bBranch ? "true" : "false"))
	{
		if (psStatement->szConstant.Empty() || !(psStatement->szConstant.Equals("true") || psStatement->szConstant.Equals("false")))
		{
			szText.Append("if (");
			if (psWriting->bBranch)
			{
				AppendText(psPass, psStatement->uiValue, psStatement->uiValueEnd, &szText);
			}
			else
			{
				AppendNegated(psPass, &psStatement->sNegation, &szText);
			}
			szBranch.Init(psWriting->szBranch);
			szNewLine.Init("\n");
			szNewLine.Append(psStatement->szIndent)->Append('\t');
			szBranch.Replace("\n", szNewLine.Text());
			szText.Append(")\n")->Append(psStatement->szIndent)->Append('{')->Append(szNewLine)->Append(szBranch);
			szNewLine.Kill();
			szBranch.Kill();
			szText.Append('\n')->Append(psStatement->szIndent)->Append('}');
		}
	}
	else
	{
		AppendStatementText(psPass, psStatement, false, &szText);
	}
	sLead = *pasItems->Get(uiAt);
	if (szText.Equals(";") && (sLead.uiLead == sLead.uiLeadEnd))
	{
		//After a macro that made a statement: it stays on its line.
		if (!pszDest->Empty())
		{
			pszDest->SetLength(pszDest->Length() - 1);
			pszDest->Append(";\n");
		}
		szText.Kill();
		return;
	}
	if (szText.Empty())
	{
		sLead.psStatement = NULL;
	}
	AppendLead(psPass, &sLead, iDepth, pszDest);
	if (!szText.Empty())
	{
		AppendIndented(szText.Text(), psStatement->szIndent.Text(), iDepth, pszDest);
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A return that isn't in a loop: the result set, and nothing after it
// written.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::WriteReturn(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiAt, int iDepth, bool bOnward, CChars* pszDest)
{
	SIDEExitStatement*	psReturn;
	SIDEExitItem		sLead;
	CArrayChars			aszLines;
	CChars				szAfter;
	size				uiLine;
	size				i;

	psReturn = pasItems->Get(uiAt)->psStatement;
	aszLines.Init();
	AppendReturnLines(psPass, psReturn, false, bOnward, &aszLines);
	sLead = *pasItems->Get(uiAt);
	if (aszLines.NumElements() == 0)
	{
		sLead.psStatement = NULL;
	}
	AppendLead(psPass, &sLead, iDepth, pszDest);
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		AppendIndented(aszLines.GetText(i), psReturn->szIndent.Text(), iDepth, pszDest);
	}
	if (uiAt + 1 < pasItems->NumElements())
	{
		//A comment after it on its line.
		szAfter.Init();
		AppendText(psPass, pasItems->Get(uiAt + 1)->uiLead, pasItems->Get(uiAt + 1)->uiLeadEnd, &szAfter);
		uiLine = szAfter.Find('\n');
		szAfter.SetLength((uiLine < szAfter.Length()) ? uiLine : szAfter.Length());
		AppendAfterLine(szAfter.Text(), iDepth, pszDest);
		szAfter.Kill();
	}
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An if with a return in it, and what is after it.  Where one of its ways
// always leaves, what is after goes in the other; where both do, it is never
// reached.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::WriteIf(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiAt, int iDepth, bool bOnward, CChars* pszDest)
{
	SIDEExitStatement*	psIf;
	SIDEExitStatement*	psThen;
	SIDEExitStatement*	psElse;
	SIDEExitStatement*	psEnd;
	CArrayIDEExitItems	asThen;
	CArrayIDEExitItems	asElse;
	CChars				szThen;
	CChars				szElse;
	CChars				szStarted;
	size				uiFrom;
	size				i;
	bool				bMore;

	psIf = pasItems->Get(uiAt)->psStatement;
	psThen = psIf->apsChildren.GetPtr(0);
	psElse = (psIf->apsChildren.NumElements() > 1) ? psIf->apsChildren.GetPtr(1) : NULL;
	asThen.Init();
	asElse.Init();
	AddItems(psThen, &asThen);
	if (psElse)
	{
		AddItems(psElse, &asElse);
	}
	bMore = HasMore(psPass, pasItems, uiAt + 1, bOnward);
	if (bMore && (psThen->bLeaves || (psElse && psElse->bLeaves)))
	{
		for (i = uiAt + 1; !(psElse && psThen->bLeaves && psElse->bLeaves) && (i < pasItems->NumElements()); i++)
		{
			(psThen->bLeaves ? &asElse : &asThen)->Add(pasItems->Get(i));
		}
		bMore = false;
	}
	uiFrom = pszDest->Length();
	AppendLead(psPass, pasItems->Get(uiAt), iDepth, pszDest);
	psEnd = bMore ? FindConstantEnd(psPass, pasItems, uiAt + 1, bOnward) : NULL;
	if (psEnd)
	{
		AppendStart(psPass, psEnd, pasItems, uiAt, iDepth, uiFrom, pszDest);
		bMore = false;
	}

	szStarted.Init(psPass->szStarted);
	szThen.Init();
	WriteItems(psPass, &asThen, 0, iDepth + 1, bOnward || bMore, &szThen);
	psPass->szStarted.Set(szStarted);
	szElse.Init();
	WriteItems(psPass, &asElse, 0, iDepth + 1, bOnward || bMore, &szElse);
	psPass->szStarted.Set(szStarted);
	AppendIf(psPass, psIf, iDepth, &szThen, &szElse, pszDest);
	if (bMore)
	{
		WriteRest(psPass, pasItems, uiAt + 1, iDepth, bOnward, pszDest);
	}
	szElse.Kill();
	szThen.Kill();
	szStarted.Kill();
	asElse.Kill();
	asThen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether lines iDepth tabs in are one if, with its elses, and nothing else.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESingleExit::IsOneIf(const char* szText, int iDepth)
{
	size	uiAt;
	size	uiTabs;
	bool	bIf;

	bIf = false;
	for (uiAt = 0; szText[uiAt] != '\0'; uiAt = FindIDENextLine(szText, uiAt))
	{
		uiTabs = 0;
		while (szText[uiAt + uiTabs] == '\t')
		{
			uiTabs++;
		}
		if ((uiTabs < (size)iDepth) && (szText[uiAt + uiTabs] != '\n') && (szText[uiAt + uiTabs] != '\r'))
		{
			return false;
		}
		if (uiTabs == (size)iDepth)
		{
			if (!bIf)
			{
				if (!StartsWithWholeWord(&szText[uiAt + uiTabs], "if"))
				{
					return false;
				}
				bIf = true;
			}
			else if ((szText[uiAt + uiTabs] != '{') && (szText[uiAt + uiTabs] != '}') && !StartsWithWholeWord(&szText[uiAt + uiTabs], "else"))
			{
				return false;
			}
		}
	}
	return bIf;
}


//////////////////////////////////////////////////////////////////////////
//
// An if of these branches: turned round if only its else has anything, and
// only its condition, if that does something, when neither has.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendIf(SIDEExitPass* psPass, SIDEExitStatement* psIf, int iDepth, CChars* pszThen, CChars* pszElse, CChars* pszDest)
{
	CChars	szLine;
	bool	bTurned;

	if (pszThen->Empty() && pszElse->Empty())
	{
		if (psIf->bEffects)
		{
			szLine.Init();
			AppendText(psPass, psIf->uiValue, psIf->uiValueEnd, &szLine);
			szLine.Append(';');
			AppendIndented(szLine.Text(), psIf->szIndent.Text(), iDepth, pszDest);
			szLine.Kill();
		}
		return;
	}
	bTurned = pszThen->Empty() && (psIf->sNegation.iKind != IDE_NEGATE_NONE);
	szLine.Init();
	if (bTurned)
	{
		szLine.Append("if (");
		AppendNegated(psPass, &psIf->sNegation, &szLine);
		szLine.Append(')');
	}
	else
	{
		AppendText(psPass, psIf->uiStart, psIf->apsChildren.GetPtr(0)->uiStart, &szLine);
		szLine.StripWhitespace(true);
	}
	AppendIndented(szLine.Text(), psIf->szIndent.Text(), iDepth, pszDest);
	szLine.Kill();
	pszDest->Append('\t', (size)iDepth)->Append("{\n");
	pszDest->Append(bTurned ? *pszElse : *pszThen);
	pszDest->Append('\t', (size)iDepth)->Append("}\n");
	if (bTurned || pszElse->Empty())
	{
		return;
	}
	if (psIf->apsChildren.NumElements() > 1)
	{
		//A comment before its else.
		szLine.Init();
		AppendText(psPass, psIf->apsChildren.GetPtr(0)->uiEnd, psIf->apsChildren.GetPtr(1)->uiStart, &szLine);
		szLine.StripWhitespace(true);
		if (szLine.EndsWith("else"))
		{
			szLine.RemoveFromEnd(4);
			szLine.StripWhitespace(true);
		}
		if (!szLine.Empty() && !szLine.StartsWith("else"))
		{
			AppendIndented(szLine.Text(), psIf->szIndent.Text(), iDepth, pszDest);
		}
		szLine.Kill();
	}
	pszDest->Append('\t', (size)iDepth)->Append("else");
	if (IsOneIf(pszElse->Text(), iDepth + 1))
	{
		//"else if", a tab further out.
		szLine.Init("\n");
		szLine.Append(*pszElse);
		szLine.SetLength(szLine.Length() - 1);
		szLine.Replace("\n\t", "\n");
		pszDest->Append(' ')->Append(&szLine.Text()[iDepth + 1])->Append('\n');
		szLine.Kill();
	}
	else
	{
		pszDest->Append('\n')->Append('\t', (size)iDepth)->Append("{\n");
		pszDest->Append(*pszElse);
		pszDest->Append('\t', (size)iDepth)->Append("}\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A loop, a switch or a block with a return in it, and what is after it.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::WriteRegion(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiAt, int iDepth, bool bOnward, CChars* pszDest)
{
	SIDEExitStatement*	psStatement;
	SIDEExitStatement*	psEnd;
	CArrayIDEExitItems	asInside;
	CChars				szText;
	size				uiFrom;
	bool				bMore;

	psStatement = pasItems->Get(uiAt)->psStatement;
	uiFrom = pszDest->Length();
	AppendLead(psPass, pasItems->Get(uiAt), iDepth, pszDest);
	bMore = HasMore(psPass, pasItems, uiAt + 1, bOnward) && !psStatement->bLeaves;
	psEnd = bMore ? FindConstantEnd(psPass, pasItems, uiAt + 1, bOnward) : NULL;
	if (psEnd)
	{
		AppendStart(psPass, psEnd, pasItems, uiAt, iDepth, uiFrom, pszDest);
		bMore = false;
	}
	szText.Init();
	if (psStatement->iKind == IDE_EXIT_BLOCK)
	{
		asInside.Init();
		AddItems(psStatement, &asInside);
		WriteItems(psPass, &asInside, 0, iDepth + 1, bOnward || bMore, &szText);
		asInside.Kill();
		pszDest->Append('\t', (size)iDepth)->Append("{\n")->Append(szText)->Append('\t', (size)iDepth)->Append("}\n");
	}
	else
	{
		AppendStatementText(psPass, psStatement, bOnward || bMore, &szText);
		AppendIndented(szText.Text(), psStatement->szIndent.Text(), iDepth, pszDest);
	}
	szText.Kill();
	if (bMore)
	{
		WriteRest(psPass, pasItems, uiAt + 1, iDepth, bOnward, pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What is after a statement that may have returned, in an if that asks
// whether it did.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::WriteRest(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiFrom, int iDepth, bool bOnward, CChars* pszDest)
{
	CChars	szTest;
	CChars	szRest;

	szTest.Init();
	AppendTest(psPass, false, &szTest);
	szRest.Init();
	psPass->szStarted.Clear();
	WriteItems(psPass, pasItems, uiFrom, iDepth + 1, bOnward, &szRest);
	if (!szRest.Empty())
	{
		pszDest->Append('\t', (size)iDepth)->Append("if (")->Append(szTest)->Append(")\n");
		pszDest->Append('\t', (size)iDepth)->Append("{\n")->Append(szRest)->Append('\t', (size)iDepth)->Append("}\n");
	}
	szRest.Kill();
	szTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The result given the constant the body ends by returning (psReturn), with
// the comments round that return, before the statement at uiAt, whose lead
// was written from uiFrom on: over its comments.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendStart(SIDEExitPass* psPass, SIDEExitStatement* psReturn, CArrayIDEExitItems* pasItems, size uiItem, int iDepth, size uiFrom, CChars* pszDest)
{
	SIDEExitItem	sLead;
	CChars			szLine;
	size			uiAt;
	size			uiLine;
	size			i;

	if (!psPass->pcText)
	{
		psPass->aszStarts.Add(psReturn->szConstant.Text());
		return;
	}
	if (!psPass->szStarted.Equals(psReturn->szConstant))
	{
		uiAt = pszDest->Length();
		while (uiAt > uiFrom)
		{
			for (uiLine = uiAt - 1; (uiLine > uiFrom) && (pszDest->Text()[uiLine - 1] != '\n'); uiLine--)
			{
			}
			if (strncmp(&pszDest->Text()[SkipIDEWhiteSpace(pszDest->Text(), uiLine)], "//", 2) != 0)
			{
				break;
			}
			uiAt = uiLine;
		}
		szLine.Init();
		for (i = uiItem + 1; i < pasItems->NumElements(); i++)
		{
			sLead = *pasItems->Get(i);
			sLead.psStatement = NULL;
			AppendLead(psPass, &sLead, iDepth, &szLine);
		}
		szLine.Append('\t', (size)iDepth)->Append(psPass->psWriting->szResult)->Append(" = ")->Append(psReturn->szConstant)->Append(";\n");
		pszDest->Insert(uiAt, szLine.Text());
		szLine.Kill();
		psPass->szStarted.Set(psReturn->szConstant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a return has been made (bFinished), or none has, as the plan asks.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendTest(SIDEExitPass* psPass, bool bFinished, CChars* pszDest)
{
	const char*	szResult;

	psPass->bTested = true;
	if (!psPass->pcText)
	{
		return;
	}
	szResult = psPass->psWriting->szResult;
	if (psPass->iTest == IDE_EXIT_TEST_FLAG)
	{
		pszDest->Append(bFinished ? "" : "!")->Append(psPass->psWriting->szFlag);
	}
	else if (psPass->iTest == IDE_EXIT_TEST_NUMBER)
	{
		pszDest->Append(szResult)->Append(bFinished ? " != " : " == ")->Append(psPass->psWriting->psPlan->szStart);
	}
	else
	{
		pszDest->Append((bFinished == (psPass->iTest != IDE_EXIT_TEST_FALSE)) ? "" : "!")->Append(szResult);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a return becomes, a statement each.  bBreak: it is in a loop or a
// switch, and leaves it.  bOnward: it is asked about.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendReturnLines(SIDEExitPass* psPass, SIDEExitStatement* psReturn, bool bBreak, bool bOnward, CArrayChars* paszDest)
{
	SIDEExitWriting*	psWriting;
	CChars				szLine;
	CChars				szNewLine;

	psWriting = psPass->psWriting;
	szLine.Init();
	if (psWriting->iReturns == IDE_RETURNS_BRANCH)
	{
		szNewLine.Init("\n");
		szNewLine.Append(psReturn->szIndent);
		szLine.Set(psWriting->szBranch);
		szLine.Replace("\n", szNewLine.Text());
		szNewLine.Kill();
		paszDest->Add(szLine.Text());
	}
	else if (psWriting->iReturns == IDE_RETURNS_NEGATED)
	{
		szLine.Append("return ");
		if (psReturn->szConstant.Equals("true") || psReturn->szConstant.Equals("false"))
		{
			szLine.Append(psReturn->szConstant.Equals("true") ? "false" : "true");
		}
		else
		{
			AppendNegated(psPass, &psReturn->sNegation, &szLine);
		}
		paszDest->Add(szLine.Append(';')->Text());
	}
	else
	{
		if (psPass->bResult && psPass->pcText && (psReturn->uiValueEnd > psReturn->uiValue) && (psReturn->szConstant.Empty() || !psReturn->szConstant.Equals(psPass->szStarted)))
		{
			szLine.Append(psWriting->szResult)->Append(" = ");
			AppendText(psPass, psReturn->uiValue, psReturn->uiValueEnd, &szLine);
			paszDest->Add(szLine.Append(';')->Text());
		}
		else if (!psPass->bResult && psReturn->bEffects)
		{
			AppendText(psPass, psReturn->uiValue, psReturn->uiValueEnd, &szLine);
			paszDest->Add(szLine.Append(';')->Text());
		}
		if (psWriting->iReturns == IDE_RETURNS_ENDED)
		{
			paszDest->Add(psWriting->szLeave);
		}
		else if (bOnward)
		{
			psPass->apsFlagged.Add(psReturn);
			if (psPass->iTest == IDE_EXIT_TEST_FLAG)
			{
				szLine.Set(psWriting->szFlag);
				paszDest->Add(szLine.Append(" = true;")->Text());
			}
		}
		if (bBreak && (psWriting->iReturns == IDE_RETURNS_RESULT))
		{
			paszDest->Add("break;");
		}
	}
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A statement as it is written, but for the returns in it.  After each loop
// in it that one may break from, whether to break again.  It has the body's
// indentation.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendStatementText(SIDEExitPass* psPass, SIDEExitStatement* psStatement, bool bOnward, CChars* pszDest)
{
	SIDEExitStatement*	psChild;
	size				uiAt;
	size				i;
	bool				bLoop;

	if (psStatement->iKind == IDE_EXIT_RETURN)
	{
		AppendReturnText(psPass, psStatement, bOnward, pszDest);
		return;
	}
	uiAt = psStatement->uiStart;
	for (i = 0; i < psStatement->apsChildren.NumElements(); i++)
	{
		psChild = psStatement->apsChildren.GetPtr(i);
		if (!psChild->bReturns)
		{
			continue;
		}
		AppendText(psPass, uiAt, psChild->uiStart, pszDest);
		uiAt = psChild->uiEnd;
		bLoop = (psPass->psWriting->iReturns == IDE_RETURNS_RESULT) && ((psChild->iKind == IDE_EXIT_LOOP) || (psChild->iKind == IDE_EXIT_SWITCH));
		AppendStatementText(psPass, psChild, bOnward || bLoop, pszDest);
		if (bLoop)
		{
			pszDest->Append('\n')->Append(psChild->szIndent)->Append("if (");
			AppendTest(psPass, true, pszDest);
			pszDest->Append(")\n")->Append(psChild->szIndent)->Append("{\n")->Append(psChild->szIndent)->Append("\tbreak;\n")->Append(psChild->szIndent)->Append('}');
		}
	}
	AppendText(psPass, uiAt, psStatement->uiEnd, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A return in the text round it: on its lines, or, where it isn't alone on
// its line, on the one.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendReturnText(SIDEExitPass* psPass, SIDEExitStatement* psReturn, bool bOnward, CChars* pszDest)
{
	CArrayChars	aszLines;
	size		i;
	bool		bLines;
	bool		bBraces;

	if (psPass->psWriting->iReturns == IDE_RETURNS_KEPT)
	{
		AppendText(psPass, psReturn->uiStart, psReturn->uiEnd, pszDest);
		return;
	}
	aszLines.Init();
	AppendReturnLines(psPass, psReturn, true, bOnward, &aszLines);
	bBraces = !psReturn->bInBlock && (aszLines.NumElements() != 1);
	bLines = psReturn->bOwnLine && (!bBraces || psReturn->szIndent.EndsWith('\t'));
	if (bBraces && bLines && pszDest->EndsWith(psReturn->szIndent.Text()))
	{
		//Braces of its own, a tab further out than it.
		pszDest->SetLength(pszDest->Length() - 1);
		pszDest->Append("{\n")->Append(psReturn->szIndent);
	}
	else
	{
		pszDest->Append(bBraces ? "{ " : "");
	}
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(bLines ? "\n" : " ")->Append(bLines ? psReturn->szIndent.Text() : "");
		}
		pszDest->Append(*aszLines.Get(i));
	}
	if (bBraces && bLines)
	{
		pszDest->Append('\n')->Append(psReturn->szIndent);
		pszDest->SetLength(pszDest->Length() - 1);
		pszDest->Append('}');
	}
	else
	{
		pszDest->Append(bBraces ? " }" : "");
	}
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An expression negated.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendNegated(SIDEExitPass* psPass, SIDEExitNegation* psNegation, CChars* pszDest)
{
	CChars	szText;
	bool	bTwice;

	if (psNegation->iKind == IDE_NEGATE_FLIP)
	{
		AppendText(psPass, psNegation->uiStart, psNegation->uiOperator, pszDest);
		pszDest->Append(psNegation->szOperator);
		AppendText(psPass, psNegation->uiOperatorEnd, psNegation->uiEnd, pszDest);
		return;
	}
	szText.Init();
	AppendText(psPass, psNegation->uiStart, psNegation->uiEnd, &szText);
	bTwice = (psNegation->iKind == IDE_NEGATE_STRIP) && !psNegation->bBool && (psPass->psWriting->iReturns == IDE_RETURNS_NEGATED);
	pszDest->Append((psNegation->iKind == IDE_NEGATE_WHOLE) ? "!" : (bTwice ? "!!" : ""));
	if (((psNegation->iKind == IDE_NEGATE_WHOLE) || bTwice) && IsIDECompoundText(szText.Text()))
	{
		pszDest->Append('(')->Append(szText)->Append(')');
	}
	else
	{
		pszDest->Append(szText);
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is written between a statement and the one before it: the comments and
// the blank lines, one for any number of them and none at the start of a
// block.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendLead(SIDEExitPass* psPass, SIDEExitItem* psItem, int iDepth, CChars* pszDest)
{
	CChars	szLead;
	CChars	szFirst;
	size	uiLine;
	size	uiLast;
	size	uiBlank;
	size	i;
	bool	bBlank;

	szLead.Init();
	AppendText(psPass, psItem->uiLead, psItem->uiLeadEnd, &szLead);
	szLead.Replace("\r", "");
	uiLine = szLead.Find('\n');
	if (uiLine >= szLead.Length())
	{
		//All on one line: nothing, or a comment between them.
		AppendAfterLine(szLead.Text(), iDepth, pszDest);
		szLead.Kill();
		return;
	}
	szFirst.Init(szLead);
	szFirst.SetLength(uiLine);
	AppendAfterLine(szFirst.Text(), iDepth, pszDest);
	szFirst.Kill();
	szLead.RemoveFromStart(uiLine + 1);
	uiLast = SkipIDEWhiteSpaceBack(szLead.Text(), szLead.Length());
	uiBlank = 0;
	for (i = uiLast; i < szLead.Length(); i++)
	{
		uiBlank += (szLead.Text()[i] == '\n') ? 1 : 0;
	}
	bBlank = (uiBlank > ((uiLast > 0) ? 1u : 0u));
	szLead.SetLength(uiLast);
	if (uiLast > 0)
	{
		AppendIndented(szLead.Text(), psItem->psStatement ? psItem->psStatement->szIndent.Text() : "", iDepth, pszDest);
	}
	if (bBlank && psItem->psStatement && !pszDest->Empty())
	{
		pszDest->Append('\n');
	}
	szLead.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendText(SIDEExitPass* psPass, size uiStart, size uiEnd, CChars* pszDest)
{
	if (psPass->pcText && (uiEnd > uiStart))
	{
		psPass->pcText->AppendText(uiStart, uiEnd, pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lines written iDepth tabs in, instead of szIndent.  A # line stays where it
// is, and blank lines between them become one.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendIndented(const char* szText, const char* szIndent, int iDepth, CChars* pszDest)
{
	CArrayChars	aszLines;
	CChars		szLines;
	CChars		szLine;
	size		i;
	bool		bBlank;

	szLines.Init(szText);
	szLines.Replace("\r", "");
	aszLines.Init();
	szLines.Split(&aszLines, '\n');
	bBlank = false;
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		szLine.Init(aszLines.GetText(i));
		if (szLine.IsWhitespace() || szLine.Empty())
		{
			bBlank = !pszDest->Empty();
		}
		else
		{
			pszDest->Append(bBlank ? "\n" : "");
			bBlank = false;
			if ((szIndent[0] != '\0') && szLine.StartsWith(szIndent))
			{
				szLine.RemoveFromStart(strlen(szIndent));
			}
			else if (szLine.Text()[0] != '#')
			{
				while ((szLine.Text()[0] == ' ') || (szLine.Text()[0] == '\t'))
				{
					szLine.RemoveFromStart(1);
				}
			}
			if (szLine.Text()[0] != '#')
			{
				pszDest->Append('\t', (size)iDepth);
			}
			pszDest->Append(szLine)->Append('\n');
		}
		szLine.Kill();
	}
	aszLines.Kill();
	szLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A comment after the last line written, on its line.
//
//////////////////////////////////////////////////////////////////////////
void CIDESingleExit::AppendAfterLine(const char* szText, int iDepth, CChars* pszDest)
{
	CChars	szAfter;

	szAfter.Init(szText);
	szAfter.Replace("\r", "");
	if (!szAfter.IsWhitespace() && !szAfter.Empty())
	{
		if (pszDest->Empty())
		{
			AppendIndented(szText, "", iDepth, pszDest);
		}
		else
		{
			pszDest->SetLength(pszDest->Length() - 1);
			pszDest->Append(szAfter)->Append('\n');
		}
	}
	szAfter.Kill();
}

