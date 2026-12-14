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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "SourceText.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsSourceNameChar(char c)
{
	return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == '_');
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the name (letters, digits and underscores) that ends at
// uiAt; uiAt if there is none.
//
//////////////////////////////////////////////////////////////////////////
size FindSourceNameStart(const char* szText, size uiAt)
{
	while ((uiAt > 0) && IsSourceNameChar(szText[uiAt - 1]))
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
static bool IsSourceLiteralPrefix(const char* szText, size uiAt, bool bRaw)
{
	static const char*	aszPrefixes[] = { "u8", "u", "U", "L" };
	static const char*	aszRawPrefixes[] = { "R", "u8R", "uR", "UR", "LR" };
	const char**		aszList;
	size				uiStart;
	size				uiLength;
	size				uiNum;

	uiStart = FindSourceNameStart(szText, uiAt);
	uiLength = uiAt - uiStart;
	aszList = bRaw ? aszRawPrefixes : aszPrefixes;
	uiNum = bRaw ? 5 : 4;
	return FindStringInList(&szText[uiStart], uiLength, aszList, uiNum) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ' at uiAt starts a character: not after a name's or a
// number's character (1'000, 0xFF'FF: a digit separator), unless that is
// an encoding prefix (L'x', u8'x').
//
//////////////////////////////////////////////////////////////////////////
bool IsSourceCharacterStart(const char* szText, size uiAt)
{
	return (uiAt == 0) || !IsSourceNameChar(szText[uiAt - 1]) || IsSourceLiteralPrefix(szText, uiAt, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A comment, a string or a character at *pui (before uiLength) is stepped
// over: which it was, SOURCE_SKIPPED_NOTHING if none starts there.  A ' after
// a number's digit is a digit separator (1'000, 0xFF'FF), not a character;
// a raw string (R"x(...)x") runs to its delimiter, lines and quotes in
// it.  The one rule for every scanner of the IDE's that steps over what
// isn't code (CleanupPlan3 A16).
//
//////////////////////////////////////////////////////////////////////////
int SkipSourceNonCode(const char* szText, size uiLength, size* pui)
{
	size	i;
	size	uiDelimiter;
	size	uiDelimiterLength;
	char	cQuote;

	i = *pui;
	if (i >= uiLength)
	{
		return SOURCE_SKIPPED_NOTHING;
	}
	if ((szText[i] == '/') && (i + 1 < uiLength) && (szText[i + 1] == '/'))
	{
		while ((i < uiLength) && (szText[i] != '\n'))
		{
			i++;
		}
		*pui = i;
		return SOURCE_SKIPPED_COMMENT;
	}
	if ((szText[i] == '/') && (i + 1 < uiLength) && (szText[i + 1] == '*'))
	{
		i += 2;
		while ((i + 1 < uiLength) && !((szText[i] == '*') && (szText[i + 1] == '/')))
		{
			i++;
		}
		*pui = (i + 2 < uiLength) ? i + 2 : uiLength;
		return SOURCE_SKIPPED_COMMENT;
	}
	if ((szText[i] == '\'') && !IsSourceCharacterStart(szText, i))
	{
		return SOURCE_SKIPPED_NOTHING;
	}
	if ((szText[i] == '"') && (i > 0) && IsSourceNameChar(szText[i - 1]) && IsSourceLiteralPrefix(szText, i, true))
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
				return SOURCE_SKIPPED_LITERAL;
			}
		}
		*pui = uiLength;
		return SOURCE_SKIPPED_LITERAL;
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
		return SOURCE_SKIPPED_LITERAL;
	}
	return SOURCE_SKIPPED_NOTHING;
}


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space or a tab.
//
//////////////////////////////////////////////////////////////////////////
size SkipSourceBlanks(const char* szText, size uiAt)
{
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t'))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line uiAt is on.
//
//////////////////////////////////////////////////////////////////////////
size FindSourceLineStart(const char* szText, size uiAt)
{
	while ((uiAt > 0) && (szText[uiAt - 1] != '\n'))
	{
		uiAt--;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the comment over what is at uiAt starts: the start of the first
// of the // lines directly above the line it is on; that line's start if
// there are none.
//
//////////////////////////////////////////////////////////////////////////
size FindSourceCommentStart(const char* szText, size uiAt)
{
	size	uiStart;
	size	uiPrevious;
	size	i;

	uiStart = FindSourceLineStart(szText, uiAt);
	while (uiStart > 0)
	{
		uiPrevious = FindSourceLineStart(szText, uiStart - 1);
		i = SkipSourceBlanks(szText, uiPrevious);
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
size FindSourceDirective(const char* szText, size uiLineStart, size* puiName, size* puiAfter)
{
	size	p;
	size	uiLength;

	p = SkipSourceBlanks(szText, uiLineStart);
	if (szText[p] != '#')
	{
		return 0;
	}
	p = SkipSourceBlanks(szText, p + 1);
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


//////////////////////////////////////////////////////////////////////////
//
// Past what a file opens with before its first code: a UTF-8 byte order
// mark, white space and comments (a string isn't stepped over).
//
//////////////////////////////////////////////////////////////////////////
size SkipSourceOpening(const char* szText)
{
	size	uiAt;
	size	uiLength;

	uiLength = strlen(szText);
	uiAt = (((uint8)szText[0] == 0xEF) && ((uint8)szText[1] == 0xBB) && ((uint8)szText[2] == 0xBF)) ? 3 : 0;
	for (;;)
	{
		while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t') || (szText[uiAt] == '\r') || (szText[uiAt] == '\n'))
		{
			uiAt++;
		}
		if ((szText[uiAt] != '/') || ((szText[uiAt + 1] != '/') && (szText[uiAt + 1] != '*')))
		{
			return uiAt;
		}
		SkipSourceNonCode(szText, uiLength, &uiAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A header's include guard, looked for from uiAt (where its code starts,
// past its opening comments: SkipSourceOpening): an #ifndef, then on the
// next line that isn't blank a #define of the same name.  False if that
// isn't what is there.  psDest may be NULL, to ask only whether.
//
//////////////////////////////////////////////////////////////////////////
bool FindSourceIncludeGuard(const char* szText, size uiAt, SSourceIncludeGuard* psDest)
{
	SSourceIncludeGuard	sGuard;
	size				uiName;
	size				uiAfter;
	size				uiLength;

	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t') || (szText[uiAt] == '\r') || (szText[uiAt] == '\n'))
	{
		uiAt++;
	}
	if ((FindSourceDirective(szText, uiAt, &uiName, &uiAfter) != 6) || (strncmp(&szText[uiName], "ifndef", 6) != 0))
	{
		return false;
	}
	for (uiLength = 0; IsSourceNameChar(szText[uiAfter + uiLength]); uiLength++)
	{
	}
	if (uiLength == 0)
	{
		return false;
	}
	sGuard.uiIfndef = uiAt;
	sGuard.uiName = uiAfter;
	sGuard.uiNameEnd = uiAfter + uiLength;

	//The #define, on the next line that has anything.
	for (uiAt = sGuard.uiNameEnd; (szText[uiAt] != '\0') && (szText[uiAt] != '\n'); uiAt++)
	{
	}
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t') || (szText[uiAt] == '\r') || (szText[uiAt] == '\n'))
	{
		uiAt++;
	}
	if ((FindSourceDirective(szText, uiAt, &uiName, &uiAfter) != 6) || (strncmp(&szText[uiName], "define", 6) != 0) ||
		(strncmp(&szText[uiAfter], &szText[sGuard.uiName], uiLength) != 0) || IsSourceNameChar(szText[uiAfter + uiLength]))
	{
		return false;
	}
	sGuard.uiDefine = uiAt;
	for (uiAfter += uiLength; (szText[uiAfter] != '\0') && (szText[uiAfter] != '\n'); uiAfter++)
	{
	}
	sGuard.uiAfter = (szText[uiAfter] == '\n') ? uiAfter + 1 : uiAfter;
	if (psDest)
	{
		*psDest = sGuard;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of file by its extension, whatever its case: a C++ source
// (.cpp .cc .cxx), a C source (.c), a header (.h .hpp .hh .hxx .inl) or
// another.  IXL's IsIndexedSourceFile has the same sources.
//
//////////////////////////////////////////////////////////////////////////
ESourceFileKind FindSourceFileKind(const char* szFileName)
{
	CChars	szName;

	szName.Fake(szFileName);
	if (szName.EndsWithIgnoreCase(".cpp") || szName.EndsWithIgnoreCase(".cc") || szName.EndsWithIgnoreCase(".cxx"))
	{
		return SFK_CPP;
	}
	if (szName.EndsWithIgnoreCase(".c"))
	{
		return SFK_C;
	}
	if (szName.EndsWithIgnoreCase(".h") || szName.EndsWithIgnoreCase(".hpp") || szName.EndsWithIgnoreCase(".hh") || szName.EndsWithIgnoreCase(".hxx") || szName.EndsWithIgnoreCase(".inl"))
	{
		return SFK_Header;
	}
	return SFK_Other;
}


bool IsSourceHeaderFile(const char* szFileName) { return FindSourceFileKind(szFileName) == SFK_Header; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a name an #include writes (uiLength characters, not ended) is a
// header of declarations, .h, .hpp, .hh or .hxx: not one of code included
// as text, .inl, .inc, .def or a source.
//
//////////////////////////////////////////////////////////////////////////
bool IsSourceDeclarationsFile(const char* szName, size uiLength)
{
	CChars	szFile;
	bool	bDeclarations;

	szFile.Init();
	szFile.Append(szName, uiLength);
	bDeclarations = szFile.EndsWithIgnoreCase(".h") || szFile.EndsWithIgnoreCase(".hpp") || szFile.EndsWithIgnoreCase(".hh") || szFile.EndsWithIgnoreCase(".hxx");
	szFile.Kill();
	return bDeclarations;
}


bool IsSourceUnitFile(const char* szFileName)
{
	ESourceFileKind	eType;

	eType = FindSourceFileKind(szFileName);
	return (eType == SFK_CPP) || (eType == SFK_C);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two files are one thing's source and header: the same name
// before their extensions.
//
//////////////////////////////////////////////////////////////////////////
bool IsSourceOwnHeader(const char* szFileName, const char* szHeader)
{
	const char*	szName;
	const char*	szHeaderName;
	const char*	szDot;
	const char*	szHeaderDot;

	szName = FindPathFileName(szFileName);
	szHeaderName = FindPathFileName(szHeader);
	szDot = FindPathExtension(szName);
	szHeaderDot = FindPathExtension(szHeaderName);
	if (!szDot || !szHeaderDot || ((szDot - szName) != (szHeaderDot - szHeaderName)))
	{
		return false;
	}
	return MemICmp(szName, szHeaderName, (size)(szDot - szName)) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a text has szName as a whole word.
//
//////////////////////////////////////////////////////////////////////////
bool HasSourceWord(const char* szText, const char* szName)
{
	const char*	szFound;
	size		uiLength;

	uiLength = strlen(szName);
	for (szFound = strstr(szText, szName); szFound; szFound = strstr(szFound + 1, szName))
	{
		if (((szFound == szText) || !IsSourceNameChar(szFound[-1])) && !IsSourceNameChar(szFound[uiLength]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The pieces of szText (uiLength long) between its commas at the top level:
// not in brackets, parentheses or braces (or with bAngles angle brackets, a
// template's arguments), nor in a comment or a literal.  Each is added to
// paszDest without the white space and new lines around it ("a, f(b, c)" is "a" and
// "f(b, c)"); an empty text has no pieces, and one that ends with a comma an
// empty last piece.  The number added.
//
//////////////////////////////////////////////////////////////////////////
size SplitSourceTopLevel(const char* szText, size uiLength, bool bAngles, CArrayChars* paszDest)
{
	CChars	szPiece;
	size	i;
	size	uiStart;
	size	uiSkipped;
	size	uiAdded;
	int		iDepth;
	char	c;

	uiAdded = 0;
	uiStart = 0;
	iDepth = 0;
	for (i = 0; i <= uiLength; i++)
	{
		uiSkipped = i;
		if ((i < uiLength) && (SkipSourceNonCode(szText, uiLength, &uiSkipped) != SOURCE_SKIPPED_NOTHING))
		{
			i = uiSkipped - 1;
			continue;
		}
		c = (i < uiLength) ? szText[i] : '\0';
		if ((i == uiLength) || ((c == ',') && (iDepth == 0)))
		{
			szPiece.Init();
			szPiece.AppendSubString(szText, uiStart, i);
			szPiece.StripWhitespace(true);
			if (!szPiece.Empty() || (i < uiLength) || (uiAdded > 0))
			{
				paszDest->Add(szPiece.Text());
				uiAdded++;
			}
			szPiece.Kill();
			uiStart = i + 1;
		}
		else if ((c == '(') || (c == '[') || (c == '{') || (bAngles && (c == '<')))
		{
			iDepth++;
		}
		else if ((c == ')') || (c == ']') || (c == '}') || (bAngles && (c == '>')))
		{
			iDepth--;
		}
	}
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// The first < of szText (uiLength long) and the > that closes it, nested
// angle brackets and what is in parentheses ("(N > 3)") stepped over, as
// comments and literals are.  False if there is no < or nothing closes it.
//
//////////////////////////////////////////////////////////////////////////
bool FindSourceAngleBrackets(const char* szText, size uiLength, size* puiOpen, size* puiClose)
{
	size	i;
	size	uiSkipped;
	int		iAngles;
	int		iParentheses;

	iAngles = 0;
	iParentheses = 0;
	for (i = 0; i < uiLength; i++)
	{
		uiSkipped = i;
		if (SkipSourceNonCode(szText, uiLength, &uiSkipped) != SOURCE_SKIPPED_NOTHING)
		{
			i = uiSkipped - 1;
		}
		else if ((szText[i] == '(') && (iAngles > 0))
		{
			iParentheses++;
		}
		else if ((szText[i] == ')') && (iParentheses > 0))
		{
			iParentheses--;
		}
		else if ((szText[i] == '<') && (iParentheses == 0))
		{
			if (iAngles == 0)
			{
				*puiOpen = i;
			}
			iAngles++;
		}
		else if ((szText[i] == '>') && (iParentheses == 0) && (iAngles > 0))
		{
			iAngles--;
			if (iAngles == 0)
			{
				*puiClose = i;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The names the first template<...> of szTemplate declares, in order, added
// to paszDest: each parameter's last name, its default left out
// ("template <class M, int N = f(1, 2)>" is M and N).  The number added.
//
//////////////////////////////////////////////////////////////////////////
size FindSourceTemplateParameterNames(const char* szTemplate, CArrayChars* paszDest)
{
	CArrayChars	aszPieces;
	CChars		szPiece;
	size		uiOpen;
	size		uiClose;
	size		i;
	size		j;

	if (!FindSourceAngleBrackets(szTemplate, strlen(szTemplate), &uiOpen, &uiClose))
	{
		return 0;
	}
	aszPieces.Init();
	SplitSourceTopLevel(&szTemplate[uiOpen + 1], uiClose - uiOpen - 1, true, &aszPieces);
	for (i = 0; i < aszPieces.NumElements(); i++)
	{
		szPiece.Init(aszPieces.GetText(i));
		if (szPiece.Contains("="))
		{
			szPiece.SetLength(szPiece.Find('='));
		}
		szPiece.StripWhitespace(true);
		j = FindSourceNameStart(szPiece.Text(), szPiece.Length());
		paszDest->Add(&szPiece.Text()[j]);
		szPiece.Kill();
	}
	aszPieces.Kill();
	return i;
}
