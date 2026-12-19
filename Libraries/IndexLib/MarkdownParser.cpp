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
#include "BaseLib/TextFile.h"
#include "MarkdownSpans.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "MarkdownParser.h"


#define MARKDOWN_TAB_LENGTH			4	//Python-Markdown's tab_length: a list nests, a container's lines are indented, by it.
#define MARKDOWN_SNIPPET_DEPTH		8	//Snippets in snippets, no deeper.


//The tags that start a raw HTML block at the start of a line (Python-Markdown's block level elements).
static const char*	gaszMarkdownBlockTags[] =
{
	"address", "article", "aside", "blockquote", "canvas", "center", "colgroup", "details", "dialog", "div", "dl",
	"fieldset", "figcaption", "figure", "footer", "form", "h1", "h2", "h3", "h4", "h5", "h6", "header", "hgroup", "hr",
	"iframe", "main", "nav", "noscript", "ol", "p", "pre", "script", "section", "style", "summary", "table", "tbody",
	"td", "tfoot", "th", "thead", "tr", "ul", "video", NULL
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownWhite(char c)
{
	return (c == ' ') || (c == '\t') || (c == '\r') || (c == '\n');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownBlankLine(const char* szLine)
{
	for (; *szLine != '\0'; szLine++)
	{
		if (!IsMarkdownWhite(*szLine))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The columns a line's leading white space takes (a tab to the next
// multiple of four) and, in *piBytes, its bytes.
//
//////////////////////////////////////////////////////////////////////////
static int GetMarkdownIndent(const char* szLine, int* piBytes)
{
	int		iColumn;
	int		i;

	iColumn = 0;
	for (i = 0; (szLine[i] == ' ') || (szLine[i] == '\t'); i++)
	{
		iColumn = (szLine[i] == '\t') ? (iColumn / MARKDOWN_TAB_LENGTH + 1) * MARKDOWN_TAB_LENGTH : iColumn + 1;
	}
	if (piBytes)
	{
		*piBytes = i;
	}
	return iColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// The line without up to iColumns columns of its leading white space; a
// tab that crosses the column leaves spaces for what is past it.
//
//////////////////////////////////////////////////////////////////////////
static void DedentMarkdownLine(const char* szLine, int iColumns, CChars* pszDest)
{
	int		iColumn;
	int		iNext;
	int		i;

	iColumn = 0;
	i = 0;
	while ((iColumn < iColumns) && ((szLine[i] == ' ') || (szLine[i] == '\t')))
	{
		iNext = (szLine[i] == '\t') ? (iColumn / MARKDOWN_TAB_LENGTH + 1) * MARKDOWN_TAB_LENGTH : iColumn + 1;
		if (iNext > iColumns)
		{
			pszDest->Append(' ', iNext - iColumns);
		}
		iColumn = iNext;
		i++;
	}
	pszDest->Append(&szLine[i]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SMarkdownLine* AddMarkdownLine(CArrayMarkdownLines* pasDest, const char* szText, int iLength, int iLine)
{
	SMarkdownLine*	psLine;

	psLine = pasDest->Add();
	psLine->szText.Init();
	psLine->szText.AppendSubString(szText, iLength);
	psLine->iLine = iLine;
	return psLine;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillMarkdownLines(CArrayMarkdownLines* pasLines)
{
	size	i;

	for (i = 0; i < pasLines->NumElements(); i++)
	{
		pasLines->Get(i)->szText.Kill();
	}
	pasLines->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where an item's text starts if the line starts a list item (up to three
// spaces, then *, + or - or a number and a full stop, then white space),
// -1 if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
static int FindMarkdownListMarker(const char* szLine, bool* pbOrdered, int* piNumber)
{
	int		i;
	int		iBytes;
	int		iNumber;

	if (GetMarkdownIndent(szLine, &iBytes) > 3)
	{
		return -1;
	}
	i = iBytes;
	if ((szLine[i] == '*') || (szLine[i] == '+') || (szLine[i] == '-'))
	{
		i++;
		*pbOrdered = false;
		*piNumber = 1;
	}
	else if (isdigit((unsigned char)szLine[i]))
	{
		iNumber = 0;
		for (; isdigit((unsigned char)szLine[i]) && (i - iBytes < 9); i++)
		{
			iNumber = iNumber * 10 + (szLine[i] - '0');
		}
		if (szLine[i] != '.')
		{
			return -1;
		}
		i++;
		*pbOrdered = true;
		*piNumber = iNumber;
	}
	else
	{
		return -1;
	}
	if ((szLine[i] != ' ') && (szLine[i] != '\t'))
	{
		return -1;
	}
	for (; (szLine[i] == ' ') || (szLine[i] == '\t'); i++)
	{
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// A heading's level if the line is one, 0 if it isn't; *piText is where
// its text starts.  As Python-Markdown has it, # at the start of a line
// is a heading with or without white space after it ("#includes" is
// one), and seven or more are a level six whose text starts with #.
//
//////////////////////////////////////////////////////////////////////////
static int GetMarkdownHeadingLevel(const char* szLine, int* piText)
{
	int		i;

	for (i = 0; (szLine[i] == '#') && (i < 6); i++)
	{
	}
	*piText = i;
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// A thematic break: up to three spaces, then three or more of one of -, *
// and _ with only spaces between.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownRule(const char* szLine)
{
	int		iBytes;
	int		i;
	int		iCount;
	char	c;

	if (GetMarkdownIndent(szLine, &iBytes) > 3)
	{
		return false;
	}
	c = szLine[iBytes];
	if ((c != '-') && (c != '*') && (c != '_'))
	{
		return false;
	}
	iCount = 0;
	for (i = iBytes; szLine[i] != '\0'; i++)
	{
		if (szLine[i] == c)
		{
			iCount++;
		}
		else if (!IsMarkdownWhite(szLine[i]))
		{
			return false;
		}
	}
	return iCount >= 3;
}


//////////////////////////////////////////////////////////////////////////
//
// A setext heading's underline: = or - only, then spaces.  *piLevel is
// 1 for =, 2 for -.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMarkdownUnderline(const char* szLine, int* piLevel)
{
	int		i;

	if ((szLine[0] != '=') && (szLine[0] != '-'))
	{
		return false;
	}
	for (i = 0; (szLine[i] == '=') || (szLine[i] == '-'); i++)
	{
	}
	if (!IsMarkdownBlankLine(&szLine[i]))
	{
		return false;
	}
	*piLevel = (szLine[0] == '=') ? 1 : 2;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The block tag the line starts with (at its start, < and a block level
// element's name, then white space, > or /), NULL if none.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetMarkdownBlockTag(const char* szLine)
{
	int		i;
	int		iLength;
	char	c;

	if (szLine[0] != '<')
	{
		return NULL;
	}
	for (i = 0; gaszMarkdownBlockTags[i] != NULL; i++)
	{
		iLength = (int)strlen(gaszMarkdownBlockTags[i]);
		if (MemICmp(&szLine[1], gaszMarkdownBlockTags[i], iLength) == 0)
		{
			c = szLine[1 + iLength];
			if ((c == '>') || (c == '/') || (c == '\0') || IsMarkdownWhite(c))
			{
				return gaszMarkdownBlockTags[i];
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many more of szTag the line opens than closes.
//
//////////////////////////////////////////////////////////////////////////
static int CountMarkdownTagDepth(const char* szLine, const char* szTag)
{
	int		iLength;
	int		iDepth;
	char	c;
	int		i;

	iLength = (int)strlen(szTag);
	iDepth = 0;
	for (i = 0; szLine[i] != '\0'; i++)
	{
		if (szLine[i] != '<')
		{
			continue;
		}
		if ((szLine[i + 1] == '/') && (MemICmp(&szLine[i + 2], szTag, iLength) == 0))
		{
			c = szLine[i + 2 + iLength];
			if ((c == '>') || IsMarkdownWhite(c))
			{
				iDepth--;
			}
		}
		else if (MemICmp(&szLine[i + 1], szTag, iLength) == 0)
		{
			c = szLine[i + 1 + iLength];
			if ((c == '>') || (c == '/') || (c == '\0') || IsMarkdownWhite(c))
			{
				iDepth++;
			}
		}
	}
	return iDepth;
}


//////////////////////////////////////////////////////////////////////////
//
// A snippet line, --8<-- "path" (pymdownx.snippets): after its white
// space (*piIndent bytes), an escaping ';' or not, one or more -, 8<, one
// or more -, white space and a quoted path.  False if the line isn't one.
//
//////////////////////////////////////////////////////////////////////////
static bool FindMarkdownSnippet(const char* szLine, int* piIndent, bool* pbEscaped, CChars* pszPath)
{
	int		i;
	int		iStart;
	char	cQuote;

	for (i = 0; (szLine[i] == ' ') || (szLine[i] == '\t'); i++)
	{
	}
	*piIndent = i;
	*pbEscaped = szLine[i] == ';';
	for (; szLine[i] == ';'; i++)
	{
	}
	if (szLine[i] != '-')
	{
		return false;
	}
	for (; szLine[i] == '-'; i++)
	{
	}
	if ((szLine[i] != '8') || (szLine[i + 1] != '<') || (szLine[i + 2] != '-'))
	{
		return false;
	}
	for (i += 2; szLine[i] == '-'; i++)
	{
	}
	if ((szLine[i] != ' ') && (szLine[i] != '\t'))
	{
		return false;
	}
	for (; (szLine[i] == ' ') || (szLine[i] == '\t'); i++)
	{
	}
	cQuote = szLine[i];
	if ((cQuote != '"') && (cQuote != '\''))
	{
		return false;
	}
	iStart = i + 1;
	for (i = iStart; (szLine[i] != '\0') && (szLine[i] != cQuote); i++)
	{
	}
	if ((szLine[i] != cQuote) || (i == iStart) || !IsMarkdownBlankLine(&szLine[i + 1]))
	{
		return false;
	}
	pszPath->Clear();
	pszPath->AppendSubString(&szLine[iStart], i - iStart);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A snippet section's marker in a line, "--8<-- [start:name]" or
// [end:name] anywhere in it (after a comment's //): *pbStart and the
// name.  False if the line has none.
//
//////////////////////////////////////////////////////////////////////////
static bool FindMarkdownSection(const char* szLine, bool* pbStart, CChars* pszName)
{
	const char*	szMarker;
	const char*	sz;
	const char*	szName;

	szMarker = strstr(szLine, "8<-");
	if (szMarker == NULL)
	{
		return false;
	}
	for (sz = szMarker + 2; *sz == '-'; sz++)
	{
	}
	for (; (*sz == ' ') || (*sz == '\t'); sz++)
	{
	}
	if (*sz != '[')
	{
		return false;
	}
	for (sz++; *sz == ' '; sz++)
	{
	}
	if (MemICmp(sz, "start", 5) == 0)
	{
		*pbStart = true;
		sz += 5;
	}
	else if (MemICmp(sz, "end", 3) == 0)
	{
		*pbStart = false;
		sz += 3;
	}
	else
	{
		return false;
	}
	for (; *sz == ' '; sz++)
	{
	}
	if (*sz != ':')
	{
		return false;
	}
	for (sz++; *sz == ' '; sz++)
	{
	}
	szName = sz;
	for (; isalnum((unsigned char)*sz) || (*sz == '-') || (*sz == '_'); sz++)
	{
	}
	if (sz == szName)
	{
		return false;
	}
	pszName->Clear();
	pszName->AppendSubString(szName, (int)(sz - szName));
	for (; *sz == ' '; sz++)
	{
	}
	return *sz == ']';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::Init(CDocsSite* pcSite, CReferenceResolver* pcResolver)
{
	mpcSite = pcSite;
	mpcResolver = pcResolver;
	mcPageSite.Init();
	mpcDocument = NULL;
	mszPage = NULL;
	mszInline = NULL;
	maiInlineStarts.Init();
	maiInlineLines.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::Kill(void)
{
	maiInlineLines.Kill();
	maiInlineStarts.Kill();
	mcPageSite.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The page szText, the file szPage (its links and snippets are found from
// it), into pcDest.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::Parse(const char* szText, const char* szPage, CMarkdownDocument* pcDest)
{
	CArrayMarkdownLines		asRead;
	CArrayMarkdownLines		asLines;
	CMarkdownBlock*			pcRoot;

	pcDest->Clear(szPage);
	mpcDocument = pcDest;
	mszPage = pcDest->GetPage();

	asRead.Init();
	ReadLines(szText, true, &asRead);
	asLines.Init();
	IncludeSnippets(&asRead, &asLines, 0);
	KillMarkdownLines(&asRead);

	pcRoot = pcDest->GetRoot();
	ParseBlocks(&asLines, 0, (int)asLines.NumElements(), pcRoot, false);
	if (pcRoot->NumChildren() > 0)
	{
		pcRoot->miFirstLine = pcRoot->GetChild(0)->miFirstLine;
		pcRoot->miLastLine = pcRoot->GetChild(pcRoot->NumChildren() - 1)->miLastLine;
	}
	KillMarkdownLines(&asLines);
	AssignIds();

	mszInline = NULL;
	mszPage = NULL;
	mpcDocument = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The text's lines without their line ends; a page's (bFrontMatter)
// without its front matter (a first line of ---, to the next --- or ...),
// its lines left empty.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::ReadLines(const char* szText, bool bFrontMatter, CArrayMarkdownLines* pasDest)
{
	const char*		szLine;
	const char*		szEnd;
	int				iLength;
	int				iLine;
	int				iFrontMatter;
	size			i;
	SMarkdownLine*	psLine;

	szLine = szText;
	for (iLine = 0;; iLine++)
	{
		szEnd = strchr(szLine, '\n');
		iLength = szEnd ? (int)(szEnd - szLine) : (int)strlen(szLine);
		if ((iLength > 0) && (szLine[iLength - 1] == '\r'))
		{
			iLength--;
		}
		if ((szEnd != NULL) || (iLength > 0))
		{
			AddMarkdownLine(pasDest, szLine, iLength, iLine);
		}
		if (szEnd == NULL)
		{
			break;
		}
		szLine = szEnd + 1;
	}

	psLine = pasDest->SafeGet(0);
	if (bFrontMatter && psLine && psLine->szText.StartsWith("---") && IsMarkdownBlankLine(psLine->szText.Text(3)))
	{
		iFrontMatter = -1;
		for (i = 1; (i < pasDest->NumElements()) && (iFrontMatter < 0); i++)
		{
			psLine = pasDest->Get(i);
			if ((psLine->szText.StartsWith("---") || psLine->szText.StartsWith("...")) && IsMarkdownBlankLine(psLine->szText.Text(3)))
			{
				iFrontMatter = (int)i;
			}
		}
		for (i = 0; (int)i <= iFrontMatter; i++)
		{
			pasDest->Get(i)->szText.Clear();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lines with each snippet line replaced by the lines it names (each
// after the snippet line's white space, each the snippet line's line),
// as pymdownx.snippets does before the page is read: in fences too.  A
// section marker's line is left out.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::IncludeSnippets(CArrayMarkdownLines* pasSource, CArrayMarkdownLines* pasDest, int iDepth)
{
	size			i;
	SMarkdownLine*	psLine;
	CChars			szPath;
	CChars			szName;
	int				iIndent;
	bool			bEscaped;
	bool			bStart;
	const char*		szText;
	const char*		szSemicolon;
	SMarkdownLine*	psDest;

	szPath.Init();
	szName.Init();
	for (i = 0; i < pasSource->NumElements(); i++)
	{
		psLine = pasSource->Get(i);
		szText = psLine->szText.Text();
		if (FindMarkdownSnippet(szText, &iIndent, &bEscaped, &szPath))
		{
			if (bEscaped)
			{
				psDest = AddMarkdownLine(pasDest, szText, (int)psLine->szText.Length(), psLine->iLine);
				psDest->szText.RemoveCharacter(iIndent);
			}
			else if (!IncludeSnippet(szPath.Text(), szText, iIndent, psLine->iLine, pasDest, iDepth))
			{
				AddMarkdownLine(pasDest, "", 0, psLine->iLine);
			}
		}
		else if (FindMarkdownSection(szText, &bStart, &szName))
		{
			szSemicolon = strstr(szText, ";-");
			if (szSemicolon && (strstr(szText, "8<-") > szSemicolon))
			{
				psDest = AddMarkdownLine(pasDest, szText, (int)psLine->szText.Length(), psLine->iLine);
				psDest->szText.RemoveCharacter((int)(szSemicolon - szText));
			}
		}
		else
		{
			AddMarkdownLine(pasDest, szText, (int)psLine->szText.Length(), psLine->iLine);
		}
	}
	szName.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The lines of the snippet szPath ("file", "file:section" or
// "file:first:last") after szIndent's first iIndent bytes, all at the
// snippet line iLine.  A section is dedented (mkdocs.yml's
// dedent_subsections).  False, and an error, if its file or section isn't
// found.
//
//////////////////////////////////////////////////////////////////////////
bool CMarkdownParser::IncludeSnippet(const char* szPath, const char* szIndent, int iIndent, int iLine, CArrayMarkdownLines* pasDest, int iDepth)
{
	CChars				szFile;
	CChars				szFilePath;
	CChars				szName;
	CTextFile			cFile;
	CArrayMarkdownLines	asFile;
	CArrayMarkdownLines	asPart;
	CArrayMarkdownLines	asIncluded;
	const char*			szAfter;
	SMarkdownLine*		psLine;
	SMarkdownLine*		psDest;
	size				i;
	int					iFirst;
	int					iLast;
	int					iCommon;
	int					iBytes;
	bool				bIn;
	bool				bFound;
	bool				bStart;
	bool				bSection;
	bool				bRange;
	const char*			szFirst;

	if (iDepth >= MARKDOWN_SNIPPET_DEPTH)
	{
		mpcDocument->AddError(iLine, "Snippets nest too deep: ", szPath);
		return false;
	}
	szFile.Init();
	if ((mpcSite == NULL) || !mpcSite->ResolveSnippet(mszPage, szPath, &szFile))
	{
		mpcDocument->AddError(iLine, "Snippet names no file: ", szPath);
		szFile.Kill();
		return false;
	}
	cFile.Init();
	if (!cFile.Read(szFile.Text()))
	{
		mpcDocument->AddError(iLine, "Snippet's file can't be read: ", szPath);
		cFile.Kill();
		szFile.Kill();
		return false;
	}
	asFile.Init();
	ReadLines(cFile.Text(), false, &asFile);
	cFile.Kill();
	szFile.Kill();

	//What follows its path: a section's name or lines.
	szFilePath.Init();
	CDocsSite::GetSnippetPath(szPath, &szFilePath);
	szAfter = &szPath[szFilePath.Length()];
	szFilePath.Kill();
	bSection = (szAfter[0] == ':') && isalpha((unsigned char)szAfter[1]);
	bRange = (szAfter[0] == ':') && !bSection;

	asPart.Init();
	bFound = true;
	szName.Init();
	if (bSection)
	{
		bIn = false;
		bFound = false;
		for (i = 0; i < asFile.NumElements(); i++)
		{
			psLine = asFile.Get(i);
			if (FindMarkdownSection(psLine->szText.Text(), &bStart, &szName))
			{
				if (szName.EqualsIgnoreCase(&szAfter[1]))
				{
					if (bStart)
					{
						bIn = true;
						bFound = true;
					}
					else if (bIn)
					{
						break;
					}
				}
				continue;
			}
			if (bIn)
			{
				AddMarkdownLine(&asPart, psLine->szText.Text(), (int)psLine->szText.Length(), iLine);
			}
		}
	}
	else
	{
		iFirst = 0;
		iLast = (int)asFile.NumElements();
		if (bRange)
		{
			iFirst = atoi(&szAfter[1]) - 1;
			szAfter = strchr(&szAfter[1], ':');
			if (szAfter && isdigit((unsigned char)szAfter[1]))
			{
				iLast = atoi(&szAfter[1]);
			}
			iFirst = (iFirst < 0) ? 0 : iFirst;
			iLast = (iLast > (int)asFile.NumElements()) ? (int)asFile.NumElements() : iLast;
		}
		for (i = iFirst; (int)i < iLast; i++)
		{
			psLine = asFile.Get(i);
			AddMarkdownLine(&asPart, psLine->szText.Text(), (int)psLine->szText.Length(), iLine);
		}
	}
	szName.Kill();
	KillMarkdownLines(&asFile);

	if (!bFound)
	{
		mpcDocument->AddError(iLine, "Snippet names no section of its file: ", szPath);
		KillMarkdownLines(&asPart);
		return false;
	}

	//A section's or lines' common indent taken out (textwrap.dedent): the white space all the lines that aren't blank
	//start with, compared with the first's.
	if (bSection || bRange)
	{
		iCommon = -1;
		szFirst = NULL;
		for (i = 0; i < asPart.NumElements(); i++)
		{
			psLine = asPart.Get(i);
			if (IsMarkdownBlankLine(psLine->szText.Text()))
			{
				continue;
			}
			if (szFirst == NULL)
			{
				szFirst = psLine->szText.Text();
				for (iCommon = 0; (szFirst[iCommon] == ' ') || (szFirst[iCommon] == '\t'); iCommon++)
				{
				}
			}
			for (iBytes = 0; (iBytes < iCommon) && (psLine->szText.GetChar(iBytes) == szFirst[iBytes]); iBytes++)
			{
			}
			iCommon = iBytes;
		}
		for (i = 0; (iCommon > 0) && (i < asPart.NumElements()); i++)
		{
			psLine = asPart.Get(i);
			if (IsMarkdownBlankLine(psLine->szText.Text()))
			{
				psLine->szText.Clear();
			}
			else
			{
				psLine->szText.RemoveFromStart(iCommon);
			}
		}
	}

	asIncluded.Init();
	IncludeSnippets(&asPart, &asIncluded, iDepth + 1);
	KillMarkdownLines(&asPart);
	for (i = 0; i < asIncluded.NumElements(); i++)
	{
		psLine = asIncluded.Get(i);
		psDest = AddMarkdownLine(pasDest, szIndent, iIndent, iLine);
		psDest->szText.Append(psLine->szText);
	}
	KillMarkdownLines(&asIncluded);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The blocks of lines [iStart, iEnd) into pcParent.  In a list item
// (bInList) a list can interrupt a paragraph, as a nested list does.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::ParseBlocks(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent, bool bInList)
{
	int		i;

	i = iStart;
	while (i < iEnd)
	{
		if (IsMarkdownBlankLine(pasLines->Get(i)->szText.Text()))
		{
			i++;
		}
		else
		{
			i = ParseBlock(pasLines, i, iEnd, pcParent, bInList);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The block that starts at line iStart (not blank).  Returns the line
// after it.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseBlock(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent, bool bInList)
{
	const char*		szLine;
	SMarkdownLine*	psLine;
	int				iIndent;
	int				iBytes;
	int				iText;
	int				iLevel;
	int				iNext;
	char			cFence;
	int				iAfter;
	bool			bOrdered;
	int				iNumber;

	psLine = pasLines->Get(iStart);
	szLine = psLine->szText.Text();
	iIndent = GetMarkdownIndent(szLine, &iBytes);

	if ((iIndent <= 3) && (strncmp(&szLine[iBytes], "<!--", 4) == 0))
	{
		iNext = ParseComment(pasLines, iStart, iEnd);
		if (iNext > iStart)
		{
			return iNext;
		}
	}
	if (CMarkdownSpans::FindFence(szLine, (int)psLine->szText.Length(), &cFence, &iAfter) > 0)
	{
		return ParseFence(pasLines, iStart, iEnd, pcParent);
	}
	if (iIndent >= MARKDOWN_TAB_LENGTH)
	{
		return ParseIndentedCode(pasLines, iStart, iEnd, pcParent);
	}
	iLevel = GetMarkdownHeadingLevel(szLine, &iText);
	if (iLevel > 0)
	{
		AddHeading(&szLine[iText], (int)psLine->szText.Length() - iText, iLevel, psLine->iLine, pcParent);
		return iStart + 1;
	}
	if (IsMarkdownRule(szLine))
	{
		pcParent->AddChild(MBK_Rule, psLine->iLine, psLine->iLine);
		return iStart + 1;
	}
	iNext = ParseTable(pasLines, iStart, iEnd, pcParent);
	if (iNext > iStart)
	{
		return iNext;
	}
	if ((strncmp(szLine, "!!!", 3) == 0) || (strncmp(szLine, "???", 3) == 0))
	{
		iNext = ParseContainer(pasLines, iStart, iEnd, pcParent);
		if (iNext > iStart)
		{
			return iNext;
		}
	}
	if (szLine[iBytes] == '>')
	{
		return ParseQuote(pasLines, iStart, iEnd, pcParent);
	}
	if (FindMarkdownListMarker(szLine, &bOrdered, &iNumber) >= 0)
	{
		return ParseList(pasLines, iStart, iEnd, pcParent);
	}
	if (GetMarkdownBlockTag(szLine))
	{
		return ParseHtml(pasLines, iStart, iEnd, pcParent);
	}
	return ParseParagraph(pasLines, iStart, iEnd, pcParent, bInList);
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden comment, <!-- to -->, left out.  Returns iStart if it isn't
// closed (it is then text).
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseComment(CArrayMarkdownLines* pasLines, int iStart, int iEnd)
{
	int				i;
	const char*		szLine;
	const char*		szOpen;

	szLine = pasLines->Get(iStart)->szText.Text();
	szOpen = strstr(szLine, "<!--");
	if (strstr(szOpen + 4, "-->"))
	{
		return iStart + 1;
	}
	for (i = iStart + 1; i < iEnd; i++)
	{
		if (strstr(pasLines->Get(i)->szText.Text(), "-->"))
		{
			return i + 1;
		}
	}
	return iStart;
}


//////////////////////////////////////////////////////////////////////////
//
// A fenced code block (superfences: indented as much as it likes, its
// lines without that indent), to its closing fence or the end.  The info
// string is a language ("asm") or attributes ("{.cpp .no-check}").
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseFence(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent)
{
	SMarkdownLine*		psLine;
	SMarkdownFence		sFence;
	EMarkdownFenceLine	eFenceLine;
	CMarkdownBlock*		pcCode;
	CArrayChars			aszWords;
	CChars				szInfo;
	CChars*				pszLine;
	const char*			szWord;
	int					iAfter;
	int					iIndent;
	int					i;
	size				j;

	psLine = pasLines->Get(iStart);
	iIndent = GetMarkdownIndent(psLine->szText.Text(), NULL);
	sFence.Init();
	CMarkdownSpans::StepFence(&sFence, psLine->szText.Text(), (int)psLine->szText.Length(), &iAfter);
	pcCode = pcParent->AddChild(MBK_Code, psLine->iLine, psLine->iLine);

	szInfo.Init(psLine->szText.Text(iAfter));
	szInfo.StripWhitespace();
	szInfo.Replace('{', ' ');
	szInfo.Replace('}', ' ');
	aszWords.Init();
	aszWords.Split(szInfo.Text(), ' ');
	for (j = 0; j < aszWords.NumElements(); j++)
	{
		szWord = aszWords.GetText(j);
		if (StringCompare(szWord, ".no-check") == 0)
		{
			pcCode->mbNoCheck = true;
		}
		else if (pcCode->mszLanguage.Empty() && (szWord[0] != '\0') && (szWord[0] != '#') && (strchr(szWord, '=') == NULL))
		{
			pcCode->mszLanguage.Set((szWord[0] == '.') ? &szWord[1] : szWord);
		}
	}
	aszWords.Kill();
	szInfo.Kill();

	for (i = iStart + 1; i < iEnd; i++)
	{
		psLine = pasLines->Get(i);
		pcCode->miLastLine = psLine->iLine;
		eFenceLine = CMarkdownSpans::StepFence(&sFence, psLine->szText.Text(), (int)psLine->szText.Length(), &iAfter);
		if (eFenceLine == MFL_Closes)
		{
			ReadFlowchart(pcCode);
			return i + 1;
		}
		pszLine = pcCode->maszLines.Add();
		DedentMarkdownLine(psLine->szText.Text(), iIndent, pszLine);
	}
	ReadFlowchart(pcCode);
	return iEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// A mermaid code block's flowchart or class diagram, read from its
// lines; neither if they aren't one CMermaidFlowchart or
// CMermaidClassDiagram reads, and the block stays source.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::ReadFlowchart(CMarkdownBlock* pcCode)
{
	CMermaidFlowchart*		pcFlowchart;
	CMermaidClassDiagram*	pcClassDiagram;

	if (!pcCode->mszLanguage.Equals("mermaid"))
	{
		return;
	}
	if (CMermaidClassDiagram::IsClassDiagram(&pcCode->maszLines))
	{
		pcClassDiagram = NewMalloc<CMermaidClassDiagram>();
		pcClassDiagram->Init();
		if (pcClassDiagram->Read(&pcCode->maszLines))
		{
			pcCode->mpcClassDiagram = pcClassDiagram;
		}
		else
		{
			SafeKill(pcClassDiagram);
		}
		return;
	}
	pcFlowchart = NewMalloc<CMermaidFlowchart>();
	pcFlowchart->Init();
	if (pcFlowchart->Read(&pcCode->maszLines))
	{
		pcCode->mpcFlowchart = pcFlowchart;
	}
	else
	{
		SafeKill(pcFlowchart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lines indented four or more, and the blank lines between them: a code
// block without a language.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseIndentedCode(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent)
{
	int				i;
	int				iLast;
	CMarkdownBlock*	pcCode;
	SMarkdownLine*	psLine;
	CChars*			pszLine;

	iLast = iStart;
	for (i = iStart; i < iEnd; i++)
	{
		psLine = pasLines->Get(i);
		if (!IsMarkdownBlankLine(psLine->szText.Text()))
		{
			if (GetMarkdownIndent(psLine->szText.Text(), NULL) < MARKDOWN_TAB_LENGTH)
			{
				break;
			}
			iLast = i;
		}
	}
	pcCode = pcParent->AddChild(MBK_Code, pasLines->Get(iStart)->iLine, pasLines->Get(iLast)->iLine);
	for (i = iStart; i <= iLast; i++)
	{
		pszLine = pcCode->maszLines.Add();
		DedentMarkdownLine(pasLines->Get(i)->szText.Text(), MARKDOWN_TAB_LENGTH, pszLine);
	}
	return iLast + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A heading's text: without the #s at its end (as Python-Markdown takes
// them off) and with an attribute list at its end, {#id}, taken as its
// anchor.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::AddHeading(const char* szText, int iLength, int iLevel, int iLine, CMarkdownBlock* pcParent)
{
	CMarkdownBlock*	pcHeading;
	CChars			szHeading;

	szHeading.Init();
	szHeading.AppendSubString(szText, iLength);
	szHeading.StripWhitespace();
	while (szHeading.EndsWith('#'))
	{
		szHeading.RemoveFromEnd(1);
	}
	szHeading.StripWhitespace();

	pcHeading = pcParent->AddChild(MBK_Heading, iLine, iLine);
	pcHeading->miLevel = iLevel;
	StripAttributes(&szHeading, &pcHeading->mszId);
	while (szHeading.EndsWith('#'))
	{
		szHeading.RemoveFromEnd(1);
	}
	szHeading.StripWhitespace();

	SetInline(szHeading.Text(), iLine);
	ParseRuns(pcHeading, 0, (int)szHeading.Length());
	szHeading.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An attribute list at the end of a heading's or a table cell's text
// (attr_list: white space, {, the attributes, }), taken off; its #id
// into pszId.  attr_list takes any words, so a cell ending "{C + O2}"
// loses them, as on the website.  Not one in a code span.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::StripAttributes(CChars* pszText, CChars* pszId)
{
	const char*		sz;
	int				iLength;
	int				iFrom;
	int				i;
	int				j;
	CArrayChars		aszAttributes;
	CChars			szAttributes;
	size			k;
	const char*		szAttribute;

	pszText->StripWhitespace();
	sz = pszText->Text();
	iLength = (int)pszText->Length();
	if ((iLength < 3) || (sz[iLength - 1] != '}'))
	{
		return;
	}
	iFrom = (int)pszText->FindFromEnd('`');
	iFrom = (iFrom < 0) ? 0 : iFrom;
	for (i = iFrom; i + 1 < iLength - 1; i++)
	{
		if ((sz[i] != ' ') || (sz[i + 1] != '{'))
		{
			continue;
		}
		j = i + 2;
		if (sz[j] == ':')
		{
			j++;
		}
		for (; sz[j] == ' '; j++)
		{
		}
		if (j >= iLength - 1)
		{
			continue;
		}
		szAttributes.Init();
		szAttributes.AppendSubString(&sz[j], iLength - 1 - j);
		aszAttributes.Init();
		aszAttributes.Split(szAttributes.Text(), ' ');
		for (k = 0; k < aszAttributes.NumElements(); k++)
		{
			szAttribute = aszAttributes.GetText(k);
			if ((szAttribute[0] == '#') && (szAttribute[1] != '\0'))
			{
				pszId->Set(&szAttribute[1]);
			}
		}
		aszAttributes.Kill();
		szAttributes.Kill();
		pszText->SetLength(i);
		pszText->StripWhitespace();
		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pipe table, if the block starts with one (Python-Markdown's tables:
// a heading row with a pipe, a separator row of |, :, - and spaces with
// as many cells, then rows to a blank line).  Returns iStart if it
// doesn't.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseTable(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent)
{
	CChars			szHeader;
	CChars			szRow;
	CArrayChars		aszHeader;
	CArrayChars		aszCells;
	CMarkdownBlock*	pcTable;
	CMarkdownBlock*	pcRow;
	CMarkdownBlock*	pcCell;
	SMarkdownLine*	psLine;
	bool			bBorder;
	bool			bTable;
	size			uiColumns;
	size			i;
	size			j;
	int				iLine;
	int				iRow;
	CChars*			pszCell;
	CChars			szId;

	if ((iStart + 1 >= iEnd) || !pasLines->Get(iStart)->szText.Contains('|'))
	{
		return iStart;
	}
	szHeader.Init(pasLines->Get(iStart)->szText);
	szHeader.StripWhitespace();
	bBorder = szHeader.StartsWith('|') || (szHeader.EndsWith('|') && !szHeader.EndsWith("\\|"));
	aszHeader.Init();
	SplitTableRow(szHeader.Text(), bBorder, &aszHeader);
	uiColumns = aszHeader.NumElements();
	bTable = (uiColumns > 1) || ((uiColumns == 1) && bBorder);

	aszCells.Init();
	szRow.Init();
	szId.Init();
	if (bTable)
	{
		szRow.Set(pasLines->Get(iStart + 1)->szText);
		szRow.StripWhitespace();
		SplitTableRow(szRow.Text(), bBorder, &aszCells);
		bTable = (aszCells.NumElements() == uiColumns) && szRow.Contains('-');
		for (i = 0; bTable && (i < szRow.Length()); i++)
		{
			bTable = strchr("|:- ", szRow.GetChar(i)) != NULL;
		}
	}
	if (!bTable)
	{
		szId.Kill();
		szRow.Kill();
		aszCells.Kill();
		aszHeader.Kill();
		szHeader.Kill();
		return iStart;
	}

	iLine = pasLines->Get(iStart)->iLine;
	pcTable = pcParent->AddChild(MBK_Table, iLine, pasLines->Get(iStart + 1)->iLine);
	for (iRow = iStart; iRow < iEnd; iRow++)
	{
		if (iRow == iStart + 1)
		{
			continue;
		}
		psLine = pasLines->Get(iRow);
		if (IsMarkdownBlankLine(psLine->szText.Text()))
		{
			break;
		}
		aszCells.ReInit();
		szRow.Set(psLine->szText);
		szRow.StripWhitespace();
		SplitTableRow(szRow.Text(), bBorder, &aszCells);
		pcRow = pcTable->AddChild(MBK_TableRow, psLine->iLine, psLine->iLine);
		pcRow->mbHeader = iRow == iStart;
		for (j = 0; j < uiColumns; j++)
		{
			pcCell = pcRow->AddChild(MBK_TableCell, psLine->iLine, psLine->iLine);
			pcCell->mbHeader = pcRow->mbHeader;
			if (j < aszCells.NumElements())
			{
				pszCell = aszCells.Get(j);
				szId.Clear();
				StripAttributes(pszCell, &szId);
				SetInline(pszCell->Text(), psLine->iLine);
				ParseRuns(pcCell, 0, (int)pszCell->Length());
			}
		}
		pcTable->miLastLine = psLine->iLine;
	}
	szId.Kill();
	szRow.Kill();
	aszCells.Kill();
	aszHeader.Kill();
	szHeader.Kill();
	return iRow;
}


//////////////////////////////////////////////////////////////////////////
//
// A table row's cells, as Python-Markdown's tables splits it: at pipes
// not escaped (\|) and not in a code span; with a border, without the
// pipes at its ends.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::SplitTableRow(const char* szRow, bool bBorder, CArrayChars* paszDest)
{
	int		iLength;
	int		iStart;
	int		iEnd;
	int		i;
	int		iRun;
	int		iClose;

	iLength = (int)strlen(szRow);
	iStart = 0;
	iEnd = iLength;
	if (bBorder)
	{
		if ((iEnd > 0) && (szRow[0] == '|'))
		{
			iStart = 1;
		}
		if ((iEnd > iStart) && (szRow[iEnd - 1] == '|') && ((iEnd < 2) || (szRow[iEnd - 2] != '\\')))
		{
			iEnd--;
		}
	}
	i = iStart;
	while (i < iEnd)
	{
		if ((szRow[i] == '\\') && (i + 1 < iEnd))
		{
			i += 2;
		}
		else if (szRow[i] == '`')
		{
			for (iRun = 0; (i + iRun < iEnd) && (szRow[i + iRun] == '`'); iRun++)
			{
			}
			iClose = CMarkdownSpans::FindSpanClose(szRow, iEnd, i + iRun, iRun);
			i = (iClose >= 0) ? iClose + iRun : i + iRun;
		}
		else if (szRow[i] == '|')
		{
			paszDest->Add(szRow, iStart, i);
			i++;
			iStart = i;
		}
		else
		{
			i++;
		}
	}
	paszDest->Add(szRow, iStart, iEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// An admonition, !!! type "title", or a collapsible, ??? type "title"
// (closed) or ???+ (open): its blocks are the lines indented under it.
// Without a title its type, capitalised, is its title.  Returns iStart if
// the line isn't one.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseContainer(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent)
{
	SMarkdownLine*		psLine;
	const char*			szLine;
	const char*			szTitle;
	const char*			szQuote;
	CMarkdownBlock*		pcBlock;
	CArrayMarkdownLines	asContent;
	int					i;
	int					iType;
	int					iTypeEnd;
	int					iNext;
	int					iLastLine;
	bool				bDetails;
	bool				bOpen;

	psLine = pasLines->Get(iStart);
	szLine = psLine->szText.Text();
	bDetails = szLine[0] == '?';
	bOpen = bDetails && (szLine[3] == '+');
	i = bOpen ? 4 : 3;
	if (szLine[i] == ' ')
	{
		i++;
	}
	iType = i;
	for (; isalnum((unsigned char)szLine[i]) || (szLine[i] == '_') || (szLine[i] == '-'); i++)
	{
	}
	iTypeEnd = i;
	if (iTypeEnd == iType)
	{
		return iStart;
	}
	//More classes, then a title in quotes.
	for (; isalnum((unsigned char)szLine[i]) || (szLine[i] == '_') || (szLine[i] == '-') || (szLine[i] == ' '); i++)
	{
	}
	szTitle = NULL;
	szQuote = NULL;
	if (szLine[i] == '"')
	{
		szTitle = &szLine[i + 1];
		szQuote = strrchr(szTitle, '"');
		if ((szQuote == NULL) || !IsMarkdownBlankLine(szQuote + 1))
		{
			return iStart;
		}
	}
	else if (!IsMarkdownBlankLine(&szLine[i]))
	{
		return iStart;
	}

	pcBlock = pcParent->AddChild(bDetails ? MBK_Collapsible : MBK_Admonition, psLine->iLine, psLine->iLine);
	pcBlock->mbOpen = bOpen;
	pcBlock->mszType.AppendSubString(&szLine[iType], iTypeEnd - iType);
	if (szTitle)
	{
		DecodeEntities(szTitle, (int)(szQuote - szTitle), &pcBlock->mszTitle);
	}
	else
	{
		pcBlock->mszTitle.Set(pcBlock->mszType);
		pcBlock->mszTitle.LowerCase();
		pcBlock->mszTitle.SetChar(0, (char)toupper((unsigned char)pcBlock->mszTitle.GetChar(0)));
	}

	asContent.Init();
	iLastLine = -1;
	iNext = GatherIndented(pasLines, iStart + 1, iEnd, false, &asContent, &iLastLine);
	if (iLastLine > pcBlock->miLastLine)
	{
		pcBlock->miLastLine = iLastLine;
	}
	ParseBlocks(&asContent, 0, (int)asContent.NumElements(), pcBlock, false);
	KillMarkdownLines(&asContent);
	return iNext;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines from iStart that are a container's (an admonition's, a list
// item's): indented four or more, without that indent, and the blank
// lines between them; a fence opened in them runs to its close whatever
// its lines' indent.  A list item also takes the lines that carry on its
// text (lazily, not indented).  *piLastLine is the page's line of the
// last that isn't blank.  Returns the line after them.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::GatherIndented(CArrayMarkdownLines* pasLines, int iStart, int iEnd, bool bListItem, CArrayMarkdownLines* pasDest, int* piLastLine)
{
	SMarkdownFence	sFence;
	SMarkdownLine*	psLine;
	SMarkdownLine*	psDest;
	const char*		szLine;
	int				i;
	int				k;
	int				iBytes;
	int				iAfter;
	bool			bBlank;
	bool			bOrdered;
	int				iNumber;

	sFence.Init();
	bBlank = false;
	i = iStart;
	while (i < iEnd)
	{
		psLine = pasLines->Get(i);
		szLine = psLine->szText.Text();
		if (sFence.iFence > 0)
		{
			psDest = AddMarkdownLine(pasDest, "", 0, psLine->iLine);
			DedentMarkdownLine(szLine, MARKDOWN_TAB_LENGTH, &psDest->szText);
			CMarkdownSpans::StepFence(&sFence, psDest->szText.Text(), (int)psDest->szText.Length(), &iAfter);
			*piLastLine = psLine->iLine;
			i++;
			continue;
		}
		if (IsMarkdownBlankLine(szLine))
		{
			for (k = i + 1; (k < iEnd) && IsMarkdownBlankLine(pasLines->Get(k)->szText.Text()); k++)
			{
			}
			if ((k >= iEnd) || (GetMarkdownIndent(pasLines->Get(k)->szText.Text(), NULL) < MARKDOWN_TAB_LENGTH))
			{
				break;
			}
			for (; i < k; i++)
			{
				AddMarkdownLine(pasDest, "", 0, pasLines->Get(i)->iLine);
			}
			bBlank = true;
			continue;
		}
		if (GetMarkdownIndent(szLine, &iBytes) >= MARKDOWN_TAB_LENGTH)
		{
			psDest = AddMarkdownLine(pasDest, "", 0, psLine->iLine);
			DedentMarkdownLine(szLine, MARKDOWN_TAB_LENGTH, &psDest->szText);
			CMarkdownSpans::StepFence(&sFence, psDest->szText.Text(), (int)psDest->szText.Length(), &iAfter);
			*piLastLine = psLine->iLine;
			bBlank = false;
			i++;
			continue;
		}
		if (!bListItem || bBlank || (FindMarkdownListMarker(szLine, &bOrdered, &iNumber) >= 0) || Interrupts(szLine, true))
		{
			break;
		}
		AddMarkdownLine(pasDest, szLine, (int)psLine->szText.Length(), psLine->iLine);
		*piLastLine = psLine->iLine;
		i++;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the line starts a block that ends a paragraph before it: a
// heading, a fence, a rule, a quote, an admonition or a collapsible, a
// hidden comment or a block of HTML; in a list item, a list item.
//
//////////////////////////////////////////////////////////////////////////
bool CMarkdownParser::Interrupts(const char* szLine, bool bInList)
{
	int		iText;
	int		iBytes;
	char	cFence;
	int		iAfter;
	bool	bOrdered;
	int		iNumber;

	if (GetMarkdownHeadingLevel(szLine, &iText) > 0)
	{
		return true;
	}
	if (CMarkdownSpans::FindFence(szLine, (int)strlen(szLine), &cFence, &iAfter) > 0)
	{
		return true;
	}
	if (IsMarkdownRule(szLine))
	{
		return true;
	}
	if ((GetMarkdownIndent(szLine, &iBytes) <= 3) && (szLine[iBytes] == '>'))
	{
		return true;
	}
	if (((strncmp(szLine, "!!!", 3) == 0) || (strncmp(szLine, "???", 3) == 0)) && (isalnum((unsigned char)szLine[3]) || (szLine[3] == ' ') || (szLine[3] == '+')))
	{
		return true;
	}
	if ((strncmp(szLine, "<!--", 4) == 0) || GetMarkdownBlockTag(szLine))
	{
		return true;
	}
	return bInList && (FindMarkdownListMarker(szLine, &bOrdered, &iNumber) >= 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A block quote: lines starting > (without it and a space after it), and
// the lines after them to a blank line (Python-Markdown takes the rest of
// the block, whatever starts them).
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseQuote(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent)
{
	CArrayMarkdownLines	asContent;
	CMarkdownBlock*		pcQuote;
	SMarkdownLine*		psLine;
	const char*			szLine;
	int					i;
	int					iBytes;

	asContent.Init();
	pcQuote = pcParent->AddChild(MBK_Quote, pasLines->Get(iStart)->iLine, pasLines->Get(iStart)->iLine);
	for (i = iStart; i < iEnd; i++)
	{
		psLine = pasLines->Get(i);
		szLine = psLine->szText.Text();
		if (IsMarkdownBlankLine(szLine))
		{
			break;
		}
		if ((GetMarkdownIndent(szLine, &iBytes) <= 3) && (szLine[iBytes] == '>'))
		{
			iBytes++;
			if (szLine[iBytes] == ' ')
			{
				iBytes++;
			}
		}
		else
		{
			iBytes = 0;
		}
		AddMarkdownLine(&asContent, &szLine[iBytes], (int)psLine->szText.Length() - iBytes, psLine->iLine);
		pcQuote->miLastLine = psLine->iLine;
	}
	ParseBlocks(&asContent, 0, (int)asContent.NumElements(), pcQuote, false);
	KillMarkdownLines(&asContent);
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// A list: its items, each its marker's line and the lines indented four
// under it, to a line that isn't another item.  As Python-Markdown has
// it, an item marked two spaces in is the list's, not a nested one's, and
// a list after a blank line goes on with the one before, of either kind.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseList(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent)
{
	CArrayMarkdownLines	asContent;
	CMarkdownBlock*		pcList;
	CMarkdownBlock*		pcItem;
	SMarkdownLine*		psLine;
	const char*			szLine;
	int					i;
	int					k;
	int					iText;
	int					iLastLine;
	bool				bOrdered;
	int					iNumber;

	psLine = pasLines->Get(iStart);
	FindMarkdownListMarker(psLine->szText.Text(), &bOrdered, &iNumber);
	pcList = pcParent->AddChild(bOrdered ? MBK_OrderedList : MBK_BulletList, psLine->iLine, psLine->iLine);
	pcList->miStart = iNumber;

	i = iStart;
	for (;;)
	{
		psLine = pasLines->Get(i);
		szLine = psLine->szText.Text();
		iText = FindMarkdownListMarker(szLine, &bOrdered, &iNumber);

		asContent.Init();
		AddMarkdownLine(&asContent, &szLine[iText], (int)psLine->szText.Length() - iText, psLine->iLine);
		iLastLine = psLine->iLine;
		i = GatherIndented(pasLines, i + 1, iEnd, true, &asContent, &iLastLine);
		pcItem = pcList->AddChild(MBK_ListItem, psLine->iLine, iLastLine);
		ParseBlocks(&asContent, 0, (int)asContent.NumElements(), pcItem, true);
		KillMarkdownLines(&asContent);
		pcList->miLastLine = iLastLine;

		for (k = i; (k < iEnd) && IsMarkdownBlankLine(pasLines->Get(k)->szText.Text()); k++)
		{
		}
		if ((k >= iEnd) || (FindMarkdownListMarker(pasLines->Get(k)->szText.Text(), &bOrdered, &iNumber) < 0) || IsMarkdownRule(pasLines->Get(k)->szText.Text()))
		{
			return i;
		}
		i = k;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Raw HTML from a block level tag at the start of a line to the line that
// closes it (or a blank line): a <table> (in a <div> or not) as a table,
// anything else as its source.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseHtml(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent)
{
	const char*		szTag;
	int				iDepth;
	int				i;
	int				iLast;
	bool			bTable;
	CMarkdownBlock*	pcBlock;
	SMarkdownLine*	psLine;
	CChars			szText;

	szTag = GetMarkdownBlockTag(pasLines->Get(iStart)->szText.Text());
	iDepth = 0;
	iLast = -1;
	bTable = false;
	for (i = iStart; (i < iEnd) && (iLast < 0); i++)
	{
		psLine = pasLines->Get(i);
		iDepth += CountMarkdownTagDepth(psLine->szText.Text(), szTag);
		bTable |= strstr(psLine->szText.Text(), "<table") != NULL;
		if (iDepth <= 0)
		{
			iLast = i;
		}
	}
	if (iLast < 0)
	{
		for (iLast = iStart; (iLast + 1 < iEnd) && !IsMarkdownBlankLine(pasLines->Get(iLast + 1)->szText.Text()); iLast++)
		{
		}
	}

	pcBlock = pcParent->AddChild(bTable ? MBK_HtmlTable : MBK_Html, pasLines->Get(iStart)->iLine, pasLines->Get(iLast)->iLine);
	if (bTable)
	{
		szText.Init();
		SetInline(pasLines, iStart, iLast + 1, &szText);
		ParseHtmlTable(pcBlock);
		szText.Kill();
	}
	else
	{
		for (i = iStart; i <= iLast; i++)
		{
			pcBlock->maszLines.Add(pasLines->Get(i)->szText.Text());
		}
	}
	return iLast + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A paragraph: lines to a blank one or a line that starts another block.
// A line under it of = or - makes its last line a heading; a paragraph
// that is only an image is an image.
//
//////////////////////////////////////////////////////////////////////////
int CMarkdownParser::ParseParagraph(CArrayMarkdownLines* pasLines, int iStart, int iEnd, CMarkdownBlock* pcParent, bool bInList)
{
	int				i;
	int				iLevel;
	int				iLast;
	bool			bComment;
	const char*		szLine;
	const char*		szOpen;
	CMarkdownBlock*	pcParagraph;
	CMarkdownBlock*	pcImage;
	CChars			szText;
	SMarkdownRun*	psRun;
	SMarkdownLinkTarget*	psLink;

	bComment = false;
	iLevel = 0;
	for (i = iStart; i < iEnd; i++)
	{
		szLine = pasLines->Get(i)->szText.Text();
		if (IsMarkdownBlankLine(szLine))
		{
			break;
		}
		if ((i > iStart) && !bComment)
		{
			if (IsMarkdownUnderline(szLine, &iLevel))
			{
				break;
			}
			if (Interrupts(szLine, bInList))
			{
				break;
			}
		}
		//A comment that crosses lines: what it hides doesn't end the paragraph.
		szOpen = szLine;
		for (;;)
		{
			szOpen = strstr(szOpen, bComment ? "-->" : "<!--");
			if (szOpen == NULL)
			{
				break;
			}
			szOpen += bComment ? 3 : 4;
			bComment = !bComment;
		}
	}
	iLast = i - 1;

	if (iLevel > 0)
	{
		if (iLast > iStart)
		{
			ParseParagraph(pasLines, iStart, iLast, pcParent, bInList);
		}
		szText.Init(pasLines->Get(iLast)->szText);
		AddHeading(szText.Text(), (int)szText.Length(), iLevel, pasLines->Get(iLast)->iLine, pcParent);
		pcParent->GetChild(pcParent->NumChildren() - 1)->miLastLine = pasLines->Get(iLast + 1)->iLine;
		szText.Kill();
		return iLast + 2;
	}

	pcParagraph = pcParent->AddChild(MBK_Paragraph, pasLines->Get(iStart)->iLine, pasLines->Get(iLast)->iLine);
	szText.Init();
	SetInline(pasLines, iStart, iLast + 1, &szText);
	ParseRuns(pcParagraph, 0, (int)szText.Length());
	szText.Kill();

	//Only an image: the image.
	if (pcParagraph->NumRuns() == 1)
	{
		psRun = pcParagraph->GetRun(0);
		psLink = (psRun->iLink >= 0) ? mpcDocument->GetLink(psRun->iLink) : NULL;
		if (psLink && (psLink->eKind == MLK_Image))
		{
			pcParagraph->meKind = MBK_Image;
			pcImage = pcParagraph;
			pcImage->mszAlt.Set(psRun->szText);
			pcImage->mszPath.Set(psLink->szTarget);
			pcImage->mszFile.Set(psLink->szFile);
			psRun->szText.Kill();
			pcImage->masRuns.Kill();
			pcImage->masRuns.Init();
		}
	}
	return iLast + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The page's heading anchors: an {#id} is kept, the others are their
// text slugified, made unique among all of them with _1, _2... (toc).
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::AssignIds(void)
{
	CArrayChars		aszIds;

	aszIds.Init();
	CollectIds(mpcDocument->GetRoot(), &aszIds, true);
	CollectIds(mpcDocument->GetRoot(), &aszIds, false);
	aszIds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The headings' {#id}s into paszIds (bExplicit), or the others' anchors
// made, in the page's order.
//
//////////////////////////////////////////////////////////////////////////
void CMarkdownParser::CollectIds(CMarkdownBlock* pcBlock, CArrayChars* paszIds, bool bExplicit)
{
	size	i;
	CChars	szText;
	CChars	szId;
	size	uiUnderscore;
	int		iCount;

	if (pcBlock->meKind == MBK_Heading)
	{
		if (bExplicit)
		{
			if (!pcBlock->mszId.Empty())
			{
				paszIds->Add(pcBlock->mszId.Text());
			}
		}
		else if (pcBlock->mszId.Empty())
		{
			szText.Init();
			pcBlock->GetText(&szText);
			szId.Init();
			Slugify(szText.Text(), &szId);
			while (szId.Empty() || paszIds->Contains(szId.Text()))
			{
				uiUnderscore = szId.FindFromEnd('_');
				if ((uiUnderscore != ARRAY_ELEMENT_NOT_FOUND) && (uiUnderscore + 1 < szId.Length()) && (strspn(szId.Text(uiUnderscore + 1), "0123456789") == szId.Length() - uiUnderscore - 1))
				{
					iCount = atoi(szId.Text(uiUnderscore + 1));
					szId.SetLength(uiUnderscore + 1);
					szId.Append(iCount + 1);
				}
				else
				{
					szId.Append("_1");
				}
			}
			paszIds->Add(szId.Text());
			pcBlock->mszId.Set(szId);
			szId.Kill();
			szText.Kill();
		}
	}
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		CollectIds(pcBlock->GetChild(i), paszIds, bExplicit);
	}
}

