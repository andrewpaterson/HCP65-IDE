/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CPPHighlighter.h"
#include "BaseLib/MarkupTag.h"
#include "IDEText.h"


//////////////////////////////////////////////////////////////////////////
//
// A C++ identifier: a letter or underscore then letters, digits and
// underscores.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEIdentifier(const char* szName)
{
	size	i;
	char	c;

	if ((szName == NULL) || (szName[0] == '\0'))
	{
		return false;
	}
	for (i = 0; szName[i] != '\0'; i++)
	{
		c = szName[i];
		if (!(IsAsciiNameStart(c) || ((i > 0) && (c >= '0') && (c <= '9'))))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line after the one uiAt is on (the text's end if it
// is the last).
//
//////////////////////////////////////////////////////////////////////////
size FindIDENextLine(const char* szText, size uiAt)
{
	uiAt = FindIDELineEnd(szText, uiAt);
	return (szText[uiAt] == '\n') ? uiAt + 1 : uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a line and column (from 0) are in szText, from uiFrom, the start
// of line iFromLine: the end of the line if it is shorter than the
// column, the end of the text if it has fewer lines.  *puiLineStart, if
// given, where its line starts.
//
//////////////////////////////////////////////////////////////////////////
static size FindIDETextOffsetFrom(const char* szText, size uiFrom, int32 iFromLine, int32 iLine, int32 iColumn, size* puiLineStart)
{
	const char*	szNewLine;
	size		uiPosition;
	int32		iAtLine;

	uiPosition = uiFrom;
	for (iAtLine = iFromLine; iAtLine < iLine; iAtLine++)
	{
		szNewLine = strchr(&szText[uiPosition], '\n');
		if (szNewLine == NULL)
		{
			uiPosition += strlen(&szText[uiPosition]);
			if (puiLineStart)
			{
				*puiLineStart = uiPosition;
			}
			return uiPosition;
		}
		uiPosition = (size)(szNewLine - szText) + 1;
	}
	if (puiLineStart)
	{
		*puiLineStart = uiPosition;
	}
	for (; (szText[uiPosition] != '\0') && (szText[uiPosition] != '\n') && (iColumn > 0); uiPosition++, iColumn--)
	{
	}
	return uiPosition;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a line and column (from 0) are in szText: the end of the line if
// it is shorter than the column, the end of the text if it has fewer
// lines (before, FindIDETextPosition, with the text's length, answered
// the same).
//
//////////////////////////////////////////////////////////////////////////
size FindIDETextOffset(const char* szText, int32 iLine, int32 iColumn)
{
	return FindIDETextOffsetFrom(szText, 0, 0, iLine, iColumn, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line and column comes before another (before, 31
// comparisons wrote it out, with <, <=, > and >=).
//
//////////////////////////////////////////////////////////////////////////
bool ComesBeforeIDEPlace(int32 iLine, int32 iColumn, int32 iOtherLine, int32 iOtherColumn)
{
	return (iLine < iOtherLine) || ((iLine == iOtherLine) && (iColumn < iOtherColumn));
}


//////////////////////////////////////////////////////////////////////////
//
// Where a range starts and ends in szText, the text scanned once
// (before, each offset was found from the text's start).
//
//////////////////////////////////////////////////////////////////////////
void FindIDERangeOffsets(const char* szText, SCPPSyntaxRange* psRange, size* puiStart, size* puiEnd)
{
	size	uiLineStart;

	*puiStart = FindIDETextOffsetFrom(szText, 0, 0, psRange->iLine, psRange->iColumn, &uiLineStart);
	if (psRange->iEndLine >= psRange->iLine)
	{
		*puiEnd = FindIDETextOffsetFrom(szText, uiLineStart, psRange->iLine, psRange->iEndLine, psRange->iEndColumn, NULL);
	}
	else
	{
		*puiEnd = FindIDETextOffset(szText, psRange->iEndLine, psRange->iEndColumn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line and column (from 0) of a place in a text.
//
//////////////////////////////////////////////////////////////////////////
void FindIDELineColumn(const char* szText, size uiAt, int32* piLine, int32* piColumn)
{
	size	uiLine;
	size	uiColumn;

	FindLineColumn(szText, uiAt, &uiLine, &uiColumn);
	*piLine = (int32)uiLine;
	*piColumn = (int32)uiColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// The word (letters, digits and underscores) uiPosition is in or at an
// end of.  False if it is at none.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDEWordAt(const char* szText, size uiPosition, size* puiStart, size* puiEnd)
{
	size	uiStart;
	size	uiEnd;
	char	c;

	uiStart = uiPosition;
	while (uiStart > 0)
	{
		c = szText[uiStart - 1];
		if (!IsAsciiNameCharacter(c))
		{
			break;
		}
		uiStart--;
	}
	uiEnd = uiPosition;
	for (;;)
	{
		c = szText[uiEnd];
		if (!IsAsciiNameCharacter(c))
		{
			break;
		}
		uiEnd++;
	}
	*puiStart = uiStart;
	*puiEnd = uiEnd;
	return uiEnd > uiStart;
}


size SkipIDEWhiteSpaceBack(const char* szText, size ui)
{
	while ((ui > 0) && IsWhitespace(szText[ui - 1]))
	{
		ui--;
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space, a tab or a return.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlanksAndReturns(const char* szText, size uiAt)
{
	while (IsLineWhitespace(szText[uiAt]))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space, a tab, a return or a new
// line.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEWhiteSpace(const char* szText, size uiAt)
{
	while (IsWhitespace(szText[uiAt]))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The end of the line uiAt is on: its new line, or the text's end.
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineEnd(const char* szText, size uiAt)
{
	while ((szText[uiAt] != '\0') && (szText[uiAt] != '\n'))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing more is written on c's line: c is its new line, the return
// before that, or the text's end.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDELineEnd(char c) { return (c == '\0') || (c == '\n') || (c == '\r'); }


//////////////////////////////////////////////////////////////////////////
//
// Whether c ends the statement before it: a ; or a block's { or }.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEStatementEdge(char c) { return (c == ';') || (c == '{') || (c == '}'); }


//////////////////////////////////////////////////////////////////////////
//
// Whether c ends a declaration's head: its ;, its body's {, or the text's
// end.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEHeadEnd(char c) { return (c == '\0') || (c == ';') || (c == '{'); }


//////////////////////////////////////////////////////////////////////////
//
// Whether c ends a macro's parameters: their ), or the end of the line or
// the text where it was left out.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEMacroParametersEnd(char c) { return (c == '\0') || (c == ')') || (c == '\n'); }


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space, a tab or a ;: past what
// follows a declaration on its line.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlanksAndSemicolons(const char* szText, size uiAt)
{
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t') || (szText[uiAt] == ';'))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the blank lines that end at uiAt, a line's start or the
// text's end; uiAt if there are none.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlankLinesBefore(const char* szText, size uiAt)
{
	size	uiPrevious;
	size	i;
	bool	bBlank;

	while (uiAt > 0)
	{
		uiPrevious = FindSourceLineStart(szText, uiAt - 1);
		bBlank = true;
		for (i = uiPrevious; i < uiAt; i++)
		{
			bBlank = bBlank && IsWhitespace(szText[i]);
		}
		if (!bBlank)
		{
			break;
		}
		uiAt = uiPrevious;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a directive ends whose first line starts at uiAt: a line ending with a \ goes on to the next.  *puiLine is
// where its last line starts, and *piLine is counted on by how many lines are after its first.
//
//////////////////////////////////////////////////////////////////////////
size FindIDEDirectiveEnd(const char* szText, size uiAt, size* puiLine, int32* piLine)
{
	size	uiEnd;

	uiEnd = FindIDELineEnd(szText, uiAt);
	while ((uiEnd > uiAt) && (szText[uiEnd - 1] == '\\') && (szText[uiEnd] == '\n'))
	{
		uiAt = uiEnd + 1;
		uiEnd = FindIDELineEnd(szText, uiAt);
		(*piLine)++;
	}
	*puiLine = uiAt;
	return uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The end of the name (letters, digits and underscores) from uiAt; uiAt
// if there is none there.
//
//////////////////////////////////////////////////////////////////////////
size FindIDENameEnd(const char* szText, size uiAt)
{
	while (IsAsciiNameCharacter(szText[uiAt]))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the spaces and tabs before uiAt; uiAt if there are none.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlanksBack(const char* szText, size uiAt)
{
	while ((uiAt > 0) && ((szText[uiAt - 1] == ' ') || (szText[uiAt - 1] == '\t')))
	{
		uiAt--;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's head, from uiAt (its class or the end of its name) to its
// brace: whether it has bases (*pbBases: a ':' that isn't half of a
// '::'), and where the last of its code before the brace ends
// (*puiLast), so a base added there goes after its last base and before
// a comment after it.  What is in a comment or a literal is stepped
// over.  False if a ';' or the text's end comes before a brace.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDEClassHead(const char* szText, size uiAt, bool* pbBases, size* puiLast)
{
	size	uiLength;
	size	i;
	char	c;

	uiLength = uiAt + strlen(&szText[uiAt]);
	*pbBases = false;
	*puiLast = uiAt;
	for (i = uiAt; i < uiLength;)
	{
		if (SkipSourceNonCode(szText, uiLength, &i) == SOURCE_SKIPPED_NOTHING)
		{
			c = szText[i];
			if ((c == '{') || (c == ';'))
			{
				return c == '{';
			}
			if ((c == ':') && (szText[i + 1] == ':'))
			{
				i++;
			}
			else
			{
				*pbBases = *pbBases || (c == ':');
			}
			i++;
			*puiLast = IsWhitespace(c) ? *puiLast : i;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is written is more than one thing: it has an operator
// outside any brackets ("iA + 1", "-iA", "a ? b : c"; not "pc->mi",
// "Get(1, 2)", "asz[i]"), or is a cast ("(CTank*)pcTank") or two words
// ("new CTank", "sizeof iA").
//
//////////////////////////////////////////////////////////////////////////
bool IsIDECompoundText(const char* szText)
{
	size	i;
	size	uiLength;
	size	uiNext;
	size	uiAfter;
	size	uiFirst;
	int		iDepth;
	bool	bFirst;
	char	c;

	iDepth = 0;
	uiLength = strlen(szText);
	uiFirst = strspn(szText, " \t\r\n");
	bFirst = (szText[uiFirst] == '(');
	for (i = 0; szText[i] != '\0'; i++)
	{
		c = szText[i];
		uiNext = i;
		if (SkipSourceNonCode(szText, uiLength, &uiNext) != SOURCE_SKIPPED_NOTHING)
		{
			i = uiNext - 1;
		}
		else if ((c == '(') || (c == '['))
		{
			iDepth++;
		}
		else if ((c == ')') || (c == ']'))
		{
			iDepth--;
			if (bFirst && (iDepth == 0))
			{
				//What it starts with in brackets, straight before something else.
				bFirst = false;
				uiAfter = i + 1 + strspn(&szText[i + 1], " \t\r\n");
				if (IsAsciiNameCharacter(szText[uiAfter]) || (szText[uiAfter] == '(') || (szText[uiAfter] == '"') || (szText[uiAfter] == '\''))
				{
					return true;
				}
			}
		}
		else if ((iDepth == 0) && (c == ' ') && (i > 0) && IsAsciiNameCharacter(szText[i - 1]) && IsAsciiNameCharacter(szText[i + 1]))
		{
			return true;
		}
		else if ((c == '-') && (szText[i + 1] == '>'))
		{
			i++;
		}
		else if ((c == ':') && (szText[i + 1] == ':'))
		{
			i++;
		}
		else if ((iDepth == 0) && (strchr("+-*/%<>=&|^?:,!~", c) != NULL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Past a UTF-8 byte order mark at the text's start: 3 if it has one, 0
// if not.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEByteOrderMark(const char* szText)
{
	return (((uint8)szText[0] == 0xef) && ((uint8)szText[1] == 0xbb) && ((uint8)szText[2] == 0xbf)) ? 3 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText names szName ("Geometry::CPoint") as the whole of a
// name: not a part of a longer one (Geometry::CPointList), and not a
// scope of one (Geometry::CPoint::SPart) or inside one
// (N::Geometry::CPoint).
//
//////////////////////////////////////////////////////////////////////////
bool ContainsIDEScopedName(const char* szText, const char* szName)
{
	const char*	szAt;
	size		uiLength;
	bool		bStart;
	bool		bEnd;

	uiLength = strlen(szName);
	for (szAt = strstr(szText, szName); szAt; szAt = strstr(szAt + 1, szName))
	{
		bStart = (szAt == szText) || (!IsAsciiNameCharacter(szAt[-1]) && (szAt[-1] != ':'));
		bEnd = !IsAsciiNameCharacter(szAt[uiLength]) && (szAt[uiLength] != ':');
		if (bStart && bEnd)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where whole lines go before the token at uiToken (a class's or a
// body's }): its line's start, if only blanks are before it there;
// otherwise the token itself, the line broken there: *pszPrefix ("\n")
// goes before the lines and *pszSuffix (the line's indentation) after
// them, so class CDrum : public CVessel {}; is class CDrum : public
// CVessel {, the lines, };.
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineBefore(const char* szText, size uiToken, CChars* pszPrefix, CChars* pszSuffix)
{
	size	uiLine;

	uiLine = FindSourceLineStart(szText, uiToken);
	pszPrefix->Clear();
	pszSuffix->Clear();
	if (SkipSourceBlanks(szText, uiLine) >= uiToken)
	{
		return uiLine;
	}
	pszPrefix->Append('\n');
	pszSuffix->AppendSubString(szText, uiLine, SkipSourceBlanks(szText, uiLine));
	return uiToken;
}


//////////////////////////////////////////////////////////////////////////
//
// Where whole lines go after the token that ends at uiToken (a class's or
// a body's {): the next line's start, if only blanks (or a // comment)
// follow it there; otherwise just after it, the line broken there:
// *pszPrefix ("\n") goes before the lines and *pszSuffix (the line's
// indentation and one tab) after them, before the code that shared the
// line.
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineAfter(const char* szText, size uiToken, CChars* pszPrefix, CChars* pszSuffix)
{
	size	uiAt;
	size	uiLine;

	pszPrefix->Clear();
	pszSuffix->Clear();
	uiAt = SkipSourceBlanks(szText, uiToken);
	if (IsIDELineEnd(szText[uiAt]) || ((szText[uiAt] == '/') && (szText[uiAt + 1] == '/')))
	{
		return FindIDENextLine(szText, uiToken);
	}
	uiLine = FindSourceLineStart(szText, uiToken);
	pszPrefix->Append('\n');
	pszSuffix->AppendSubString(szText, uiLine, SkipSourceBlanks(szText, uiLine));
	pszSuffix->Append('\t');
	return uiToken;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member of szScope ("NS::CBox<M>") named szName is its
// constructor or destructor: the scope's own name, without its template
// arguments, is the name ("CBox", "~CBox"), not only its end ("Box" of
// CBox).
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEConstructorName(const char* szScope, const char* szName)
{
	const char*	szOwn;
	const char*	szAt;
	size		uiLength;
	int			iDepth;

	szOwn = szScope;
	iDepth = 0;
	for (szAt = szScope; *szAt != '\0'; szAt++)
	{
		iDepth += (*szAt == '<') ? 1 : ((*szAt == '>') ? -1 : 0);
		if ((iDepth == 0) && (szAt[0] == ':') && (szAt[1] == ':'))
		{
			szOwn = szAt + 2;
		}
	}
	for (uiLength = 0; IsAsciiNameCharacter(szOwn[uiLength]); uiLength++)
	{
	}
	if (szName[0] == '~')
	{
		szName++;
	}
	return (uiLength > 0) && (strlen(szName) == uiLength) && (strncmp(szOwn, szName, uiLength) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szName is one of the words the tokeniser knows, which a name
// can't be: C++'s keywords, its alternative tokens (and, or, not...) and
// MSVC's and GCC's extension keywords; not final and override, which are
// legal names.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEKeyword(const char* szName)
{
	return IsCPPKeyword(szName, strlen(szName), false);
}


//The words before a declaration's type that say how it is kept or what it is to a class, not what it is: left out of
//a type shown or written again, and passed over to find where a function's return type starts (before, three
//lists of them disagreed, so Quick Info showed "__forceinline int").
static const char*	gaszIDENotTypeWords[] =
{
	"static", "extern", "typedef", "mutable", "inline", "virtual", "explicit", "friend", "constexpr", "register",
	"thread_local", "__inline", "__forceinline", "_inline", "__inline__", "__thread",
};


size NumIDENotTypeWords(void) { return sizeof(gaszIDENotTypeWords) / sizeof(const char*); }
const char* GetIDENotTypeWord(size uiIndex) { return gaszIDENotTypeWords[uiIndex]; }


//////////////////////////////////////////////////////////////////////////
//
// What follows szPrefix in a scripted step ("statements:4" with
// "statements:" gives "4"), NULL if the step doesn't start with it
// (before, the dialogs' ApplyEdits counted each prefix's length by
// hand, and read on from it).
//
//////////////////////////////////////////////////////////////////////////
const char* FindIDEStepArgument(const char* szStep, const char* szPrefix)
{
	size	uiLength;

	uiLength = strlen(szPrefix);
	return (strncmp(szStep, szPrefix, uiLength) == 0) ? &szStep[uiLength] : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A scripted dialog's "check" step: whether OK would be taken, and the
// error under it ("Build dialog: refused [...]").
//
//////////////////////////////////////////////////////////////////////////
void PrintIDEDialogCheck(const char* szDialog, bool bApproved, const char* szError)
{
	printf("%s dialog: %s [%s]\n", szDialog, bApproved ? "OK" : "refused", szError);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The sooner of two waits until a poll is wanted again, in milliseconds;
// -1 is none (before, the content's tick and two of its parts
// chose so 14 times).
//
//////////////////////////////////////////////////////////////////////////
int64 ChooseIDESoonerWait(int64 iSoonest, int64 iWait)
{
	return ((iWait >= 0) && ((iSoonest < 0) || (iWait < iSoonest))) ? iWait : iSoonest;
}


//////////////////////////////////////////////////////////////////////////
//
// A setting's tag's attribute that is "true" or "false", as the IDE
// writes them; bDefault if the tag hasn't it (before, each
// setting compared "true" itself).
//
//////////////////////////////////////////////////////////////////////////
bool ReadIDEBoolAttribute(CMarkupTag* pcTag, const char* szName, bool bDefault)
{
	char*	szValue;

	szValue = pcTag->GetStringAttribute(szName);
	if (szValue == NULL)
	{
		return bDefault;
	}
	return StringCompare(szValue, "true") == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A count and what it counts, appended: "3 files", "1 file" (szOne and
// szMany say it with their own space before it).  pszDest, to append on
// to (before, the choice was written out at each).
//
//////////////////////////////////////////////////////////////////////////
CChars* AppendIDECount(CChars* pszDest, size uiCount, const char* szOne, const char* szMany)
{
	return pszDest->Append((uint64)uiCount)->Append((uiCount == 1) ? szOne : szMany);
}


//////////////////////////////////////////////////////////////////////////
//
// Why a refactoring didn't, appended as every one says it: "Can't",
// szDoing ("inline ", with its space), szName, ": ", szWhyNot and a full
// stop ("Can't inline gi: it is assigned to.").
//
//////////////////////////////////////////////////////////////////////////
CChars* AppendIDECannot(CChars* pszDest, const char* szDoing, const char* szName, const char* szWhyNot)
{
	return pszDest->Append("Can't ")->Append(szDoing)->Append(szName)->Append(": ")->Append(szWhyNot)->Append('.');
}


//////////////////////////////////////////////////////////////////////////
//
// Why a name can't be had, as a dialog says it: its first letter a capital, and a
// full stop after it.
//
//////////////////////////////////////////////////////////////////////////
void MakeIDESentence(CChars* psz)
{
	psz->SetChar(0, ToUpper(psz->Text()[0]));
	psz->Append('.');
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szName can be a new name: an identifier, and not a keyword
// (before, only Rename refused one).
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEName(const char* szName)
{
	return IsIDEIdentifier(szName) && !IsIDEKeyword(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's name (not its folders: those aren't in the projects'
// items) has a character the IDE won't write in a project: & < > " break
// a .vcxproj's XML, and ; % $ @ ' ? * are written %XX by MSBuild, which
// VisualStudioLib doesn't read.  The IDE refuses such names rather than
// escape them.
//
//////////////////////////////////////////////////////////////////////////
bool HasIDEUnsafeFileChar(const char* szFileName)
{
	return strpbrk(FindPathFileName(szFileName), "&<>\";%$@'?*") != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's name kept by a feature made szTo if it is szFrom: the file was
// renamed.  True if it was.
//
//////////////////////////////////////////////////////////////////////////
bool RenameIDEFileName(CChars* pszFile, const char* szFrom, const char* szTo)
{
	if (!pszFile->Equals(szFrom))
	{
		return false;
	}
	pszFile->Set(szTo);
	return true;
}
