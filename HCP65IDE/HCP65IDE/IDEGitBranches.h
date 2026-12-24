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
#ifndef __IDE_GIT_BRANCHES_H__
#define __IDE_GIT_BRANCHES_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEGitCommands.h"
#include "WindowLib/ChooserPopup.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/MenuContainer.h"
#include "GitLib/GitBranches.h"


class CIDEContent;


//What the feature last had git do, to know what to do with a refusal.
enum EIDEGitBranchTask
{
	IGBT_None,
	IGBT_Checkout,
	IGBT_Merge,
	IGBT_Delete,
	IGBT_Other,		//A branch made without being checked out, or renamed.
};


//A repository's branches, as IntelliJ IDEA's branches popup has them, opened by the branch on the toolbar or Git,
//Branches...: New Branch..., the ones checked out lately, the local ones and the remotes', each with a menu of what can be
//done with it, and the other repositories, to change to.
//
//A checkout or a merge that git refuses as uncommitted changes are in its way is asked about: a smart one stashes them
//and puts them back after, and a checkout can be made by force, which loses them.  One that stops with conflicts opens
//the Conflicts dialog (CIDEGitConflicts).
//Design page: Docs/ide/design/git.md
class CIDEGitBranches : public CIDEFeature, public CIDEGitListener
{
CONSTRUCTABLE(CIDEGitBranches);
DESTRUCTABLE(CIDEGitBranches);
protected:
	CGitRepository*		mpcRepository;		//The popup's, and what was last asked for is done to.
	CGitBranches		mcBranches;			//As the popup lists them: an item's data is a place in them.
	Ptr<CCommandSet>	mpCommands;			//The menus'.
	Ptr<CMenuContainer>	mpCurrentMenu;		//The branch checked out has.
	Ptr<CMenuContainer>	mpLocalMenu;
	Ptr<CMenuContainer>	mpRemoteMenu;
	Ptr<CChooserPopup>	mpPopup;
	Ptr<CDialog>		mpDialog;			//A name asked for, while it is shown.
	Ptr<CTextField>		mpName;
	Ptr<CLabel>			mpProblem;
	EIDEGitBranchTask	meTask;
	CChars				mszName;			//The branch or the commit it is about, as it is said.
	CArrayChars			maszArguments;		//The checkout's or the merge's, to be run again.
	CArrayChars			maszInTheWay;		//The files it was refused for.

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				Clear(void);
	void				ShowPopup(void);
	void				GitTaskEnded(CGitTask* pcTask) override;

	void				NewBranch(CGitRepository* pcRepository, const char* szStart, const char* szSaid);
	void				CheckoutRevision(CGitRepository* pcRepository, const char* szHash);

	Ptr<CChooserPopup>	GetPopup(void) const;
	Ptr<CCommandSet>	GetCommands(void) const;

protected:
	bool				HasRepository(void);
	void				ShowPopupOf(CGitRepository* pcRepository);
	void				CreateMenus(void);
	void				AddBranches(const char* szHeading, bool bRemote);
	void				AddBranchItem(SGitBranch* psBranch);
	void				PopupChosen(void);
	void				ShowChosenRepository(void);
	SGitBranch*			GetChosen(void);

	void				NewBranchClicked(void);
	void				NewBranchFrom(void);
	void				Checkout(void);
	void				Merge(void);
	void				Push(void);
	void				Rename(void);
	void				Delete(void);

	bool				AskName(const char* szTitle, const char* szFrom, const char* szButton, CChars* pszName, bool* pbCheckout);
	bool				ApproveName(void);
	void				RunWorkTree(EIDEGitBranchTask eTask, bool bSmart, bool bForce);
	void				RunCommand(EIDEGitBranchTask eTask, const char* szTitle, const char* szArgument1, const char* szArgument2, const char* szArgument3 = NULL, const char* szArgument4 = NULL);
	void				AskInTheWay(void);
	void				AskUnmerged(void);
	void				ShowDone(CGitTask* pcTask);
};


#endif // __IDE_GIT_BRANCHES_H__

