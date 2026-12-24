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
#ifndef __IDE_COMMIT_H__
#define __IDE_COMMIT_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEGitCommands.h"
#include "IDEUserFile.h"
#include "WindowLib/Button.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/Label.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/SplitContainer.h"
#include "WindowLib/TextArea.h"
#include "WindowLib/Toolbar.h"
#include "WindowLib/TreeContainer.h"
#include "GitLib/GitChanges.h"


#define IDE_COMMIT_ID		"Commit"


class CIDEContent;


//A repository's changes as the Commit window lists them, each with whether it is ticked.
class CIDECommitChanges
{
public:
	CGitRepository*	mpcRepository;
	CGitChanges		mcChanges;
	CArrayInt		maiTicked;		//By change.
	EGitOperation	meOperation;	//What it was in the middle of when they were read.

	void	Init(CGitRepository* pcRepository);
	void	Kill(void);

	bool	Update(void);
	void	TickAll(bool bUnversioned);
	size	NumTicked(void);
	bool	IsConcluding(void) const;
	bool	HasTickedConflict(void);

protected:
	bool	IsGroupTicked(bool bUnversioned);
};


typedef CArrayTemplatePtr<CIDECommitChanges>	CArrayIDECommitChanges;


//What a row of the Commit window's tree is of: a change, by its repository's index and its own.
struct SIDECommitRow
{
	size	uiRepository;
	size	uiChange;
};


typedef CArrayTemplate<SIDECommitRow>	CArrayIDECommitRows;


//IntelliJ IDEA's Commit tool window: every repository's changed files and its unversioned ones, each with a check box,
//over the message, Amend and Commit.  A commit is of the ticked files as they are on the disk, whatever is staged; of
//files in several repositories it is one in each, with the one message, stopping at the first that fails.  The list
//follows the statuses as they are read: a file that appears is ticked if everything beside it is.
//
//Git, Commit... (Control+Alt+Shift+K) shows it with every changed file ticked, but not the unversioned ones, and the
//keys in the message.  View, Commit only shows it.
//
//Amend changes the last commit, its message put in the box to begin with: with nothing ticked its message alone.  It is
//offered while the ticked files are in one repository, or none are ticked, and says if the commit is on its upstream
//already.  While a merge, a cherry-pick or a revert is under way git commits everything, so its repository's boxes are
//all ticked and stay so; while a rebase is, Commit can't be used (its Continue commits).
//
//On a file: its diff with the last commit (Enter, a double click or Control+D), its source (F4), Rollback...
//(Control+Alt+Z, for the active editor's file too), and for an unversioned one Add to Git and Delete.  The last messages
//committed can be chosen again, and are kept in the workspace's user's file.
//Design page: Docs/ide/design/git.md
class CIDECommit : public CIDEFeature, public CIDEGitListener, public CIDEUserPart
{
CONSTRUCTABLE(CIDECommit);
DESTRUCTABLE(CIDECommit);
protected:
	CArrayIDECommitChanges	mapcChanges;		//By repository, in the order CGitRepositories has them.
	CArrayIDECommitRows		masRows;			//A tree node's data is its place here and one.
	size					muiShownVersion;	//The statuses' version when they were last looked at.
	CArrayChars				maszMessages;		//Those committed, the last at the end.
	CChars					mszBeforeAmend;		//The message there was when Amend was ticked, put back when it is cleared.
	CChars					mszAmended;			//The last commit's, as Amend put it in the box.
	CArrayTemplate<CGitTask*>	mapcWaiting;	//The commits of the other repositories, run once the one before is made.
	CArrayChars				maszCommitted;		//The repositories committed so far, by name.
	size					muiCommittedFiles;
	bool					mbCommitting;
	Ptr<CDockPane>			mpTool;
	Ptr<CGridContainer>		mpPanel;
	Ptr<CSplitContainer>	mpSplit;
	Ptr<CToolbar>			mpToolbar;
	Ptr<CCommandSet>		mpCommands;			//The window's own: its toolbar's and its tree's menu's.
	Ptr<CTreeContainer>		mpTree;
	Ptr<CScrollPane>		mpTreePane;
	Ptr<CMenuContainer>		mpMenu;
	Ptr<CLabel>				mpNote;				//Why something can't be done, or what will be.
	Ptr<CCheckBox>			mpAmend;
	Ptr<CButton>			mpHistory;
	Ptr<CMenuContainer>		mpHistoryMenu;		//The messages, while they are shown.
	Ptr<CTextArea>			mpMessage;
	Ptr<CScrollPane>		mpMessagePane;
	Ptr<CButton>			mpCommit;
	Ptr<CMessageDialog>		mpDialog;			//While one is shown.

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				AddGitItems(Ptr<CMenuContainer> pMenu);
	void				CreatePane(SDockPlace* psPlace);
	int64				PollCommit(void);
	void				Clear(void);

	bool				ShowCommit(void);
	void				SetMessage(const char* szMessage);
	bool				Commit(void);
	bool				Rollback(void);
	bool				CanRollback(void);
	void				GitTaskEnded(CGitTask* pcTask) override;

	void				WriteUser(CXMLWriter* pcWriter) override;
	void				ReadUser(CMarkupTag* pcRoot) override;

	Ptr<CDockPane>		GetTool(void) const;
	Ptr<CTreeContainer>	GetTree(void) const;
	Ptr<CTextArea>		GetMessageArea(void) const;
	Ptr<CCheckBox>		GetAmend(void) const;
	Ptr<CCommandSet>	GetCommands(void) const;
	int32				FindNode(const char* szName);
	void				Print(CChars* pszDest);

protected:
	bool				Update(void);
	void				ShowTree(void);
	int32				AddGroup(int32 iParent, size uiRepository, bool bUnversioned);
	void				AddChange(int32 iParent, size uiRepository, size uiChange);
	void				TickTree(void);
	void				UpdateState(void);
	void				SetNote(const char* szNote);
	size				FindAmended(void);
	SIDECommitRow*		GetSelectedRow(void);
	void				GetNodeRows(int32 iNode, CArrayInt* paiDest);
	void				GetFullPath(CGitRepository* pcRepository, const char* szPath, CChars* pszDest);
	void				AppendRepositoryName(CGitRepository* pcRepository, CChars* pszDest);
	void				RememberMessage(const char* szMessage);
	void				ShowCommitted(void);
	void				ForgetWaiting(void);
	void				ForgetChanges(void);
	bool				Ask(const char* szTitle, const char* szMessage, CArrayChars* paszItems, const char* szButton);

	void				NodeChecked(CTreeContainer* pcTree, int32 iNode);
	void				NodeActivated(void);
	void				SelectionChanged(void);
	void				MessageChanged(void);
	void				AmendChanged(void);
	void				CommitClicked(void);
	void				HistoryClicked(void);
	void				HistoryChosen(CMenuItem* pcItem);
	void				ReturnToEditor(void);
	void				Refresh(void);
	void				ShowDiff(void);
	void				JumpToSource(void);
	void				AddToGit(void);
	void				DeleteFile(void);
	bool				HasSelectedChange(void);
	bool				HasSelectedFile(void);
	bool				HasSelectedUnversioned(void);
	bool				HasSelectedVersioned(void);
	bool				RollbackSelected(void);
	bool				RollbackRows(CArrayInt* paiRows);
};


#endif // __IDE_COMMIT_H__

