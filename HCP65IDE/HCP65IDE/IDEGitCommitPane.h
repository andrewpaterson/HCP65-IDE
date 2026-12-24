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
#ifndef __IDE_GIT_COMMIT_PANE_H__
#define __IDE_GIT_COMMIT_PANE_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/SplitContainer.h"
#include "WindowLib/TextArea.h"
#include "WindowLib/TreeContainer.h"
#include "GitLib/GitLog.h"


#define IDE_GIT_SHORT_HASH	8		//Characters of a commit's hash shown.


class CIDEContent;


//One commit, as IntelliJ IDEA's log shows the one selected: the files it changed, and under them its message, who made it
//and when, and the branches it is in.  Enter, a double click or Control+D on a file opens what the commit did to it; its
//menu has that, Compare with Local (the file in the commit against it as it is) and Jump to Source.
class CIDEGitCommitPane : public CIDEFeature
{
CONSTRUCTABLE(CIDEGitCommitPane);
DESTRUCTABLE(CIDEGitCommitPane);
protected:
	CGitRepository*			mpcRepository;	//NULL while no commit is shown.
	CGitCommitDetails		mcDetails;
	Ptr<CCommandSet>		mpCommands;
	Ptr<CMenuContainer>		mpMenu;
	Ptr<CTreeContainer>		mpFiles;		//A node's data is its file's place in the details' changes and one.
	Ptr<CScrollPane>		mpFilesPane;
	Ptr<CTextArea>			mpText;
	Ptr<CScrollPane>		mpTextPane;
	Ptr<CSplitContainer>	mpSplit;

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	bool				ShowCommit(CGitRepository* pcRepository, const char* szHash);
	void				Clear(void);
	const char*			GetHash(void) const;
	CGitCommitDetails*	GetDetails(void);
	Ptr<CComponent>		GetComponent(void) const;
	Ptr<CTreeContainer>	GetFiles(void) const;
	Ptr<CCommandSet>	GetCommands(void) const;
	void				Print(CChars* pszDest);

protected:
	SGitChange*			GetSelectedChange(void);
	bool				HasFile(void);
	bool				HasLocalFile(void);
	void				ShowDiff(void);
	void				CompareWithLocal(void);
	void				JumpToSource(void);
	void				AppendText(CChars* pszDest);
	void				AppendWho(CChars* pszDest, const char* szDid, CChars* pszName, CChars* pszMail, int64 iTime, int32 iZone);
};


#endif // __IDE_GIT_COMMIT_PANE_H__

