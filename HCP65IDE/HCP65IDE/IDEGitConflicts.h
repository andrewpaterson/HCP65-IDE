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
#ifndef __IDE_GIT_CONFLICTS_H__
#define __IDE_GIT_CONFLICTS_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEGitCommands.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/TreeTable.h"
#include "GitLib/GitConflicts.h"


class CIDEContent;


//What the feature has git doing.  It asks for one thing at a time.
enum EIDEGitConflictsTask
{
	IGCT_None,
	IGCT_Resolve,
	IGCT_Operation,		//Abort or Continue.
	IGCT_Unstash,
};


//What a merge, a rebase, a cherry-pick, a revert or an unstash that stopped leaves to be done.  Git, Resolve
//Conflicts... shows the files in conflict and what each side did to them, as IntelliJ IDEA's Conflicts dialog does, with
//Accept Yours, Accept Theirs and Merge..., which opens the file in the three-pane merge tool (CIDEMergeTool) and marks
//it resolved by what the tool was closed with; after Apply Changes the tool opens for the next file in conflict.  Mark
//Resolved is for a file whose conflict markers were edited out by hand.  Git's Continue then goes on with what
//stopped, and its Abort puts everything back as it was before it.  Changes the IDE put aside for it are put back when
//it has ended (OperationEnded).
//
//Yours and Theirs are as the user sees them, not as git names them: see CGitConflicts::IsTheirsYours.
//Design page: Docs/ide/design/git.md
class CIDEGitConflicts : public CIDEFeature, public CIDEGitListener
{
CONSTRUCTABLE(CIDEGitConflicts);
DESTRUCTABLE(CIDEGitConflicts);
protected:
	CGitRepository*			mpcRepository;	//The one the dialog is of, or is to be shown for (PostConflicts).
	CGitConflicts			mcConflicts;	//Its files.
	EIDEGitConflictsTask	meTask;
	Ptr<CDialog>			mpDialog;		//While it is shown.
	Ptr<CTreeTable>			mpTable;		//A node's data is its conflict's place.
	Ptr<CButton>			mpYours;
	Ptr<CButton>			mpTheirs;
	Ptr<CButton>			mpMerge;
	bool					mbMergeNext;	//The file being resolved was merged: the tool opens for the one after it.

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				AddGitItems(Ptr<CMenuContainer> pMenu);
	void				PostConflicts(CGitRepository* pcRepository);
	bool				PostIfStopped(CGitStoppingTask* pcTask);
	void				OperationEnded(CGitRepository* pcRepository);
	void				DialogTick(void);
	void				GitTaskEnded(CGitTask* pcTask) override;
	void				Clear(void);
	Ptr<CDialog>		GetDialog(void) const;
	void				Print(CChars* pszDest);

protected:
	CGitRepository*		FindStopped(bool bOperation);
	bool				IsStopped(CGitRepository* pcRepository, bool bOperation);
	bool				Run(CGitTask* pcTask, EIDEGitConflictsTask eTask);

	bool				HasConflicts(void);
	void				ResolveConflicts(void);
	void				ShowDialog(void);
	void				MakeDialog(void);
	void				ShowFiles(void);
	void				AppendMeaning(CChars* pszDest);
	void				SelectionChanged(void);
	void				AcceptYours(CButton* pcButton);
	void				AcceptTheirs(CButton* pcButton);
	void				Accept(bool bYours);
	void				Merge(CButton* pcButton);
	void				MergeSelected(void);
	void				ShowMergeTool(void);
	void				Resolve(SGitConflict* psConflict, EGitConflictSide eSide);
	SGitConflict*		GetMerged(void);

	bool				CanMarkResolved(void);
	void				MarkResolved(void);
	bool				FindMarkers(size* puiLine);
	void				ShowResolved(void);

	bool				CanAbort(void);
	void				Abort(void);
	bool				CanContinue(void);
	bool				Continue(void);
};


#endif // __IDE_GIT_CONFLICTS_H__

