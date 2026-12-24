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
#include "BaseLib/NativeThread.h"
#include "BaseLib/StringHelper.h"
#include "GitLog.h"


//git's own: a commit's record starts with the one and its fields are apart by the other, neither of which is in a name.
#define GIT_LOG_RECORD			'\x1e'
#define GIT_LOG_FIELD			'\x1f'
#define GIT_LOG_FORMAT			"--format=%x1e%H%x1f%P%x1f%an%x1f%ae%x1f%at%x1f%ai%x1f%D%x1f%s%x1f"
#define GIT_LOG_FIELDS			8
#define GIT_DETAILS_FORMAT		"--format=%H%x1f%P%x1f%an%x1f%ae%x1f%at%x1f%ai%x1f%cn%x1f%ce%x1f%ct%x1f%ci%x1f%D%x1f%B%x1e"
#define GIT_DETAILS_FIELDS		12
#define GIT_LOG_MIN_HASH		7		//Digits: fewer is as likely a word ("added", "face").
#define GIT_LOG_HASH			40


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SGitLogCommit::Init(void)
{
	szHash.Init();
	szParents.Init();
	szAuthor.Init();
	szAuthorMail.Init();
	iTime = 0;
	iZone = 0;
	szRefs.Init();
	szSubject.Init();
	szPath.Init();
	szPreviousPath.Init();
}


void SGitLogCommit::Kill(void)
{
	szPreviousPath.Kill();
	szPath.Kill();
	szSubject.Kill();
	szRefs.Kill();
	szAuthorMail.Kill();
	szAuthor.Kill();
	szParents.Kill();
	szHash.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SGitLogFilter::Init(void)
{
	szBranch.Init();
	szAuthor.Init();
	szSince.Init();
	szUntil.Init();
	szText.Init();
	bRegex = false;
	bMatchCase = false;
	aszPaths.Init();
	bFollow = false;
}


void SGitLogFilter::Kill(void)
{
	aszPaths.Kill();
	szText.Kill();
	szUntil.Kill();
	szSince.Kill();
	szAuthor.Kill();
	szBranch.Kill();
}


void SGitLogFilter::Copy(SGitLogFilter* psOther)
{
	size	i;

	szBranch.Set(psOther->szBranch.Text());
	szAuthor.Set(psOther->szAuthor.Text());
	szSince.Set(psOther->szSince.Text());
	szUntil.Set(psOther->szUntil.Text());
	szText.Set(psOther->szText.Text());
	bRegex = psOther->bRegex;
	bMatchCase = psOther->bMatchCase;
	aszPaths.ReInit();
	for (i = 0; i < psOther->aszPaths.NumElements(); i++)
	{
		aszPaths.Add(psOther->aszPaths.GetText(i));
	}
	bFollow = psOther->bFollow;
}


bool SGitLogFilter::Equals(SGitLogFilter* psOther)
{
	size	i;

	if (!szBranch.Equals(psOther->szBranch) || !szAuthor.Equals(psOther->szAuthor) || !szSince.Equals(psOther->szSince) || !szUntil.Equals(psOther->szUntil) || !szText.Equals(psOther->szText))
	{
		return false;
	}
	if ((bRegex != psOther->bRegex) || (bMatchCase != psOther->bMatchCase) || (bFollow != psOther->bFollow) || (aszPaths.NumElements() != psOther->aszPaths.NumElements()))
	{
		return false;
	}
	for (i = 0; i < aszPaths.NumElements(); i++)
	{
		if (StringCompare(aszPaths.GetText(i), psOther->aszPaths.GetText(i)) != 0)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing but the branch is chosen: every commit's parents are
// then listed too, and the lines between them can be drawn.
//
//////////////////////////////////////////////////////////////////////////
bool SGitLogFilter::IsWholeHistory(void)
{
	return szAuthor.Empty() && szSince.Empty() && szUntil.Empty() && szText.Empty() && (aszPaths.NumElements() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitLog::Init(void)
{
	mcCommand.Init();
	masCommits.Init();
	muiParsed = 0;
	mbRunning = false;
	mbFollow = false;
}


void CGitLog::Kill(void)
{
	KillRecords(&masCommits);
	mcCommand.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts reading the commits psFilter passes, in place of those there
// are; what is still being read is stopped.  False if git couldn't be
// started.
//
//////////////////////////////////////////////////////////////////////////
bool CGitLog::Start(const char* szRepository, SGitLogFilter* psFilter)
{
	CArrayChars	aszArguments;

	Stop();
	ClearRecords(&masCommits);
	muiParsed = 0;
	mbFollow = psFilter->bFollow;
	aszArguments.Init();
	AddArguments(&aszArguments, szRepository, psFilter);
	mbRunning = mcCommand.Start(szRepository, &aszArguments);
	aszArguments.Kill();
	return mbRunning;
}


//////////////////////////////////////////////////////////////////////////
//
// The commits git has written since are added.  True while it is reading.
//
//////////////////////////////////////////////////////////////////////////
bool CGitLog::Poll(void)
{
	if (!mbRunning)
	{
		return false;
	}
	mbRunning = mcCommand.Poll();
	ReadCommits(!mbRunning);
	return mbRunning;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the log and waits for it.  False if git failed.
//
//////////////////////////////////////////////////////////////////////////
bool CGitLog::Run(const char* szRepository, SGitLogFilter* psFilter)
{
	if (!Start(szRepository, psFilter))
	{
		return false;
	}
	while (Poll())
	{
		ThreadSleep(2);
	}
	return mcCommand.Succeeded();
}


//////////////////////////////////////////////////////////////////////////
//
// Stops reading: the commits read so far stay.
//
//////////////////////////////////////////////////////////////////////////
void CGitLog::Stop(void)
{
	if (mbRunning)
	{
		mcCommand.Terminate();
		while (mcCommand.Poll())
		{
			ThreadSleep(2);
		}
		mbRunning = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every branch's commits, and HEAD's if it is on none, but not the
// stashes', which git keeps as commits too.  A text that is the start of
// a commit's hash is that commit alone.
//
//////////////////////////////////////////////////////////////////////////
void CGitLog::AddArguments(CArrayChars* paszArguments, const char* szRepository, SGitLogFilter* psFilter)
{
	CChars	szOption;
	CChars	szHash;
	size	i;

	paszArguments->Add("log");
	paszArguments->Add(GIT_LOG_FORMAT);
	paszArguments->Add("--decorate=full");
	paszArguments->Add("--date-order");
	szOption.Init("--max-count=");
	szOption.Append((uint32)GIT_LOG_MAX_COMMITS);
	paszArguments->Add(szOption.Text());
	szOption.Kill();

	szHash.Init();
	if (FindHash(szRepository, psFilter->szText.Text(), &szHash))
	{
		paszArguments->Add("--no-walk");
		paszArguments->Add(szHash.Text());
		szHash.Kill();
		return;
	}
	szHash.Kill();

	if (!psFilter->szText.Empty() || !psFilter->szAuthor.Empty())
	{
		paszArguments->Add(psFilter->bRegex ? "--extended-regexp" : "--fixed-strings");
		if (!psFilter->bMatchCase)
		{
			paszArguments->Add("--regexp-ignore-case");
		}
	}
	if (!psFilter->szText.Empty())
	{
		szOption.Init("--grep=");
		szOption.Append(psFilter->szText);
		paszArguments->Add(szOption.Text());
		szOption.Kill();
	}
	if (!psFilter->szAuthor.Empty())
	{
		szOption.Init("--author=");
		szOption.Append(psFilter->szAuthor);
		paszArguments->Add(szOption.Text());
		szOption.Kill();
	}
	if (!psFilter->szSince.Empty())
	{
		szOption.Init("--since=");
		szOption.Append(psFilter->szSince);
		paszArguments->Add(szOption.Text());
		szOption.Kill();
	}
	if (!psFilter->szUntil.Empty())
	{
		szOption.Init("--until=");
		szOption.Append(psFilter->szUntil);
		paszArguments->Add(szOption.Text());
		szOption.Kill();
	}
	if (psFilter->bFollow)
	{
		paszArguments->Add("--follow");
		paszArguments->Add("--name-status");
	}
	if (!psFilter->szBranch.Empty())
	{
		paszArguments->Add(psFilter->szBranch.Text());
	}
	else if (!psFilter->bFollow)
	{
		paszArguments->Add("--exclude=refs/stash");
		paszArguments->Add("--all");
	}
	paszArguments->Add("--");
	for (i = 0; i < psFilter->aszPaths.NumElements(); i++)
	{
		paszArguments->Add(psFilter->aszPaths.GetText(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The commit whose hash starts with szText, if szText is hex digits
// enough to be one and there is such a commit.
//
//////////////////////////////////////////////////////////////////////////
bool CGitLog::FindHash(const char* szRepository, const char* szText, CChars* pszDest)
{
	CArrayChars	aszArguments;
	CChars		szRevision;
	size		uiLength;
	bool		bResult;

	uiLength = strlen(szText);
	if ((uiLength < GIT_LOG_MIN_HASH) || (uiLength > GIT_LOG_HASH) || (strspn(szText, "0123456789abcdefABCDEF") != uiLength))
	{
		return false;
	}
	szRevision.Init(szText);
	szRevision.Append("^{commit}");
	aszArguments.Init();
	aszArguments.Add("rev-parse");
	aszArguments.Add("--verify");
	aszArguments.Add("--quiet");
	aszArguments.Add(szRevision.Text());
	bResult = RunGit(szRepository, &aszArguments, pszDest, NULL);
	pszDest->StripWhitespace(true);
	aszArguments.Kill();
	szRevision.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The records in the output not read yet are added: one is whole once
// another starts after it, or git has ended.
//
//////////////////////////////////////////////////////////////////////////
void CGitLog::ReadCommits(bool bEnded)
{
	const char*	szOutput;
	const char*	szNext;
	size		uiLength;
	size		uiEnd;

	szOutput = mcCommand.GetOutput()->Text();
	uiLength = mcCommand.GetOutput()->Length();
	while ((muiParsed < uiLength) && (szOutput[muiParsed] == GIT_LOG_RECORD))
	{
		szNext = (const char*)memchr(&szOutput[muiParsed + 1], GIT_LOG_RECORD, uiLength - muiParsed - 1);
		if ((szNext == NULL) && !bEnded)
		{
			return;
		}
		uiEnd = szNext ? (size)(szNext - szOutput) : uiLength;
		AddCommit(&szOutput[muiParsed + 1], uiEnd - muiParsed - 1);
		muiParsed = uiEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A record's fields, then for a followed file the line that says what the
// commit did to it.  One cut short is left out.
//
//////////////////////////////////////////////////////////////////////////
void CGitLog::AddCommit(const char* szRecord, size uiLength)
{
	SGitLogCommit*	psCommit;
	CArrayChars		aszFields;
	size			uiFields;

	aszFields.Init();
	uiFields = SplitGitFields(szRecord, uiLength, &aszFields);
	if (uiFields > GIT_LOG_FIELDS)
	{
		psCommit = masCommits.Add();
		psCommit->Init();
		psCommit->szHash.Set(aszFields.GetText(0));
		psCommit->szParents.Set(aszFields.GetText(1));
		psCommit->szAuthor.Set(aszFields.GetText(2));
		psCommit->szAuthorMail.Set(aszFields.GetText(3));
		psCommit->iTime = atoll(aszFields.GetText(4));
		psCommit->iZone = ReadGitZone(aszFields.GetText(5));
		psCommit->szRefs.Set(aszFields.GetText(6));
		psCommit->szSubject.Set(aszFields.GetText(7));
		if (mbFollow)
		{
			ReadFollowed(psCommit, aszFields.GetText(8));
		}
	}
	aszFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "\nM\tShapes.cpp\n", "A\t...", or "R090\tOld.cpp\tNew.cpp".
//
//////////////////////////////////////////////////////////////////////////
void CGitLog::ReadFollowed(SGitLogCommit* psCommit, const char* szFiles)
{
	CArrayChars	aszParts;
	CChars		szLine;

	szLine.Init(szFiles);
	szLine.StripWhitespace(true);
	aszParts.Init();
	aszParts.Split(szLine.Text(), '\t');
	if (aszParts.NumElements() >= 2)
	{
		psCommit->szPath.Set(aszParts.GetText(aszParts.NumElements() - 1));
		if (szLine.GetChar(0) != 'A')
		{
			psCommit->szPreviousPath.Set(aszParts.GetText(1));
		}
	}
	aszParts.Kill();
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the commit whose hash starts with szHash, MAX_SIZE if none
// read so far does.
//
//////////////////////////////////////////////////////////////////////////
size CGitLog::FindCommit(const char* szHash)
{
	size	i;

	for (i = 0; i < masCommits.NumElements(); i++)
	{
		if (masCommits.Get(i)->szHash.StartsWith(szHash))
		{
			return i;
		}
	}
	return MAX_SIZE;
}


bool CGitLog::IsRunning(void) const { return mbRunning; }
size CGitLog::NumCommits(void) const { return masCommits.NumElements(); }
SGitLogCommit* CGitLog::GetCommit(size uiIndex) { return masCommits.SafeGet(uiIndex); }
bool CGitLog::IsLimited(void) const { return masCommits.NumElements() >= GIT_LOG_MAX_COMMITS; }
const char* CGitLog::GetErrors(void) { return mcCommand.GetErrors()->Text(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitCommitDetails::Init(void)
{
	mszHash.Init();
	mszParents.Init();
	mszAuthor.Init();
	mszAuthorMail.Init();
	miAuthorTime = 0;
	miAuthorZone = 0;
	mszCommitter.Init();
	mszCommitterMail.Init();
	miCommitTime = 0;
	miCommitZone = 0;
	mszRefs.Init();
	mszMessage.Init();
	mcChanges.Init();
	maszBranches.Init();
}


void CGitCommitDetails::Kill(void)
{
	maszBranches.Kill();
	mcChanges.Kill();
	mszMessage.Kill();
	mszRefs.Kill();
	mszCommitterMail.Kill();
	mszCommitter.Kill();
	mszAuthorMail.Kill();
	mszAuthor.Kill();
	mszParents.Kill();
	mszHash.Kill();
}


void CGitCommitDetails::Clear(void)
{
	Kill();
	Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the details with szRevision's.  False, with none, if there is
// no such commit.
//
//////////////////////////////////////////////////////////////////////////
bool CGitCommitDetails::Read(const char* szRepository, const char* szRevision)
{
	CArrayChars	aszArguments;
	CArrayChars	aszFields;
	CChars		szOutput;
	const char*	szEnd;
	size		uiFiles;
	bool		bResult;

	Clear();
	aszArguments.Init();
	aszArguments.Add("show");
	aszArguments.Add("-m");
	aszArguments.Add("--first-parent");
	aszArguments.Add("--name-status");
	aszArguments.Add("-z");
	aszArguments.Add("--decorate=full");
	aszArguments.Add(GIT_DETAILS_FORMAT);
	aszArguments.Add(szRevision);
	aszArguments.Add("--");
	szOutput.Init();
	bResult = RunGit(szRepository, &aszArguments, &szOutput, NULL);
	szEnd = bResult ? (const char*)memchr(szOutput.Text(), GIT_LOG_RECORD, szOutput.Length()) : NULL;
	aszFields.Init();
	bResult = (szEnd != NULL) && (SplitGitFields(szOutput.Text(), (size)(szEnd - szOutput.Text()), &aszFields) == GIT_DETAILS_FIELDS);
	if (bResult)
	{
		mszHash.Set(aszFields.GetText(0));
		mszParents.Set(aszFields.GetText(1));
		mszAuthor.Set(aszFields.GetText(2));
		mszAuthorMail.Set(aszFields.GetText(3));
		miAuthorTime = atoll(aszFields.GetText(4));
		miAuthorZone = ReadGitZone(aszFields.GetText(5));
		mszCommitter.Set(aszFields.GetText(6));
		mszCommitterMail.Set(aszFields.GetText(7));
		miCommitTime = atoll(aszFields.GetText(8));
		miCommitZone = ReadGitZone(aszFields.GetText(9));
		mszRefs.Set(aszFields.GetText(10));
		mszMessage.Set(aszFields.GetText(11));
		mszMessage.StripWhitespace(true);

		//The files come after the format's end, a '\0' or a line end between.
		uiFiles = (size)(szEnd - szOutput.Text()) + 1;
		while ((uiFiles < szOutput.Length()) && ((szOutput.GetChar(uiFiles) == '\0') || (szOutput.GetChar(uiFiles) == '\n')))
		{
			uiFiles++;
		}
		mcChanges.ReadNameStatus(szOutput.Text(uiFiles), szOutput.Length() - uiFiles);

		aszArguments.ReInit();
		aszArguments.Add("for-each-ref");
		aszArguments.Add("--contains");
		aszArguments.Add(mszHash.Text());
		aszArguments.Add("--format=%(refname:short)");
		aszArguments.Add("refs/heads");
		aszArguments.Add("refs/remotes");
		szOutput.Clear();
		if (RunGit(szRepository, &aszArguments, &szOutput, NULL))
		{
			szOutput.StripWhitespace(true);
			if (!szOutput.Empty())
			{
				maszBranches.Split(szOutput.Text(), '\n');
			}
		}
	}
	aszFields.Kill();
	szOutput.Kill();
	aszArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The commit it was made from, "" for a first one.
//
//////////////////////////////////////////////////////////////////////////
void CGitCommitDetails::GetFirstParent(CChars* pszDest)
{
	pszDest->Clear();
	pszDest->Append(mszParents.Text(), strcspn(mszParents.Text(), " "));
}


void SGitRef::Kill(void) { szName.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// Adds the names in a commit's refs ("HEAD -> refs/heads/main, tag:
// refs/tags/v1, refs/remotes/origin/main") to pasDest, in git's order.  A
// remote's HEAD, which only names another of its branches, is left out.
//
//////////////////////////////////////////////////////////////////////////
void ReadGitRefs(const char* szRefs, CArrayGitRefs* pasDest)
{
	CArrayChars	aszRefs;
	const char*	szRef;
	const char*	szName;
	const char*	szEnd;
	SGitRef*	psRef;
	EGitRefKind	eKind;
	size		i;
	bool		bCurrent;

	aszRefs.Init();
	aszRefs.Split(szRefs, ',');
	for (i = 0; i < aszRefs.NumElements(); i++)
	{
		szRef = aszRefs.GetText(i);
		szRef += strspn(szRef, " ");
		bCurrent = StringStartsWith(szRef, "HEAD -> ");
		szRef += bCurrent ? strlen("HEAD -> ") : 0;
		szName = szRef;
		if (StringStartsWith(szRef, "refs/heads/"))
		{
			eKind = GRK_Branch;
			szName += strlen("refs/heads/");
		}
		else if (StringStartsWith(szRef, "refs/remotes/"))
		{
			eKind = GRK_Remote;
			szName += strlen("refs/remotes/");
			szEnd = strrchr(szName, '/');
			if (szEnd && (StringCompare(szEnd, "/HEAD") == 0))
			{
				continue;
			}
		}
		else if (StringStartsWith(szRef, "tag: refs/tags/"))
		{
			eKind = GRK_Tag;
			szName += strlen("tag: refs/tags/");
		}
		else if (StringCompare(szRef, "HEAD") == 0)
		{
			eKind = GRK_Head;
			bCurrent = true;
		}
		else
		{
			continue;
		}
		psRef = pasDest->Add();
		psRef->szName.Init(szName);
		psRef->eKind = eKind;
		psRef->bCurrent = bCurrent;
	}
	aszRefs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The minutes east of UTC at the end of a time as git writes it:
// "2026-01-02 10:00:00 +0200" is 120.
//
//////////////////////////////////////////////////////////////////////////
int32 ReadGitZone(const char* szTime)
{
	const char*	szZone;
	int32		iZone;

	szZone = strrchr(szTime, ' ');
	if (szZone == NULL)
	{
		return 0;
	}
	iZone = atoi(szZone + 1);
	return (iZone / 100) * 60 + (iZone % 100);
}


//////////////////////////////////////////////////////////////////////////
//
// The fields of a record, what is between its separators, added to
// paszDest.  Returns how many there are.
//
//////////////////////////////////////////////////////////////////////////
size SplitGitFields(const char* szText, size uiLength, CArrayChars* paszDest)
{
	const char*	szEnd;
	const char*	szNext;

	szEnd = szText + uiLength;
	for (;;)
	{
		szNext = (const char*)memchr(szText, GIT_LOG_FIELD, (size)(szEnd - szText));
		paszDest->Add()->Append(szText, (size)((szNext ? szNext : szEnd) - szText));
		if (szNext == NULL)
		{
			return paszDest->NumElements();
		}
		szText = szNext + 1;
	}
}

