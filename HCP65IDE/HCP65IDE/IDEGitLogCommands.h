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
#ifndef __IDE_GIT_LOG_COMMANDS_H__
#define __IDE_GIT_LOG_COMMANDS_H__
#include "BaseLib/ArrayChars.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEGitCommands.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/TextArea.h"
#include "GitLib/GitLog.h"
#include "GitLib/GitRewrite.h"


class CIDEContent;


//What the feature last had git do.
enum EIDEGitLogTask
{
	IGLT_None,
	IGLT_CherryPick,
	IGLT_Revert,
	IGLT_Reset,
	IGLT_Undo,
	IGLT_Message,
};


//The commands of the log's menu that change the branch checked out, as IntelliJ IDEA has them: the selected commit
//cherry-picked onto it or reverted on it, the branch reset to it, the last commit undone with its changes kept, and a
//commit's message changed, which makes it and those after it again.  Undoing and changing one already on the upstream is
//warned of.
//
//A cherry-pick or a revert that uncommitted changes are in the way of can stash them (CGitWorkTreeTask), and one that
//stops with conflicts opens the Conflicts dialog.
//Design page: Docs/ide/design/git.md
class CIDEGitLogCommands : public CIDEFeature, public CIDEGitListener
{
CONSTRUCTABLE(CIDEGitLogCommands);
DESTRUCTABLE(CIDEGitLogCommands);
protected:
	CGitRepository*	mpcRepository;	//Of the commit it is about.
	EIDEGitLogTask	meTask;
	CChars			mszHash;
	CChars			mszSubject;
	CChars			mszMessage;		//Of the commit being undone, whole.
	CArrayChars		maszInTheWay;	//The files a cherry-pick or a revert was refused for.
	Ptr<CDialog>	mpDialog;		//While one is shown.
	Ptr<CTextArea>	mpMessage;		//The message, in its dialog.

public:
	void			Init(CIDEContent* pcContent);
	void			Class(void) override;
	void			Free(void) override;
	void			Clear(void);

	bool			CanPick(CGitRepository* pcRepository, SGitLogCommit* psCommit);
	bool			CanReset(CGitRepository* pcRepository);
	bool			CanUndo(CGitRepository* pcRepository, SGitLogCommit* psCommit);

	void			Pick(CGitRepository* pcRepository, SGitLogCommit* psCommit, bool bRevert);
	void			Reset(CGitRepository* pcRepository, SGitLogCommit* psCommit);
	void			Undo(CGitRepository* pcRepository, SGitLogCommit* psCommit);
	void			EditMessage(CGitRepository* pcRepository, SGitLogCommit* psCommit);
	void			GitTaskEnded(CGitTask* pcTask) override;

protected:
	void			SetCommit(CGitRepository* pcRepository, SGitLogCommit* psCommit);
	bool			IsPushed(void);
	void			RunPick(bool bSmart);
	void			AskInTheWay(void);
	void			RunReset(EGitReset eReset, const char* szRevision, EIDEGitLogTask eTask);
	bool			AskMessage(CChars* pszMessage);
	bool			ApproveMessage(void);
	void			ShowDone(CGitTask* pcTask);
};


#endif // __IDE_GIT_LOG_COMMANDS_H__

