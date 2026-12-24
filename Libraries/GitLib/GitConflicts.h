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
#ifndef __GIT_CONFLICTS_H__
#define __GIT_CONFLICTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "GitStash.h"


//What one of the two sides did to a file in conflict.
enum EGitSideChange
{
	GSC_Modified,
	GSC_Added,
	GSC_Deleted,
};


//Whose version of a file in conflict is taken.  git's "ours" is what was checked out when the merge, or whatever it is,
//began and "theirs" what is being brought in; in a rebase and in an unstash the user's own work is what is brought in,
//so theirs is the user's (CGitConflicts::IsTheirsYours).
enum EGitConflictSide
{
	GCS_Ours,
	GCS_Theirs,
	GCS_File,		//Neither: the file as it is in the work tree, resolved by hand.
};


struct SGitConflict
{
	CChars			szPath;		//Relative to the repository's top.
	EGitSideChange	eOurs;
	EGitSideChange	eTheirs;
	bool			bBase;		//It was there before either.
	bool			bLink;		//A version of it is a symbolic link.
	bool			bSubmodule;	//A version of it is a submodule's commit, not a file's contents.

	void	Kill(void);
	size	NumVersions(void) const;
};


typedef CArrayTemplate<SGitConflict>	CArrayGitConflicts;


//The files a merge, a rebase, a cherry-pick, a revert or an unstash left in conflict, and what each side did to each.
class CGitConflicts
{
protected:
	CGitRepository*		mpcRepository;
	CArrayGitConflicts	masConflicts;

public:
	void			Init(CGitRepository* pcRepository);
	void			Kill(void);

	bool			Read(const char* szPath = NULL);
	size			NumConflicts(void) const;
	SGitConflict*	GetConflict(size uiIndex);
	bool			IsTheirsYours(void);

protected:
	void			AddStage(const char* szPath, int iStage, const char* szMode);
};


//Files in conflict resolved: one side's version taken, a file that side deleted being deleted; or the work tree's as it
//is.  When they were the last, and the conflicts were from putting back changes that were put aside, the stash that
//held them is dropped.
class CGitResolveTask : public CGitTask
{
protected:
	EGitConflictSide	meSide;
	CArrayChars			maszTaken;		//Those the side has.
	CArrayChars			maszResolved;	//Those to be marked resolved as they are then.
	CArrayChars			maszDeleted;
	CGitSavedStash		mcStash;
	bool				mbStashRead;

public:
	void	Init(CGitRepository* pcRepository, EGitConflictSide eSide);
	void	Kill(void) override;
	void	AddConflict(SGitConflict* psConflict);

protected:
	bool	Next(CArrayChars* paszArguments) override;
	bool	AddDrop(CArrayChars* paszArguments);
};


//What the repository is in the middle of (EGitOperation) gone on with, once no file is in conflict, or abandoned, which
//puts everything back as it was before it.  A rebase that goes on can stop at its next commit.
class CGitOperationTask : public CGitStoppingTask
{
protected:
	EGitOperation	meOperation;
	bool			mbAbort;

public:
	void	Init(CGitRepository* pcRepository, bool bAbort);

protected:
	bool	Next(CArrayChars* paszArguments) override;
	bool	HasStaged(void);
};


#endif // __GIT_CONFLICTS_H__

