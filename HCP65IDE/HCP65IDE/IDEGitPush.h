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
#ifndef __IDE_GIT_PUSH_H__
#define __IDE_GIT_PUSH_H__
#include "BaseLib/ArrayChars.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEGitCommands.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/TextField.h"
#include "WindowLib/TreeContainer.h"
#include "GitLib/GitRemote.h"


class CIDEContent;


//A repository in the Push dialog: a branch, and the remote's branch its commits go to.
struct SIDEGitPush
{
	CGitRepository*	pcRepository;
	CChars			szBranch;
	CChars			szRemote;
	CChars			szRemoteBranch;
	bool			bFollows;		//It is the branch's upstream, so can't be changed here; otherwise it will be.
	bool			bNew;			//The remote hasn't such a branch, as far as is known.
	bool			bTicked;
	CArrayChars		aszCommits;		//The first of them, as they are shown, and how many there are.
	size			uiCommits;
	CChars			szProblem;		//Why it can't be pushed, empty if it can.

	void	Init(CGitRepository* pcTheRepository);
	void	Kill(void);
	void	AppendTarget(CChars* pszDest);
};


typedef CArrayTemplate<SIDEGitPush>	CArrayIDEGitPushes;


//What the feature has git doing.
enum EIDEGitPushTask
{
	IGPT_None,
	IGPT_Push,
	IGPT_Update,	//The remote's commits taken, as it rejected a push for want of them, to push again after.
};


//Git, Push... (Control+Shift+K): every repository's branch with the commits its remote hasn't, as IntelliJ IDEA's Push
//Commits dialog has them, those to be pushed ticked.  A branch that follows none goes to one of its name, which can be
//changed, and follows it from then on.  Force Push isn't offered for main and master.  A push rejected because the
//remote has commits the branch hasn't offers to merge them, or rebase onto them, and pushes again.
//Design page: Docs/ide/design/git.md
class CIDEGitPush : public CIDEFeature, public CIDEGitListener
{
CONSTRUCTABLE(CIDEGitPush);
DESTRUCTABLE(CIDEGitPush);
protected:
	CArrayIDEGitPushes		masPushes;
	EIDEGitPushTask			meTask;
	size					muiPush;		//The one being pushed.
	bool					mbForce;
	CArrayChars				maszPushed;		//What the status line says at the end.
	CArrayChars				maszNotPushed;
	Ptr<CDialog>			mpDialog;		//While it is shown.
	Ptr<CTreeContainer>		mpTree;			//A repository's node's data is its push's place and one, a commit's 0.
	Ptr<CGridContainer>		mpTarget;		//Where the selected repository's branch goes: a line, with a remote and a name to change it.
	Ptr<CLabel>				mpBranch;
	Ptr<CComboBox>			mpRemote;
	Ptr<CTextField>			mpRemoteBranch;
	bool					mbShowing;		//They are being filled in, not changed.
	bool					mbFailed;		//The status line has what git said of one.

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				AddGitItems(Ptr<CMenuContainer> pMenu);
	void				Clear(void);
	void				ShowPush(CGitRepository* pcRepository, const char* szBranch);
	void				GitTaskEnded(CGitTask* pcTask) override;
	Ptr<CDialog>		GetDialog(void) const;
	void				Print(CChars* pszDest);

protected:
	bool				CanPush(void);
	void				PushCurrent(void);
	void				AddPush(CGitRepository* pcRepository, const char* szBranch, bool bAsked);
	void				FindTarget(SIDEGitPush* psPush);
	void				ReadCommits(SIDEGitPush* psPush);
	void				CreateDialog(void);
	void				ShowTree(void);
	void				AppendPush(SIDEGitPush* psPush, CChars* pszDest);
	void				SelectPush(size uiPush);
	size				FindSelected(void);
	void				SelectionChanged(void);
	void				NodeChecked(CTreeContainer* pcTree, int32 iNode);
	void				RemoteChosen(void);
	void				RemoteBranchChanged(void);
	void				ShowChanged(size uiPush);
	void				ShowTarget(const char* szBranch, bool bChange);
	void				UpdateButtons(void);
	bool				ApproveNames(void);

	void				ForgetPushes(void);
	void				RunPush(void);
	void				PushEnded(CGitPushTask* pcTask);
	void				PushNext(void);
	void				NotPushed(void);
	bool				CanUpdate(void);
	void				AskRejected(void);
	void				ShowDone(void);
};


#endif // __IDE_GIT_PUSH_H__

