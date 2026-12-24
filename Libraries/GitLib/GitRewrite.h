/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela GitLib

Codaphela GitLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela GitLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela GitLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __GIT_REWRITE_H__
#define __GIT_REWRITE_H__
#include "GitBranches.h"


//A commit's change made again on the branch checked out, or its opposite, as a commit of its own (git cherry-pick, git
//revert).  One that changes nothing there, as the branch has it already, makes no commit.
class CGitPickTask : public CGitWorkTreeTask
{
protected:
	EGitOperation	meOperation;	//GOP_CherryPick or GOP_Revert.
	bool			mbEmpty;

public:
	void	Init(CGitRepository* pcRepository, const char* szHash, bool bRevert);
	bool	IsEmpty(void) const;

protected:
	bool	Next(CArrayChars* paszArguments) override;
};


//What git does with the files when a branch is moved to another commit (git reset).
enum EGitReset
{
	GRS_Soft,		//Nothing: what differs is staged.
	GRS_Mixed,		//Nothing, and none of it is staged.
	GRS_Hard,		//They are made as they are in the commit, and what wasn't committed is lost.

	GRS_NumResets
};


//The message of a commit before the last one changed, by making it and those after it again (git rebase, given its
//list).  The files of each stay as they were, and so do their authors.  Uncommitted changes are put aside meanwhile.
//The last commit's is changed by amending it (CGitCommitTask).
class CGitRewordTask : public CGitWorkTreeTask
{
protected:
	CChars		mszHash;
	CChars		mszMessage;
	bool		mbAborting;

public:
	void	Init(CGitRepository* pcRepository, const char* szHash, const char* szMessage);
	void	Kill(void) override;

protected:
	bool	Next(CArrayChars* paszArguments) override;
	bool	AddRebase(void);
	bool	HasParent(void);
};


bool ReadGitMessage(CGitRepository* pcRepository, const char* szHash, CChars* pszDest);
bool IsGitAncestor(CGitRepository* pcRepository, const char* szHash, const char* szRevision);
bool HasGitMergesAfter(CGitRepository* pcRepository, const char* szHash);
const char* GetGitResetName(EGitReset eReset);


#endif // __GIT_REWRITE_H__

