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
#ifndef __IDE_GIT_COMMANDS_H__
#define __IDE_GIT_COMMANDS_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEOutputMenu.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/TabComponent.h"
#include "WindowLib/TextArea.h"
#include "GitLib/GitBranches.h"
#include "GitLib/GitTask.h"


//The git the features need: the first whose commands all read their paths from a file.
#define IDE_GIT_MAJOR	2
#define IDE_GIT_MINOR	26


typedef CArrayTemplate<CGitTask*>	CArrayGitTasks;


class CIDEContent;


//What was clicked in a question about what git is to do (CIDEGitCommands::Ask).
enum EIDEGitAnswer
{
	IGA_Cancel,
	IGA_Yes,		//Its button.
	IGA_Other,		//The other one, before it.
};


//Whoever asked for something to be done to a repository (CIDEGitCommands::Run), told when it has ended, however it
//did.  The repository's status is as the task left it.  The task is killed once this returns.
class CIDEGitListener
{
public:
	virtual void	GitTaskEnded(CGitTask* pcTask) =0;
};


struct SIDEGitTask
{
	CGitTask*			pcTask;
	CIDEGitListener*	pcListener;
	bool				bWorkTree;		//It may change the files.
	bool				bStarted;
};


typedef CArrayTemplate<SIDEGitTask>	CArrayIDEGitTasks;


//What the IDE does to repositories with git (a commit, a checkout, a push), run one after another without holding the
//window up: polled at its tick, how far the one running is shown at the right of the status bar.  What was run and what
//git said is kept in the Git tool window's Console tab, as IntelliJ IDEA's is, which a failure shows.
//
//Before anything that reads or changes the files of a work tree every open file is saved, and until it ends no file
//changed on the disk is followed; then they are all compared with the disk once, so the open files, the index and a
//changed solution follow a finished work tree (CIDEExternalChanges::SetHeld).
//
//What only talks to a remote can be cancelled: Git's Cancel, the console's Stop.  Nothing else can, as it would leave
//files half changed.
//Design page: Docs/ide/design/git.md
class CIDEGitCommands : public CIDEFeature
{
CONSTRUCTABLE(CIDEGitCommands);
DESTRUCTABLE(CIDEGitCommands);
protected:
	CArrayIDEGitTasks	masTasks;		//The first is running, the others wait for it.
	bool				mbRecent;		//git was looked at and is new enough.
	bool				mbScrollToEnd;	//Text was added to the console since it was last scrolled to its end.
	Ptr<CMessageDialog>	mpDialog;		//While a question is shown.
	Ptr<CTextArea>		mpConsole;
	Ptr<CScrollPane>	mpConsolePane;
	Ptr<CIDEOutputMenu>	mpConsoleMenu;
	Ptr<CTabComponent>	mpConsoleTab;

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				CreateConsole(void);
	bool				CanRun(void);
	bool				Run(CGitTask* pcTask, CIDEGitListener* pcListener, bool bWorkTree);
	int64				PollGitCommands(void);
	bool				IsRunning(void) const;
	bool				IsRunningOn(CGitRepository* pcRepository);
	void				StopAll(void);
	void				CancelRunning(void);
	bool				CanCancel(void);
	void				AppendProgress(CChars* pszDest);
	void				ShowConsole(void);
	void				ShowFailure(CGitTask* pcTask);
	void				ShowRefusal(CGitWorkTreeTask* pcTask);
	void				ShowNotDone(CGitTask* pcTask, CGitWorkTreeTask* pcWorkTree);
	EIDEGitAnswer		Ask(const char* szTitle, const char* szMessage, CArrayChars* paszItems, const char* szButton, const char* szOther = NULL, const char* szCancel = NULL);
	Ptr<CTextArea>		GetConsole(void) const;

protected:
	void				StartFirst(void);
	void				EndFirst(void);
	void				ClearConsole(void);
	void				ScrollConsole(void);
	void				UpdateHold(void);
};


void ForgetIDEGitTasks(CArrayGitTasks* papcTasks);


#endif // __IDE_GIT_COMMANDS_H__

