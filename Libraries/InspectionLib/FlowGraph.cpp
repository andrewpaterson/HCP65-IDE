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
#include "FlowGraph.h"


//////////////////////////////////////////////////////////////////////////
//
// pcFunction's body's graph, false if it has none (= default, = delete,
// a body the parser skipped).
//
//////////////////////////////////////////////////////////////////////////
bool CFlowGraph::Init(CCPPSyntaxFunctionDefinition* pcFunction, CCPPTokeniser* pcTokeniser)
{
	masBlocks.Init();
	mpcFunction = pcFunction;
	mpcTokeniser = pcTokeniser;
	miFallsOff = -1;
	mbSkipped = false;
	maiBreaks.Init();
	maiContinues.Init();
	maiSwitches.Init();
	maiLabels.Init();
	maiGotos.Init();

	NewBlock();
	NewBlock();
	if ((pcFunction->meBody != CPPFB_Body) || (pcFunction->mpcBody == NULL))
	{
		return false;
	}

	miCurrent = NewBlock();
	AddEdge(0, miCurrent);
	Statement(pcFunction->mpcBody);
	if (masBlocks.Get((size)miCurrent)->aiPredecessors.NumElements() > 0)
	{
		miFallsOff = miCurrent;
		AddEdge(miCurrent, 1);
	}
	JoinGotos();

	maiBreaks.Kill();
	maiContinues.Kill();
	maiSwitches.Kill();
	maiLabels.Kill();
	maiGotos.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Kill(void)
{
	size		i;
	SFlowBlock*	psBlock;

	maiBreaks.Kill();
	maiContinues.Kill();
	maiSwitches.Kill();
	maiLabels.Kill();
	maiGotos.Kill();
	for (i = 0; i < masBlocks.NumElements(); i++)
	{
		psBlock = masBlocks.Get(i);
		psBlock->apcElements.Kill();
		psBlock->aiSuccessors.Kill();
		psBlock->aiPredecessors.Kill();
	}
	masBlocks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CFlowGraph::NumBlocks(void)
{
	return masBlocks.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFlowBlock* CFlowGraph::GetBlock(size uiBlock)
{
	return masBlocks.Get(uiBlock);
}


//////////////////////////////////////////////////////////////////////////
//
// The block that runs to the end of the body, -1 if none does.
//
//////////////////////////////////////////////////////////////////////////
int CFlowGraph::GetFallsOff(void)
{
	return miFallsOff;
}


//////////////////////////////////////////////////////////////////////////
//
// The body has a statement the parser skipped, so a path through it
// isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CFlowGraph::IsSkipped(void)
{
	return mbSkipped;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxFunctionDefinition* CFlowGraph::GetFunction(void)
{
	return mpcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CFlowGraph::NewBlock(void)
{
	SFlowBlock*	psBlock;

	psBlock = masBlocks.Add();
	psBlock->apcElements.Init();
	psBlock->aiSuccessors.Init();
	psBlock->aiPredecessors.Init();
	psBlock->pcCondition = NULL;
	psBlock->iTrue = -1;
	psBlock->iFalse = -1;
	return (int)masBlocks.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Once only: a switch's case that is also where the block before it falls.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::AddEdge(int iFrom, int iTo)
{
	SFlowBlock*	psFrom;

	psFrom = masBlocks.Get((size)iFrom);
	if (psFrom->aiSuccessors.Find(iTo) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}
	psFrom->aiSuccessors.Add(iTo);
	masBlocks.Get((size)iTo)->aiPredecessors.Add(iFrom);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Add(CCPPSyntax* pcElement)
{
	if (pcElement)
	{
		masBlocks.Get((size)miCurrent)->apcElements.Add(pcElement);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After a jump: what follows starts a block nothing falls into.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Unreached(void)
{
	miCurrent = NewBlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The test block iTest ends in pcCondition, an expression: iTrue runs
// when it is true and iFalse when it is false.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Branches(int iTest, CCPPSyntax* pcCondition, int iTrue, int iFalse)
{
	SFlowBlock*	psBlock;

	if ((pcCondition == NULL) || (pcCondition->GetKind() == CPPS_SimpleDeclaration) || (iTrue == iFalse))
	{
		return;
	}
	psBlock = masBlocks.Get((size)iTest);
	psBlock->pcCondition = pcCondition;
	psBlock->iTrue = iTrue;
	psBlock->iFalse = iFalse;
}


//////////////////////////////////////////////////////////////////////////
//
// A condition, which may declare (if (CFoo* p = Find())).
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Condition(CCPPSyntax* pcCondition)
{
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	size							i;

	if (pcCondition == NULL)
	{
		return;
	}
	if (pcCondition->GetKind() == CPPS_SimpleDeclaration)
	{
		pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcCondition;
		for (i = 0; i < pcDeclaration->macpDeclarators.NumElements(); i++)
		{
			Add(pcDeclaration->macpDeclarators.GetPtr(i));
		}
		return;
	}
	Add(pcCondition);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Statement(CCPPSyntax* pcStatement)
{
	CCPPSyntaxCompoundStatement*	pcCompound;
	CCPPSyntax*						pcDeclaration;
	int								iTarget;
	size							i;

	if (pcStatement == NULL)
	{
		return;
	}
	switch (pcStatement->GetKind())
	{
	case CPPS_CompoundStatement:
		pcCompound = (CCPPSyntaxCompoundStatement*)pcStatement;
		for (i = 0; i < pcCompound->macpStatements.NumElements(); i++)
		{
			Statement(pcCompound->macpStatements.GetPtr(i));
		}
		break;
	case CPPS_ExpressionStatement:
		Add(((CCPPSyntaxExpressionStatement*)pcStatement)->mpcExpression);
		break;
	case CPPS_DeclarationStatement:
		pcDeclaration = ((CCPPSyntaxDeclarationStatement*)pcStatement)->mpcDeclaration;
		if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_SimpleDeclaration))
		{
			Condition(pcDeclaration);
		}
		break;
	case CPPS_IfStatement:
		If(pcStatement);
		break;
	case CPPS_WhileStatement:
		While(pcStatement);
		break;
	case CPPS_DoStatement:
		Do(pcStatement);
		break;
	case CPPS_ForStatement:
		For(pcStatement);
		break;
	case CPPS_RangeForStatement:
		RangeFor(pcStatement);
		break;
	case CPPS_SwitchStatement:
		Switch(pcStatement);
		break;
	case CPPS_CaseStatement:
		Case(pcStatement);
		break;
	case CPPS_BreakStatement:
	case CPPS_ContinueStatement:
		if (pcStatement->GetKind() == CPPS_BreakStatement)
		{
			iTarget = (maiBreaks.NumElements() > 0) ? maiBreaks.GetValue(maiBreaks.NumElements() - 1) : -1;
		}
		else
		{
			iTarget = (maiContinues.NumElements() > 0) ? maiContinues.GetValue(maiContinues.NumElements() - 1) : -1;
		}
		if (iTarget >= 0)
		{
			AddEdge(miCurrent, iTarget);
		}
		Unreached();
		break;
	case CPPS_ReturnStatement:
		Add(pcStatement);
		AddEdge(miCurrent, 1);
		Unreached();
		break;
	case CPPS_GotoStatement:
		maiGotos.Add(miCurrent);
		maiGotos.Add(((CCPPSyntaxGotoStatement*)pcStatement)->miLabel);
		Unreached();
		break;
	case CPPS_LabelStatement:
		Label(pcStatement);
		break;
	case CPPS_AttributedStatement:
		Statement(((CCPPSyntaxAttributedStatement*)pcStatement)->mpcStatement);
		break;
	case CPPS_TryStatement:
		Try(pcStatement);
		break;
	case CPPS_SkippedStatement:
		mbSkipped = true;
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::If(CCPPSyntax* pcStatement)
{
	CCPPSyntaxIfStatement*	pcIf;
	int						iTest;
	int						iThen;
	int						iThenEnd;
	int						iJoin;

	pcIf = (CCPPSyntaxIfStatement*)pcStatement;
	Condition(pcIf->mpcCondition);
	iTest = miCurrent;

	miCurrent = NewBlock();
	AddEdge(iTest, miCurrent);
	iThen = miCurrent;
	Statement(pcIf->mpcThen);
	iThenEnd = miCurrent;

	iJoin = -1;
	if (pcIf->mpcElse)
	{
		miCurrent = NewBlock();
		AddEdge(iTest, miCurrent);
		Branches(iTest, pcIf->mpcCondition, iThen, miCurrent);
		Statement(pcIf->mpcElse);
		iJoin = NewBlock();
		AddEdge(miCurrent, iJoin);
	}
	else
	{
		iJoin = NewBlock();
		AddEdge(iTest, iJoin);
		Branches(iTest, pcIf->mpcCondition, iThen, iJoin);
	}
	AddEdge(iThenEnd, iJoin);
	miCurrent = iJoin;
}


//////////////////////////////////////////////////////////////////////////
//
// A loop's break and continue targets, for its body.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Loop(int iBreak, int iContinue)
{
	maiBreaks.Add(iBreak);
	maiContinues.Add(iContinue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::EndLoop(void)
{
	maiBreaks.RemoveTail();
	maiContinues.RemoveTail();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::While(CCPPSyntax* pcStatement)
{
	CCPPSyntaxWhileStatement*	pcWhile;
	int							iHead;
	int							iExit;

	pcWhile = (CCPPSyntaxWhileStatement*)pcStatement;
	iHead = LoopHead(pcWhile->mpcCondition);
	iExit = NewBlock();
	AddEdge(iHead, iExit);

	LoopBody(iHead, pcWhile->mpcCondition, iExit, iHead, pcWhile->mpcBody);
	AddEdge(miCurrent, iHead);
	miCurrent = iExit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Do(CCPPSyntax* pcStatement)
{
	CCPPSyntaxDoStatement*	pcDo;
	int						iBody;
	int						iTest;
	int						iExit;

	pcDo = (CCPPSyntaxDoStatement*)pcStatement;
	iBody = NewBlock();
	iTest = NewBlock();
	iExit = NewBlock();
	AddEdge(miCurrent, iBody);

	miCurrent = iBody;
	Loop(iExit, iTest);
	Statement(pcDo->mpcBody);
	EndLoop();
	AddEdge(miCurrent, iTest);

	miCurrent = iTest;
	Condition(pcDo->mpcCondition);
	AddEdge(miCurrent, iBody);
	AddEdge(miCurrent, iExit);
	Branches(miCurrent, pcDo->mpcCondition, iBody, iExit);
	miCurrent = iExit;
}


//////////////////////////////////////////////////////////////////////////
//
// A while's or a for's test, a block of its own that the loop comes back
// to, ending in pcCondition: the block it ends in.
//
//////////////////////////////////////////////////////////////////////////
int CFlowGraph::LoopHead(CCPPSyntax* pcCondition)
{
	int	iHead;

	iHead = NewBlock();
	AddEdge(miCurrent, iHead);
	miCurrent = iHead;
	Condition(pcCondition);
	return miCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
// A while's or a for's body, in a block of its own that the test iHead
// goes to when pcCondition is true: break goes to iExit, continue to
// iContinue.  miCurrent is where the body ends.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::LoopBody(int iHead, CCPPSyntax* pcCondition, int iExit, int iContinue, CCPPSyntax* pcBody)
{
	miCurrent = NewBlock();
	AddEdge(iHead, miCurrent);
	Branches(iHead, pcCondition, miCurrent, iExit);
	Loop(iExit, iContinue);
	Statement(pcBody);
	EndLoop();
}


//////////////////////////////////////////////////////////////////////////
//
// A for with no condition leaves only by a break, a return or a goto.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::For(CCPPSyntax* pcStatement)
{
	CCPPSyntaxForStatement*	pcFor;
	int						iHead;
	int						iIncrement;
	int						iExit;

	pcFor = (CCPPSyntaxForStatement*)pcStatement;
	Statement(pcFor->mpcInitialiser);
	iHead = LoopHead(pcFor->mpcCondition);
	iIncrement = NewBlock();
	iExit = NewBlock();
	if (pcFor->mpcCondition)
	{
		AddEdge(iHead, iExit);
	}

	LoopBody(iHead, pcFor->mpcCondition, iExit, iIncrement, pcFor->mpcBody);
	AddEdge(miCurrent, iIncrement);

	miCurrent = iIncrement;
	Add(pcFor->mpcIncrement);
	AddEdge(miCurrent, iHead);
	miCurrent = iExit;
}


//////////////////////////////////////////////////////////////////////////
//
// The range is read once; the loop's variable is the statement's own
// element, set at the start of each pass.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::RangeFor(CCPPSyntax* pcStatement)
{
	CCPPSyntaxRangeForStatement*	pcFor;
	int								iHead;
	int								iExit;

	pcFor = (CCPPSyntaxRangeForStatement*)pcStatement;
	Add(pcFor->mpcRange);
	iHead = NewBlock();
	iExit = NewBlock();
	AddEdge(miCurrent, iHead);
	AddEdge(iHead, iExit);

	miCurrent = NewBlock();
	AddEdge(iHead, miCurrent);
	Add(pcFor);
	Loop(iExit, iHead);
	Statement(pcFor->mpcBody);
	EndLoop();
	AddEdge(miCurrent, iHead);
	miCurrent = iExit;
}


//////////////////////////////////////////////////////////////////////////
//
// The body starts unreached: its cases are reached from the test.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Switch(CCPPSyntax* pcStatement)
{
	CCPPSyntaxSwitchStatement*	pcSwitch;
	int							iTest;
	int							iExit;
	bool						bDefault;

	pcSwitch = (CCPPSyntaxSwitchStatement*)pcStatement;
	Condition(pcSwitch->mpcCondition);
	iTest = miCurrent;
	iExit = NewBlock();

	maiSwitches.Add(iTest);
	maiSwitches.Add(0);
	maiBreaks.Add(iExit);
	Unreached();
	Statement(pcSwitch->mpcBody);
	AddEdge(miCurrent, iExit);
	maiBreaks.RemoveTail();
	bDefault = maiSwitches.GetValue(maiSwitches.NumElements() - 1) != 0;
	maiSwitches.RemoveTail();
	maiSwitches.RemoveTail();

	if (!bDefault)
	{
		AddEdge(iTest, iExit);
	}
	miCurrent = iExit;
}


//////////////////////////////////////////////////////////////////////////
//
// A case or default: reached from its switch's test, and from the
// statement before it, which falls into it.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Case(CCPPSyntax* pcStatement)
{
	CCPPSyntaxCaseStatement*	pcCase;
	int							iCase;
	size						uiSwitches;

	pcCase = (CCPPSyntaxCaseStatement*)pcStatement;
	iCase = NewBlock();
	AddEdge(miCurrent, iCase);
	uiSwitches = maiSwitches.NumElements();
	if (uiSwitches >= 2)
	{
		AddEdge(maiSwitches.GetValue(uiSwitches - 2), iCase);
		if (pcCase->mpcValue == NULL)
		{
			maiSwitches.SetValue(uiSwitches - 1, 1);
		}
	}
	miCurrent = iCase;
	Statement(pcCase->mpcStatement);
}


//////////////////////////////////////////////////////////////////////////
//
// Each handler may run from where the try starts (nothing in it done)
// or where it ends (all of it done): what is between is taken as either.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Try(CCPPSyntax* pcStatement)
{
	CCPPSyntaxTryStatement*	pcTry;
	CCPPSyntaxCatchHandler*	pcHandler;
	int						iStart;
	int						iEnd;
	int						iJoin;
	size					i;

	pcTry = (CCPPSyntaxTryStatement*)pcStatement;
	iStart = miCurrent;
	Statement(pcTry->mpcBlock);
	iEnd = miCurrent;
	iJoin = NewBlock();
	AddEdge(iEnd, iJoin);
	for (i = 0; i < pcTry->macpHandlers.NumElements(); i++)
	{
		pcHandler = (CCPPSyntaxCatchHandler*)pcTry->macpHandlers.GetPtr(i);
		miCurrent = NewBlock();
		AddEdge(iStart, miCurrent);
		AddEdge(iEnd, miCurrent);
		Statement(pcHandler->mpcBlock);
		AddEdge(miCurrent, iJoin);
	}
	miCurrent = iJoin;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Label(CCPPSyntax* pcStatement)
{
	CCPPSyntaxLabelStatement*	pcLabel;
	int							iBlock;

	pcLabel = (CCPPSyntaxLabelStatement*)pcStatement;
	iBlock = FindLabel(pcLabel->miName, true);
	AddEdge(miCurrent, iBlock);
	miCurrent = iBlock;
	Statement(pcLabel->mpcStatement);
}


//////////////////////////////////////////////////////////////////////////
//
// The block of the label named at iNameToken, made if bAdd and there is
// none yet; -1 if there is none.
//
//////////////////////////////////////////////////////////////////////////
int CFlowGraph::FindLabel(int iNameToken, bool bAdd)
{
	size	i;
	int		iBlock;

	for (i = 0; i + 1 < maiLabels.NumElements(); i += 2)
	{
		if (SameName(maiLabels.GetValue(i), iNameToken))
		{
			return maiLabels.GetValue(i + 1);
		}
	}
	if (!bAdd)
	{
		return -1;
	}
	iBlock = NewBlock();
	maiLabels.Add(iNameToken);
	maiLabels.Add(iBlock);
	return iBlock;
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens at iToken and iOther spell the same name.
//
//////////////////////////////////////////////////////////////////////////
bool CFlowGraph::SameName(int iToken, int iOther)
{
	SPreprocessedToken*	psToken;
	SPreprocessedToken*	psOther;

	if ((iToken < 0) || (iOther < 0))
	{
		return false;
	}
	psToken = mpcTokeniser->GetSource(mpcTokeniser->Get((size)iToken));
	psOther = mpcTokeniser->GetSource(mpcTokeniser->Get((size)iOther));
	if ((psToken == NULL) || (psOther == NULL) || (psToken->uiLength != psOther->uiLength))
	{
		return false;
	}
	return memcmp(psToken->szText, psOther->szText, psToken->uiLength) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Each goto to its label's block, once the labels are all known.  One
// to a label the body hasn't is lost, as the compiler says.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::JoinGotos(void)
{
	size	i;
	int		iLabel;

	for (i = 0; i + 1 < maiGotos.NumElements(); i += 2)
	{
		iLabel = FindLabel(maiGotos.GetValue(i + 1), false);
		if (iLabel >= 0)
		{
			AddEdge(maiGotos.GetValue(i), iLabel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The blocks, each "B<n>:", its elements' tokens (each "[...]") and
// "-> " its successors, for the tests.  A block nothing reaches is left
// out but the exit.
//
//////////////////////////////////////////////////////////////////////////
void CFlowGraph::Print(CChars* pszDest)
{
	SFlowBlock*			psBlock;
	CCPPSyntax*			pcElement;
	SPreprocessedToken*	psToken;
	size				i;
	size				j;
	int					k;

	for (i = 0; i < masBlocks.NumElements(); i++)
	{
		psBlock = masBlocks.Get(i);
		if ((i > 1) && (psBlock->aiPredecessors.NumElements() == 0))
		{
			continue;
		}
		pszDest->Append('B');
		pszDest->Append((int)i);
		pszDest->Append(':');
		for (j = 0; j < psBlock->apcElements.NumElements(); j++)
		{
			pcElement = psBlock->apcElements.GetPtr(j);
			pszDest->Append(" [");
			for (k = pcElement->miFirstToken; (k >= 0) && (k <= pcElement->miLastToken); k++)
			{
				psToken = mpcTokeniser->GetSource(mpcTokeniser->Get((size)k));
				if (psToken)
				{
					if (k > pcElement->miFirstToken)
					{
						pszDest->Append(' ');
					}
					pszDest->Append(psToken->szText, (size)psToken->uiLength);
				}
			}
			pszDest->Append(']');
		}
		if (psBlock->aiSuccessors.NumElements() > 0)
		{
			pszDest->Append(" ->");
			for (j = 0; j < psBlock->aiSuccessors.NumElements(); j++)
			{
				pszDest->Append(' ');
				pszDest->Append(psBlock->aiSuccessors.GetValue(j));
			}
		}
		pszDest->AppendNewLine();
	}
}
