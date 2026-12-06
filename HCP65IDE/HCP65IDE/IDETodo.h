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
#ifndef __IDE_TODO_H__
#define __IDE_TODO_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Regex.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/TabbedContainer.h"
#include "IDEFeature.h"
#include "IDEResultsPane.h"
#include "IDESteppable.h"


class CIDEContent;
class CTextArea;


//A comment's part a TODO pattern matched: its line and column (from 0, the column in bytes) and its length, from the
//match to the end of the comment on that line, and the file it is in (by index, in the files searched).
struct SIDETodoItem
{
	size	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iLength;
};


typedef CArrayTemplate<SIDETodoItem>	CArrayIDETodoItems;


//The TODO tool window, as IntelliJ IDEA's: the comments that match the TODO patterns (\bTODO\b and \bFIXME\b to
//start with, case not mattering, editable on Settings' TODO page), in a Project tab (every C and C++ file of the
//workspace, searched a few files at each tick once the window is shown, and again with Rerun) and a Current File tab
//(the active editor's file as it has it, again after each edit).  Each row is its comment's line, the matched part
//marked, under its file.  Each tab is a results pane: a double click, enter or Jump to Source (F4) opens an item's
//place, and Next and Previous Occurrence step through the tab shown.  It has no key: View opens it.
//
//The editor colours a comment's matched part, to the comment's end on its line, in the TODO colour
//(GetIDETodoColour), over the comment's (ApplyIDEHighlights).
//Design page: Docs/ide/design/navigation.md
class CIDETodo : public CIDEFeature, public CIDEResultsSource, public CIDESteppable, public CIDEResultsWindow
{
CONSTRUCTABLE(CIDETodo);
DESTRUCTABLE(CIDETodo);
protected:
	Ptr<CTabbedContainer>	mpTabs;
	Ptr<CIDEResultsPane>	mpProjectPane;
	Ptr<CIDEResultsPane>	mpFilePane;
	Ptr<CTabComponent>		mpProjectTab;
	Ptr<CTabComponent>		mpFileTab;
	Ptr<CDockPane>			mpTool;

	CArrayChars				maszPatterns;  //As typed, each a regular expression.
	CArrayTemplate<CRegex>	macRegexes;  //maszPatterns' that compiled, made all at once (they don't move).

	CArrayChars				maszProjectFiles;  //The workspace's C and C++ files, searched and to search.
	size					muiNextFile;  //In maszProjectFiles.
	bool					mbProjectStarted;  //A search was started since the solutions changed or Rerun.
	CArrayIDETodoItems		masProject;  //What it found, by file then place.

	CChars					mszShownFile;  //The Current File tab's file, empty for none.
	size					muiShownChanges;  //Its editor's change count when it was searched.
	bool					mbShownAny;  //The tab has been shown at least once.
	CArrayChars				maszShownFile;  //The Current File tab's one file, for its items.
	CArrayIDETodoItems		masShown;

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				CreatePane(SDockPlace* psPlace);
	bool				Update(void);
	void				ShowFileTab(bool bFile);
	bool				IsFileTabShown(void);
	Ptr<CDockPane>		GetTool(void) const;
	Ptr<CIDEResultsPane>	GetProjectPane(void) const;
	Ptr<CIDEResultsPane>	GetFilePane(void) const;

	void				SetPatterns(CArrayChars* paszPatterns);
	CArrayChars*		GetPatterns(void);
	bool				FindInComment(const char* szText, size uiStart, size uiEnd, size* puiMatch);
	void				FindTodos(const char* szText, size uiLength, size uiFile, CArrayIDETodoItems* pasDest);
	void				ColourTodos(Ptr<CTextArea> pTextArea, CArrayHighlights* pacHighlights);

	const char*			GetResultsWindowName(void) override;
	Ptr<CIDEResultsPane>	GetResultsPane(void) override;
	void				Clear(void) override;
	void				ReadSettings(CMarkupTag* pcSettings) override;
	void				WriteSettings(CXMLWriter* pcWriter) override;

	bool				GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest) override;
	bool				RerunsResults(void) override;
	bool				CanRerunResults(CIDEResultsPane* pcPane) override;
	void				RerunResults(CIDEResultsPane* pcPane) override;

	Ptr<CDockPane>		GetSteppablePane(void) const override;
	const char*			GetSteppableName(void) override;
	bool				HasSteps(void) override;
	bool				Step(bool bNext, bool bKeepKeys) override;

protected:
	void				KillRegexes(void);
	void				StartProject(void);
	bool				SearchProject(void);
	void				SearchFileText(const char* szFile, size uiFile, CArrayIDETodoItems* pasDest);
	void				UpdateFile(void);
	void				ShowItems(Ptr<CIDEResultsPane> pPane, CArrayIDETodoItems* pasItems, CArrayChars* paszFiles, const char* szNone);
	Ptr<CIDEResultsPane>	GetShownPane(void);
};


ARGB32	GetIDETodoColour(void);


#endif // __IDE_TODO_H__

