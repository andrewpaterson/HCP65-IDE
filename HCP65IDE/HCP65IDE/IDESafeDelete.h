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
#ifndef __IDE_SAFE_DELETE_H__
#define __IDE_SAFE_DELETE_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "IDECodeModel.h"
#include "IDEText.h"
#include "IDERefactorUnit.h"


class CIDEContent;
struct SIDECaretContext;


//What Safe Delete found for a symbol: what would be taken out, and what would be left naming it.
struct SIDESafeDeletion
{
	CChars				szKey;
	CChars				szName;			//With its scopes: "CFoo::Init".
	uint8				uiKind;			//ECPPSymbolKind.
	CArrayChars			aszKeys;		//Every symbol taken out: it, and what is declared in what is taken out (a class's members,
										//an enum's enumerators, a function's parameters and locals).
	CArrayIDEFileRanges	asRanges;		//Each declaration and definition taken out, as the syntax tree has it...
	CArrayInt			aiStatements;	//...and whether each is a whole declaration (its lines go with it) or a part of one.
	CArrayIDELocations	asUsages;		//Each place left that names something taken out.
	size				uiOverriders;	//The functions in derived classes that override it (their declarations are in asUsages).
	size				uiAssembly;		//The places hand written assembly names it by its labels.
	size				uiComments;		//With the searches: its name in comments and strings,
	size				uiText;			//and as text the index doesn't have (and in the projects' text files).
	size				uiPasted;		//A macro's usages ## pasting makes (counted in asUsages too).
	size				uiUnparsed;		//Its name in the code of units that didn't parse (counted in asUsages too), and those
	CChars				szUnparsed;		//units: "Broken.cpp and Other.cpp" (CIDEFeature::FindUnparsedOccurrences).
	size				uiInactive;		//A macro's #defines in code the configuration leaves out, which are left.
	size				uiUndefs;		//A macro's #undefs, of asRanges (the rest are its #defines).
	CArrayChars			aszRowArrays;	//An enumerator's rows, the last of asRanges: each array a row is taken out of
										//(CIDESafeDelete::AddEnumeratorRows).
	CArrayChars			aszLeftUnused;	//What only it used, by name with its scopes: static functions, private members and
										//the files' own variables that nothing names once it is gone (FindLeftUnused),
	CArrayChars			aszLeftUnusedKeys;	//and their keys.
	CArrayChars			aszAlsoDeleted;	//Those of them deleted with it, by name (AddLeftUnused): their keys and ranges are
										//added to its own,
	size				uiOwnKeys;		//which were this many keys
	size				uiOwnRanges;	//and ranges before any was (0 while aszAlsoDeleted is empty).
	CArrayChars			aszKeptKeys;	//Those the user chose to keep, or that can't be deleted: not asked about again.
	bool				bDeletable;
	CChars				szWhyNot;
	CArrayChars			aszFiles;		//A class's files that are left with nothing in them (comments, an include guard, #includes).
	bool				bDeleteFiles;	//They are deleted with it: set where there are any, and unset by who asks.

	void	Init(void);
	void	Kill(void);
	size	NumUsages(void) const;
};




//IntelliJ's Safe Delete (Alt+Delete; Refactorings.txt, 1): the symbol at the caret is taken out, with its declarations
//and definitions in every file, only if nothing is left that uses it.  A class goes with its members and their
//definitions, an enum with its enumerators, a namespace with what is in it.  If it is used, the usages are counted and
//can be looked at (Find Usages), and it can be deleted anyway.  As IntelliJ's, it can also look for the name in
//comments and strings and as text.
//
//What counts as a use: a reference left outside what is taken out (a call from a function that is itself taken out
//doesn't); a function in a derived class overriding it; a label of it in hand written assembly; a template's body
//naming it through an instance (it is a reference, Refactorings.txt T1); its name in the code of a unit that didn't
//parse, whose uses the index doesn't have.
//
//A whole declaration is taken out with its lines, the comment lines directly above it and the blank lines that
//were between it and what follows; one declarator of several ("int a, b;") or an enumerator goes with its comma.
//It can't be deleted (the status line says why) if a declaration of it is made by a macro or left out by the
//configuration, is in a file that isn't in the solution, or is a parameter (Change Signature's).
//
//An enumerator's row goes with it: where an array's bound is a later enumerator of its
//enum that counts them (CPPCC_NumCounts; the names UnusedEnumerator knows as bounds) and its initialiser has a row
//for each enumerator before that one, the row at the enumerator's place is taken out, with its comma.  The enum
//must give no enumerator a value.  Left alone, the array would have a row too many, which doesn't compile.
//
//What only it used is offered, as IntelliJ offers what a deletion leaves
//unused: a static function, a class's private member, or a variable declared only in the files it is taken out of,
//that what is taken out names and nothing left does.  A dialog lists them, each ticked, before anything is changed:
//those left ticked are deleted with it, as one undo, and what they in turn leave unused is asked about the same way
//until nothing more is found.  The status line names what was deleted with it and what was kept.  Without the
//dialog (a script's step, a fix applied without asking) they are named and left.
//
//A field taken out of a class that stays may change what a file or a device depends on, or which field a value goes
//to (FindIDELayoutConflicts): Problems Detected says where before it is deleted.
//
//A macro is taken out as its #defines and #undefs, each the whole directive with its
//continuation lines (and the comment lines above it, as a declaration's); what is left using it is its expansions,
//its tests (#ifdef, #ifndef, defined()) and the names in other macros' bodies, a use made by ## pasting said to be
//one.  One the configuration or the compiler defines can't be deleted; a #define of it in code the configuration
//leaves out is left, and counted.
class CIDESafeDelete : public CIDEFeature
{
CONSTRUCTABLE(CIDESafeDelete);
DESTRUCTABLE(CIDESafeDelete);
protected:
	Ptr<CDialog>			mpDialog;  //While one is shown.
	Ptr<CCheckBox>			mpCommentsBox;
	Ptr<CCheckBox>			mpFilesBox;  //"Delete files", where the class's files have nothing else.
	Ptr<CCheckBox>			mpTextBox;
	CIDERefactorUnits	mcUnits;  //The files parsed for the deletion being found.
	bool					mbComments;  //Search in comments and strings.
	bool					mbText;  //Search for text occurrences.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddEditorItems(Ptr<CMenuContainer> pRefactor);
	void	AddContextActions(SIDECaretContext* psContext);
	bool	CanSafeDelete(void);
	bool	ShowSafeDelete(void);
	bool	FindDeletion(SIDESafeDeletion* psDest);
	bool	Delete(SIDESafeDeletion* psDeletion, CChars* pszStatus = NULL);
	void	FindLayoutConflicts(SIDESafeDeletion* psDeletion, CArrayChars* paszDest);
	void	FindEmptiedFiles(SIDESafeDeletion* psDeletion);
	void	FindFileRanges(SIDESafeDeletion* psDeletion, const char* szFileName, const char* szText, CArrayTextRange* pasDest);
	size	DeleteFiles(SIDESafeDeletion* psDeletion, CArrayChars* paszUndeleted);
	bool	FindFileBeside(SIDESafeDeletion* psDeletion, const char* szFileName, CChars* pszDest);
	void	SetSearches(bool bComments, bool bText);
	size	CountAssemblyUsages(const char* szKey);
	char*	PrintDeletion(SIDESafeDeletion* psDeletion, CChars* pszDest);

protected:
	bool				Plan(SIDESafeDeletion* psDeletion);
	bool				PlanMacro(SIDESafeDeletion* psDeletion);
	bool				AddDeclarations(SIDESafeDeletion* psDeletion, const char* szKey);
	void				AddEnumeratorRows(SIDESafeDeletion* psDeletion);
	void				AddEnumeratorRow(SIDESafeDeletion* psDeletion, SIDELocation* psBound, size uiRow, size uiRows);
	void				AppendRowArrays(SIDESafeDeletion* psDeletion, CChars* pszDest, bool bSentence);
	void				FindLeftUnused(SIDESafeDeletion* psDeletion);
	void				AskLeftUnused(SIDESafeDeletion* psDeletion);
	void				AddLeftUnused(SIDESafeDeletion* psDeletion, CArrayChars* paszKeys);
	void				AppendAlsoDeleted(SIDESafeDeletion* psDeletion, CChars* pszDest);
	void				AppendLeftUnused(SIDESafeDeletion* psDeletion, CChars* pszDest);
	void				FindUsages(SIDESafeDeletion* psDeletion);
	void				SearchFiles(SIDESafeDeletion* psDeletion);
	bool				FindDeclarationRange(SIDELocation* psLocation, SIDEFileRange* psDest, bool* pbStatement, bool* pbForward, const char** pszWhyNot);
	bool				IsInRanges(SIDESafeDeletion* psDeletion, SIDELocation* psLocation);
	void				AppendUsages(SIDESafeDeletion* psDeletion, CChars* pszDest);
	void				AppendInactive(SIDESafeDeletion* psDeletion, CChars* pszDest);
};


void	ExtendIDEDeletion(const char* szText, size* puiStart, size* puiEnd, bool bStatement);
//noinspection DataClump: a unit and a place in it, and why the answer is no: a question of each function, not a thing of its own.
bool	FindIDEDeclarationRange(CIDERefactorUnit* pcUnit, SIDELocation* psLocation, SIDEFileRange* psDest, bool* pbStatement, bool* pbForward, const char** pszWhyNot);


#endif // __IDE_SAFE_DELETE_H__

