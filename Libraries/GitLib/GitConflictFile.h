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
#ifndef __GIT_CONFLICT_FILE_H__
#define __GIT_CONFLICT_FILE_H__
#include "GitConflicts.h"


//Whether a file in conflict's versions can be merged as text.
enum EGitConflictKind
{
	GCK_Text,			//They are text.  A side that deleted it, and a base it never had, are empty.
	GCK_NotText,		//One has a zero byte in it, or is a submodule's commit.
	GCK_Link,			//One is a symbolic link.
	GCK_RenamedApart,	//The two sides renamed it differently: its old name and each new one are in conflict, with a
						//version each, and there is no one file to merge.
};


//What a side of a file in conflict is, as far as git says.
enum EGitConflictSource
{
	GCO_Current,		//What is checked out: szBranch (empty for a detached head) at the commit szHash.
	GCO_Merged,			//What a merge brings in: the commit szHash, and szBranch if a branch is at it.
	GCO_Rebased,		//The commit a rebase is moving, szHash and szSubject, of szBranch, the branch rebased (empty if it
						//was a detached head).
	GCO_RebasedOnto,	//What a rebase has made so far, on top of the commit szHash, and szBranch if a branch is at it.
	GCO_Picked,			//The commit a cherry-pick brings: szHash and szSubject.
	GCO_Reverted,		//The files as they were before the commit a revert takes out, which is szHash and szSubject.
	GCO_Stashed,		//Changes that were stashed, put back.  szHash is the stash if it is the one put aside for the user
						//(CGitSavedStash), empty if it is some other: git keeps nothing to say which it was.
};


//One of the two sides of a file in conflict.
struct SGitConflictVersion
{
	EGitConflictSide	eSide;		//GCS_Ours (the index's ":2") or GCS_Theirs (":3").
	bool				bExists;	//False where the side deleted the file: its text is empty.
	CChars				szText;		//As it would be checked out, byte for byte.
	EGitConflictSource	eSource;
	CChars				szBranch;
	CChars				szHash;
	CChars				szSubject;

	void	Init(EGitConflictSide eSide);
	void	Kill(void);
	void	Clear(void);
};


//A file in conflict, for a tool that merges it: its three versions as they would be checked out (the one before both
//sides, and each side's), which side is the user's own work, what each side is, and whether they can be merged as text.
//
//The left is the user's own work and the right what it is being joined with, as CGitConflicts::IsTheirsYours has
//them: git's ours on the left, but in a rebase and in an unstash git's theirs.  It is read as the repository's last
//status found it, as that is when what is under way was read.
//
//It is resolved by a CGitResolveTask, given GetConflict: with GetLeft's or GetRight's eSide to take that side whole
//(a side that deleted the file deletes it), or, once the result has been written as the file (WriteResult, or any
//other way), with GCS_File.
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/git.md
class CGitConflictFile
{
protected:
	CGitRepository*		mpcRepository;
	CGitConflicts		mcConflicts;	//The one file, once read.
	CChars				mszFullPath;
	EGitConflictKind	meKind;
	CChars				mszBase;
	SGitConflictVersion	msOurs;
	SGitConflictVersion	msTheirs;
	bool				mbTheirsLeft;

public:
	void					Init(CGitRepository* pcRepository);
	void					Kill(void);

	bool					Read(const char* szFullPath);
	bool					IsRead(void);
	const char*				GetFullPath(void) const;
	SGitConflict*			GetConflict(void);
	EGitConflictKind		GetKind(void) const;
	bool					HasBase(void);
	CChars*					GetBase(void);
	SGitConflictVersion*	GetLeft(void);
	SGitConflictVersion*	GetRight(void);
	bool					WriteResult(const char* szText, size uiLength);

protected:
	void					Clear(void);
	bool					ReadTexts(void);
	bool					ReadText(SGitConflictVersion* psVersion);
	bool					HasZeroByte(CChars* pszText);
	void					ReadSources(void);
	void					SetCurrent(SGitConflictVersion* psVersion);
	void					SetCommit(SGitConflictVersion* psVersion, EGitConflictSource eSource, const char* szRevision);
	void					SetBranchAt(SGitConflictVersion* psVersion, EGitConflictSource eSource, const char* szHash);
	void					ReadFolderLine(const char* szName1, const char* szName2, CChars* pszDest);
};


#endif // __GIT_CONFLICT_FILE_H__

