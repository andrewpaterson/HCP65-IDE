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
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CPPHighlighter.h"
#include "BaseLib/MarkupTag.h"
#include "IDEText.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsIDENameChar(char c)
{
	return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == '_');
}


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
		if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_') || ((i > 0) && (c >= '0') && (c <= '9'))))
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
// The start of the line uiAt is on.
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineStart(const char* szText, size uiAt)
{
	while ((uiAt > 0) && (szText[uiAt - 1] != '\n'))
	{
		uiAt--;
	}
	return uiAt;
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
// lines (CleanupPlan3 A4: FindIDETextPosition, with the text's length,
// answered the same).
//
//////////////////////////////////////////////////////////////////////////
size FindIDETextOffset(const char* szText, int32 iLine, int32 iColumn)
{
	return FindIDETextOffsetFrom(szText, 0, 0, iLine, iColumn, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line and column comes before another (CleanupPlan3 A4: 31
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
// (CleanupPlan3 A4: each offset was found from the text's start).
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
	size	i;

	*piLine = 0;
	*piColumn = 0;
	for (i = 0; (i < uiAt) && (szText[i] != '\0'); i++)
	{
		if (szText[i] == '\n')
		{
			(*piLine)++;
			*piColumn = 0;
		}
		else
		{
			(*piColumn)++;
		}
	}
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
		if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == '_')))
		{
			break;
		}
		uiStart--;
	}
	uiEnd = uiPosition;
	for (;;)
	{
		c = szText[uiEnd];
		if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == '_')))
		{
			break;
		}
		uiEnd++;
	}
	*puiStart = uiStart;
	*puiEnd = uiEnd;
	return uiEnd > uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the comment over what is at uiAt starts: the start of the first
// of the // lines directly above the line it is on; that line's start if
// there are none.
//
//////////////////////////////////////////////////////////////////////////
size FindIDECommentStart(const char* szText, size uiAt)
{
	size	uiStart;
	size	uiPrevious;
	size	i;

	uiStart = FindIDELineStart(szText, uiAt);
	while (uiStart > 0)
	{
		uiPrevious = FindIDELineStart(szText, uiStart - 1);
		i = SkipIDEBlanks(szText, uiPrevious);
		if ((szText[i] != '/') || (szText[i + 1] != '/'))
		{
			break;
		}
		uiStart = uiPrevious;
	}
	return uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// The directive a line of a text starts with ("if", "include", "endif"),
// its length; 0 if the line isn't a directive's.  *puiAfter is where what
// follows the directive's name starts (CleanupPlan3 A17: the code
// model and Convert Macro each had this).
//
//////////////////////////////////////////////////////////////////////////
size FindIDEDirective(const char* szText, size uiLineStart, size* puiName, size* puiAfter)
{
	size	p;
	size	uiLength;

	p = SkipIDEBlanks(szText, uiLineStart);
	if (szText[p] != '#')
	{
		return 0;
	}
	p = SkipIDEBlanks(szText, p + 1);
	*puiName = p;
	for (uiLength = 0; (szText[p + uiLength] >= 'a') && (szText[p + uiLength] <= 'z'); uiLength++)
	{
	}
	for (p += uiLength; (szText[p] == ' ') || (szText[p] == '\t'); p++)
	{
	}
	*puiAfter = p;
	return uiLength;
}


size SkipIDEWhiteSpaceBack(const char* szText, size ui)
{
	while ((ui > 0) && ((szText[ui - 1] == ' ') || (szText[ui - 1] == '\t') || (szText[ui - 1] == '\r') || (szText[ui - 1] == '\n')))
	{
		ui--;
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space or a tab.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlanks(const char* szText, size uiAt)
{
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t'))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space, a tab or a return.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlanksAndReturns(const char* szText, size uiAt)
{
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t') || (szText[uiAt] == '\r'))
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
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t') || (szText[uiAt] == '\r') || (szText[uiAt] == '\n'))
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
// The end of the name (letters, digits and underscores) from uiAt; uiAt
// if there is none there.
//
//////////////////////////////////////////////////////////////////////////
size FindIDENameEnd(const char* szText, size uiAt)
{
	while (IsIDENameChar(szText[uiAt]))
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
// The start of the name (letters, digits and underscores) that ends at
// uiAt; uiAt if there is none.
//
//////////////////////////////////////////////////////////////////////////
size FindIDENameStart(const char* szText, size uiAt)
{
	while ((uiAt > 0) && IsIDENameChar(szText[uiAt - 1]))
	{
		uiAt--;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name that ends at uiAt is a literal's encoding prefix (u8,
// u, U, L) with nothing of a name before it, or (bRaw) a raw string's (R,
// u8R, uR, UR, LR).
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDELiteralPrefix(const char* szText, size uiAt, bool bRaw)
{
	static const char*	aszPrefixes[] = { "u8", "u", "U", "L" };
	static const char*	aszRawPrefixes[] = { "R", "u8R", "uR", "UR", "LR" };
	const char**		aszList;
	size				uiStart;
	size				uiLength;
	size				uiNum;
	size				i;

	uiStart = FindIDENameStart(szText, uiAt);
	uiLength = uiAt - uiStart;
	aszList = bRaw ? aszRawPrefixes : aszPrefixes;
	uiNum = bRaw ? 5 : 4;
	for (i = 0; i < uiNum; i++)
	{
		if ((strlen(aszList[i]) == uiLength) && (strncmp(&szText[uiStart], aszList[i], uiLength) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ' at uiAt starts a character: not after a name's or a
// number's character (1'000, 0xFF'FF: a digit separator), unless that is
// an encoding prefix (L'x', u8'x').
//
//////////////////////////////////////////////////////////////////////////
bool IsIDECharacterStart(const char* szText, size uiAt)
{
	return (uiAt == 0) || !IsIDENameChar(szText[uiAt - 1]) || IsIDELiteralPrefix(szText, uiAt, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A comment, a string or a character at *pui (before uiLength) is stepped
// over: which it was, IDE_SKIPPED_NOTHING if none starts there.  A ' after
// a number's digit is a digit separator (1'000, 0xFF'FF), not a character;
// a raw string (R"x(...)x") runs to its delimiter, lines and quotes in
// it.  The one rule for every scanner of the IDE's that steps over what
// isn't code (CleanupPlan3 A16).
//
//////////////////////////////////////////////////////////////////////////
int SkipIDENonCode(const char* szText, size uiLength, size* pui)
{
	size	i;
	size	uiDelimiter;
	size	uiDelimiterLength;
	char	cQuote;

	i = *pui;
	if (i >= uiLength)
	{
		return IDE_SKIPPED_NOTHING;
	}
	if ((szText[i] == '/') && (i + 1 < uiLength) && (szText[i + 1] == '/'))
	{
		while ((i < uiLength) && (szText[i] != '\n'))
		{
			i++;
		}
		*pui = i;
		return IDE_SKIPPED_COMMENT;
	}
	if ((szText[i] == '/') && (i + 1 < uiLength) && (szText[i + 1] == '*'))
	{
		i += 2;
		while ((i + 1 < uiLength) && !((szText[i] == '*') && (szText[i + 1] == '/')))
		{
			i++;
		}
		*pui = (i + 2 < uiLength) ? i + 2 : uiLength;
		return IDE_SKIPPED_COMMENT;
	}
	if ((szText[i] == '\'') && !IsIDECharacterStart(szText, i))
	{
		return IDE_SKIPPED_NOTHING;
	}
	if ((szText[i] == '"') && (i > 0) && IsIDENameChar(szText[i - 1]) && IsIDELiteralPrefix(szText, i, true))
	{
		uiDelimiter = i + 1;
		for (i = uiDelimiter; (i < uiLength) && (szText[i] != '(') && (i - uiDelimiter < 16); i++)
		{
		}
		uiDelimiterLength = i - uiDelimiter;
		for (; i < uiLength; i++)
		{
			if ((szText[i] == ')') && (i + uiDelimiterLength + 1 < uiLength + 1) && (strncmp(&szText[i + 1], &szText[uiDelimiter], uiDelimiterLength) == 0) &&
				(szText[i + 1 + uiDelimiterLength] == '"'))
			{
				*pui = i + uiDelimiterLength + 2;
				return IDE_SKIPPED_LITERAL;
			}
		}
		*pui = uiLength;
		return IDE_SKIPPED_LITERAL;
	}
	if ((szText[i] == '"') || (szText[i] == '\''))
	{
		cQuote = szText[i];
		i++;
		while ((i < uiLength) && (szText[i] != cQuote) && (szText[i] != '\n'))
		{
			i += ((szText[i] == '\\') && (i + 1 < uiLength)) ? 2 : 1;
		}
		*pui = (i < uiLength) ? i + 1 : uiLength;
		return IDE_SKIPPED_LITERAL;
	}
	return IDE_SKIPPED_NOTHING;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText has szWord as a whole word: no name's character just
// before or after it ("virtual", not in "virtualScale").
//
//////////////////////////////////////////////////////////////////////////
bool ContainsIDEWord(const char* szText, const char* szWord)
{
	const char*	szAt;
	size		uiLength;

	uiLength = strlen(szWord);
	for (szAt = strstr(szText, szWord); szAt; szAt = strstr(szAt + 1, szWord))
	{
		if (((szAt == szText) || !IsIDENameChar(szAt[-1])) && !IsIDENameChar(szAt[uiLength]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText starts with szWord as a whole word ("operator" in
// "operator+" and "operator int", not in "operatorTwice").
//
//////////////////////////////////////////////////////////////////////////
bool StartsWithIDEWord(const char* szText, const char* szWord)
{
	size	uiLength;

	uiLength = strlen(szWord);
	return (strncmp(szText, szWord, uiLength) == 0) && !IsIDENameChar(szText[uiLength]);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is written is more than one thing: it has an operator
// outside any brackets ("iA + 1", "-iA", "a ? b : c"; not "pc->mi",
// "Get(1, 2)", "asz[i]").
//
//////////////////////////////////////////////////////////////////////////
bool IsIDECompoundText(const char* szText)
{
	size	i;
	size	uiLength;
	size	uiNext;
	int		iDepth;
	char	c;

	iDepth = 0;
	uiLength = strlen(szText);
	for (i = 0; szText[i] != '\0'; i++)
	{
		c = szText[i];
		uiNext = i;
		if (SkipIDENonCode(szText, uiLength, &uiNext) != IDE_SKIPPED_NOTHING)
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
// scope of one (Geometry::CPoint::SPart) or inside one (N::Geometry::
// CPoint) (CleanupPlan3 R10).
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
		bStart = (szAt == szText) || (!IsIDENameChar(szAt[-1]) && (szAt[-1] != ':'));
		bEnd = !IsIDENameChar(szAt[uiLength]) && (szAt[uiLength] != ':');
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
// CVessel {, the lines, }; (CleanupPlan3 R14).
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineBefore(const char* szText, size uiToken, CChars* pszPrefix, CChars* pszSuffix)
{
	size	uiLine;

	uiLine = FindIDELineStart(szText, uiToken);
	pszPrefix->Clear();
	pszSuffix->Clear();
	if (SkipIDEBlanks(szText, uiLine) >= uiToken)
	{
		return uiLine;
	}
	pszPrefix->Append('\n');
	pszSuffix->AppendSubString(szText, uiLine, SkipIDEBlanks(szText, uiLine));
	return uiToken;
}


//////////////////////////////////////////////////////////////////////////
//
// Where whole lines go after the token that ends at uiToken (a class's or
// a body's {): the next line's start, if only blanks (or a // comment)
// follow it there; otherwise just after it, the line broken there:
// *pszPrefix ("\n") goes before the lines and *pszSuffix (the line's
// indentation and one tab) after them, before the code that shared the
// line (CleanupPlan3 R14).
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineAfter(const char* szText, size uiToken, CChars* pszPrefix, CChars* pszSuffix)
{
	size	uiAt;
	size	uiLine;

	pszPrefix->Clear();
	pszSuffix->Clear();
	uiAt = SkipIDEBlanks(szText, uiToken);
	if ((szText[uiAt] == '\0') || (szText[uiAt] == '\n') || (szText[uiAt] == '\r') || ((szText[uiAt] == '/') && (szText[uiAt + 1] == '/')))
	{
		return FindIDENextLine(szText, uiToken);
	}
	uiLine = FindIDELineStart(szText, uiToken);
	pszPrefix->Append('\n');
	pszSuffix->AppendSubString(szText, uiLine, SkipIDEBlanks(szText, uiLine));
	pszSuffix->Append('\t');
	return uiToken;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member of szScope ("NS::CBox<M>") named szName is its
// constructor or destructor: the scope's own name, without its template
// arguments, is the name ("CBox", "~CBox"), not only its end ("Box" of
// CBox) (CleanupPlan3 R15).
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
	for (uiLength = 0; IsIDENameChar(szOwn[uiLength]); uiLength++)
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
// legal names (CleanupPlan3 R17, W4).
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEKeyword(const char* szName)
{
	return IsCPPKeyword(szName, strlen(szName), false);
}


//The words before a declaration's type that say how it is kept or what it is to a class, not what it is: left out of
//a type shown or written again, and passed over to find where a function's return type starts (CleanupPlan3 A13,
//W11: three lists of them disagreed, so Quick Info showed "__forceinline int").
static const char*	gaszIDENotTypeWords[] =
{
	"static", "extern", "typedef", "mutable", "inline", "virtual", "explicit", "friend", "constexpr", "register",
	"thread_local", "__inline", "__forceinline", "_inline", "__inline__", "__thread",
};


size NumIDENotTypeWords(void) { return sizeof(gaszIDENotTypeWords) / sizeof(const char*); }
const char* GetIDENotTypeWord(size uiIndex) { return gaszIDENotTypeWords[uiIndex]; }


//////////////////////////////////////////////////////////////////////////
//
// The kind of file by its extension, whatever its case: a C++ source
// (.cpp .cc .cxx), a C source (.c), a header (.h .hpp .hh .hxx .inl) or
// another.  IXL's IsIndexedSourceFile has the same sources.
//
//////////////////////////////////////////////////////////////////////////
EIDEFileType FindIDEFileType(const char* szFileName)
{
	CChars	szName;

	szName.Fake(szFileName);
	if (szName.EndsWithIgnoreCase(".cpp") || szName.EndsWithIgnoreCase(".cc") || szName.EndsWithIgnoreCase(".cxx"))
	{
		return IFT_CPP;
	}
	if (szName.EndsWithIgnoreCase(".c"))
	{
		return IFT_C;
	}
	if (szName.EndsWithIgnoreCase(".h") || szName.EndsWithIgnoreCase(".hpp") || szName.EndsWithIgnoreCase(".hh") || szName.EndsWithIgnoreCase(".hxx") || szName.EndsWithIgnoreCase(".inl"))
	{
		return IFT_Header;
	}
	return IFT_Other;
}


bool IsIDEHeaderFile(const char* szFileName) { return FindIDEFileType(szFileName) == IFT_Header; }


bool IsIDESourceFile(const char* szFileName)
{
	EIDEFileType	eType;

	eType = FindIDEFileType(szFileName);
	return (eType == IFT_CPP) || (eType == IFT_C);
}


//////////////////////////////////////////////////////////////////////////
//
// What follows szPrefix in a scripted step ("statements:4" with
// "statements:" gives "4"), NULL if the step doesn't start with it
// (CleanupPlan3 A10: the dialogs' ApplyEdits counted each prefix's length
// by hand, and read on from it).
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
// -1 is none (CleanupPlan3 A11: the content's tick and two of its parts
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
// writes them; bDefault if the tag hasn't it (CleanupPlan3 A17: each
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
// to (CleanupPlan3 A12: the choice was written out at each).
//
//////////////////////////////////////////////////////////////////////////
CChars* AppendIDECount(CChars* pszDest, size uiCount, const char* szOne, const char* szMany)
{
	return pszDest->Append((uint64)uiCount)->Append((uiCount == 1) ? szOne : szMany);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szName can be a new name: an identifier, and not a keyword
// (CleanupPlan3 R17: only Rename refused one).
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
// escape them (CleanupPlan3 P1).
//
//////////////////////////////////////////////////////////////////////////
bool HasIDEUnsafeFileChar(const char* szFileName)
{
	const char*	szName;
	const char*	szAt;

	szName = szFileName;
	for (szAt = szFileName; *szAt != '\0'; szAt++)
	{
		if ((*szAt == '/') || (*szAt == '\\'))
		{
			szName = szAt + 1;
		}
	}
	return strpbrk(szName, "&<>\";%$@'?*") != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's name kept by a feature made szTo if it is szFrom: the file was
// renamed (CleanupPlan3 H3).  True if it was.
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
