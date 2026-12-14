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
#ifndef __IDE_TEMPLATE_INTERFACE_H__
#define __IDE_TEMPLATE_INTERFACE_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/Label.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/TextField.h"
#include "IDECodeModel.h"
#include "IDERefactorUnit.h"


class CIDEContent;
struct SIDECaretContext;


//How the interface is written.
#define IDE_INTERFACE_COMMENT	0	//A comment over the template: "//M must have:" and the members.
#define IDE_INTERFACE_CLASS		1	//An abstract class before the template, the members pure virtual.


//A member a template needs of one of its type parameters.
struct SIDETemplateMember
{
	CChars	szParameter;	//The parameter it is needed of.
	CChars	szName;
	int		iCalled;		//Whether it is called (a function), and with how many arguments plus one, 0 if it isn't.
	CChars	szDeclaration;	//How one of the classes the template is used with declares it ("void	Init(void);"); empty
							//where no instance of the template says.
	bool	bFunction;		//Whether that declaration is a function's.
	CChars	szKey;			//The symbol that declaration is of (empty where there is none): its class is one the template
							//is used with.

	void	Init(const char* szNeededOf, const char* szMember, int iCalls, const char* szDeclared, bool bIsFunction, const char* szSymbol);
	void	Kill(void);
};


typedef CArrayTemplate<SIDETemplateMember>	CArrayIDETemplateMembers;


//What a template's body needs of its arguments: for the template the caret is in, each member it names through a
//value whose type is one of its type parameters (mp->Init(), cItem.miCount) or by the parameter's own name
//(M::Count), in the order the template first names them.
struct SIDETemplateInterface
{
	bool		bPossible;
	CChars		szWhyNot;
	CChars		szFileName;			//The file the template is in.
	CChars		szTemplate;			//Its name: "CHolder".
	CArrayChars					aszParameters;	//Its type parameters' names.
	CArrayIDETemplateMembers	asMembers;		//The members it needs of them.
	size						uiAt;			//Where the template's line starts, in the file's text.
	CChars						szIndent;		//Its indentation.

	void	Init(void);
	void	Kill(void);
};


//Write Template's Interface (Refactorings.txt, 24): a template says nowhere what its argument must have; its body
//just uses it.  For the class or function template the caret is in, the members its body needs of each type
//parameter are found (and, in a class template's functions defined outside it, by whatever names those give the
//parameters), each with the declaration it has in a class the template is used with, where the index knows one.
//They are shown, and written if asked:
//  - as a comment over the template, "//M must have:" and each member's declaration; or
//  - as an abstract class before the template, each function pure virtual: what an argument can derive from to be
//    held to it.  Only if every member is a function with a known declaration, and for one parameter.  Asked
//    (a tick, off to begin with: question 59), the classes the template is used with derive from it, their
//    functions marked override, and each #includes the template's header if it doesn't reach it; the files are
//    checked as they would be first.  Each such class has a virtual table then.
//Otherwise nothing else is changed: the classes the template is used with are left as they are.
class CIDETemplateInterface : public CIDEFeature
{
CONSTRUCTABLE(CIDETemplateInterface);
DESTRUCTABLE(CIDETemplateInterface);
protected:
	Ptr<CDialog>			mpDialog;  //While it is shown.
	Ptr<CComboBox>			mpKindBox;
	Ptr<CCheckBox>			mpDeriveBox;
	Ptr<CTextField>			mpNameField;
	Ptr<CLabel>				mpError;
	SIDETemplateInterface*	mpsShown;  //What the dialog shows.  Not held.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddEditorItems(Ptr<CMenuContainer> pRefactor);
	void	AddContextActions(SIDECaretContext* psContext);
	bool	CanWrite(void);
	bool	Show(void);
	bool	FindInterface(SIDETemplateInterface* psDest);
	const char*	GetProblem(SIDETemplateInterface* psInterface, int iKind, const char* szName);
	bool	Write(SIDETemplateInterface* psInterface, int iKind, const char* szName, CChars* pszStatus = NULL, bool bDerive = false);
	char*	PrintInterface(SIDETemplateInterface* psInterface, CChars* pszDest);

protected:
	bool	Approve(void);
	bool	Refuse(SIDETemplateInterface* psDest, const char* szWhyNot);
	void	AddMember(SIDETemplateInterface* psDest, const char* szParameter, const char* szName, int iCalled, const char* szFileName, int32 iLine, int32 iColumn);
	bool	FindDeclaration(const char* szFileName, int32 iLine, int32 iColumn, CChars* pszDest, bool* pbFunction, CChars* pszKey);
	bool	Derive(SIDETemplateInterface* psInterface, const char* szName, CIDEFileEdits* pcFiles, CArrayChars* paszClasses);
	void	AppendMember(SIDETemplateInterface* psInterface, size uiMember, CChars* pszDest);
	void	AppendAligned(SIDETemplateInterface* psInterface, size uiMember, const char* szBefore, CChars* pszDest);
};


#endif // __IDE_TEMPLATE_INTERFACE_H__
