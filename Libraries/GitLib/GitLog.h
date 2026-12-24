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
#ifndef __GIT_LOG_H__
#define __GIT_LOG_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/Chars.h"
#include "GitChanges.h"
#include "GitCommand.h"


#define GIT_LOG_MAX_COMMITS		50000	//Read at most: the latest.


//A commit as the log lists it.
struct SGitLogCommit
{
	CChars	szHash;
	CChars	szParents;		//Their hashes, a space between: none for a first commit, two or more for a merge.
	CChars	szAuthor;
	CChars	szAuthorMail;
	int64	iTime;			//When it was written, seconds since 1970, UTC.
	int32	iZone;			//The author's time zone: minutes east of UTC.
	CChars	szRefs;			//The branches and tags at it, as git's --decorate=full: "HEAD -> refs/heads/main, tag: refs/tags/v1".
	CChars	szSubject;		//Its message's first paragraph on one line.
	CChars	szPath;			//The followed file's path in it, "" in a log that doesn't follow one,
	CChars	szPreviousPath;	//and in its parent: another if the commit renamed it, "" if it added it.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SGitLogCommit>	CArrayGitLogCommits;


//What a name at a commit is of.
enum EGitRefKind
{
	GRK_Branch,
	GRK_Remote,		//A remote's branch, as it was when it was last fetched.
	GRK_Tag,
	GRK_Head,		//HEAD itself, on no branch.
};


//A name at a commit, as it is shown: "main", "origin/main", "v1".
struct SGitRef
{
	CChars		szName;
	EGitRefKind	eKind;
	bool		bCurrent;	//The branch checked out, or HEAD.

	void	Kill(void);
};


typedef CArrayTemplate<SGitRef>	CArrayGitRefs;


//Which commits a log is of, as the filters over IntelliJ IDEA's log choose: those of every branch unless it says.
struct SGitLogFilter
{
	CChars		szBranch;		//Of this branch or revision, "" for all of them.
	CChars		szNotIn;		//Not those of this one too ("origin/main"), or of any remote's ("--remotes").  "" for none.
	CChars		szAuthor;		//Whose author's name or address has this in it.
	CChars		szSince;		//Not before, and not after, as git reads a date ("2026-12-01", "2 weeks ago").
	CChars		szUntil;
	CChars		szText;			//Whose message has this in it, or the commit whose hash starts with it.
	bool		bRegex;			//szText is a regular expression,
	bool		bMatchCase;		//and its letters' case counts.
	CArrayChars	aszPaths;		//That changed one of these files or folders, relative to the repository's top.
	bool		bFollow;		//Of the one file in aszPaths, by the names it had before too.

	void	Init(void);
	void	Kill(void);
	void	Copy(SGitLogFilter* psOther);
	bool	Equals(SGitLogFilter* psOther);
	bool	IsWholeHistory(void);
};


//A repository's commits, newest first and none before one made from it (git log --date-order), as many as pass a
//filter: read as git writes them (Start, then Poll from a window's tick), so the first are there at once however many
//there are, or waited for (Run).
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/git.md
class CGitLog
{
protected:
	CGitCommand			mcCommand;
	CArrayGitLogCommits	masCommits;
	size				muiParsed;		//How much of the command's output has been read into commits.
	bool				mbRunning;
	bool				mbFollow;

public:
	void			Init(void);
	void			Kill(void);

	bool			Start(const char* szRepository, SGitLogFilter* psFilter);
	bool			Poll(void);
	bool			Run(const char* szRepository, SGitLogFilter* psFilter);
	void			Stop(void);

	bool			IsRunning(void) const;
	size			NumCommits(void) const;
	SGitLogCommit*	GetCommit(size uiIndex);
	size			FindCommit(const char* szHash);
	bool			IsLimited(void) const;
	const char*		GetErrors(void);

protected:
	void			AddArguments(CArrayChars* paszArguments, const char* szRepository, SGitLogFilter* psFilter);
	bool			FindHash(const char* szRepository, const char* szText, CChars* pszDest);
	void			ReadCommits(bool bEnded);
	void			AddCommit(const char* szRecord, size uiLength);
	void			ReadFollowed(SGitLogCommit* psCommit, const char* szFiles);
};


//All that is said of one commit: its whole message, who made it and when, the files it changed from its first parent
//(so a merge's are what it brought in), and the branches it is in.
class CGitCommitDetails
{
public:
	CChars		mszHash;
	CChars		mszParents;
	CChars		mszAuthor;
	CChars		mszAuthorMail;
	int64		miAuthorTime;
	int32		miAuthorZone;
	CChars		mszCommitter;
	CChars		mszCommitterMail;
	int64		miCommitTime;
	int32		miCommitZone;
	CChars		mszRefs;
	CChars		mszMessage;
	CGitChanges	mcChanges;
	CArrayChars	maszBranches;

	void	Init(void);
	void	Kill(void);
	void	Clear(void);
	bool	Read(const char* szRepository, const char* szRevision);
	void	GetFirstParent(CChars* pszDest);
};


void ReadGitRefs(const char* szRefs, CArrayGitRefs* pasDest);
int32 ReadGitZone(const char* szTime);
size SplitGitFields(const char* szText, size uiLength, CArrayChars* paszDest);


#endif // __GIT_LOG_H__

