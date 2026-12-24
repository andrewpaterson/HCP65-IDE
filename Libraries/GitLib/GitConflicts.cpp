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
#include "BaseLib/ArrayRecords.h"
#include "GitConflicts.h"


//The stages git's index keeps of a file in conflict.
#define GIT_STAGE_BASE		1
#define GIT_STAGE_OURS		2
#define GIT_STAGE_THEIRS	3


void SGitConflict::Kill(void) { szPath.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitConflicts::Init(CGitRepository* pcRepository)
{
	mpcRepository = pcRepository;
	masConflicts.Init();
}


void CGitConflicts::Kill(void) { KillRecords(&masConflicts); }


//////////////////////////////////////////////////////////////////////////
//
// Reads the files in conflict as the index has them now, in its order (by
// path): for each a line for each version it keeps, "100644 <hash>
// <stage>\t<path>".
//
//////////////////////////////////////////////////////////////////////////
bool CGitConflicts::Read(void)
{
	CArrayChars	aszArguments;
	CChars		szOutput;
	const char*	szLine;
	const char*	szTab;
	size		uiRead;
	bool		bResult;

	ClearRecords(&masConflicts);
	aszArguments.Init();
	aszArguments.Add("ls-files");
	aszArguments.Add("--unmerged");
	aszArguments.Add("-z");
	szOutput.Init();
	bResult = RunGit(mpcRepository->GetRoot(), &aszArguments, &szOutput, NULL);
	uiRead = 0;
	while (bResult && (uiRead < szOutput.Length()))
	{
		szLine = szOutput.Text(uiRead);
		szTab = strchr(szLine, '\t');
		if ((szTab == NULL) || (szTab == szLine))
		{
			break;
		}
		AddStage(szTab + 1, szTab[-1] - '0');
		uiRead += strlen(szLine) + 1;
	}
	szOutput.Kill();
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A side with a version changed the file, or added it if there was none
// before; one without deleted it.  A file's stages come in order, the one
// before first.
//
//////////////////////////////////////////////////////////////////////////
void CGitConflicts::AddStage(const char* szPath, int iStage)
{
	SGitConflict*	psConflict;
	bool			bNew;

	psConflict = (masConflicts.NumElements() > 0) ? masConflicts.Get(masConflicts.NumElements() - 1) : NULL;
	bNew = (psConflict == NULL) || !psConflict->szPath.Equals(szPath);
	if (bNew)
	{
		psConflict = masConflicts.Add();
		psConflict->szPath.Init(szPath);
		psConflict->eOurs = GSC_Deleted;
		psConflict->eTheirs = GSC_Deleted;
		psConflict->bBase = iStage == GIT_STAGE_BASE;
	}
	if (iStage == GIT_STAGE_OURS)
	{
		psConflict->eOurs = psConflict->bBase ? GSC_Modified : GSC_Added;
	}
	else if (iStage == GIT_STAGE_THEIRS)
	{
		psConflict->eTheirs = psConflict->bBase ? GSC_Modified : GSC_Added;
	}
}


size CGitConflicts::NumConflicts(void) const { return masConflicts.NumElements(); }
SGitConflict* CGitConflicts::GetConflict(size uiIndex) { return masConflicts.SafeGet(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// Whether git's "theirs" is the user's own work: in a rebase, which makes
// the user's commits again on top of what it checked out, and in an
// unstash, which is what left the conflicts if nothing is under way.
//
//////////////////////////////////////////////////////////////////////////
bool CGitConflicts::IsTheirsYours(void)
{
	return (mpcRepository->GetOperation() == GOP_Rebase) || (mpcRepository->GetOperation() == GOP_None);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitResolveTask::Init(CGitRepository* pcRepository, EGitConflictSide eSide)
{
	CGitTask::Init(pcRepository, "Resolve Conflicts");
	meSide = eSide;
	maszTaken.Init();
	maszResolved.Init();
	maszDeleted.Init();
	mcStash.Init(pcRepository);
	mbStashRead = false;
}


void CGitResolveTask::Kill(void)
{
	mcStash.Kill();
	maszDeleted.Kill();
	maszResolved.Kill();
	maszTaken.Kill();
	CGitTask::Kill();
}


void CGitResolveTask::AddConflict(SGitConflict* psConflict)
{
	EGitSideChange	eChange;

	eChange = (meSide == GCS_Ours) ? psConflict->eOurs : psConflict->eTheirs;
	if (meSide == GCS_File)
	{
		maszResolved.Add(psConflict->szPath.Text());
	}
	else if (eChange == GSC_Deleted)
	{
		maszDeleted.Add(psConflict->szPath.Text());
	}
	else
	{
		maszTaken.Add(psConflict->szPath.Text());
		maszResolved.Add(psConflict->szPath.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The side's version written, then marked resolved as git has it done, by
// adding it.  A file resolved by hand may have been deleted: --all adds
// that.
//
//////////////////////////////////////////////////////////////////////////
bool CGitResolveTask::Next(CArrayChars* paszArguments)
{
	if (mbFailed)
	{
		return false;
	}
	if (maszTaken.NumElements() > 0)
	{
		paszArguments->Add("checkout");
		paszArguments->Add((meSide == GCS_Ours) ? "--ours" : "--theirs");
		AddPathsFile(paszArguments, "RESOLVE_PATHS", &maszTaken);
		maszTaken.ReInit();
		return !mbFailed;
	}
	if (maszResolved.NumElements() > 0)
	{
		paszArguments->Add("add");
		paszArguments->Add("--all");
		AddPathsFile(paszArguments, "RESOLVE_PATHS", &maszResolved);
		maszResolved.ReInit();
		return !mbFailed;
	}
	if (maszDeleted.NumElements() > 0)
	{
		paszArguments->Add("rm");
		paszArguments->Add("--force");
		paszArguments->Add("--quiet");
		AddPathsFile(paszArguments, "RESOLVE_PATHS", &maszDeleted);
		maszDeleted.ReInit();
		return !mbFailed;
	}
	return AddDrop(paszArguments);
}


//////////////////////////////////////////////////////////////////////////
//
// The command that drops the stash whose conflicts these were, if none is
// left.
//
//////////////////////////////////////////////////////////////////////////
bool CGitResolveTask::AddDrop(CArrayChars* paszArguments)
{
	CChars	szName;
	bool	bResult;

	if (mbStashRead)
	{
		return false;
	}
	mbStashRead = true;
	if (!mcStash.Read() || !mcStash.IsAppliedHere() || HasGitConflicts(mpcRepository->GetRoot()))
	{
		return false;
	}
	szName.Init();
	bResult = mcStash.FindName(&szName);
	mcStash.Forget();
	if (bResult)
	{
		paszArguments->Add("stash");
		paszArguments->Add("drop");
		paszArguments->Add(szName.Text());
	}
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What is under way is as the repository's last status said.
//
//////////////////////////////////////////////////////////////////////////
void CGitOperationTask::Init(CGitRepository* pcRepository, bool bAbort)
{
	CChars	szTitle;

	szTitle.Init(bAbort ? "Abort " : "Continue ");
	szTitle.Append(GetGitOperationNoun(pcRepository->GetOperation()));
	CGitStoppingTask::Init(pcRepository, szTitle.Text());
	szTitle.Kill();
	meOperation = pcRepository->GetOperation();
	mbAbort = bAbort;
}


//////////////////////////////////////////////////////////////////////////
//
// A cherry-pick or a revert resolved to what was there before has nothing
// to commit, which git won't go on from: that commit is skipped, as a
// rebase skips one by itself.
//
//////////////////////////////////////////////////////////////////////////
bool CGitOperationTask::Next(CArrayChars* paszArguments)
{
	const char*	szOption;

	if (miStep == 0)
	{
		szOption = mbAbort ? "--abort" : "--continue";
	}
	else
	{
		if (LastSucceeded() || mbAbort || HasGitConflicts(mpcRepository->GetRoot()) || HasStaged() || ((meOperation != GOP_CherryPick) && (meOperation != GOP_Revert)) || (miStep > 1))
		{
			Stopped();
			return false;
		}
		szOption = "--skip";
	}
	if (meOperation == GOP_None)
	{
		Fail("Nothing is under way.");
		return false;
	}
	paszArguments->Add(GetGitOperationNoun(meOperation));
	paszArguments->Add(szOption);
	Allow();
	return true;
}


bool CGitOperationTask::HasStaged(void)
{
	CArrayChars	aszArguments;
	bool		bNone;

	aszArguments.Init();
	aszArguments.Add("diff");
	aszArguments.Add("--cached");
	aszArguments.Add("--quiet");
	bNone = RunGit(mpcRepository->GetRoot(), &aszArguments, NULL, NULL);
	aszArguments.Kill();
	return !bNone;
}

