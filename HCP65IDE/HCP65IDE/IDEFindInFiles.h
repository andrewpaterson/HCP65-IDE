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
#ifndef __IDE_FIND_IN_FILES_H__
#define __IDE_FIND_IN_FILES_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/TextSearch.h"
#include "BaseLib/TextFile.h"
#include "WindowLib/FindInFilesDialog.h"
#include "WindowLib/MessageDialog.h"
#include "BaseLib/ArrayInt.h"
#include "WindowLib/TreeContainer.h"
#include "IDEResultsPane.h"
#include "IDEResultsTabs.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/CommandSet.h"
#include "IDECodeModel.h"
#include "IDEDocuments.h"
#include "IDESteppable.h"
#include "IDEScope.h"
#include "IDEFindEngine.h"


class CIDEContent;
class CIDEFileLines;
struct SIDEPlaceChange;






//IntelliJ IDEA's Find in Files (Control+Shift+F): the text typed is looked for in a scope's files (CIDEScope: the
//solutions', the startup solution's, the active file's project's, the active file, the open files, or those in a
//directory and under it; a tab of the dialog each), whatever its case unless Match case, and as whole words with Words.  Its dialog (CFindInFilesDialog, whose searcher it is) previews the first results as the text is
//typed, each with its file's code under them; enter opens the selected one.  An open file is searched as its editor has
//it.  What was typed, and how, is remembered for the next time; text selected in the editor (on one line) is what is
//looked for instead.
//
//Open in Find Window lists every result in the Find tool window (CIDEFindWindow).  The button beside the dialog's
//directory opens a chooser of folders.
//
//The preview is coloured as an editor is, by the edits thread (CIDEEditedFiles::HighlightPreview), a moment after it is
//shown: the dialog's ticks ask for what it made.
//
//The text can be a regular expression (Regex: BaseLib's CRegex; one that isn't is said to be wrong, where the count
//is), and a file mask keeps the search to some of the scope's files: "*.cpp, *.h", names with * and ?, whatever
//their case, parted by commas, a ! before one leaving its files out ("*.h, !Test*").  Both are remembered.
//
//Replace in Files (Control+Shift+R) is the same dialog with what to replace with (a regular expression's $1 is a
//group).  Its Replace All asks, then replaces everything found (as the Find tool window's Replace All does); its Open
//in Find Window lists what was found with what each becomes after it.
//
//The search is a little at a time (CIDEFindEngine::SearchSome): a directory's files are listed, or a file is searched,
//until the time is up, so the dialog is never kept from the keys.
class CIDEFindInFiles : public CIDEFeature, public CFindInFilesSearcher, public CIDEPreviewAsker
{
friend class CIDEScript;
CONSTRUCTABLE(CIDEFindInFiles);
DESTRUCTABLE(CIDEFindInFiles);
protected:
	Ptr<CFindInFilesDialog>	mpDialog;  //While Find in Files is shown.

	//What was typed last, and how.
	SIDEFindQuery			msQuery;
	CChars					mszDirectory;
	EIDEScope				meScope;
	CChars					mszReplace;  //What Replace in Files last replaced with.

	//The dialog's search.
	CIDEFindEngine			mcEngine;
	EIDEScope				maeDialogScopes[IS_Count];  //The scope of each of the dialog's tabs.
	size					muiDialogScopes;

	Ptr<CFileChooser>		mpDirectoryChooser;  //While the dialog's directory is being chosen.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void					AddCommands(Ptr<CCommandSet> pCommands);
	void					AddEditItems(Ptr<CMenuContainer> pMenu);

	void					FindInFiles(void);
	void					ReplaceInFiles(void);
	bool					ShowFind(bool bReplace = false);
	bool					CreateFind(bool bReplace = false);
	bool					OpenFindChoice(void);
	Ptr<CFindInFilesDialog>	GetFind(void) const;
	size					OpenInFindWindow(bool bReplace);
	SIDEFindQuery*			GetQuery(void);
	void					ReadQuerySettings(CMarkupTag* pcTag);
	void					WriteQuerySettings(CXMLWriter* pcWriter);

	void					FindStart(SFindInFilesQuery* psQuery) override;
	bool					FindStep(CFindInFilesItems* pcDest) override;
	bool					FindPreviewPlace(SFindInFilesItem* psItem, CChars* pszTitle, size* puiStart, size* puiLength) override;
	bool					FindPreviewText(SFindInFilesItem* psItem, CChars* pszText) override;
	void					FindPreviewShown(SFindInFilesItem* psItem, Ptr<CTextArea> pPreview, bool bNewText) override;
	bool					FindProblem(CChars* pszDest) override;
	bool					FindChooseDirectory(const char* szDirectory, CChars* pszDest) override;
	void					FindPreviewShownTitle(const char* szTitle, CChars* pszDest) override;
	void					PreviewHighlighted(const char* szFileName, CArrayHighlights* pacHighlights) override;
	void					DialogTick(void);

	void					Detach(void);


protected:
	void				ShowQueuedFind(void);
	void				ShowQueuedReplace(void);
	void				GetInitialText(CChars* pszDest);
	void				GetInitialDirectory(CChars* pszDest);
	size				FindDialogScope(EIDEScope eScope);
};



#endif // __IDE_FIND_IN_FILES_H__

