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
#ifndef __GIT_BRANCHES_H__
#define __GIT_BRANCHES_H__
#include "BaseLib/ArrayTemplate.h"
#include "GitStash.h"


struct SGitBranch
{
	CChars	szName;			//"main", or a remote's with its remote, "origin/main".
	CChars	szUpstream;		//The remote's branch a local one follows, empty for none.
	bool	bRemote;
	bool	bCurrent;		//Checked out.
	bool	bUpstreamGone;	//It followed one that has been deleted.
	int32	iAhead;			//Commits its upstream hasn't.
	int32	iBehind;		//Commits of its upstream it hasn't.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SGitBranch>	CArrayGitBranches;


//A repository's branches as they are now: the local ones, each with what it follows and how far apart they are, then
//the remotes', each by name.  A remote's HEAD, which only names another of its branches, is left out.
class CGitBranches
{
protected:
	CArrayGitBranches	masBranches;
	CArrayChars			maszRecent;		//Local ones checked out before the current one, the last first.

public:
	void			Init(void);
	void			Kill(void);

	bool			Read(CGitRepository* pcRepository);
	size			NumBranches(void) const;
	SGitBranch*		GetBranch(size uiIndex);
	SGitBranch*		FindBranch(const char* szName);
	void			GetNames(CArrayChars* paszDest);
	CArrayChars*	GetRecent(void);

protected:
	void			AddBranch(const char* szLine, size uiLength);
	void			ReadRecent(CGitRepository* pcRepository);
};


//One git command: a branch made, renamed or deleted.
class CGitCommandTask : public CGitTask
{
protected:
	CArrayChars		maszArguments;

public:
	void			Init(CGitRepository* pcRepository, const char* szTitle);
	void			Kill(void) override;
	void			AddArgument(const char* szArgument);
	bool			IsUnmerged(void) const;

protected:
	bool			Next(CArrayChars* paszArguments) override;
};


//Why git wouldn't change the files of a work tree.
enum EGitRefusal
{
	GRF_None,
	GRF_LocalChanges,	//Uncommitted changes would be lost: they can be stashed.
	GRF_Untracked,		//Untracked files would be: a stash doesn't take those.
};


enum EGitWorkTreeStep
{
	GWS_Start,
	GWS_Stash,
	GWS_Command,
	GWS_Unstash,
};


//A command that changes the files of the work tree, a checkout or a merge, which git refuses if uncommitted changes are
//in its way.  A smart one (SetSmart, IntelliJ IDEA's Smart Checkout) puts them aside first and back after.  If it
//stops with conflicts they wait until those are resolved (CGitSavedStash).
class CGitWorkTreeTask : public CGitStoppingTask
{
protected:
	CArrayChars		maszArguments;
	CArrayChars		maszInTheWay;	//The files it was refused for.
	CChars			mszWhy;			//What a smart one's stash is named for, empty for one that isn't.
	EGitRefusal		meRefusal;
	EGitWorkTreeStep	meStep;		//What its last command was.

public:
	void			Init(CGitRepository* pcRepository, const char* szTitle);
	void			Kill(void) override;
	void			AddArgument(const char* szArgument);
	void			SetSmart(const char* szWhy);

	EGitRefusal		GetRefusal(void) const;
	CArrayChars*	GetInTheWay(void);

protected:
	bool			Next(CArrayChars* paszArguments) override;
};


EGitRefusal ReadGitRefusal(const char* szErrors, CArrayChars* paszDest);

bool IsGitBranchName(CGitRepository* pcRepository, const char* szName);


#endif // __GIT_BRANCHES_H__

