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
#ifndef __IDE_SETTINGS_H__
#define __IDE_SETTINGS_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/SettingsDialog.h"
#include "WindowLib/KeymapPage.h"
#include "IDEFileTemplatesPage.h"
#include "IDEInspectionsPage.h"
#include "IDEDuplicatesPage.h"
#include "IDERefactoringPage.h"
#include "IDEGitPage.h"
#include "IDEIndexingPage.h"
#include "IDESolutionPage.h"
#include "IDEClaudePage.h"
#include "IDEEditorPage.h"
#include "IDETodoPage.h"


class CIDEContent;
class CMarkupTag;


#define IDE_SETTINGS_TAG	"Settings"	//The root of the file how the IDE was left is kept in.
#define IDE_KEY_REPEAT_DELAY		500	//Milliseconds a key is held before it repeats, as Windows' default.
#define IDE_KEY_REPEAT_RATE			30	//Its repeats a second.
#define IDE_KEY_REPEAT_MIN_DELAY	100
#define IDE_KEY_REPEAT_MAX_DELAY	2000
#define IDE_KEY_REPEAT_MIN_RATE		1
#define IDE_KEY_REPEAT_MAX_RATE		60
#define IDE_CODE_FONT_SIZE			13	//The code font's pixels, as IntelliJ's editor font is 13, until it is zoomed.
#define IDE_CODE_FONT_MIN_SIZE		8
#define IDE_CODE_FONT_MAX_SIZE		32


//File, Settings, and the keys a user has changed, which are read from a file of theirs as the IDE starts and written to
//it when OK closes the dialog.  They apply straight away.  How the IDE was left (Find Usages' groups) is kept in
//another file of theirs: each part of the IDE reads and writes its own in it (ReadSettings and WriteSettings).  The
//IDE's script (CIDEScript) shows the keymap page's Add Shortcut for its checks, through the page's watcher.
class CIDESettings : public CIDEFeature, public CKeymapPageWatcher
{
CONSTRUCTABLE(CIDESettings);
DESTRUCTABLE(CIDESettings);
protected:
	CChars						mszKeymapFile;  //Empty if the keys aren't kept.
	CChars						mszSettingsFile;  //Empty if how the IDE was left isn't kept.
	Ptr<CSettingsDialog>		mpDialog;  //While it's shown.
	Ptr<CKeymapPage>			mpKeymapPage;
	Ptr<CIDEFileTemplatesPage>	mpTemplatesPage;
	Ptr<CIDEDuplicatesPage>		mpDuplicatesPage;
	Ptr<CIDERefactoringPage>	mpRefactoringPage;
	Ptr<CIDESolutionPage>		mpSolutionPage;
	Ptr<CIDEClaudePage>			mpClaudePage;
	Ptr<CIDEEditorPage>			mpEditorPage;
	Ptr<CIDETodoPage>			mpTodoPage;
	Ptr<CIDEInspectionsPage>	mpInspectionsPage;
	Ptr<CIDEIndexingPage>		mpIndexingPage;
	Ptr<CIDEGitPage>			mpGitPage;
	bool						mbInspections;  //The dialog is to be shown on its Inspections page,
	CChars						mszCheck;  //with this check selected, if it names one.
	bool						mbKeyRepeat;  //Held keys repeat (CComponentInput::SetRepeat), Settings' Editor page's.
	uint32						muiKeyRepeatDelay;
	uint32						muiKeyRepeatRate;
	uint32						muiCodeFontSize;  //Every code view's font (the code font family's default size), zoomed.
	bool						mbWheelZoom;  //Control and the wheel over code zoom it.

public:
	void		Init(CIDEContent* pcContent);
	void		Class(void) override;
	void		Free(void) override;

	void		AddCommands(Ptr<CCommandSet> pCommands);
	void		ShowInspections(const char* szCheck);
	void		ReadKeymap(const char* szFile);
	const char*	GetKeymapFile(void) const;
	void		ReadSettings(const char* szFile);
	bool		WriteSettings(void);
	const char*	GetSettingsFile(void) const;
	void		SetKeyRepeat(bool bRepeat, uint32 uiDelay, uint32 uiRate);
	void		ApplyKeyRepeat(void);
	bool		IsKeyRepeat(void) const;
	uint32		GetKeyRepeatDelay(void) const;
	uint32		GetKeyRepeatRate(void) const;
	void		SetCodeFont(uint32 uiSize, bool bWheelZoom);
	void		ApplyCodeFontSize(void);
	uint32		GetCodeFontSize(void) const;
	bool		IsWheelZoom(void) const;
	void		AddViewItems(Ptr<CMenuContainer> pMenu);
	void		AddZoomWheel(Ptr<CComponent> pRoot);
	void		IncreaseFontSize(void);
	void		DecreaseFontSize(void);
	void		ResetFontSize(void);

	void		ShowCaptureWhenDrawn(CKeymapPage* pcPage) override;

protected:
	void		ShowDialog(void);
	size		FindPage(const char* szTitle);
	void		ReadKeyRepeat(CMarkupTag* pcSettings);
	void		ReadCodeFont(CMarkupTag* pcSettings);
	void		ZoomCodeFont(uint32 uiSize);
	void		ZoomWheel(SComponentInputEvent* psEvent);
};


#endif // __IDE_SETTINGS_H__

