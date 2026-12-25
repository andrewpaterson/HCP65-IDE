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
#ifndef __IDE_SOLUTIONS_H__
#define __IDE_SOLUTIONS_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/CommandSet.h"
#include "BaseLib/ArrayChars.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/DockManager.h"
#include "SolutionExplorer.h"
#include "BuildLib/BuildWorkspace.h"
#include "BaseLib/RecentFiles.h"


class CXMLWriter;
class CMarkupTag;
class CIDEContent;


//What Solution Explorer's menu copies of the node selected.
enum EIDEExplorerCopy
{
	IEC_Name,
	IEC_FullPath,
	IEC_RelativePath,
};


//The solutions open: File's Open Project/Solution, Add Solution, Close Solution and Recent Solutions, Solution
//Explorer's Set as Startup Solution and Remove, the workspace they make (kept beside them), the git repositories their
//files are in, and the settings files kept beside the startup solution.
class CIDESolutions : public CIDEFeature
{
friend class CIDEScript;
CONSTRUCTABLE(CIDESolutions);
DESTRUCTABLE(CIDESolutions);
protected:
	Ptr<CMenuContainer>		mpRecentMenu;  //File, Recent Solutions: an item for each, or one saying there are none.
	Ptr<CSolutionExplorer>	mpExplorer;  //The solutions' projects, folders and files.
	Ptr<CDockPane>			mpExplorerTool;
	Ptr<CMenuContainer>		mpExplorerMenu;  //The selected node's, made as it opens.
	Ptr<CFileChooser>		mpFileChooser;  //The solution to open or add, while it's shown.
	CRecentFiles			mcRecent;			//The solutions and workspaces opened last.
	CChars					mszRecentFile;		//Where they are kept, empty if they aren't.
	CChars					mszQueuedOpen;		//A recent one chosen, opened at the next tick (OpenQueuedSolution).
	bool					mbAlwaysSelect;		//Solution Explorer selects the file of the editor shown.
	bool					mbSingleClick;		//Solution Explorer opens a file with one click.
	bool					mbSelectPosted;		//SelectActiveFile is posted.
	bool					mbMenuBelowRows;	//Solution Explorer's menu was opened last below its rows.
public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void					AddFileItems(Ptr<CMenuContainer> pFile);
	void					CreateExplorerPane(SDockPlace* psPlace);
	void					ExplorerActivated(void);
	bool					ShowActiveFileInExplorer(void);
	bool					ShowFileInExplorer(Ptr<CIDEEditorTab> pTab);
	void					ShowNewWorkspace(void);
	void					FileShown(void);
	void					SelectActiveFile(void);
	void					ToggleAlwaysSelect(void);
	void					ToggleSingleClick(void);
	bool					IsAlwaysSelect(void);
	bool					IsSingleClick(void);
	void					SetExplorerOptions(bool bAlwaysSelect, bool bSingleClick);
	void					ReadSettings(CMarkupTag* pcSettings);
	void					WriteSettings(CXMLWriter* pcWriter);
	void					AddCommands(Ptr<CCommandSet> pCommands);
	Ptr<CSolutionExplorer>	GetExplorer(void) const;
	Ptr<CDockPane>			GetExplorerTool(void) const;
	Ptr<CMenuContainer>		GetExplorerMenu(void) const;
	bool					OpenSolution(const char* szFileName);
	bool					OpenSolutions(CArrayChars* paszFileNames);
	bool					AddSolution(const char* szFileName);
	bool					RemoveSolution(size uiSolution);
	bool					CloseSolution(size uiSolution);
	bool					CloseSelectedSolution(void);
	bool					OpenLastSolution(void);
	void					RememberOpenSolution(void);
	bool					IsSolutionFile(size uiSolution, size uiProject);
	bool					SetStartupSolution(size uiSolution);
	bool					SetStartupProject(size uiSolution, size uiProject);
	bool					CanSetStartupSolution(void);
	bool					CanSetStartupProject(void);
	bool					ShowOpenSolutionDialog(void);
	bool					ShowAddSolutionDialog(void);
	void					SetRecentFile(const char* szFile);
	void					ClearRecentSolutions(void);
	bool					OpenRecentSolution(size uiIndex);
	bool					IsSolutionOpen(void) const;
	bool					WriteWorkspace(void);
	void					WorkspaceChanged(bool bReindex);
	void					FindCodeFolders(CArrayChars* paszDest);
	bool					GetSettingsBaseFile(CChars* pszDest);
	const char*				GetStartupFile(void) const;
	void					ShowRecentMenu(void);

protected:
	Ptr<CMenuContainer>	CreateExplorerMenu(void);
	bool				GetSelectedRelativePath(CChars* pszDest);
	bool				GetSelectedCopy(EIDEExplorerCopy eCopy, CChars* pszDest);
	bool				CanCopySelected(EIDEExplorerCopy eCopy);
	void				CopySelected(EIDEExplorerCopy eCopy);
	bool				CanCopyName(void);
	bool				CanCopyFullPath(void);
	bool				CanCopyRelativePath(void);
	void				CopyName(void);
	void				CopyFullPath(void);
	void				CopyRelativePath(void);
	void				ExplorerMenuPressed(SComponentInputEvent* psEvent);
	void				ExplorerMenuKey(SComponentInputEvent* psEvent);
	void				ExplorerMenuOpening(CMenuContainer* pcMenu);
	bool				AddExplorerItem(const char* szCommand);
	void				WriteRecent(void);
	void				ReadFileTemplates(const char* szFileName);
	bool				CanShowProjectProperties(void);
	bool				ShowProjectProperties(void);
	bool				CanOpenWithSystemProgram(void);
	bool				OpenWithSystemProgram(void);
	void				LetGoOfWorkspace(void);
	void				OpenQueuedSolution(void);
	void				SetSelectedStartupSolution(void);
	void				SetSelectedStartupProject(void);
	void				RemoveSelectedSolution(void);
	void				RecentItemClicked(CMenuItem* pcItem);
};


#endif // __IDE_SOLUTIONS_H__

