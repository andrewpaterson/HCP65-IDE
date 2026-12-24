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
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/StringHelper.h"
#include "GitLog.h"
#include "GitBranches.h"


#define GIT_BRANCH_FIELDS		4
#define GIT_LOCAL_REFS			"refs/heads/"
#define GIT_REMOTE_REFS			"refs/remotes/"

#define GIT_RECENT_LOOKED		"500"	//Moves of the head looked through for the branches checked out.
#define GIT_RECENT_BRANCHES		5
#define GIT_MOVED				"checkout: moving from "	//What git calls such a move, then "main to topic".


void SGitBranch::Init(void)
{
	szName.Init();
	szUpstream.Init();
	bRemote = false;
	bCurrent = false;
	bUpstreamGone = false;
	iAhead = 0;
	iBehind = 0;
}


void SGitBranch::Kill(void)
{
	szUpstream.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitBranches::Init(void)
{
	masBranches.Init();
	maszRecent.Init();
}


void CGitBranches::Kill(void)
{
	maszRecent.Kill();
	KillRecords(&masBranches);
}


//////////////////////////////////////////////////////////////////////////
//
// Reads them as they are now.  False, with none, if git failed.
//
//////////////////////////////////////////////////////////////////////////
bool CGitBranches::Read(CGitRepository* pcRepository)
{
	CArrayChars	aszArguments;
	CChars		szOutput;
	const char*	szLine;
	const char*	szEnd;
	const char*	szStop;
	bool		bResult;

	ClearRecords(&masBranches);
	maszRecent.ReInit();
	aszArguments.Init();
	aszArguments.Add("for-each-ref");
	aszArguments.Add("--format=%(refname)%1f%(upstream:short)%1f%(upstream:track,nobracket)%1f%(HEAD)");
	aszArguments.Add("refs/heads");
	aszArguments.Add("refs/remotes");
	szOutput.Init();
	bResult = RunGit(pcRepository->GetRoot(), &aszArguments, &szOutput, NULL);
	if (bResult)
	{
		szStop = szOutput.Text() + szOutput.Length();
		for (szLine = szOutput.Text(); szLine < szStop; szLine = szEnd + 1)
		{
			szEnd = (const char*)memchr(szLine, '\n', (size)(szStop - szLine));
			szEnd = szEnd ? szEnd : szStop;
			AddBranch(szLine, (size)(szEnd - szLine));
		}
		ReadRecent(pcRepository);
	}
	szOutput.Kill();
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// One line's: its full name, what it follows, "ahead 1, behind 2" or
// "gone", and a '*' for the one checked out.
//
//////////////////////////////////////////////////////////////////////////
void CGitBranches::AddBranch(const char* szLine, size uiLength)
{
	CArrayChars	aszFields;
	SGitBranch*	psBranch;
	const char*	szName;
	const char*	szCount;
	bool		bRemote;

	aszFields.Init();
	if (SplitGitFields(szLine, uiLength, &aszFields) == GIT_BRANCH_FIELDS)
	{
		szName = aszFields.GetText(0);
		bRemote = StringStartsWith(szName, GIT_REMOTE_REFS);
		if (!bRemote || !aszFields.Get(0)->EndsWith("/HEAD"))
		{
			psBranch = masBranches.Add();
			psBranch->Init();
			psBranch->szName.Set(szName + strlen(bRemote ? GIT_REMOTE_REFS : GIT_LOCAL_REFS));
			psBranch->szUpstream.Set(aszFields.GetText(1));
			psBranch->bRemote = bRemote;
			psBranch->bCurrent = aszFields.Get(3)->Equals("*");
			psBranch->bUpstreamGone = aszFields.Get(2)->Equals("gone");
			szCount = strstr(aszFields.GetText(2), "ahead ");
			psBranch->iAhead = szCount ? atoi(szCount + strlen("ahead ")) : 0;
			szCount = strstr(aszFields.GetText(2), "behind ");
			psBranch->iBehind = szCount ? atoi(szCount + strlen("behind ")) : 0;
		}
	}
	aszFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The branches the head was moved from, the last first, of those that are
// still there and aren't checked out.  A move that isn't from a branch (a
// commit's hash) is passed over.
//
//////////////////////////////////////////////////////////////////////////
void CGitBranches::ReadRecent(CGitRepository* pcRepository)
{
	CArrayChars	aszArguments;
	CArrayChars	aszMoves;
	CChars		szOutput;
	CChars		szName;
	SGitBranch*	psBranch;
	const char*	szFrom;
	const char*	szTo;
	size		i;

	aszArguments.Init();
	aszArguments.Add("log");
	aszArguments.Add("--walk-reflogs");
	aszArguments.Add("--format=%gs");
	aszArguments.Add("-n");
	aszArguments.Add(GIT_RECENT_LOOKED);
	aszArguments.Add("HEAD");
	szOutput.Init();
	if (RunGit(pcRepository->GetRoot(), &aszArguments, &szOutput, NULL))
	{
		aszMoves.Init();
		aszMoves.Split(szOutput.Text(), '\n');
		for (i = 0; (i < aszMoves.NumElements()) && (maszRecent.NumElements() < GIT_RECENT_BRANCHES); i++)
		{
			if (!aszMoves.Get(i)->StartsWith(GIT_MOVED))
			{
				continue;
			}
			szFrom = aszMoves.GetText(i) + strlen(GIT_MOVED);
			szTo = strstr(szFrom, " to ");
			szName.Init();
			szName.Append(szFrom, szTo ? (size)(szTo - szFrom) : 0);
			psBranch = FindBranch(szName.Text());
			if (psBranch && !psBranch->bRemote && !psBranch->bCurrent && !maszRecent.Contains(szName.Text()))
			{
				maszRecent.Add(szName.Text());
			}
			szName.Kill();
		}
		aszMoves.Kill();
	}
	szOutput.Kill();
	aszArguments.Kill();
}


size CGitBranches::NumBranches(void) const { return masBranches.NumElements(); }
SGitBranch* CGitBranches::GetBranch(size uiIndex) { return masBranches.SafeGet(uiIndex); }
CArrayChars* CGitBranches::GetRecent(void) { return &maszRecent; }


SGitBranch* CGitBranches::FindBranch(const char* szName)
{
	size	i;

	for (i = 0; i < masBranches.NumElements(); i++)
	{
		if (masBranches.Get(i)->szName.Equals(szName))
		{
			return masBranches.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds every branch's name to paszDest.
//
//////////////////////////////////////////////////////////////////////////
void CGitBranches::GetNames(CArrayChars* paszDest)
{
	size	i;

	for (i = 0; i < masBranches.NumElements(); i++)
	{
		paszDest->Add(masBranches.Get(i)->szName.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitCommandTask::Init(CGitRepository* pcRepository, const char* szTitle)
{
	CGitTask::Init(pcRepository, szTitle);
	maszArguments.Init();
}


void CGitCommandTask::Kill(void)
{
	maszArguments.Kill();
	CGitTask::Kill();
}


void CGitCommandTask::AddArgument(const char* szArgument) { maszArguments.Add(szArgument); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it was refused as the branch it deletes has commits that would
// be lost, which deleting it by force does all the same.
//
//////////////////////////////////////////////////////////////////////////
bool CGitCommandTask::IsUnmerged(void) const { return mbFailed && (strstr(mszErrors.Text(), "not fully merged") != NULL); }


bool CGitCommandTask::Next(CArrayChars* paszArguments)
{
	if (miStep > 0)
	{
		return false;
	}
	paszArguments->Copy(&maszArguments);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitWorkTreeTask::Init(CGitRepository* pcRepository, const char* szTitle)
{
	CGitStoppingTask::Init(pcRepository, szTitle);
	maszArguments.Init();
	maszInTheWay.Init();
	mszWhy.Init();
	meRefusal = GRF_None;
	meStep = GWS_Start;
}


void CGitWorkTreeTask::Kill(void)
{
	mszWhy.Kill();
	maszInTheWay.Kill();
	maszArguments.Kill();
	CGitStoppingTask::Kill();
}


void CGitWorkTreeTask::AddArgument(const char* szArgument) { maszArguments.Add(szArgument); }
void CGitWorkTreeTask::SetSmart(const char* szWhy) { mszWhy.Set(szWhy); }
EGitRefusal CGitWorkTreeTask::GetRefusal(void) const { return meRefusal; }
CArrayChars* CGitWorkTreeTask::GetInTheWay(void) { return &maszInTheWay; }


//////////////////////////////////////////////////////////////////////////
//
// A smart one's stash, the command, and the stash put back, whether the
// command did what it was for or was refused; but not if it stopped with
// conflicts.
//
//////////////////////////////////////////////////////////////////////////
bool CGitWorkTreeTask::Next(CArrayChars* paszArguments)
{
	if (meStep == GWS_Unstash)
	{
		Unstashed();
		return false;
	}
	if (meStep == GWS_Command)
	{
		if (Stopped())
		{
			if (mbConflicts)
			{
				return false;
			}
			meRefusal = ReadGitRefusal(GetErrors(), &maszInTheWay);
		}
		meStep = GWS_Unstash;
		return AddUnstash(paszArguments);
	}
	if ((meStep == GWS_Start) && !mszWhy.Empty())
	{
		meStep = GWS_Stash;
		AddStash(paszArguments, mszWhy.Text());
		return true;
	}
	if (meStep == GWS_Stash)
	{
		if (mbFailed)
		{
			return false;
		}
		Stashed();
	}
	meStep = GWS_Command;
	paszArguments->Copy(&maszArguments);
	Allow();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Why git refused a command, from what it said, and the files it named,
// each on a line of its own under what it says of them, added to
// paszDest.
//
//////////////////////////////////////////////////////////////////////////
EGitRefusal ReadGitRefusal(const char* szErrors, CArrayChars* paszDest)
{
	CArrayChars	aszLines;
	CChars*		pszLine;
	EGitRefusal	eRefusal;
	size		i;
	bool		bFiles;

	eRefusal = GRF_None;
	bFiles = false;
	aszLines.Init();
	aszLines.Split(szErrors, '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pszLine = aszLines.Get(i);
		if (bFiles && (pszLine->StartsWith("\t") || pszLine->StartsWith("  ")))
		{
			pszLine->StripWhitespace(true);
			paszDest->Add(pszLine->Text());
			continue;
		}
		//"error: your local changes would be overwritten by cherry-pick.", of what is staged, names no files.
		bFiles = pszLine->Contains("would be overwritten by") || pszLine->Contains("would be removed by");
		if (bFiles && pszLine->Contains("untracked working tree files"))
		{
			eRefusal = GRF_Untracked;
		}
		else if (bFiles && (eRefusal == GRF_None))
		{
			eRefusal = GRF_LocalChanges;
		}
	}
	aszLines.Kill();
	return eRefusal;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether git allows a branch this name.
//
//////////////////////////////////////////////////////////////////////////
bool IsGitBranchName(CGitRepository* pcRepository, const char* szName)
{
	CArrayChars	aszArguments;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("check-ref-format");
	aszArguments.Add("--branch");
	aszArguments.Add(szName);
	bResult = (szName[0] != '\0') && RunGit(pcRepository->GetRoot(), &aszArguments, NULL, NULL);
	aszArguments.Kill();
	return bResult;
}

