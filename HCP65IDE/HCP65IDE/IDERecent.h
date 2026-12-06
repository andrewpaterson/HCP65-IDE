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
#ifndef __IDE_RECENT_H__
#define __IDE_RECENT_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "IDEChooser.h"
#include "IDENavigationHistory.h"
#include "IDEUserFile.h"


class CIDEContent;
class CIDEEditorTab;
struct SIDEPlaceChange;


#define IDE_RECENT_FILES		50	//The most files kept as recent.
#define IDE_RECENT_WRITE		2000	//Milliseconds after the recent files change before the user's file is written.


//A file that was shown in an editor: where its caret was when it was last looked at here.
struct SIDERecentFile
{
	CChars	szFile;
	int32	iLine;
	int32	iColumn;
};


typedef CArrayTemplate<SIDERecentFile>	CArrayIDERecentFiles;


//What the chooser is choosing among.
enum EIDERecentChooser
{
	IRC_None,
	IRC_Files,
	IRC_Locations,
	IRC_SelectIn,
};


//Select In's targets.
enum EIDESelectInTarget
{
	ISI_SolutionExplorer,
	ISI_Structure,
	ISI_Bookmarks,
	ISI_Problems,
	ISI_Count
};


//Getting about between files by where the user has been (NavigationPlan.txt's stage E), as IntelliJ IDEA's.  It
//keeps the files shown in editors, the most recently shown first, the closed ones too (heard from the content as a
//tab is chosen or closed).  The places the text was edited are CIDENavigationHistory's, and the Switcher and Select
//Next and Previous Tab CIDESwitcher's (CleanupPlan3 G10).
//
//  - Recent Files (Control+E): a chooser of them, the open ones first, the file shown before this one selected so
//    Control+E then Enter goes back to it; typing filters.  A closed one opens where its caret was.  Its button
//    lists only the files edited this session (those the places edited are in), and back.
//  - Recent Locations (Control+Shift+E): a chooser of the places Back has, the newest first, each its line's text
//    with its file and line and a preview of the code; its button lists only the places edited, and back.
//  - Reopen Closed Tab: the tab closed last, where its caret was.
//  - Select In (Alt+F1): a chooser of where the active file can be shown selected: Solution Explorer, Structure.
//
//The recent files are the workspace's user's, kept in its .hcp65user (a part of CIDEUserFile) where settings are
//kept.
class CIDERecent : public CIDEFeature, public CIDEUserPart
{
CONSTRUCTABLE(CIDERecent);
DESTRUCTABLE(CIDERecent);
protected:
	CArrayIDERecentFiles		masFiles;  //The most recently shown first.
	CArrayChars					maszClosed;  //The files of tabs that were closed, the last closed last.
	Ptr<CIDEChooser>			mpChooser;
	EIDERecentChooser			meChooser;
	CArrayInt					maiSelectIn;  //Select In's targets as its chooser lists them (EIDESelectInTarget).
	bool						mbChangedOnly;  //Recent Locations lists the places edited.
	bool						mbEditedOnly;  //Recent Files lists the files edited.
	bool						mbDirty;  //The recent files have changed since the user's file was written, at miDirty.
	int64						miDirty;
	bool						mbLettingGo;  //The workspace is closing: its tabs' closing isn't the user's.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddNavigateItems(Ptr<CMenuContainer> pMenu);
	void	AddWindowItems(Ptr<CMenuContainer> pMenu);

	void	FileShown(Ptr<CIDEEditorTab> pTab);
	void	FileClosed(Ptr<CIDEEditorTab> pTab);
	void	FileRenamed(const char* szFrom, const char* szTo);
	void	Detach(void);
	void	LetGo(void);
	void	Clear(void);
	int64	Poll(int64 iNow);

	bool	ShowRecentFiles(void);
	bool	ShowRecentLocations(void);
	bool	ReopenClosedTab(void);
	bool	CanReopenClosedTab(void);
	bool	ShowSelectIn(void);
	bool	HasEditor(void);

	size				NumFiles(void) const;
	SIDERecentFile*		GetFile(size uiIndex);
	void				Print(CChars* pszDest);

	void	WriteUser(CXMLWriter* pcWriter) override;
	void	ReadUser(CMarkupTag* pcRoot) override;

protected:
	int32	FindFile(const char* szFile);
	void	Remember(const char* szFile, int32 iLine, int32 iColumn, bool bFront);
	void	RemoveAll(void);
	void	RecentChanged(void);
	void	BeginChooser(EIDERecentChooser eChooser, const char* szTitle, bool bFilter, bool bPreview, const char* szButton);
	void	Chosen(void);
	void	ButtonClicked(void);
	void	ReopenLocations(void);
	void	ReopenFiles(void);
	bool	IsEdited(const char* szFile);
};


#endif // __IDE_RECENT_H__

