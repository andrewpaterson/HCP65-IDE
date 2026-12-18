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
#ifndef __FLOW_GRAPH_H__
#define __FLOW_GRAPH_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPSyntax.h"


class CCPPSyntaxFunctionDefinition;
class CCPPSyntaxStatement;
class CCPPTokeniser;


//A basic block: the parts of statements that run one after another (its elements: an expression statement's
//expression, a declaration's declarators, a condition, a loop's increment, a return), then the blocks that may run
//next.  A block that ends in an if's or a loop's condition names it, and which of its successors runs when it is true
//and which when false (a declaration's condition isn't named).
struct SFlowBlock
{
	CArraySyntax	apcElements;
	CArrayInt		aiSuccessors;
	CArrayInt		aiPredecessors;
	CCPPSyntax*		pcCondition;
	int				iTrue;
	int				iFalse;
};


typedef CArrayTemplate<SFlowBlock>	CArrayFlowBlocks;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function body's control-flow graph, made over its typed syntax tree: the code as written, for host and 65 code
//alike, which the IR's blocks aren't (host code never has them).  Block 0 is the entry and block 1 the exit, which a
//return and the end of the body go to.  An element is a whole expression: && and || and ?: inside it are not split.
//A goto goes to its label's block; a try's handlers may run from where the try starts or ends.  A block after a
//return, break, continue or goto that nothing jumps to has no predecessors: nothing reaches it.
class CFlowGraph
{
protected:
	CArrayFlowBlocks				masBlocks;
	CCPPSyntaxFunctionDefinition*	mpcFunction;
	CCPPTokeniser*					mpcTokeniser;
	int								miFallsOff;		//The block that ends at the body's end and goes on to the exit, -1 if no path reaches the end.
	bool							mbSkipped;		//The body has a statement the parser skipped: what it did isn't known.

	//While it is made.
	int								miCurrent;
	CArrayInt						maiBreaks;		//Where break and continue go, the innermost last.
	CArrayInt						maiContinues;
	CArrayInt						maiSwitches;	//Each switch's block and whether it has a default (0 or 1), the innermost last.
	CArrayInt						maiLabels;		//Each label's name token and block, in pairs.
	CArrayInt						maiGotos;		//Each goto's block and label token, in pairs, joined once the body is made.

public:
	bool							Init(CCPPSyntaxFunctionDefinition* pcFunction, CCPPTokeniser* pcTokeniser);
	void							Kill(void);

	size							NumBlocks(void);
	SFlowBlock*						GetBlock(size uiBlock);
	int								GetFallsOff(void);
	bool							IsSkipped(void);
	CCPPSyntaxFunctionDefinition*	GetFunction(void);
	void							Print(CChars* pszDest);

protected:
	int								NewBlock(void);
	void							AddEdge(int iFrom, int iTo);
	void							Add(CCPPSyntax* pcElement);
	void							Unreached(void);
	void							Statement(CCPPSyntax* pcStatement);
	void							Condition(CCPPSyntax* pcCondition);
	void							Branches(int iTest, CCPPSyntax* pcCondition, int iTrue, int iFalse);
	void							If(CCPPSyntax* pcStatement);
	void							While(CCPPSyntax* pcStatement);
	void							Do(CCPPSyntax* pcStatement);
	void							For(CCPPSyntax* pcStatement);
	void							RangeFor(CCPPSyntax* pcStatement);
	void							Switch(CCPPSyntax* pcStatement);
	void							Case(CCPPSyntax* pcStatement);
	void							Try(CCPPSyntax* pcStatement);
	void							Label(CCPPSyntax* pcStatement);
	void							Loop(int iBreak, int iContinue);
	int								LoopHead(CCPPSyntax* pcCondition);
	void							LoopBody(int iHead, CCPPSyntax* pcCondition, int iExit, int iContinue, CCPPSyntax* pcBody);
	void							EndLoop(void);
	int								FindLabel(int iNameToken, bool bAdd);
	bool							SameName(int iToken, int iOther);
	void							JoinGotos(void);
};


#endif // __FLOW_GRAPH_H__
