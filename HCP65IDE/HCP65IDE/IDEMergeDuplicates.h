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
#ifndef __IDE_MERGE_DUPLICATES_H__
#define __IDE_MERGE_DUPLICATES_H__
#include "StandardLib/Object.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/Table.h"
#include "IDEFeature.h"
#include "IDELiterals.h"
#include "IDERefactorUnit.h"
#include "IDESignatures.h"


class CIDEContent;
class CIncludeGraph;


//One of the functions whose bodies are the same.
struct SIDEMergeCopy
{
	CChars				szKey;
	SIDESignature		sSignature;
	SIDESignatureSite*	psDefinition;	//The signature's own, with the body; not held.
	CChars				szScope;		//The class or namespace it is in, empty for none.
	bool				bClass;			//It is a class.
	bool				bStatic;		//Declared static: a class's function with no object, or a file's own.
	bool				bVirtual;		//Declared virtual, or it overrides or is overridden.
	bool				bConst;
	int32				iAccess;		//IDE_ACCESS_.
	CArrayChars			aszTypes;		//Its parameters' types, as its key has them,
	CArrayChars			aszParameters;	//and their names.
	CArrayChars			aszLocals;		//Its parameters and variables.
	int32				iFirst;			//Its body's {, by its token in its file's unit,
	int32				iTokens;		//and how many tokens to its }.
	CArrayChars			aszSymbols;		//Each of those tokens' symbol's key, empty for one that names none (or a local).
	CArrayChars			aszUsed;		//The names in its body, which a parameter it is given can't have.
	CArrayIDELiteralParameters	asLiterals;	//If it is the one kept, those it is given in place of its literals, by the copies.
	CChars				szWhyNot;		//Why it can be neither kept nor merged; empty if it can.
	CChars				szWhyStays;		//Why it can't be deleted, only made a call; empty if it can.
	bool				bChosen;		//It is merged into the kept one, if it can be.

	void	Init(const char* szSymbol);
	void	Kill(void);
};


typedef CArrayTemplatePtr<SIDEMergeCopy>	CArrayIDEMergeCopies;


//What merging one copy into another would take.
struct SIDEMergePair
{
	CChars		szWhyNot;		//Why it can't be; empty if it can.
	CChars		szWhyStays;		//Why it is made a call of the kept one and not deleted; empty if it is deleted.
	CArrayInt	aiArguments;	//For each of the kept one's parameters, the copy's that is given for it.
	CArrayIDELiteralDifferences	asLiterals;	//The literals that differ between their bodies.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplatePtr<SIDEMergePair>	CArrayIDEMergePairs;


//How a call of a copy is made one of the kept function.
struct SIDEMergeCall
{
	size	uiStart;		//The name it calls it by, in its file's text (with the scopes written before it, where they change),
	size	uiEnd;
	CChars	szName;			//and what is written there.
	size	uiArguments;	//From after its ( to its ), if they change,
	size	uiArgumentsEnd;
	bool	bArguments;
	CChars	szArguments;	//and theirs.

	void	Init(void);
	void	Kill(void);
};


//The copies, and what merging each into each other would take.
struct SIDEMerging
{
	bool					bPossible;	//At least one copy can be merged into the kept one.
	CChars					szWhyNot;
	CArrayIDEMergeCopies	apsCopies;
	CArrayIDEMergePairs		apsPairs;	//By the kept one, and then by the copy.
	size					uiKept;		//The one suggested, or chosen.

	void			Init(void);
	void			Kill(void);
	SIDEMergeCopy*	GetKept(void);
	SIDEMergePair*	GetPair(size uiKeep, size uiCopy);
	bool			IsMerged(size uiCopy);
	bool			IsDeleted(size uiCopy);
};


//Functions whose bodies are the same made one: one is kept, and each of the others is deleted and its callers call the
//kept one, or, where that can't be, its body becomes a call of it.  What DuplicatedCode's finding of whole bodies is
//fixed by.
//
//Two bodies are the same as CIDEDuplicateMatcher matches them, and each name that isn't a local is the same symbol of
//the index in both: written the same isn't enough ("miCount" is another field in another class).
//
//Where their literals differ the kept one is given a parameter in place of them (IDELiterals.h), after its others, and
//each copy's callers, and its own, give it theirs.  One that something other than calls names, or that has default
//values, can't be the one kept then.  The parameters' names are the dialog's to change, so Fix All, which shows none,
//leaves such a copy (FindMerging's bLiterals).
//
//The kept one's parameters are each given the copy's parameter that has its place in the body, which must be of the
//same type; one the body never names is given one of the copy's of its type that is left over.
//
//Any copy could be the one kept: each is tried (ComparePair), and the one that most can be merged into is suggested,
//then the one that most of those can be deleted for, then the one with the most calls.
//
//Refused: a constructor, a destructor, an operator, a template, a function that takes any number of arguments, one
//with an #if in its body, or a static variable (each copy has its own).  Only made a call: a virtual function, one
//whose address is taken or that a documentation page, assembly or a unit that doesn't parse names, and one whose
//callers can't call the kept one as they are.
//
//The change is checked by compiling each file as it would be before any is changed; if the callers wouldn't, every copy
//is made a call instead.  It is one undo.
//
//From the caret (Refactor, Merge Duplicates) the copies are every function with the body of the one it is on; from a
//finding, those the finding has (CIDEFindingFixes::MergeDuplicates).  Either way the findings kept that it fixes are
//resolved (CIDEFindingFixes::ForgetMerged).
//Design page: Docs/ide/design/refactoring.md
class CIDEMergeDuplicates : public CIDEFeature
{
CONSTRUCTABLE(CIDEMergeDuplicates);
DESTRUCTABLE(CIDEMergeDuplicates);
protected:
	CIDERefactorUnits	mcUnits;  //The files parsed while the copies are compared, or merged.
	CIDERefactorUnits	mcChecked;  //Those of copies whose literals differ, checked for the literals' types.
	Ptr<CDialog>		mpDialog;  //While it is shown.
	Ptr<CComboBox>		mpKept;
	Ptr<CTable>			mpCopies;
	Ptr<CTable>			mpLiterals;  //The kept one's new parameters; NULL if no copy's literals differ.
	Ptr<CLabel>			mpError;
	SIDEMerging*		mpsShown;  //What the dialog is merging.  Not held.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	bool	FindMerging(CArrayChars* paszKeys, SIDEMerging* psDest, bool bLiterals = true);
	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddEditorItems(Ptr<CMenuContainer> pRefactor);
	bool	ShowAtCaret(void);
	bool	Merge(SIDEMerging* psMerging, CChars* pszStatus = NULL);
	bool	ShowMerging(SIDEMerging* psMerging);
	char*	PrintMerging(SIDEMerging* psMerging, CChars* pszDest);
	void	AppendPlan(SIDEMerging* psMerging, size uiCopy, CChars* pszDest);
	void	AppendDeleted(size uiCalls, CChars* pszDest);
	void	AppendCopy(SIDEMergeCopy* psCopy, CChars* pszDest);

protected:
	bool	ReadCopy(const char* szKey, SIDEMergeCopy* psCopy);
	void	ReadDeclarations(SIDEMergeCopy* psCopy);
	bool	ReadBody(SIDEMergeCopy* psCopy);
	void	FindWhyStays(SIDEMergeCopy* psCopy);
	void	ComparePair(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CIncludeGraph* pcGraph, bool bLiterals, SIDEMergePair* psPair);
	bool	CompareBodies(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CArrayChars* paszNames, bool bLiterals, SIDEMergePair* psPair);
	bool	CompareLiterals(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, bool bLiterals, SIDEMergePair* psPair);
	void	AppendLiterals(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CChars* pszDest);
	bool	PairParameters(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CArrayChars* paszNames, SIDEMergePair* psPair);
	bool	IsSameReturn(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy);
	bool	CanCall(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CChars* pszWhyNot);
	bool	CanSee(SIDEMergeCopy* psKept, const char* szFileName, int32 iLine, const char* szInClass, CIncludeGraph* pcGraph, CArrayChars* paszHeaders, CChars* pszWhyNot);
	void	FindPairStays(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CIncludeGraph* pcGraph, SIDEMergePair* psPair);
	bool	HasOverload(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, size uiMore = 0);
	bool	IsHiddenBelow(SIDEMergeCopy* psKept);
	bool	IsNamedIn(const char* szScope, const char* szName);
	bool	IsHiddenIn(SIDEMergeCopy* psKept, const char* szClass);
	bool	FindCallClass(SIDESignatureCall* psCall, CIDERefactorUnit* pcUnit, CChars* pszClass);
	void	AppendKeptName(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, CChars* pszDest);
	bool	ChangeCall(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, SIDEMergePair* psPair, SIDESignatureCall* psCall, const char* szText, SIDEMergeCall* psDest, CChars* pszWhyNot);
	bool	ChangeArguments(SIDEMergeCopy* psKept, SIDEMergeCopy* psCopy, SIDEMergePair* psPair, SIDESignatureCall* psCall, const char* szText, SIDEMergeCall* psDest, CChars* pszWhyNot);
	bool	IsProjectUsed(const char* szFileName, const char* szHeader, CIncludeGraph* pcGraph);
	void	ChooseLiterals(SIDEMerging* psMerging);
	void	ChooseKept(SIDEMerging* psMerging);
	bool	CanMerge(void);
	void	KeptChanged(CComboBox* pcKept);
	void	ShowPlans(void);
	void	ReadTicks(void);
	bool	ApproveNames(void);
	void	FindNeeded(SIDEMerging* psMerging);
	bool	MakeEdits(SIDEMerging* psMerging, CIDEFileEdits* pcFiles, CChars* pszWhyNot);
	void	InsertLiterals(SIDEMergeCopy* psKept, size uiCopy, SIDESignatureCall* psCall, const char* szText, CIDETextEdits* pcEdits);
	bool	TakeOutCopy(SIDEMergeCopy* psCopy, CIDEFileEdits* pcFiles, CChars* pszWhyNot);
	void	ChangeCalls(SIDEMerging* psMerging, size uiCopy, CIDEFileEdits* pcFiles, CArrayChars* paszFiles, CChars* pszWhyNot);
	void	MakeBodyCall(SIDEMerging* psMerging, size uiCopy, CIDEFileEdits* pcFiles);
	bool	AddLiterals(SIDEMerging* psMerging, CIDEFileEdits* pcFiles, CChars* pszWhyNot);
	bool	AddHeaders(SIDEMergeCopy* psKept, CIDEFileEdits* pcFiles, CArrayChars* paszFiles, CChars* pszWhyNot);
	bool	IsInMergedBody(SIDEMerging* psMerging, SIDESignatureCall* psCall);
	void	ShowMergedStatus(SIDEMerging* psMerging, CChars* pszStatus);
};


#endif // __IDE_MERGE_DUPLICATES_H__

