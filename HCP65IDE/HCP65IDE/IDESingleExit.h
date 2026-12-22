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
#ifndef __IDE_SINGLE_EXIT_H__
#define __IDE_SINGLE_EXIT_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPSyntaxes.h"


class CIDERefactorUnit;


//What a statement of the body is to its returns.
#define IDE_EXIT_PLAIN		0	//Any other statement.
#define IDE_EXIT_RETURN		1
#define IDE_EXIT_IF			2	//Its children are its branch and, if it has one, its else's.
#define IDE_EXIT_LOOP		3	//Its child is its body; so for a switch.
#define IDE_EXIT_SWITCH		4
#define IDE_EXIT_BLOCK		5	//Its children are its statements.
#define IDE_EXIT_CASE		6	//case or default, with the statement after it.

//How an expression is written negated.
#define IDE_NEGATE_NONE		0	//It can't be: a declaration ("if (CTank* pc = ...)"), or a macro makes it.
#define IDE_NEGATE_WHOLE	1	//"!x", "!(a && b)".
#define IDE_NEGATE_STRIP	2	//"!x": what it negates.
#define IDE_NEGATE_FLIP		3	//"a == b": "a != b".

//What the returns become (SIDEExitWriting).
#define IDE_RETURNS_KEPT		0	//Nothing: the body goes where a return's value was.
#define IDE_RETURNS_NEGATED		1	//Each returns its value negated.
#define IDE_RETURNS_ENDED		2	//Each is szLeave ("return;", "continue;"), after what it returned if that does something.
#define IDE_RETURNS_BRANCH		3	//Each that gives bBranch is szBranch; the last, if it doesn't, goes, or is an if of its value.
#define IDE_RETURNS_RESULT		4	//Each sets szResult, or drops its value if that is empty; the body has one exit.

//How the statements after a loop's or a block's returns know that one of them was made (SIDEExitPlan).
#define IDE_EXIT_TEST_NONE		0	//Nothing asks.
#define IDE_EXIT_TEST_FLAG		1	//A variable of its own ("bFinished").
#define IDE_EXIT_TEST_TRUE		2	//The result is true: it starts as false, and every return asked about gives true.
#define IDE_EXIT_TEST_FALSE		3	//...false: it starts as true.
#define IDE_EXIT_TEST_NUMBER	4	//The result isn't szStart, a number none of those returns gives.
#define IDE_EXIT_TEST_POINTER	5	//The result isn't NULL, as it starts.


//How an expression is written negated: the places are in the body's file's text.
struct SIDEExitNegation
{
	int			iKind;			//IDE_NEGATE_.
	size		uiStart;		//The expression, or what it negates (IDE_NEGATE_STRIP).
	size		uiEnd;
	size		uiOperator;		//IDE_NEGATE_FLIP: its operator,
	size		uiOperatorEnd;
	const char*	szOperator;		//and the one that says the opposite.
	bool		bBool;			//IDE_NEGATE_STRIP: what it negates is a bool, so it is the value and not only as true.
};


//A statement of the body, as far as its returns need it: the places are in its file's text.  One without a return in it
//has no children.
struct SIDEExitStatement
{
	int										iKind;			//IDE_EXIT_.
	size									uiStart;
	size									uiEnd;
	CChars									szIndent;		//Its line's indentation.
	bool									bOwnLine;		//Nothing but that is on its line before it.
	bool									bInBlock;		//Another statement can be written beside it: it is in braces, or after a case.
	bool									bReturns;		//There is a return in it.
	bool									bLeaves;		//What is after it isn't reached: it returns or throws whichever way it goes.
	bool									bInLoop;		//It is in a loop of the body,
	bool									bInSwitch;		//or a switch.
	size									uiInside;		//IDE_EXIT_BLOCK: after its {,
	size									uiInsideEnd;	//and its }.
	size									uiValue;		//IDE_EXIT_RETURN: what it returns (both 0 for nothing).  IDE_EXIT_IF: its condition.
	size									uiValueEnd;
	bool									bEffects;		//...which does something.
	CChars									szConstant;		//...if it is a constant ("-1", "NULL", "true"), else empty.
	bool									bObject;		//...if it is an address that isn't NULL: this, &x, new.
	SIDEExitNegation						sNegation;		//...negated.
	CArrayTemplatePtr<SIDEExitStatement>	apsChildren;

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplatePtr<SIDEExitStatement>	CArrayIDEExitStatements;


//A statement in the order it is written in: with what comes before it, since the statement before.  A block's last
//has no statement: it is what is before the }.
struct SIDEExitItem
{
	SIDEExitStatement*	psStatement;
	size				uiLead;
	size				uiLeadEnd;
};


typedef CArrayTemplate<SIDEExitItem>	CArrayIDEExitItems;


//What one exit needs (CIDESingleExit::Plan).
struct SIDEExitPlan
{
	int		iTest;		//IDE_EXIT_TEST_.
	CChars	szStart;	//What the result starts as, if that is what is tested.
	bool	bStarts;	//The result is given a value before the body has finished with what it is worked out from.

	void	Init(void);
	void	Kill(void);
};


//How the body is written (CIDESingleExit::Write).
struct SIDEExitWriting
{
	int				iReturns;	//IDE_RETURNS_.
	const char*		szLeave;	//IDE_RETURNS_ENDED.
	const char*		szBranch;	//IDE_RETURNS_BRANCH: lines without indentation,
	bool			bBranch;	//and what is returned where they are run.
	const char*		szResult;	//IDE_RETURNS_RESULT.
	const char*		szFlag;		//...IDE_EXIT_TEST_FLAG's variable.
	SIDEExitPlan*	psPlan;
};


//Gives a part of the body's file's text as it is to be written: Inline Function's with the call's arguments.
class CIDEExitText
{
public:
	virtual void	AppendText(size uiStart, size uiEnd, CChars* pszDest) =0;
};


struct SIDEExitPass;


//A function's body that returns before its end, written where its returns can't be returns: what IntelliJ's Inline
//Method does with one (its ConvertToSingleReturnAction).  Read takes what it needs from the syntax, so the body can be
//written, any number of times, when the parse has gone.
//
//Each return sets a result, and nothing after it in the body is run:
//  - After an if one of whose branches always returns, the rest of the body goes in the other: no variable is needed.
//  - In a loop or a switch the return is a break.  Each loop round it asks, after it, whether to break too, and the rest
//    of the body is in an if that asks the same.
//  - So is the rest after a block some of whose ways return.
//What they ask is the result, where its value can say (SIDEExitPlan), or a variable of its own.  Where the rest is only
//"return <constant>;" the result starts as that, and nothing is asked.
//
//Where the call's place lets a return stay a leaving, the body is written as it is, each return as what leaves there.
//
//What is written is lines without the body's indentation, a tab for each level.
//Design page: Docs/ide/design/refactoring.md
class CIDESingleExit
{
protected:
	CArrayIDEExitStatements	mapsStatements;	//The body's, after the declarations written elsewhere.
	size					muiStart;		//Where what is before the first starts.
	size					muiEnd;			//The body's }.
	size					muiReturns;		//How many.
	size					muiFirstReturn;	//Where the first is; the text's end if there is none.
	CChars					mszWhyNot;		//Why it can only be written with its returns kept; empty if it can be.

public:
	void	Init(void);
	void	Kill(void);

	void	Read(CIDERefactorUnit* pcUnit, CCPPSyntaxCompoundStatement* pcBody, size uiFirst, const char* szText);
	bool	IsEarly(void);
	bool	IsLeaving(void);
	bool	IsReturnInLoop(bool bSwitches);
	bool	IsNegatable(void);
	size	NumBranches(bool bBranch);
	size	GetFirstReturn(void)		{ return muiFirstReturn; }
	const char*	GetWhyNot(void)			{ return mszWhyNot.Text(); }

	void	Plan(bool bResult, const char* szType, SIDEExitPlan* psDest);
	void	Write(SIDEExitWriting* psWriting, CIDEExitText* pcText, CChars* pszDest);

protected:
	void				Write(SIDEExitWriting* psWriting, CIDEExitText* pcText, CChars* pszDest, SIDEExitPass* psPass);
	SIDEExitStatement*	ReadStatement(CIDERefactorUnit* pcUnit, CCPPSyntax* pcStatement, const char* szText, bool bInBlock, bool bInLoop, bool bInSwitch);
	void				ReadReturn(CIDERefactorUnit* pcUnit, CCPPSyntaxReturnStatement* pcReturn, const char* szText, SIDEExitStatement* psDest);
	void				ReadNegation(CIDERefactorUnit* pcUnit, CCPPSyntax* pcExpression, const char* szText, SIDEExitNegation* psDest);
	void				ReadReturnMacro(CIDERefactorUnit* pcUnit, CCPPSyntax* pcReturn, const char* szText);
	void				AddItems(SIDEExitStatement* psStatement, CArrayIDEExitItems* pasDest);
	bool				HasMore(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiFrom, bool bOnward);
	SIDEExitStatement*	FindConstantEnd(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiFrom, bool bOnward);
	bool				IsNumberStart(SIDEExitPass* psPass, const char* szNumber);

	void				WriteItems(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiFrom, int iDepth, bool bOnward, CChars* pszDest);
	void				WriteAsIs(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiAt, int iDepth, CChars* pszDest);
	void				WriteReturn(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiAt, int iDepth, bool bOnward, CChars* pszDest);
	void				WriteIf(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiAt, int iDepth, bool bOnward, CChars* pszDest);
	void				WriteRegion(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiAt, int iDepth, bool bOnward, CChars* pszDest);
	void				WriteRest(SIDEExitPass* psPass, CArrayIDEExitItems* pasItems, size uiFrom, int iDepth, bool bOnward, CChars* pszDest);
	void				AppendIf(SIDEExitPass* psPass, SIDEExitStatement* psIf, int iDepth, CChars* pszThen, CChars* pszElse, CChars* pszDest);
	void				AppendStart(SIDEExitPass* psPass, SIDEExitStatement* psReturn, CArrayIDEExitItems* pasItems, size uiItem, int iDepth, size uiFrom, CChars* pszDest);
	void				AppendTest(SIDEExitPass* psPass, bool bFinished, CChars* pszDest);
	void				AppendReturnLines(SIDEExitPass* psPass, SIDEExitStatement* psReturn, bool bBreak, bool bOnward, CArrayChars* paszDest);
	void				AppendStatementText(SIDEExitPass* psPass, SIDEExitStatement* psStatement, bool bOnward, CChars* pszDest);
	void				AppendReturnText(SIDEExitPass* psPass, SIDEExitStatement* psReturn, bool bOnward, CChars* pszDest);
	void				AppendNegated(SIDEExitPass* psPass, SIDEExitNegation* psNegation, CChars* pszDest);
	void				AppendLead(SIDEExitPass* psPass, SIDEExitItem* psItem, int iDepth, CChars* pszDest);
	void				AppendText(SIDEExitPass* psPass, size uiStart, size uiEnd, CChars* pszDest);
	static bool			IsOneIf(const char* szText, int iDepth);
	static void			AppendIndented(const char* szText, const char* szIndent, int iDepth, CChars* pszDest);
	static void			AppendAfterLine(const char* szText, int iDepth, CChars* pszDest);
};


bool	IsIDEConstantText(const char* szText);
bool	IsIDENumberText(const char* szText);


#endif // __IDE_SINGLE_EXIT_H__

