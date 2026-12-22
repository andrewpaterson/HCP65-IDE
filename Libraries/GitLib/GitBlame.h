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
#ifndef __GIT_BLAME_H__
#define __GIT_BLAME_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArraySize.h"
#include "BaseLib/Chars.h"
#include "GitCommand.h"


//A commit a blamed line was last changed in.  A line not committed yet is git's commit of all '0's (bUncommitted).
struct SGitBlameCommit
{
	CChars	szHash;			//The full hash, 40 hex digits.
	CChars	szAuthor;
	CChars	szAuthorMail;	//As git writes it, in '<' and '>'.
	int64	iAuthorTime;	//Seconds since 1970, UTC.
	int32	iAuthorZone;	//The author's time zone: minutes east of UTC.
	CChars	szSummary;		//The commit message's first line.
	CChars	szPath;			//The file's path in the commit, relative to the repository's top folder.
	CChars	szPrevious;		//The commit's parent the lines are blamed past, "" for a root commit's lines.
	CChars	szPreviousPath;	//The file's path in szPrevious: another if the commit renamed it.
	bool	bUncommitted;
};


typedef CArrayTemplate<SGitBlameCommit>	CArrayGitBlameCommits;


//Who last changed each line of a file, as IntelliJ IDEA's Annotate with Git Blame shows it: the output of "git blame
//--porcelain -- <file>", run on the file as it is in the work tree (so lines changed since the last commit are git's
//uncommitted commit).  Each commit is kept once and each line says which it is.  The blamed text, the file as git
//read it, is kept so an editor's text, edited since, can be matched to it (MapLines): an edited line has no commit.
//It runs without waiting (Start and Poll), so a window's tick can carry on, or is waited for (Run).
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/git.md
class CGitBlame
{
protected:
	CGitCommand				mcCommand;
	bool					mbRunning;
	bool					mbBlamed;	//The last run finished and its output was read.
	CArrayGitBlameCommits	masCommits;
	CArraySize				mauiLines;	//Each blamed line's commit, in masCommits.
	CChars					mszText;	//The blamed lines, each ended by a line feed.

public:
	void				Init(void);
	void				Kill(void);

	bool				Start(const char* szRepository, const char* szRelativePath);
	bool				Poll(void);
	bool				Run(const char* szRepository, const char* szRelativePath);
	void				Terminate(void);
	bool				Parse(const char* szOutput);
	void				Clear(void);

	bool				IsRunning(void) const;
	bool				IsBlamed(void) const;
	size				NumLines(void) const;
	SGitBlameCommit*	GetLineCommit(size uiLine);
	size				GetLineCommitIndex(size uiLine);
	size				NumCommits(void) const;
	SGitBlameCommit*	GetCommit(size uiIndex);
	const char*			GetText(void) const;
	void				MapLines(const char* szText, size uiLength, CArraySize* pauiDest);

protected:
	void				AddArguments(CArrayChars* paszArguments, const char* szRelativePath);
	size				FindCommit(const char* szHash, size uiLength);
	void				Finish(void);
};


void FormatGitDate(int64 iTime, int32 iZone, bool bTime, CChars* pszDest);


#endif // __GIT_BLAME_H__
