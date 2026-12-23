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
#ifndef __IDE_REMOVE_VARIABLE_H__
#define __IDE_REMOVE_VARIABLE_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "IDEFeature.h"
#include "IDECodeModel.h"
#include "IDERefactorUnit.h"
#include "IDERename.h"


class CIDEContent;
struct SIDECaretContext;


//What is done with what the writes of a variable being removed do besides writing it (a call, new, ++, another
//assignment): IntelliJ's Remove Unused Variable chooser's two.
enum EIDERemoveEffects
{
	IRE_Ask,		//The chooser is shown if there are any.
	IRE_Extract,	//Each is kept, a statement of its own where its write was.
	IRE_Delete,		//They go with the writes.
};


//What Remove field (or Remove variable) found for the field or local variable at the caret, which nothing reads:
//its declarations and every place it is written, and what those writes do besides.
struct SIDERemoval
{
	CChars		szKey;
	CChars		szName;				//A field with its class ("CVat::miCount"), a local alone.
	bool		bField;
	size		uiDeclarations;		//Its declarations and definitions.
	size		uiWrites;			//The places it is written,
	size		uiEffects;			//and what they, and its declarations' values, do besides (each a statement Extract keeps).
	CArrayChars	aszConflicts;		//What stands in the way, a line each: shown before it is done (FindIDELayoutConflicts).

	void	Init(void);
	void	Kill(void);
};


//IntelliJ's quick fix for a variable that is written but never read, "Remove field 'mx'" or "Remove variable 'i'":
//the field's or local's declarations go, with every place it is written.  A statement
//that is a write alone goes whole; a for statement's increment, or one side of a comma, goes from its expression; an
//assignment whose value is used is left the value ("if ((mx = Next()) != 0)" is left "if (Next() != 0)");
//an entry of a constructor's initialiser list goes with its comma, and with the colon if it was the only one.  A local
//that is never used at all goes with its declaration, as its initialiser is its only write.
//
//What a write does besides writing it (a call, new, ++, another assignment, CIDEEffectFinder's) is asked about, as
//IntelliJ asks: Extract possible side effects keeps each as a statement of its own where the write was ("mx = a +
//Count(b);" leaves "Count(b);", and an initialiser list's "mx(Load())" puts "Load();" first in the constructor's
//body); Delete possible side effects takes them with the writes.  With none, it is removed without asking.
//
//Refused: anything but a field or a local variable; one something reads (a ++ or a += whose value is used reads
//it too: "if (mx++ > 3)"); one whose type may change a value of an assignment that is used; one a macro writes or declares; a local declared in a for statement or a condition;
//a value where a field is declared (or a static member defined) that does something, which has nowhere to be kept; and
//one whose writes do something though nothing reads it: a reference, a volatile one, a union's field and one of a
//class with a destructor.
//
//A field's class whose size is taken anywhere (sizeof of the class, or of a variable of it) may be a file's or a
//device's layout, which losing the field would change, and one given its values in order ("{1, 2}") would give them
//to other fields: Problems Detected says where first (FindIDELayoutConflicts).  The files changed are checked as they
//would be: nothing is changed if they would have an error they haven't.
//Design page: Docs/ide/design/refactoring.md
class CIDERemoveVariable : public CIDEFeature
{
CONSTRUCTABLE(CIDERemoveVariable);
DESTRUCTABLE(CIDERemoveVariable);
protected:
	CIDERefactorUnits	mcUnits;	//The files parsed for the removal being found.
	Ptr<CMenuContainer>	mpChooser;	//Extract or Delete possible side effects, made when it is first shown.
	CChars				mszProblem;	//Why it can't be removed, the first reason found.
	CChars				mszRemoved;	//The key of the last variable removed.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				AddContextActions(SIDECaretContext* psContext);
	bool				CanRemove(void);
	bool				Remove(EIDERemoveEffects eEffects, bool bAsk, CChars* pszStatus = NULL);
	Ptr<CMenuContainer>	GetChooser(void) const;
	bool				IsWrittenOnly(const char* szKey, uint8 uiKind);
	static bool			IsRemovableKind(const char* szKey, uint8 uiKind);

protected:
	void	RemoveQueued(void);
	void	ExtractQueued(void);
	void	DeleteQueued(void);
	void	RemoveChosen(EIDERemoveEffects eEffects);
	void	ChooserClicked(CMenuItem* pcItem);
	bool	Refuse(const char* szWhyNot, const char* szFileName = NULL, int32 iLine = -1);
	bool	FindRemoval(SIDERemoval* psDest, EIDERemoveEffects eEffects, CIDEFileEdits* pcFiles);
	bool	PlanWrite(SIDELocation* psLocation, EIDERemoveEffects eEffects, CIDEFileEdits* pcFiles, size* puiEffects);
	bool	PlanValue(SIDELocation* psLocation, const char* szText, CIDETextEdits* pcEdits);
	bool	IsAssigned(SIDELocation* psLocation);
	bool	PlanDeclaration(SIDERemoval* psRemoval, SIDELocation* psLocation, EIDERemoveEffects eEffects, CIDEFileEdits* pcFiles, size* puiEffects);
	bool	PlanInitializer(CIDERefactorUnit* pcUnit, const char* szText, CCPPSyntax* pcEntry, EIDERemoveEffects eEffects, CIDETextEdits* pcEdits, size* puiEffects, SIDELocation* psLocation);
	bool	HasDestructor(CIDERefactorUnit* pcUnit, CCPPSyntaxSimpleDeclaration* pcSimple, const char* szFileName);

	const char*	FindTypeRefusal(CIDERefactorUnit* pcUnit, CCPPSyntax* pcInit, int32 iToken, const char* szFileName, SIDERemoval* psRemoval);
};


void	FindIDEEffects(CIDERefactorUnit* pcUnit, const char* szText, CCPPSyntax* pcNode, CArrayChars* paszDest);
void	JoinIDEStatements(const char* szText, size uiAt, CArrayChars* paszStatements, CChars* pszDest);


#endif // __IDE_REMOVE_VARIABLE_H__

