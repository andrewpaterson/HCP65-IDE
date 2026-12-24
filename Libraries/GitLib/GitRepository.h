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
#ifndef __GIT_REPOSITORY_H__
#define __GIT_REPOSITORY_H__
#include "BaseLib/Chars.h"
#include "GitCommand.h"
#include "GitStatus.h"


class CGitTask;


//What a repository is in the middle of, which stopped for its conflicts to be resolved or its commit to be made.
enum EGitOperation
{
	GOP_None,
	GOP_Merge,
	GOP_Rebase,
	GOP_CherryPick,
	GOP_Revert,

	NUM_GIT_OPERATIONS
};


//A git repository on disk, found from its top folder (where its .git is), and what is known of it: its status, read
//again whenever asked (StartStatus then PollStatus, or ReadStatus to wait), what it is in the middle of (a merge, a
//rebase), read with the status as git's doesn't say, and the last commit's text of its files.  A write to its index
//(Add, Move, Unstage) waits for the task running on it that may write there too, as git lets only one.
//Files are named by their paths, made full (MakeFullGitPath); GetRelativePath gives the path git knows a file by.
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/git.md
class CGitRepository
{
protected:
	CChars			mszRoot;			//The top folder, full, without a separator at the end.
	CChars			mszErrors;			//What git said of why the last command that waited failed (GetErrors).
	CGitCommand		mcStatusCommand;	//Reading the status, while IsReadingStatus.
	bool			mbReadingStatus;
	bool			mbStatusAgain;		//Read it again when it has been: the files changed while it was read.
	CGitStatus		mcStatus;
	size			muiStatusVersion;	//Counts the statuses read, 0 before the first.
	EGitOperation	meOperation;		//As it was when the status was read.
	CGitTask*		mpcTask;			//The task running on it, NULL for none (SetTask).
	CChars			mszOperationBranch;	//The branch being rebased, empty otherwise or if it was a detached head.

public:
	void			Init(const char* szRoot);
	void			Kill(void);

	const char*		GetRoot(void) const;
	const char*		GetErrors(void) const;
	bool			GetRelativePath(const char* szFullPath, CChars* pszDest);

	bool			StartStatus(void);
	bool			PollStatus(void);
	bool			ReadStatus(void);
	bool			SetStatus(const char* szOutput, size uiLength);
	void			RefreshStatus(void);
	bool			IsReadingStatus(void) const;
	CGitStatus*		GetStatus(void);
	size			GetStatusVersion(void) const;
	EGitFileState	GetFileState(const char* szFullPath);

	void			SetTask(CGitTask* pcTask);
	void			ReadOperation(void);
	EGitOperation	GetOperation(void) const;
	const char*		GetOperationBranch(void) const;

	bool			ReadHeadText(const char* szFullPath, CChars* pszDest);
	bool			ReadRevisionText(const char* szFullPath, const char* szRevision, CChars* pszDest);
	bool			ReadLastMessage(CChars* pszDest);
	bool			IsTracked(const char* szFullPath);
	bool			Move(const char* szOldFullPath, const char* szNewFullPath);
	bool			Add(const char* szFullPath);
	bool			Unstage(const char* szFullPath);
	bool			AddAll(void);
	bool			RunOnPath(const char* szFullPath, const char* szCommand, const char* szOption1, const char* szOption2);

protected:
	void			AddStatusArguments(CArrayChars* paszArguments);
	bool			FinishStatus(void);
	bool			RunGit(CArrayChars* paszArguments, CChars* pszOutput);
	bool			NotInRepository(const char* szFullPath);
	void			WaitForTask(void);
};


bool FindGitRoot(const char* szPath, CChars* pszRoot);
bool FindGitFolder(const char* szRoot, CChars* pszDest);
bool ReadGitFolderLine(const char* szGitFolder, const char* szName, CChars* pszDest);
const char* GetGitOperationName(EGitOperation eOperation);
const char* GetGitOperationNoun(EGitOperation eOperation);
bool IsGitOperationConcluded(EGitOperation eOperation);
bool InitGitRepository(const char* szFolder, CChars* pszErrors);
void NormaliseGitPath(CChars* pszPath);
void MakeFullGitPath(CChars* pszPath);
bool IsGitPathIn(const char* szPath, const char* szFolder);


#endif // __GIT_REPOSITORY_H__

