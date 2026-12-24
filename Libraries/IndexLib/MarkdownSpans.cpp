/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "MarkdownSpans.h"


//////////////////////////////////////////////////////////////////////////
//
// Past the white space (IsAsciiSpace) of szText from iFrom, iLength at
// most.
//
//////////////////////////////////////////////////////////////////////////
static int SkipMarkdownSpace(const char* szText, int iFrom, int iLength)
{
	int	i;

	for (i = iFrom; (i < iLength) && IsAsciiSpace(szText[i]); i++)
	{
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText[iStart, iEnd) is only white space.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownBlank(const char* szText, int iStart, int iEnd)
{
	int		i;

	for (i = iStart; i < iEnd; i++)
	{
		if (!IsAsciiSpace(szText[i]))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a <!-- is in szText[iStart, iLength), not in a code span (a run
// of backticks to the next run as long), -1 if there isn't one
// (before, one in `<!--` opened a comment).
//
//////////////////////////////////////////////////////////////////////////
static int FindMarkdownCommentOpen(const char* szText, int iLength, int iStart)
{
	int		i;
	int		iRun;
	int		iFound;

	for (i = iStart; i < iLength; i++)
	{
		if (szText[i] == '`')
		{
			for (iRun = 0; (i + iRun < iLength) && (szText[i + iRun] == '`'); iRun++)
			{
			}
			//The run that closes it, as long as it; without one the backticks are text.
			iFound = CMarkdownSpans::FindSpanClose(szText, iLength, i + iRun, iRun);
			i = (iFound >= 0) ? iFound + iRun - 1 : i + iRun - 1;
		}
		else if ((i + 4 <= iLength) && (memcmp(&szText[i], "<!--", 4) == 0))
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Where szFind is in szText[iStart, iLength), -1 if it isn't.
//
//////////////////////////////////////////////////////////////////////////
static int FindMarkdownText(const char* szText, int iLength, int iStart, const char* szFind)
{
	int		iFind;
	int		i;

	iFind = (int)strlen(szFind);
	for (i = iStart; i + iFind <= iLength; i++)
	{
		if (memcmp(&szText[i], szFind, iFind) == 0)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownSpans::Init(void)
{
	masSpans.Init();
	masLinks.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownSpans::Kill(void)
{
	size	i;

	for (i = 0; i < masSpans.NumElements(); i++)
	{
		masSpans.Get(i)->szText.Kill();
	}
	masSpans.Kill();
	for (i = 0; i < masLinks.NumElements(); i++)
	{
		masLinks.Get(i)->szTarget.Kill();
	}
	masLinks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The page's code spans and links, line by line, and its snippets'
// paths.  A fence opens with three or more backticks or tildes at the
// start of a line (after white space) and closes with as many or more of
// the same and nothing after them; a snippet line counts in a fence too.
// An HTML comment can cross lines; what it covers is skipped as spaces, so
// columns don't move.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownSpans::Scan(const char* szText)
{
	const char*	szLine;
	const char*	szEnd;
	int			iLength;
	int			iLine;
	SMarkdownFence		sFence;
	EMarkdownFenceLine	eFenceLine;
	int			iAfter;
	bool		bComment;
	bool		bInComment;
	size		uiFirstSpan;
	CChars		szVisible;
	int			iStart;
	int			iClose;

	sFence.Init();
	bComment = false;
	szVisible.Init();
	szLine = szText;
	for (iLine = 0;; iLine++)
	{
		szEnd = strchr(szLine, '\n');
		iLength = szEnd ? (int)(szEnd - szLine) : (int)strlen(szLine);

		eFenceLine = StepFence(&sFence, szLine, iLength, &iAfter);
		ScanSnippet(iLine, szLine, iLength);
		if (eFenceLine == MFL_Outside)
		{
			szVisible.Clear();
			szVisible.AppendSubString(szLine, iLength);
			bInComment = false;
			if (bComment)
			{
				iClose = FindMarkdownText(szVisible.Text(), iLength, 0, "-->");
				bInComment = iClose < 0;
				if (!bInComment)
				{
					memset(szVisible.Text(), ' ', iClose + 3);
					bComment = false;
				}
			}
			if (!bInComment)
			{
				iStart = 0;
				while ((iStart = FindMarkdownCommentOpen(szVisible.Text(), iLength, iStart)) >= 0)
				{
					iClose = FindMarkdownText(szVisible.Text(), iLength, iStart + 4, "-->");
					if (iClose < 0)
					{
						memset(&szVisible.Text()[iStart], ' ', iLength - iStart);
						bComment = true;
						break;
					}
					memset(&szVisible.Text()[iStart], ' ', iClose + 3 - iStart);
				}
				uiFirstSpan = masSpans.NumElements();
				ScanLine(iLine, szLine, szVisible.Text(), iLength);
				ScanLinks(iLine, szVisible.Text(), iLength, uiFirstSpan);
			}
		}

		if (szEnd == NULL)
		{
			break;
		}
		szLine = szEnd + 1;
	}
	szVisible.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The spans of one line: found in szVisible (the line with its comments
// blanked out), their brackets read from szLine.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownSpans::ScanLine(int iLine, const char* szLine, const char* szVisible, int iLength)
{
	int				i;
	int				iRun;
	int				iClose;
	int				iFirst;
	int				iLast;
	SMarkdownSpan*	psSpan;

	i = 0;
	while (i < iLength)
	{
		if (szVisible[i] != '`')
		{
			i++;
			continue;
		}

		for (iRun = 0; (i + iRun < iLength) && (szVisible[i + iRun] == '`'); iRun++)
		{
		}
		iClose = FindSpanClose(szVisible, iLength, i + iRun, iRun);
		if (iClose < 0)
		{
			i += iRun;
			continue;
		}

		for (iFirst = i + iRun; (iFirst < iClose) && IsAsciiSpace(szVisible[iFirst]); iFirst++)
		{
		}
		for (iLast = iClose; (iLast > iFirst) && IsAsciiSpace(szVisible[iLast - 1]); iLast--)
		{
		}
		psSpan = masSpans.Add();
		psSpan->iLine = iLine;
		psSpan->iColumn = i;
		psSpan->iEnd = iClose + iRun;
		psSpan->iText = iFirst;
		psSpan->eKind = GetKind(szLine, iLength, psSpan->iColumn, psSpan->iEnd);
		psSpan->szText.Init();
		psSpan->szText.AppendSubString(&szVisible[iFirst], iLast - iFirst);
		i = psSpan->iEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the run of iRun backticks that closes a code span is, looking
// from iFrom (after the opening run) to iLength: a run as long, not part
// of a longer one.  -1 if there is none, and the opening run is text.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownSpans::FindSpanClose(const char* szText, int iLength, int iFrom, int iRun)
{
	int		j;
	int		k;

	j = iFrom;
	while (j < iLength)
	{
		if (szText[j] != '`')
		{
			j++;
			continue;
		}
		for (k = j; (k < iLength) && (szText[k] == '`'); k++)
		{
		}
		if (k - j == iRun)
		{
			return j;
		}
		j = k;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The length of the fence that starts the line (three or more backticks
// or tildes after white space), 0 if none does; *piAfter is where it ends.
// A backtick fence's line has no other backtick (CommonMark's 4.5), so a
// line that starts with a code span (```` ```cpp ````) isn't one.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownSpans::FindFence(const char* szLine, int iLength, char* pcFence, int* piAfter)
{
	int		i;
	int		j;
	int		iStart;

	i = SkipMarkdownSpace(szLine, 0, iLength);
	if ((i >= iLength) || ((szLine[i] != '`') && (szLine[i] != '~')))
	{
		return 0;
	}
	*pcFence = szLine[i];
	for (iStart = i; (i < iLength) && (szLine[i] == *pcFence); i++)
	{
	}
	*piAfter = i;
	if (*pcFence == '`')
	{
		for (j = i; j < iLength; j++)
		{
			if (szLine[j] == '`')
			{
				return 0;
			}
		}
	}
	return (i - iStart >= 3) ? (i - iStart) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMarkdownFence::Init(void)
{
	cFence = '\0';
	iFence = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The next line of a walk through a page, as to fenced blocks: a fence
// opens with three or more backticks or tildes, and is closed by a run of
// as many or more of the same with nothing but white space after it.
//
//////////////////////////////////////////////////////////////////////////
EMarkdownFenceLine CMarkdownSpans::StepFence(SMarkdownFence* psFence, const char* szLine, int iLength, int* piAfter)
{
	char	cRun;
	int		iRun;

	iRun = FindFence(szLine, iLength, &cRun, piAfter);
	if (psFence->iFence > 0)
	{
		if ((iRun > 0) && (cRun == psFence->cFence) && (iRun >= psFence->iFence) && IsMarkdownBlank(szLine, *piAfter, iLength))
		{
			psFence->iFence = 0;
			return MFL_Closes;
		}
		return MFL_Inside;
	}
	else if (iRun > 0)
	{
		psFence->cFence = cRun;
		psFence->iFence = iRun;
		return MFL_Opens;
	}
	return MFL_Outside;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText[iStart, iEnd), what follows a "[text]:" that starts a
// line, makes it a link's definition: one word, the address, and nothing
// after it but a title in quotes or parentheses.  Python-Markdown's rule.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownDefinition(const char* szText, int iStart, int iEnd)
{
	int		i;
	char	cFirst;
	char	cLast;

	for (i = iStart; (i < iEnd) && IsAsciiSpace(szText[i]); i++)
	{
	}
	if (i == iEnd)
	{
		return false;
	}
	for (; (i < iEnd) && !IsAsciiSpace(szText[i]); i++)
	{
	}
	for (; (i < iEnd) && IsAsciiSpace(szText[i]); i++)
	{
	}
	if (i == iEnd)
	{
		return true;
	}
	for (; IsAsciiSpace(szText[iEnd - 1]); iEnd--)
	{
	}
	if (iEnd - i < 2)
	{
		return false;
	}
	cFirst = szText[i];
	cLast = szText[iEnd - 1];
	return (((cFirst == '"') || (cFirst == '\'')) && (cLast == cFirst)) || ((cFirst == '(') && (cLast == ')'));
}


//////////////////////////////////////////////////////////////////////////
//
// [`Name`] is a reference; [`Name`](url), [`Name`][ref] and an image's
// ![`Name`](url) are links, as is [`Name`]: url alone on a line (a
// definition; with other text after it the colon is text); \[`Name`] is
// escaped.
//
//////////////////////////////////////////////////////////////////////////
EMarkdownSpanKind CMarkdownSpans::GetKind(const char* szLine, int iLength, int iStart, int iEnd)
{
	char	cAfter;

	if ((iStart == 0) || (szLine[iStart - 1] != '[') || (iEnd >= iLength) || (szLine[iEnd] != ']'))
	{
		return MSK_Plain;
	}
	cAfter = (iEnd + 1 < iLength) ? szLine[iEnd + 1] : '\0';
	if ((cAfter == '(') || (cAfter == '[') || ((iStart >= 2) && (szLine[iStart - 2] == '!')))
	{
		return MSK_Link;
	}
	if ((cAfter == ':') && IsMarkdownBlank(szLine, 0, iStart - 1) && (iStart - 1 <= 3) && IsMarkdownDefinition(szLine, iEnd + 2, iLength))
	{
		return MSK_Link;
	}
	if ((iStart >= 2) && (szLine[iStart - 2] == '\\'))
	{
		return MSK_Escaped;
	}
	return MSK_Reference;
}


//////////////////////////////////////////////////////////////////////////
//
// The targets of the line's links and images, ](target), outside its code
// spans (from uiFirstSpan): up to the first space (a title may follow) or
// the closing parenthesis.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownSpans::ScanLinks(int iLine, const char* szVisible, int iLength, size uiFirstSpan)
{
	int				i;
	int				iEnd;
	size			j;
	bool			bInSpan;
	SMarkdownSpan*	psSpan;

	for (i = 0; i + 1 < iLength; i++)
	{
		if ((szVisible[i] != ']') || (szVisible[i + 1] != '('))
		{
			continue;
		}
		bInSpan = false;
		for (j = uiFirstSpan; (j < masSpans.NumElements()) && !bInSpan; j++)
		{
			psSpan = masSpans.Get(j);
			bInSpan = (i > psSpan->iColumn) && (i < psSpan->iEnd - 1);
		}
		if (bInSpan)
		{
			continue;
		}
		for (iEnd = i + 2; (iEnd < iLength) && (szVisible[iEnd] != ')') && !IsAsciiSpace(szVisible[iEnd]); iEnd++)
		{
		}
		if ((iEnd < iLength) && (iEnd > i + 2))
		{
			AddLink(iLine, szVisible, i + 2, iEnd, false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A snippet's path: a line that is --8<-- and a quoted path (after white
// space), in a fence or not.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownSpans::ScanSnippet(int iLine, const char* szLine, int iLength)
{
	int		i;
	int		iEnd;
	char	cQuote;

	i = SkipMarkdownSpace(szLine, 0, iLength);
	if ((i + 6 > iLength) || (memcmp(&szLine[i], "--8<--", 6) != 0))
	{
		return;
	}
	i = SkipMarkdownSpace(szLine, i + 6, iLength);
	if ((i >= iLength) || ((szLine[i] != '"') && (szLine[i] != '\'')))
	{
		return;
	}
	cQuote = szLine[i];
	for (iEnd = i + 1; (iEnd < iLength) && (szLine[iEnd] != cQuote); iEnd++)
	{
	}
	if ((iEnd < iLength) && (iEnd > i + 1))
	{
		AddLink(iLine, szLine, i + 1, iEnd, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownSpans::AddLink(int iLine, const char* szLine, int iStart, int iEnd, bool bSnippet)
{
	SMarkdownLink*	psLink;

	psLink = masLinks.Add();
	psLink->iLine = iLine;
	psLink->iColumn = iStart;
	psLink->bSnippet = bSnippet;
	psLink->szTarget.Init();
	psLink->szTarget.AppendSubString(&szLine[iStart], iEnd - iStart);
}


size CMarkdownSpans::NumSpans(void) const { return masSpans.NumElements(); }
SMarkdownSpan* CMarkdownSpans::Get(size uiIndex) { return masSpans.Get(uiIndex); }
size CMarkdownSpans::NumLinks(void) const { return masLinks.NumElements(); }
SMarkdownLink* CMarkdownSpans::GetLink(size uiIndex) { return masLinks.Get(uiIndex); }

