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
	size				i;

	uiStart = FindSourceNameStart(szText, uiAt);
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
// The name of a path's file, after its last / or \.
//
//////////////////////////////////////////////////////////////////////////
static const char* FindSourceFileNamePart(const char* szPath)
{
	const char*	szName;
	const char*	szPosition;

	szName = szPath;
	for (szPosition = szPath; *szPosition != '\0'; szPosition++)
	{
		if ((*szPosition == '/') || (*szPosition == '\\'))
		{
			szName = szPosition + 1;
		}
	}
	return szName;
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

	szName = FindSourceFileNamePart(szFileName);
	szHeaderName = FindSourceFileNamePart(szHeader);
	szDot = strrchr(szName, '.');
	szHeaderDot = strrchr(szHeaderName, '.');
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
