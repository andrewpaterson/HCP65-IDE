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
#include "GitCommit.h"


//////////////////////////////////////////////////////////////////////////
//
// What the repository is in the middle of is as its last status said.
//
//////////////////////////////////////////////////////////////////////////
void CGitCommitTask::Init(CGitRepository* pcRepository, const char* szMessage, bool bAmend)
{
	EGitOperation	eOperation;

	CGitTask::Init(pcRepository, bAmend ? "Amend Commit" : "Commit");
	eOperation = pcRepository->GetOperation();
	mszMessage.Init(szMessage);
	maszPaths.Init();
	maszNew.Init();
	mbAmend = bAmend;
	mbConcludes = (eOperation == GOP_Merge) || (eOperation == GOP_CherryPick) || (eOperation == GOP_Revert);
	mbCommitted = false;
}


void CGitCommitTask::Kill(void)
{
	maszNew.Kill();
	maszPaths.Kill();
	mszMessage.Kill();
	CGitTask::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitCommitTask::AddChange(SGitChange* psChange)
{
	maszPaths.Add(psChange->szPath.Text());
	if (!psChange->szOriginalPath.Empty())
	{
		maszPaths.Add(psChange->szOriginalPath.Text());
	}
	if (psChange->IsUnversioned())
	{
		maszNew.Add(psChange->szPath.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The new files added (concluding a merge, all of them), the commit, and
// if it failed the new files taken out of the index again.
//
//////////////////////////////////////////////////////////////////////////
bool CGitCommitTask::Next(CArrayChars* paszArguments)
{
	CArrayChars*	paszAdded;

	paszAdded = mbConcludes ? &maszPaths : &maszNew;
	if ((miStep == 0) && (paszAdded->NumElements() > 0))
	{
		paszArguments->Add("add");
		AddPathsFile(paszArguments, "ADD_PATHS", paszAdded);
		return true;
	}
	if (!mbFailed && !mbCommitted)
	{
		mbCommitted = true;
		AddCommitArguments(paszArguments);
		return !mbFailed;
	}
	if (mbFailed && !mbConcludes && (maszNew.NumElements() > 0))
	{
		paszArguments->Add("rm");
		paszArguments->Add("--cached");
		paszArguments->Add("--force");
		paszArguments->Add("--quiet");
		paszArguments->Add("--ignore-unmatch");
		AddPathsFile(paszArguments, "ADD_PATHS", &maszNew);
		maszNew.ReInit();
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitCommitTask::AddCommitArguments(CArrayChars* paszArguments)
{
	CChars	szFile;

	paszArguments->Add("commit");
	if (mbAmend)
	{
		paszArguments->Add("--amend");
	}
	szFile.Init("--file=");
	szFile.Append(WriteFile("COMMIT_MESSAGE", mszMessage.Text(), mszMessage.Length()));
	paszArguments->Add(szFile.Text());
	szFile.Kill();
	if (!mbConcludes)
	{
		paszArguments->Add("--only");
		if (maszPaths.NumElements() > 0)
		{
			AddPathsFile(paszArguments, "COMMIT_PATHS", &maszPaths);
		}
	}
}


size CGitCommitTask::NumPaths(void) const { return maszPaths.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitRollbackTask::Init(CGitRepository* pcRepository)
{
	CGitTask::Init(pcRepository, "Rollback");
	maszRestored.Init();
	maszUnstaged.Init();
}


void CGitRollbackTask::Kill(void)
{
	maszUnstaged.Kill();
	maszRestored.Kill();
	CGitTask::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Restoring an added file would delete it, and one unversioned would fail
// them all.  Before the first commit every file is an added one.
//
//////////////////////////////////////////////////////////////////////////
void CGitRollbackTask::AddChange(SGitChange* psChange)
{
	if (psChange->IsUnversioned())
	{
		return;
	}
	if ((psChange->eState == GFS_Added) || (mpcRepository->GetStatus()->GetHead()[0] == '\0'))
	{
		maszUnstaged.Add(psChange->szPath.Text());
		return;
	}
	maszRestored.Add(psChange->szPath.Text());
	if (!psChange->szOriginalPath.Empty())
	{
		maszRestored.Add(psChange->szOriginalPath.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGitRollbackTask::Next(CArrayChars* paszArguments)
{
	if (maszRestored.NumElements() > 0)
	{
		paszArguments->Add("restore");
		paszArguments->Add("--staged");
		paszArguments->Add("--worktree");
		paszArguments->Add("--source=HEAD");
		AddPathsFile(paszArguments, "ROLLBACK_PATHS", &maszRestored);
		maszRestored.ReInit();
		return !mbFailed;
	}
	if (!mbFailed && (maszUnstaged.NumElements() > 0))
	{
		paszArguments->Add("rm");
		paszArguments->Add("--cached");
		paszArguments->Add("--force");
		paszArguments->Add("--quiet");
		AddPathsFile(paszArguments, "ROLLBACK_PATHS", &maszUnstaged);
		maszUnstaged.ReInit();
		return !mbFailed;
	}
	return false;
}

