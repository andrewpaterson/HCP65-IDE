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
#ifndef __IDE_GIT_UPDATE_H__
#define __IDE_GIT_UPDATE_H__
#include "BaseLib/ArrayChars.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEGitCommands.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/MenuContainer.h"
#include "GitLib/GitRemote.h"


class CIDEContent;
class CXMLWriter;
class CMarkupTag;


//How Update Project gives a branch its upstream's commits (Settings' Git page).
enum EIDEGitUpdateMethod
{
	IGU_Ask,		//It asks, and keeps what was chosen.
	IGU_Merge,
	IGU_Rebase,

	IGU_NumMethods
};


//What the feature has git doing, over one repository after another.
enum EIDEGitUpdateTask
{
	IGUT_None,
	IGUT_Fetch,
	IGUT_Update,
	IGUT_Pull,
};


//What comes from the remotes, as IntelliJ IDEA has it.  Git, Fetch looks at what every repository's remotes have.
//Update Project (Control+T) gives each repository's branch its upstream's commits, by a merge or a rebase, putting the
//uncommitted changes aside meanwhile; one it can't is passed by, and the status line says why.  Pull... does it to one
//repository, from a remote and a branch chosen in a dialog.  One that stops with conflicts opens the Conflicts dialog.
//Design page: Docs/ide/design/git.md
class CIDEGitUpdate : public CIDEFeature, public CIDEGitListener
{
CONSTRUCTABLE(CIDEGitUpdate);
DESTRUCTABLE(CIDEGitUpdate);
protected:
	EIDEGitUpdateMethod			meMethod;
	EIDEGitUpdateTask			meTask;
	CArrayTemplate<CGitTask*>	mapcWaiting;		//The other repositories', each run once the one before has ended.
	CGitRepository*				mpcStopped;			//The first that stopped with conflicts.
	CArrayChars					maszDone;			//The repositories by name, with what came: what the status line says at the end.
	CArrayChars					maszCurrent;		//Had everything already.
	CArrayChars					maszStopped;
	CArrayChars					maszFailed;
	CArrayChars					maszPassedBy;		//With why.
	Ptr<CDialog>				mpDialog;			//While one is shown: how to update, or Pull's.
	CArrayTemplate<CGitRepository*>	mapcPulled;		//Those it offers, in the order of its box.
	Ptr<CComboBox>				mpRepository;
	Ptr<CComboBox>				mpRemote;
	Ptr<CComboBox>				mpBranch;
	Ptr<CCheckBox>				mpRebase;
	Ptr<CCheckBox>				mpFastForward;
	Ptr<CLabel>					mpProblem;

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				AddGitItems(Ptr<CMenuContainer> pMenu);
	void				Clear(void);
	void				GitTaskEnded(CGitTask* pcTask) override;

	void				ReadSettings(CMarkupTag* pcSettings);
	void				WriteSettings(CXMLWriter* pcWriter);
	EIDEGitUpdateMethod	GetMethod(void) const;
	void				SetMethod(EIDEGitUpdateMethod eMethod);

protected:
	bool				CanStart(void);
	void				Fetch(void);
	void				UpdateProject(void);
	bool				AskMethod(void);
	void				Pull(void);
	void				CreatePullDialog(void);
	void				RepositoryChosen(void);
	void				RemoteChosen(void);
	void				RebaseChanged(void);
	void				FastForwardChanged(void);
	bool				ApprovePull(void);
	CGitRepository*		GetPulled(void);

	bool				FindWhyNot(CGitRepository* pcRepository, CChars* pszWhy);
	void				PassBy(CGitRepository* pcRepository, const char* szWhy);
	void				Begin(EIDEGitUpdateTask eTask);
	void				RunNext(void);
	void				ForgetWaiting(void);
	void				FetchEnded(CGitTask* pcTask);
	void				UpdateEnded(CGitUpdateTask* pcTask);
	void				ShowDone(void);
};


const char* GetIDEGitUpdateMethodName(EIDEGitUpdateMethod eMethod);
const char* GetIDEGitUpdateMethodText(EIDEGitUpdateMethod eMethod);
bool FindIDEGitUpdateMethod(const char* szName, EIDEGitUpdateMethod* peDest);


#endif // __IDE_GIT_UPDATE_H__

