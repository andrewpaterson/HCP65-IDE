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
#ifndef __IDE_DUPLICATES_H__
#define __IDE_DUPLICATES_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/TreeContainer.h"
#include "IDEResultsPane.h"
#include "IDERefactorUnit.h"
#include "IDESteppable.h"
#include "IDEScope.h"
#include "IDEDuplicateSearch.h"


class CIDEContent;
class CMarkupTag;
class CXMLWriter;
struct SIDEPlaceChange;


#define IDE_DUPLICATES_MINIMUM_STATEMENTS	3	//The smallest run of a function's statements listed, as Settings has it to begin with.
#define IDE_DUPLICATES_MINIMUM_TOKENS		20




//IntelliJ IDEA's Locate Duplicates as Find Duplicates (Edit, Control+Alt+Shift+D): where else in a scope (CIDEScope)
//the code at the caret is written, its names apart (CIDEDuplicateMatcher).  Selected, an expression is looked for
//(inside any statement: "x * x + y * y" is in "d = sqrt(a * a + b * b);") and statements of one block are looked
//for as a run of statements.  With nothing selected, the function the caret is in is: the places its whole body is
//written are listed first, then the runs of its statements written elsewhere, the longest first, of at least
//muiMinimumStatements statements (counting those inside them) and muiMinimumTokens tokens (Settings, Find
//Duplicates).  The function's variables and parameters may have other names at another place, always the same
//others, that are that place's function's variables and parameters; with mbLiteralsFree (the dialog's tick) its
//literals may be others of the same kind.
//
//The dialog asks for the scope and the tick.  The files of the scope (the workspace's project files in it, C and C++
//ones) are searched a few at a time, at each window tick, so the IDE carries on meanwhile: a file is parsed
//(CIDERefactorUnit) only if it has every name some statement looked for must be written with (CIDEDuplicateSearch, the
//search engine).  The Duplicates tool
//window lists what was found: a group for each part of what was looked for, each of its places under it, which opens
//it (a results pane, CIDEResultsPane: a place's node's data is its index in masPlaces, and one).  Their places follow
//their files' edits, and Next and Previous Occurrence step through them.
class CIDEDuplicates : public CIDEFeature, public CIDESteppable, public CIDEResultsSource, public CIDEResultsWindow
{
friend class CIDEScript;
CONSTRUCTABLE(CIDEDuplicates);
DESTRUCTABLE(CIDEDuplicates);
protected:
	Ptr<CDialog>					mpDialog;  //While it is shown.

	//The settings: the dialog's and the Settings page's.
	EIDEScope						meScope;
	CChars							mszDirectory;
	bool							mbLiteralsFree;
	size							muiMinimumStatements;
	size							muiMinimumTokens;

	//Where what is looked for is: the selection, or the caret (an empty selection) in a function.  Rerun looks there.
	CChars							mszWhatFile;
	int32							miWhatLine;
	int32							miWhatColumn;
	int32							miWhatEndLine;
	int32							miWhatEndColumn;

	//The search, while there is one (mbSearching), of mcScope's files: what is looked for, parsed, and how far it has got.
	bool							mbSearching;
	CIDEScope						mcScope;
	CIDEDuplicateSearch				mcSearch;

	//What was found.
	CArrayChars						maszFiles;  //The files places are in.
	CArrayIDEDuplicateGroups		masGroups;
	CArrayIDEDuplicatePlaces		masPlaces;  //By group, then file, then where.
	CChars							mszFoundTitle;
	bool							mbFound;
	bool							mbMoved;  //Edits have moved places since the tree was shown, the last at miMoved.
	int64							miMoved;

	//The Duplicates tool window.
	Ptr<CIDEResultsPane>			mpPane;
	Ptr<CDockPane>					mpTool;

public:
	const char*			GetResultsWindowName(void) override;
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void					AddCommands(Ptr<CCommandSet> pCommands);
	void					AddEditItems(Ptr<CMenuContainer> pMenu);
	void					CreatePane(SDockPlace* psPlace);
	bool					CanFindDuplicates(void);
	void					QueueFindDuplicates(void);
	bool					ShowDialog(void);
	bool					TakeWhat(void);
	void					PutWhatBack(const char* szFile, int32 iLine, int32 iColumn, int32 iEndLine, int32 iEndColumn);
	bool					Start(bool bRerun, bool bWait);
	void					WaitForSearch(void);

	void					SetSettings(EIDEScope eScope, const char* szDirectory, bool bLiteralsFree);
	void					SetMinimums(size uiStatements, size uiTokens);
	EIDEScope				GetScope(void) const;
	const char*				GetDirectory(void) const;
	bool					IsLiteralsFree(void) const;
	bool					IsSearching(void) const;
	size					GetMinimumStatements(void) const;
	size					GetMinimumTokens(void) const;
	void					ReadSettings(CMarkupTag* pcSettings) override;
	void					WriteSettings(CXMLWriter* pcWriter) override;

	void					Clear(void) override;
	void					AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange) override;
	void					FileRenamed(const char* szFrom, const char* szTo);
	void					Detach(void);
	int64					Poll(int64 iNow) override;
	Ptr<CTreeContainer>		GetTree(void);
	Ptr<CIDEResultsPane>	GetResultsPane(void) override;
	Ptr<CDockPane>			GetTool(void) const;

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
	void	ShowQueuedDialog(void);
	void	StopSearch(void);
	bool	SearchSome(int64 iUntil);
	void	FinishSearch(void);
	void	ShowResults(bool bKeepSelected);
	size	FindGroupEnd(size uiFirst);
	size	CountShown(size uiFirst, size uiEnd);
	void	AppendGroupName(SIDEDuplicateGroup* psGroup, CChars* pszDest);
};


#endif // __IDE_DUPLICATES_H__

