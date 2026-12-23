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
#ifndef __IDE_MOVE_CLASS_H__
#define __IDE_MOVE_CLASS_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/Label.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/TextField.h"
#include "WindowLib/CompletionField.h"
#include "WindowLib/Button.h"
#include "IDECodeModel.h"
#include "IDERefactorUnit.h"


class CIDEContent;
class CIDEUsedNames;
class CIncludeGraph;
struct SIDECaretContext;
struct SIDEClassMoving;


//What Move Class to Its Own Files found for the class at the caret: where it is defined, and each definition of one
//of its members outside it.
struct SIDEClassMove
{
	CChars					szKey;
	CChars					szName;			//With its scopes.
	bool					bMovable;
	CChars					szWhyNot;
	CChars					szHeader;		//The file the class is defined in.
	SCPPSyntaxRange			sClass;			//All of its definition there: from its template<...> to its ;.
	CArrayIDEFileRanges		asOutside;		//Its members' definitions outside it, in the order they are written.
	CChars					szSource;		//The file, other than its header, they are in; empty if none is.
	CChars					szStem;			//The name suggested for its files, without an extension.
	CArrayChars				aszUsers;		//The other files that name it or a member of it, outside what moves.
	bool					bHeaderUses;	//What stays in its header names it or a member of it.
	bool					bNeedsHeader;	//It, or a definition that moves with it, names something that stays in its header.

	void	Init(void);
	void	Kill(void);
};


//What Move to File found for the function or variable outside any class at the caret.
struct SIDEFunctionMove
{
	CChars					szKey;
	CChars					szName;
	bool					bMovable;
	CChars					szWhyNot;
	bool					bFunction;
	CArrayIDEFileRanges		asDeclarations;	//Where it is declared and not defined: its prototypes, an extern.
	SIDEFileRange			sDefinition;	//Where it is defined.
	bool					bDefinition;
	CArrayChars				aszUsers;		//The files that name it, outside those.
	CChars					szNamespace;	//The namespace it is in ("A::B"), empty for none: it goes into a block of it.
	CArrayIDEFileRanges		asSpecialisations;	//A variable template's explicit specialisations: they go after it.
	bool					bStatic;		//A source file's own function, which isn't once a header declares it: its static goes,
	CChars					szPrototype;	//and what declares it, if nothing does: "int\tCap(int iMost);".
	SIDEFileRange			sSignature;		//...and where that is written: its definition, up to its body.
	CChars					szNewHeader;	//Files to make, where the header it is to go to isn't there (FindFunctionProblem): their
	CChars					szNewSource;	//paths, the source file's empty if its definition is a header's.

	void			Init(void);
	void			Kill(void);
	size			NumPieces(void) const;
	SIDEFileRange*	GetPiece(size uiPiece);
	bool			IsDeclarationPiece(size uiPiece);
	bool			IsPrototypeMade(void) const;
};


//Move Class to Its Own Files (Refactorings.txt, 3; F6, IntelliJ's Move): a class that shares a header with other
//things gets a header of its own and, if any of its members are defined in a source file, a source file of its own,
//in the directories the files it leaves are in.
//
//The new header has the comment the old one starts with (the licence), an include guard named as the old one's is,
//the old header's #includes, the class with the comment over it, and the members the old header defines outside the
//class (a class template's, inline ones).  The new source file has the old one's opening comment, an #include of
//the new header, the old one's #includes, and the members' definitions with the comments over them.  They go out of
//the old files.
//
//The new header is #included where the class is needed: by the old header if what stays in it names the class;
//otherwise by each file that names the class or one of its members, beside its #include of the old header (written
//as that one is, with its directories) or after its last #include.  If the class names something that stays in the
//old header (its base class), the new header #includes the old one; if each needs the other the class can't be
//moved until one of them is declared ahead by hand.  What an #include isn't needed for any more is left: that is
//another refactoring's (15).
//
//The new files are items of every project the old ones are items of, beside them (CVcxProject::AddItemBeside), and
//lines of a CMakeLists.txt that lists the old ones.  They are made empty and filled as an edit: one undo empties them
//again and puts the class back, so what builds before and after an undo is the same.  The files changed are saved and
//the projects read again, as after Rename File.
//
//Copy Class (Refactorings.txt, 4; IntelliJ's Copy): the class under a new name in files of its own, made as Move
//Class to Its Own Files makes them, with the class's name changed wherever the copied text names the class (its
//constructors and destructor, the class's name before its members' definitions), and nothing taken out of the files
//it is copied from.  The new header #includes the old one if the copy names something that is declared there.
//
//Move to File (the same F6, on a function or a variable that is in no class): it goes to another header of the
//solution, named in the dialog: the field completes over the solution's headers as it is typed in (Go to File's
//matching; each with its folder beside it), and the button beside it opens a chooser of the solutions' projects and
//files (CIDESolutionFileChooser).  A header whose name another of the solution's files has is written with its path.
//Its declarations (prototypes, an extern) go to that header, after the last function
//it declares, or before its #endif; its definition goes to the end of that header's source file, or, if a header
//defines it (inline, a function template), to that header.  The files that name it #include the header it has gone
//to, beside their #include of the one it left; and the files it goes to #include the headers of what its text names,
//macros and the compiler's things too.  None is given one that it reaches already (CIDEUsedNames).  One in a
//namespace goes into a block of its namespace there (or one of its own); a variable template goes whole, with its
//explicit specialisations after it.  A header that isn't there is made, with a source file of the same name
//(MakeNewFunctionFiles).  A source file's static function stops being static and gets a prototype.  What its text names that the file it goes to can't
//have is listed first in Problems Detected (FindFunctionConflicts): a thing of the old source file's own, or one whose
//header #includes that file.
class CIDEMoveClass : public CIDEFeature
{
friend class CIDEExtractClass;
friend class CIDETemplateInterface;
CONSTRUCTABLE(CIDEMoveClass);
DESTRUCTABLE(CIDEMoveClass);
protected:
	Ptr<CDialog>						mpDialog;  //While it is shown.
	Ptr<CTextField>						mpNameField;
	Ptr<CCompletionField>				mpHeaderField;  //Move to File's: mpNameField, completing.
	Ptr<CButton>						mpChooseButton;  //...and the button beside it that opens the chooser.
	Ptr<CLabel>							mpError;
	SIDEClassMove*						mpsMove;  //The move the dialog is shown for.  Not held.
	SIDEFunctionMove*					mpsFunctionMove;  //...or this one.
	CIDERefactorUnits	mcUnits;  //The files parsed for the move being found.
	CArrayChars							maszCreated;  //The files made since BeginCreating, to stage when they are written.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddEditorItems(Ptr<CMenuContainer> pRefactor);
	void	AddContextActions(SIDECaretContext* psContext);
	bool	CanMove(void);
	void	BeginCreating(void);
	void	EndCreating(bool bWritten);
	bool	FinishCreating(CIDEFileEdits* pcEdits, CArrayChars* paszPaths, CArrayChars* paszTexts, bool bWrite, bool* pbOverlap);
	bool	RemoveCreatedFile(const char* szPath);
	bool	RecreateFile(const char* szPath, const char* szBeside, const char* szContent);
	bool	CreateNewFile(const char* szPath, CVcxProject* pcProject, const char* szFilter, const char* szListBeside);
	bool	ShowMove(void);
	bool	FindMove(SIDEClassMove* psDest, bool bCopy = false);
	bool	FindProblem(SIDEClassMove* psMove, const char* szStem, CChars* pszDest);
	bool	Move(SIDEClassMove* psMove, const char* szStem, CChars* pszStatus = NULL, const char* szCopyName = NULL);
	bool	ShowCopy(void);
	bool	FindCopyProblem(SIDEClassMove* psMove, const char* szNewName, CChars* pszStem, CChars* pszDest);
	char*	PrintMove(SIDEClassMove* psMove, CChars* pszDest);
	bool	FindFunctionMove(SIDEFunctionMove* psDest);
	CCPPSyntax*	FindExplicitSpecialisation(CIDERefactorUnit* pcUnit, SIDELocation* psLocation);
	void	AppendNamespacedBlock(const char* szNamespace, const char* szText, SIDEFileRange* psRange, const char* szTarget, const char* szTargetText, CIDEFileEdits* pcEdits, size* puiAt, CChars* pszDest);
	bool	FindFunctionProblem(SIDEFunctionMove* psMove, const char* szHeaderName, CChars* pszHeader, CChars* pszSource, CChars* pszDest);
	void	FindFunctionConflicts(SIDEFunctionMove* psMove, const char* szHeader, const char* szSource, CArrayChars* paszDest);
	bool	MoveFunction(SIDEFunctionMove* psMove, const char* szHeader, const char* szSource, CChars* pszStatus = NULL);
	char*	PrintFunctionMove(SIDEFunctionMove* psMove, CChars* pszDest);

protected:
	bool				ApproveMove(void);
	bool				ApproveCopy(void);
	void				AppendMovedBlock(const char* szText, const char* szFileName, SCPPSyntaxRange* psRange, SIDERenameTarget* psTarget, const char* szOldName, const char* szNewName, CChars* pszDest);
	bool				FindCopyTarget(SIDEClassMoving* psMoving);
	void				MakeNewFileTexts(SIDEClassMoving* psMoving);
	void				MakeNewBodies(SIDEClassMoving* psMoving, CChars* pszHeaderBody, CChars* pszSourceBody);
	void				MoveOutsideBlock(SIDEClassMoving* psMoving, SIDEFileRange* psRange, const char* szText, const char* szFileName, CChars* pszBody);
	void				TakeOutOfOldFiles(SIDEClassMoving* psMoving);
	void				IncludeNewHeader(SIDEClassMoving* psMoving);
	void				ShowClassMovedStatus(SIDEClassMoving* psMoving, bool bResult, bool bOverlap, CChars* pszStatus);
	bool				ApproveFunctionMove(void);
	void	HeaderTyped(CTextField* pcField);
	void	ChooseHeaderClicked(void);
	void	ChooseHeader(void);
	void	AppendHeaderText(const char* szPath, CChars* pszDest);
	bool				ShowFunctionMove(SIDEFunctionMove* psMove);
	bool				IsFunctionMoved(SIDEFunctionMove* psMove, const char* szFileName, int32 iLine);
	bool				HasOwn(const char* szFileName, CArrayIDELocations* pasLocations);
	bool				IsAnotherFilesOwn(const char* szFileName, CArrayIDELocations* pasLocations, SIDELocation* psLocation);
	void				FindPrototype(const char* szFileName, SIDESignatureSite* psSite, SIDEFunctionMove* psDest);
	void				RemoveDefaults(SIDEFunctionMove* psMove, const char* szText, CIDETextEdits* pcEdits);
	void				FindNewFilesProblem(SIDEFunctionMove* psMove, const char* szHeaderName, CChars* pszDest);
	bool				MakeNewFunctionFiles(SIDEFunctionMove* psMove);
	void				MakePlain(SIDEFunctionMove* psMove, const char* szText, SIDEFileRange* psRange, CChars* pszPlain, SIDEFileRange* psPlain);
	void				AddPiece(SIDEFunctionMove* psMove, const char* szText, SIDEFileRange* psRange, const char* szTarget, bool bDeclaration, bool bInBlocks, CIDEFileEdits* pcEdits, CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts);
	bool				FindPrototypePlace(const char* szHeader, const char* szText, size* puiAt);
	size				FindEndPlace(const char* szText);
	void				FindPieceNames(SIDEFileRange* psRange, SIDEFunctionMove* psMove, CIDEUsedNames* pcNames);
	const char*			GetPieceTarget(SIDEFunctionMove* psMove, size uiPiece, const char* szHeader, const char* szSource);
	void				InitMoveGraph(SIDEFunctionMove* psMove, const char* szHeader, const char* szSource, CIncludeGraph* pcGraph);
	void				AddUsedIncludes(SIDEFileRange* psRange, const char* szTarget, CIncludeGraph* pcGraph, SIDEFunctionMove* psMove, CIDEFileEdits* pcEdits, CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts);
	void				AddInclude(const char* szFileName, const char* szBeside, const char* szIncluded, CIDEFileEdits* pcEdits, CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts);
	void				AddInsert(const char* szFileName, size uiAt, const char* szText, CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts);
	void				AddOutside(SIDEClassMove* psMove, const char* szFileName, SCPPSyntaxRange* psRange);
	bool				IsMoved(SIDEClassMove* psMove, const char* szFileName, int32 iLine);
	void				FindUsers(SIDEClassMove* psMove);
	void				AppendNewPath(const char* szBeside, const char* szStem, const char* szExtension, CChars* pszDest);
	void				AppendBlock(const char* szText, int32 iLine, int32 iColumn, int32 iEndLine, int32 iEndColumn, CChars* pszDest);
	void				AppendIncludes(const char* szText, CChars* pszDest);
	void	WrapInNamespace(const char* szNamespace, CChars* pszBody);
	bool	IsInNamespaceBlock(SIDEFileRange* psRange);
	bool				AppendNewFileText(const char* szTemplate, const char* szPath, const char* szProjectOf, const char* szClassName, const char* szIncludes, const char* szBody, CChars* pszDest);
	size				FindOpeningEnd(const char* szText);
	bool				FindIncludePlace(const char* szFileName, const char* szText, const char* szIncluded, const char* szNewName, size* puiAt, CChars* pszLine);
	void				MakeIncludeLine(const char* szFileName, const char* szHeader, const char* szNewName, CChars* pszLine);
	bool				CreateFile(const char* szPath, const char* szBeside);
	void				AddToListFiles(const char* szBeside, const char* szNewName);
	void				PlaceFile(const char* szPath, const char* szBeside);
};


#endif // __IDE_MOVE_CLASS_H__

