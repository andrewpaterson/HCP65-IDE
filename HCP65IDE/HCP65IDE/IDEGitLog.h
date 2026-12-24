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
#ifndef __IDE_GIT_LOG_H__
#define __IDE_GIT_LOG_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEGitCommitPane.h"
#include "IDEGitGraphDraw.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/Label.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/SplitContainer.h"
#include "WindowLib/TabComponent.h"
#include "WindowLib/TextField.h"
#include "WindowLib/Toolbar.h"
#include "WindowLib/TreeTable.h"
#include "GitLib/GitLog.h"


class CIDEContent;


//The Git tool window's Log tab, as IntelliJ IDEA's: a repository's commits, newest first, each with the branches and tags
//at it, its author and its date, and beside them the one selected (CIDEGitCommitPane).  Over them are the filters: a text
//in the message (or a commit's hash), the branch, the author, the date and a path; what is typed is looked for once the
//typing stops.  While they are all of a branch's commits, or every branch's, lines are drawn from each to its parents
//(CIDEGitGraphDraw).  With files of several repositories open, a box chooses which one's log it is.
//
//The commits are read as the tab is first seen, without holding the window up, and again when the repository's status
//shows that its branch or head has moved, after anything the IDE does to it, and by Refresh.  The commit selected stays
//so.
//Design page: Docs/ide/design/git.md
class CIDEGitLog : public CIDEFeature
{
CONSTRUCTABLE(CIDEGitLog);
DESTRUCTABLE(CIDEGitLog);
protected:
	CGitLog					mcLog;
	SGitLogFilter			msFilter;		//Of the commits read or being read.
	CGitRepository*			mpcRepository;	//Whose log it is, NULL until the tab is first seen.
	CChars					mszSeen;		//Its branch, head and upstream when they were read.
	size					muiShown;		//How many of the commits have rows.
	bool					mbReplace;		//The rows are another reading's: they go when this one has some.
	bool					mbReload;		//To be read again at the next tick it is seen.
	int64					miTypedTime;	//When a filter was last typed in, 0 once it is applied.
	CChars					mszSelected;	//The hash of the commit to select again.
	Ptr<CTabComponent>		mpTab;
	Ptr<CGridContainer>		mpPanel;
	Ptr<CToolbar>			mpToolbar;
	Ptr<CCommandSet>		mpCommands;
	Ptr<CMenuContainer>		mpMenu;
	Ptr<CTextField>			mpText;
	Ptr<CCheckBox>			mpRegex;
	Ptr<CCheckBox>			mpMatchCase;
	Ptr<CComboBox>			mpRepositories;
	Ptr<CComboBox>			mpBranches;
	Ptr<CTextField>			mpAuthor;
	Ptr<CComboBox>			mpDates;
	Ptr<CTextField>			mpPath;
	Ptr<CLabel>				mpCount;
	Ptr<CTreeTable>			mpTable;		//A node's data is its commit's place in the log and one.
	Ptr<CIDEGitGraphDraw>	mpGraph;		//The lines between the commits, while every commit's parents are listed.
	Ptr<CIDEGitCommitPane>	mpDetails;
	Ptr<CSplitContainer>	mpSplit;
	Ptr<CDialog>			mpDialog;		//The dates asked for, while it is shown.
	CChars					mszSince;		//Those last chosen in it.
	CChars					mszUntil;

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				CreateTab(void);
	int64				PollLog(int64 iNow);
	void				Clear(void);
	void				RepositoryChanged(CGitRepository* pcRepository);
	bool				ShowLog(void);
	bool				IsShown(void);
	bool				SelectCommit(const char* szHash);
	SGitLogCommit*		GetSelectedCommit(void);

	Ptr<CTextField>		GetTextField(void) const;
	Ptr<CTextField>		GetAuthorField(void) const;
	Ptr<CTextField>		GetPathField(void) const;
	Ptr<CComboBox>		GetBranchBox(void) const;
	Ptr<CComboBox>		GetDateBox(void) const;
	Ptr<CCheckBox>		GetRegexBox(void) const;
	Ptr<CCheckBox>		GetMatchCaseBox(void) const;
	Ptr<CTreeTable>		GetTable(void) const;
	Ptr<CIDEGitCommitPane>	GetDetails(void) const;
	Ptr<CCommandSet>	GetCommands(void) const;
	void				Print(CChars* pszDest);

protected:
	void				ChooseRepository(void);
	void				ReadRepository(CChars* pszDest);
	void				ShowBranches(void);
	void				StartLog(void);
	void				GetFilter(SGitLogFilter* psDest);
	void				AddRows(void);
	void				LogEnded(void);
	void				ShowCount(void);
	Ptr<CLabel>			CreateCaption(const char* szText);
	void				AskDates(void);

	void				Typed(void);
	void				FilterChosen(void);
	void				DateChosen(void);
	void				RepositoryChosen(void);
	void				CommitSelected(void);
	void				Refresh(void);
	void				CopyHash(void);
	void				NewBranch(void);
	void				CheckoutRevision(void);
	void				CherryPick(void);
	void				Revert(void);
	void				Reset(void);
	void				Undo(void);
	void				EditMessage(void);
	bool				CanPick(void);
	bool				CanReset(void);
	bool				CanUndo(void);
	bool				HasCommit(void);
};


#endif // __IDE_GIT_LOG_H__

