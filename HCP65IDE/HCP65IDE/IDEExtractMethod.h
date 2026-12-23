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
#ifndef __IDE_EXTRACT_METHOD_H__
#define __IDE_EXTRACT_METHOD_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayTemplate.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/Label.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/Table.h"
#include "WindowLib/TextField.h"
#include "IDECodeModel.h"
#include "IDERefactorUnit.h"
#include "IDEChangeSignature.h"
#include "IDELiterals.h"


class CIDEContent;
struct SIDECaretContext;


//What a variable of the function is to the new function.
#define IDE_EXTRACT_NONE		0	//Nothing: the selection doesn't name it.
#define IDE_EXTRACT_VALUE		1	//A parameter: the selection reads what it had.
#define IDE_EXTRACT_REFERENCE	2	//A reference parameter: the selection changes it and it is used afterwards (or it is an object).
#define IDE_EXTRACT_RETURNED	3	//What the new function returns: the one variable the selection changes that is used afterwards.
#define IDE_EXTRACT_MOVED		4	//Its own variable: only the selection uses it, and its declaration goes with it.
#define IDE_EXTRACT_DECLARED	5	//Its own variable too, declared again: the selection gives it a value first, and no one reads that after.


//A variable (or parameter) of the function the selection is in, as the selection uses it (Refactorings.txt, F3: flow
//over the syntax, which says more is used than is where it can't tell).
struct SIDEExtractVariable
{
	CChars	szKey;
	CChars	szName;
	CChars	szBefore;			//Its declaration to its name: "int", "char*", "CChars".
	CChars	szAfter;			//...and after its name: "[64]".
	int32	iDeclaredToken;		//Where it is declared, for their order.
	bool	bObject;			//Its type is a class's, not a pointer to one: it is given by reference, never copied.
	bool	bArray;
	bool	bDeclaredInside;	//The selection declares it.
	bool	bHasValue;			//It can have a value before the selection: a parameter, one its declaration gives a value, or one named before.
	bool	bReadInside;		//The selection reads it before anything in the selection is sure to have given it a value.
	bool	bWrittenInside;
	bool	bUsedInside;
	bool	bUsedBefore;
	bool	bUsedAfter;			//After the selection, or around it in a loop the selection is in.
	bool	bAlone;				//Its declaration declares nothing else, so it can be taken out:
	size	uiDeclaration;		//the declaration's statement, in the file's text.
	size	uiDeclarationEnd;
	size	uiName;				//Where its name starts there,
	CChars	szDeclaration;		//and the declaration to the end of its declarator, as it is written: "int\t\tiLow", "char\tsz[8]".
	bool	bConstructed;		//Its value there can't be an assignment: (3), {1, 2}, an object's or an array's.
	bool	bDeclaredBefore;		//The selection declares it and it is used after it, but it isn't returned: it is declared before the
								//call, and given to the new function by reference.
	int		iRole;				//IDE_EXTRACT_.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SIDEExtractVariable>	CArrayIDEExtractVariables;


//What Extract Method found for the active editor's selection.  Positions are in the editor's text as it is.
struct SIDEExtraction
{
	bool						bPossible;
	CChars						szWhyNot;
	CChars						szFileName;
	bool						bExpression;		//An expression is selected, not statements.
	CChars						szType;				//Then: its type, which the new function returns.
	size						uiStart;			//What is replaced by the call: the expression, or the statements' lines
	size						uiEnd;				//(from the first one's indentation to the last one's end).
	CChars						szIndent;			//The statements' indentation.
	CArrayIDEExtractVariables	asVariables;		//In the order they are declared.
	bool						bReturns;			//The selection ends by returning from the function: so does the call.
	CChars						szFunctionReturn;	//What the function it is in returns, as it is written.
	SIDESignatureSite			sFunction;			//The function it is in, as its definition is written.
	CChars						szClassKey;			//Its class, empty if it has none.
	CChars						szQualifier;		//What its name is written after: "CTank::", "CList<M>::", or nothing.
	CChars						szTemplateArguments;	//A function template's parameters as a call names them, "<M>"; empty otherwise.
	bool						bBefore;			//The new function is defined before the one it is in (a function of no class is
													//declared nowhere else), not after it.
	CArrayChars					aszUsed;			//The names the file writes.
	CChars						szSuggested;		//A name for it (SuggestName); empty if nothing gives one.
	bool						bCanBeStatic;		//It is a class's and the selection uses nothing of the object: the new function can be static.
	bool						bPointers;			//Asked for: what the new function is given by reference it is given by pointer ("int* piLow"),
													//the statements' uses of it rewritten (*piLow) and the call giving its address.
	bool						bStatic;			//Asked for, where bCanBeStatic: the new function is static.
	bool						bCompiled;			//Asked for: refused if a file it changes wouldn't compile.
	CArrayIDELiteralParameters	asLiterals;			//Its parameters in place of literals that are others in its copies, by their uiPlace.

	void	Init(void);
	void	Kill(void);
};


//Another place the selection's statements (or its expression) are written, the variables' names apart:
//Extract Method can make it a call of the new function too.
struct SIDEExtractDuplicate
{
	SIDEExtraction	sExtraction;	//What Extract Method finds for it, where it is.
	CArrayChars		aszNames;		//What it calls each of the selection's variables, by their number; empty for one it doesn't name.
	int32			iLine;			//Its first line, from 0.
	bool			bChosen;		//It is made a call.
	size			uiPlace;		//Of the places FindRuns was given, which it is.
	CArrayIDELiteralDifferences	asLiterals;	//Its literals that aren't the selection's.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplatePtr<SIDEExtractDuplicate>	CArrayIDEExtractDuplicates;


//Statements written in several places, which may be in several files, made one function (CIDEExtractMethod::FindRuns).
struct SIDEExtractRuns
{
	SIDEExtraction				sExtraction;	//From the place it is made from,
	size						uiPlace;		//which of those given it is,
	CChars						szFrom;			//and as the dialog says it ("Line 44, in CMixer::Blend"),
	CArrayIDEExtractDuplicates	apsDuplicates;	//the others that can be calls of it,
	CArrayChars					aszLeft;		//and those that can't, and why.

	void	Init(void);
	void	Kill(void);
};


//IntelliJ's Extract Method (Ctrl+Alt+M; Refactorings.txt, 9): the selected statements, or expression, become a
//function, and a call of it is written where they were.
//
//What the function is given and gives back is worked out from how the selection uses the function's variables and
//parameters (F3).  One the selection reads is a parameter; one it changes that is used afterwards is what it returns
//("iSum = Sum(iA, iB);"), or, if there is more than one of those, each is a reference parameter; an object (a
//variable whose type is a class) is always given by reference, never copied.  One of those that the selection declares
//is declared before the call instead, its value there made an assignment in the new function; it is refused where that
//value can't be one ("CTank cTank(3);").  One that only the selection uses is
//the new function's own, and its declaration goes with it; one the selection gives a value first, that nothing reads
//afterwards, is declared again in the new function.  A variable counts as read by the selection unless a statement of
//the selection itself (not one inside an if or a loop) assigns it before anything reads it; and as used afterwards
//if anything after the selection names it, or, where the selection is in a loop, anything in the loop.
//
//A selection that ends by returning from the function becomes "return Name(...);"; one that returns part of the way
//through, or leaves by break, continue or goto, is refused: it has more than one way out.
//
//In a member function the new function is a member: declared at the end of the class's protected part and defined
//after the function it came from, with the class's name (and a class template's template<...>) written as that
//function writes them (T4); const if that function is.  A function of no class gets one defined just before it.  From
//a function template the new function is a template of the same parameters, and the call names them.
//
//A name is suggested for it, selected in the dialog so typing replaces it: Get and what it returns ("iSum" gives GetSum,
//"bFull" gives IsFull), otherwise the one call it makes with what that is called on ("mcGauge.Fill(3)" gives FillGauge).
//
//DuplicatedCode's finding of a run of statements is fixed by it too (FindRuns): the places are the finding's, in
//whatever files, and the one the most others can be calls of is what the function is made from.  Where their literals
//differ the function is given a parameter in place of them (IDELiterals.h).  The other places a selection is written may
//differ in them too: Duplicates Detected shows those unticked, as the function has parameters for the ones ticked
//(GiveLiterals).
class CIDEExtractMethod : public CIDEFeature
{
CONSTRUCTABLE(CIDEExtractMethod);
DESTRUCTABLE(CIDEExtractMethod);
protected:
	Ptr<CDialog>		mpDialog;  //While it is shown.
	Ptr<CTextField>		mpNameField;
	Ptr<CLabel>			mpSignature;
	Ptr<CLabel>			mpError;
	Ptr<CTable>			mpLiterals;  //The parameters in place of literals that differ, if there are any.
	Ptr<CCheckBox>		mpPointersBox;  //"Pass what it changes by pointer", where it is given anything by reference.
	Ptr<CCheckBox>		mpStaticBox;  //"Static", for a class's function that can be.
	Ptr<CTable>			mpDuplicates;  //Duplicates Detected's places, where ticking one can give the function a parameter.
	SIDEExtraction*		mpsShown;  //What the dialog is extracting.  Not held.
	CArrayIDEExtractDuplicates*	mpapsShown;  //The places Duplicates Detected shows.  Not held.
	const char*			mszShown;  //The function's name in the signature shown.  Not held.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddEditorItems(Ptr<CMenuContainer> pRefactor);
	void	AddContextActions(SIDECaretContext* psContext);
	bool	CanExtract(void);
	bool	ShowExtract(void);
	bool	ShowExtraction(SIDEExtraction* psExtraction, SIDEExtractRuns* psRuns);
	bool	FindExtraction(SIDEExtraction* psDest);
	bool	FindExtractionIn(const char* szFileName, const char* szText, size uiStart, size uiEnd, SIDEExtraction* psDest);
	bool	FindRuns(CArrayIDEFileRanges* pasPlaces, SIDEExtractRuns* psDest);
	const char*	GetNameProblem(SIDEExtraction* psExtraction, const char* szName);
	bool	Extract(SIDEExtraction* psExtraction, const char* szName, CChars* pszStatus = NULL, CArrayIDEExtractDuplicates* papsDuplicates = NULL);
	size	FindDuplicates(SIDEExtraction* psExtraction, CArrayIDEExtractDuplicates* papsDest);
	void	KillDuplicates(CArrayIDEExtractDuplicates* papsDuplicates);
	bool	GiveLiterals(SIDEExtraction* psExtraction, CArrayIDEExtractDuplicates* papsDuplicates);
	bool	ChooseDuplicates(SIDEExtraction* psExtraction, const char* szName, CArrayIDEExtractDuplicates* papsDuplicates);
	void	AppendSignature(SIDEExtraction* psExtraction, const char* szName, bool bQualified, CChars* pszDest);
	void	AppendCall(SIDEExtraction* psExtraction, const char* szName, CChars* pszDest);
	char*	PrintExtraction(SIDEExtraction* psExtraction, CChars* pszDest);

protected:
	bool	ApproveName(void);
	bool	Refuse(SIDEExtraction* psDest, const char* szWhyNot);
	bool	FindFunction(CIDERefactorUnit* pcUnit, CCPPSyntaxFunctionDefinition* pcFunction, const char* szText, SIDEExtraction* psDest);
	void	FindVariables(CIDERefactorUnit* pcUnit, CCPPSyntaxFunctionDefinition* pcFunction, CCPPSyntax* pcBlock, int32 iFirst, int32 iLast, const char* szText, SIDEExtraction* psDest);
	void	ChooseRoles(SIDEExtraction* psDest);
	void	SuggestName(CIDERefactorUnit* pcUnit, CCPPSyntax* pcExpression, CCPPSyntaxCompoundStatement* pcBlock, size uiFirst, size uiLast, SIDEExtraction* psDest);
	bool	AppendCallName(CIDERefactorUnit* pcUnit, CCPPSyntax* pcCall, CChars* pszDest);
	void	AppendReturnType(SIDEExtraction* psExtraction, CChars* pszDest);
	void	AppendParameters(SIDEExtraction* psExtraction, bool bNamesOnly, CChars* pszDest);
	bool	IsPointer(SIDEExtraction* psExtraction, SIDEExtractVariable* psVariable);
	bool	HasPointers(SIDEExtraction* psExtraction, bool bIfAsked);
	bool	HasDeclaredBefore(SIDEExtraction* psExtraction);
	void	AppendDeclaredBefore(SIDEExtraction* psExtraction, CChars* pszDest);
	const char*	FindDeclaredBeforeRefusal(SIDEExtractVariable* psVariable);
	bool	FindObjectUse(SIDEExtraction* psDest, const char* szText);
	bool	AppendChangedBody(SIDEExtraction* psExtraction, CChars* pszSelected, CChars* pszWhyNot);
	void	ShowSignature(void);
	void	TickChanged(CCheckBox* pcBox);
	void	DuplicatesChanged(CTable* pcTable);
	bool	ApproveDuplicates(void);
	void	LiteralsChanged(CTable* pcTable);
	bool	IsDuplicate(SIDEExtraction* psExtraction, SIDEExtractDuplicate* psDuplicate, CChars* pszWhyNot);
	bool	IsSameUse(SIDEExtraction* psExtraction, SIDEExtraction* psOther);
	void	FindUsed(SIDEExtraction* psExtraction, CArrayChars* paszKeys);
	bool	MatchRuns(CArrayIDEFileRanges* pasPlaces, SIDEExtractDuplicate* psFrom, SIDEExtractDuplicate* psOther, CIDERefactorUnits* pcUnits, CIDERefactorUnits* pcChecked, CChars* pszWhyNot);
	void	FindDuplicateLiterals(SIDEExtraction* psExtraction, CArrayIDEExtractDuplicates* papsDuplicates, int32 iFirst, int32 iTokens, CArrayInt* paiFirsts);
	void	DropDuplicate(CArrayIDEExtractDuplicates* papsDuplicates, CArrayInt* paiFirsts, size uiIndex);
	void	ChooseLiterals(CArrayIDEExtractDuplicates* papsFound, size uiFrom, CArrayChars* paszUsed, CArrayIDELiteralParameters* pasDest, CArrayInt* paiLeft);
	void	AppendDuplicatePlace(SIDEExtractDuplicate* psDuplicate, const char* szFile, CChars* pszDest);
	void	AppendDuplicatesFound(size uiSame, size uiLiterals, CChars* pszDest);
	Ptr<CTable>	AddDuplicatesTable(CArrayIDEExtractDuplicates* papsDuplicates, const char* szFile);
	void	ReadDuplicatesTable(Ptr<CTable> pTable, CArrayIDEExtractDuplicates* papsDuplicates);
	void	AppendDuplicateCall(SIDEExtraction* psExtraction, SIDEExtractDuplicate* psDuplicate, const char* szName, CChars* pszDest);
	void	ShowMethodProblem(const char* szWhy, const char* szEnd, CChars* pszStatus);
	bool	MakeMethodBody(SIDEExtraction* psExtraction, const char* szText, CIDETextEdits* pcEdits, CChars* pszBody, CChars* pszStatus);
	void	AppendBodyStatements(SIDEExtraction* psExtraction, CChars* pszSelected, CChars* pszBody);
	bool	ApplyBodyTemplate(SIDEExtraction* psExtraction, const char* szName, CChars* pszBody, CChars* pszBanner, CChars* pszStatus);
	void	MakeMethodDefinition(SIDEExtraction* psExtraction, const char* szName, const char* szText, const char* szBody, const char* szBanner, bool bStatic, CChars* pszDest);
	void	AppendDefinitionInClass(SIDEExtraction* psExtraction, const char* szName, const char* szText, const char* szBody, bool bStatic, CChars* pszDest);
	void	InsertMethodDefinition(SIDEExtraction* psExtraction, const char* szText, CIDETextEdits* pcEdits, CChars* pszDefinition);
	void	DeclareMethod(SIDEExtraction* psExtraction, const char* szName, bool bStatic, CIDEFileEdits* pcFiles);
	void	MakeMethodCall(SIDEExtraction* psExtraction, const char* szName, CChars* pszCall);
	size	ReplaceDuplicates(SIDEExtraction* psExtraction, const char* szName, CIDEFileEdits* pcFiles, CArrayIDEExtractDuplicates* papsDuplicates);
};


#endif // __IDE_EXTRACT_METHOD_H__

