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
#include "BaseLib/TextFile.h"
#include "GitStash.h"


#define GIT_STASH_FILE		"HCP65IDE_STASH"
#define GIT_STASH_PREFIX	"HCP65 IDE: "	//Its stashes' names start so, for whoever finds one in git's list.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitSavedStash::Init(CGitRepository* pcRepository)
{
	mpcRepository = pcRepository;
	meState = GSS_None;
	mszHash.Init();
	mszHead.Init();
}


void CGitSavedStash::Kill(void)
{
	mszHead.Kill();
	mszHash.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The stash in the repository's file, "waiting <hash> <head>" or "applied
// <hash> <head>".  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CGitSavedStash::Read(void)
{
	CArrayChars	aszParts;
	CChars		szFolder;
	CChars		szLine;

	meState = GSS_None;
	mszHash.Clear();
	mszHead.Clear();
	szFolder.Init();
	szLine.Init();
	if (FindGitFolder(mpcRepository->GetRoot(), &szFolder) && ReadGitFolderLine(szFolder.Text(), GIT_STASH_FILE, &szLine))
	{
		aszParts.Init();
		aszParts.Split(szLine.Text(), ' ');
		if (aszParts.NumElements() == 3)
		{
			meState = aszParts.Get(0)->Equals("waiting") ? GSS_Waiting : GSS_Applied;
			mszHash.Set(aszParts.GetText(1));
			mszHead.Set(aszParts.GetText(2));
		}
		aszParts.Kill();
	}
	szLine.Kill();
	szFolder.Kill();
	return meState != GSS_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The stash of that hash is the one saved, with the commit checked out
// now.
//
//////////////////////////////////////////////////////////////////////////
bool CGitSavedStash::Write(EGitSavedStash eState, const char* szHash)
{
	CTextFile	cFile;
	CChars		szLine;
	CChars		szHead;
	CChars		szFileName;
	bool		bResult;

	szHead.Init();
	ReadGitRevision(mpcRepository->GetRoot(), "HEAD", &szHead);
	szLine.Init((eState == GSS_Waiting) ? "waiting " : "applied ");
	szLine.Append(szHash)->Append(' ')->Append(szHead)->Append('\n');
	cFile.Init(szLine.Text());
	szLine.Kill();
	szFileName.Init();
	GetFileName(&szFileName);
	bResult = cFile.Write(szFileName.Text());
	szFileName.Kill();
	cFile.Kill();
	meState = eState;
	mszHash.Set(szHash);
	mszHead.Set(szHead.Text());
	szHead.Kill();
	return bResult;
}


void CGitSavedStash::Forget(void)
{
	CFileUtil	cFileUtil;
	CChars		szFileName;

	szFileName.Init();
	GetFileName(&szFileName);
	if (cFileUtil.Exists(szFileName.Text()))
	{
		cFileUtil.Delete(szFileName.Text());
	}
	szFileName.Kill();
	meState = GSS_None;
}


EGitSavedStash CGitSavedStash::GetState(void) const { return meState; }
void CGitSavedStash::GetHash(CChars* pszDest) { pszDest->Set(mszHash.Text()); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the files in conflict are its: it was unstashed with conflicts
// at the commit that is checked out.  If there has been another since,
// they were resolved without its being dropped, and these are something
// else's.
//
//////////////////////////////////////////////////////////////////////////
bool CGitSavedStash::IsAppliedHere(void)
{
	CChars	szHead;
	bool	bResult;

	if (meState != GSS_Applied)
	{
		return false;
	}
	szHead.Init();
	bResult = ReadGitRevision(mpcRepository->GetRoot(), "HEAD", &szHead) && szHead.Equals(mszHead);
	szHead.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Its name now, "stash@{0}", by which git unstashes and drops it.  False
// if it is gone.
//
//////////////////////////////////////////////////////////////////////////
bool CGitSavedStash::FindName(CChars* pszDest)
{
	CArrayChars	aszArguments;
	CArrayChars	aszHashes;
	CChars		szOutput;
	size		i;
	bool		bFound;

	aszArguments.Init();
	aszArguments.Add("stash");
	aszArguments.Add("list");
	aszArguments.Add("--format=%H");
	szOutput.Init();
	bFound = false;
	if (RunGit(mpcRepository->GetRoot(), &aszArguments, &szOutput, NULL))
	{
		aszHashes.Init();
		aszHashes.Split(szOutput.Text(), '\n');
		for (i = 0; (i < aszHashes.NumElements()) && !bFound; i++)
		{
			if (aszHashes.Get(i)->Equals(mszHash))
			{
				pszDest->Set("stash@{");
				pszDest->Append((uint32)i)->Append('}');
				bFound = true;
			}
		}
		aszHashes.Kill();
	}
	szOutput.Kill();
	aszArguments.Kill();
	return bFound;
}


void CGitSavedStash::GetFileName(CChars* pszDest)
{
	FindGitFolder(mpcRepository->GetRoot(), pszDest);
	pszDest->Append('/')->Append(GIT_STASH_FILE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitStoppingTask::Init(CGitRepository* pcRepository, const char* szTitle)
{
	CGitTask::Init(pcRepository, szTitle);
	mcStash.Init(pcRepository);
	mszStashBefore.Init();
	mbConflicts = false;
}


void CGitStoppingTask::Kill(void)
{
	mszStashBefore.Kill();
	mcStash.Kill();
	CGitTask::Kill();
}


bool CGitStoppingTask::StoppedOnConflicts(void) const { return mbConflicts; }


//////////////////////////////////////////////////////////////////////////
//
// Whether the last command, which was allowed to fail, did: because it
// left files in conflict, which is its stopping, or for another reason,
// which is the task's failing.
//
//////////////////////////////////////////////////////////////////////////
bool CGitStoppingTask::Stopped(void)
{
	if (LastSucceeded())
	{
		return false;
	}
	if (HasGitConflicts(mpcRepository->GetRoot()))
	{
		mbConflicts = true;
	}
	else
	{
		FailAsSaid();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The command that puts the tracked files' uncommitted changes aside, in
// a stash named for what they were in the way of.  Stashed is asked after
// it.
//
//////////////////////////////////////////////////////////////////////////
void CGitStoppingTask::AddStash(CArrayChars* paszArguments, const char* szWhy)
{
	CChars	szName;

	ReadNewestStash(&mszStashBefore);
	szName.Init(GIT_STASH_PREFIX);
	szName.Append(szWhy);
	paszArguments->Add("stash");
	paszArguments->Add("push");
	paszArguments->Add("--message");
	paszArguments->Add(szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The stash made is saved, to be put back.  False if none was: git makes
// none, and says it succeeded, when no tracked file has changes.
//
//////////////////////////////////////////////////////////////////////////
bool CGitStoppingTask::Stashed(void)
{
	CChars	szNewest;
	bool	bResult;

	szNewest.Init();
	ReadNewestStash(&szNewest);
	bResult = !szNewest.Empty() && !szNewest.Equals(mszStashBefore);
	if (bResult)
	{
		mcStash.Write(GSS_Waiting, szNewest.Text());
	}
	szNewest.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The command that puts the saved stash back.  Unstashed is called after
// it.  False if none is waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CGitStoppingTask::AddUnstash(CArrayChars* paszArguments)
{
	CChars	szName;
	bool	bResult;

	if (mcStash.GetState() != GSS_Waiting)
	{
		return false;
	}
	szName.Init();
	bResult = mcStash.FindName(&szName);
	if (bResult)
	{
		paszArguments->Add("stash");
		paszArguments->Add("pop");
		paszArguments->Add(szName.Text());
		Allow();
	}
	else
	{
		mcStash.Forget();
	}
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The stash is put back and gone; or it conflicts, and is dropped once the
// files are resolved; or git refused, and it waits.
//
//////////////////////////////////////////////////////////////////////////
void CGitStoppingTask::Unstashed(void)
{
	CChars	szHash;

	if (!Stopped())
	{
		mcStash.Forget();
	}
	else if (mbConflicts)
	{
		szHash.Init();
		mcStash.GetHash(&szHash);
		mcStash.Write(GSS_Applied, szHash.Text());
		szHash.Kill();
	}
}


void CGitStoppingTask::ReadNewestStash(CChars* pszDest)
{
	pszDest->Clear();
	ReadGitRevision(mpcRepository->GetRoot(), "refs/stash", pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitUnstashTask::Init(CGitRepository* pcRepository)
{
	CGitStoppingTask::Init(pcRepository, "Unstash");
	mbUnstashing = false;
	mcStash.Read();
}


bool CGitUnstashTask::Next(CArrayChars* paszArguments)
{
	if (!mbUnstashing)
	{
		mbUnstashing = true;
		return AddUnstash(paszArguments);
	}
	Unstashed();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any file is in conflict, as the index is now.
//
//////////////////////////////////////////////////////////////////////////
bool HasGitConflicts(const char* szRepository)
{
	CArrayChars	aszArguments;
	CChars		szOutput;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("ls-files");
	aszArguments.Add("--unmerged");
	szOutput.Init();
	bResult = RunGit(szRepository, &aszArguments, &szOutput, NULL) && !szOutput.Empty();
	szOutput.Kill();
	aszArguments.Kill();
	return bResult;
}

