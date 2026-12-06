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
#ifndef __IDE_FIND_WINDOW_H__
#define __IDE_FIND_WINDOW_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/TextSearch.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/TreeContainer.h"
#include "WindowLib/DockManager.h"
#include "IDEFeature.h"
#include "IDEResultsPane.h"
#include "IDEResultsTabs.h"
#include "IDESteppable.h"
#include "IDEScope.h"
#include "IDEFindEngine.h"


class CIDEContent;
class CMarkupTag;
class CXMLWriter;
struct SIDEPlaceChange;


//One Find in Files, in a tab of the Find tool window: its results pane (CIDEResultsSearch's), the files it found the
//text in and where, its tree's first row, what it was found with (the text, how it had to match, the file mask and
//the scope, for Rerun and for what a result is replaced with), whether it is Replace in Files' and with what, and
//whether edits have moved its results since its tree was made.
class CIDEFindSearch : public CIDEResultsSearch
{
CONSTRUCTABLE(CIDEFindSearch);
DESTRUCTABLE(CIDEFindSearch);
public:
	CArrayChars				maszFoundFiles;  //The files the tree's results are in.
	CArrayIDEFindPlaces		masFound;  //The tree's results, each line's by its node's data less one.
	CChars					mszFoundTitle;  //The tree's first row, without how many are shown in how many files.
	bool					mbFoundMore;  //More were found than are listed.
	bool					mbFound;  //Something has been looked for.
	bool					mbMoved;  //Edits have moved results since the tree was shown, the last at miMoved.
	int64					miMoved;
	CTextSearch				mcFoundSearch;  //What the results were found with: what each is replaced with comes from it.
	bool					mbFoundSearch;  //mcFoundSearch is made.
	bool					mbFoundReplacing;  //The results are Replace in Files': each shows what it becomes.
	CChars					mszFoundReplace;  //With this.
	SIDEFindQuery			msFoundQuery;  //What was looked for, and how, and where, for Rerun.
	CIDEScope				mcFoundScope;

	void	Init(Ptr<CIDEResultsPane> pPane);
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


//The Find tool window (CleanupPlan3 G7: it was CIDEFindInFiles'), beside Find Usages.  Each Open in Find Window (Find in
//Files' button, Open) shows what it finds in the tab that is chosen, named for the text, unless that tab is pinned (Pin
//Tab, on the toolbar): then a new tab is made (CIDEResultsTabs, as Find Usages' window has).  Every result (up to
//IDE_FIND_RESULTS_MAXIMUM) is listed: a tree of the files and under each its lines, which opens the place (a results
//pane, CIDEResultsPane: a line's node's data is its result's index, and one).  Their places follow their files' edits,
//and Next and Previous Occurrence step through them.  Rerun looks again for a tab's own text, in its own scope
//(Search).  It searches with its own CIDEFindEngine.
//
//A tab of Replace in Files' shows what each result becomes after it, and its Replace All and Replace Selected (the
//selected result, or those under the selected file) replace them: the files are opened and edited in their editors,
//all as one undo (the refactorings' group), and left for Save All.  A result whose text has changed since it was
//found is left.
class CIDEFindWindow : public CIDEFeature, public CIDESteppable, public CIDEResultsSource, public CIDEResultsTabsOwner, public CIDEResultsWindow
{
CONSTRUCTABLE(CIDEFindWindow);
DESTRUCTABLE(CIDEFindWindow);
protected:
	CIDEFindEngine			mcEngine;  //Open in Find Window's and Rerun's search.
	Ptr<CIDEResultsTabs>	mpTabs;  //A tab for each search.
	Ptr<CIDEFindSearch>		mpSearch;  //The chosen tab's: what the tool window shows.
	Ptr<CDockPane>			mpTool;
	Ptr<CMessageDialog>		mpReplaceDialog;  //While Replace All's question is shown.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void					CreatePane(SDockPlace* psPlace);
	size					Open(SIDEFindQuery* psQuery, EIDEScope eScope, const char* szDirectory, bool bReplace, const char* szReplace);
	size					Search(void);
	size					ReplaceAllFound(bool bAsk);
	size					ReplaceSelectedFound(void);
	size					ReplaceFound(CArrayInt* paiResults);
	bool					CanReplaceFound(void);
	void					AppendReplaceQuestion(CChars* pszDest);
	Ptr<CIDEResultsSearch>	CreateResultsSearch(void) override;
	void					ResultsSearchChosen(Ptr<CIDEResultsSearch> pSearch) override;
	Ptr<CIDEResultsTabs>	GetTabs(void) const;

	void					Clear(void) override;
	void					AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange) override;
	void					FileRenamed(const char* szFrom, const char* szTo);
	void					Detach(void);
	void					ReadSettings(CMarkupTag* pcSettings) override;
	void					WriteSettings(CXMLWriter* pcWriter) override;
	int64					Poll(int64 iNow) override;
	Ptr<CTreeContainer>		GetFindTree(void);
	Ptr<CIDEResultsPane>	GetResultsPane(void) override;
	Ptr<CDockPane>			GetTool(void) const;
	const char*				GetResultsWindowName(void) override;

	Ptr<CDockPane>			GetSteppablePane(void) const override;
	const char*				GetSteppableName(void) override;
	bool					HasSteps(void) override;
	bool					Step(bool bNext, bool bKeepKeys) override;
	bool					GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest) override;
	bool					RerunsResults(void) override;
	bool					CanRerunResults(CIDEResultsPane* pcPane) override;
	void					GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest) override;
	void					RerunResults(CIDEResultsPane* pcPane) override;
	bool					ExcludesResults(void) override;
	void					ShowResultsAgain(CIDEResultsPane* pcPane) override;

protected:
	void				ReplaceAllClicked(void);
	void				ReplaceSelectedClicked(void);
	void				AddNodeResults(int32 iNode, CArrayInt* paiResults);
	size				SearchAgain(bool bKeepMarks);
	void				AddReplacedResults(CArrayInt* paiResults, size* puiFiles);
	bool				GetReplacement(const char* szText, size uiLength, SIDEFindPlace* psPlace, CChars* pszDest);
	void				ShowResults(bool bKeepSelected);
	size				GetCommonDirectoryLength(void);
};


#endif // __IDE_FIND_WINDOW_H__
