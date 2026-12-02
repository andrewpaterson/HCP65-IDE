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
#ifndef __IDE_SWITCHER_H__
#define __IDE_SWITCHER_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/Chars.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "IDEFeature.h"
#include "IDEChooser.h"


class CIDEContent;


//Going between the open tabs and the tool windows by the keyboard, as IntelliJ IDEA does (CleanupPlan3 G10: these
//were CIDERecent's, beside the recent files they list in order).
//
//  - The Switcher (Control+Tab, with Shift backwards): the open files, most recent first (CIDERecent's order), then
//    the tool windows.  Held open while Control is down, each Tab (or Down, Up) moving on; letting go chooses.  A
//    quick Control+Tab so goes straight to the file before this one.  Delete or Backspace closes the selected file
//    and the Switcher stays, with the row that took its place selected.
//  - Select Next Tab and Select Previous Tab (Alt+Right, Alt+Left): the tab beside the active one, round the ends.
class CIDESwitcher : public CIDEFeature
{
CONSTRUCTABLE(CIDESwitcher);
DESTRUCTABLE(CIDESwitcher);
protected:
	Ptr<CIDEChooser>	mpChooser;
	CArrayInt			maiChoices;  //A place's tool window (the dock's pane), IDE_SWITCHER_NOT_TOOL for a file.
	CChars				mszClose;  //The file to close at the next tick, and the row it was.
	size				muiCloseRow;

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddWindowItems(Ptr<CMenuContainer> pMenu);

	bool	ShowSwitcher(void);
	bool	ShowSwitcherBackward(void);
	bool	OpenSwitcher(bool bBackward, bool bHeld, size uiSelected = MAX_SIZE);
	bool	CloseSwitcherFile(void);
	bool	ChooseSelected(void);
	bool	SelectNextTab(void);
	bool	SelectPreviousTab(void);
	bool	HasEditor(void);
	void	Detach(void);

protected:
	bool	IsOpen(void);
	void	Chosen(void);
	void	SwitcherClose(SComponentInputEvent* psEvent);
	void	CloseFileAndReopen(void);
	void	SwitcherReleased(SComponentInputEvent* psEvent);
	void	SwitcherUp(SComponentInputEvent* psEvent);
	void	SwitcherDown(SComponentInputEvent* psEvent);
	bool	StepSwitcher(bool bBackward);
	bool	StepTab(bool bNext);
};


#endif // __IDE_SWITCHER_H__

