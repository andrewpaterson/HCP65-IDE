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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/TextFile.h"
#include "GitTask.h"
#include "GitRepository.h"


const char* gaszGitOperationNames[NUM_GIT_OPERATIONS] =
{
	"",
	"Merging",
	"Rebasing",
	"Cherry-picking",
	"Reverting",
};


static const char*	gaszGitOperationNouns[NUM_GIT_OPERATIONS] =
{
	"",
	"merge",
	"rebase",
	"cherry-pick",
	"revert",
};


//////////////////////////////////////////////////////////////////////////
//
// szRoot is the repository's top folder (FindGitRoot finds it).
//
//////////////////////////////////////////////////////////////////////////
void CGitRepository::Init(const char* szRoot)
{
	mszRoot.Init(szRoot);
	mszErrors.Init();
	MakeFullGitPath(&mszRoot);
	mcStatusCommand.Init();
	mbReadingStatus = false;
	mbStatusAgain = false;
	mcStatus.Init();
	muiStatusVersion = 0;
	meOperation = GOP_None;
	mpcTask = NULL;
	mszOperationBranch.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// A status still being read is stopped.
//
//////////////////////////////////////////////////////////////////////////
void CGitRepository::Kill(void)
{
	mszOperationBranch.Kill();
	mcStatus.Kill();
	mcStatusCommand.Kill();
	mszErrors.Kill();
	mszRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Appends the path git knows szFullPath by: relative to the top folder,
// with '/'s (nothing for the top folder).  False if it isn't in the
// repository.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::GetRelativePath(const char* szFullPath, CChars* pszDest)
{
	CChars	szPath;
	size	uiStart;
	bool	bResult;

	szPath.Init(szFullPath);
	MakeFullGitPath(&szPath);
	bResult = IsGitPathIn(szPath.Text(), mszRoot.Text());
	uiStart = mszRoot.EndsWith('/') ? mszRoot.Length() : mszRoot.Length() + 1;
	if (bResult && (uiStart < szPath.Length()))
	{
		pszDest->Append(szPath.Text(uiStart));
	}
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Starts reading the status again.  The last status read is kept until
// the new one has been (PollStatus).  False if it couldn't be started or
// is already being read.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::StartStatus(void)
{
	CArrayChars	aszArguments;

	if (mbReadingStatus)
	{
		return false;
	}
	aszArguments.Init();
	AddStatusArguments(&aszArguments);
	mbReadingStatus = mcStatusCommand.Start(mszRoot.Text(), &aszArguments);
	aszArguments.Kill();
	return mbReadingStatus;
}


//////////////////////////////////////////////////////////////////////////
//
// True while the status is being read.  When it has been, it replaces the
// last one and the status version goes up; if git failed, or its output
// was cut short, the last status is kept.  A refresh asked for while it was read starts it again.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::PollStatus(void)
{
	if (!mbReadingStatus)
	{
		return false;
	}
	if (mcStatusCommand.Poll())
	{
		return true;
	}
	FinishStatus();
	if (mbStatusAgain)
	{
		mbStatusAgain = false;
		return StartStatus();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The files have changed (one was saved): the status is read again.  If
// it is being read already it is read again after, as what is being read
// may be from before the change.
//
//////////////////////////////////////////////////////////////////////////
void CGitRepository::RefreshStatus(void)
{
	if (mbReadingStatus)
	{
		mbStatusAgain = true;
	}
	else
	{
		StartStatus();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the status and waits for it: as the repository is now, so one
// being read already is waited for and it is read again.  True if it was
// read.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::ReadStatus(void)
{
	size	uiVersion;

	uiVersion = muiStatusVersion;
	RefreshStatus();
	if (!mbReadingStatus)
	{
		return false;
	}
	while (PollStatus())
	{
		ThreadSleep(2);
	}
	return muiStatusVersion != uiVersion;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::FinishStatus(void)
{
	CChars*	pszOutput;

	mbReadingStatus = false;
	if (!mcStatusCommand.Succeeded())
	{
		return false;
	}
	ReadOperation();
	pszOutput = mcStatusCommand.GetOutput();
	return SetStatus(pszOutput->Text(), pszOutput->Length());
}


//////////////////////////////////////////////////////////////////////////
//
// The status is the one in szOutput, uiLength bytes of "git status"'s
// output (CGitStatus::Parse), and the status version goes up.  False,
// and the last status is kept, if the output was cut short: it is
// parsed on its own first.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::SetStatus(const char* szOutput, size uiLength)
{
	CGitStatus	cStatus;
	bool		bResult;

	cStatus.Init();
	bResult = cStatus.Parse(szOutput, uiLength);
	cStatus.Kill();
	if (!bResult)
	{
		return false;
	}
	bResult = mcStatus.Parse(szOutput, uiLength);
	muiStatusVersion++;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Every untracked file is listed, as the Commit tool window does; what is
// ignored as its pattern names it (a folder whole).
//
//////////////////////////////////////////////////////////////////////////
void CGitRepository::AddStatusArguments(CArrayChars* paszArguments)
{
	paszArguments->Add("status");
	paszArguments->Add("--porcelain=v2");
	paszArguments->Add("-z");
	paszArguments->Add("--branch");
	paszArguments->Add("--ignored=matching");
	paszArguments->Add("--untracked-files=all");
}


//////////////////////////////////////////////////////////////////////////
//
// szFullPath's state in the last status read, unmodified if it isn't in
// the repository.
//
//////////////////////////////////////////////////////////////////////////
EGitFileState CGitRepository::GetFileState(const char* szFullPath)
{
	CChars			szRelative;
	EGitFileState	eState;

	szRelative.Init();
	eState = GFS_Unmodified;
	if (GetRelativePath(szFullPath, &szRelative))
	{
		eState = mcStatus.GetFileState(szRelative.Text());
	}
	szRelative.Kill();
	return eState;
}


//////////////////////////////////////////////////////////////////////////
//
// Finds what the repository is in the middle of, from the files git keeps
// in its folder meanwhile, as git's own prompt script does: a status
// doesn't say.  A rebase picks its commits one by one, so it is looked
// for first.  A mailbox being applied (git am) isn't one of these.
//
//////////////////////////////////////////////////////////////////////////
void CGitRepository::ReadOperation(void)
{
	CChars	szFolder;
	CChars	szLine;

	meOperation = GOP_None;
	mszOperationBranch.Clear();
	szFolder.Init();
	if (!FindGitFolder(mszRoot.Text(), &szFolder))
	{
		szFolder.Kill();
		return;
	}

	szLine.Init();
	if (ReadGitFolderLine(szFolder.Text(), "rebase-merge/head-name", &szLine) || ReadGitFolderLine(szFolder.Text(), "rebase-apply/head-name", &szLine))
	{
		meOperation = GOP_Rebase;
		if (szLine.StartsWith("refs/heads/"))
		{
			mszOperationBranch.Set(szLine.Text(strlen("refs/heads/")));
		}
	}
	else if (ReadGitFolderLine(szFolder.Text(), "MERGE_HEAD", &szLine))
	{
		meOperation = GOP_Merge;
	}
	else if (ReadGitFolderLine(szFolder.Text(), "CHERRY_PICK_HEAD", &szLine))
	{
		meOperation = GOP_CherryPick;
	}
	else if (ReadGitFolderLine(szFolder.Text(), "REVERT_HEAD", &szLine))
	{
		meOperation = GOP_Revert;
	}
	szLine.Kill();
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces pszDest with szFullPath's text in the last commit, as it would
// be checked out (line ends converted as the repository's attributes
// say).  False if it isn't in the last commit, or there are no commits.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::ReadHeadText(const char* szFullPath, CChars* pszDest)
{
	return ReadRevisionText(szFullPath, "HEAD", pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// As ReadHeadText, for any revision git knows: a commit, a branch, a tag,
// "HEAD~2".  False if the file isn't in it or there is no such revision.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::ReadRevisionText(const char* szFullPath, const char* szRevision, CChars* pszDest)
{
	CArrayChars	aszArguments;
	CChars		szObject;
	CChars		szText;
	bool		bResult;

	szObject.Init(szRevision);
	szObject.Append(':');
	if (!GetRelativePath(szFullPath, &szObject))
	{
		szObject.Kill();
		return NotInRepository(szFullPath);
	}

	aszArguments.Init();
	aszArguments.Add("cat-file");
	aszArguments.Add("--filters");
	aszArguments.Add(szObject.Text());
	szText.Init();
	bResult = RunGit(&aszArguments, &szText);
	if (bResult)
	{
		pszDest->Clear();
		pszDest->Append(szText.Text(), szText.Length());
	}
	szText.Kill();
	aszArguments.Kill();
	szObject.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// git run in the repository's top folder, waited for: its output added
// to pszOutput (NULL for none) if it succeeded, and what it said of why
// it failed kept (GetErrors; before, no caller could say why).
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::RunGit(CArrayChars* paszArguments, CChars* pszOutput)
{
	mszErrors.Clear();
	return ::RunGit(mszRoot.Text(), paszArguments, pszOutput, &mszErrors);
}


//////////////////////////////////////////////////////////////////////////
//
// What a command on a file says when the file isn't in the repository,
// kept as git's errors are.  Always false.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::NotInRepository(const char* szFullPath)
{
	mszErrors.Set(szFullPath);
	mszErrors.Append(" isn't in the repository at ")->Append(mszRoot)->Append('.');
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A git command run on one file of the repository, with up to two
// options before its path ("add -- <path>").  False if the file isn't in
// the repository or git fails.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::RunOnPath(const char* szFullPath, const char* szCommand, const char* szOption1, const char* szOption2)
{
	CArrayChars	aszArguments;
	CChars		szPath;
	bool		bResult;

	szPath.Init();
	if (!GetRelativePath(szFullPath, &szPath))
	{
		szPath.Kill();
		return NotInRepository(szFullPath);
	}
	aszArguments.Init();
	aszArguments.Add(szCommand);
	if (szOption1)
	{
		aszArguments.Add(szOption1);
	}
	if (szOption2)
	{
		aszArguments.Add(szOption2);
	}
	aszArguments.Add("--");
	aszArguments.Add(szPath.Text());
	bResult = RunGit(&aszArguments, NULL);
	aszArguments.Kill();
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A file staged as it is on the disk (git add): a new file is tracked
// from then.  And a file taken out of the index, left as it is on the
// disk (git rm --cached): one staged and never committed is as if it had
// never been added.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::Add(const char* szFullPath)
{
	WaitForTask();
	return RunOnPath(szFullPath, "add", NULL, NULL);
}


bool CGitRepository::Unstage(const char* szFullPath)
{
	WaitForTask();
	return RunOnPath(szFullPath, "rm", "--cached", "--quiet");
}


//////////////////////////////////////////////////////////////////////////
//
// pcTask is running on the repository, or NULL: none is.  Only the task
// says so (CGitTask::Start).
//
//////////////////////////////////////////////////////////////////////////
void CGitRepository::SetTask(CGitTask* pcTask)
{
	mpcTask = pcTask;
}


//////////////////////////////////////////////////////////////////////////
//
// The task running is run to its end first, if it may write to the index
// (one that only talks to a remote, which can be cancelled, doesn't).
//
//////////////////////////////////////////////////////////////////////////
void CGitRepository::WaitForTask(void)
{
	while ((mpcTask != NULL) && !mpcTask->CanCancel())
	{
		if (mpcTask->Poll())
		{
			ThreadSleep(2);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every file of the repository staged (git add -A): new, changed and
// deleted, but not what .gitignore names.  For a repository just made
// (InitGitRepository), as IntelliJ IDEA's New Project stages its files.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::AddAll(void)
{
	CArrayChars	aszArguments;
	CChars		szOutput;
	bool		bResult;

	WaitForTask();
	aszArguments.Init();
	aszArguments.Add("add");
	aszArguments.Add("-A");
	aszArguments.Add("--");
	aszArguments.Add(".");
	szOutput.Init();
	bResult = RunGit(&aszArguments, &szOutput);
	szOutput.Kill();
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether git tracks the file (it is in the index).
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::IsTracked(const char* szFullPath)
{
	//(Before, it wrote RunOnPath out.)
	return RunOnPath(szFullPath, "ls-files", "--error-unmatch", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The tracked file renamed with git mv, so git has the rename staged.
// False if git couldn't (the file isn't tracked, the new name is taken,
// either path isn't in the repository).
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::Move(const char* szOldFullPath, const char* szNewFullPath)
{
	CArrayChars	aszArguments;
	CChars		szOld;
	CChars		szNew;
	bool		bResult;

	WaitForTask();
	szOld.Init();
	szNew.Init();
	bResult = GetRelativePath(szOldFullPath, &szOld) && GetRelativePath(szNewFullPath, &szNew);
	if (bResult)
	{
		aszArguments.Init();
		aszArguments.Add("mv");
		aszArguments.Add("--");
		aszArguments.Add(szOld.Text());
		aszArguments.Add(szNew.Text());
		bResult = RunGit(&aszArguments, NULL);
		aszArguments.Kill();
	}
	else
	{
		NotInRepository(szNew.Empty() ? szOldFullPath : szNewFullPath);
	}
	szNew.Kill();
	szOld.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces pszDest with the last commit's whole message, for amending it.
// False if there are no commits.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::ReadLastMessage(CChars* pszDest)
{
	CArrayChars	aszArguments;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("log");
	aszArguments.Add("-1");
	aszArguments.Add("--format=%B");
	pszDest->Clear();
	bResult = RunGit(&aszArguments, pszDest);
	pszDest->StripWhitespace(true);
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the repository's branches to paszDest: the local ones, then the
// remote ones ("origin/master"), each sorted as git sorts them.  A
// remote's HEAD (which only names another of its branches) is left out.
// False if git failed.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRepository::ReadBranches(CArrayChars* paszDest)
{
	CChars		szOutput;
	CArrayChars	aszArguments;
	CArrayChars	aszRefs;
	CChars*		pszRef;
	size		i;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("for-each-ref");
	aszArguments.Add("--format=%(refname)");
	aszArguments.Add("refs/heads");
	aszArguments.Add("refs/remotes");
	szOutput.Init();
	bResult = RunGit(&aszArguments, &szOutput);
	if (bResult)
	{
		aszRefs.Init();
		aszRefs.Split(szOutput.Text(), '\n');
		for (i = 0; i < aszRefs.NumElements(); i++)
		{
			pszRef = aszRefs.Get(i);
			if (pszRef->EndsWith("/HEAD"))
			{
				continue;
			}
			if (pszRef->StartsWith("refs/heads/"))
			{
				paszDest->Add(pszRef->Text(strlen("refs/heads/")));
			}
			else if (pszRef->StartsWith("refs/remotes/"))
			{
				paszDest->Add(pszRef->Text(strlen("refs/remotes/")));
			}
		}
		aszRefs.Kill();
	}
	szOutput.Kill();
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A new repository in szFolder, which must be there (git init: its
// default branch is the user's git's).  False, with what git said in
// pszErrors, if it couldn't be made.
//
//////////////////////////////////////////////////////////////////////////
bool InitGitRepository(const char* szFolder, CChars* pszErrors)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszArguments;
	CChars		szOutput;
	bool		bResult;

	pszErrors->Clear();
	if (!cFileUtil.IsDirectory(szFolder))
	{
		pszErrors->Set(szFolder);
		pszErrors->Append(" isn't a folder.");
		return false;
	}
	aszArguments.Init();
	aszArguments.Add("init");
	aszArguments.Add("-q");
	szOutput.Init();
	bResult = RunGit(szFolder, &aszArguments, &szOutput, pszErrors);
	szOutput.Kill();
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Finds the top folder of the repository szPath (a file or folder) is in:
// the closest folder up from it with a .git in it (a folder, or a file in
// a work tree or submodule).  False if it isn't in one.
//
//////////////////////////////////////////////////////////////////////////
bool FindGitRoot(const char* szPath, CChars* pszRoot)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szGit;
	size		uiSlash;
	bool		bFound;

	szFolder.Init(szPath);
	MakeFullGitPath(&szFolder);
	if (!cFileUtil.IsDirectory(szFolder.Text()))
	{
		uiSlash = szFolder.FindFromEnd('/');
		if (uiSlash == ARRAY_ELEMENT_NOT_FOUND)
		{
			szFolder.Kill();
			return false;
		}
		szFolder.SetLength(((uiSlash == 0) || (szFolder.GetChar(uiSlash - 1) == ':')) ? uiSlash + 1 : uiSlash);
	}

	bFound = false;
	szGit.Init();
	for (;;)
	{
		szGit.Clear();
		szGit.Append(szFolder);
		if (!szGit.EndsWith('/'))
		{
			szGit.Append('/');
		}
		szGit.Append(".git");
		if (cFileUtil.Exists(szGit.Text()))
		{
			bFound = true;
			break;
		}

		//Up a folder, stopping after the top of the drive.
		if (szFolder.EndsWith('/'))
		{
			break;
		}
		uiSlash = szFolder.FindFromEnd('/');
		if (uiSlash == ARRAY_ELEMENT_NOT_FOUND)
		{
			break;
		}
		szFolder.SetLength(((uiSlash == 0) || (szFolder.GetChar(uiSlash - 1) == ':')) ? uiSlash + 1 : uiSlash);
	}

	if (bFound)
	{
		pszRoot->Clear();
		pszRoot->Append(szFolder);
	}
	szGit.Kill();
	szFolder.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder git keeps what it knows of the repository at szRoot in: its
// .git, or the folder a .git file names (a work tree's or a submodule's:
// "gitdir: <folder>", from szRoot if it is relative).  False if there is
// none.
//
//////////////////////////////////////////////////////////////////////////
bool FindGitFolder(const char* szRoot, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szGit;
	CChars		szLine;
	bool		bResult;

	szGit.Init(szRoot);
	szGit.Append("/.git");
	if (cFileUtil.IsDirectory(szGit.Text()))
	{
		pszDest->Set(szGit.Text());
		szGit.Kill();
		return true;
	}
	szGit.Kill();

	szLine.Init();
	bResult = ReadGitFolderLine(szRoot, ".git", &szLine) && szLine.StartsWith("gitdir: ");
	if (bResult)
	{
		szGit.Init(szLine.Text(strlen("gitdir: ")));
		NormaliseGitPath(&szGit);
		pszDest->Clear();
		if (!szGit.StartsWith("/") && !szGit.Contains(":/"))
		{
			pszDest->Append(szRoot)->Append('/');
		}
		pszDest->Append(szGit);
		szGit.Kill();
	}
	szLine.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces pszDest with the first line of the file szName in the folder
// szGitFolder.  False if there is no such file.
//
//////////////////////////////////////////////////////////////////////////
bool ReadGitFolderLine(const char* szGitFolder, const char* szName, CChars* pszDest)
{
	CTextFile	cFile;
	CChars		szFileName;
	CFileUtil	cFileUtil;
	size		uiEnd;
	bool		bResult;

	szFileName.Init(szGitFolder);
	szFileName.Append('/')->Append(szName);
	pszDest->Clear();
	bResult = cFileUtil.Exists(szFileName.Text());
	if (bResult)
	{
		cFile.Init();
		bResult = cFile.Read(szFileName.Text());
		if (bResult)
		{
			uiEnd = strcspn(cFile.Text(), "\r\n");
			pszDest->Append(cFile.Text(), uiEnd);
		}
		cFile.Kill();
	}
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Separators are '/'s, as git writes them (Windows takes them too), and
// a folder doesn't end with one unless it is the top of a drive.
//
//////////////////////////////////////////////////////////////////////////
void NormaliseGitPath(CChars* pszPath)
{
	size	uiLength;

	pszPath->Replace('\\', '/');
	uiLength = pszPath->Length();
	while ((uiLength > 1) && (pszPath->GetChar(uiLength - 1) == '/') && (pszPath->GetChar(uiLength - 2) != ':'))
	{
		uiLength--;
	}
	pszPath->SetLength(uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// The path made full (from the current folder if it is relative), without
// "." or ".." folders, and normalised.
//
//////////////////////////////////////////////////////////////////////////
void MakeFullGitPath(CChars* pszPath)
{
	CFileUtil	cFileUtil;

	cFileUtil.FixSeparators(pszPath);
	cFileUtil.FullPath(pszPath);
	NormaliseGitPath(pszPath);
}


//////////////////////////////////////////////////////////////////////////
//
// True if szPath is szFolder or in it; both normalised.  Windows paths
// are compared ignoring case.
//
//////////////////////////////////////////////////////////////////////////
bool IsGitPathIn(const char* szPath, const char* szFolder)
{
	size	uiLength;
	int		iCompare;

	uiLength = strlen(szFolder);
#ifdef _WIN32
	iCompare = _strnicmp(szPath, szFolder, uiLength);
#else
	iCompare = strncmp(szPath, szFolder, uiLength);
#endif
	if (iCompare != 0)
	{
		return false;
	}
	return (szPath[uiLength] == '\0') || (szPath[uiLength] == '/') || ((uiLength > 0) && (szFolder[uiLength - 1] == '/'));
}


const char* CGitRepository::GetRoot(void) const { return mszRoot.Text(); }
const char* CGitRepository::GetErrors(void) const { return mszErrors.Text(); }
bool CGitRepository::IsReadingStatus(void) const { return mbReadingStatus; }
CGitStatus* CGitRepository::GetStatus(void) { return &mcStatus; }
size CGitRepository::GetStatusVersion(void) const { return muiStatusVersion; }
EGitOperation CGitRepository::GetOperation(void) const { return meOperation; }
const char* CGitRepository::GetOperationBranch(void) const { return mszOperationBranch.Text(); }
const char* GetGitOperationName(EGitOperation eOperation) { return gaszGitOperationNames[eOperation]; }  //"Merging", "" for none.
const char* GetGitOperationNoun(EGitOperation eOperation) { return gaszGitOperationNouns[eOperation]; }  //"merge", as its git command is named, "" for none.

