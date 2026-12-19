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
#ifndef __IDE_CHANGE_SIGNATURE_H__
#define __IDE_CHANGE_SIGNATURE_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "CppCompilerLib/CPPHighlighter.h"
#include "IDECodeModel.h"
#include "IDERefactorUnit.h"
#include "IDESignatures.h"


class CIDEContent;
struct SIDECaretContext;
class CIDEChangeSignatureDialog;
struct SIDESignatureEditing;
struct SIDESignatureFile;


//A parameter of the function as it is to be.
struct SIDENewParameter
{
	int32	iOld;			//Which parameter it was, from 0; -1 for a new one.
	CChars	szType;			//A new one's type, as it is to be written; an old one's new type, empty to keep each site's.
	CChars	szName;			//A new one's name; an old one's new name, empty to keep each site's.
	CChars	szDefault;		//A new one's default value, written where the function is first declared, empty for none; an
							//old one's, if bDefaultChanged.
	bool	bDefaultChanged;	//An old one's default value is to be szDefault (none, if that is empty).
	CChars	szCallValue;	//A new one's argument in the calls there already are; empty to leave it to the default.
	CArrayInt	aiValueStarts;		//Where szCallValue names old parameters (from aiValueStarts to aiValueEnds): each call
	CArrayInt	aiValueEnds;		//puts its argument for that parameter (aiValueParameters, from 0) there, in brackets
	CArrayInt	aiValueParameters;	//if it is more than a name (Introduce Parameter of an expression of parameters).

	void	Init(int32 iOldIndex);
	void	Kill(void);
};


typedef CArrayTemplate<SIDENewParameter>	CArrayIDENewParameters;


//What a function's signature is to be changed to.
struct SIDESignatureChange
{
	CArrayIDENewParameters	asParameters;
	CChars					szName;			//Its new name, empty to keep it.
	CChars					szReturn;		//What it is to return, as it is to be written; empty to keep what each site writes.

	void	Init(void);
	void	Kill(void);
};






//IntelliJ's Change Signature (Ctrl+F6; Refactorings.txt, 2): a function's parameters kept, removed, added, put in
//another order, renamed and given other types and default values, what it returns, and its name, in every declaration
//and definition of it, in the functions that override it and that it overrides, in the members a template's body
//calls with it by one name, and in every call.
//
//Each declaration and definition keeps what it wrote: a parameter kept is the text it has there (its type as that
//file names it, its own name unless it is renamed, its default value where it has one).  A new parameter is its type
//and name, with its default value in the first declaration.  What it returns is changed where each writes it, the
//white space before its name kept.  Its name is changed by Rename, after the rest.  A call's arguments are put in the new order; a
//removed one is taken out; a new one is the value given for it, or nothing if it has a default value and nothing
//follows it.  An argument a call left to a default value stays left to it where it still can be, and is written out
//where an argument now follows it.  A renamed parameter is renamed where each definition's body uses it.
//
//What stands in the way is found first (FindConflicts): a removed parameter a body still uses; the function named
//but not called (its address taken); an argument taken out that does something; a parameter with a default value
//before one without; a new parameter with no value for the calls there are; another function of the same name with
//the new parameters; a call whose value is used when it is to return nothing; a return a macro makes then.
//
//A documentation page's reference to the function ([`CShape::Init`]) names it, not its signature, and stands in
//the way of nothing.  One that writes its parameters ([`CShape::Init(int)`]) is written again with the new ones'
//types where they change.
//
//To return nothing, each definition's body's returns are written again: "return bDone;"
//is "return;", or goes if it is the body's last statement; what is returned that does something stays as a statement
//("return Flush();" is "Flush();" then "return;"), and "return a && F();" is "if (a) { F(); }" then "return;".
//Afterwards it says which variables of a body are left only assigned, and which comments above it say what it
//returned: those are the user's to change.
//
//Hand written assembly names a function by the label the compiler gives it, which has its parameters' types in it
//where it is overloaded or isn't a member.  Where the solution has assembly and builds for a processor, each changed
//function's label is asked of the compiler before and after (for that processor: an int is 2 bytes on one and 4 on the
//other), and the assembly's labels are changed from the one to the other.
class CIDEChangeSignature : public CIDEFeature
{
CONSTRUCTABLE(CIDEChangeSignature);
DESTRUCTABLE(CIDEChangeSignature);
protected:
	Ptr<CIDEChangeSignatureDialog>	mpSignatureDialog;  //While it is shown.
	const char*				mszExtraFile;  //Edits made with the next change, as one edit with it (SetExtraEdits): each of
	CArrayInt*				mpaiExtraStarts;  //these ranges of the file's text becomes mszExtraText.  Not held.
	CArrayInt*				mpaiExtraEnds;
	const char*				mszExtraText;

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddEditorItems(Ptr<CMenuContainer> pRefactor);
	void	AddContextActions(SIDECaretContext* psContext);
	bool	CanChangeSignature(void);
	bool	UnifyNames(CChars* pszStatus = NULL);
	bool	ShowChangeSignature(void);
	bool	IsUnchanged(SIDESignature* psSignature, SIDESignatureChange* psChange);
	void	SetExtraEdits(const char* szFileName, CArrayInt* paiStarts, CArrayInt* paiEnds, const char* szText);
	bool	IsInExtraEdits(const char* szFileName, int32 iLine, int32 iColumn);
	bool	IsInExtraOffsets(bool bInFile, size uiStart, size uiEnd);
	bool	ParseChange(SIDESignature* psSignature, const char* szSpec, SIDESignatureChange* psDest, CChars* pszProblem);
	bool	FindProblem(SIDESignature* psSignature, SIDESignatureChange* psChange, CChars* pszProblem);
	void	FindConflicts(SIDESignature* psSignature, SIDESignatureChange* psChange, CArrayChars* paszDest);
	bool	Change(SIDESignature* psSignature, SIDESignatureChange* psChange, CChars* pszStatus = NULL);
	void	AppendNewSignature(SIDESignature* psSignature, SIDESignatureChange* psChange, CChars* pszDest);

protected:
	void				UnifyNamesQueued(void);
public:
protected:
	void				AppendSiteParameters(SIDESignature* psSignature, SIDESignatureSite* psSite, bool bFirst, CArrayIDENewParameters* pasNew, const char* szText, CChars* pszDest);
	void				AppendCallArguments(SIDESignature* psSignature, SIDESignatureCall* psCall, CArrayIDENewParameters* pasNew, const char* szText, CArrayIDETextEdits* pasInner, CChars* pszDest);
	void	AppendCallValue(SIDESignature* psSignature, SIDESignatureCall* psCall, SIDENewParameter* psNew, const char* szText, CArrayIDETextEdits* pasInner, CChars* pszDest);
	void	KeepFirstNames(SIDESignature* psSignature, CArrayIDENewParameters* pasNew);
	void	ReadOldLabels(SIDESignatureEditing* psEditing);
	bool	OpenSignatureFiles(SIDESignatureEditing* psEditing, CChars* pszStatus);
	bool	MakeSignatureEdits(SIDESignatureEditing* psEditing);
	void	EditSignatureFile(SIDESignatureEditing* psEditing, const char* szFileName, const char* szText, CIDETextEdits* pcEdits);
	void	FindCallArguments(SIDESignature* psSignature, SIDESignatureFile* psFile);
	void	EditExtraRanges(SIDESignatureFile* psFile);
	void	EditSite(SIDESignatureEditing* psEditing, SIDESignatureSite* psSite, SIDESignatureFile* psFile);
	void	ChangeSiteReturn(SIDESignatureChange* psChange, SIDESignatureSite* psSite, SIDESignatureFile* psFile);
	void	EditSiteReturns(SIDESignatureSite* psSite, SIDESignatureFile* psFile);
	bool	ChangesTypes(SIDESignature* psSignature, SIDESignatureChange* psChange);
	bool	FindPageParameters(const char* szText, SIDELocation* psLocation, size* puiStart, size* puiEnd);
	void	EditPageReferences(SIDESignatureEditing* psEditing, SIDESignatureFile* psFile);
	bool	ChangesListed(SIDESignature* psSignature, SIDESignatureChange* psChange);
	void	EditParameterLists(SIDESignatureEditing* psEditing, SIDESignatureFile* psFile);
	bool	EditParameterList(SIDESignatureEditing* psEditing, SIDESignatureFile* psFile, size uiSection);
	void	FindReturnNotes(SIDESignatureEditing* psEditing);
	void	FindLocalsLeftAssigned(SIDESignatureEditing* psEditing, SIDESignatureSite* psSite, const char* szText);
	void	FindReturnComment(SIDESignatureEditing* psEditing, SIDESignatureSite* psSite, const char* szText);
	void	RenameSiteParameters(SIDESignatureEditing* psEditing, SIDESignatureSite* psSite, SIDESignatureFile* psFile);
	void	EditCalls(SIDESignatureEditing* psEditing, SIDESignatureFile* psFile);
	void	FindNewNamePlaces(SIDESignatureEditing* psEditing, const char* szFileName, const char* szText, CIDETextEdits* pcEdits);
	void	PlaceNotes(SIDESignatureEditing* psEditing, const char* szFileName, const char* szText, CIDETextEdits* pcEdits);
	void	ShowNotes(SIDESignatureEditing* psEditing);
	void	ChangeSignatureLabels(SIDESignatureEditing* psEditing);
	void	RenameChanged(SIDESignatureEditing* psEditing);
	void	ShowSignatureChangedStatus(SIDESignatureEditing* psEditing, bool bOverlap, CChars* pszStatus);
};


void KillIDENewParameters(CArrayIDENewParameters* pasParameters);
void NormaliseIDEParameterType(const char* szType, CChars* pszDest);


#endif // __IDE_CHANGE_SIGNATURE_H__

