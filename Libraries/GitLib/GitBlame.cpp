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
#include <stdlib.h>
#include "BaseLib/ArrayChars.h"
#include "GitLineChanges.h"
#include "GitBlame.h"


#define GIT_BLAME_HASH_LENGTH	40


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitBlame::Init(void)
{
	mcCommand.Init();
	mbRunning = false;
	mbBlamed = false;
	masCommits.Init();
	mauiLines.Init();
	mszText.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitBlame::Kill(void)
{
	Clear();
	mszText.Kill();
	mauiLines.Kill();
	masCommits.Kill();
	mcCommand.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets the last blame: no lines, no commits.
//
//////////////////////////////////////////////////////////////////////////
void CGitBlame::Clear(void)
{
	size				i;
	SGitBlameCommit*	psCommit;

	for (i = 0; i < masCommits.NumElements(); i++)
	{
		psCommit = masCommits.Get(i);
		psCommit->szHash.Kill();
		psCommit->szAuthor.Kill();
		psCommit->szAuthorMail.Kill();
		psCommit->szSummary.Kill();
		psCommit->szPath.Kill();
		psCommit->szPrevious.Kill();
		psCommit->szPreviousPath.Kill();
	}
	masCommits.ReInit();
	mauiLines.ReInit();
	mszText.Clear();
	mbBlamed = false;
}


//////////////////////////////////////////////////////////////////////////
//
// "blame --porcelain -- <file>", the path relative to the repository's
// top folder.
//
//////////////////////////////////////////////////////////////////////////
void CGitBlame::AddArguments(CArrayChars* paszArguments, const char* szRelativePath)
{
	paszArguments->Add("blame");
	paszArguments->Add("--porcelain");
	paszArguments->Add("--");
	paszArguments->Add(szRelativePath);
}


//////////////////////////////////////////////////////////////////////////
//
// Starts blaming szRelativePath in szRepository without waiting: Poll
// until it is done.  False if git couldn't be started, or a blame is
// running already.
//
//////////////////////////////////////////////////////////////////////////
bool CGitBlame::Start(const char* szRepository, const char* szRelativePath)
{
	CArrayChars	aszArguments;
	bool		bResult;

	if (mbRunning)
	{
		return false;
	}
	aszArguments.Init();
	AddArguments(&aszArguments, szRelativePath);
	bResult = mcCommand.Start(szRepository, &aszArguments);
	aszArguments.Kill();
	mbRunning = bResult;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// True while the blame Start began is still running.  When it ends its
// output is read: the lines and commits, or none if git failed (the file
// isn't tracked, say).
//
//////////////////////////////////////////////////////////////////////////
bool CGitBlame::Poll(void)
{
	if (!mbRunning)
	{
		return false;
	}
	if (mcCommand.Poll())
	{
		return true;
	}
	Finish();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Blames szRelativePath in szRepository, waiting for git.  False if it
// failed.
//
//////////////////////////////////////////////////////////////////////////
bool CGitBlame::Run(const char* szRepository, const char* szRelativePath)
{
	CArrayChars	aszArguments;
	bool		bResult;

	if (mbRunning)
	{
		return false;
	}
	aszArguments.Init();
	AddArguments(&aszArguments, szRelativePath);
	mbRunning = true;
	mcCommand.Run(szRepository, &aszArguments);
	aszArguments.Kill();
	Finish();
	bResult = mbBlamed;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The run has ended: its output read if git succeeded.
//
//////////////////////////////////////////////////////////////////////////
void CGitBlame::Finish(void)
{
	mbRunning = false;
	Clear();
	if (mcCommand.Succeeded())
	{
		Parse(mcCommand.GetOutput()->Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Stops a running blame; what was blamed before is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CGitBlame::Terminate(void)
{
	if (mbRunning)
	{
		mcCommand.Terminate();
		mbRunning = false;
	}
	Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// The commit with the hash szHash (uiLength characters), MAX_SIZE if it
// hasn't been seen.  Lines come in runs of one commit, so the last found
// is tried first.
//
//////////////////////////////////////////////////////////////////////////
size CGitBlame::FindCommit(const char* szHash, size uiLength)
{
	size	i;

	if (mauiLines.NumElements() > 0)
	{
		i = mauiLines.GetValue(mauiLines.NumElements() - 1);
		if ((masCommits.Get(i)->szHash.Length() == uiLength) && (memcmp(masCommits.Get(i)->szHash.Text(), szHash, uiLength) == 0))
		{
			return i;
		}
	}
	for (i = 0; i < masCommits.NumElements(); i++)
	{
		if ((masCommits.Get(i)->szHash.Length() == uiLength) && (memcmp(masCommits.Get(i)->szHash.Text(), szHash, uiLength) == 0))
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads git's porcelain blame.  Each line of the file is a header,
// "<hash> <original line> <final line> [<lines in the run>]", then, the
// first time its commit is seen, "<key> <value>" lines (author,
// author-mail, author-time, author-tz, summary, previous, and others,
// which are skipped), and its "filename", then its text after a tab.  The lines come in the file's
// order.  False, with nothing kept, if it isn't porcelain.
//
//////////////////////////////////////////////////////////////////////////
bool CGitBlame::Parse(const char* szOutput)
{
	const char*			szLine;
	const char*			szEnd;
	const char*			szValue;
	size				uiLength;
	size				uiCommit;
	size				uiKey;
	size				i;
	SGitBlameCommit*	psCommit;
	int32				iZone;

	Clear();
	uiCommit = MAX_SIZE;
	szLine = szOutput;
	while (*szLine != '\0')
	{
		szEnd = strchr(szLine, '\n');
		if (szEnd == NULL)
		{
			szEnd = szLine + strlen(szLine);
		}
		uiLength = (size)(szEnd - szLine);

		if (szLine[0] == '\t')
		{
			//The line's text: the end of its entry.
			if (uiCommit == MAX_SIZE)
			{
				Clear();
				return false;
			}
			mauiLines.Add(uiCommit);
			mszText.Append(szLine + 1, (int)(uiLength - 1));
			mszText.Append('\n');
			uiCommit = MAX_SIZE;
		}
		else if (uiCommit == MAX_SIZE)
		{
			//A header: the commit's hash first.
			if ((uiLength < GIT_BLAME_HASH_LENGTH) || ((uiLength > GIT_BLAME_HASH_LENGTH) && (szLine[GIT_BLAME_HASH_LENGTH] != ' ')))
			{
				Clear();
				return false;
			}
			uiCommit = FindCommit(szLine, GIT_BLAME_HASH_LENGTH);
			if (uiCommit == MAX_SIZE)
			{
				uiCommit = masCommits.NumElements();
				psCommit = masCommits.Add();
				psCommit->szHash.Init(szLine, 0, GIT_BLAME_HASH_LENGTH);
				psCommit->szAuthor.Init();
				psCommit->szAuthorMail.Init();
				psCommit->iAuthorTime = 0;
				psCommit->iAuthorZone = 0;
				psCommit->szSummary.Init();
				psCommit->szPath.Init();
				psCommit->szPrevious.Init();
				psCommit->szPreviousPath.Init();
				psCommit->bUncommitted = true;
				for (i = 0; i < GIT_BLAME_HASH_LENGTH; i++)
				{
					if (szLine[i] != '0')
					{
						psCommit->bUncommitted = false;
						break;
					}
				}
			}
		}
		else
		{
			//"<key> <value>" for the entry's commit.
			psCommit = masCommits.Get(uiCommit);
			szValue = (const char*)memchr(szLine, ' ', uiLength);
			uiKey = szValue ? (size)(szValue - szLine) : uiLength;
			szValue = szValue ? szValue + 1 : szEnd;
			if ((uiKey == 6) && (memcmp(szLine, "author", 6) == 0))
			{
				psCommit->szAuthor.Clear();
				psCommit->szAuthor.Append(szValue, (int)(szEnd - szValue));
			}
			else if ((uiKey == 11) && (memcmp(szLine, "author-mail", 11) == 0))
			{
				psCommit->szAuthorMail.Clear();
				psCommit->szAuthorMail.Append(szValue, (int)(szEnd - szValue));
			}
			else if ((uiKey == 11) && (memcmp(szLine, "author-time", 11) == 0))
			{
				psCommit->iAuthorTime = (int64)strtoll(szValue, NULL, 10);
			}
			else if ((uiKey == 9) && (memcmp(szLine, "author-tz", 9) == 0) && ((szEnd - szValue) == 5))
			{
				//"+hhmm" or "-hhmm".
				iZone = (szValue[1] - '0') * 600 + (szValue[2] - '0') * 60 + (szValue[3] - '0') * 10 + (szValue[4] - '0');
				psCommit->iAuthorZone = (szValue[0] == '-') ? -iZone : iZone;
			}
			else if ((uiKey == 7) && (memcmp(szLine, "summary", 7) == 0))
			{
				psCommit->szSummary.Clear();
				psCommit->szSummary.Append(szValue, (int)(szEnd - szValue));
			}
			else if ((uiKey == 8) && (memcmp(szLine, "filename", 8) == 0) && psCommit->szPath.Empty())
			{
				psCommit->szPath.Append(szValue, (int)(szEnd - szValue));
			}
			else if ((uiKey == 8) && (memcmp(szLine, "previous", 8) == 0) && ((szEnd - szValue) > GIT_BLAME_HASH_LENGTH + 1))
			{
				//"previous <hash> <path>".
				psCommit->szPrevious.Clear();
				psCommit->szPrevious.Append(szValue, GIT_BLAME_HASH_LENGTH);
				psCommit->szPreviousPath.Clear();
				psCommit->szPreviousPath.Append(szValue + GIT_BLAME_HASH_LENGTH + 1, (int)(szEnd - szValue - GIT_BLAME_HASH_LENGTH - 1));
			}
		}

		szLine = (*szEnd == '\n') ? szEnd + 1 : szEnd;
	}
	if (uiCommit != MAX_SIZE)
	{
		//A header with no text after it.
		Clear();
		return false;
	}
	mbBlamed = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each line of szText (uiLength bytes; an editor's text, edited since
// the blame or not) is given the blamed line it is: matched line by line
// with the blamed text, as the change bars match a file with its last
// commit (CGitLineChanges).  A line added or changed since is MAX_SIZE.
// pauiDest has a value for each of szText's lines.
//
//////////////////////////////////////////////////////////////////////////
void CGitBlame::MapLines(const char* szText, size uiLength, CArraySize* pauiDest)
{
	CGitLineChanges	cChanges;
	SGitLineChange*	psChange;
	CChars			szEnded;
	size			uiLines;
	size			uiLine;
	size			uiBase;
	size			i;
	size			uiChange;

	//An empty text has one line, as an editor's has; a text ending in a line feed has an empty one after it.
	uiLines = 1;
	for (i = 0; i < uiLength; i++)
	{
		if ((szText[i] == '\n') || ((szText[i] == '\r') && ((i + 1 >= uiLength) || (szText[i + 1] != '\n'))))
		{
			uiLines++;
		}
	}

	//The blamed lines each end in a line feed, so a last line that doesn't end would differ only by that.
	pauiDest->ReInit();
	cChanges.Init();
	if ((uiLength > 0) && (szText[uiLength - 1] != '\n') && (szText[uiLength - 1] != '\r'))
	{
		szEnded.Init();
		szEnded.Append(szText, (int)uiLength);
		szEnded.Append('\n');
		cChanges.Compare(mszText.Text(), (size)mszText.Length(), szEnded.Text(), (size)szEnded.Length());
		szEnded.Kill();
	}
	else
	{
		cChanges.Compare(mszText.Text(), (size)mszText.Length(), szText, uiLength);
	}
	uiLine = 0;
	uiBase = 0;
	for (uiChange = 0; uiChange <= cChanges.NumChanges(); uiChange++)
	{
		psChange = (uiChange < cChanges.NumChanges()) ? cChanges.GetChange(uiChange) : NULL;

		//The unchanged lines before the change are the blamed lines in step with them.
		while ((uiLine < uiLines) && ((psChange == NULL) || (uiLine < psChange->uiStartLine)))
		{
			pauiDest->Add((uiBase < mauiLines.NumElements()) ? uiBase : MAX_SIZE);
			uiLine++;
			uiBase++;
		}
		if (psChange)
		{
			while ((uiLine < uiLines) && (uiLine < psChange->uiEndLine))
			{
				pauiDest->Add(MAX_SIZE);
				uiLine++;
			}
			uiBase = psChange->uiBaseEndLine;
		}
	}
	cChanges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGitBlame::IsRunning(void) const { return mbRunning; }
bool CGitBlame::IsBlamed(void) const { return mbBlamed; }
size CGitBlame::NumLines(void) const { return mauiLines.NumElements(); }
size CGitBlame::NumCommits(void) const { return masCommits.NumElements(); }
SGitBlameCommit* CGitBlame::GetCommit(size uiIndex) { return masCommits.SafeGet(uiIndex); }
const char* CGitBlame::GetText(void) const { return mszText.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// The commit the blamed line uiLine (from 0) was last changed in, NULL if
// there is no such line.
//
//////////////////////////////////////////////////////////////////////////
SGitBlameCommit* CGitBlame::GetLineCommit(size uiLine)
{
	if (uiLine >= mauiLines.NumElements())
	{
		return NULL;
	}
	return masCommits.Get(mauiLines.GetValue(uiLine));
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the commit the blamed line uiLine (from 0) was last
// changed in, MAX_SIZE if there is no such line.
//
//////////////////////////////////////////////////////////////////////////
size CGitBlame::GetLineCommitIndex(size uiLine)
{
	return mauiLines.SafeGetValue(uiLine, MAX_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// A commit's time as its author wrote it, in their time zone (iZone
// minutes east of UTC), so it reads the same wherever it is shown:
// "2026-12-21", or with bTime "2026-12-21 14:05".
//
//////////////////////////////////////////////////////////////////////////
void FormatGitDate(int64 iTime, int32 iZone, bool bTime, CChars* pszDest)
{
	int64	iSeconds;
	int64	iDays;
	int64	iSecondOfDay;
	int64	iEra;
	int64	iDayOfEra;
	int64	iYearOfEra;
	int64	iDayOfYear;
	int64	iMonthIndex;
	int64	iYear;
	int32	iMonth;
	int32	iDay;

	//Days since 1970 to a civil date (Howard Hinnant's days_from_civil, backwards).
	iSeconds = iTime + (int64)iZone * 60;
	iDays = (iSeconds >= 0) ? iSeconds / 86400 : -((-iSeconds + 86399) / 86400);
	iSecondOfDay = iSeconds - iDays * 86400;
	iDays += 719468;
	iEra = ((iDays >= 0) ? iDays : iDays - 146096) / 146097;
	iDayOfEra = iDays - iEra * 146097;
	iYearOfEra = (iDayOfEra - iDayOfEra / 1460 + iDayOfEra / 36524 - iDayOfEra / 146096) / 365;
	iDayOfYear = iDayOfEra - (365 * iYearOfEra + iYearOfEra / 4 - iYearOfEra / 100);
	iMonthIndex = (5 * iDayOfYear + 2) / 153;
	iDay = (int32)(iDayOfYear - (153 * iMonthIndex + 2) / 5 + 1);
	iMonth = (int32)((iMonthIndex < 10) ? iMonthIndex + 3 : iMonthIndex - 9);
	iYear = iYearOfEra + iEra * 400 + ((iMonth <= 2) ? 1 : 0);

	pszDest->Append((int)iYear);
	pszDest->Append('-');
	pszDest->Append((char)('0' + iMonth / 10));
	pszDest->Append((char)('0' + iMonth % 10));
	pszDest->Append('-');
	pszDest->Append((char)('0' + iDay / 10));
	pszDest->Append((char)('0' + iDay % 10));
	if (bTime)
	{
		pszDest->Append(' ');
		pszDest->Append((char)('0' + (iSecondOfDay / 3600) / 10));
		pszDest->Append((char)('0' + (iSecondOfDay / 3600) % 10));
		pszDest->Append(':');
		pszDest->Append((char)('0' + ((iSecondOfDay / 60) % 60) / 10));
		pszDest->Append((char)('0' + ((iSecondOfDay / 60) % 60) % 10));
	}
}
