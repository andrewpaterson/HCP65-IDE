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
#ifndef __IDE_INLINE_FUNCTION_H__
#define __IDE_INLINE_FUNCTION_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/MenuContainer.h"
#include "IDECodeModel.h"
#include "IDERefactorUnit.h"
#include "IDEChangeSignature.h"
#include "IDESingleExit.h"


class CIDEContent;
class CIDEUsedNames;
struct SIDEUsedName;
struct SIDEInlineEditing;


//Which calls are inlined.
#define IDE_INLINE_ALL_AND_DELETE	0	//Every call, and the function taken out.
#define IDE_INLINE_ALL				1	//Every call; the function stays.
#define IDE_INLINE_THIS				2	//The call at the caret.

//What a piece of the function's body becomes where it is inlined.
#define IDE_INLINE_PARAMETER	0	//A parameter's name: the call's argument.
#define IDE_INLINE_MEMBER		1	//A member named alone: the call's object before it ("cTank." or "pcTank->").
#define IDE_INLINE_THIS_WORD	2	//this: the call's object.
#define IDE_INLINE_SCOPED		3	//A type or constant of the class named alone: the class's name before it.
#define IDE_INLINE_TEMPLATE		4	//A class template's parameter: the instance's argument at the call.
#define IDE_INLINE_OWN_PARAMETER	5	//A parameter the body changes: the variable it gets where it is inlined.
#define IDE_INLINE_OWN_VARIABLE		6	//A variable of its own: its name, or the one it gets where it is inlined.
#define IDE_INLINE_THIS_ARROW		7	//this->: the call's object before a member, as IDE_INLINE_MEMBER.

//Where a call is written.
#define IDE_CALL_IN_EXPRESSION	0	//Part of an expression.
#define IDE_CALL_STATEMENT		1	//A statement by itself: "Fill(3);".
#define IDE_CALL_ASSIGNED		2	//All of what a statement assigns: "x = Level();".
#define IDE_CALL_RETURNED		3	//All of what a statement returns: "return Level();".
#define IDE_CALL_HOISTED		4	//Part of an expression of a statement that always makes it, once: what it gives can go in a variable before the statement.

//What comes after a call that is a statement, when nothing does.
#define IDE_ENDS_NOTHING	0	//Something is after it.
#define IDE_ENDS_FUNCTION	1	//The function it is in, which returns nothing, ends: a return can be one there.
#define IDE_ENDS_LOOP		2	//The loop it is in goes round: a return can be a continue.


//A place in the function's body that is written differently where the body is inlined.
struct SIDEInlineReplace
{
	size	uiStart;	//In the definition's file's text.
	size	uiEnd;
	int		iKind;		//IDE_INLINE_.
	int		iIndex;		//Which parameter, or template parameter.
	bool	bOperand;	//It is an operand there: an argument of more than one thing goes in parentheses.
};


typedef CArrayTemplate<SIDEInlineReplace>	CArrayIDEInlineReplaces;


//A call of the function.
struct SIDEInlineCall
{
	CChars		szFileName;
	int32		iLine;				//Of the function's name in it, from 0.
	size		uiStart;			//The call, from its object to its ), in its file's text.
	size		uiEnd;
	CArrayChars	aszArguments;		//As they are written.
	CArrayInt	aiEffects;			//Whether each does something,
	CArrayInt	aiAddresses;		//and is the address of an object ("&cOther"), not what a class's own operator & gives.
	CChars		szObject;			//What it is called on, as it goes before a member: "cTank.", "pcTank->"; empty for none or this.
	CChars		szThis;				//...and as it stands for this: "&cTank", "pcTank", "&pTank" (a Ptr); "this" for none.
	bool		bObjectEffects;		//What it is called on does something (a call), so can't be written more than once.
	CChars		szObjectClass;		//The class of what it is called on, if that isn't this and is known.
	bool		bOutside;			//It isn't in a function of the class or of one that derives from it.
	CChars		szInClass;			//The class the function it is in is a member of, empty if it is of none.
	int			iContext;			//IDE_CALL_.
	size		uiStatement;		//The statement it is in: its line's start,
	size		uiStatementEnd;		//and its end.
	CChars		szIndent;			//The statement's indentation.
	CChars		szAssigned;			//IDE_CALL_ASSIGNED: what is assigned.
	bool		bWrapped;			//The function's returned expression needs parentheses here.
	bool		bComposed;			//While it is inlined: it is in another call's arguments, and is written there.
	size		uiDeclarations;		//Where the function's own variables' declarations go in the function the call is in,
	bool		bDeclarations;		//which has declarations there already.
	CArrayChars	aszNames;			//The names the function the call is in writes,
	CArrayChars	aszLocals;			//and those it declares: its parameters and variables.
	CArrayChars	aszInstance;		//The call's object's class template's arguments, if they are needed and known.
	bool		bSelected;			//It is the call at the caret.
	CChars		szVariable;			//IDE_CALL_HOISTED: a name for the variable what it gives goes in (Introduce Variable's).
	CArrayChars	aszOwnNames;		//While it is inlined: the variable each changed parameter gets here, empty for the others,
	CArrayChars	aszOwnVariables;	//and the name each of its variables gets here, empty for one that keeps its own.

	//For a function that returns before its end:
	int				iEnds;			//IDE_ENDS_.
	bool			bNegated;		//It is "return !Full();".
	bool			bBranch;		//It is all of the condition of an if that has no else and only leaves: szBranch ("return false;"),
	bool			bBranchOf;		//run where the call gives this.
	bool			bBranchCopied;	//...which may be written more than once.
	bool			bBranchLoop;	//...which is a break or a continue.
	CChars			szBranch;
	bool			bAssignedName;	//IDE_CALL_ASSIGNED: what is assigned is a name alone,
	bool			bAssignedLocal;	//of a variable of the function's own that the inlined body can't be reading.
	int				iReturns;		//What its returns become here: IDE_RETURNS_.
	const char*		szLeave;		//IDE_RETURNS_ENDED.
	bool			bOwnVariable;	//IDE_RETURNS_RESULT, assigned: they set szVariable, which is assigned after.
	SIDEExitPlan	sPlan;			//IDE_RETURNS_RESULT.
	CChars			szWhyNot;		//Why it stays a call; empty if it doesn't.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplatePtr<SIDEInlineCall>	CArrayIDEInlineCalls;


//What Inline Function found for the function at the caret.
struct SIDEFunctionInlining
{
	bool					bPossible;
	CChars					szWhyNot;
	SIDESignature			sSignature;			//Its declarations, definition and calls (Change Signature's).
	CChars					szFileName;			//The file its definition is in,
	SCPPSyntaxRange			sBody;				//and its body there.
	CChars					szClassKey;			//Its class, empty if it has none.
	CChars					szClassName;		//...as it is written before a type or constant of it.
	bool					bExpression;		//Its body is "return <expression>;": it can go wherever a call is.
	bool					bExits;				//cExit writes its body, and the places of its statements aren't set: it returns before its end, or is in braces.
	bool					bBraces;			//It declares something after its first statements: written in braces, which that ends in as it does in it.
	CIDESingleExit			cExit;
	CArrayChars				aszStatic;			//The names of its static variables that keep a value from one call to the next.
	bool					bVoid;				//It returns nothing.
	size					uiValue;			//What it returns: the expression of its last statement's return,
	size					uiValueEnd;			//in the definition's file's text; empty (both 0) if it returns nothing.
	bool					bValueEffects;		//...which does something.
	size					uiStatements;		//Its statements before that return, from the first's line to the last's end,
	size					uiStatementsEnd;	//after its own variables' declarations; empty if there are none.
	CChars					szBodyIndent;		//Their indentation.
	CArrayIDEInlineReplaces	asDeclarations;		//Its own variables' declarations' places, without indentation,
	CArrayChars				aszDeclared;		//and their names.
	CArrayChars				aszInner;			//The names of what is declared after those, or inside its statements.
	CArrayChars				aszVariables;		//The names in either, once each,
	CArrayInt				aiRenamable;		//and whether each can be written as another: every place it is named is known.
	CArrayChars				aszBodyNames;		//Every name its body writes.
	CArrayIDEInlineReplaces	asReplaces;			//In the order they are written.
	CArrayInt				aiParameterUses;	//How many times the body names each parameter.
	CArrayChars				aszOwnParameters;	//For each parameter: its name if the body changes it (it gets a variable), or empty,
	CArrayIDEFileRanges		asOwnTypes;			//and its type's place.
	CChars					szReturnType;		//What it returns, as a variable of it is declared; empty if one can't be (void, a reference),
	SIDEFileRange			sReturnType;		//and its place, whose uiStart and uiEnd have that alone.
	CArrayChars				aszTemplateParameters;	//Its class template's parameters' names, if its body names any.
	bool					bNamesMembers;
	CArrayIDEInlineCalls	apsCalls;
	bool					bSelectedCall;		//The caret is on a call of it.

	void	Init(void);
	void	Kill(void);
};


//IntelliJ's Inline Method (Ctrl+Alt+N on a function, the same key as Inline Variable; Refactorings.txt, 10): the
//function's body is written where it is called, at every call or at the one at the caret, and the function taken
//out if asked.
//
//A function whose body is "return <expression>;" goes wherever a call of it is: the call becomes the expression, in
//parentheses where what it is written into would take it apart.  One with statements goes only where its call is a
//statement by itself, or all of what a statement assigns or returns: the statements are written there, at that
//statement's indentation, and what it returned is assigned, returned, or dropped.  Its own variables' declarations
//go with the declarations of the function it is inlined into; one whose name that function uses, or that would hide
//what the call names, is numbered where the body names it (ReadVariables).
//
//A call of one with statements that is part of a bigger expression is taken out of it: the statements are written
//before the statement the call is in, what it returned is assigned to a variable (named as Introduce Variable would
//name it, declared with the function's declarations), and the variable is written where the call was.  Only where
//the statement always makes the call, and once: an expression's statement, a return, an if's condition, in braces
//and on a line of its own; not after && or ||, in the arms of ?:, after a comma, or in a loop's condition.  The
//function's statements run before the rest of that statement, then.
//
//A parameter the body changes (passed by value) gets a variable of its own where it is inlined, with the parameter's
//name (numbered if the function it goes into has the name), declared with that function's declarations and given
//the argument before the statements.  One passed by reference is the argument itself, as the others are.
//
//In the body, each parameter becomes the call's argument (in parentheses where it is more than one thing and is an
//operand; "->" on one given as an object's address is "." on the object, unless its class has an operator & of its
//own); a member named alone gets the call's object before it ("cTank.miLevel", "pcTank->Fill()"), this becomes
//the object's address (what its class's own "->" gives, for a Ptr), and a type or constant of the class gets the
//class's name, as a static member does where the call is outside the class and on no object.  A class template's
//member inlined where the call isn't in the template has the template's parameters replaced by the instance's
//arguments there, which the compiler gives from the object's type (T3).  The types of the variables declared for it
//there, a changed parameter's and what it returns, are written in the same way.
//
//One that returns before its end is written with one exit (CIDESingleExit), its returns setting what the call's value
//goes in; or with its returns as they are, or as what leaves there, where the call is the last thing its function or
//its loop does (ChooseReturns).
//
//A file other than the function's own that its body goes into is given the #includes the body needs there: the
//solution's header for each thing the body names, macros too, that nothing the file #includes reaches
//(CIDEUsedNames), and the <> #includes of the function's own file that bring what is the compiler's.
//
//Refused: a virtual function, a recursive one, a constructor, destructor or operator, a function template, one that
//takes any number of arguments ("...").  Shown first as Problems Detected: a call that is part of an expression it
//can't be taken out of, where the function has statements (it stays a call, and the function isn't taken out), and
//one whose returns can't be written there (a macro makes one, or an #if is in the body); an argument that does
//something and would be written more than once, or not at all, or after a return that may stop it being run; a
//member that isn't public, of any class, named where the call is in no function that can name it; one of its
//variables that would be numbered but that a macro names; a thing only its own source file has (a static function, a
//type or a #define there), where the call is in another file, or that its file declares after the call; a static
//variable that keeps its value, unless there is one call and the function is taken out; a name in its body that is
//another where the call is, a variable of the function there or a member of its class; and, where it is to be taken out,
//a place it is named without being called.
class CIDEInlineFunction : public CIDEFeature
{
CONSTRUCTABLE(CIDEInlineFunction);
DESTRUCTABLE(CIDEInlineFunction);
protected:
	Ptr<CDialog>		mpDialog;  //While it is shown.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	bool	ShowInline(void);
	bool	FindInlining(SIDEFunctionInlining* psDest);
	void	FindConflicts(SIDEFunctionInlining* psInlining, int iMode, CArrayChars* paszDest);
	bool	Inline(SIDEFunctionInlining* psInlining, int iMode, CChars* pszStatus = NULL);
	char*	PrintInlining(SIDEFunctionInlining* psInlining, CChars* pszDest);
	void	AppendBody(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, const char* szText, size uiStart, size uiEnd, CChars* pszDest);

protected:
	void	AppendClassName(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, CChars* pszDest);
	bool	IsReturnDeclared(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall);
	bool	IsInstanceNamed(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall);
	bool	Refuse(SIDEFunctionInlining* psDest, const char* szWhyNot);
	static bool	IsExceptionSpecified(CCPPSyntaxFunctionDefinition* pcFunction);
	bool	ReadBody(CIDERefactorUnit* pcUnit, SIDESignatureSite* psSite, const char* szText, SIDEFunctionInlining* psDest, CCPPSyntax** ppcValue);
	void	ReadStatics(CIDERefactorUnit* pcUnit, CCPPSyntaxCompoundStatement* pcBody, const char* szText, SIDEFunctionInlining* psDest);
	void	ReadReplaces(CIDERefactorUnit* pcUnit, SIDESignatureSite* psSite, const char* szText, SIDEFunctionInlining* psDest);
	void	AddReplace(SIDEFunctionInlining* psDest, size uiStart, size uiEnd, int iKind, int iIndex, bool bOperand);
	bool	ReadCall(SIDESignatureCall* psCall, CCPPSyntax* pcValue, SIDEFunctionInlining* psDest, int iCaretLine, const char* szCaretFile);
	CCPPSyntaxCallExpression*		FindCallNode(CIDERefactorUnit* pcUnit, SIDESignatureCall* psCall, CCPPSyntax** ppcCallee);
	SIDEInlineCall*					NewInlineCall(SIDESignatureCall* psCall, const char* szFile, SCPPSyntaxRange* psRange, int iCaretLine, const char* szCaretFile);
	CCPPSyntax*						GetAddressed(CCPPSyntax* pcExpression);
	bool							IsObjectAddress(CIDERefactorUnit* pcUnit, CCPPSyntax* pcExpression);
	bool							AsksAddress(CCPPSyntaxCallExpression* pcCall, CCPPSyntax* pcCallee);
	bool							AsksPointer(SIDEFunctionInlining* psInlining, CCPPSyntax* pcCallee);
	bool							IsAddressArrow(CCPPClass* pcClass);
	CCPPSyntaxMemberExpression*		ReadCallObject(CIDERefactorUnit* pcUnit, const char* szFile, CCPPSyntax* pcCallee, SIDEInlineCall* psInline);
	void							ReadCallContext(CIDERefactorUnit* pcUnit, const char* szFile, CCPPSyntaxCallExpression* pcCall, CCPPSyntax* pcValue, SIDEInlineCall* psInline);
	CCPPSyntaxFunctionDefinition*	ReadCallingFunction(CIDERefactorUnit* pcUnit, const char* szFile, SIDESignatureCall* psCall, CCPPSyntaxCallExpression* pcCall, SIDEFunctionInlining* psDest, SIDEInlineCall* psInline);
	void							SuggestCallVariable(CIDERefactorUnit* pcUnit, CCPPSyntaxCallExpression* pcCall, bool bInFunction, SIDEFunctionInlining* psDest, SIDEInlineCall* psInline);
	void							ReadInstanceArguments(CIDERefactorUnit* pcUnit, CCPPSyntaxMemberExpression* pcMember, SIDEInlineCall* psInline);
	void							ReadCallExits(CIDERefactorUnit* pcUnit, const char* szFile, CCPPSyntaxCallExpression* pcCall, CCPPSyntaxFunctionDefinition* pcFunction, SIDEFunctionInlining* psDest, SIDEInlineCall* psInline);
	int								FindCallEnds(CIDERefactorUnit* pcUnit, CCPPSyntax* pcStatement, CCPPSyntaxFunctionDefinition* pcFunction);
	void							ReadCallBranch(CIDERefactorUnit* pcUnit, const char* szFile, CCPPSyntax* pcCall, SIDEFunctionInlining* psDest, SIDEInlineCall* psInline);
	void							ReadVariables(CIDERefactorUnit* pcUnit, SIDESignatureSite* psSite, const char* szText, SIDEFunctionInlining* psDest);
	bool							IsVariableTaken(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, size uiVariable);
	const char*						FindHidden(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, size uiInner);
	bool							IsDeclared(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, const char* szName);
	bool							IsOwnVariable(CIDERefactorUnit* pcUnit, CCPPSyntaxFunctionDefinition* pcFunction, SIDEInlineCall* psInline);
	void							ChooseReturns(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall);
	bool	IsInlined(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, int iMode);
	void	AppendPlace(SIDEInlineCall* psCall, CChars* pszDest);
	size	FindOtherFiles(SIDEFunctionInlining* psInlining, int iMode, CArrayIDEInlineCalls* papsCalls);
	void	FindBodyNames(SIDEFunctionInlining* psInlining, CIDEUsedNames* pcNames);
	void	FindTypeNames(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, CIDEUsedNames* pcNames);
	void	FindFileConflicts(SIDEFunctionInlining* psInlining, CIDEUsedNames* pcNames, int iMode, CArrayChars* paszDest);
	SIDEUsedName*	FindNotPublic(SIDEFunctionInlining* psInlining, CIDEUsedNames* pcNames, SIDEInlineCall* psCall);
	void			FindCaptured(SIDEFunctionInlining* psInlining, CIDEUsedNames* pcNames, SIDEInlineCall* psCall, CArrayChars* paszDest);
	void	AddNeededIncludes(SIDEInlineEditing* psEditing, int iMode);
	void	KeepNestedCalls(SIDEFunctionInlining* psDest);
	void	ComposeNestedCalls(SIDEFunctionInlining* psInlining, int iMode, CIDEFileEdits* pcFiles, const char* szDefinition);
	void	AddDeclaration(CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts, SIDEInlineCall* psCall, const char* szFile, const char* szDeclaration);
	void	InlineCall(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, int iMode);
	void	NameOwnVariables(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall);
	void	InlineStatements(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile, CChars* pszValue);
	void	InlineExits(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile);
	void	AppendOwnParameters(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, CChars* pszText);
	void	AppendInlinedStatements(SIDEFunctionInlining* psInlining, SIDEInlineCall* psCall, const char* szDefinition, CChars* pszText);
	void	NameReturned(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, CChars* pszVariable);
	void	PlaceHoisted(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, CChars* pszText, CChars* pszVariable);
	void	PlaceReturned(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile, CChars* pszValue, CChars* pszText);
	void	PlaceStatements(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile, CChars* pszText);
	void	DeclareInlineVariables(SIDEInlineEditing* psEditing, SIDEInlineCall* psCall, const char* szFile, const char* szVariable);
	void	PlaceHoistsAndDeclarations(SIDEInlineEditing* psEditing);
	bool	TakeOutFunction(SIDEInlineEditing* psEditing, int iMode);
	void	ShowInlinedStatus(SIDEInlineEditing* psEditing, bool bDeleted, bool bOverlap, CChars* pszStatus);
};


#endif // __IDE_INLINE_FUNCTION_H__

