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
#ifndef __GIT_COMMIT_H__
#define __GIT_COMMIT_H__
#include "BaseLib/ArrayChars.h"
#include "GitChanges.h"
#include "GitTask.h"


//A commit of the files chosen, as they are on the disk and whatever else is staged (git commit --only), as IntelliJ
//IDEA's Commit tool window makes one without a staging area.  The new files are added first, and taken out of the
//index again if the commit fails (a hook refused it).  Amending with no files changes the last commit's message.
//
//While a merge, a cherry-pick or a revert is under way git commits everything or nothing, so all the files should be
//given: they are staged and the commit concludes it.
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/git.md
class CGitCommitTask : public CGitTask
{
protected:
	CChars		mszMessage;
	CArrayChars	maszPaths;		//Every path the commit is of, a renamed file's old one too.
	CArrayChars	maszNew;		//Those of them that aren't tracked yet.
	bool		mbAmend;
	bool		mbConcludes;	//A merge, a cherry-pick or a revert.
	bool		mbCommitted;

public:
	void	Init(CGitRepository* pcRepository, const char* szMessage, bool bAmend);
	void	Kill(void) override;

	void	AddChange(SGitChange* psChange);
	size	NumPaths(void) const;

protected:
	bool	Next(CArrayChars* paszArguments) override;
	void	AddCommitArguments(CArrayChars* paszArguments);
};


//Files put back as they were in the last commit, in the work tree and the index: changed, deleted and renamed ones as
//they were, and an added one taken out of the index and left on the disk, as IntelliJ IDEA's Rollback leaves it.
//Unversioned files aren't touched.
class CGitRollbackTask : public CGitTask
{
protected:
	CArrayChars	maszRestored;
	CArrayChars	maszUnstaged;

public:
	void	Init(CGitRepository* pcRepository);
	void	Kill(void) override;

	void	AddChange(SGitChange* psChange);

protected:
	bool	Next(CArrayChars* paszArguments) override;
};


#endif // __GIT_COMMIT_H__

