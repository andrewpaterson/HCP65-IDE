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
#ifndef __GIT_CHANGES_H__
#define __GIT_CHANGES_H__
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/Chars.h"
#include "GitStatus.h"


//A file that differs from its repository's last commit, as a commit takes it.  Its paths are relative to the
//repository's top folder with '/'s, as git writes them.
struct SGitChange
{
	EGitFileState	eState;
	CChars			szPath;
	CChars			szOriginalPath;		//Where a renamed file was, "" for any other: a commit of the rename takes both.

	void	Init(EGitFileState eFileState, const char* szFilePath, const char* szFileOriginalPath);
	void	Kill(void);
	bool	IsUnversioned(void) const;
};


typedef CArrayTemplate<SGitChange>	CArrayGitChanges;


//What a repository's status says could be committed, as IntelliJ IDEA's Commit tool window lists it: the files changed,
//added, deleted, renamed or in conflict, then the unversioned ones (git's untracked), each part by the files' names.
//What git ignores isn't in it.  It is also what a commit did, as the log lists its files (ReadNameStatus).
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/git.md
class CGitChanges
{
protected:
	CArrayGitChanges	masChanges;
	size				muiVersioned;		//How many aren't unversioned: they are first.

public:
	void		Init(void);
	void		Kill(void);

	void		Read(CGitStatus* pcStatus);
	void		ReadNameStatus(const char* szOutput, size uiLength);
	bool		Equals(CGitChanges* pcOther);
	void		Copy(CGitChanges* pcOther);

	size		NumChanges(void) const;
	size		NumVersioned(void) const;
	SGitChange*	GetChange(size uiIndex);
	size		FindChange(const char* szPath);
	bool		HasConflicts(void);
};


#endif // __GIT_CHANGES_H__

