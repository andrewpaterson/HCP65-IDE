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
#ifndef __IDE_CLASS_DIAGRAM_H__
#define __IDE_CLASS_DIAGRAM_H__
#include "BaseLib/ArrayChars.h"
#include "StandardLib/Object.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/Popup.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/RichDiagram.h"
#include "WindowLib/DoubleClick.h"
#include "IndexLib/ClassRings.h"
#include "IDEFeature.h"
#include "IDEEditorTab.h"


#define IDE_CLASS_DIAGRAM_MARGIN	40		//Pixels kept clear round the popup inside the editor it is over.
#define IDE_CLASS_DIAGRAM_INSET		10		//Pixels of the popup's background between its border and the diagram.


class CIDEContent;
//The class explorer's first step, as IntelliJ IDEA's Show Diagram Popup: a popup over the editor with one side of a
//class's ring diagram (CClassRings, laid out by CDiagramRingLayout as the website's class pages are, without their
//key).  Show Class Uses Diagram (Control+Alt+Shift+U) shows what the class at the caret derives from, holds and uses;
//Show Class Users Diagram (Control+Alt+Shift+I) what derives from, holds and uses it.  It is opened centred over the
//editor and doesn't follow the caret; a press outside it, or Escape, closes it.
//
//In it, as in IntelliJ's diagrams, a press selects a box, and F4, Go to Source's keys (Control+B) and its context
//menu's Jump to Source open the selected class's declaration, closing the popup.  A double-click or Enter makes the
//selected class the centre, on the same side.  Back and Forward's keys (Control+Alt+Left and Right) step through
//the centres it has shown since it opened; the editor's navigation history is left alone.  The two diagram commands'
//keys switch to that side of the class shown.  The keys are whatever the keymap binds those commands to: the popup
//takes them before the commands run.
//
//The diagram is built from the code model's class links (CIDECodeModel::BuildClassDiagram), made again once the
//index has changed.
//Design page: Docs/ide/design/navigation.md
class CIDEClassDiagram : public CIDEFeature
{
CONSTRUCTABLE(CIDEClassDiagram);
DESTRUCTABLE(CIDEClassDiagram);
protected:
	Ptr<CScrollPane>		mpPane;		//The popup's content while it shows: the diagram, scrolled if it is bigger than the editor.
	Ptr<CRichDiagram>		mpDiagram;
	Ptr<CPopup>				mpPopup;
	Ptr<CIDEEditorTab>		mpTab;		//The editor it was opened over.
	Ptr<CCommandSet>		mpMenuCommands;	//Its context menu's commands: their keys are the diagram's own actions, only shown.
	Ptr<CMenuContainer>		mpMenu;
	EClassRingSide			meSide;
	CArrayChars				maszCentres;	//The classes it has been centred on since it opened, by key, the first first.
	size					muiCentre;		//The one shown.
	SDoubleClick			msDoubleClick;	//Releases on boxes, for a double-click.
	bool					mbPressed;		//A press selected a box: its release may make a double-click.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddNavigateItems(Ptr<CMenuContainer> pMenu);
	void	AddEditorItems(Ptr<CMenuContainer> pMenu);
	bool	CanShow(void);

	bool	ShowUsesDiagram(void);
	bool	ShowUsersDiagram(void);
	bool	IsShown(void);
	bool	Close(void);
	bool	SelectBox(const char* szKey);
	bool	JumpToSource(void);
	bool	MakeCentre(void);
	bool	Back(void);
	bool	Forward(void);
	bool	ShowSide(EClassRingSide eSide);
	bool	HasSelectedClass(void);
	bool	FindBoxPoint(const char* szKey, int32* px, int32* py);
	void	Print(CChars* pszDest);

protected:
	bool	Show(EClassRingSide eSide);
	bool	ShowCentre(const char* szSelect);
	bool	BuildDiagram(const char* szKey, CDiagram* pcDest);
	void	CreateDiagram(Ptr<CWindow> pWindow);
	void	Open(void);
	void	Forget(void);
	const char*	GetSelectedKey(void);
	int32	FindBoxAt(int x, int y);
	void	Select(int32 iBox);
	void	JumpToSourceCommand(void);
	void	MakeCentreCommand(void);

	void	PressAction(int x, int y);
	void	ReleaseAction(int x, int y);
	void	ContextMenuAction(SComponentInputEvent* psEvent);
	void	JumpAction(SComponentInputEvent* psEvent);
	void	EnterAction(SComponentInputEvent* psEvent);
	void	CommandAction(SComponentInputEvent* psEvent);
	void	PopupClosed(void);
};


#endif // __IDE_CLASS_DIAGRAM_H__

