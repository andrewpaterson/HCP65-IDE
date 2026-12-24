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
#include "GitRewrite.h"


static const char* gaszGitResetNames[GRS_NumResets] = { "--soft", "--mixed", "--hard" };


const char* GetGitResetName(EGitReset eReset) { return gaszGitResetNames[eReset]; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitPickTask::Init(CGitRepository* pcRepository, const char* szHash, bool bRevert)
{
	CGitWorkTreeTask::Init(pcRepository, bRevert ? "Revert" : "Cherry-pick");
	meOperation = bRevert ? GOP_Revert : GOP_CherryPick;
	mbEmpty = false;
	AddArgument(GetGitOperationNoun(meOperation));
	if (bRevert)
	{
		AddArgument("--no-edit");
	}
	AddArgument(szHash);
}


bool CGitPickTask::IsEmpty(void) const { return mbEmpty; }


//////////////////////////////////////////////////////////////////////////
//
// A cherry-pick that changes nothing stops, for the user to say what to
// do: it is skipped.  A revert that does only fails, with no error said.
//
//////////////////////////////////////////////////////////////////////////
bool CGitPickTask::Next(CArrayChars* paszArguments)
{
	CChars	szHead;
	bool	bStopped;

	if ((meStep == GWS_Command) && !mbEmpty && !LastSucceeded() && !HasGitConflicts(mpcRepository->GetRoot()))
	{
		if ((meOperation == GOP_Revert) && (GetLastErrors()[0] == '\0'))
		{
			mbEmpty = true;
			meStep = GWS_Unstash;
			return AddUnstash(paszArguments);
		}
		szHead.Init();
		bStopped = ReadGitRevision(mpcRepository->GetRoot(), "CHERRY_PICK_HEAD", &szHead);
		szHead.Kill();
		if (bStopped)
		{
			mbEmpty = true;
			paszArguments->Add(GetGitOperationNoun(meOperation));
			paszArguments->Add("--skip");
			Allow();
			return true;
		}
	}
	return CGitWorkTreeTask::Next(paszArguments);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitRewordTask::Init(CGitRepository* pcRepository, const char* szHash, const char* szMessage)
{
	CGitWorkTreeTask::Init(pcRepository, "Edit Commit Message");
	mszHash.Init(szHash);
	mszMessage.Init(szMessage);
	mbAborting = false;
	SetSmart("changes before changing a commit's message");
}


void CGitRewordTask::Kill(void)
{
	mszMessage.Kill();
	mszHash.Kill();
	CGitWorkTreeTask::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A rebase that stops, which nothing here should make it, is abandoned:
// the branch is as it was.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRewordTask::Next(CArrayChars* paszArguments)
{
	CChars	szHead;
	bool	bStopped;

	if ((meStep == GWS_Start) && !AddRebase())
	{
		return false;
	}
	if ((meStep == GWS_Command) && !mbAborting && !LastSucceeded())
	{
		szHead.Init();
		bStopped = ReadGitRevision(mpcRepository->GetRoot(), "REBASE_HEAD", &szHead) || HasGitConflicts(mpcRepository->GetRoot());
		szHead.Kill();
		if (bStopped)
		{
			FailAsSaid();
			mbAborting = true;
			paszArguments->Add("rebase");
			paszArguments->Add("--abort");
			Allow();
			return true;
		}
	}
	return CGitWorkTreeTask::Next(paszArguments);
}


//////////////////////////////////////////////////////////////////////////
//
// A file's name for the shell git runs an editor and an exec line with,
// on Windows too.
//
//////////////////////////////////////////////////////////////////////////
static void AppendShellQuoted(CChars* pszDest, const char* szFileName)
{
	size	i;

	pszDest->Append('\'');
	for (i = 0; szFileName[i] != '\0'; i++)
	{
		if (szFileName[i] == '\'')
		{
			pszDest->Append("'\\''");
		}
		else
		{
			pszDest->Append(szFileName[i]);
		}
	}
	pszDest->Append('\'');
}


//////////////////////////////////////////////////////////////////////////
//
// git asks an editor to change the rebase's list: here cp, which puts the
// one wanted in its place.  The commit is picked, then amended.
//
//////////////////////////////////////////////////////////////////////////
bool CGitRewordTask::AddRebase(void)
{
	CArrayChars	aszArguments;
	CArrayChars	aszCommits;
	CChars		szRange;
	CChars		szOutput;
	CChars		szList;
	CChars		szEditor;
	size		i;
	bool		bParent;

	bParent = HasParent();
	aszArguments.Init();
	aszArguments.Add("rev-list");
	aszArguments.Add("--reverse");
	aszArguments.Add("--topo-order");
	szRange.Init();
	if (bParent)
	{
		szRange.Append(mszHash)->Append("^..HEAD");
	}
	else
	{
		szRange.Append("HEAD");
	}
	aszArguments.Add(szRange.Text());
	aszArguments.Add("--");
	szOutput.Init();
	RunGit(mpcRepository->GetRoot(), &aszArguments, &szOutput, NULL);
	aszCommits.Init();
	aszCommits.Split(szOutput.Text(), '\n');

	szList.Init();
	for (i = 0; i < aszCommits.NumElements(); i++)
	{
		if (aszCommits.Get(i)->Empty())
		{
			continue;
		}
		szList.Append("pick ")->Append(aszCommits.GetText(i))->Append('\n');
		if (aszCommits.Get(i)->Equals(mszHash))
		{
			szList.Append("exec git commit --amend --only --allow-empty --no-verify --file=");
			AppendShellQuoted(&szList, WriteFile("MESSAGE", mszMessage.Text(), mszMessage.Length()));
			szList.Append('\n');
		}
	}
	szEditor.Init("sequence.editor=cp ");
	AppendShellQuoted(&szEditor, WriteFile("REBASE", szList.Text(), szList.Length()));
	AddArgument("-c");
	AddArgument(szEditor.Text());
	AddArgument("rebase");
	AddArgument("--interactive");
	AddArgument("--no-autosquash");
	AddArgument("--no-autostash");
	if (bParent)
	{
		szRange.Set(mszHash);
		szRange.Append('^');
		AddArgument(szRange.Text());
	}
	else
	{
		AddArgument("--root");
	}
	szEditor.Kill();
	szList.Kill();
	aszCommits.Kill();
	szOutput.Kill();
	szRange.Kill();
	aszArguments.Kill();
	return !mbFailed;
}


bool CGitRewordTask::HasParent(void)
{
	CChars	szRevision;
	CChars	szParent;
	bool	bResult;

	szRevision.Init(mszHash);
	szRevision.Append('^');
	szParent.Init();
	bResult = ReadGitRevision(mpcRepository->GetRoot(), szRevision.Text(), &szParent);
	szParent.Kill();
	szRevision.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The commit's whole message, without the lines empty at its end.
//
//////////////////////////////////////////////////////////////////////////
bool ReadGitMessage(CGitRepository* pcRepository, const char* szHash, CChars* pszDest)
{
	CArrayChars	aszArguments;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("log");
	aszArguments.Add("-1");
	aszArguments.Add("--format=%B");
	aszArguments.Add(szHash);
	aszArguments.Add("--");
	pszDest->Clear();
	bResult = RunGit(pcRepository->GetRoot(), &aszArguments, pszDest, NULL);
	pszDest->StripWhitespace(true);
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the commit is szRevision or one before it: on the branch
// (HEAD), say, or already on its upstream.
//
//////////////////////////////////////////////////////////////////////////
bool IsGitAncestor(CGitRepository* pcRepository, const char* szHash, const char* szRevision)
{
	CArrayChars	aszArguments;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("merge-base");
	aszArguments.Add("--is-ancestor");
	aszArguments.Add(szHash);
	aszArguments.Add(szRevision);
	bResult = RunGit(pcRepository->GetRoot(), &aszArguments, NULL, NULL);
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the commit, or one from it to the last, is a merge, which a
// rebase would leave out.
//
//////////////////////////////////////////////////////////////////////////
bool HasGitMergesAfter(CGitRepository* pcRepository, const char* szHash)
{
	CArrayChars	aszArguments;
	CChars		szNot;
	CChars		szOutput;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Add("rev-list");
	aszArguments.Add("--merges");
	aszArguments.Add("--max-count=1");
	aszArguments.Add("HEAD");
	szNot.Init("^");
	szNot.Append(szHash)->Append("^@");  //Not its parents, nor what is before them.
	aszArguments.Add(szNot.Text());
	aszArguments.Add("--");
	szOutput.Init();
	bResult = !RunGit(pcRepository->GetRoot(), &aszArguments, &szOutput, NULL) || !szOutput.Empty();
	szOutput.Kill();
	szNot.Kill();
	aszArguments.Kill();
	return bResult;
}

