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
#include <stdlib.h>
#include <ctype.h>
#include "BaseLib/StringHelper.h"
#include "MarkdownSpans.h"
#include "MarkdownParser.h"


//What a backslash escapes (Python-Markdown's ESCAPED_CHARS, and the tables' |).
static const char*	gszMarkdownEscaped = "\\`*_{}[]()>#+-.!|";


//An HTML entity's name and its character.
struct SMarkdownEntity
{
	const char*	szName;
	int			iCode;
};


//The named entities read; any other is its source.
static SMarkdownEntity	gasMarkdownEntities[] =
{
	{"nbsp", 0xA0}, {"lt", '<'}, {"gt", '>'}, {"amp", '&'}, {"quot", '"'}, {"apos", '\''}, {"copy", 0xA9},
	{"reg", 0xAE}, {"trade", 0x2122}, {"times", 0xD7}, {"divide", 0xF7}, {"plusmn", 0xB1}, {"deg", 0xB0},
	{"middot", 0xB7}, {"mdash", 0x2014}, {"ndash", 0x2013}, {"hellip", 0x2026}, {"lsquo", 0x2018},
	{"rsquo", 0x2019}, {"ldquo", 0x201C}, {"rdquo", 0x201D}, {"laquo", 0xAB}, {"raquo", 0xBB}, {"larr", 0x2190},
	{"rarr", 0x2192}, {"uarr", 0x2191}, {"darr", 0x2193}, {"harr", 0x2194}, {"le", 0x2264}, {"ge", 0x2265},
	{"ne", 0x2260}, {"minus", 0x2212}, {"bull", 0x2022}, {"sect", 0xA7}, {"para", 0xB6}, {"micro", 0xB5},
	{"shy", 0xAD}, {NULL, 0}
};


//What NFKD and dropping what isn't ASCII leave of U+00C0 to U+00FF (toc's slugify), '\0' for nothing.
static const char*	gszMarkdownLatin1 = "AAAAAA\0CEEEEIIII\0NOOOOO\0\0UUUUY\0\0aaaaaa\0ceeeeiiii\0nooooo\0\0uuuuy\0y";


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownInlineWhite(char c)
{
	return (c == ' ') || (c == '\t') || (c == '\n') || (c == '\r');
}


//////////////////////////////////////////////////////////////////////////
//
// A character as UTF-8.
//
//////////////////////////////////////////////////////////////////////////
static void AppendMarkdownUtf8(CChars* pszDest, int iCode)
{
	if (iCode < 0x80)
	{
		pszDest->Append((char)iCode);
	}
	else if (iCode < 0x800)
	{
		pszDest->Append((char)(0xC0 | (iCode >> 6)));
		pszDest->Append((char)(0x80 | (iCode & 0x3F)));
	}
	else if (iCode < 0x10000)
	{
		pszDest->Append((char)(0xE0 | (iCode >> 12)));
		pszDest->Append((char)(0x80 | ((iCode >> 6) & 0x3F)));
		pszDest->Append((char)(0x80 | (iCode & 0x3F)));
	}
	else
	{
		pszDest->Append((char)(0xF0 | (iCode >> 18)));
		pszDest->Append((char)(0x80 | ((iCode >> 12) & 0x3F)));
		pszDest->Append((char)(0x80 | ((iCode >> 6) & 0x3F)));
		pszDest->Append((char)(0x80 | (iCode & 0x3F)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The entity at sz (its '&'): &name;, &#123; or &#x7B;.  Its length, 0
// if it isn't one read; *piCode its character.
//
//////////////////////////////////////////////////////////////////////////
static int FindMarkdownEntity(const char* sz, int iLength, int* piCode)
{
	int		i;
	int		iCode;
	int		iDigit;
	int		iName;

	if ((iLength < 3) || (sz[0] != '&'))
	{
		return 0;
	}
	if (sz[1] == '#')
	{
		iCode = 0;
		if ((sz[2] == 'x') || (sz[2] == 'X'))
		{
			for (i = 3; (i < iLength) && isxdigit((unsigned char)sz[i]) && (i < 10); i++)
			{
				iDigit = isdigit((unsigned char)sz[i]) ? sz[i] - '0' : (tolower((unsigned char)sz[i]) - 'a' + 10);
				iCode = iCode * 16 + iDigit;
			}
			iName = 3;
		}
		else
		{
			for (i = 2; (i < iLength) && isdigit((unsigned char)sz[i]) && (i < 9); i++)
			{
				iCode = iCode * 10 + (sz[i] - '0');
			}
			iName = 2;
		}
		if ((i == iName) || (i >= iLength) || (sz[i] != ';') || (iCode <= 0) || (iCode > 0x10FFFF))
		{
			return 0;
		}
		*piCode = iCode;
		return i + 1;
	}
	for (i = 1; (i < iLength) && isalnum((unsigned char)sz[i]); i++)
	{
	}
	if ((i == 1) || (i >= iLength) || (sz[i] != ';'))
	{
		return 0;
	}
	for (iName = 0; gasMarkdownEntities[iName].szName != NULL; iName++)
	{
		if (((int)strlen(gasMarkdownEntities[iName].szName) == i - 1) && (memcmp(&sz[1], gasMarkdownEntities[iName].szName, i - 1) == 0))
		{
			*piCode = gasMarkdownEntities[iName].iCode;
			return i + 1;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Text that isn't code: its white space (line ends too) one space, and
// none after a space, a line break or at the start.
//
//////////////////////////////////////////////////////////////////////////
static void AddMarkdownPlain(CMarkdownBlock* pcBlock, const char* sz, int iLength, int iStyle, int iLink)
{
	int				i;
	int				iRun;
	SMarkdownRun*	psLast;

	i = 0;
	while (i < iLength)
	{
		if (IsMarkdownInlineWhite(sz[i]))
		{
			for (; (i < iLength) && IsMarkdownInlineWhite(sz[i]); i++)
			{
			}
			psLast = pcBlock->masRuns.Tail();
			if (psLast && (psLast->eKind == MRK_Text) && ((psLast->iStyle & MTS_Code) || !psLast->szText.EndsWith(' ')))
			{
				pcBlock->AddText(" ", 1, iStyle, iLink);
			}
		}
		else
		{
			for (iRun = i; (i < iLength) && !IsMarkdownInlineWhite(sz[i]); i++)
			{
			}
			pcBlock->AddText(&sz[iRun], i - iRun, iStyle, iLink);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A code span's text, sz[iStart, iEnd): without the white space round it,
// its line ends spaces; an inline highlight's language taken off
// (`#!text abs` is "abs"), and a KiCad name's board (`#!kicad Board:Net`
// is "Net", as kicad_references.py shows it).
//
//////////////////////////////////////////////////////////////////////////
static void GetMarkdownCode(const char* sz, int iStart, int iEnd, CChars* pszDest)
{
	int		i;
	int		iLanguage;
	bool	bKicad;
	size	uiColon;

	for (; (iStart < iEnd) && IsMarkdownInlineWhite(sz[iStart]); iStart++)
	{
	}
	for (; (iEnd > iStart) && IsMarkdownInlineWhite(sz[iEnd - 1]); iEnd--)
	{
	}
	bKicad = false;
	if ((iEnd - iStart > 2) && (sz[iStart] == '#') && (sz[iStart + 1] == '!'))
	{
		iLanguage = iStart + 2;
		for (i = iLanguage; (i < iEnd) && (isalnum((unsigned char)sz[i]) || (strchr("_#.+-", sz[i]) && (sz[i] != '\0'))); i++)
		{
		}
		if ((i < iEnd) && IsMarkdownInlineWhite(sz[i]))
		{
			bKicad = (i - iLanguage == 5) && (memcmp(&sz[iLanguage], "kicad", 5) == 0);
			for (; (i < iEnd) && IsMarkdownInlineWhite(sz[i]); i++)
			{
			}
			iStart = i;
		}
	}
	pszDest->Clear();
	pszDest->AppendSubString(&sz[iStart], iEnd - iStart);
	pszDest->Replace('\n', ' ');
	pszDest->Replace('\r', ' ');
	if (bKicad)
	{
		uiColon = pszDest->FindFromEnd(':');
		if (uiColon != ARRAY_ELEMENT_NOT_FOUND)
		{
			pszDest->RemoveFromStart(uiColon + 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the code span that starts at sz[i] ends (after its closing run),
// i if there isn't one there.
//
//////////////////////////////////////////////////////////////////////////
static int SkipMarkdownCodeSpan(const char* sz, int i, int iEnd)
{
	int		iRun;
	int		iClose;

	for (iRun = 0; (i + iRun < iEnd) && (sz[i + iRun] == '`'); iRun++)
	{
	}
	iClose = CMarkdownSpans::FindSpanClose(sz, iEnd, i + iRun, iRun);
	return (iClose >= 0) ? iClose + iRun : i + iRun;
}


//////////////////////////////////////////////////////////////////////////
//
// The ] that closes the [ at sz[iOpen] (brackets nest; not in code or
// escaped), -1 if none does.
//
//////////////////////////////////////////////////////////////////////////
static int FindMarkdownBracketClose(const char* sz, int iOpen, int iEnd)
{
	int		j;
	int		iDepth;

	iDepth = 0;
	j = iOpen + 1;
	while (j < iEnd)
	{
		if (sz[j] == '\\')
		{
			j += 2;
		}
		else if (sz[j] == '`')
		{
			j = SkipMarkdownCodeSpan(sz, j, iEnd);
		}
		else
		{
			if (sz[j] == '[')
			{
				iDepth++;
			}
			else if (sz[j] == ']')
			{
				if (iDepth == 0)
				{
					return j;
				}
				iDepth--;
			}
			j++;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The ) that closes a link's destination, from iFrom (after its '('),
// -1 if none does.
//
//////////////////////////////////////////////////////////////////////////
static int FindMarkdownParenthesisClose(const char* sz, int iFrom, int iEnd)
{
	int		j;
	int		iDepth;

	iDepth = 0;
	for (j = iFrom; j < iEnd; j++)
	{
		if (sz[j] == '\\')
		{
			j++;
		}
		else if (sz[j] == '(')
		{
			iDepth++;
		}
		else if (sz[j] == ')')
		{
			if (iDepth == 0)
			{
				return j;
			}
			iDepth--;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// White space as emphasis's flanking rules have it: a line end, the
// text's end and a no-break space too.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownFlankingWhite(const char* sz, int i)
{
	return (i < 0) || (sz[i] == '\0') || IsMarkdownInlineWhite(sz[i]) || (((unsigned char)sz[i] == 0xA0) && (i > 0) && ((unsigned char)sz[i - 1] == 0xC2));
}


//////////////////////////////////////////////////////////////////////////
//
// ASCII punctuation, as emphasis's flanking rules have it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownFlankingPunctuation(const char* sz, int i)
{
	return (i >= 0) && (sz[i] != '\0') && ((unsigned char)sz[i] < 0x80) && ispunct((unsigned char)sz[i]);
}


//A run of * or _ that may open or close emphasis (CommonMark's delimiter run, as Python-Markdown's DelimiterProcessor
//reads them).
struct SMarkdownDelimiter
{
	int		iPosition;	//Where its characters not yet used start.
	int		iLength;	//How many are left.
	int		iOriginal;	//Its length to begin with.
	char	c;
	bool	bOpen;
	bool	bClose;
};


typedef CArrayTemplate<SMarkdownDelimiter>	CArrayMarkdownDelimiters;


//////////////////////////////////////////////////////////////////////////
//
// The tag at sz[i] (its '<'): whether it closes, its name in lower case;
// returns where its name ends, -1 if there isn't a tag there.
//
//////////////////////////////////////////////////////////////////////////
static int GetMarkdownTagName(const char* sz, int i, int iEnd, bool* pbClose, char* szName, int iNameSize)
{
	int		j;
	int		k;

	j = i + 1;
	*pbClose = (j < iEnd) && (sz[j] == '/');
	if (*pbClose)
	{
		j++;
	}
	if ((j >= iEnd) || !isalpha((unsigned char)sz[j]))
	{
		return -1;
	}
	for (k = 0; (j < iEnd) && isalnum((unsigned char)sz[j]); j++)
	{
		if (k < iNameSize - 1)
		{
			szName[k++] = (char)tolower((unsigned char)sz[j]);
		}
	}
	szName[k] = '\0';
	if ((j < iEnd) && (sz[j] != '>') && (sz[j] != '/') && !IsMarkdownInlineWhite(sz[j]))
	{
		return -1;
	}
	return j;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the '>' that ends the tag whose name ends at j is, -1 if none
// does before another '<'.
//
//////////////////////////////////////////////////////////////////////////
static int FindMarkdownTagEnd(const char* sz, int j, int iEnd)
{
	char	cQuote;

	cQuote = '\0';
	for (; j < iEnd; j++)
	{
		if (cQuote != '\0')
		{
			cQuote = (sz[j] == cQuote) ? '\0' : cQuote;
		}
		else if ((sz[j] == '"') || (sz[j] == '\''))
		{
			cQuote = sz[j];
		}
		else if (sz[j] == '>')
		{
			return j;
		}
		else if (sz[j] == '<')
		{
			return -1;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A number attribute's value in a tag, sz[iStart, iEnd) (colspan="2"),
// 1 if it hasn't the attribute.
//
//////////////////////////////////////////////////////////////////////////
static int GetMarkdownTagNumber(const char* sz, int iStart, int iEnd, const char* szAttribute)
{
	int		i;
	int		iLength;
	int		iValue;

	iLength = (int)strlen(szAttribute);
	for (i = iStart; i + iLength < iEnd; i++)
	{
		if ((MemICmp(&sz[i], szAttribute, iLength) == 0) && IsMarkdownInlineWhite(sz[i - 1]))
		{
			for (i += iLength; (i < iEnd) && (IsMarkdownInlineWhite(sz[i]) || (sz[i] == '=') || (sz[i] == '"') || (sz[i] == '\'')); i++)
			{
			}
			iValue = atoi(&sz[i]);
			return (iValue > 0) ? iValue : 1;
		}
	}
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The text the runs are read from: the lines [iStart, iEnd) without their
// leading white space, joined by line ends, into pszText.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::SetInline(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CChars* pszText)
{
	int				i;
	int				iBytes;
	SMarkdownLine*	psLine;

	maiInlineStarts.ReInit();
	maiInlineLines.ReInit();
	for (i = iStart; i < iEnd; i++)
	{
		psLine = pasLines->Get(i);
		if (i > iStart)
		{
			pszText->Append('\n');
		}
		maiInlineStarts.Add((int)pszText->Length());
		maiInlineLines.Add(psLine->iLine);
		for (iBytes = 0; (psLine->szText.GetChar(iBytes) == ' ') || (psLine->szText.GetChar(iBytes) == '\t'); iBytes++)
		{
		}
		pszText->Append(psLine->szText.Text(iBytes));
	}
	mszInline = pszText->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The text the runs are read from: one line, szText, the page's iLine.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::SetInline(const char* szText, int iLine)
{
	maiInlineStarts.ReInit();
	maiInlineLines.ReInit();
	maiInlineStarts.Add(0);
	maiInlineLines.Add(iLine);
	mszInline = szText;
}


//////////////////////////////////////////////////////////////////////////
//
// The page's line the text's iOffset is on.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::GetInlineLine(int iOffset)
{
	int		iLow;
	int		iHigh;
	int		iMiddle;

	iLow = 0;
	iHigh = (int)maiInlineStarts.NumElements() - 1;
	while (iLow < iHigh)
	{
		iMiddle = (iLow + iHigh + 1) / 2;
		if (maiInlineStarts.GetValue(iMiddle) <= iOffset)
		{
			iLow = iMiddle;
		}
		else
		{
			iHigh = iMiddle - 1;
		}
	}
	return (iHigh >= 0) ? maiInlineLines.GetValue(iLow) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The runs of the text [iStart, iEnd) into pcBlock, without white space
// at their ends.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::ParseRuns(CMarkdownBlock* pcBlock, int iStart, int iEnd)
{
	ParseSpan(pcBlock, iStart, iEnd, 0, -1);
	pcBlock->TrimRuns();
}


//////////////////////////////////////////////////////////////////////////
//
// The runs of [iStart, iEnd) in iStyle, part of the link iLink (-1 for
// none), its emphasis paired within it.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::ParseSpan(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink)
{
	CArrayInt	aiPairs;

	aiPairs.Init();
	FindEmphasis(iStart, iEnd, &aiPairs);
	ParseRange(pcBlock, iStart, iEnd, iStyle, iLink, &aiPairs);
	aiPairs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The emphasis of [iStart, iEnd), as CommonMark's delimiter runs pair
// (which Python-Markdown's DelimiterProcessor follows): a run of * or _
// opens if it is left flanking (_ not inside a word), closes if right
// flanking, and each closer takes the nearest opener of its character
// before it (not when one could do both and their lengths add to a
// multiple of three), two at a time while both have two (strong), else
// one (emphasis); the runs between them are text.  Code spans, links,
// references and raw HTML are skipped whole.  Into paiPairs, five a pair:
// where its opening characters are, from and to, then its closing
// characters', then MTS_Bold or MTS_Italic.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::FindEmphasis(int iStart, int iEnd, CArrayInt* paiPairs)
{
	const char*					sz;
	CArrayMarkdownDelimiters	asDelimiters;
	SMarkdownDelimiter*			psDelimiter;
	SMarkdownDelimiter*			psOpener;
	SMarkdownDelimiter*			psCloser;
	int							i;
	int							iRun;
	int							iNext;
	int							iUse;
	bool						bLeft;
	bool						bRight;
	bool						bBeforePunctuation;
	bool						bAfterPunctuation;
	size						uiCloser;
	size						uiOpener;
	size						k;
	bool						bFound;
	char						c;

	sz = mszInline;
	asDelimiters.Init();
	i = iStart;
	while (i < iEnd)
	{
		c = sz[i];
		if ((c == '\\') && (i + 1 < iEnd))
		{
			i += 2;
		}
		else if (c == '`')
		{
			i = SkipMarkdownCodeSpan(sz, i, iEnd);
		}
		else if ((c == '[') || ((c == '!') && (i + 1 < iEnd) && (sz[i + 1] == '[')))
		{
			i = ParseBracket(NULL, i, iEnd, 0, -1);
		}
		else if (c == '<')
		{
			i = ParseTag(NULL, i, iEnd, 0, -1);
		}
		else if ((c == '*') || (c == '_'))
		{
			for (iRun = 0; (i + iRun < iEnd) && (sz[i + iRun] == c); iRun++)
			{
			}
			iNext = i + iRun;
			bBeforePunctuation = IsMarkdownFlankingPunctuation(sz, i - 1);
			bAfterPunctuation = IsMarkdownFlankingPunctuation(sz, iNext);
			bLeft = !IsMarkdownFlankingWhite(sz, iNext) && (!bAfterPunctuation || IsMarkdownFlankingWhite(sz, i - 1) || bBeforePunctuation);
			bRight = !IsMarkdownFlankingWhite(sz, i - 1) && (!bBeforePunctuation || IsMarkdownFlankingWhite(sz, iNext) || bAfterPunctuation);
			psDelimiter = asDelimiters.Add();
			psDelimiter->iPosition = i;
			psDelimiter->iLength = iRun;
			psDelimiter->iOriginal = iRun;
			psDelimiter->c = c;
			if (c == '*')
			{
				psDelimiter->bOpen = bLeft;
				psDelimiter->bClose = bRight;
			}
			else
			{
				psDelimiter->bOpen = bLeft && (!bRight || bBeforePunctuation);
				psDelimiter->bClose = bRight && (!bLeft || bAfterPunctuation);
			}
			i = iNext;
		}
		else
		{
			i++;
		}
	}

	for (uiCloser = 0; uiCloser < asDelimiters.NumElements(); uiCloser++)
	{
		psCloser = asDelimiters.Get(uiCloser);
		while (psCloser->bClose && (psCloser->iLength > 0))
		{
			bFound = false;
			psOpener = NULL;
			for (uiOpener = uiCloser; (uiOpener > 0) && !bFound;)
			{
				uiOpener--;
				psOpener = asDelimiters.Get(uiOpener);
				bFound = psOpener->bOpen && (psOpener->iLength > 0) && (psOpener->c == psCloser->c);
				if (bFound && (psOpener->bClose || psCloser->bOpen))
				{
					bFound = ((psOpener->iOriginal + psCloser->iOriginal) % 3 != 0) || ((psOpener->iOriginal % 3 == 0) && (psCloser->iOriginal % 3 == 0));
				}
			}
			if (!bFound)
			{
				break;
			}
			iUse = ((psOpener->iLength >= 2) && (psCloser->iLength >= 2)) ? 2 : 1;
			paiPairs->Add(psOpener->iPosition + psOpener->iLength - iUse);
			paiPairs->Add(psOpener->iPosition + psOpener->iLength);
			paiPairs->Add(psCloser->iPosition);
			paiPairs->Add(psCloser->iPosition + iUse);
			paiPairs->Add((iUse == 2) ? MTS_Bold : MTS_Italic);
			psOpener->iLength -= iUse;
			psCloser->iPosition += iUse;
			psCloser->iLength -= iUse;
			for (k = uiOpener + 1; k < uiCloser; k++)
			{
				asDelimiters.Get(k)->iLength = 0;
			}
		}
	}
	asDelimiters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The runs of [iStart, iEnd) in iStyle, part of the link iLink: escapes,
// code spans, references and links, raw HTML and entities, emphasis (its
// pairs from FindEmphasis, paiPairs); two spaces at a line's end a line
// break.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::ParseRange(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink, CArrayInt* paiPairs)
{
	const char*		sz;
	int				i;
	int				iPlain;
	int				iCode;
	int				iEntity;
	char			c;
	CChars			szEntity;
	SMarkdownRun*	psLast;
	size			uiPair;

	sz = mszInline;
	i = iStart;
	iPlain = iStart;
	while (i < iEnd)
	{
		c = sz[i];
		if ((c == '\\') && (i + 1 < iEnd) && (sz[i + 1] != '\0') && strchr(gszMarkdownEscaped, sz[i + 1]))
		{
			AddMarkdownPlain(pcBlock, &sz[iPlain], i - iPlain, iStyle, iLink);
			pcBlock->AddText(&sz[i + 1], 1, iStyle, iLink);
			i += 2;
			iPlain = i;
		}
		else if ((c == '`') || (c == '[') || ((c == '!') && (i + 1 < iEnd) && (sz[i + 1] == '[')) || (c == '<') || (c == '*') || (c == '_'))
		{
			AddMarkdownPlain(pcBlock, &sz[iPlain], i - iPlain, iStyle, iLink);
			if (c == '`')
			{
				i = ParseCodeSpan(pcBlock, i, iEnd, iStyle, iLink);
			}
			else if ((c == '[') || (c == '!'))
			{
				i = ParseBracket(pcBlock, i, iEnd, iStyle, iLink);
			}
			else if (c == '<')
			{
				i = ParseTag(pcBlock, i, iEnd, iStyle, iLink);
			}
			else
			{
				//Emphasis that opens here, else the character as text.
				for (uiPair = 0; (uiPair < paiPairs->NumElements()) && (paiPairs->GetValue(uiPair) != i); uiPair += 5)
				{
				}
				if (uiPair < paiPairs->NumElements())
				{
					ParseRange(pcBlock, paiPairs->GetValue(uiPair + 1), paiPairs->GetValue(uiPair + 2), iStyle | paiPairs->GetValue(uiPair + 4), iLink, paiPairs);
					i = paiPairs->GetValue(uiPair + 3);
				}
				else
				{
					pcBlock->AddText(&sz[i], 1, iStyle, iLink);
					i++;
				}
			}
			iPlain = i;
		}
		else if (c == '&')
		{
			AddMarkdownPlain(pcBlock, &sz[iPlain], i - iPlain, iStyle, iLink);
			iEntity = FindMarkdownEntity(&sz[i], iEnd - i, &iCode);
			if (iEntity > 0)
			{
				szEntity.Init();
				AppendMarkdownUtf8(&szEntity, iCode);
				pcBlock->AddText(szEntity.Text(), (int)szEntity.Length(), iStyle, iLink);
				szEntity.Kill();
				i += iEntity;
			}
			else
			{
				pcBlock->AddText("&", 1, iStyle, iLink);
				i++;
			}
			iPlain = i;
		}
		else if ((c == '\n') && (i - iStart >= 2) && (sz[i - 1] == ' ') && (sz[i - 2] == ' ') && (i + 1 < iEnd))
		{
			AddMarkdownPlain(pcBlock, &sz[iPlain], i - iPlain, iStyle, iLink);
			psLast = pcBlock->masRuns.Tail();
			if (psLast && (psLast->eKind == MRK_Text) && !(psLast->iStyle & MTS_Code) && psLast->szText.EndsWith(' '))
			{
				psLast->szText.RemoveFromEnd(1);
			}
			pcBlock->AddLineBreak(iLink);
			i++;
			iPlain = i;
		}
		else
		{
			i++;
		}
	}
	AddMarkdownPlain(pcBlock, &sz[iPlain], iEnd - iPlain, iStyle, iLink);
}


//////////////////////////////////////////////////////////////////////////
//
// A code span at sz[iStart], or its backticks as text if nothing closes
// it.  Returns where it ends.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseCodeSpan(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink)
{
	const char*	sz;
	int			iRun;
	int			iClose;
	CChars		szCode;

	sz = mszInline;
	for (iRun = 0; (iStart + iRun < iEnd) && (sz[iStart + iRun] == '`'); iRun++)
	{
	}
	iClose = CMarkdownSpans::FindSpanClose(sz, iEnd, iStart + iRun, iRun);
	if (iClose < 0)
	{
		pcBlock->AddText(&sz[iStart], iRun, iStyle, iLink);
		return iStart + iRun;
	}
	szCode.Init();
	GetMarkdownCode(sz, iStart + iRun, iClose, &szCode);
	pcBlock->AddText(szCode.Text(), (int)szCode.Length(), iStyle | MTS_Code, iLink);
	szCode.Kill();
	return iClose + iRun;
}


//////////////////////////////////////////////////////////////////////////
//
// At a '[' (or "!["): a reference to code, [`Name`] not followed by ( or
// [ (so "[`Name`]: text" too); a link [text](target); an image
// ![alt](path); else the bracket as text.  Returns where it ends; with no
// block, only that (FindEmphasis skips it).
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseBracket(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink)
{
	const char*	sz;
	bool		bImage;
	int			iOpen;
	int			iRun;
	int			iClose;
	int			iAfter;
	int			iDestination;
	int			iDestinationEnd;
	int			iParenthesis;
	int			iNewLink;
	CChars		szText;

	sz = mszInline;
	bImage = sz[iStart] == '!';
	iOpen = bImage ? iStart + 1 : iStart;

	if (!bImage && (iOpen + 1 < iEnd) && (sz[iOpen + 1] == '`'))
	{
		for (iRun = 0; (iOpen + 1 + iRun < iEnd) && (sz[iOpen + 1 + iRun] == '`'); iRun++)
		{
		}
		iClose = CMarkdownSpans::FindSpanClose(sz, iEnd, iOpen + 1 + iRun, iRun);
		if ((iClose >= 0) && (iClose + iRun < iEnd) && (sz[iClose + iRun] == ']'))
		{
			iAfter = iClose + iRun + 1;
			if (((iAfter >= iEnd) || ((sz[iAfter] != '(') && (sz[iAfter] != '['))) && (pcBlock == NULL))
			{
				return iAfter;
			}
			if ((iAfter >= iEnd) || ((sz[iAfter] != '(') && (sz[iAfter] != '[')))
			{
				szText.Init();
				GetMarkdownCode(sz, iOpen + 1 + iRun, iClose, &szText);
				iNewLink = AddReference(GetInlineLine(iStart), szText.Text(), (int)szText.Length());
				pcBlock->AddText(szText.Text(), (int)szText.Length(), iStyle | MTS_Code, iNewLink);
				szText.Kill();
				return iAfter;
			}
		}
	}

	iClose = FindMarkdownBracketClose(sz, iOpen, iEnd);
	iParenthesis = ((iClose >= 0) && (iClose + 1 < iEnd) && (sz[iClose + 1] == '(')) ? FindMarkdownParenthesisClose(sz, iClose + 2, iEnd) : -1;
	if (iParenthesis < 0)
	{
		if (pcBlock)
		{
			pcBlock->AddText(&sz[iStart], iOpen + 1 - iStart, iStyle, iLink);
		}
		return iOpen + 1;
	}
	if (pcBlock == NULL)
	{
		return iParenthesis + 1;
	}

	for (iDestination = iClose + 2; (iDestination < iParenthesis) && IsMarkdownInlineWhite(sz[iDestination]); iDestination++)
	{
	}
	if ((iDestination < iParenthesis) && (sz[iDestination] == '<'))
	{
		iDestination++;
		for (iDestinationEnd = iDestination; (iDestinationEnd < iParenthesis) && (sz[iDestinationEnd] != '>'); iDestinationEnd++)
		{
		}
	}
	else
	{
		for (iDestinationEnd = iDestination; (iDestinationEnd < iParenthesis) && !IsMarkdownInlineWhite(sz[iDestinationEnd]); iDestinationEnd++)
		{
		}
	}

	iNewLink = AddLink(GetInlineLine(iStart), &sz[iDestination], iDestinationEnd - iDestination, bImage);
	if (bImage)
	{
		szText.Init();
		DecodeEntities(&sz[iOpen + 1], iClose - iOpen - 1, &szText);
		pcBlock->AddText(szText.Text(), (int)szText.Length(), iStyle, iNewLink);
		szText.Kill();
	}
	else
	{
		ParseSpan(pcBlock, iOpen + 1, iClose, iStyle, iNewLink);
	}
	return iParenthesis + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// At a '<': a hidden comment, left out; an address, <https://...>, a
// link; <br> a line break; <sup>, <code>, <b>, <strong>, <i> and <em> to
// their closing tags styled; any other tag its source (as is a '<' that
// starts none).  Returns where it ends; with no block, only that.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseTag(CMarkdownBlock* pcBlock, int iStart, int iEnd, int iStyle, int iLink)
{
	const char*	sz;
	int			i;
	int			iName;
	int			iTagEnd;
	int			iClose;
	int			iCloseEnd;
	int			iDepth;
	int			iFlag;
	int			iNewLink;
	bool		bClose;
	bool		bOtherClose;
	char		szName[16];
	char		szOther[16];

	sz = mszInline;
	if ((iStart + 4 <= iEnd) && (memcmp(&sz[iStart], "<!--", 4) == 0))
	{
		for (i = iStart + 4; i + 3 <= iEnd; i++)
		{
			if (memcmp(&sz[i], "-->", 3) == 0)
			{
				return i + 3;
			}
		}
		if (pcBlock)
		{
			pcBlock->AddText("<", 1, iStyle, iLink);
		}
		return iStart + 1;
	}

	//An address.
	for (i = iStart + 1; (i < iEnd) && isalpha((unsigned char)sz[i]); i++)
	{
	}
	if ((i > iStart + 1) && (i + 3 < iEnd) && (memcmp(&sz[i], "://", 3) == 0))
	{
		for (; (i < iEnd) && (sz[i] != '>') && !IsMarkdownInlineWhite(sz[i]) && (sz[i] != '<'); i++)
		{
		}
		if ((i < iEnd) && (sz[i] == '>') && (pcBlock == NULL))
		{
			return i + 1;
		}
		if ((i < iEnd) && (sz[i] == '>'))
		{
			iNewLink = AddLink(GetInlineLine(iStart), &sz[iStart + 1], i - iStart - 1, false);
			pcBlock->AddText(&sz[iStart + 1], i - iStart - 1, iStyle, iNewLink);
			return i + 1;
		}
	}

	iName = GetMarkdownTagName(sz, iStart, iEnd, &bClose, szName, sizeof(szName));
	iTagEnd = (iName >= 0) ? FindMarkdownTagEnd(sz, iName, iEnd) : -1;
	if (iTagEnd < 0)
	{
		if (pcBlock)
		{
			pcBlock->AddText("<", 1, iStyle, iLink);
		}
		return iStart + 1;
	}
	iTagEnd++;

	if (StringCompare(szName, "br") == 0)
	{
		if (pcBlock)
		{
			pcBlock->AddLineBreak(iLink);
		}
		return iTagEnd;
	}
	iFlag = 0;
	if (StringCompare(szName, "sup") == 0)
	{
		iFlag = MTS_Superscript;
	}
	else if (StringCompare(szName, "code") == 0)
	{
		iFlag = MTS_Code;
	}
	else if ((StringCompare(szName, "b") == 0) || (StringCompare(szName, "strong") == 0))
	{
		iFlag = MTS_Bold;
	}
	else if ((StringCompare(szName, "i") == 0) || (StringCompare(szName, "em") == 0))
	{
		iFlag = MTS_Italic;
	}
	if (iFlag == 0)
	{
		if (pcBlock)
		{
			pcBlock->AddText(&sz[iStart], iTagEnd - iStart, iStyle, iLink);
		}
		return iTagEnd;
	}
	if (bClose || (sz[iTagEnd - 2] == '/'))
	{
		return iTagEnd;
	}

	//Its closing tag, the same tags nesting in it.
	iDepth = 0;
	for (iClose = iTagEnd; iClose < iEnd; iClose++)
	{
		if (sz[iClose] != '<')
		{
			continue;
		}
		iName = GetMarkdownTagName(sz, iClose, iEnd, &bOtherClose, szOther, sizeof(szOther));
		if ((iName < 0) || (StringCompare(szName, szOther) != 0))
		{
			continue;
		}
		iCloseEnd = FindMarkdownTagEnd(sz, iName, iEnd);
		if (iCloseEnd < 0)
		{
			continue;
		}
		if (!bOtherClose)
		{
			iDepth++;
		}
		else if (iDepth > 0)
		{
			iDepth--;
		}
		else
		{
			if (pcBlock)
			{
				ParseSpan(pcBlock, iTagEnd, iClose, iStyle | iFlag, iLink);
			}
			return iCloseEnd + 1;
		}
	}
	return iTagEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// A link (or an image's) to szTarget: in the page (#anchor), another
// website (a scheme), or a file of the site found through the site's map
// (an error if none is).  Returns its index.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::AddLink(int iLine, const char* szTarget, int iLength, bool bImage)
{
	SMarkdownLinkTarget*	psLink;
	CDocsSite*				pcSite;
	EMarkdownLinkKind		eKind;
	CChars					szText;
	size					uiHash;

	szText.Init();
	szText.AppendSubString(szTarget, iLength);
	if (bImage)
	{
		eKind = MLK_Image;
	}
	else if (szText.StartsWith('#'))
	{
		eKind = MLK_Anchor;
	}
	else if (szText.Contains("://") || szText.StartsWith("mailto:"))
	{
		eKind = MLK_External;
	}
	else
	{
		eKind = MLK_Page;
	}
	psLink = mpcDocument->AddLink(eKind, iLine, szTarget, iLength);
	uiHash = szText.Find('#');
	if ((uiHash != ARRAY_ELEMENT_NOT_FOUND) && (eKind != MLK_External))
	{
		psLink->szAnchor.Set(szText.Text(uiHash + 1));
	}
	if ((eKind == MLK_Page) || (eKind == MLK_Image))
	{
		pcSite = mpcSite ? mpcSite : &mcPageSite;
		psLink->bFound = pcSite->ResolveLink(mszPage, szText.Text(), &psLink->szFile);
		if (!psLink->bFound)
		{
			psLink->szFile.Clear();
			mpcDocument->AddError(iLine, "Link names no file: ", szText.Text());
		}
	}
	szText.Kill();
	return (int)mpcDocument->NumLinks() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A reference to code, [`szText`], resolved if there is a resolver (an
// error if it names nothing).  Returns its index.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::AddReference(int iLine, const char* szText, int iLength)
{
	SMarkdownLinkTarget*	psLink;
	SPageReference			sReference;

	psLink = mpcDocument->AddLink(MLK_Reference, iLine, szText, iLength);
	if (mpcResolver)
	{
		sReference.szText.Init();
		sReference.szFile.Init();
		sReference.szMessage.Init();
		mpcResolver->ResolveReference(psLink->szTarget.Text(), &sReference);
		psLink->eReference = (sReference.eKind == PRK_Link) ? MR_Link : MR_Error;
		psLink->bFound = sReference.eKind == PRK_Link;
		psLink->psSymbol = sReference.psSymbol;
		psLink->iSymbolKind = sReference.iSymbolKind;
		psLink->iTargetLine = sReference.iTargetLine;
		psLink->szFile.Set(sReference.szFile);
		psLink->szMessage.Set(sReference.szMessage);
		if (psLink->eReference == MR_Error)
		{
			mpcDocument->AddError(iLine, sReference.szMessage.Text(), NULL);
		}
		sReference.szMessage.Kill();
		sReference.szFile.Kill();
		sReference.szText.Kill();
	}
	return (int)mpcDocument->NumLinks() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A raw HTML table (opcode-encoding.md's): a row for each <tr>, a cell
// for each <td> or <th> with its colspan and rowspan, its text read as
// runs to its closing tag (or the next cell or row).  A row in <thead>,
// or of <th>s only, is a heading row.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::ParseHtmlTable(CMarkdownBlock* pcTable)
{
	const char*		sz;
	int				iLength;
	int				i;
	int				iName;
	int				iTagEnd;
	int				iContentEnd;
	int				iNext;
	bool			bClose;
	bool			bOtherClose;
	bool			bHead;
	bool			bCell;
	bool			bAllHeaders;
	char			szName[16];
	char			szOther[16];
	CMarkdownBlock*	pcRow;
	CMarkdownBlock*	pcCell;
	size			j;
	size			k;

	sz = mszInline;
	iLength = (int)strlen(sz);
	pcRow = NULL;
	bHead = false;
	i = 0;
	while (i < iLength)
	{
		if (sz[i] != '<')
		{
			i++;
			continue;
		}
		iName = GetMarkdownTagName(sz, i, iLength, &bClose, szName, sizeof(szName));
		iTagEnd = (iName >= 0) ? FindMarkdownTagEnd(sz, iName, iLength) : -1;
		if (iTagEnd < 0)
		{
			i++;
			continue;
		}
		iTagEnd++;
		bCell = (StringCompare(szName, "td") == 0) || (StringCompare(szName, "th") == 0);
		if (StringCompare(szName, "thead") == 0)
		{
			bHead = !bClose;
		}
		else if (StringCompare(szName, "tr") == 0)
		{
			if (!bClose)
			{
				pcRow = pcTable->AddChild(MBK_TableRow, GetInlineLine(i), GetInlineLine(i));
				pcRow->mbHeader = bHead;
			}
			else if (pcRow)
			{
				pcRow->miLastLine = GetInlineLine(i);
				pcRow = NULL;
			}
		}
		else if (bCell && !bClose)
		{
			if (pcRow == NULL)
			{
				pcRow = pcTable->AddChild(MBK_TableRow, GetInlineLine(i), GetInlineLine(i));
				pcRow->mbHeader = bHead;
			}
			pcCell = pcRow->AddChild(MBK_TableCell, GetInlineLine(i), GetInlineLine(i));
			pcCell->mbHeader = bHead || (szName[1] == 'h');
			pcCell->miColumnSpan = GetMarkdownTagNumber(sz, iName, iTagEnd, "colspan");
			pcCell->miRowSpan = GetMarkdownTagNumber(sz, iName, iTagEnd, "rowspan");

			//To the tag that ends it.
			for (iContentEnd = iTagEnd; iContentEnd < iLength; iContentEnd++)
			{
				if (sz[iContentEnd] != '<')
				{
					continue;
				}
				iNext = GetMarkdownTagName(sz, iContentEnd, iLength, &bOtherClose, szOther, sizeof(szOther));
				if ((iNext >= 0) && ((StringCompare(szOther, "td") == 0) || (StringCompare(szOther, "th") == 0) || (StringCompare(szOther, "tr") == 0) || (StringCompare(szOther, "table") == 0) || (StringCompare(szOther, "tbody") == 0) || (StringCompare(szOther, "thead") == 0)))
				{
					break;
				}
			}
			ParseRuns(pcCell, iTagEnd, iContentEnd);
			pcCell->miLastLine = GetInlineLine(iContentEnd);
			if (pcRow->miLastLine < pcCell->miLastLine)
			{
				pcRow->miLastLine = pcCell->miLastLine;
			}
			i = iContentEnd;
			continue;
		}
		i = iTagEnd;
	}

	for (j = 0; j < pcTable->NumChildren(); j++)
	{
		pcRow = pcTable->GetChild(j);
		bAllHeaders = pcRow->NumChildren() > 0;
		for (k = 0; k < pcRow->NumChildren(); k++)
		{
			bAllHeaders &= pcRow->GetChild(k)->mbHeader;
		}
		pcRow->mbHeader |= bAllHeaders;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A heading's anchor from its text, as Python-Markdown's toc slugifies
// it: letters made ASCII (é is e; what has no ASCII form goes), all but
// letters, digits, _, - and white space taken out, white space trimmed,
// lower case, and each run of - and white space one -.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::Slugify(const char* szText, CChars* pszDest)
{
	CChars				szKept;
	const unsigned char*	sz;
	int					iCode;
	int					iBytes;
	char				c;
	size				i;
	bool				bSeparator;

	szKept.Init();
	sz = (const unsigned char*)szText;
	while (*sz != '\0')
	{
		c = '\0';
		if (*sz < 0x80)
		{
			iBytes = 1;
			if (isalnum(*sz) || (*sz == '_') || (*sz == '-'))
			{
				c = (char)*sz;
			}
			else if (IsMarkdownInlineWhite((char)*sz))
			{
				c = ' ';
			}
		}
		else
		{
			iBytes = ((*sz & 0xE0) == 0xC0) ? 2 : ((*sz & 0xF0) == 0xE0) ? 3 : ((*sz & 0xF8) == 0xF0) ? 4 : 1;
			iCode = (iBytes == 2) && ((sz[1] & 0xC0) == 0x80) ? (((sz[0] & 0x1F) << 6) | (sz[1] & 0x3F)) : -1;
			if (iCode == 0xA0)
			{
				c = ' ';
			}
			else if ((iCode >= 0xC0) && (iCode <= 0xFF))
			{
				c = gszMarkdownLatin1[iCode - 0xC0];
			}
			else if ((iCode == 0xB2) || (iCode == 0xB3))
			{
				c = (char)('2' + iCode - 0xB2);
			}
			else if (iCode == 0xB9)
			{
				c = '1';
			}
			else if (iCode == 0xAA)
			{
				c = 'a';
			}
			else if (iCode == 0xBA)
			{
				c = 'o';
			}
		}
		if (c != '\0')
		{
			szKept.Append(c);
		}
		for (; (iBytes > 0) && (*sz != '\0'); iBytes--)
		{
			sz++;
		}
	}
	szKept.StripWhitespace();
	szKept.LowerCase();

	pszDest->Clear();
	bSeparator = false;
	for (i = 0; i < szKept.Length(); i++)
	{
		c = szKept.GetChar(i);
		if ((c == '-') || (c == ' '))
		{
			if (!bSeparator)
			{
				pszDest->Append('-');
			}
			bSeparator = true;
		}
		else
		{
			pszDest->Append(c);
			bSeparator = false;
		}
	}
	szKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szText with its entities as their characters (a title's, an alt's).
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::DecodeEntities(const char* szText, int iLength, CChars* pszDest)
{
	int		i;
	int		iEntity;
	int		iCode;

	for (i = 0; i < iLength;)
	{
		iEntity = (szText[i] == '&') ? FindMarkdownEntity(&szText[i], iLength - i, &iCode) : 0;
		if (iEntity > 0)
		{
			AppendMarkdownUtf8(pszDest, iCode);
			i += iEntity;
		}
		else
		{
			pszDest->Append(szText[i]);
			i++;
		}
	}
}

