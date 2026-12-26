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
#ifndef __IDE_RESULTS_PANE_H__
#define __IDE_RESULTS_PANE_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/TreeContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/SplitContainer.h"
#include "WindowLib/CodePreview.h"
#include "IDELocationPreview.h"
#include "WindowLib/Toolbar.h"
#include "WindowLib/CommandSet.h"
#include "IDEIcons.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/MarkupTag.h"
#include "IDECodeModel.h"
#include "IDEDocuments.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/Label.h"
#include "BaseLib/ArrayInt64.h"



//A part of a line of code that has a colour of its own: where it is in the line and what it is.
struct SIDELineColour
{
	size			uiStart;
	size			uiLength;
	ECPPHighlight	eKind;
};


size	FindIDELineColours(const char* szLine, size uiLength, SIDELineColour* asDest, size uiMaximum);


#define IDE_RESULTS_EXCLUDED_MARK	"(excluded) "	//Before an excluded row in Export's text, as IntelliJ's.
#define IDE_RESULTS_RESOLVED_MARK	"(resolved) "	//Before a row that has been dealt with (the Inspection Results tab's).
#define IDE_RESULTS_CHECKED_MARK	"[x] "			//Before a row with its check box ticked (Breakpoints'), and
#define IDE_RESULTS_UNCHECKED_MARK	"[ ] "			//not ticked.


const char*	GetIDEResultsCheckMark(CTreeContainer* pcTree, int32 iNode);


class CIDEContent;
class CIDEResultsPane;
struct SIDEPlaceChange;


//A results pane's empty text (CIDEResultsSource::GetEmptyText): szText, then " with " and the keys the keymap has now
//for each of aszCommands that has keys, joined as "A, B or C"; without any, szText alone.
void AppendIDEEmptyText(CIDEContent* pcContent, const char* szText, const char** aszCommands, size uiCommands, CChars* pszDest);


//Whatever fills a results pane with its tree (Find Usages, Find in Files): it knows where each result is.
class CIDEResultsSource
{
public:
	//The place of the result a node's data (above 0) is of.  psDest isn't initialised: its file name is made, for the
	//caller to kill, only if it answers true.
	virtual bool	GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest) =0;

	//Where what the results are of is declared (the symbol Find Usages found the usages of), made as a result's is.
	//False if they are of nothing that is declared, as text found is.
	virtual bool	GetDeclarationLocation(CIDEResultsPane* pcPane, SIDELocation* psDest);

	//Whether it ever looks again (the pane has a Rerun button; the user ruled it hidden where it never could, not dim
	//always); whether what was looked for can be looked for again now, and doing so.
	virtual bool	RerunsResults(void);
	virtual bool	CanRerunResults(CIDEResultsPane* pcPane);
	virtual void	RerunResults(CIDEResultsPane* pcPane);

	//What a pane with no results yet shows instead of its tree and preview, one dim centred line as IntelliJ's empty
	//views (Find Usages': "Find usages of a symbol with Alt+F7"); left empty, the default, the tree shows as it is.
	virtual void	GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest);

	//Whether its results can be excluded, included and removed, as IntelliJ's usage view's (Find Usages', Find in
	//Files', Duplicates', Bookmarks'; NextIDEWork.txt item 16); false, the default, for none.  Its tree made again
	//with the marks kept and the selected result kept, after rows were removed (the pane's IsResultRemoved says which
	//to leave out).
	virtual bool	ExcludesResults(void);
	virtual void	ShowResultsAgain(CIDEResultsPane* pcPane);

	//Whether results that can be excluded can be removed as well, true by default (the Inspection Results tab's can't, as
	//IntelliJ's); and told that Exclude or Include has changed which are excluded, for one whose rows say how many aren't.
	virtual bool	RemovesResults(void);
	virtual void	ExcludedResultsChanged(CIDEResultsPane* pcPane);

	//The selected result has changed, or the right side is shown again: for a source that shows more of it there than its
	//code (CIDEResultsPane::SetPreviewHolder).
	virtual void	ShowResultDetail(CIDEResultsPane* pcPane);

	//Whether a result has been dealt with (an Inspection Results finding whose fix was made): its row is dim, as a group's
	//with only such rows under it is, and Next and Previous Occurrence pass over it.  False, the default, for none.
	virtual bool	IsResultResolved(CIDEResultsPane* pcPane, int64 iData);

	//Whether a result may not be what was found any more (an Inspection Results finding whose line was edited): its row is
	//dim, but it is stepped to and a group with only such rows isn't dim.  False, the default, for none.
	virtual bool	IsResultChanged(CIDEResultsPane* pcPane, int64 iData);
};


//A results tool window (Find Usages', Find in Files', Find Duplicates', the Hierarchy's, Bookmarks', Problems', TODO's,
//Breakpoints'): what every one of them does, which the content asks of them all through one list
//(CIDEContent::GetResultsWindows), so none is left out of one (before, they were wired by hand into lists that
//disagreed).  The defaults do nothing.
class CIDEResultsWindow
{
public:
	//The script's name for it ("usages", "find", "duplicates", "hierarchy", "bookmarks", "problems"), and its pane
	//shown.
	virtual const char*				GetResultsWindowName(void) =0;
	virtual Ptr<CIDEResultsPane>	GetResultsPane(void) =0;

	//The solutions have gone, and the places found in them.
	virtual void	Clear(void) =0;

	//An edit of the open file szFile: the places found in it move with their text.
	virtual void	AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange);

	//Each tick: milliseconds until it should be looked at again, -1 if not until something changes.
	virtual int64	Poll(int64 iNow);

	//Its part of the settings' file (CIDESettings).
	virtual void	ReadSettings(CMarkupTag* pcSettings);
	virtual void	WriteSettings(CXMLWriter* pcWriter);
};


//What a tool window of places found shows (Find Usages', Find in Files' Find): a tree whose nodes with data above 0
//are results, each a line of a file, under nodes that group them (with data 0).  Its source makes the nodes (between
//BeginShow and EndShow) and says where each result is; the pane opens a result's place when it is double clicked or
//enter is pressed on it, steps through the results for Next and Previous Occurrence, and gives the keys back to the
//editor on escape.  As IntelliJ's, Jump to Source (F4) goes to where what the results are of is declared, whichever
//row is selected (or, for results of nothing declared, opens the selected one as enter does); a click or the arrow
//keys only select; and space doesn't open a result as enter does (the user, 2026-11-12).  Space and a character typed
//in the tree do nothing: they aren't given to the editor, which once had them typed into its file.  With Navigate with
//Single Click (SetNavigateOnSelect, off to start with) a result is opened as it is selected, by a click or the arrow
//keys, the tree keeping the keys.
//
//Its rows are made as IntelliJ's are (AddGroup, AddResult): a group's name with what is said of it after (how many
//are in it, its directory) dim, a file's with its file type's icon, and a result's line with its line number dim, the
//text found in the match font and anything noted of it dim.
//
//Right of the tree, across a sash, is a preview of the selected result (a CCodePreview): its file's code at its line,
//the text found coloured, as its editor has it if it is open, and coloured as an editor is by the edits thread a
//moment after.  Whether it is shown, and the tree's share of the pane, are settings its owner keeps (ReadSettings,
//WriteSettings) and are written when they change.
//
//A result's line is coloured as code is, as far as its own text says (keywords, numbers, strings, comments and
//directives), except the text found, which keeps the match font.  When its row is first shown (the tree's showing
//event, NodeShowing) its names are coloured too, by what the index has at their places, as the editor colours them;
//not in a file whose editor has changed since it was indexed.
//
//Down its left is a toolbar, as IntelliJ's: Rerun (its source looks again), Previous and Next Occurrence, Expand All
//and Collapse All, then whatever its source adds (Find Usages' groupings; AddToolbarCommand), then Preview,
//Navigate with Single Click, Autoscroll from Source (as the active editor's caret moves, the result nearest it in
//its file is selected: the last at or before its line, or the first after) and Export (the rows as they are shown,
//indented, saved as a text file or copied to the clipboard) (AddViewCommands, called by its owner after its own).  Their commands are the pane's own
//(GetCommands), not the application's: they have no keys.  A button is on while what it turns on is, and dim while it
//can't be used.
//
//The tree's context menu, as IntelliJ's: Jump to Source (F4), Copy (Control+C: the selected row's text, as it is
//shown), Expand All and Collapse All, then whatever its source adds (AddMenuCommand: Find's Replace Selected), and
//the command that Delete runs in the tree too (SetDeleteCommand: Bookmarks' Remove Bookmark).
//
//A source that excludes results (CIDEResultsSource::ExcludesResults) has, after Copy, IntelliJ's Exclude (Delete),
//Include (Insert) and Remove (Control+X; NextIDEWork.txt item 16).  Exclude strikes the selected row through and every
//row under it, and a group once every row under it is; nothing is taken out, and Next and Previous Occurrence step
//over it.  Include undoes it.  Remove takes the selected row out, and every row under it: its source makes the tree
//again without them (ShowResultsAgain), leaving out a group with nothing left in it, and nothing brings them back but
//a new search.  The marks are kept by a result's data, through the tree being made again (a grouping changed), until
//its source clears them (ClearMarks: a new search).  With a command of its own on Delete (Bookmarks') Exclude and
//Include have no keys.
//
//Whatever lets go of a pane before the IDE closes calls Detach first.
//A result's row, for colouring its names when it is first shown: its node, its place (its file in the pane's list),
//and where in its text the line's code starts and ends and how much white space was trimmed from the line's start.
struct SIDEResultRow
{
	int32	iNode;
	size	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iLength;
	size	uiNumber;
	size	uiTrimmed;
	size	uiLineEnd;
};


typedef CArrayTemplate<SIDEResultRow>	CArrayIDEResultRows;


class CIDEResultsPane : public CIDEFeature
{
CONSTRUCTABLE(CIDEResultsPane);
DESTRUCTABLE(CIDEResultsPane);
protected:
	CIDEResultsSource*	mpcSource;  //Not held: it holds the pane.
	Ptr<CTreeContainer>	mpTree;
	Ptr<CScrollPane>	mpScrollPane;
	Ptr<CInputAction>	mpEscapeAction;  //Escape in the tree goes back to the editor.
	Ptr<CInputAction>	mpJumpAction;  //F4 in it goes to the declaration.
	Ptr<CInputAction>	mpCopyAction;  //Control+C in it copies the selected row.
	Ptr<CInputAction>	mpDeleteAction;  //Delete in it runs its source's command (SetDeleteCommand), NULL for none.
	Ptr<CCommand>		mpDeleteCommand;
	Ptr<CMenuContainer>	mpMenu;  //The tree's context menu.
	Ptr<CGridContainer>	mpPanel;  //The toolbar and, right of it, the split.
	Ptr<CToolbar>		mpToolbar;
	Ptr<CCommandSet>	mpCommands;  //The toolbar's.
	Ptr<CSplitContainer>	mpSplit;  //The tree and, right of it, the preview.
	Ptr<CLabel>			mpEmptyLabel;  //In mpSplit's place while there are no results (CIDEResultsSource::GetEmptyText).
	bool				mbEmptyShown;
	Ptr<CCodePreview>	mpPreview;
	Ptr<CIDELocationPreview>	mpLocationPreview;  //Fills the preview from a result's place.
	CChars				mszNoun;  //What a result is called in the status line: "usages", "matches".
	bool				mbSelectOnOpen;  //A result opened from the tree has its text selected in its editor.
	bool				mbNavigateOnSelect;  //A result is opened as it is selected.
	bool				mbShowing;  //The tree is being made, or stepped through: what is selected isn't the user's doing.
	bool				mbAutoscroll;  //The result nearest the active editor's caret is selected as the caret moves.
	Ptr<CMessageDialog>	mpExportDialog;  //Export's, while it is shown.
	Ptr<CFileChooser>	mpExportChooser;
	Ptr<CCommand>		mpExcludeCommand;  //Its source's results can be excluded: these are its menu's, NULL if not.
	Ptr<CCommand>		mpIncludeCommand;
	Ptr<CCommand>		mpRemoveCommand;  //NULL as well if they can't be removed.
	Ptr<CInputAction>	mpIncludeAction;  //Insert in the tree.
	Ptr<CInputAction>	mpRemoveAction;  //Control+X in it.
	CArrayInt64			maiExcluded;  //The data of the results excluded, and of those removed, in order.
	CArrayInt64			maiRemoved;
	CArrayIDEResultRows	masRows;  //The results' rows (AddResult's), by node.
	CArrayChars			maszRowFiles;  //Their files, each run of a file's results one entry.
	size				muiLastRowFile;

public:
	void	Init(CIDEContent* pcContent, CIDEResultsSource* pcSource, const char* szNoun, bool bSelectOnOpen);
	void	Class(void) override;
	void	Free(void) override;

	Ptr<CTreeContainer>	GetTree(void) const;
	Ptr<CComponent>		GetComponent(void) const;

	int64				BeginShow(bool bKeepSelected);
	void				EndShow(int64 iSelectedData);
	void				EndShowAt(int32 iNode);
	bool				SelectResult(int64 iData);
	void				Clear(void);
	int32				AddGroup(int32 iParent, const char* szName, const char* szDetail, const char* szFileName = NULL);
	int32				AddTitle(const char* szTitle);
	int32				AddTitle(const char* szTitle, size uiCount);
	int32				AddFileGroup(int32 iParent, const char* szFileName, const char* szDetail);
	int32				AddFileGroup(int32 iParent, const char* szFileName, size uiCount);
	int32				AddResult(int32 iParent, CIDEFileLines* pcLines, const char* szFileName, int32 iLine, int32 iColumn, int32 iLength, const char* szNote, int64 iData);
	int32				AddSymbol(int32 iParent, const char* szName, const char* szDetail, uint8 uiKind, int64 iData);
	int32				AddMessage(int32 iParent, const char* szText, const char* szDetail, Ptr<CImageCel> pIcon, int64 iData);
	int32				AddNumberedMessage(int32 iParent, int32 iLine, const char* szText, const char* szNote, Ptr<CImageCel> pIcon, int64 iData);
	int32				FindResultNode(int64 iData);
	int64				GetResultData(int32 iNode);
	bool				IsResultExcluded(int64 iData);
	bool				IsResultRemoved(int64 iData);
	bool				IsNodeResolved(int32 iNode);
	void				SetResultExcluded(int64 iData, bool bExcluded);
	void				SetResultRemoved(int64 iData);
	void				ClearMarks(void);
	bool				Exclude(void);
	bool				Include(void);
	bool				Remove(void);
	bool				HasResults(void);
	bool				OpenResult(int32 iNode, bool bSelect);
	bool				Step(bool bNext, bool bKeepKeys);
	void				ShowSelected(void);
	bool				AutoscrollFromSource(const char* szFileName, int32 iLine);
	bool				IsAutoscrollFromSource(void);
	size				AppendShownText(CChars* pszDest);
	bool				ShowExport(void);
	void				Focus(void);
	void				Detach(void);

	Ptr<CCommandSet>	GetCommands(void) const;
	Ptr<CToolbar>		GetToolbar(void) const;
	void				AddToolbarCommand(Ptr<CCommand> pCommand, EIDEToolIcon eIcon);
	void				AddToolbarSeparator(void);
	void				AddMenuCommand(Ptr<CCommand> pCommand);
	void				AddMenuSeparator(void);
	void				SetDeleteCommand(Ptr<CCommand> pCommand);
	Ptr<CMenuContainer>	GetMenu(void) const;
	void				AddViewCommands(void);
	void				RefreshToolbar(void);
	bool				CanStep(bool bNext);

	void				SetNavigateOnSelect(bool bNavigate);
	bool				IsNavigateOnSelect(void);
	void				SetPreviewShown(bool bShown);
	void				SetPreviewHolder(Ptr<CComponent> pHolder);
	bool				IsPreviewShown(void);
	const char*			GetShownEmptyText(void);
	Ptr<CCodePreview>	GetPreview(void) const;
	void				ShowPreview(void);
	void				ReadSettings(CMarkupTag* pcTag);
	void				CopySettings(Ptr<CIDEResultsPane> pSource);
	void				WriteSettings(CXMLWriter* pcWriter);

protected:
	void				ResultActivated(void);
	void				ResultSelected(void);
	void				ShareChanged(void);
	void				UpdateEmpty(void);
	Ptr<CCommand>		CreateCommand(const char* szName, const char* szCaption, const char* szKeys, EIDEToolIcon eIcon, void(CIDEResultsPane::*fRun)(void), bool(CIDEResultsPane::*fEnabled)(void), bool(CIDEResultsPane::*fChecked)(void));
	void				AddCommand(const char* szName, const char* szCaption, EIDEToolIcon eIcon, void(CIDEResultsPane::*fRun)(void), bool(CIDEResultsPane::*fEnabled)(void), bool(CIDEResultsPane::*fChecked)(void));
	void				Rerun(void);
	bool				CanRerun(void);
	void				StepPrevious(void);
	void				StepNext(void);
	bool				CanStepPrevious(void);
	bool				CanStepNext(void);
	void				ExpandAll(void);
	void				CollapseAll(void);
	void				TogglePreview(void);
	void				ToggleNavigateOnSelect(void);
	void				ToggleAutoscroll(void);
	void				Export(void);
	void				ShowQueuedExport(void);
	bool				CanExport(void);
	void				ReturnToEditor(void);
	void				JumpToSource(void);
	void				CopySelectedRow(void);
	void				DeleteSelectedRow(void);
	bool				HasSelectedRow(void);
	void				AddDeleteAction(void);
	void				ExcludeSelected(void);
	void				IncludeSelected(void);
	void				RemoveSelected(void);
	bool				CanExclude(void);
	bool				CanInclude(void);
	bool				CanRemove(void);
	bool				SelectedHasResult(bool bExcluded);
	void				AddNodeResults(int32 iNode, CArrayInt64* paiDest);
	void				ShowMarks(void);
	bool				IsStepNode(int32 iNode);
	int32				FindSubtreeEnd(int32 iNode);
	void				SetResultRanges(SIDEResultRow* psRow, const char* szText, size uiTextLength, bool bNames);
	void				NodeShowing(CTreeContainer* pcTree, int32 iNode);
};


#endif // __IDE_RESULTS_PANE_H__

