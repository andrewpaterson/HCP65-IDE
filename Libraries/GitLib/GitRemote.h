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
#ifndef __GIT_REMOTE_H__
#define __GIT_REMOTE_H__
#include "GitBranches.h"


//What every remote of the repository has now, its branches that are gone forgotten.  Nothing of the user's changes, so
//it can be cancelled.
class CGitFetchTask : public CGitTask
{
public:
	void	Init(CGitRepository* pcRepository);
	bool	CanCancel(void) override;

protected:
	bool	Next(CArrayChars* paszArguments) override;
};


//Why a remote wouldn't take a push.
enum EGitRejection
{
	GRJ_None,
	GRJ_Behind,		//It has commits the branch hasn't: they can be merged, or the branch rebased onto them.
	GRJ_Other,		//Something that wouldn't cure: a hook refused it, or a forced push found commits not fetched yet.
};


//A branch's commits given to a remote's branch.  Forced, the remote's commits that the branch hasn't are lost, but only
//those that have been fetched (git push --force-with-lease).
class CGitPushTask : public CGitTask
{
protected:
	CChars			mszRemote;
	CChars			mszRefs;		//"refs/heads/main:refs/heads/main".
	bool			mbSetUpstream;
	bool			mbForce;
	EGitRejection	meRejection;

public:
	void			Init(CGitRepository* pcRepository, const char* szRemote, const char* szBranch, const char* szRemoteBranch);
	void			Kill(void) override;
	void			SetUpstream(void);
	void			SetForce(void);
	bool			CanCancel(void) override;
	EGitRejection	GetRejection(void) const;

protected:
	bool			Next(CArrayChars* paszArguments) override;
	void			ReadRejection(void);
};


//How a branch is given a remote's commits.
enum EGitUpdate
{
	GUP_Merge,
	GUP_Rebase,			//Its own commits made again on top of them.
	GUP_FastForward,	//Only if it has none of its own.
};


//A remote fetched and one of its branches, usually the current one's upstream, merged into the current one, or that
//rebased onto it, the uncommitted changes put aside meanwhile (CGitWorkTreeTask).  With nothing to take it ends once it
//has fetched.  It can be cancelled while it is fetching.
class CGitUpdateTask : public CGitWorkTreeTask
{
protected:
	CChars		mszRemote;
	CChars		mszFrom;		//"origin/main".
	EGitUpdate	meUpdate;
	bool		mbFetched;
	size		muiCommits;		//That came, 0 until it has fetched.
	size		muiFiles;		//Changed by them.

public:
	void		Init(CGitRepository* pcRepository, const char* szTitle, const char* szRemote, const char* szFrom, EGitUpdate eUpdate);
	void		Kill(void) override;
	bool		CanCancel(void) override;
	size		NumCommits(void) const;
	size		NumFiles(void) const;

protected:
	bool		Next(CArrayChars* paszArguments) override;
	void		CountIncoming(void);
};


bool ReadGitRemotes(CGitRepository* pcRepository, CArrayChars* paszDest);
bool SplitGitUpstream(CGitRepository* pcRepository, const char* szUpstream, CChars* pszRemote, CChars* pszBranch);


#endif // __GIT_REMOTE_H__

