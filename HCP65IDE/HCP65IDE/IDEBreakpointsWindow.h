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
#ifndef __IDE_BREAKPOINTS_WINDOW_H__
#define __IDE_BREAKPOINTS_WINDOW_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/TreeContainer.h"
#include "IDEResultsPane.h"


#define IDE_BREAKPOINTS_ID		"Breakpoints"


class CIDEContent;


//What a row of the Breakpoints tool window is of.
enum EIDEBreakpointRow
{
	IBR_Source,
	IBR_Address,
	IBR_Data,
};


//A row of the list: which kind of breakpoint, and its index among CIDEBreakpoints' of that kind.
struct SIDEBreakpointRow
{
	EIDEBreakpointRow	eKind;
	size				uiIndex;
};


typedef CArrayTemplate<SIDEBreakpointRow>	CArrayIDEBreakpointRows;


//The Breakpoints tool window, laid out as the Bookmarks tool window is (a results pane): the breakpoints on source lines
//by file, each with its line's text and a preview, then those at addresses and those on data in groups of their own.
//Each row has a check box, ticked while its breakpoint is enabled, as Visual Studio's Breakpoints window has: a press
//on it or space enables or disables the breakpoint.  Enter or a double click goes to a source breakpoint's line;
//Delete Breakpoint (Delete, and in the tree's menu) takes the selected one away.  Shown from Debug > Windows >
//Breakpoints (IntelliJ IDEA's View Breakpoints key, Control+Shift+F8).
//
//The breakpoints are CIDEBreakpoints': the list is made again at the tick after they change (Poll compares a
//description of them all with the one listed), whatever changed them: F9, the gutter, the menus, a debugging session
//binding them, edits moving them.
//Design page: Docs/ide/design/debugger.md
class CIDEBreakpointsWindow : public CIDEFeature, public CIDEResultsSource, public CIDEResultsWindow
{
CONSTRUCTABLE(CIDEBreakpointsWindow);
DESTRUCTABLE(CIDEBreakpointsWindow);
protected:
	Ptr<CIDEResultsPane>	mpPane;
	Ptr<CDockPane>			mpTool;
	CArrayIDEBreakpointRows	masRows;  //The listed breakpoints: a result's data is its place here and one.
	CChars					mszListed;  //The breakpoints as they were when last listed (Describe).

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	CreatePane(SDockPlace* psPlace);
	bool	ShowTool(void);
	void	ShowList(bool bKeepSelected);
	bool	DeleteSelected(void);
	bool	CanDeleteSelected(void);
	void	Detach(void);
	Ptr<CDockPane>			GetTool(void) const;

	const char*				GetResultsWindowName(void) override;
	Ptr<CIDEResultsPane>	GetResultsPane(void) override;
	void					Clear(void) override;
	int64					Poll(int64 iNow) override;
	void					ReadSettings(CMarkupTag* pcSettings) override;
	void					WriteSettings(CXMLWriter* pcWriter) override;
	bool					GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest) override;
	void					GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest) override;

protected:
	void				Describe(CChars* pszDest);
	SIDEBreakpointRow*	GetRow(int64 iData);
	SIDEBreakpointRow*	GetSelectedRow(void);
	void				NodeChecked(CTreeContainer* pcTree, int32 iNode);
	int32				AddRow(int32 iParent, EIDEBreakpointRow eKind, size uiIndex, CIDEFileLines* pcLines);
};


#endif // __IDE_BREAKPOINTS_WINDOW_H__

