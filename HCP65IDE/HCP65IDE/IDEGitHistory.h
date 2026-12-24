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
#ifndef __IDE_GIT_HISTORY_H__
#define __IDE_GIT_HISTORY_H__
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEGitCommitPane.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/SplitContainer.h"
#include "WindowLib/TabComponent.h"
#include "WindowLib/TreeTable.h"
#include "GitLib/GitLog.h"


class CIDEContent;


//A file's history: a tab of the Git tool window with the commits that changed the file, by the names it had before too,
//and the one selected beside them.  Enter, a double click or Control+D on one opens what it did to the file; its menu
//has that, Compare with Local and Copy Revision Number.
class CIDEGitHistoryTab : public CIDEFeature
{
CONSTRUCTABLE(CIDEGitHistoryTab);
DESTRUCTABLE(CIDEGitHistoryTab);
protected:
	CChars					mszFile;
	CGitRepository*			mpcRepository;
	CGitLog					mcLog;
	CChars					mszHead;	//The repository's when the history was read.
	size					muiShown;	//How many of the commits have rows.
	Ptr<CCommandSet>		mpCommands;
	Ptr<CMenuContainer>		mpMenu;
	Ptr<CTreeTable>			mpTable;	//A node's data is its commit's place in the log and one.
	Ptr<CIDEGitCommitPane>	mpDetails;
	Ptr<CSplitContainer>	mpSplit;
	Ptr<CTabComponent>		mpTab;

public:
	void				Init(CIDEContent* pcContent, const char* szFile, CGitRepository* pcRepository);
	void				Class(void) override;
	void				Free(void) override;

	bool				Poll(void);
	bool				IsShown(void);
	bool				IsOf(const char* szFile) const;
	Ptr<CTabComponent>	GetTab(void) const;
	Ptr<CTreeTable>		GetTable(void) const;
	Ptr<CCommandSet>	GetCommands(void) const;
	void				Print(CChars* pszDest);

protected:
	void				StartLog(void);
	SGitLogCommit*		GetSelectedCommit(void);
	void				CommitSelected(void);
	bool				HasCommit(void);
	bool				HasLocalFile(void);
	void				ShowDiff(void);
	void				CompareWithLocal(void);
	void				CopyHash(void);
};


//Git, Show History for the active file, and Git, Show History in Solution Explorer's menu for the file selected there:
//its tab, one for each file, until it is closed or the solutions are.
class CIDEGitHistory : public CIDEFeature
{
CONSTRUCTABLE(CIDEGitHistory);
DESTRUCTABLE(CIDEGitHistory);
protected:
	CArray<CIDEGitHistoryTab>	maTabs;

public:
	void					Init(CIDEContent* pcContent);
	void					Class(void) override;
	void					Free(void) override;

	void					AddCommands(Ptr<CCommandSet> pCommands);
	void					AddExplorerItems(Ptr<CMenuContainer> pMenu);
	void					ListenToTabs(void);
	bool					ShowHistory(void);
	bool					ShowFileHistory(const char* szFile);
	int64					PollHistories(void);
	void					Clear(void);
	bool					AreShown(void);
	Ptr<CIDEGitHistoryTab>	GetShown(void);

protected:
	bool					CanShowHistory(void);
	bool					ShowExplorerHistory(void);
	bool					CanShowExplorerHistory(void);
	bool					GetExplorerFile(CChars* pszDest);
	void					TabRemoved(CTabComponent* pcTab, CComponent* pcPage);
};


#endif // __IDE_GIT_HISTORY_H__

