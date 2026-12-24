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
#ifndef __IDE_DIFFS_H__
#define __IDE_DIFFS_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/DiffView.h"
#include "StandardLib/Array.h"
#include "IDEDiffTab.h"
#include "IDEEditorTab.h"


class CIDEContent;


//IntelliJ IDEA's diff viewer: a file compared with its last commit (Git, Compare with HEAD), a branch or a revision,
//or with another file (File, Compare with File), side by side in a document tab of its own.  A diff follows its
//files: edits in their editors, and new commits.
class CIDEDiffs : public CIDEFeature
{
friend class CIDEScript;
CONSTRUCTABLE(CIDEDiffs);
DESTRUCTABLE(CIDEDiffs);
protected:
	Ptr<CMenuContainer>	mpDiffMenu;  //The diff tabs' context menu, NULL until one is opened.
	Ptr<CDialog>	mpDialog;  //The branch or revision asked for, while it's shown.
	Ptr<CFileChooser>	mpFileChooser;  //The file to compare with, while it's shown.
	CArray<CIDEDiffTab>			maDiffTabs;			//A tab for each diff shown.
	Ptr<CIDEDiffTab>			mpActiveDiff;		//The selected tab's diff, NULL if it isn't one.
	size						muiNextDiff;		//Each diff's pane's ID is numbered.
public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void				AddGitItems(Ptr<CMenuContainer> pMenu);
	void				AddFileItems(Ptr<CMenuContainer> pFile);
	void				AddEditorItems(Ptr<CMenuContainer> pMenu);
	Ptr<CMenuContainer>	GetDiffMenu(void);
	void				AddCommands(Ptr<CCommandSet> pCommands);
	bool				CompareWithHead(void);
	bool				CompareWithRevision(const char* szRevision);
	bool				CompareWithFile(const char* szPath);
	bool				ShowCompareWithBranchDialog(void);
	bool				ShowCompareWithRevisionDialog(void);
	bool				ShowCompareWithFileDialog(void);
	bool				OpenDiff(const char* szLeftFile, const char* szLeftRevision, const char* szRightFile, const char* szRightRevision);
	bool				OpenCommitDiff(const char* szPreviousFile, const char* szPrevious, const char* szFile, const char* szRevision, bool bDeleted = false);
	bool				OpenChangeDiff(const char* szPreviousFile, const char* szFile, bool bDeleted);
	bool				CompareWithClipboard(void);
	bool				CompareWithDisk(Ptr<CIDEEditorTab> pTab, const char* szDiskText);
	bool				CanCompareWithClipboard(void);
	Ptr<CIDEDiffTab>	GetActiveDiff(void) const;
	void				SetActiveDiff(Ptr<CIDEDiffTab> pDiff);
	size				NumDiffs(void);
	Ptr<CIDEDiffTab>	GetDiff(size uiIndex);
	void				RemoveDiff(Ptr<CIDEDiffTab> pDiff);
	void				CloseAllDiffs(void);
	void				FindProjects(void);
	void				RefreshDiff(Ptr<CIDEDiffTab> pDiff);
	void				RefreshMovedDiffs(void);
	int64				PollDiffs(int64 iNow);
	Ptr<CIDEDiffTab>	FindDiffTab(CDockPane* pcPane);
	void				HighlightText(Ptr<CTextArea> pTextArea, size uiProject, const char* szFileName, const char* szText);

protected:
	void				HighlightDiffSide(Ptr<CDiffView> pView, ETextDiffSide eSide, size uiProject, const char* szFileName, const char* szText);
	Ptr<CIDEEditorTab>	GetComparedTab(void);
	Ptr<CIDEDiffTab>	CreateDiffTab(const char* szLeftFile, const char* szLeftRevision, const char* szRightFile, const char* szRightRevision);
	bool				ShowDiffTab(Ptr<CIDEDiffTab> pDiff);
	void				SetSideEmpty(Ptr<CIDEDiffTab> pDiff, ETextDiffSide eSide, const char* szWhy);
	bool				ReadDiffSide(CIDEDiffSide* pcSide, CChars* pszDest);
	void				MakeDiffTitle(CIDEDiffSide* pcSide, CIDEDiffSide* pcOther, CChars* pszDest);
};


#endif // __IDE_DIFFS_H__

