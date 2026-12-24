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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "GitRemote.h"


#define GIT_UPDATE_WHY	"changes before updating"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitFetchTask::Init(CGitRepository* pcRepository) { CGitTask::Init(pcRepository, "Fetch"); }
bool CGitFetchTask::CanCancel(void) { return true; }


bool CGitFetchTask::Next(CArrayChars* paszArguments)
{
	if (miStep > 0)
	{
		return false;
	}
	paszArguments->Add("fetch");
	paszArguments->Add("--all");
	paszArguments->Add("--prune");
	paszArguments->Add("--progress");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szBranch pushed to the remote's branch szRemoteBranch.
//
//////////////////////////////////////////////////////////////////////////
void CGitPushTask::Init(CGitRepository* pcRepository, const char* szRemote, const char* szBranch, const char* szRemoteBranch)
{
	CGitTask::Init(pcRepository, "Push");
	mszRemote.Init(szRemote);
	mszRefs.Init("refs/heads/");
	mszRefs.Append(szBranch)->Append(":refs/heads/")->Append(szRemoteBranch);
	mbSetUpstream = false;
	mbForce = false;
	meRejection = GRJ_None;
}


void CGitPushTask::Kill(void)
{
	mszRefs.Kill();
	mszRemote.Kill();
	CGitTask::Kill();
}


void CGitPushTask::SetUpstream(void) { mbSetUpstream = true; }
void CGitPushTask::SetForce(void) { mbForce = true; }
bool CGitPushTask::CanCancel(void) { return true; }
EGitRejection CGitPushTask::GetRejection(void) const { return meRejection; }


bool CGitPushTask::Next(CArrayChars* paszArguments)
{
	if (miStep > 0)
	{
		ReadRejection();
		return false;
	}
	paszArguments->Add("push");
	paszArguments->Add("--porcelain");
	paszArguments->Add("--progress");
	if (mbForce)
	{
		paszArguments->Add("--force-with-lease");
	}
	if (mbSetUpstream)
	{
		paszArguments->Add("--set-upstream");
	}
	paszArguments->Add(mszRemote.Text());
	paszArguments->Add(mszRefs.Text());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A branch refused is a line of git's output, "!", its names and why:
// "[rejected] (fetch first)".
//
//////////////////////////////////////////////////////////////////////////
void CGitPushTask::ReadRejection(void)
{
	CArrayChars	aszLines;
	size		i;

	aszLines.Init();
	aszLines.Split(GetLastOutput(), '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if (aszLines.Get(i)->StartsWith("!"))
		{
			meRejection = (aszLines.Get(i)->Contains("(fetch first)") || aszLines.Get(i)->Contains("(non-fast-forward)")) ? GRJ_Behind : GRJ_Other;
		}
	}
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The current branch given szFrom's commits, a branch of szRemote's.
//
//////////////////////////////////////////////////////////////////////////
void CGitUpdateTask::Init(CGitRepository* pcRepository, const char* szTitle, const char* szRemote, const char* szFrom, EGitUpdate eUpdate)
{
	CGitWorkTreeTask::Init(pcRepository, szTitle);
	mszRemote.Init(szRemote);
	mszFrom.Init(szFrom);
	meUpdate = eUpdate;
	mbFetched = false;
	muiCommits = 0;
	muiFiles = 0;
	SetSmart(GIT_UPDATE_WHY);
	AddArgument((eUpdate == GUP_Rebase) ? "rebase" : "merge");
	if (eUpdate == GUP_FastForward)
	{
		AddArgument("--ff-only");
	}
	AddArgument(szFrom);
}


void CGitUpdateTask::Kill(void)
{
	mszFrom.Kill();
	mszRemote.Kill();
	CGitWorkTreeTask::Kill();
}


bool CGitUpdateTask::CanCancel(void) { return !mbFetched; }
size CGitUpdateTask::NumCommits(void) const { return muiCommits; }
size CGitUpdateTask::NumFiles(void) const { return muiFiles; }


bool CGitUpdateTask::Next(CArrayChars* paszArguments)
{
	if (!mbFetched)
	{
		if (miStep == 0)
		{
			paszArguments->Add("fetch");
			paszArguments->Add("--prune");
			paszArguments->Add("--progress");
			paszArguments->Add(mszRemote.Text());
			return true;
		}
		if (mbFailed)
		{
			return false;
		}
		mbFetched = true;
		CountIncoming();
		if (muiCommits == 0)
		{
			return false;
		}
	}
	return CGitWorkTreeTask::Next(paszArguments);
}


//////////////////////////////////////////////////////////////////////////
//
// How many commits the branch hasn't, and the files they change.  A
// branch that isn't there fails the task.
//
//////////////////////////////////////////////////////////////////////////
void CGitUpdateTask::CountIncoming(void)
{
	CArrayChars	aszArguments;
	CChars		szRange;
	CChars		szOutput;
	CChars		szErrors;
	size		i;

	szRange.Init("HEAD..");
	szRange.Append(mszFrom);
	aszArguments.Init();
	aszArguments.Add("rev-list");
	aszArguments.Add("--count");
	aszArguments.Add(szRange.Text());
	aszArguments.Add("--");
	szOutput.Init();
	szErrors.Init();
	if (RunGit(mpcRepository->GetRoot(), &aszArguments, &szOutput, &szErrors))
	{
		muiCommits = (size)atoll(szOutput.Text());
	}
	else
	{
		Fail(szErrors.Text());
	}
	szErrors.Kill();
	aszArguments.Kill();
	szRange.Kill();

	//From where they parted, so not what only the branch changed.
	szRange.Init("HEAD...");
	szRange.Append(mszFrom);
	aszArguments.Init();
	aszArguments.Add("diff");
	aszArguments.Add("--name-only");
	aszArguments.Add("-z");
	aszArguments.Add(szRange.Text());
	aszArguments.Add("--");
	szOutput.Clear();
	if ((muiCommits > 0) && RunGit(mpcRepository->GetRoot(), &aszArguments, &szOutput, NULL))
	{
		for (i = 0; i < szOutput.Length(); i++)
		{
			muiFiles += (szOutput.Text()[i] == '\0') ? 1 : 0;
		}
	}
	szOutput.Kill();
	aszArguments.Kill();
	szRange.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the names of the repository's remotes to paszDest: origin first,
// if there is one.
//
//////////////////////////////////////////////////////////////////////////
bool ReadGitRemotes(CGitRepository* pcRepository, CArrayChars* paszDest)
{
	CArrayChars	aszArguments;
	CArrayChars	aszNames;
	CChars		szOutput;
	size		i;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("remote");
	szOutput.Init();
	bResult = RunGit(pcRepository->GetRoot(), &aszArguments, &szOutput, NULL);
	aszNames.Init();
	aszNames.Split(szOutput.Text(), '\n');
	if (aszNames.Contains("origin"))
	{
		paszDest->Add("origin");
	}
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		if (!aszNames.Get(i)->Empty() && !aszNames.Get(i)->Equals("origin"))
		{
			paszDest->Add(aszNames.GetText(i));
		}
	}
	aszNames.Kill();
	szOutput.Kill();
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// "origin/feature/x" apart: the remote, whose name can have a '/' in it
// too, and its branch.  False if it is no remote's.
//
//////////////////////////////////////////////////////////////////////////
bool SplitGitUpstream(CGitRepository* pcRepository, const char* szUpstream, CChars* pszRemote, CChars* pszBranch)
{
	CArrayChars	aszRemotes;
	size		uiLength;
	size		i;
	bool		bFound;

	aszRemotes.Init();
	ReadGitRemotes(pcRepository, &aszRemotes);
	bFound = false;
	for (i = 0; (i < aszRemotes.NumElements()) && !bFound; i++)
	{
		uiLength = aszRemotes.Get(i)->Length();
		if (StringStartsWith(szUpstream, aszRemotes.GetText(i)) && (szUpstream[uiLength] == '/'))
		{
			pszRemote->Set(aszRemotes.GetText(i));
			pszBranch->Set(szUpstream + uiLength + 1);
			bFound = true;
		}
	}
	aszRemotes.Kill();
	return bFound;
}

