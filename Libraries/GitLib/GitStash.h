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
#ifndef __GIT_STASH_H__
#define __GIT_STASH_H__
#include "GitTask.h"


//What has become of a stash made for the user, to be put back.
enum EGitSavedStash
{
	GSS_None,
	GSS_Waiting,	//To be unstashed once what is under way (a merge that stopped, say) has ended.
	GSS_Applied,	//Unstashed, with conflicts: git keeps it until it is dropped, once they are resolved.
};


//The stash that holds the uncommitted changes put aside while a task needed them out of the way, known by its commit's
//hash, as another may be stashed over it.  It is written in a file of git's folder, so it is still known when the task
//stopped for conflicts and the program was closed before they were resolved.
class CGitSavedStash
{
protected:
	CGitRepository*	mpcRepository;
	EGitSavedStash	meState;
	CChars			mszHash;
	CChars			mszHead;	//The commit checked out when it was unstashed with conflicts.

public:
	void			Init(CGitRepository* pcRepository);
	void			Kill(void);

	bool			Read(void);
	bool			Write(EGitSavedStash eState, const char* szHash);
	void			Forget(void);
	EGitSavedStash	GetState(void) const;
	void			GetHash(CChars* pszDest);
	bool			IsAppliedHere(void);
	bool			FindName(CChars* pszDest);

protected:
	void			GetFileName(CChars* pszDest);
};


//A task that can stop with files in conflict, for them to be resolved and what it was doing continued, or that puts the
//uncommitted changes aside and back.  Stopping isn't failing: StoppedOnConflicts says so.
class CGitStoppingTask : public CGitTask
{
protected:
	CGitSavedStash	mcStash;
	CChars			mszStashBefore;		//The newest stash's hash before AddStash's.
	bool			mbConflicts;

public:
	void			Init(CGitRepository* pcRepository, const char* szTitle);
	void			Kill(void) override;

	bool			StoppedOnConflicts(void) const;

protected:
	bool			Stopped(void);

	void			AddStash(CArrayChars* paszArguments, const char* szWhy);
	bool			Stashed(void);
	bool			AddUnstash(CArrayChars* paszArguments);
	void			Unstashed(void);
	void			ReadNewestStash(CChars* pszDest);
};


//The changes put aside are put back, once what stopped the task that put them aside has ended.
class CGitUnstashTask : public CGitStoppingTask
{
protected:
	bool	mbUnstashing;

public:
	void	Init(CGitRepository* pcRepository);

protected:
	bool	Next(CArrayChars* paszArguments) override;
};


bool HasGitConflicts(const char* szRepository);


#endif // __GIT_STASH_H__

